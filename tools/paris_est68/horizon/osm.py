"""Preserve courtyards from local OSM building areas and the Seine riverbank."""

import collections
import json
import sys
from pathlib import Path

import osmium
import pyproj
import shapely as s


def read_osm(pbf, dest):
    factory = osmium.geom.WKBFactory()
    project = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)
    boxes = s.union_all(
        [s.box(6020, -4350, 10320, -900), s.box(6020, 1730, 10320, 4300)]
    )
    s.prepare(boxes)
    count = collections.Counter()
    area = collections.Counter()

    def convert(lon, lat):
        x, y = project.transform(lon, lat)
        return x - 647900, 6862100 - y

    with dest.open("w") as stream:
        objects = osmium.FileProcessor(str(pbf)).with_locations().with_areas()
        objects = objects.with_filter(
            osmium.filter.EntityFilter(osmium.osm.AREA)
        ).with_filter(
            osmium.filter.KeyFilter(
                "building", "water", "waterway", "leisure", "landuse", "natural"
            )
        )
        for obj in objects:
            pt = next(iter(next(iter(obj.outer_rings()))))
            water = "water" in obj.tags or obj.tags.get("waterway") == "riverbank"
            if not water and (not 2.36 < pt.lon < 2.447 or not 48.81 < pt.lat < 48.902):
                continue
            g = s.from_wkb(factory.create_multipolygon(obj))
            g = s.transform(g, convert, interleaved=False)
            if not boxes.intersects(g):
                continue
            if not g.is_valid:
                g = s.make_valid(g)
            for p in s.get_parts(g):
                if p.geom_type != "Polygon" or not boxes.intersects(p):
                    continue
                kind = "water" if water else "north" if p.centroid.y < 0 else "south"
                count[kind] += 1
                area[kind] += p.area
                data = {
                    "type": kind,
                    "id": obj.id,
                    "tags": dict(obj.tags),
                    "wkt": s.to_wkt(p, rounding_precision=3),
                }
                stream.write(json.dumps(data, ensure_ascii=False) + "\n")
        print(count, area)


if __name__ == "__main__":
    read_osm(Path(sys.argv[1]), Path(sys.argv[2]))
