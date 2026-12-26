"""Fit market stalls to public street walls in the actual game mesh."""

import argparse
import json
import re
import subprocess
from collections import Counter
from pathlib import Path

import numpy as np
import shapely as sh
from paris_lieux_culturels import SITES
from paris_sentier_releve import MAIN, PATH

ROOT = Path(__file__).resolve().parents[1]
OUT = Path(__file__).with_name("paris_sentier_etals.json")


def samples(roads):
    for way, name, kind, points in roads:
        line = sh.LineString(points)
        if (
            way == 146715473
            or line.length < 6
            or kind in ("primary", "service")
            or (kind == "secondary" and name not in MAIN)
        ):
            continue
        for s in np.arange(2.4, line.length - 2.2, 1.18 if name in MAIN else 2.45):
            p = line.interpolate(s)
            d = np.subtract(
                line.interpolate(s + 0.7).coords[0], line.interpolate(s - 0.7).coords[0]
            )
            d = d[::-1] * [-1, 1] / np.linalg.norm(d)
            for k in (-1, 1):
                yield (way, name, kind, p.x, p.y, *d * k)


def walls(rows, probe):
    lines = "".join(
        f"{i} {x} {z} {u} {v}\n" for i, (_, _, _, x, z, u, v) in enumerate(rows)
    )
    results = subprocess.run(
        [probe], input=lines, text=True, capture_output=True, check=True
    )
    for line in results.stdout.splitlines():
        if line.startswith("wall "):
            _, idx, *values = line.split()
            yield (*rows[int(idx)], *map(float, values))


def fronts():
    for line in (
        (ROOT / "src/storefront_data.inc")
        .read_text()
        .split("Front perth")[0]
        .splitlines()
    ):
        if "// n" not in line:
            continue
        x, _y, z, nx, _, nz = map(
            float, re.findall(r"([-0-9.]+)f", line.split("Type::")[0])
        )
        if 3740 < x < 4450 and -1640 < z < -640:
            yield (
                int(line.split("// n")[1].split()[0]),
                x,
                z,
                nx,
                nz,
                "true}" in line,
                line.split("Type::")[1].split(",")[0],
            )


def reserved():
    """Keep automatic market furniture and enamel plates off named venues."""
    for name, (_, center, normal, width) in SITES.items():
        axis = np.array(normal)
        half = axis[::-1] * [-1, 1] * (width * 0.5 + 0.15)
        depth = 1.85 if name in ("max", "nouveautes") else 1.15
        yield sh.Polygon(
            [
                center + k * half + t * axis
                for k, t in ((-1, -0.1), (1, -0.1), (1, depth), (-1, depth))
            ]
        )


def layout(rows, shops, circuits):
    # The walker's capsule already includes its turns. Leave space for a bag.
    paths = [
        sh.LineString([(x, z), (u, v)]).buffer(r + 0.55) for x, z, u, v, r in circuits
    ]
    avoid = sh.STRtree([*paths, *reserved()])
    places = np.array([p[1:3] for p in shops])
    existing = list(fronts())
    old = np.array([p[1:3] for p in existing])
    occupied = []
    picked = []
    options = []
    for j, (way, name, road, c, d, ax, az, x, y, z, nx, nz, width, clear) in enumerate(
        rows
    ):
        if (x - 4219) ** 2 + (z + 1115) ** 2 < 105 or (x - 4231) ** 2 + (
            z + 1119
        ) ** 2 < 58:
            continue
        axis = np.array([nx, nz])
        side = np.array([-nz, nx])
        pos = np.array([x, z])
        i = np.argmin(((old - pos) ** 2).sum(1))
        osm_id, _fx, _fz, ux, uz, terrace, shop = existing[i]
        gap = np.linalg.norm(old[i] - pos)
        full = bool(gap > 5.56)
        if not full:
            if (
                gap > 0.61
                or terrace
                or shop == "Books"
                or nx * ux + nz * uz < 0.998
                or width < 4.4
            ):
                continue
            kind = {
                "Kitchen": "bistrot",
                "Cafe": "bistrot",
                "Bakery": "boulangerie",
                "Flowers": "fleurs",
            }[shop]
            if osm_id == 1679367439:
                kind = "patisserie"
            pos = old[i] + axis * 0.28
            width = min(3.92, width - 2 * gap)
            clear -= 0.28
            key = osm_id
            merit = 12
        else:
            width = min(width - 0.09, 4.94)
            if width < 2.4:
                continue
            offsets = places - pos
            norm = offsets @ axis
            lateral = offsets @ side
            dist = np.hypot(norm, 0.94 * lateral)
            k = np.argmin(dist)
            found = dist[k] < 6.3 and norm[k] < 1.6
            key = shops[k][0] if found else None
            kind = shops[k][-1] if found else None
            merit = (
                3.0 * (found and kind != "bistrot")
                + 1.6 * found
                - 0.11 * min(8, dist[k])
            )
        # Respect the kerb, street and cycle lane. The secondary road north
        # of Réaumur is not part of the pedestrian precinct.
        limit = {
            "pedestrian": 2.37,
            "living_street": 3.38,
            "residential": 3.28,
            "unclassified": 3.28,
            "tertiary": 4.3,
            "secondary": 5.3,
        }[road]
        if name == "Rue Montmartre" and road == "living_street":
            limit = 5.52
        outward = (np.array([c, d]) - pos) @ axis
        if outward > 10.9 or outward < limit + 0.99:
            continue
        width = round(width, 2)
        depth = min(
            clear - 0.04, outward - limit, 1.56 if road == "pedestrian" else 1.36
        )
        if depth < 0.98:
            continue
        if kind == "bistrot" and depth < 1.26:
            continue
        if name not in MAIN and road != "pedestrian" and not key:
            continue
        if abs(x - 4268) < 35 and z < -1482:
            continue  # Rex entrance
        if name == "Rue Montmartre" and z > -707:
            continue  # church
        seed = (way * 3571 + int(abs(x) * 100) + int(abs(z) * 10) * 107) % 100003
        merit += 0.53 * width + depth + (0.67 if name in MAIN else 0)
        options.append(
            (
                -merit,
                j,
                way,
                name,
                road,
                key,
                kind,
                pos,
                axis,
                side,
                width,
                depth,
                full,
                seed,
            )
        )

    seen = set()
    for (
        _,
        j,
        way,
        name,
        road,
        key,
        kind,
        pos,
        axis,
        side,
        width,
        depth,
        full,
        seed,
    ) in sorted(options):
        # Keep the northern pedestrian turn onto the boulevards clear.
        if key == 1465462980:
            continue
        if key and key in seen:
            continue
        if key is None:
            palette = [
                "bistrot",
                "primeur",
                "boulangerie",
                "fleurs",
                "fromage",
                "poisson",
                "patisserie",
            ]
            if depth < 1.26:
                palette.pop(0)
            kind = palette[(seed // 7) % len(palette)]
        depth = round(min(depth, 1.56 if kind == "bistrot" else 1.39) - 0.006, 2)
        if kind == "bistrot" and depth < 1.25:
            continue
        # Real frontage rhythm, less dense on the northern through roads.
        boundary = sh.Polygon(
            [
                pos + side * v * width * 0.5 + axis * d
                for v, d in ((1, 0), (-1, 0), (-1, depth), (1, depth))
            ]
        )
        if len(avoid.query(boundary, predicate="intersects")):
            continue
        spacing = (
            2.35
            if name in MAIN and road == "pedestrian"
            else 6.7
            if road == "pedestrian"
            else 9.5
        )
        if not full:
            spacing = 0.65
        if any(boundary.distance(other) < spacing for other in occupied):
            continue
        if (
            full
            and kind == "bistrot"
            and any(
                r["full"]
                and r["kind"] == "bistrot"
                and np.linalg.norm(pos - r["at"]) < 19
                for r in picked
            )
        ):
            continue
        if not key and any(
            r["kind"] == kind
            and np.linalg.norm(pos - r["at"]) < (92 if kind == "poisson" else 52)
            for r in picked
        ):
            continue
        occupied.append(boundary)
        seen.add(key)
        picked.append(
            {
                "street": name,
                "way": way,
                "node": key,
                "kind": kind,
                "at": np.round(pos, 4).tolist(),
                "normal": np.round(axis, 8).tolist(),
                "width": width,
                "depth": depth,
                "seed": seed,
                "full": full,
            }
        )
    return sorted(picked, key=lambda q: (q["street"], q["at"]))


def plaques(rows, roads, records):
    """Pick a flat, free return near a junction on each measured street."""
    existing = [p[1:3] for p in fronts()] + [r["at"] for r in records]
    anchors = sh.STRtree(sh.points(existing))
    venues = sh.STRtree(list(reserved()))
    ends = {way: np.array([line[0], line[-1]]) for way, _, _, line in roads}
    chosen = []
    options = []
    for way, name, _, a, b, _, _, x, y, z, nx, nz, width, _ in rows:
        at = np.array([x, z])
        gap = np.linalg.norm(at - existing[anchors.nearest(sh.Point(at))])
        if gap < 3.96 or len(
            venues.query(sh.Point(at), predicate="dwithin", distance=0.56)
        ):
            continue
        dist = np.linalg.norm(ends[way] - [a, b], axis=1).min()
        options.append((dist + 0.14 * (5.3 - width), way, name, x, z, nx, nz))
    for _, way, name, x, z, nx, nz in sorted(options):
        if any(
            np.linalg.norm(np.array([x, z]) - p["at"])
            < (106 if p["street"] == name else 6)
            for p in chosen
        ):
            continue
        chosen.append(
            {
                "street": name,
                "way": way,
                "at": [round(x, 4), round(z, 4)],
                "normal": [round(nx, 8), round(nz, 8)],
            }
        )
    return sorted(chosen, key=lambda r: (r["street"], r["at"]))


def read_walks(path):
    import csv

    with path.open() as f:
        return [
            [float(r[k]) for k in ("x0", "z0", "x1", "z1", "radius")]
            for r in csv.DictReader(f)
        ]


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("probe", type=Path)
    cli.add_argument("walks", type=Path)
    cli.add_argument("--cache", type=Path)
    cli.add_argument("--plaques", type=Path)
    cli.add_argument("--out", type=Path, default=OUT)
    args = cli.parse_args()
    data = json.loads(PATH.read_text())
    if args.cache and args.cache.exists():
        rows = json.loads(args.cache.read_text())
    else:
        rows = list(walls(list(samples(data["roads"])), args.probe.resolve()))
        if args.cache:
            args.cache.write_text(json.dumps(rows))
    records = layout(rows, data["shops"], read_walks(args.walks))
    if args.plaques:
        plates = plaques(rows, data["roads"], records)
        print("Plaques", len(plates), len({p["street"] for p in plates}))
        args.plaques.write_text(json.dumps(plates, ensure_ascii=False, indent=1) + "\n")
    print(
        len(records),
        sum(r["full"] for r in records),
        Counter(r["kind"] for r in records),
    )
    print(Counter(r["street"] for r in records))
    args.out.write_text(json.dumps(records, ensure_ascii=False, indent=1) + "\n")
