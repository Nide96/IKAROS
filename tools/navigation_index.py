"""Bake the surveyed Paris streets into a compact, dependency-free flight index.

From the development root:
python3 tools/navigation_index.py captures/paris100/Paris-urbanisation.html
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


def playable(a, b):
    # src/paris.hpp::parisBoundary. Inset by two metres before rounding
    # to the survey's whole-metre precision. Check against the engine in C++.
    x, z = a
    dx, dz = b[0] - x, b[1] - z
    if not dx and not dz:
        return
    spans = [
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
    if not (0 <= x < 16384 and 0 <= z < 8192):
        raise ValueError(point)
    bits = x | (z << 14)
    return "".join(chr(48 + ((bits >> shift) & 63)) for shift in range(0, 30, 6))


def key(name):
    folded = unicodedata.normalize("NFD", name.lower().replace("œ", "oe"))
    return re.sub("[^a-z0-9]", "", folded)


def bake(source):
    raw = source.read_text(encoding="utf-8")
    data = json.JSONDecoder().raw_decode(raw.split("const { base, vol, pts, cover } = ", 1)[1])[0]
    sites = json.loads(re.sub(r",\s*]", "]", raw.split("const sites = ", 1)[1].split(";", 1)[0]))
    rows = []
    keys = set()
    edges = 0
    for name, lines in sorted(data["base"]["streets"]):
        segments = []
        seen = set()
        for line in lines:
            if len(line) % 2:
                raise ValueError(name)
            points = list(zip(line[::2], line[1::2]))
            for a, b in pairwise(points):
                for start, end in playable(a, b):
                    edge = tuple(sorted((start, end)))
                    if edge not in seen:
                        seen.add(edge)
                        segments.append((start, end))
        if not segments:
            continue
        entry = name + "\t" + encode(centre(segments))
        previous = None
        for start, end in segments:
            if start != previous:
                entry += "." + encode(start)
            entry += encode(end)
            previous = end
        rows.append(entry)
        keys.add(key(name))
        edges += len(segments)

    streets = len(rows)
    # A landmark is a map reference or an approach at a named launch site,
    # never the footprint centre of a building or a guaranteed landing pad.
    sites.extend((n.split(" · ", 1)[-1], x, z) for x, z, n in data["vol"]["starts"])
    for name, x, z in sites:
        if key(name) not in keys:
            rows.append(name + "\t" + encode((x, z)))
            keys.add(key(name))

    yield "// Generated by tools/navigation_index.py from Paris-urbanisation.html."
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
    args.add_argument(
        "--out", type=Path, default=Path(__file__).resolve().parents[1] / "src/navigation_data.inc"
    )
    options = args.parse_args()
    options.out.write_text("\n".join(bake(options.map)) + "\n", encoding="utf-8")
