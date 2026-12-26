"""Place Dauphine, Village Saint-Honoré, Sainte-Opportune and Reine de Hongrie.

Coordinates and survey limits in docs/v93/halles.md. Always start with the
packed surface and buildings at the end of the garesnouveau pass.
"""

import argparse
import re
from itertools import pairwise
from pathlib import Path

import numpy as np
import shapely as sh
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles92 import Surface
from paris_halles_mesh import (
    CLOSE,
    FAR,
    GLASS,
    GOLD,
    IRON,
    IVORY,
    LIME,
    MID,
    STONE,
    TRIM,
    WARM,
    Mesh,
)
from paris_hallespie import Ground, strip
from paris_maraisrues import CHANNEL, CURB, GRANITE, SLAB
from paris_maraisrues_mobilier import BLUE, GREEN, RED, bench, sign
from paris_sentier90 import Leg, cut
from shapely.ops import substring


def current():
    spec = (ROOT.parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([a-z]+\.ikh)"', spec.split("districtFiles{")[1].split("};")[0]
    )
    return Overlay(ROOT, order[: order.index("garesnouveau.ikh") + 1])


# Local stonework profiles. Class 2 IGN ground heights at the carriageway
# centre. Henri Robert starts on the existing, slightly higher Pont Neuf.
DAUPHINE = {
    "Henri": (
        [(3779.24, 13.91), (3785.07, 17.49), (3806.93, 30.54)],
        [(0, 10.20), (3, 9.91), (6.85, 9.55), (10, 9.32), (18, 9.25), (32.3, 9.18)],
    ),
    "Sud": (
        [(3806.93, 30.54), (3857.77, 100.71), (3860.43, 102.92), (3880.72, 114.41)],
        [
            (0, 9.18),
            (9, 9.06),
            (18, 8.94),
            (36, 8.83),
            (60, 8.74),
            (78, 8.66),
            (87, 8.56),
            (93, 8.33),
            (105, 7.67),
            (113, 7.51),
        ],
    ),
    "Nord": (
        [(3806.93, 30.54), (3883.97, 50.93), (3885.96, 51.56), (3908.15, 63.26)],
        [
            (0, 9.18),
            (9, 9.06),
            (18, 8.95),
            (36, 8.8),
            (60, 8.63),
            (78, 8.51),
            (84, 8.38),
            (96, 7.76),
            (102, 7.51),
            (106, 7.46),
        ],
    ),
}


class Island(Surface):
    def __init__(self):
        self.axes = {k: sh.LineString(p) for k, (p, _) in DAUPHINE.items()}
        self.regions = []

        # Keep the sand, the chestnuts and the original walk along the
        # Palais de Justice. The three kerbs meet only around the outside.
        def lanes(half):
            return sh.union_all([strip(line, half) for line in self.axes.values()])

        for width, mat, scale in [
            (4.35, SLAB, 1.0),
            (2.40, CURB, 1.3),
            (2.14, CHANNEL, 1.56),
        ]:
            self.coat("Henri", lanes(width), mat, scale)
        for k, line in self.axes.items():
            self.coat(k, strip(line, 1.91), GRANITE, 1.83)
        # One grading line per kerb plus a spine through the long original
        # sand triangles. Without those vertices the old flat plaza can
        # bridge an entire section of the longitudinal profile.
        spines = []
        for line in self.axes.values():
            for a, b in pairwise(np.linspace(0, line.length, int(line.length / 3) + 1)):
                spines.append(substring(line, a, b))
        self.seal(spines)

    def profile(self, coords, old):
        pts = sh.points(coords)
        gap = np.full(len(old), np.inf)
        target = old.copy()
        for k, line in self.axes.items():
            dist = sh.distance(pts, line)
            along = sh.line_locate_point(line, pts)
            u, y = np.transpose(DAUPHINE[k][1])
            rise = np.interp(
                dist, [0, 1.9, 2.14, 2.40, 4.35], [0, 0.028, 0.021, 0.118, 0.139]
            )
            chosen = dist < gap
            gap[chosen] = dist[chosen]
            target[chosen] = (np.interp(along, u, y) + rise)[chosen]
        # Fade to the exact original boundary, including every packed tile
        # seam and all three interfaces with the bridge and the two quays.
        edge = sh.distance(pts, self.extent.boundary)
        weight = np.where(
            sh.contains_xy(self.extent, *coords.T),
            np.clip((edge - 0.025) / 1.77, 0, 1),
            0,
        )
        return old + (target - old) * weight


def seats(patch, ground):
    # Nine OSM benches (6400526960..68), including the cross-row
    # underneath the chestnuts. Orientations are inferred from the rows.
    g = Mesh(np.asarray)
    for x, z, angle in [
        (3829.99, 54.04, 0.94),
        (3835.89, 43.4, 3.40),
        (3838.19, 51.46, 0.92),
        (3847.55, 49.77, 3.40),
        (3849.78, 60.0, 0.54),
        (3841.49, 62.14, 0.94),
        (3850.24, 75.16, 0.94),
        (3861.35, 53.22, 3.40),
        (3855.75, 63.83, 3.68),
    ]:
        local = Mesh(np.asarray)
        level = ground(x, z)
        bench(local, lambda u, v, h=level: h, back=True)
        a, b = np.cos(angle), np.sin(angle)
        for reach, faces in local.batches.items():
            for points, *info in faces:
                world = [
                    (x + u * a - v * b, z + u * b + v * a, y) for u, v, y in points
                ]
                g.batches[FAR if reach == CLOSE else reach].append((world, *info))
    patch.add(g)


VILLAGE = Leg("village", (3924.88, -457.27, 9.3), (3923.01, -448.24, 9.54))
ARCADES = Leg("innocents", (4216.12, -353.48, 8.75), (4218.22, -365.29, 8.51))
HONGRIE = Leg("hongrie", (4151.05, -745.68, 7.06), (4101.12, -748.26, 7.00))
RAMP = Leg("quentin", (4028.71, -510.56, 8.10), (4045.02, -504.42, 8.77))


class Pedestrians(Surface):
    def __init__(self):
        self.axes = {}
        self.regions = []
        for leg, start, end, center, half, mat in (
            (VILLAGE, -4.7, 33.42, 0.0, 1.66, (36, (139, 132, 121), 5)),
            (HONGRIE, -2.61, 52.13, 0.0, 1.18, GRANITE),
            (ARCADES, -3.78, 14.50, -0.95, 7.12, SLAB),
            (RAMP, 0.32, 17.9, 0.0, 1.60, SLAB),
        ):
            key = leg.key
            self.axes[key] = sh.LineString(
                leg.frame.world([[start, center], [end, center]])
            )
            self.coat(key, strip(self.axes[key], half), CURB)
            self.coat(
                key,
                strip(substring(self.axes[key], 0.06, -0.06), half - 0.19),
                CHANNEL,
                1.38,
            )
            self.coat(
                key,
                strip(substring(self.axes[key], 0.13, -0.13), half - 0.31),
                mat,
                1.12,
            )
        for v in [-3.375, 1.475]:
            self.coat(
                "innocents",
                sh.transform(
                    sh.box(0.28, v - 0.41, 12.96, v + 0.41), ARCADES.frame.world
                ),
                GRANITE,
                1.67,
            )
        self.seal()

    def profile(self, coords, old):
        # The OSM fence is on the downhill side of the ramp. The outer
        # grade break belongs at that rail, not across the whole walkway.
        u, v = RAMP.frame.local(coords).T
        w = np.minimum.reduce([u - 0.32, 17.9 - u, 1.60 - np.abs(v)])
        h = np.interp(
            u,
            [-1.0, 0.0, 3.0, 6.0, 9.0, 12.0, 15.0, 17.9],
            [8.06, 8.10, 8.17, 8.29, 8.4, 8.5, 8.65, 8.78],
        )
        return old + (h - old) * np.clip((w - 0.03) / 0.41, 0, 1)


def railings(patch, ground):
    g = Mesh(RAMP.frame.world)
    for v in (-1.38, 1.39):
        last = None
        for u in np.linspace(0.21, 16.9, 10):
            y = ground(*RAMP.frame.world((u, v)))
            g.beam((u, v, y - 0.075), (u, v, y + 1.0), 0.05, IRON, FAR)
            if last:
                a, h = last
                for t in (0.32, 0.65, 1.0):
                    g.beam(
                        (a, v, h + t),
                        (u, v, y + t),
                        0.064 if t == 1.0 else 0.034,
                        IRON,
                        FAR if t == 1.0 else MID,
                        ends=True,
                    )
            last = (u, y)
    patch.add(g)


def opening(patch, block, leg, bays):
    """Clip the two real wall planes at each opening, including oblique ends.

    Each bay has two wall intercepts u = a + b*v. The centre is expressed
    in the common frame so the pier faces stay parallel in adjacent bays.
    """
    if block in patch.structures:
        original = patch.building(block)
    else:
        size, original = next(
            (s, m)
            for i, _, _, s, _, m in nearby(
                ROOT, leg.strip(0, leg.length, 8).bounds, include_relief=False
            )
            if i == block
        )
    out = original
    for v, w, start, end, ceiling in bays:
        a, b = start
        c, d = end
        f = Leg(
            "cut",
            (*leg.frame.world((0, v)), 0.0),
            (*leg.frame.world((leg.length, v)), 0.0),
        )
        out = cut(
            out,
            f,
            a + b * v - abs(b) * w - 0.08,
            c + d * v + abs(d) * w + 0.08,
            w,
            ceiling,
        )
    if block in patch.structures:
        patch.rebuild_structure(block, out)
    else:
        patch.replace(block, len(original), size, 1, 0, out)


def surface(face, v, h, out=0.0):
    return face[0] + face[1] * v + out, v, h


def facade(g, face, side, center=0.0):
    """Local sign writer. Positive z faces the street."""

    class Front(Mesh):
        def __init__(self):
            super().__init__(np.asarray)
            self.batches = g.batches

        def tri(self, a, b, c, mat, reach=FAR, uv=None):
            def transform(p):
                x, z, y = p
                return surface(face, center - side * x, y, side * z)

            xyz = tuple(map(transform, (a, b, c)))
            if uv is None:
                super().tri(*xyz, mat, reach)
            else:
                super().tri(*xyz, mat, reach, uv)

    return Front()


def lantern(g, x, y):
    g.beam((x, 0.035, y - 0.35), (x, 0.39, y - 0.19), 0.059, IRON, MID, ends=True)
    g.box(
        x - 0.115,
        0.25,
        x + 0.115,
        0.49,
        y - 0.155,
        y + 0.16,
        (0, (247, 218, 156)),
        MID,
        bottom=True,
    )
    g.box(x - 0.15, 0.21, x + 0.15, 0.52, y + 0.165, y + 0.235, IRON, MID, bottom=True)
    for i in (-0.115, 0.115):
        for j in (0.25, 0.49):
            g.beam(
                (x + i, j, y - 0.175),
                (x + i, j, y + 0.165),
                0.036,
                IRON,
                CLOSE,
                ends=True,
            )


def vault(g, bay, spring):
    center, w, start, end, top = bay
    # True barrel vault. The flat cut is closed by the stone spandrels,
    # not a second ceiling plane hovering below the top of the arch.
    for side in (-1, 1):
        v = center + side * w
        a, b = surface(start, v, 0)[:2], surface(end, v, 0)[:2]
        g.wall(a, b, 7.88, spring, LIME)
        g.beam((*a, spring - 0.13), (*b, spring - 0.13), 0.139, STONE, FAR)
        g.beam((*a, 8.86), (*b, 8.86), 0.128, WARM, FAR)
        for u in (1.0, 4.6, 8.53, 12.25):
            g.box(
                u - 0.17,
                v - side * 0.1,
                u + 0.17,
                v + side * 0.015,
                8.34,
                spring - 0.21,
                STONE,
            )

    def curve(alpha, extra=0.0):
        return center + (w + extra) * np.sin(alpha), spring + (
            top - spring + extra
        ) * np.cos(alpha)

    for i, (l, r) in enumerate(pairwise(np.linspace(-np.pi / 2, np.pi / 2, 19))):
        s, t = curve(l), curve(r)
        g.quad(
            surface(start, *s),
            surface(end, *s),
            surface(end, *t),
            surface(start, *t),
            IVORY,
        )
        for face, side in [(start, -1), (end, 1)]:
            p, q = surface(face, *s), surface(face, *t)
            g.quad(p, q, surface(face, t[0], top), surface(face, s[0], top), LIME)
            # Voussoirs stand ahead of the facade. Close their inner
            # and outer reveals to avoid floating outlines in side view.
            a, b = (surface(face, *pair, side * 0.116) for pair in (s, t))
            c, d = (surface(face, *curve(x, 0.245), side * 0.116) for x in (r, l))
            g.quad(a, b, c, d, STONE if i % 2 else LIME)
            g.quad(p, q, b, a, WARM)
            g.quad(
                c,
                d,
                surface(face, *curve(l, 0.245)),
                surface(face, *curve(r, 0.245)),
                STONE,
            )
    for u in (3.0, 6.57, 10.15):
        g.box(
            u - 0.31,
            center - 0.17,
            u + 0.31,
            center + 0.17,
            top - 0.175,
            top - 0.03,
            IRON,
            MID,
            bottom=True,
        )
        g.box(
            u - 0.25,
            center - 0.123,
            u + 0.25,
            center + 0.123,
            top - 0.19,
            top - 0.172,
            (0, (246, 222, 170)),
            MID,
            bottom=True,
        )


def street_front(patch, wall):
    # The historic facade spans the plot boundary. Keep neighbouring balcony
    # runs while removing the eight generic bands through its mouldings.
    f = ARCADES
    active = {20841, 20904, 24427, 24490, 28012, 28075, 31597, 31660}
    for i, layer, detail, size, _, m in nearby(ROOT, f.strip(-2.0, 1.0, 10.0).bounds):
        if i not in active:
            continue
        focus = Leg(
            "front",
            (*f.frame.world((0, -0.95)), 0.0),
            (*f.frame.world((2.0, -0.95)), 0.0),
        )
        out = cut(m, focus, -1.2, 1.14, 7.77, 27.50)
        if layer != 2 or len(out) == 0 or np.array_equal(m, out):
            raise ValueError(f"Check arcade balcony run {i}")
        active.remove(i)
        patch.replace(i, len(m), size, layer, detail, out)
    if active:
        raise ValueError(active)
    # Three rows of sash windows line up with seven openings across the
    # photograph. Their actual heights and shutters are approximations.
    wall.box(-7.74, -0.08, 7.74, 0.146, 14.31, 23.94, STONE, bottom=True)
    for h in (17.43, 20.72, 23.83):
        wall.box(-7.77, 0.135, 7.77, 0.24, h - 0.097, h + 0.017, LIME, MID, bottom=True)
    for j in range(3):
        sill = 14.75 + 3.16 * j
        top = sill + 2.18
        for n in range(-3, 4):
            x = n * 2.206
            wall.box(
                x - 0.729, 0.122, x + 0.729, 0.216, sill - 0.12, top + 0.128, LIME, MID
            )
            wall.wall(
                (x - 0.581, 0.243), (x + 0.581, 0.243), sill, top, (34, (142, 151, 154))
            )
            wall.box(
                x - 0.79,
                0.14,
                x + 0.79,
                0.365,
                sill - 0.102,
                sill + 0.016,
                WARM,
                MID,
                bottom=True,
            )
            wall.beam((x, 0.28, sill), (x, 0.28, top), 0.064, LIME, CLOSE)
            wall.beam(
                (x - 0.58, 0.274, top - 0.56),
                (x + 0.58, 0.274, top - 0.56),
                0.052,
                LIME,
                CLOSE,
            )
            if (n, j) in ((-2, 1), (1, 0), (2, 2)):
                wall.wall(
                    (x - 0.579, 0.299),
                    (x + 0.579, 0.299),
                    sill + 0.65,
                    top - 0.02,
                    (0, (100, 84, 66)),
                    MID,
                )
            for s in (-1, 1):
                u = x + s * 0.89
                wall.box(
                    u - 0.146,
                    0.13,
                    u + 0.146,
                    0.234,
                    sill,
                    top,
                    (0, (103, 115, 117)),
                    MID,
                )
            wall.beam(
                (x - 0.61, 0.349, sill + 0.613),
                (x + 0.61, 0.349, sill + 0.613),
                0.046,
                IRON,
                MID,
            )
            for k in range(-2, 3):
                u = x + k * 0.285
                wall.beam((u, 0.34, sill), (u, 0.34, sill + 0.614), 0.038, IRON, CLOSE)
    left, right, tip = (-6.91, 0.158, 23.97), (6.91, 0.158, 23.97), (0.0, 0.158, 26.21)
    wall.tri(left, right, tip, LIME)
    for a, b in [(left, tip), (tip, right), (right, left)]:
        wall.beam(a, b, 0.235, STONE, FAR, ends=True)
    wall.box(-0.65, 0.17, 0.65, 0.25, 24.21, 25.24, GLASS, MID)
    wall.beam((0, 0.286, 24.21), (0, 0.286, 25.24), 0.076, WARM, MID)


def trees(patch):
    """Raise the three low crowns without moving roots off surveyed locations."""
    from paris_berges92 import girths, lift_crown

    inventory = girths()
    # Class 5 around Grande-Truanderie and Lavandières, sparse readings
    # on Petite-Truanderie. Fit short trees to the nearest measured row.
    for block, locations in [
        (39763, [(4291.13, -644.6, 4.48, 2.14), (4302.77, -633.16, 4.51, 2.10)]),
        (41866, [(4173.65, -244.34, 5.1, 2.5)]),
    ]:
        bounds = sh.MultiPoint([(x, z) for x, z, *_ in locations]).buffer(1.0).bounds
        floors = []
        g = Mesh(np.asarray)
        for i, layer, _, size, box, mesh in nearby(ROOT, bounds):
            if layer == 0:
                floors.append(patch.terrain(i, size, box, mesh)[-1])
            if i == block:
                rows = mesh.copy()
                packed = size
        ground = Ground(floors)
        for x, z, height, clearance in locations:
            (row,) = np.flatnonzero(np.hypot(rows[:, 0] - x, rows[:, 2] - z) < 0.05)
            lift_crown(
                g, rows[row], ground(*rows[row, [0, 2]]), height, inventory, clearance
            )
        patch.replace(block, len(rows), packed, 3, 0, rows)
        patch.add(g)


def arcades(patch):
    f = ARCADES
    # Three arches visible from rue Sainte-Opportune. The eastern one
    # belongs to the next parcel, not to the existing party wall.
    west = ((0.615, -0.013), (12.642, -0.004))
    east = ((0.617, -0.0112), (12.645, -0.0085))
    bays = [(v, 1.93, *(west if v < 1 else east), 13.56) for v in (-5.8, -0.95, 3.90)]
    opening(patch, 14141, f, bays[:2])
    opening(patch, 14166, f, bays[2:])
    g = Mesh(f.frame.world)
    for b in bays:
        vault(g, b, 11.86)
    for side, face in ((-1, west[0]), (1, west[1])):
        wall = facade(g, face, side, -0.95)
        for v in (-7.27, -2.425, 2.425, 7.27):
            wall.box(v - 0.34, -0.065, v + 0.34, 0.084, 8.20, 11.86, LIME)
            wall.box(v - 0.398, -0.075, v + 0.398, 0.134, 8.19, 9.034, STONE)
            wall.box(v - 0.412, -0.08, v + 0.412, 0.166, 11.54, 11.78, WARM)
            if abs(v) < 3:
                lantern(wall, v, 12.94)
        wall.box(-7.74, -0.08, 7.74, 0.19, 13.95, 14.22, STONE, bottom=True)
        wall.box(-7.82, -0.10, 7.82, 0.29, 14.22, 14.32, LIME, bottom=True)
        if side == -1:
            street_front(patch, wall)
    patch.add(g)


def shopfront(g, u, t, v, side, base, paint, category):
    depth = v - side * 0.068
    left, right = (u, t) if side > 0 else (t, u)
    high = base + 2.56
    g.quad(
        (left, depth, base + 0.29),
        (right, depth, base + 0.29),
        (right, depth, high),
        (left, depth, high),
        (45, (62, 73, 71), category),
        FAR,
        ((0, 1), (1, 1), (1, 0), (0, 0)),
    )
    for x in (u + 0.047, (u + t) / 2, t - 0.047):
        g.box(
            x - 0.044,
            v - side * 0.026,
            x + 0.044,
            v - side * 0.127,
            base + 0.18,
            high + 0.11,
            paint,
        )
    for y, h, mat in [
        (base - 0.13, base + 0.31, paint),
        (base + 2.09, base + 2.14, GOLD),
        (high, high + 0.225, paint),
    ]:
        g.box(u, v - side * 0.03, t, v - side * 0.148, y, h, mat, bottom=True)


def village(patch):
    from paris_marais90_detail import planted

    f = VILLAGE
    face = (0.001, -0.061)
    back = (9.236, -0.059)
    w = 1.195
    ceiling = 12.52
    opening(patch, 14078, f, [(0.0, w, face, back, ceiling)])
    g = Mesh(f.frame.world)
    g.quad(
        surface(face, -w, ceiling),
        surface(back, -w, ceiling),
        surface(back, w, ceiling),
        surface(face, w, ceiling),
        LIME,
    )
    for side in (-1, 1):
        v = w * side
        g.wall(surface(face, v, 0)[:2], surface(back, v, 0)[:2], 8.9, ceiling, LIME)
        for i, (u, t) in enumerate(pairwise([0.36, 3.15, 5.92, 8.96])):
            shopfront(
                g,
                u + 0.045,
                t - 0.045,
                v,
                side,
                f.floor((u + t) / 2),
                GREEN if side > 0 else BLUE,
                (i % 2) * 32,
            )
        # The rear walls narrow in the photogrammetric block. Follow the
        # two original faces, never cut a continuation beyond the court.
        for i, (u, t) in enumerate(pairwise([9.52, 12.98, 16.75])):
            v = 1.45 - 0.0062 * (u - 9.15) if side > 0 else -1.23 - 0.022 * (u - 9.31)
            shopfront(
                g,
                u + 0.06,
                t - 0.06,
                v,
                side,
                9.57 + 0.04 * i,
                RED if side > 0 else GREEN,
                32 * i,
            )
        for u in (10.03, 13.11, 16.27):
            v = side * 1.03
            h = 9.54 + 0.012 * (u - 9.0)
            g.box(
                u - 0.154,
                v - 0.154,
                u + 0.154,
                v + 0.154,
                h - 0.12,
                h + 0.68,
                (0, (160, 89, 51)),
            )
            g.box(
                u - 0.173,
                v - 0.173,
                u + 0.173,
                v + 0.173,
                h + 0.65,
                h + 0.72,
                (0, (188, 113, 67)),
                MID,
            )
            planted(g, u, v, h + 0.42, 0.21)
        tail = (
            [17.26, 20.76, 24.33, 27.32, 30.5, 33.64]
            if side > 0
            else [24.78, 27.52, 30.52, 33.57]
        )
        for i, (u, t) in enumerate(pairwise(tail)):
            v = 1.45 - 0.0062 * (u - 9.15) if side > 0 else -1.60 + 0.012 * (u - 24.78)
            shopfront(
                g,
                u + 0.062,
                t - 0.075,
                v,
                side,
                9.54 + 0.012 * (u - 9.0),
                [BLUE, RED, GREEN][i % 3],
                (i % 2) * 32,
            )
        for u in (25.1, 30.24):
            planted(g, u, side * 1.03, 9.54 + 0.012 * (u - 9.0), 0.33)
    # Last shop at the blind end of the customer court.
    end = facade(g, (33.958, 0.06), -1)
    end.box(-1.26, -0.1, 1.26, 0.14, 9.68, 12.86, GREEN)
    end.wall((-1.15, 0.18), (1.15, 0.18), 10.18, 12.30, GLASS)
    end.box(-0.046, 0.134, 0.046, 0.2, 10.05, 12.4, IVORY, MID)
    sign(end, "ATELIER", 1.56, 0.199, 12.59, GOLD)

    for u in (0.38, 4.52, 8.93):
        g.box(
            u - 0.13,
            -w,
            u + 0.13,
            w,
            ceiling - 0.12,
            ceiling - 0.01,
            WARM,
            FAR,
            bottom=True,
        )
        g.box(
            u - 0.12,
            -0.40,
            u + 0.12,
            0.40,
            ceiling - 0.15,
            ceiling - 0.113,
            (0, (253, 224, 170)),
            MID,
            bottom=True,
        )
    # Mbzt, 91 rue Saint-Honoré. Green fascia, paired lanterns and
    # fanlight above the lintel of the rectangular covered entrance.
    wall = facade(g, face, -1)
    wall.box(-w, -0.033, w, 0.12, 12.55, 13.37, GREEN, bottom=True)
    sign(wall, "VILLAGE ST HONORÉ", 2.26, 0.152, 12.93, IVORY)
    for y in (12.52, 13.36):
        wall.box(
            -w - 0.055, -0.05, w + 0.055, 0.171, y, y + 0.056, GOLD, MID, bottom=True
        )
    for side in (-1, 1):
        x = side * (w + 0.209)
        wall.box(x - 0.207, -0.036, x + 0.207, 0.10, 9.03, 13.45, LIME)
        wall.box(x - 0.24, -0.05, x + 0.24, 0.17, 9.03, 9.68, WARM)
        lantern(wall, x, 13.07)
    for a, b in pairwise(np.linspace(0, np.pi, 17)):

        def fan(t, r, z):
            return r * np.cos(t), z, 13.44 + r * np.sin(t)

        wall.tri((0, 0.09, 13.44), fan(a, 1.20, 0.09), fan(b, 1.20, 0.09), GLASS)
        wall.quad(
            fan(a, 1.20, 0.14),
            fan(b, 1.20, 0.14),
            fan(b, 1.39, 0.14),
            fan(a, 1.39, 0.14),
            STONE,
        )
    for x in (-0.68, 0.0, 0.68):
        wall.beam(
            (x, 0.137, 13.44),
            (x, 0.137, 13.44 + np.sqrt(1.44 - x * x)),
            0.066,
            LIME,
            MID,
        )
    g.batches[MID].extend(g.batches.pop(TRIM))
    patch.add(g)


def hongrie(patch):
    # The courtyard link is covered. The ends on Montmartre and
    # Montorgueil are private. Preserve the pastry shop on the east.
    f = HONGRIE
    a, b = (23.268, -0.053), (30.832, -0.017)
    w = 0.715
    opening(patch, 15420, f, [(0.0, w, a, b, 10.18)])
    g = Mesh(f.frame.world)
    g.quad(
        surface(a, -w, 10.18),
        surface(a, w, 10.18),
        surface(b, w, 10.18),
        surface(b, -w, 10.18),
        WARM,
    )
    for v in (-w, w):
        g.wall(surface(a, v, 0)[:2], surface(b, v, 0)[:2], 6.97, 10.18, LIME)
        g.beam(surface(a, v, 7.49), surface(b, v, 7.49), 0.079, STONE, FAR)
    for u in (24.0, 27.0, 30.0):
        g.box(u - 0.11, -0.16, u + 0.11, 0.16, 10.07, 10.17, IRON, MID, bottom=True)
        g.box(
            u - 0.084, -0.139, u + 0.084, 0.139, 10.05, 10.08, IVORY, MID, bottom=True
        )
    # The west face kinks just before the threshold. Restrict the
    # inscription to the stone plane instead of wrapping the corner.
    wall = facade(g, (49.955, 0.424), 1, 0.41)
    wall.box(-0.93, -0.016, 0.93, 0.051, 6.85, 9.98, GREEN)
    for x in (-0.98, 0.98):
        wall.box(x - 0.093, -0.035, x + 0.093, 0.151, 6.74, 10.34, STONE)
    for x in (-0.46, 0.46):
        for y, h in [(7.21, 7.90), (8.11, 9.58)]:
            wall.box(x - 0.395, 0.049, x + 0.395, 0.085, y, h, (0, (29, 74, 61)), MID)
        wall.box(x - 0.38, 0.05, x + 0.38, 0.091, 7.95, 8.04, GREEN, MID)
    wall.box(-0.029, 0.026, 0.029, 0.138, 6.86, 9.96, GREEN)
    wall.box(-0.156, 0.128, -0.094, 0.183, 7.93, 8.06, GOLD, MID)
    wall.box(-1.112, -0.018, 1.112, 0.161, 9.99, 10.38, LIME, bottom=True)
    sign(wall, "PASSAGE DE LA REINE DE HONGRIE", 1.91, 0.186, 10.19, IRON)
    g.batches[MID].extend(g.batches.pop(TRIM))
    patch.add(g)


def build(path):
    patch = current()
    for district, plan, detail in [
        ("Dauphine", Island(), seats),
        ("Halles", Pedestrians(), railings),
    ]:
        blocks = recut(ROOT, patch, plan, np.asarray, np.asarray, district, (5, 36))
        detail(patch, Ground(blocks))
    village(patch)
    arcades(patch)
    hongrie(patch)
    trees(patch)
    print(sorted(patch.records), patch.base, patch.next)
    patch.save(path)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    build(cli.parse_args().out)
