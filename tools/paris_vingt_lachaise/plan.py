"""Recreate plan.json from the local OpenStreetMap PBF snapshot."""

import argparse
import json
from pathlib import Path

import osmium
import pyproj
import shapely as sh


def extract(src):
    t = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)

    def loc(a, b):
        x, y = t.transform(a, b)
        return round(x - 647900, 2), round(6862100 - y, 2)

    roads = []
    built = []
    perimeter = None
    ways = (
        osmium.FileProcessor(src)
        .with_locations()
        .with_filter(osmium.filter.EntityFilter(osmium.osm.WAY))
    )
    for way in ways:
        nodes = way.nodes
        if (
            not nodes
            or not nodes[0].location.valid()
            or not (2.38 < nodes[0].lon < 2.407 and 48.853 < nodes[0].lat < 48.868)
        ):
            continue
        if (
            way.id != 13859706
            and "building" not in way.tags
            and "highway" not in way.tags
        ):
            continue
        try:
            p = [loc(i.lon, i.lat) for i in nodes]
        except osmium.InvalidLocationError:
            continue
        if way.id == 13859706:
            perimeter = p
        if "highway" in way.tags and len(p) > 1:
            roads.append(p)
        if "building" in way.tags and len(p) > 3:
            built.append(p)
    assert perimeter is not None
    poly = sh.Polygon(perimeter)
    return {
        "boundary": perimeter,
        "paths": [p for p in roads if poly.intersects(sh.LineString(p))],
        "buildings": [p for p in built if poly.intersects(sh.Polygon(p))],
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pbf")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    data = json.dumps(extract(args.pbf), separators=(",", ":"))
    dest = Path(__file__).with_name("plan.json")
    if args.check:
        assert data == dest.read_text()
    else:
        dest.write_text(data)
