"""Passage du Caire. Survey axes and interpretation limits in docs/v91/caire.md."""

from argparse import ArgumentParser
from hashlib import sha256
from itertools import pairwise
from math import atan2, dist
from pathlib import Path
import re
import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_caire_survey import ROUTES
from paris_boulevards import Flashing
from paris_boulevards_detail import place
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import (
    Mesh,
    IRON,
    GOLD,
    GLASS,
    LIME,
    STONE,
    BRONZE,
    FAR,
    CLOSE,
    TRIM,
)
from paris_industrial import CLEAR
from paris_montorgueil_marche import _letters
from paris_sentier90 import cut

W = 1.35
INK = (48, (44, 53, 56))
MILK = (0, (248, 226, 181))
PALETTE = [
    (97, 46, 49),
    (42, 71, 74),
    (53, 56, 66),
    (169, 141, 108),
    (72, 88, 103),
    (76, 51, 43),
]


def soffit(x, z):
    return 15.36 - 0.0152 * (x - 4330)


class Leg:
    def __init__(self, key):
        a, b, levels, self.roof, self.doors = ROUTES[key]
        self.key = key
        self.frame = Frame(*a, atan2(b[1] - a[1], b[0] - a[0]))
        self.length = dist(a, b)
        self.profile = np.array(levels).T
        self.start, self.end = -0.21, self.length + 0.21
        for u, slope, sign in self.doors:
            if sign < 0:
                self.start = u - 0.28
            else:
                self.end = u + 0.28
        if key == "foy":
            self.end += 0.44
        if key == "sud":
            self.start -= 0.42

    def strip(self, a, b, w=W):
        return sh.transform(sh.box(a, -w, b, w), self.frame.world)

    def floor(self, u):
        return np.interp(u, *self.profile)

    def top(self, u, v=0):
        return soffit(*self.frame.world((u, v)))


class Walk:
    def __init__(self, paths):
        self.paths = paths
        self.side = sh.union_all([f.strip(f.start, f.end) for f in paths])
        self.band = self.side.buffer(-0.21, join_style="mitre")
        self.border = self.side.buffer(-0.14, join_style="mitre")
        self.walk = self.side.buffer(0.61, join_style="mitre")
        self.extent = self.walk.buffer(1.35, join_style="mitre")
        self.edges = sh.union_all(
            [
                p.boundary
                for p in (self.side, self.band, self.border, self.walk, self.extent)
            ]
            + [
                sh.LineString(f.frame.world([(u, -1.96), (u, 1.96)]))
                for f in paths
                for u in f.profile[0]
            ]
        )

    def profile(self, coords, initial):
        d = sh.distance(sh.points(coords), self.walk)
        values = []
        for f in self.paths:
            u, v = f.frame.local(coords).T
            values.append((v**2 + (u - np.clip(u, 0, f.length)) ** 2, f.floor(u)))
        ds, h = np.array(values).transpose(1, 0, 2)
        # Blend coincident branches without a step at the corner.
        wt = np.maximum(0, 1 - (ds - ds.min(0)) / 4) ** 2
        return initial + (np.average(h, axis=0, weights=wt) - initial) * np.maximum(
            0, 1 - d / 1.35
        )

    def label(self, coords, m):
        p = coords.mean(1).T
        sel = sh.contains_xy(self.side, *p)
        border = sh.contains_xy(self.border, *p) & ~sh.contains_xy(self.band, *p)
        m["id"][sel] = 36
        m["tag"][sel] = 0
        m["rgb"][sel] = np.where(border[sel, None], [96, 88, 79], [184, 175, 161])[
            :, None, :
        ]
        m["uv"][sel] = coords[sel] - [4400, -1200]


PREVIOUS = {
    9556: "f39d99ac6da99a22441ee54e56386e54cb733d80dc363cb59882eb3057cc7908",
    14160: "fd47ca68972e2ec69b7fb29e9974d8ea9b9d346161985086add8e93ec84abd64",
    14186: "6d387bcea7aedba828c4546ff0332e54eb17e3b9568fecb0ce57ae815daf4f7b",
    14212: "70158f65874472dcbbd09fba4581a34535465096e15938da55761eaf604301d2",
    14213: "ce3d2e443345588b2633bb364b3c9008fe973fc7df18c797a6dce428a8df982b",
    20959: "dc744bee0b16733913adfb0885477c618449bfd0659237239a676c0998b7983c",
    21024: "a4453b819f04267136d5e1fd033014d58ee03db9f216cbe7599d1dd1fbe65cb8",
    24545: "b097eb218d8b884f54a0e330d145b9e38288fa221cb18ecb91ec4bb9e1f81e92",
}


def open_gallery(patch, paths):
    # The low glazing is visible in the returns. Keep every high building
    # above the street portals. Clip only the current revision of shared 14212.
    lining = Flashing(np.asarray)
    pending = set(PREVIOUS)
    for i, layer, detail, size, box, mesh in nearby(ROOT, (4326, -1249, 4535, -1141)):
        if i not in pending:
            continue
        if i in patch.structures:
            mesh = patch.building(i)
        if sha256(mesh).hexdigest() != PREVIOUS[i]:
            raise ValueError(f"Check Caire predecessor {i}")
        pending.remove(i)
        result = mesh
        for f in paths:
            if f.roof:
                a, b = f.roof
                result = cut(
                    result,
                    f,
                    a,
                    b,
                    W + 0.028,
                    None,
                    (lining, min(f.floor(a), f.floor(b)) + 6.88),
                )
            result = cut(
                result,
                f,
                f.start - 0.12,
                f.end + 0.12,
                W + 0.025,
                max(f.top(f.start), f.top(f.end)) + 0.08,
            )
            for u, side in shops(f):
                result = cut(
                    result, f, u - 1.947, u + 1.947, W + 0.56, f.floor(u) + 3.42
                )
        if result is mesh or np.array_equal(result, mesh):
            continue
        if i in patch.structures:
            patch.rebuild_structure(i, result)
        else:
            patch.replace(i, len(mesh), size, layer, detail, result)
    if pending:
        raise ValueError(f"Missing Caire blocks {sorted(pending)}")
    patch.add(lining)


# Keep the three intersections, door jambs and sightlines clear.
def shops(f):
    for v in (-1, 1):
        for u in np.arange(3.15 if v == 1 else 3.65, f.length - 2.45, 4.14):
            if f.key == "caire" and (
                (v == 1 and 20 < u < 32) or (v == 1 and 68 < u < 77)
            ):
                continue
            if f.key == "denis" and (
                u < 5.9
                or (v == 1 and min(abs(u - 8), abs(u - 171)) < 3.75)
                or 60 < u < 69
            ):
                continue
            if f.key == "foy" and (u < 3.9 or u > 36):
                continue
            if f.key == "sud" and u < 7.3:
                continue
            if f.key in ("ouest", "est") and u > f.length - 3.7:
                continue
            if f.key == "porche":
                continue
            yield u, v


def skylight(g, f):
    a, b = f.roof
    stations = np.linspace(a, b, round((b - a) / 2.16) + 1)

    def curb(x):
        return f.floor(x) + 7.03

    def ridge(x):
        return f.floor(x) + 8.06

    for x, y in pairwise(stations):
        g.beam((x, 0, ridge(x)), (y, 0, ridge(y)), 0.075, IRON, FAR)
        for v in (-W, W):
            g.quad(
                (x, 0, ridge(x)),
                (x, v, curb(x)),
                (y, v, curb(y)),
                (y, 0, ridge(y)),
                CLEAR,
            )
            g.quad(
                (x, v, f.top(x, v)),
                (y, v, f.top(y, v)),
                (y, v, curb(y)),
                (x, v, curb(x)),
                LIME,
            )
            g.beam((x, v, curb(x)), (y, v, curb(y)), 0.12, IRON, FAR)
            g.beam(
                (x, v, f.top(x, v) + 0.085),
                (y, v, f.top(y, v) + 0.085),
                0.117,
                BRONZE,
                FAR,
            )
            low = max(f.top(x, v), f.top(y, v)) + 0.36
            high = curb(y) - 0.38
            z = v * 0.976
            mid = (x + y) / 2
            g.wall((x + 0.38, z), (y - 0.38, z), low, high, GLASS)
            for u in (x + 0.36, mid, y - 0.36):
                g.beam((u, z, low), (u, z, high), 0.058, INK, CLOSE)
            for h in (low, high - 0.48, high):
                g.beam((x + 0.32, z, h), (y - 0.32, z, h), 0.064, INK, CLOSE)
            g.beam(
                (x, v * 0.99, f.top(x, v)), (x, v * 0.99, curb(x)), 0.126, STONE, FAR
            )
            g.beam((mid, v, curb(mid)), (mid, 0, ridge(mid)), 0.042, IRON, CLOSE)
    for k, x in enumerate(stations):
        for v in (-W, W):
            g.beam((x, v, curb(x)), (x, 0, ridge(x)), 0.074, IRON, FAR)
        g.beam((x, -W, curb(x) - 0.11), (x, W, curb(x) - 0.11), 0.072, IRON, FAR)
        if k % 3 == 1:
            h = curb(x) - 0.94
            g.beam((x, 0, h), (x, 0, ridge(x)), 0.038, INK, CLOSE)
            g.post((x, 0), 0.145, h - 0.34, h, MILK, CLOSE)
            g.post((x, 0), 0.2, h, h + 0.085, IRON, CLOSE)
    for x in (a + 0.024, b - 0.024):
        g.quad(
            (x, -W, f.top(x, -W)),
            (x, W, f.top(x, W)),
            (x, W, curb(x)),
            (x, -W, curb(x)),
            LIME,
        )
        g.tri((x, -W, curb(x)), (x, W, curb(x)), (x, 0, ridge(x)), STONE)


def display(g, f, u, side, index):
    # Recessed textile shop. Coordinates run from the back wall towards the aisle.
    row = Mesh(np.asarray)
    paint = (48, PALETTE[index % len(PALETTE)])
    row.wall((-0.49, -1.92), (-0.49, 1.92), -0.15, 3.32, paint)
    row.box(-0.5, -1.93, 0.056, 1.93, -0.12, 0.25, INK)
    row.box(-0.5, -1.93, 0.069, 1.93, 2.64, 3.29, paint, bottom=True)
    row.wall((0, -1.90), (0, 1.90), 0.23, 2.66, CLEAR)
    row.wall((-0.478, -1.86), (-0.478, 1.86), 0.33, 2.63, (0, (184, 162, 136)))
    for v in (-1.88, 1.88):
        row.box(-0.50, v - 0.055, 0.085, v + 0.055, 0.20, 2.685, paint)
    for v in (-0.96, 0.49):
        row.beam((0.016, v, 0.24), (0.016, v, 2.68), 0.054, INK, FAR)
    row.beam((0.019, 1.55, 1.0), (0.019, 1.55, 1.43), 0.034, GOLD, CLOSE)
    row.beam((0.018, -1.87, 2.26), (0.018, 1.87, 2.26), 0.061, INK, CLOSE)
    if index % 3 != 1:
        label = (
            "TISSUS",
            "ATELIER",
            "MODES",
            "SOIERIES",
            "LIN",
            "COUPE",
            "MAILLE",
            "RUBANS",
        )[index % 8]
        _letters(row, label, 0.083, 0, 2.97, 2.86, 0.066, TRIM, MILK)
    row.box(-0.41, -1.75, -0.10, 0.4, 2.40, 2.455, MILK, CLOSE, bottom=True)
    colors = [
        (146, 69, 55),
        (188, 150, 74),
        (37, 79, 91),
        (66, 95, 80),
        (193, 181, 155),
        (82, 64, 96),
    ]
    if index % 4 == 0:
        for k in range(10):
            row.post(
                (-0.242, -1.61 + k * 0.2),
                0.092,
                0.25,
                1.3 + 0.14 * ((index + k) % 4),
                (0, colors[(k + index) % 6]),
                CLOSE,
                6,
            )
    elif index % 4 == 1:
        for k in range(4):
            h = 0.54 + 0.42 * k
            row.box(-0.46, -1.7, -0.105, 0.34, h, h + 0.045, BRONZE, CLOSE)
            for j in range(3):
                z = -1.63 + j * 0.66
                row.box(
                    -0.44,
                    z,
                    -0.136,
                    z + 0.56,
                    h + 0.046,
                    h + 0.205,
                    (0, colors[(j + k + index) % 6]),
                    CLOSE,
                )
    else:
        # Three garments on a hanging rail, each with a separate neckline and sleeves.
        row.beam((-0.26, -1.74, 2.15), (-0.26, 0.34, 2.15), 0.025, BRONZE, CLOSE)
        for k in range(3):
            v = -1.38 + k * 0.68
            mat = (0, colors[(index + k) % 6])
            row.beam((-0.26, v, 1.91), (-0.26, v, 2.15), 0.023, GOLD, CLOSE)
            for s in (-1, 1):
                row.beam(
                    (-0.26, v, 2.02), (-0.26, v + 0.23 * s, 1.89), 0.034, GOLD, CLOSE
                )
                row.quad(
                    (-0.22, v + 0.10 * s, 1.98),
                    (-0.22, v + 0.24 * s, 1.89),
                    (-0.22, v + 0.31 * s, 1.44),
                    (-0.22, v + 0.18 * s, 1.51),
                    mat,
                    CLOSE,
                )
            y = 0.62 + 0.16 * ((index + k) % 4)
            row.quad(
                (-0.194, v - 0.155, 1.925),
                (-0.194, v + 0.155, 1.925),
                (-0.19, v + 0.236, y),
                (-0.19, v - 0.236, y),
                mat,
                CLOSE,
            )

    def orient(p):
        x, z = p[:, :, 0].copy(), p[:, :, 1].copy()
        p[:, :, 0] = u + side * z
        p[:, :, 1] = side * (W - x)
        p[:, :, 2] += f.floor(p[:, :, 0])

    place(g, row, orient)
    a, b = u - 1.922, u + 1.922
    v = side * W
    g.quad(
        (a, v, f.floor(a) + 3.27),
        (b, v, f.floor(b) + 3.27),
        (b, v, f.top(b, v)),
        (a, v, f.top(a, v)),
        STONE,
    )


def hathor(g, z, h):
    # Sculpted limestone mask, tapered headdress, fluted lappets, ears and collar.
    def oval(x, y, r, d, mat):
        ring = [
            (x, z + r * np.cos(t), y + d * np.sin(t))
            for t in np.linspace(0, 2 * np.pi, 17)
        ]
        for a, b in pairwise(ring):
            g.tri(a, b, (x + 0.12, z, y), mat, CLOSE)

    g.box(-0.06, z - 0.74, 0.23, z + 0.74, h - 1.02, h + 1.16, STONE)
    g.box(0.01, z - 0.87, 0.31, z + 0.87, h + 1.06, h + 1.19, BRONZE)
    for s in (-1, 1):
        for i in range(6):
            g.beam(
                (0.325, z + s * (0.36 + i * 0.048), h + 0.32),
                (0.435, z + s * (0.3 + i * 0.083), h - 1.14),
                0.086,
                LIME,
                CLOSE,
                ends=True,
            )
        g.beam(
            (0.43, z + s * 0.41, h + 0.12),
            (0.54, z + s * 0.81, h + 0.29),
            0.14,
            STONE,
            CLOSE,
            ends=True,
        )
    oval(0.37, h + 0.14, 0.566, 0.627, STONE)
    oval(0.485, h + 0.013, 0.48, 0.485, LIME)
    for s in (-1, 1):
        v = z + s * 0.205
        g.beam(
            (0.589, v - 0.102, h + 0.08),
            (0.589, v + 0.102, h + 0.095),
            0.039,
            BRONZE,
            TRIM,
        )
        g.beam(
            (0.565, v - 0.142, h + 0.192),
            (0.565, v + 0.142, h + 0.182),
            0.052,
            STONE,
            CLOSE,
        )
    g.beam((0.586, z, h + 0.13), (0.681, z, h - 0.118), 0.113, STONE, CLOSE, ends=True)
    g.beam(
        (0.566, z - 0.11, h - 0.23), (0.566, z + 0.11, h - 0.23), 0.038, BRONZE, TRIM
    )
    for i in range(4):
        g.beam(
            (0.34, z - 0.36, h - 0.56 - i * 0.113),
            (0.34, z + 0.36, h - 0.56 - i * 0.113),
            0.082,
            BRONZE,
            CLOSE,
        )


def portal(g, f, u, slope, sign):
    board = Mesh(np.asarray)
    h = f.top(u)
    main = f.key == "caire" and sign < 0
    for s in (-1, 1):
        z = s * (W + 0.15)
        board.post((0.03, z), 0.18, f.floor(u) - 0.18, h + 0.04, STONE, FAR, 12)
        for height in (f.floor(u) + 0.51, h - 0.16):
            board.post((0.03, z), 0.224, height - 0.09, height + 0.05, LIME, FAR, 12)
    board.box(-0.094, -1.71, 0.12, 1.71, h - 0.06, h + 0.53, INK, bottom=True)
    _letters(board, "PASSAGE DU CAIRE", 0.138, 0, h + 0.25, 2.98, 0.049, CLOSE, MILK)
    for y in (h - 0.02, h + 0.49):
        board.beam((0.13, -1.71, y), (0.13, 1.71, y), 0.033, GOLD, CLOSE)
    if main:
        # Place du Caire. A stone apron hides the original procedural windows
        # only within the surveyed portal elevation, below the mansard.
        board.box(-0.05, -5.65, 0.054, 2.77, h + 0.72, h + 6.65, LIME)
        for z in (-3.10, 0):
            for y in (h + 1.02, h + 3.99):
                for v in (z - 0.34, z + 0.34):
                    board.wall((0.085, v - 0.30), (0.085, v + 0.30), y, y + 1.85, GLASS)
                    for a, b in pairwise(np.linspace(0, np.pi, 11)):
                        board.tri(
                            (0.085, v, y + 1.85),
                            (0.085, v + 0.30 * np.cos(a), y + 1.85 + 0.30 * np.sin(a)),
                            (0.085, v + 0.30 * np.cos(b), y + 1.85 + 0.30 * np.sin(b)),
                            GLASS,
                        )
                for dy in (0, 0.79):
                    board.beam(
                        (0.30, z - 0.75, y + dy),
                        (0.30, z + 0.75, y + dy),
                        0.062,
                        IRON,
                        CLOSE,
                    )
                for v in (-0.68, 0, 0.68):
                    board.beam(
                        (0.30, z + v, y), (0.30, z + v, y + 0.79), 0.042, IRON, CLOSE
                    )
                for v in (-0.68, 0):
                    for dy in (0.06, 0.73):
                        board.beam(
                            (0.30, z + v, y + dy),
                            (0.30, z + v + 0.68, y + 0.79 - dy),
                            0.029,
                            IRON,
                            TRIM,
                        )
                board.box(
                    0.01,
                    z - 0.87,
                    0.36,
                    z + 0.87,
                    y - 0.114,
                    y - 0.015,
                    STONE,
                    bottom=True,
                )
        for z in (-4.65, -1.55, 1.55):
            hathor(board, z, h + 5.23)
        for height in (h + 0.65, h + 6.6):
            board.box(-0.08, -5.7, 0.28, 2.8, height, height + 0.18, LIME, bottom=True)

    def orient(p):
        p[:, :, 1] *= sign
        p[:, :, 0] = u + slope * p[:, :, 1] + p[:, :, 0] * sign

    place(g, board, orient)


def architecture(walk):
    shell = Mesh(np.asarray)
    ceiling = walk.side
    walls = ceiling.boundary
    index = 0
    for f in walk.paths:
        g = Mesh(f.frame.world)
        for u, slope, sign in f.doors:
            portal(g, f, u, slope, sign)
            outside = sh.Polygon(
                f.frame.world(
                    [
                        (u + slope * v + sign * d, v)
                        for d, v in (
                            (0.035, -1.52),
                            (0.035, 1.52),
                            (1, 1.52),
                            (1, -1.52),
                        )
                    ]
                )
            )
            walls = walls.difference(outside)
            ceiling = ceiling.difference(outside)
        if f.roof:
            skylight(g, f)
            ceiling = ceiling.difference(f.strip(*f.roof, W + 0.001))
        for u, side in shops(f):
            opening = sh.transform(
                sh.box(u - 1.92, side * W - 0.04, u + 1.92, side * W + 0.04),
                f.frame.world,
            )
            walls = walls.difference(opening)
            display(g, f, u, side, index)
            index += 1
        for x in np.arange(1.7, f.length - 1, 2.8):
            if f.roof and f.roof[0] - 0.2 < x < f.roof[1] + 0.2:
                continue
            h = f.top(x)
            g.beam(
                (x, -W, f.top(x, -W) - 0.074),
                (x, W, f.top(x, W) - 0.074),
                0.136,
                INK,
                FAR,
            )
            g.box(
                x - 0.052,
                -0.68,
                x + 0.052,
                0.68,
                h - 0.182,
                h - 0.136,
                MILK,
                FAR,
                bottom=True,
            )
        yield g
    for line in sh.get_parts(walls):
        for a, b in pairwise(line.coords):
            shell.quad((*a, 7.6), (*b, 7.6), (*b, soffit(*b)), (*a, soffit(*a)), STONE)
    shell.slab(ceiling, soffit, LIME, underside=True)
    print(index, "shop windows")
    yield shell


def current():
    spec = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([a-z]+\.ikh)"', spec.split("districtFiles{")[1].split("};")[0]
    )
    return Overlay(ROOT, order[: order.index("marais.ikh") + 1])


if __name__ == "__main__":
    cli = ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    opt = cli.parse_args()
    patch = current()
    paths = [Leg(k) for k in ROUTES]
    walk = Walk(paths)
    recut(ROOT, patch, walk, np.asarray, np.asarray, "Caire", materials=(0, 5, 36))
    open_gallery(patch, paths)
    for g in architecture(walk):
        patch.add(g, limit=2700)
    print(sorted(i for i in patch.records if i < patch.base))
    patch.save(opt.out)
