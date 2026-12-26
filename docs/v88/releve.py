"""Contrôler le relief des axes de rue dans le jeu, sans assimiler un signal à une erreur."""

import csv
import math
import json
import subprocess
import sys
from collections import Counter
from itertools import pairwise

import osmium
import pyproj
import shapely as sh

DISTRICTS = {20727: 1, 9542: 2, 20742: 3, 9528: 10}
KINDS = {
    "pedestrian",
    "living_street",
    "residential",
    "unclassified",
    "tertiary",
    "primary",
    "secondary",
    "footway",
}


def sample(pbf):
    # Coordonnées des voies et limites © contributeurs OpenStreetMap, ODbL 1.0.
    proj = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)
    borders = {}
    for rel in osmium.FileProcessor(pbf, osmium.osm.RELATION):
        if rel.id in DISTRICTS:
            for m in rel.members:
                if m.type == "w" and m.role == "outer":
                    borders.setdefault(m.ref, []).append(DISTRICTS[rel.id])
    edges = {k: [] for k in DISTRICTS.values()}
    roads = []
    for way in (
        osmium.FileProcessor(pbf)
        .with_locations()
        .with_filter(osmium.filter.EntityFilter(osmium.osm.WAY))
    ):
        tags = way.tags
        kind = tags.get("highway")
        if way.id not in borders and (
            kind not in KINDS
            or not tags.get("name")
            or any(
                tags.get(k, "no") != "no"
                for k in ("bridge", "tunnel", "area", "indoor")
            )
            or tags.get("layer", "0") != "0"
            or tags.get("access") in ("private", "no")
        ):
            continue
        if any(not n.location.valid() for n in way.nodes):
            continue  # Extrait OSM découpé en périphérie de Paris.
        coords = [proj.transform(n.lon, n.lat) for n in way.nodes]
        line = [(x - 647900, 6862100 - y) for x, y in coords]
        if way.id in borders:
            for district in borders[way.id]:
                edges[district].append(sh.LineString(line))
        else:
            roads.append((way.id, tags["name"], kind, line))
    print("Limites", len(borders), {k: len(v) for k, v in edges.items()}, len(roads))
    areas = {k: sh.union_all(sh.get_parts(sh.polygonize(e))) for k, e in edges.items()}
    for shape in areas.values():
        if shape.area < 8e5:
            raise ValueError("Limites d’arrondissement incomplètes")
        sh.prepare(shape)
    for way, name, kind, line in roads:
        for a, b in pairwise(line):
            length = math.dist(a, b)
            if length < 2:
                continue
            dx, dz = [(q - p) / length for p, q in zip(a, b)]
            count = math.ceil(length / 3)
            for i in range(count):
                t = 1 + (length - 2) * i / (count - 1) if count > 1 else length / 2
                x, z = a[0] + t * dx, a[1] + t * dz
                for district, shape in areas.items():
                    if sh.contains_xy(shape, x, z):
                        yield district, name, way, kind, x, z, dx, dz
                        break


def main(pbf, probe, dest, points=None):
    rows = sorted(sample(pbf), key=lambda r: (r[4] // 100, r[5] // 100))
    print("Stations", Counter(row[0] for row in rows))
    data = "".join(
        f"{i} {x} {z} {dx} {dz}\n" for i, (*_, x, z, dx, dz) in enumerate(rows)
    )
    run = subprocess.run(
        [probe], text=True, input=data, capture_output=True, check=True
    )
    print(run.stderr.strip())
    hits = Counter()
    missing = Counter()
    contacts = Counter()
    seen = 0
    samples = []
    with open(dest, "w", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        writer.writerow(
            [
                "arr",
                "rue",
                "osm",
                "type",
                "x",
                "z",
                "axe_2m",
                "travers_2m",
                "sol",
                "contact",
            ]
        )
        for line in run.stdout.splitlines():
            if not line.startswith("sol "):
                continue
            _, idx, *values = line.split()
            assert int(idx) == seen
            seen += 1
            d, name, way, kind, x, z, dx, dz = rows[int(idx)]
            if points:
                samples.append(
                    [
                        d,
                        *[round(v, 1) for v in (x - dx, z - dz, x + dx, z + dz)],
                        int(-999 in map(float, values)),
                    ]
                )
            a, h, b, l, r, hit = map(float, values)
            if min(a, h, b, l, r) == -999:
                missing[d] += 1
                continue
            along, cross = abs(b - a), max(abs(l - h), abs(r - h))
            if hit:
                contacts[d] += 1
            if hit or along >= 0.30 or cross >= 0.45:
                hits[d] += 1
                writer.writerow(
                    [
                        d,
                        name,
                        way,
                        kind,
                        round(x, 2),
                        round(z, 2),
                        round(along, 3),
                        round(cross, 3),
                        h,
                        int(hit),
                    ]
                )
    assert seen == len(rows) and seen > 0
    if points:
        with open(points, "w") as stream:
            json.dump(samples, stream, separators=(",", ":"))
    print("Contacts", contacts)
    print("À examiner", hits, "Incomplets (exclus)", missing)


if __name__ == "__main__":
    main(*sys.argv[1:])
