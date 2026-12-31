"""Find exposed wall segments and floor levels of the unmodified 0.68 stack."""

import csv
import json
import re
import struct
import sys
import zlib
from collections import Counter
from pathlib import Path

import numpy as np
import shapely as s
from paris_est68.trees import GroundQuery
from paris_halles import VERTEX, Overlay, nearby
from survey import STREETS

BOX = (5460, -1750, 7860, 1080)


def prior(root):
    txt = (Path(__file__).resolve().parents[2] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        txt[
            txt.index("districtFiles") : txt.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    return Overlay(root, names[: names.index("lointain.ikh") + 1])


def rows(root, patch):
    for i, k, d, size, b, q in nearby(root, BOX, include_relief=False):
        if i not in patch.claimed and k in (0, 1, 3):
            yield k, q
    for source in (root / "faubourg.ikh", root / "belleville.ikh"):
        with source.open("rb") as f:
            n = struct.unpack("<4sII", f.read(12))[-1]
            for idx, a, b, k, d, count, size, *bounds in struct.iter_unpack(
                "<7I6f", f.read(52 * n)
            ):
                if k == 3:
                    yield (
                        k,
                        np.frombuffer(zlib.decompress(f.read(size)), "<f4").reshape(
                            count, 9
                        ),
                    )
                else:
                    f.seek(size, 1)
    for k, table in enumerate([patch.ground, patch.structures]):
        for i, (src, offset, n, size, b) in table.items():
            x, _y, z, a, _h, f = b
            if a < BOX[0] or f < BOX[1] or x > BOX[2] or z > BOX[3]:
                continue
            with src.open("rb") as fp:
                fp.seek(offset)
                q = np.frombuffer(zlib.decompress(fp.read(size)), VERTEX).reshape(n, 3)
            yield k, q


def roads(folder):
    lines, pts, cross = json.loads((folder / "roads.json").read_text())
    ways = [
        (s.LineString(r), n, t, lanes, i)
        for r, n, t, lanes, i in lines
        if n in STREETS and t not in ("cycleway", "service")
    ]
    return ways, pts, cross


def extract(root, folder):
    patch = prior(root)
    ground, trees, walls = [], [], []
    for k, q in rows(root, patch):
        if k == 0:
            ground.append(q)
        if k == 3:
            trees.append(q[:, :3].copy())
        if k == 1:
            w = q[(q["id"][:, 0] == 15) & (q["p"][:, 0, 1] == q["p"][:, 1, 1])]
            if len(w):
                walls.append(w.copy())
    ground = GroundQuery(ground)
    w = np.concatenate(walls)
    np.savez(
        folder / "ground.npz",
        **{
            f"{i}_{j}": np.column_stack((a, b, c, det))
            for (i, j), (a, b, c, det) in ground.by_cell.items()
        },
    )
    np.save(folder / "trees.npy", np.concatenate(trees))
    print("base", patch.base, "raw", len(w))
    a, b = w["p"][:, 0, ::2].astype(float), w["p"][:, 1, ::2].astype(float)
    lengths = np.linalg.norm(b - a, axis=1)
    ok = (lengths > 0.15) & (w["p"][:, 2, 1] - w["p"][:, 0, 1] > 2)
    a, b, w, lengths = a[ok], b[ok], w[ok], lengths[ok]
    np.save(folder / "walls.npy", np.stack([a, b], axis=1))
    all_walls = s.STRtree(s.linestrings(np.stack([a, b], axis=1)))
    ways, _, _ = roads(folder)
    axes = s.STRtree([line for line, n, *_ in ways])
    mid = (a + b) * 0.5
    i, j = axes.query_nearest(s.points(mid), max_distance=21, all_matches=False)
    tip = s.get_coordinates(
        s.get_point(s.shortest_line(s.points(mid[i]), axes.geometries[j]), 1)
    )
    v = tip - mid[i]
    n = (b[i] - a[i])[:, ::-1] * [-1, 1] / lengths[i, None]
    d = (n * v).sum(axis=1)
    keep = (
        (d > 2.91)
        & (d > 0.93 * np.linalg.norm(v, axis=1))
        & (lengths[i] >= 4.25)
        & (lengths[i] <= 76)
    )
    i, j, n, d = i[keep], j[keep], n[keep], d[keep]
    visible = np.ones(len(i), bool)
    for fraction in (0.12, 0.50, 0.88):
        p = a[i] + (b[i] - a[i]) * fraction
        probes = s.linestrings(np.stack([p + n * 0.025, p + n * d[:, None]], axis=1))
        hidden, _ = all_walls.query(probes, predicate="intersects")
        visible[hidden] = False
    counts = Counter()
    with (folder / "faces.csv").open("w", newline="") as fp:
        out = csv.writer(fp)
        out.writerow(
            [
                "x0",
                "z0",
                "x1",
                "z1",
                "nx",
                "nz",
                "h0",
                "h1",
                "haut",
                "nom",
                "style",
                "etages",
                "baies",
                "base",
                "distance",
                "compatible",
            ]
        )
        for idx, r, normal, dist in zip(i[visible], j[visible], n[visible], d[visible]):
            p, q = a[idx], b[idx]
            name = ways[r][1]
            if dist > (18.2 if name.startswith(("Boulevard", "Avenue")) else 14.5):
                continue
            lo, hi = w["p"][idx, (0, 2), 1].astype(float)
            uv = w["uv"][idx].astype(float)
            floors = uv[2, 1]
            if floors <= 0 or uv[0, 1] >= floors:
                continue
            base = hi - floors * (hi - lo) / (floors - uv[0, 1])
            h0 = ground.height(*(p + normal * 0.42))
            h1 = ground.height(*(q + normal * 0.42))
            if min(h0, h1) < 0.0 or hi - max(h0, h1) < 4.2:
                continue
            compatible = (
                abs(h1 - h0) < 1.9 and abs((h0 + h1) / 2 - base) < 1.6 and floors >= 2
            )
            out.writerow(
                [
                    *p,
                    *q,
                    *normal,
                    h0,
                    h1,
                    hi,
                    name,
                    w["tag"][idx, 0],
                    floors,
                    uv[1, 0],
                    base,
                    dist,
                    int(compatible),
                ]
            )
            counts[name] += 1
    print(counts, sum(counts.values()))
    for x, z in [
        (6314, -890.4),
        (6471, -945.53),
        (6523, -963.9),
        (6008, 313.82),
        (6099, 264.46),
        (6350, 115.1),
        (7143, 429.2),
        (6199, 621),
        (6413, -241.26),
        (5870, -868),
    ]:
        print(x, z, ground.height(x, z))


if __name__ == "__main__":
    extract(*map(Path, sys.argv[1:]))
