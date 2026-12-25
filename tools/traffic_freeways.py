"""Exclude simulated at-grade walks on the mapped freeways around Perth.

The snapshot is used by traffic_controls without GIS dependencies. Audit a
new set of candidate controls against the original OSM extract before baking
SUMO. Only crossing locations change, never the driving circuits.
"""

import argparse
import csv
import math
from pathlib import Path

SNAPSHOT = Path(__file__).with_name("perth_freeways.csv")
TYPES = {"motorway", "motorway_link"}
COLUMNS = ["x_m", "z_m", "way", "road", "name", "distance_m", "angle_deg", "crossing_m"]


def centre(fields):
    if int(fields[0]) not in (2, 3):
        return None
    i = 8 + int(int(fields[4]) != 0xFFFFFFFF)
    x, z, end_x, end_z = map(float, fields[i : i + 4])
    return ((x + end_x) * 0.5, (z + end_z) * 0.5)


def read_snapshot(path=SNAPSHOT):
    with path.open(encoding="utf-8") as src:
        return [(float(r["x_m"]), float(r["z_m"])) for r in csv.DictReader(src)]


def excluded(pos, points):
    # The table describes specific crossings, not a blanket zone around a road.
    return pos is not None and any(math.dist(pos, p) < 1.0 for p in points)


def strip(data, points):
    header, *rows = data.splitlines()
    magic, count, size = header.split()
    if magic != "IKJ1" or int(size) != len(rows):
        raise ValueError("Invalid control header")
    bad = [i for i, row in enumerate(rows) if excluded(centre(row.split()), points)]
    # Site ID is a pedestrian seed. Fill only the holes, retaining the ID of
    # every other crossing in the live prefix, including the Walcott replay.
    end = len(rows) - len(bad)
    holes = [i for i in bad if i < end]
    tail = [i for i in range(end, len(rows)) if i not in bad]
    for dst, src in zip(holes, tail, strict=True):
        rows[dst] = rows[src]
    return "\n".join([f"IKJ1 {count} {end}", *rows[:end], ""])


def survey(data, pbf):
    import osmium
    import shapely as sh
    from furniture import ROADS, project

    project_point = project("perth")
    roads = []
    walks = []
    road_types = ROADS | TYPES | {"trunk", "trunk_link", "primary_link", "secondary_link", "tertiary_link"}
    tags = [("highway", name) for name in sorted(road_types | {"crossing"})]
    tags += [("crossing", "marked"), ("crossing", "traffic_signals"), ("footway", "crossing")]
    objects = osmium.FileProcessor(str(pbf), osmium.osm.NODE | osmium.osm.WAY)
    for obj in objects.with_locations().with_filter(osmium.filter.TagFilter(*tags)):
        if obj.tags.get("layer", "0") != "0" or "bridge" in obj.tags or "tunnel" in obj.tags:
            continue
        category = obj.tags.get("highway", "")
        if obj.is_node():
            if category == "crossing" or obj.tags.get("crossing") in {"traffic_signals", "marked"}:
                walks.append(sh.Point(*project_point(obj.lon, obj.lat)))
            continue
        if not obj.is_way() or len(obj.nodes) < 2 or not all(n.location.valid() for n in obj.nodes):
            continue
        line = sh.LineString([project_point(n.lon, n.lat) for n in obj.nodes])
        if obj.tags.get("footway") == "crossing":
            walks.append(line)
        elif category in road_types:
            roads.append((line, obj.id, category, obj.tags.get("name", "")))
    if not walks or not any(r[2] == "motorway" for r in roads):
        raise ValueError("Missing Perth roads or walks")
    network = sh.STRtree([r[0] for r in roads])
    pedestrians = sh.STRtree(walks)
    for row in data.splitlines()[1:]:
        fields = row.split()
        xy = centre(fields)
        if xy is None:
            continue
        p = sh.Point(*xy)
        idx = 8 + int(int(fields[4]) != 0xFFFFFFFF)
        cross = math.atan2(float(fields[idx + 1]) - p.y, float(fields[idx]) - p.x)
        matches = []
        for j in network.query(p, "dwithin", distance=11.0):
            line, way, category, name = roads[j]
            t = line.project(p)
            a = line.interpolate(max(0.0, t - 3.0))
            b = line.interpolate(min(line.length, t + 3.0))
            road = math.atan2(b.y - a.y, b.x - a.x)
            deviation = math.degrees(abs(math.remainder(road - cross - math.pi / 2, math.pi)))
            if deviation < 30:
                matches.append((p.distance(line), way, category, name, deviation))
        if not matches or any(m[2] not in TYPES for m in matches):
            continue
        distance, way, category, name, deviation = min(matches)
        clearance = p.distance(walks[pedestrians.nearest(p)])
        if distance <= 7.0 and clearance > 20.0:
            yield [
                f"{p.x:.5f}",
                f"{p.y:.5f}",
                way,
                category,
                name,
                f"{distance:.2f}",
                f"{deviation:.2f}",
                f"{clearance:.1f}",
            ]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--pbf", type=Path)
    parser.add_argument("--audit", type=Path)
    args = parser.parse_args()
    if bool(args.pbf) != bool(args.audit):
        parser.error("--pbf and --audit are used together")
    data = args.input.read_text()
    if args.pbf:
        rows = list(survey(data, args.pbf))
        with args.audit.open("x", encoding="utf-8", newline="") as out:
            w = csv.writer(out, lineterminator="\n")
            w.writerow(COLUMNS)
            w.writerows(rows)
        points = read_snapshot(args.audit)
    else:
        points = read_snapshot()
    checked = strip(data, points)
    with args.output.open("x") as out:
        out.write(checked)
    print("Removed", len(data.splitlines()) - len(checked.splitlines()), "Perth crossings")


if __name__ == "__main__":
    main()
