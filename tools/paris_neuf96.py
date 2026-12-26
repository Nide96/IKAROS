"""Paris 9e. Repères du diagnostic v95 et hypothèses dans docs/v96."""

import argparse
import itertools
import re
from math import dist
from pathlib import Path

import numpy as np
import shapely as sh
from paris_carrousel import CURB, GRANITE, GUTTER, ROAD
from paris_foy89 import Paving, Strip
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import (
    BRONZE,
    CLOSE,
    FAR,
    IRON,
    LIME,
    SHADE,
    STONE,
    TRIM,
    Mesh,
)
from paris_marais90_detail import portal, shop
from paris_montorgueil_marche import _letters
from paris_sentier90 import cut
from paris_verdun94 import grille

# Coordinate frames follow the crossings with the existing building meshes.
# Each pair gives longitudinal station and du/dv at the first and last jamb.
COLLIN = ((3401.99, -2833.86), (3381.0, -2781.36))
BRIARE = ((3904.83, -2237.22), (3912.25, -2227.33))
THOMAS = ((4255.67, -1970.7), (4275.95, -1967.94))
COQUATRIX = ((2829.12, -1604.55), (2886.27, -1599.61))
JOUVET = ((2883.14, -1608.06), (2888.92, -1592.47))
HAVRE = ((2723.92, -2019.98), (2840.59, -2014.04))
LAZARE = ((2752.07, -2018.55), (2752.38, -2055.33))
PORCHES = [
    (13939, COLLIN, (0, -0.052), (10.91, -0.032), 1.24, 38.04, "COLLIN"),
    (13940, COLLIN, (42.78, 0.015), (56.53, 0.471), 1.20, 36.25, "COLLIN"),
    (14064, BRIARE, (1.40, -0.047), (12.33, -0.036), 1.08, 16.58, "BRIARE"),
    (14154, THOMAS, (0.08, 0.025), (20.45, 0.004), 1.82, 10.94, "AMBROISE THOMAS"),
    (14901, COQUATRIX, (0, -0.018), (17.33, -0.032), 2.06, 11.86, "BRUNO COQUATRIX"),
]
# Ramp axes 775712923, 775712921, in ascending order.
RAMPS = [
    [
        (3015.34, -1645.21),
        (3017.61, -1645.69),
        (3019.54, -1646.86),
        (3021.23, -1648.62),
        (3022.39, -1650.82),
        (3023.2, -1653.39),
        (3023.52, -1665.01),
        (3023.89, -1667.55),
        (3024.97, -1669.84),
        (3026.92, -1671.19),
        (3029.46, -1672.05),
        (3032.09, -1671.7),
        (3034.1, -1670.65),
        (3035.62, -1669.07),
        (3036.42, -1667.37),
        (3037.34, -1663.57),
    ],
    [
        (3014.69, -1636.79),
        (3017.24, -1637.48),
        (3019.44, -1638.07),
        (3023.46, -1639.02),
        (3025.81, -1638.68),
        (3026.73, -1638.14),
        (3028.22, -1637.26),
        (3029.56, -1635.33),
        (3030.97, -1633.05),
        (3032.88, -1628.01),
        (3034.45, -1623.84),
        (3035.89, -1621.86),
        (3037.06, -1621.11),
        (3037.82, -1620.6),
        (3039.86, -1620.0),
        (3042.38, -1620.17),
        (3044.74, -1620.98),
        (3046.37, -1622.58),
        (3047.4, -1624.26),
        (3047.71, -1626.3),
        (3047.03, -1628.74),
    ],
]
GODON = ((3767.34, -2458.19), (3783.37, -2506.34))
CHAPTAL = ((3320.96, -2600.6), (3207.78, -2639.21))
CHORON = ((3860.44, -2244.32), (3893.7, -2237.67))
PARKING = ((2994.51, -1815.66), (3016.75, -1811.22))
RAIL = ((4231.0, -2924.63), (4265.07, -2930.76))


def streets():
    result = {}

    def put(pair, w, h, extra=0):
        n = dist(*pair)
        profile = [(n * i / (len(h) - 1), v) for i, v in enumerate(h)]
        result[pair] = Strip(
            *pair,
            (-extra, -w, n + extra, w),
            profile,
            gutters=(-w + 0.36, -w + 0.47, w - 0.47, w - 0.36),
        )

    put(COLLIN, 1.67, [34.81, 34.63, 34.08, 33.42, 32.97, 32.61], 0.25)
    put(BRIARE, 1.28, [13.03, 13.50], 0.85)
    put(((3912.25, -2227.33), (3915.11, -2223.18)), 1.28, [13.50, 13.62], 0.64)
    put(
        ((3915.11, -2223.18), (4020.49, -2208.55)),
        1.96,
        [13.62, 14.18, 13.92, 13.68, 13.32, 13.01, 12.67, 12.21, 11.94],
        0.6,
    )
    put(THOMAS, 2.13, [7.22, 6.69], 1.2)
    put(COQUATRIX, 2.83, [7.64, 7.99, 8.19, 8.34], 0.6)
    result[COQUATRIX] = Strip(
        *COQUATRIX,
        (-9.1, -2.83, 57.4, 2.83),
        [(-9.1, 7.44), (0, 7.64), (17.4, 7.99), (41, 8.19), (57.4, 8.34)],
        gutters=(-2.47, -2.36, 2.36, 2.47),
    )
    put(JOUVET, 2.14, [8.34, 8.36], 1.65)
    put(HAVRE, 2.82, [5.49, 5.75, 6, 6.02, 6.09, 6.17, 6.31, 6.29, 6.25], 0.28)
    put(LAZARE, 2.64, [6, 6, 5.94, 5.78], 0.5)
    put(CHAPTAL, 4.35, [24.36, 24.34, 24.30, 24.12, 23.99, 23.82, 23.68])
    put(CHORON, 3.32, [13.44, 13.33, 13.27, 12.83, 12.89])
    put(GODON, 3.54, [25.06, 25.64, 26.34, 26.98, 27.7, 28.38, 29.13, 29.93, 30.53])
    put(PARKING, 1.75, [3.79, 4.25, 4.85, 5.48, 6.1])
    put(RAIL, 3.76, [33.98, 34.19, 34.66, 35.22, 35.8])
    return result


# A fitted street plane with a feathered rim. Only the two confirmed pits
# use a lower bound. Keep the parallel parking and metro excavations open.
PLANES = [
    (3077, -1776, 6.68, -0.009, 0.013, 6, 9, True),
    (3701, -2771, 36.78, 0.009, -0.071, 5, 5, True),
    (2935, -1859, 5.87, -0.009, 0.006, 6, 9, False),
    (4220.78, -2301.43, 14.5, 0.008, -0.064, 1.6, 1.5, False),
]


def slope(line, u, k):
    return np.interp(
        u,
        [0, 20, line.length - 5, line.length],
        [8.32 if k == 0 else 8.53, 10.67, 11.56, 11.60],
    )


class Plan(Paving):
    def __init__(self, paths):
        super().__init__(list(paths.values()))
        self.paths = paths
        shapes = [self.extent]
        shapes.extend(paths[pair].area.buffer(4) for pair in (PARKING, RAIL))
        edges = [self.edges]
        self.inlays = []

        def paint(shape, mat):
            self.inlays.append((shape, mat))
            shapes.append(shape.buffer(0.28))
            edges.append(shape.boundary)

        # Re-cut three frayed island noses down to a single continuous kerb.
        for x, z, dx, dz, length, r in [
            (4069.85, -2357.75, 1, 0, 4, 0.79),
            (4049.21, -1873.50, -0.46, 1, 3.8, 0.66),
            (2790.32, -2928.70, 0.86, -0.51, 5.02, 0.66),
        ]:
            line = sh.LineString([(x, z), (x + dx * length, z + dz * length)])
            paint(line.buffer(r + 0.84, quad_segs=6), ROAD)
            paint(line.buffer(r + 0.18, quad_segs=6), GUTTER)
            paint(line.buffer(r, quad_segs=6), CURB)
            paint(line.buffer(r - 0.18, quad_segs=6), GRANITE)
        line = sh.LineString([(2936.18, -1849.4), (2936.95, -1869.7)])
        for w, mat in [(3.54, GRANITE), (1.96, CURB), (1.79, GUTTER), (1.64, ROAD)]:
            paint(line.buffer(w, cap_style="flat"), mat)
        for shape in [
            sh.Point(LAZARE[0]).buffer(8.39, quad_segs=12),
            sh.transform(sh.box(86.97, -4.75, 104.1, 5.4), paths[HAVRE].world),
        ]:
            paint(shape, GRANITE)
        self.ramps = []
        for k, points in enumerate(RAMPS):
            line = sh.LineString(points)
            self.ramps.append(line)
            shapes.append(line.buffer(6))
            for w in (3.25, 3.65, 4.6):
                edges.append(line.buffer(w, cap_style="flat", quad_segs=3).boundary)
        for x, z, _, _, _, rx, rz, _ in PLANES:
            shapes.append(sh.box(x - rx - 3, z - rz - 3, x + rx + 3, z + rz + 3))
        self.extent = sh.union_all(shapes)
        self.edges = sh.union_all([*edges, self.extent.boundary])

    def profile(self, coords, initial):
        q = coords.astype("f").astype(float)
        x, z = q.T
        for a, b, y, dx, dz, rx, rz, fill in PLANES:
            d = np.hypot((x - a) / rx, (z - b) / rz)
            target = y + dx * (x - a) + dz * (z - b)
            delta = target - initial
            initial += np.clip(3.2 - 2.6 * d, 0, 1) * (
                np.maximum(delta, 0) if fill else delta
            )
        for k, line in enumerate(self.ramps):
            use = np.flatnonzero(sh.distance(sh.points(q), line) < 5.96)
            p = sh.points(q[use])
            u = sh.line_locate_point(line, p)
            d = sh.distance(line, p)
            low = 7.92 if not k else 8.71
            h = slope(line, u, k)
            # Keep the rise inside the masonry, ease to the surrounding square outside.
            alpha = (
                np.clip((5.95 - d) / 1.35, 0, 1)
                * np.clip(u / 3, 0, 1)
                * np.clip((line.length - u) / 2, 0, 1)
            )
            initial[use] += alpha * (
                low + np.clip((3.65 - d) / 0.4, 0, 1) * (h - low) - initial[use]
            )
        for pair, level in [(PARKING, 6.14), (RAIL, 38.36)]:
            s = self.paths[pair]
            u, v = s.local(q).T
            initial += (
                np.clip((s.bounds[3] + 3.1 - abs(v)) / 1.3, 0, 1)
                * np.clip((s.bounds[2] + 2 - u) / 2, 0, 1)
                * np.clip((u + 2) / 2, 0, 1)
                * (level - initial)
            )
        return super().profile(q, initial)

    def label(self, coords, mesh):
        super().label(coords, mesh)
        for line in self.ramps:
            pts = sh.points(coords.mean(1))
            use = sh.contains(line.buffer(3.65, cap_style="flat"), pts)
            mesh["id"][use] = 36
            mesh["uv"][use] = coords[use] - np.array(line.coords[0])
            mesh["rgb"][use] = (176, 166, 148)
            mesh["tag"][use] = 0
        for pair in (GODON, PARKING, RAIL):
            s = self.paths[pair]
            u, v = s.local(coords.mean(1)).T
            use = (
                (u > 0)
                & (u < s.bounds[2])
                & (abs(v) < (1.68 if pair == GODON else s.bounds[3]))
            )
            mesh["rgb"][use] = (89, 88, 87)
        for shape, mat in self.inlays:
            use = sh.contains_xy(shape, *coords.mean(1).T)
            mesh["id"][use] = mat[0]
            mesh["tag"][use] = mat[2] if len(mat) > 2 else 0
            mesh["rgb"][use] = mat[1]
            mesh["uv"][use] = coords[use] - np.floor(shape.bounds[:2])


def passages(patch, paths):
    from paris_boulevards_detail import BULB
    from paris_halles_mesh import circle, sides
    from paris_industrial import pipe

    cuts = {}

    def carve(ids, pair, a, b, w, h):
        for i in ids:
            cuts.setdefault(i, []).append((paths[pair], a, b, w, h))

    for i, pair, a, b, w, cap, title in PORCHES:
        s = paths[pair]
        carve([i], pair, a[0] - 0.85, b[0] + 0.85, w + 0.016, cap + 0.018)
        patch.add(portal(s, s, title, 0, a, b, w, cap, title, 0))

    # Continuous soffit at T junctions. Terminate the lining only on street faces.
    for havre in (True, False):
        pair, branch = (HAVRE, LAZARE) if havre else (COQUATRIX, JOUVET)
        f, s = paths[pair], paths[branch]
        h = 10.62 if havre else 12.02
        a, b, w = (0.03, 116.86, 2.50) if havre else (41.33, 57.66, 1.54)
        start, end, d = (0, 36.84, 2.31) if havre else (-0.56, 16.44, 1.42)
        ids = [13798, 13799, 13829, 14851] if havre else [14901, 13832]
        carve(ids, pair, a - 0.83, b + 0.05, w + 0.025, h + 0.05)
        carve(ids, branch, start - 1.08, end + 0.55, d + 0.025, h + 0.05)

        def box(frame, m, n, l, r):
            return sh.transform(sh.box(m, l, n, r), frame.world)

        shape = box(f, a, b, -w, w) | box(s, start, end, -d, d)
        g = Mesh(np.asarray)
        if havre:
            # The covered walkway around the rotunda and the short parallel aisle at Caumartin.
            c = LAZARE[0]
            disk = sh.Point(c).buffer(8.35, quad_segs=12)
            shape |= disk
            for x in np.linspace(-8.35, 8.35, 29):
                r = np.sqrt(8.35**2 - max(0, abs(x) - 0.30) ** 2)
                carve(
                    ids, pair, 28.19 + x - 0.31, 28.19 + x + 0.31, r + 0.045, h + 0.05
                )
            for u, v in [(89, 90), (101, 102)]:
                shape |= box(f, u - 1.28, v + 1.28, -4.21, 4.21)
            shape |= box(f, 87, 104, -4.60, 5.32)
            carve(ids, pair, 86.96, 104.04, 5.35, h + 0.05)
            # A radial, luminous ceiling below the unaltered roofs.
            ring = circle(c, 6.35, 32)
            for j, (p, q) in enumerate(sides(ring)):
                g.tri(
                    (*p, h - 0.11),
                    (*q, h - 0.11),
                    (*c, h - 0.11),
                    LIME if j % 2 else (0, (189, 216, 215)),
                )
                g.beam((*p, h - 0.15), (*c, h - 0.15), 0.082, BRONZE, CLOSE)
                if j % 3 == 0:
                    x, z = c + 0.69 * (np.subtract(p, c))
                    y = h - 0.64 - 0.18 * (j % 4)
                    g.post((x, z), 0.023, y, h - 0.12, BRONZE, CLOSE)
                    g.post((x, z), 0.125, y - 0.32, y, BULB, CLOSE, 10)
            pipe(g, [(*p, h - 0.16) for p in ring + [ring[0]]], 0.106, BRONZE, CLOSE)
        else:
            # Stop the lateral cut inside the transverse corridor.
            shape = box(f, a, 57.42, -w, w) | box(s, start, end, -d, d)
        g.slab(shape, h, LIME, underside=True)

        def mouth(p, q, f=f, s=s, a=a, b=b, havre=havre, start=start, end=end):
            t = np.array([p, q])
            u = f.local(t)[:, 0]
            v = s.local(t)[:, 0]
            return (
                (abs(u - a) < 0.01).all()
                or (havre and (abs(u - b) < 0.01).all())
                or (abs(v - end) < 0.01).all()
                or (not havre and (abs(v - start) < 0.01).all())
            )

        for p, q in zip(
            list(shape.exterior.coords)[:-1], list(shape.exterior.coords)[1:]
        ):
            if mouth(p, q):
                for point in (p, q):
                    g.post(point, 0.17, h - 5, h + 0.26, STONE, FAR)
                g.beam((*p, h - 0.09), (*q, h - 0.09), 0.41, IRON, FAR, 0.33)
                continue
            g.wall(p, q, 4.95 if havre else 7.72, h, STONE)
            g.beam((*p, h - 0.17), (*q, h - 0.17), 0.12, BRONZE, CLOSE)
        patch.add(g)
        for axis, m, n, v in [(f, a, b, w), (s, 8.7 if havre else start, end, d)]:
            g = Mesh(axis.world)
            for u in np.arange(m + 1.65, n - 1, 3.8):
                if axis == f and (
                    (havre and abs(u - 28.19) < 8.6) or (not havre and u > 54)
                ):
                    continue
                for side in (-1, 1):
                    z = side * (v - 0.32)
                    g.box(
                        u - 0.56,
                        z - 0.07,
                        u + 0.56,
                        z + 0.07,
                        h - 0.12,
                        h - 0.036,
                        BULB,
                        CLOSE,
                        bottom=True,
                    )
            if havre:
                for side in (-1, 1):
                    for i, u in enumerate(np.arange(m + 3, n - 2, 5.25)):
                        if axis == f and (abs(u - 28.19) < 10.3 or 84 < u < 107):
                            continue
                        shop(
                            g,
                            axis,
                            u,
                            side * (v - 0.028),
                            2.27,
                            [IRON, (0, (116, 53, 43)), (0, (39, 83, 82)), BRONZE][
                                (i + side) % 4
                            ],
                            ["ATELIER", "MODE", "LIVRES", "CAFÉ", "GALERIE"][
                                (i + side) % 5
                            ],
                        )
            patch.add(g, limit=2500)
    return cuts


def street_furniture(patch, paths, plan):
    from itertools import pairwise

    for k, line in enumerate(plan.ramps):
        g = Mesh(np.asarray)
        # Ruled ashlar retaining faces, handrail and posts follow both bends.
        for side in (-1, 1):
            edge = line.offset_curve(3.55 * side, quad_segs=4)
            coords = list(sh.segmentize(edge, 1.25).coords)

            def h(p, line=line, k=k):
                return slope(line, line.project(sh.Point(p)), k)

            for p, q in pairwise(coords):
                a, b = h(p), h(q)
                g.quad((*p, 7.62), (*q, 7.62), (*q, b + 0.28), (*p, a + 0.28), STONE)
                for off, width, mat, reach in [
                    (0, 0.45, SHADE, FAR),
                    (0.28, 0.49, LIME, FAR),
                    (0.95, 0.075, IRON, CLOSE),
                ]:
                    g.beam((*p, a + off), (*q, b + off), width, mat, reach, 0.115)
                g.post(p, 0.052, a + 0.29, a + 0.94, IRON, CLOSE)
                for t in (0.25, 0.5, 0.75):
                    pt = np.array(p) + t * np.subtract(q, p)
                    g.post(pt, 0.025, h(pt) + 0.30, h(pt) + 0.96, IRON, TRIM, 5)
        patch.add(g)
    for pair in (PARKING, RAIL):
        s = paths[pair]
        g = Mesh(s.world)
        end = s.bounds[2]
        h = 6.16 if pair == PARKING else 38.41
        for side in (-1, 1):
            v = s.bounds[3] * side
            stop = end - 1.4
            for a, b in pairwise(np.linspace(0, stop, 20)):
                g.quad(
                    (a, v, s.floor(a) - 0.06),
                    (b, v, s.floor(b) - 0.06),
                    (b, v, h + 0.28),
                    (a, v, h + 0.28),
                    SHADE,
                )
                g.post((a, v), 0.036, h + 0.25, h + 0.88, IRON, CLOSE)
            g.box(-0.07, v - 0.16, stop, v + 0.16, h - 0.18, h + 0.25, STONE)
            g.beam((0, v, h + 0.87), (stop, v, h + 0.87), 0.074, IRON, FAR)
        r = s.bounds[3]
        if pair == RAIL:
            for v in [-2.64, -1.2, 1.2, 2.64]:
                for (a, y), (b, z) in pairwise(s.profile):
                    g.beam((a, v, y + 0.06), (b, v, z + 0.06), 0.094, IRON, FAR)
        g.box(-0.19, -r, 0.1, r, s.floor(0) - 0.12, h + 0.04, SHADE)
        g.box(
            0.105,
            -r + 0.17,
            0.128,
            r - 0.17,
            s.floor(0) - 0.08,
            h - 0.18,
            (0, (23, 27, 34)),
        )
        if pair == PARKING:
            g.box(0, -r, 0.22, r, h - 0.19, h + 0.37, (0, (27, 62, 107)))
            _letters(
                g,
                "P  HAUSSMANN",
                0.235,
                0,
                h + 0.09,
                2.95,
                0.069,
                CLOSE,
                (0, (245, 245, 230)),
            )
        patch.add(g)
    # Move the Godon trunk into its recess, beyond the gutter. Preserve scale and rotation.
    for i, l, detail, size, _, m in nearby(
        ROOT, (3779, -2491, 3780, -2490), include_relief=False
    ):
        if i != 39735:
            continue
        new = m.copy()
        (idx,) = np.flatnonzero(
            np.linalg.norm(new[:, [0, 2]] - [3779.5, -2490.5], axis=1) < 0.05
        )
        s = paths[GODON]
        c = s.world([[34.50, 2.58]])[0]
        new[idx, :3] = (c[0], s.floor(34.5) - 0.38, c[1])
        patch.replace(i, len(m), size, l, detail, new)
        g = Mesh(np.asarray)
        grille(g, lambda x, z, s=s: s.floor(s.local([[x, z]])[0, 0]), c, 0.32)
        patch.add(g)


# Wall endpoints, street heights at either end and whole storeys to eaves.
# Anchor the UV at the sidewalk while leaving all metric geometry unchanged.
WALLS = {
    14038: [((3830.6, -1635.5), (3844.5, -1631.9), 10.38, 10.47, 3)],
    13910: [((3292.6, -2745.5), (3279.5, -2753.3), 29.84, 29.33, 4)],
    13437: [
        ((3966.4, -2712.6), (4016.3, -2726.4), 37.38, 38.26, 2),
        ((4016.3, -2726.4), (4009.4, -2748.1), 38.26, 38.93, 2),
    ],
    15047: [((3283.1, -2376.3), (3284.8, -2382.8), 17.56, 17.88, 5)],
    14177: [
        ((4362.3, -2377), (4365.7, -2399.9), 17.74, 18.64, 6),
        ((4362.3, -2377), (4361.2, -2344.1), 17.74, 16.46, 3),
    ],
    14127: [
        ((4218.3, -2275), (4209.5, -2260.4), 14.59, 12.53, 6),
        ((4219.7, -2300.4), (4226, -2310.9), 14.49, 15.09, 7),
    ],
    14126: [((4219.7, -2300.4), (4226, -2310.9), 14.49, 15.09, 7)],
    15256: [((3764.6, -2462.2), (3780.2, -2507.3), 25.56, 30.56, 4)],
}


def buildings(patch, cuts):
    needed = set(cuts) | set(WALLS) | {4167, 4168}
    for i, l, detail, size, _, m in nearby(
        ROOT, (2700, -2860, 4400, -1560), include_relief=False
    ):
        if i not in needed:
            continue
        assert l == 1
        needed.remove(i)
        old = patch.building(i) if i in patch.structures else m
        new = old.copy()
        if i in (4167, 4168):
            # Pierre-Semard. Replace only the deck top with mitred sidewalk bands.
            t = old["p"]
            top = (
                (old["id"][:, 0] == 23)
                & (t[:, :, 1].min(1) > 21.36)
                & (abs(old["n"][:, 0, 1]) > 120)
            )
            assert top.sum() == 1
            tile = old[top][0]
            p = tile["p"].astype(float)
            uv = np.array(
                [
                    [4211.73, -2293.54],
                    [4216.57, -2301.48],
                    [4233.09, -2295.30],
                    [4228.25, -2287.36],
                ]
            )
            spans = np.array([0.0, 0.19, 0.213, 0.787, 0.81, 1.0])
            q = tile["p"][:, ::2]
            indices = np.argmin(np.linalg.norm(q[:, None] - uv, axis=2), axis=1)
            byid = dict(zip(indices, p))

            # Shared diagonal joins corner 1 to 3. Split both triangles from it.
            def sample(v, i=i, byid=byid):
                edge = (0, 1) if i == 4167 else (3, 2)
                return [byid[a] + v * (byid[b] - byid[a]) for a, b in (edge, (3, 1))]

            parts = []
            for j, (v, w) in enumerate(itertools.pairwise(spans)):
                (a, b), (c, d) = sample(v), sample(w)
                mat = [GRANITE, CURB, ROAD, CURB, GRANITE][j]
                for tri in [(a, b, c), (c, b, d)]:
                    normal = np.cross(tri[1] - tri[0], tri[2] - tri[0])
                    if np.linalg.norm(normal) < 1e-6:
                        continue
                    f = tile.copy()
                    f["p"] = tri if normal[1] > 0 else tri[::-1]
                    f["id"] = mat[0]
                    f["rgb"] = mat[1]
                    f["tag"] = mat[2] if len(mat) > 2 else 0
                    f["uv"] = f["p"][:, ::2] - [4211, -2300]
                    parts.append(f)
            new = np.concatenate([old[~top], np.array(parts, dtype=m.dtype)])
        for a, b, y, z, count in WALLS.get(i, []):
            d = np.subtract(b, a)
            xz = new["p"][:, :, ::2].astype(float) - a
            v = xz @ d / (d @ d)
            sel = (
                (np.linalg.norm(xz - v[:, :, None] * d, axis=2).max(1) < 0.04)
                & (v.min(1) > -0.01)
                & (v.max(1) < 1.01)
                & (new["id"][:, 0] == 15)
            )
            if not sel.any():
                raise ValueError((i, a))
            floor = y + v[sel] * (z - y) - 0.045
            p = new["p"][sel, :, 1]
            new["uv"][sel, :, 1] = count * (p - floor) / (p.max() - floor)
        for args in cuts.get(i, []):
            new = cut(new, *args)
        if i in patch.structures:
            patch.rebuild_structure(i, new)
        else:
            patch.replace(i, len(m), size, l, detail, new)
    if needed:
        raise ValueError(needed)


def build(out):
    from paris_neuf96_detail import monuments, theatres

    names = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, names[: names.index("verdunbis.ikh") + 1])
    if patch.base != 54109:
        raise ValueError("Check v95 survey against map")
    paths = streets()
    plan = Plan(paths)
    recut(ROOT, patch, plan, np.asarray, np.asarray, "9e", materials=(5, 20, 36, 31))
    cuts = passages(patch, paths)
    street_furniture(patch, paths, plan)
    buildings(patch, cuts)
    theatres(patch)
    monuments(patch)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
