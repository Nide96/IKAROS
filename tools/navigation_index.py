"""Bake the surveyed Paris streets into a compact, dependency-free flight index.

From the development root:
python3 tools/navigation_index.py .work/rues100/base.json --east .work/phase3-023/furniture/paris.osm.pbf
The eastern and northern supplements require pyosmium and pyproj. IDs come
from the 0.68.4 catalogue in the checked-in index. Rebuilding is idempotent.
The generated file ships with the source. The offline game needs no HTML,
Python runtime or network connection. Map data © OpenStreetMap contributors,
ODbL 1.0, https://www.openstreetmap.org/copyright.
"""

import argparse
import json
import math
import re
import unicodedata
from itertools import pairwise
from pathlib import Path


def circle(x, z, dx, dz, cx, cz, radius):
    """Parameter interval of the original segment inside a disk."""
    x, z = x - cx, z - cz
    length2 = dx * dx + dz * dz
    dot = x * dx + z * dz
    det = dot * dot - length2 * (x * x + z * z - radius * radius)
    if det >= 0:
        yield (-dot - math.sqrt(det)) / length2, (-dot + math.sqrt(det)) / length2


def capsule(x, z, dx, dz, a, b, radius):
    for centre in (a, b):
        yield from circle(x, z, dx, dz, *centre, radius)
    length = math.dist(a, b)
    ux, uz = (b[0] - a[0]) / length, (b[1] - a[1]) / length
    x, z = x - a[0], z - a[1]
    lo, hi = 0.0, 1.0
    for p, d, left, right in (
        (x * ux + z * uz, dx * ux + dz * uz, 0, length),
        (z * ux - x * uz, dz * ux - dx * uz, -radius, radius),
    ):
        if abs(d) < 1e-10:
            if not left <= p <= right:
                return
        else:
            t, u = sorted(((left - p) / d, (right - p) / d))
            lo, hi = max(lo, t), min(hi, u)
    if lo < hi:
        yield lo, hi


# Same clockwise hull as parisEast in src/paris.hpp. Clip against the
# polygon and its ten rounded sides, leaving 2 m before metre quantization.
HULL = [(6230, -1730), (5520, -1470), (5660, 1270), (6170, 1670), (7640, 1670),
        (7960, 1230), (8100, -350), (7990, -900), (7350, -1520), (6900, -1660)]


NORTH = [(2910, -4360), (2910, -3380), (4480, -1230), (5580, -1140),
         (5520, -2730), (5120, -3860), (4885.925, -4430), (3150, -4430)]


def rounded_north(x, z, dx, dz):
    if (max(x, x + dx) < 2730 or min(x, x + dx) > 5760 or
            min(z, z + dz) > -960 or max(z, z + dz) < -4610):
        return
    yield from rounded(x, z, dx, dz, NORTH, 178)


def rounded_east(x, z, dx, dz):
    if (max(x, x + dx) < 5270 or min(x, x + dx) > 8350 or
            min(z, z + dz) > 1920 or max(z, z + dz) < -1980):
        return
    yield from rounded(x, z, dx, dz, HULL, 248)


def rounded(x, z, dx, dz, hull, radius):
    lo, hi = 0., 1.
    for a, b in pairwise(hull + hull[:1]):
        yield from capsule(x, z, dx, dz, a, b, radius)
        nx, nz = a[1] - b[1], b[0] - a[0]
        along = nx * dx + nz * dz
        distance = nx * (x - a[0]) + nz * (z - a[1])
        if along > 0:
            hi = min(hi, -distance / along)
        elif along < 0:
            lo = max(lo, -distance / along)
        elif distance > 0:
            hi = -1.
    if lo < hi:
        yield lo, hi


def playable(a, b):
    # src/paris.hpp::parisBoundary. Inset by two metres before rounding
    # to the survey's whole-metre precision. Check against the engine in C++.
    x, z = a
    dx, dz = b[0] - x, b[1] - z
    if not dx and not dz:
        return
    spans = [
        *rounded_east(x, z, dx, dz),
        *rounded_north(x, z, dx, dz),
        *circle(x, z, dx, dz, 2048, 0, 3998),
        *capsule(x, z, dx, dz, (5650, 676), (7610, 995), 483),
        *capsule(x, z, dx, dz, (5500, -2780), (5500, -1500), 602),
    ]
    merged = []
    for lo, hi in sorted(spans):
        lo, hi = max(lo, 0), min(hi, 1)
        if lo >= hi:
            continue
        if merged and merged[-1][1] >= lo:
            merged[-1][1] = max(merged[-1][1], hi)
        else:
            merged.append([lo, hi])
    for lo, hi in merged:
        edge = [(round(x + t * dx), round(z + t * dz)) for t in (lo, hi)]
        if edge[0] != edge[1]:
            yield edge


def centre(segments):
    # Select a point ON the street, even on bends, split carriageways,
    # roundabouts, and roads with several disjoint portions of the same name.
    total = sum(math.dist(a, b) for a, b in segments)
    x, z = (sum((a[i] + b[i]) * math.dist(a, b) for a, b in segments) / (2 * total) for i in range(2))

    def project(a, b):
        dx, dz = b[0] - a[0], b[1] - a[1]
        t = ((x - a[0]) * dx + (z - a[1]) * dz) / (dx * dx + dz * dz)
        t = min(1.0, max(0.0, t))
        return a[0] + dx * t, a[1] + dz * t

    return min((project(a, b) for a, b in segments), key=lambda p: math.dist((x, z), p))


def encode(point):
    # Five printable six-bit digits per pair, in increasing significance.
    x, z = round(point[0]) + 2048, round(point[1]) + 4096
    if not (0 <= x < 16384 and -8192 <= z < 8192):
        raise ValueError(point)
    # The spare 14th Z bit now records the sign. Old target bytes stay
    # identical even when the street crosses the -4096 m seam.
    bits = x | ((z & 16383) << 14)
    return "".join(chr(48 + ((bits >> shift) & 63)) for shift in range(0, 30, 6))


def key(name):
    folded = unicodedata.normalize("NFD", name.lower().replace("œ", "oe"))
    return re.sub("[^a-z0-9]", "", folded)


def supplement(path):
    # The earlier survey missed parts of Belleville and Reuilly and
    # stops short of Ney. Switch to the source extract at the old flight
    # limit minus its 2 m inset, to avoid duplicate competing centrelines.
    import osmium
    from pyproj import Transformer

    frame = Transformer.from_crs(4326, 2154, always_xy=True)
    ways = osmium.FileProcessor(str(path), osmium.osm.NODE | osmium.osm.WAY).with_locations()
    ways = ways.with_filter(osmium.filter.KeyFilter("highway"))
    for way in ways:
        if not way.is_way():
            continue
        name = way.tags.get("name")
        if (not name or way.tags.get("area") == "yes" or way.tags.get("access") == "private"
                or way.tags["highway"] in {"construction", "proposed", "motorway", "motorway_link"}
                or way.tags.get("tunnel") == "yes" or len(way.nodes) < 2):
            continue
        first = way.nodes[0].location
        if not first.valid() or not (
            (2.35 < first.lon < 2.45 and 48.80 < first.lat < 48.91)
            or (2.30 < first.lon < 2.38 and 48.88 < first.lat < 48.92)
        ):
            continue
        if not all(n.location.valid() for n in way.nodes):
            continue
        points = []
        for n in way.nodes:
            x, y = frame.transform(n.lon, n.lat)
            points.append((round(x - 647900), round(6862100 - y)))
        for (x, z), (u, v) in pairwise(points):
            east = max(x, u) >= 6144 and (min(z, v) < -1024 or max(z, v) > 1792 or max(x, u) > 8192)
            north = min(z, v) < JOIN and max(z, v) >= -4610 and min(x, u) <= 5410 and max(x, u) >= 2730
            if east or north:
                yield name, [x, z, u, v], north


JOIN = -4038


def joined(line, northern):
    """Split at a single integer ordinate, preserving direction and road IDs."""
    for (x, z), (u, v) in pairwise(zip(line[::2], line[1::2])):
        if min(z, v) < JOIN < max(z, v):
            seam = round(x + (u - x) * (JOIN - z) / (v - z))
            if (z < JOIN) == northern:
                u, v = seam, JOIN
            else:
                x, z = seam, JOIN
        if (min(z, v) < JOIN) == northern:
            yield (x, z), (u, v)


# Only new 0.68 streets. Their geometric centre falls on an unsafe slope
# or an obstruction. The planner still validates the full takeoff volume,
# ground and traffic at 5 m. No geometry, manual point or pad ID changes.
EAST_APPROACHES = {
    "Chemin Denon": (7537, -334),
    "Chemin des Chèvres": (7764, -139),
    "Passage Moulin": (6297, 1363),
    "Passage Ormeaux Grands Champs": (8143, 730),
    "Rue Fernand Raynaud": (7475, -1543),
}


def stitch(segments):
    # The simplified survey can differ from the denser OSM extract by
    # a few metres at the cut. For each carriageway use the endpoint of
    # the shorter (more sensitive to bends) segment as the common node.
    south, north = {}, {}
    for a, b in segments:
        if b[1] == JOIN:
            a, b = b, a
        if a[1] != JOIN or b[1] == JOIN:
            continue
        side = south if b[1] > JOIN else north
        side[a] = math.dist(a, b)
    snap = {}
    for a in north:
        b = min(south, key=lambda p: abs(a[0] - p[0]), default=None)
        if b and abs(a[0] - b[0]) <= 4:
            if north[a] < south[b]:
                snap[b] = a
            else:
                snap[a] = b
    if not snap:
        return segments
    return [(snap.get(a, a), snap.get(b, b)) for a, b in segments]


def bake(source, east, registry):
    raw = source.read_text(encoding="utf-8")
    if source.suffix == ".json":
        data = json.loads(raw)
    else:
        data = json.JSONDecoder().raw_decode(raw.split("const { base, vol, pts, cover } = ", 1)[1])[0]["base"]
    surveyed = {name: [(line, False) for line in lines] for name, lines in data["streets"]}
    for name, line, northern in supplement(east):
        surveyed.setdefault(name, []).append((line, northern))
    # Keep the 0.68.4 catalogue order, including all runs of landmark
    # IDs. Existing street anchors remain stable when their lines grow.
    old = re.findall(r'^(?:R"IKAROS\()?([^\t\n]+)\t(.+)$', registry.read_text(encoding="utf-8"), re.MULTILINE)[:5318]
    if len(old) != 5318 or len({n for n, _ in old}) != 5318:
        raise ValueError("Invalid 0.68.4 street registry")
    records = {}
    edges = 0
    for name, lines in sorted(surveyed.items()):
        segments = []
        seen = set()
        for line, northern in lines:
            if len(line) % 2:
                raise ValueError(name)
            for a, b in joined(line, northern):
                for start, end in playable(a, b):
                    edge = tuple(sorted((start, end)))
                    if edge not in seen:
                        seen.add(edge)
                        segments.append((start, end))
        if not segments:
            continue
        segments = stitch(segments)
        entry = name + "\t" + encode(EAST_APPROACHES.get(name) or centre(segments))
        previous = None
        for start, end in segments:
            if start != previous:
                entry += "." + encode(start)
            entry += encode(end)
            previous = end
        records[name] = entry
        edges += len(segments)

    streets = len(records)
    rows = []
    for name, anchor in old:
        if "." not in anchor:
            rows.append(name + "\t" + anchor)
        else:
            line = records.pop(name).split("\t", 1)[1]
            rows.append(name + "\t" + anchor[:5] + line[5:])
    rows += list(records.values())
    keys = {key(r.split("\t", 1)[0]) for r in rows}
    # OSM entrance nodes 518319022 and 518318991, garden 86602632,
    # theatre 1674922865 and T3b platform nodes 5106253753 and 5106253752.
    for name, x, z in (("Métro Simplon", 4264, -4086),
                       ("Métro Porte de Clignancourt", 4077, -4504),
                       ("Les Jardins du Ruisseau", 3833, -4476),
                       ("Théâtre des Béliers Parisiens", 4024, -4066),
                       ("Tram Angélique Compoint · Porte de Montmartre", 3583, -4530),
                       ("Tram Diane Arbus · Porte des Poissonniers", 4594, -4574)):
        if key(name) in keys:
            raise ValueError(f"Duplicate landmark: {name}")
        rows.append(name + "\t" + encode((x, z)))
    yield "// Generated by tools/navigation_index.py from the Paris survey and OSM extract."
    yield "// © OpenStreetMap contributors, ODbL 1.0. See assets/paris/NOTICE.txt."
    yield "// Names, on-road targets, then period-separated polylines. North is -Z."
    yield f"inline constexpr int streetCount = {streets};"
    yield f"inline constexpr int segmentCount = {edges};"
    yield f"inline constexpr int placeCount = {len(rows)};"
    yield "inline constexpr char mapData[] ="
    for index in range(0, len(rows), 80):
        part = "\n".join(rows[index : index + 80])
        if ')IKAROS"' in part:
            raise ValueError("Invalid literal delimiter")
        yield 'R"IKAROS(' + part + '\n)IKAROS"'
    yield ";"


if __name__ == "__main__":
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("map", type=Path)
    args.add_argument("--east", type=Path, required=True)
    args.add_argument("--registry", type=Path, default=Path(__file__).resolve().parents[1] / "src/navigation_data.inc")
    args.add_argument(
        "--out", type=Path, default=Path(__file__).resolve().parents[1] / "src/navigation_data.inc"
    )
    options = args.parse_args()
    options.out.write_text("\n".join(bake(options.map, options.east, options.registry)) + "\n", encoding="utf-8")
