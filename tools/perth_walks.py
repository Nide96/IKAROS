"""Relocate Perth pavement loops away from unserved motorway shoulders.

Bake with the same OSM snapshot as furniture.py. Reapplying the resulting
table to the original terrain candidates does not need GIS packages.
"""

import argparse
import csv
import math
from pathlib import Path

TABLE = Path(__file__).with_name("perth_walks.csv")
COUNT = 3200
FIELDS = ["id", "old_x", "old_z", "candidate", "new_x", "new_z"]


def apply(routes, table=TABLE):
    def check(i, x, z):
        if not 0 <= i < len(routes):
            raise ValueError(f"Unknown Perth walk {i}")
        point = routes[i][2][0]
        if math.hypot(float(point[0]) - float(x), float(point[2]) - float(z)) > 0.1:
            raise ValueError(f"Perth walk {i} has changed, rerun the OSM audit")

    out = list(routes[:COUNT])
    seen, moved = set(), set()
    with table.open(encoding="utf-8") as src:
        for record in csv.DictReader(src):
            new = int(record["candidate"])
            if new < COUNT or new in seen:
                raise ValueError("Invalid replacement path")
            check(new, record["new_x"], record["new_z"])
            seen.add(new)
            if record["id"]:
                old = int(record["id"])
                if not 0 <= old < COUNT or old in moved:
                    raise ValueError("Invalid original path")
                check(old, record["old_x"], record["old_z"])
                moved.add(old)
                out[old] = routes[new]
            else:
                out.append(routes[new])
    if sum(len(routes[i][2]) for i in moved) != sum(len(routes[i][2]) for i in seen):
        raise ValueError("Perth pedestrian count changed")
    return out


def survey(pbf, routes, assets):
    import osmium
    import shapely as sh
    from furniture import AREAS, project
    from traffic_controls import load

    point = project("perth")
    motorway, other = [], []
    objects = osmium.FileProcessor(str(pbf), osmium.osm.NODE | osmium.osm.WAY)
    for way in objects.with_locations().with_filter(osmium.filter.KeyFilter("highway")):
        if not way.is_way() or len(way.nodes) < 2 or not all(n.location.valid() for n in way.nodes):
            continue
        target = other
        if way.tags["highway"] in {"motorway", "motorway_link"}:
            if way.tags.get("layer", "0") != "0" or "bridge" in way.tags or "tunnel" in way.tags:
                continue
            target = motorway
        target.append(sh.LineString([point(n.lon, n.lat) for n in way.nodes]))
    if not motorway or not other:
        raise ValueError("Expected the Perth OSM extract")
    freeways, streets = sh.STRtree(motorway), sh.STRtree(other)

    def distance(tree, geom):
        return sh.distance(geom, tree.geometries.take(tree.nearest(geom)))

    lines = [sh.LineString(q[:, [0, 2]]) for _, _, q in routes]
    removed = []
    for i, line in enumerate(lines[:COUNT]):
        if distance(freeways, line) >= 12 or distance(streets, line) <= 12:
            continue
        d = distance(freeways, sh.points(line.coords))
        if (d < 12).mean() > 0.70 and d.max() < 15:
            removed.append(i)

    # Keep away from launch areas with hand-authored promenades, existing
    # crossings, moving cars, other walks and the replacement loops themselves.
    reserved = [
        sh.box(x - w - 20, z - h - 20, x + w + 20, z + h + 20)
        for x, z, w, h in AREAS["perth"].values()
    ]
    for row in (assets / "junctions.ikj").read_text().splitlines()[1:]:
        data = row.split()
        if int(data[0]) in (2, 3):
            start = 8 + int(int(data[4]) != 0xFFFFFFFF)
            x, z, u, v = map(float, data[start : start + 4])
            reserved.append(sh.LineString([(x, z), (u, v)]))
    occupied = sh.STRtree(reserved + lines[:COUNT])
    tracks, _, parked = load(assets / "traffic.ikt")
    cars = sh.STRtree([sh.LinearRing(q[:, [0, 2]]) for q in tracks] + [sh.Point(q[0], q[2]) for q in parked])
    candidates = []
    for i, line in enumerate(lines[COUNT:], COUNT):
        if (distance(freeways, line) > 18 and distance(occupied, line) > 3
                and distance(cars, line) > 3.5 and distance(streets, sh.points(line.coords)).max() < 8):
            candidates.append(i)

    # Retain the indices of every unaffected loop. One person is assigned
    # per 32 samples. Shorter replacements can require extra paths nearby.
    centres = [line.centroid for line in lines]
    def coords(j):
        return [f"{float(routes[j][2][0, k]):.3f}" for k in (0, 2)]

    selected = []
    nearest = {i: min(centres[i].distance(centres[j]) for j in removed) for i in candidates} if removed else {}
    left = sum(len(routes[i][2]) // 32 for i in removed)
    while left:
        old = removed[len(selected)] if len(selected) < len(removed) else None

        def rank(i):
            return (centres[i].distance(centres[old]) if old is not None else nearest[i]), i

        for i in sorted(candidates, key=rank):
            size = len(routes[i][2]) // 32
            if left < size or left - size == 1 or any(lines[i].distance(lines[j]) < 3 for j in selected):
                continue
            selected.append(i)
            candidates.remove(i)
            left -= size
            yield [*([old, *coords(old)] if old is not None else ["", "", ""]), i, *coords(i)]
            break
        else:
            raise ValueError("Not enough replacement paths")
    if len(selected) < len(removed):
        raise ValueError("Not all original paths replaced")


def main():
    import contourpy
    import perth_traffic as p

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--pbf", type=Path)
    parser.add_argument("--audit", type=Path)
    args = parser.parse_args()
    if bool(args.pbf) != bool(args.audit):
        parser.error("--pbf and --audit are used together")
    if args.out.exists():
        parser.error("Choose a new output path")
    p.data = p.atlas()
    p.grid = contourpy.contour_generator(z=p.data[864:-864, 864:-864, 0])
    _, cars = p.original_lanes()
    paths = p.sidewalks(args.probe.resolve(), list(p.strips(p.contours(0.55))), cars)
    if args.pbf:
        rows = list(survey(args.pbf, paths, p.ASSETS))
        with args.audit.open("x", encoding="utf-8", newline="") as out:
            writer = csv.writer(out, lineterminator="\n")
            writer.writerow(FIELDS)
            writer.writerows(rows)
    p.save(args.out, apply(paths, args.audit or TABLE))


if __name__ == "__main__":
    main()
