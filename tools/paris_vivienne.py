"""Vivienne & Colbert. Append only after boulevards.ikh. Survey in docs/v88."""

import argparse
import hashlib
from math import atan2, cos, sin, tau, pi
from pathlib import Path
import re
import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_boulevards import Flashing, cut
from paris_galeries import trim
from paris_guichets_sol import recut
from paris_halles import Overlay, ROOT, VERTEX, nearby

# OSM 220149430, 220149429, 220149427. The Colbert west footway continues
# into the street. End the porch on the measured facade of block 14012.
V = (3644.31, -1011.20), (3676.31, -1102.77), (3625.47, -1120.43)
T = (3660.88, -1058.60), (3690.29, -1047.51)
C = (3616.07, -1019.29), (3642.11, -1089.88), (3612.80, -1100.62)
R = 7.5
J = np.linalg.norm(np.subtract(T[0], V[0]))
L = np.linalg.norm(np.subtract(V[1], V[0]))
D = np.linalg.norm(np.subtract(C[1], C[0]))
NECK = R * cos(pi / 12)
CW = R * sin(pi / 12)
SHA = {
    14012: "c874d5290498115e70004297d6ed561f1c419d7ee88b7ecd83e9c4711e4c484b",
    14013: "52481446916c1c8160494a0599572c228347d8bcf4eeb381945d84ea2278b478",
}


class Hall:
    soffit = 4.46

    def __init__(self, i, pts, start, end, w, lights, front):
        self.i = i
        self.index = 3  # round porch moulding
        self.title = "GALERIE VIVIENNE" if i < 3 else "GALERIE COLBERT"
        self.name = "vivienne" if i < 3 else "colbert"
        self.start, self.end, self.width = start, end, w
        self.fronts = front
        self.lights = lights
        dx, dz = np.subtract(pts[1], pts[0])
        self.frame = Frame(*pts[0], atan2(dz, dx))
        self.world, self.local = self.frame.world, self.frame.local

    def floor(self, u):
        # Seven interpreted risers in front of Jousseaume. The exact same
        # nosings are inserted in the terrain triangulation below.
        if self.i == 0:
            k = np.clip((u - 89.0) / 0.36, 0, 7)
            n = np.floor(k + 1.0e-7)
            return 9.91 - 0.16 * (n + np.clip((k - n) * 45, 0, 1))
        if self.i == 1:
            return 8.79 - 0.06 * np.clip((u - 4) / 49.0, 0, 1)
        if self.i == 2:
            return 9.91 + 0.59 * np.clip((u - 3) / 28.0, 0, 1)
        if self.i == 3:
            return 9.67 - 0.20 * np.clip(u / 67.0, 0, 1)
        return 9.47 - 0.62 * np.clip((u - 8) / 18.28, 0, 1)


def halls():
    return [
        Hall(
            0,
            V,
            -0.035,
            L + 2.35,
            2.35,
            [
                (8.6, 25.1, 18.70, 1.56),
                (36.5, 43.0, 17.92, 1.34),
                (43.8, 84.8, 19.24, 2.04),
                (L - 2.35, L + 2.35, 15.37, 1.19),
            ],
            {0: (-0.035, -0.01484)},
        ),
        Hall(
            1,
            V[1:],
            2.35,
            53.85,
            2.35,
            [(10.4, 43.7, 14.95, 1.09)],
            {1: (53.85, -0.02446)},
        ),
        Hall(
            2, T, 2.35, 31.48, 1.87, [(2.35, 19.05, 17.91, 1.37)], {1: (31.48, 0.00615)}
        ),
        Hall(
            3,
            C,
            0.10,
            D - NECK,
            CW,
            [(8.8, 23.72, 20.78, 1.57), (42.5, D - NECK, 20.84, 1.61)],
            {0: (0.1, -0.00027)},
        ),
        Hall(4, C[1:], NECK, 26.28, CW, [], {1: (26.28, -0.00292)}),
    ]


def carve(m, arcs, lining):
    # Clip the drum first, using a regular dodecagon with two open sides.
    u, v = np.moveaxis(arcs[3].local(m["p"][:, :, ::2]), -1, 0)
    fields = [NECK - (u - D) * cos(t) - v * sin(t) for t in np.arange(12) * tau / 12]
    keys = np.flatnonzero(np.all(np.max(fields, axis=2) >= 0, axis=0))
    if len(keys):
        parts = [
            p for k in keys for p in trim(m[k], [d[k] for d in fields], (lining, 19.12))
        ]
        m = np.concatenate([np.delete(m, keys, axis=0), np.array(parts, dtype=VERTEX)])
    for f in arcs:
        for a, b, y, r in f.lights:
            m = cut(m, f, a, b, f.width, None, (lining, y - r))
        top = max(f.floor(f.start), f.floor(f.end)) + f.soffit + 0.07
        m = cut(m, f, f.start - 0.17, f.end + 0.17, f.width + 0.015, top)
        m = cut(m, f, f.start + 0.24, f.end - 0.24, f.width + 0.51, top - 1.10)
    return m


class Paving:
    def __init__(self, arcs):
        self.arcs = arcs
        self.disk = sh.Point(C[1]).buffer(7.58, quad_segs=12)
        lines = [self.disk.boundary]
        self.rings = []
        self.stars = []

        def medal(p, r):
            self.rings.append((p, r))
            for s in (0.40, 0.52, 0.9, 1):
                lines.append(sh.Point(p).buffer(r * s, quad_segs=6).boundary)
            star = sh.Polygon(
                [
                    p + r * (0.86 if i % 2 else 0.26) * np.array([cos(t), sin(t)])
                    for i, t in enumerate(np.arange(16) * tau / 16)
                ]
            )
            self.stars.append(star)
            lines.append(star.boundary)

        medal(np.array(C[1]), 4.1)
        for f in arcs:
            a, b, w = f.start - 0.16, f.end + 0.16, f.width + 0.10
            f.walk = sh.Polygon(f.world([(a, -w), (a, w), (b, w), (b, -w)]))
            lines.append(f.walk.boundary)
            for s in (-1, 1):
                for v in (1.21, 1.29, 1.53, 1.58):
                    lines.append(sh.LineString(f.world([(a, s * v), (b, s * v)])))
            cuts = [a + 0.27, b - 0.27, (a + b) * 0.5]
            if f.i == 0:
                cuts.extend(
                    89 + 0.36 * i + offset
                    for i in range(7)
                    for offset in (-0.05, 0, 0.008, 0.059)
                )
            for u in cuts:
                lines.append(sh.LineString(f.world([(u, -w), (u, w)])))
            for u in np.arange(f.start + 2.5, f.end - 1.2, 3.8 if f.i < 3 else 5.0):
                if f.i == 0 and 87 < u < 93:
                    continue
                medal(f.world((u, 0)), 1.02 if f.i < 3 else 0.75)
        self.walk = sh.union_all([self.disk, *[f.walk for f in arcs]])
        self.extent = self.walk.buffer(0.66, join_style="mitre")
        self.edges = sh.union_all([self.extent.boundary, *lines])

    def profile(self, coords, initial):
        # Coincident intersections must have identical heights after packing.
        coords = coords.astype(np.float32).astype(float)
        pts = sh.points(coords)
        dist = sh.distance(self.walk, pts)
        use = dist < 0.66
        ys, ds = [], []
        for f in self.arcs:
            u, v = f.local(coords[use]).T
            ds.append(v * v + (u - np.clip(u, f.start, f.end)) ** 2)
            ys.append(f.floor(u))
        y = np.take_along_axis(np.array(ys), np.argmin(ds, axis=0)[None], axis=0)[0]
        y[sh.contains(self.disk, pts[use])] = 9.47
        initial[use] += (y - initial[use]) * (1 - dist[use] / 0.66)
        return initial

    def label(self, coords, mesh):
        c = coords.mean(1)
        cream, ink, gold, rust = (
            (225, 212, 182),
            (61, 56, 52),
            (194, 146, 78),
            (138, 70, 53),
        )
        for f in self.arcs:
            sel = sh.contains_xy(f.walk, *c.T)
            uv = f.local(coords[sel])
            u, v = uv.mean(1).T
            v = abs(v)
            edge = ((v > 1.21) & (v < 1.29)) | ((v > 1.53) & (v < 1.58))
            if f.i == 0:
                edge |= (u > 88.95) & (u < 91.23) & ((u - 89.0) % 0.36 > 0.31)
            mesh["id"][sel] = mesh["tag"][sel] = 0
            mesh["uv"][sel] = uv
            mesh["rgb"][sel] = np.where(edge[:, None], ink if f.i < 3 else rust, cream)[
                :, None, :
            ]
        sel = sh.contains_xy(self.disk, *c.T)
        mesh["id"][sel] = mesh["tag"][sel] = 0
        mesh["uv"][sel] = coords[sel] - C[1]
        mesh["rgb"][sel] = cream
        for (p, r), star in zip(self.rings, self.stars):
            d = np.linalg.norm(c - p, axis=1) / r
            mesh["rgb"][((d > 0.40) & (d < 0.52)) | ((d > 0.90) & (d < 1))] = (
                rust if r > 2 else ink
            )
            mesh["rgb"][sh.contains_xy(star, *c.T)] = gold


def build(out):
    order = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, order[: order.index("boulevards.ikh") + 1])
    arcs = halls()
    lining = Flashing(lambda p: p)
    for i, l, _, size, _, m in nearby(
        ROOT, (3600, -1130, 3700, -1000), include_relief=False
    ):
        if i not in SHA:
            continue
        if l != 1 or hashlib.sha256(m).hexdigest() != SHA[i]:
            raise ValueError(f"Check original wall {i}")
        patch.replace(i, len(m), size, 1, 0, carve(m, arcs, lining))
    if patch.records.keys() != SHA.keys():
        raise ValueError("Missing wall")
    patch.add(lining)
    recut(
        ROOT, patch, Paving(arcs), np.asarray, np.asarray, "Vivienne", materials=(5, 36)
    )
    from paris_vivienne_detail import galleries

    for g in galleries(arcs):
        patch.add(g, limit=2400)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
