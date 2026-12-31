"""Extract the OSM boundaries of buildings, road metadata and gardens locally."""

import json
import sys
from pathlib import Path

import osmium
import pyproj
import shapely as s


def extract(source, out):
    out.mkdir(exist_ok=True, parents=True)
    factory = osmium.geom.WKBFactory()
    project = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)
    clip = s.box(1536, -4864, 6144, -4096)

    def local(lon, lat):
        x, z = project.transform(lon, lat)
        return x - 647900, 6862100 - z

    objects = osmium.FileProcessor(str(source)).with_locations().with_areas()
    ways = {}
    with (
        (out / "plots.jsonl").open("w") as plots,
        (out / "jardins.jsonl").open("w") as gardens,
    ):
        for obj in objects.with_filter(
            osmium.filter.EntityFilter(osmium.osm.AREA | osmium.osm.WAY)
        ).with_filter(
            osmium.filter.KeyFilter("building", "highway", "leisure", "landuse")
        ):
            if obj.is_way():
                if "highway" in obj.tags and len(obj.nodes) > 1:
                    t = obj.tags
                    ways[obj.id] = [t.get("width"), t.get("service"), t.get("oneway")]
                continue
            tags = obj.tags
            built = "building" in tags
            if (
                not built
                and tags.get("leisure") not in ("park", "garden")
                and tags.get("landuse") not in ("grass", "forest", "allotments")
            ):
                continue
            pt = next(iter(next(iter(obj.outer_rings()))))
            if not (2.296 < pt.lon < 2.400 and 48.883 < pt.lat < 48.920):
                continue
            geom = s.transform(
                s.from_wkb(factory.create_multipolygon(obj)), local, interleaved=False
            )
            if not geom.intersects(clip):
                continue
            if not geom.is_valid:
                geom = s.make_valid(geom)
            for p in s.get_parts(geom):
                if p.geom_type == "Polygon" and p.intersects(clip):
                    (plots if built else gardens).write(
                        json.dumps(
                            {
                                "type": "north",
                                "tags": dict(tags),
                                "id": obj.id,
                                "wkt": s.to_wkt(p, rounding_precision=3),
                            },
                            ensure_ascii=False,
                        )
                        + "\n"
                    )
    (out / "voies.json").write_text(json.dumps(ways))


if __name__ == "__main__":
    extract(*map(Path, sys.argv[1:]))
