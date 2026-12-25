"""Colonne de Juillet, place de la Bastille, station and port de l'Arsenal.

The air gap below line 1 is real geometry. The quays, stair treads, viaduct
and water share the same frame and collision surfaces as the flight.
"""

import argparse
from itertools import pairwise
from math import cos, pi, sin, tau
from pathlib import Path

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_faubourg import LAYERS, ROOT
from paris_halles import Overlay, nearby
from paris_halles_mesh import (
    BALUSTRADE,
    CLOSE,
    FAR,
    GLASS,
    IRON,
    LIME,
    MID,
    STONE,
    TRIM,
    WARM,
    WOOD,
    Mesh,
    sides,
)
from paris_industrial import lathe, loft, pipe
from paris_mandela import TerrainCut
from paris_montmartre import lettering
from paris_nation import (
    COPPER,
    GREEN,
    OXIDE,
    PAINT,
    PATH,
    SHADOW,
    Castings,
    crest,
    weld,
)
from paris_statues import AUREATE, GILT, block, bulb, frame, head

ORIGIN = (5808.974, 456.467)
AXIS = 0.300
BASE = Frame(*ORIGIN, AXIS)
WATER = 2.598
LEVEL = 3.852
STREET = 11.887
BASIN = (29, (46, 96, 92), 4)
BRASS = (44, (252, 194, 81), 221)
STEEL = (43, (100, 130, 126))
SKY = (34, (77, 111, 118), 4)
MASONRY = (21, (155, 143, 118))
CONCRETE = (21, (188, 178, 154))
NIGHT = (17, (211, 116, 46))
DARK = (43, (36, 48, 53))
LANTERN = (17, (214, 204, 163))

# BD TOPO BATIMENT0000000000164248, expressed in the canal frame. This
# is the erroneous housing shell, not the footprint of its replacement.
STATION = [
    (39.5, 125.0),
    (36.5, 125),
    (-3.1, 125.8),
    (-6.5, 126.1),
    (-7.5, 126),
    (-12, 125.3),
    (-18.2, 123),
    (-25.7, 119.1),
    (-27.7, 122.1),
    (-30, 120.4),
    (-33.2, 117.7),
    (-35.2, 115.4),
    (-40.9, 120.8),
    (-40.5, 123.7),
    (-40.8, 141.3),
    (-39.3, 141.2),
    (-25.6, 141.5),
    (-5.3, 141.3),
    (-2.7, 141.3),
    (11.8, 141.2),
    (27.3, 141),
    (27.4, 144.9),
    (39.3, 145.1),
]
# IGN SURFACE_HYDROGRAPHIQUE 199818. Retain the kink at the marina,
# widening towards the lock, not the underground continuation (238554).
BANK = [
    (-5.26, 103.71),
    (6.79, 103.76),
    (7.12, 115.99),
    (6.15, 116.67),
    (6.73, 125.55),
    (6.73, 141.49),
    (10.42, 143.25),
    (11.93, 145.4),
    (30.09, 150.66),
    (7.15, 239.93),
    (-2.41, 283.82),
    (-5.74, 284.53),
    (-5.43, 288.94),
    (-0.97, 289.13),
    (5.08, 297.2),
    (5.07, 300.55),
    (3.04, 300.76),
    (4.84, 504.53),
    (20.55, 608.43),
    (22.99, 608.2),
    (34.41, 682.34),
    (33.29, 684.46),
    (3.64, 703.68),
    (-1.47, 704.42),
    (-10.66, 699.42),
    (-17.33, 695.1),
    (-32.27, 685.38),
    (-33.42, 143.30),
    (-4.29, 143.40),
]


def remove_station(patch, water):
    limit = sh.Polygon(STATION).buffer(0.625)
    expected = {15920: (41, 41), 15970: (62, 25), 7827: (36, 12)}
    for i, layer, detail, size, _, q in nearby(ROOT, (5538, 535, 5850, 1192)):
        if layer == 3:
            x, z = BASE.local(q[:, [0, 2]]).T
            remove = sh.contains_xy(water, x, z)
            if np.any(remove):
                # The old aerial trees include two crowns on the passerelle.
                if i not in {38871, 39703, 40115} or remove.sum() > 2:
                    raise ValueError(f"Unexpected tree in the port {i}")
                patch.replace(i, len(q), size, layer, detail, q[~remove])
        if i not in expected:
            continue
        uv = BASE.local(q["p"].mean(1)[:, ::2])
        remove = sh.contains_xy(limit, *uv.T)
        if (len(q), int(remove.sum())) != expected.pop(i) or not np.isin(
            q["id"][remove], (0,) if layer == 2 else (10, 15, 16)
        ).all():
            raise ValueError(f"Station shell changed in block {i}")
        patch.replace(i, len(q), size, layer, detail, q[~remove])
    if expected:
        raise ValueError("Station not found")


class Arsenal(TerrainCut):
    ground_ids = (5, 20)

    def __init__(self):
        self.world, self.local = BASE.world, BASE.local
        self.rim = {}
        self.water = sh.Polygon(BANK)
        # Tight wharfs alongside the lower basin. The open forecourt and
        # station are a separate width to keep the tree-lined road intact.
        self.inside = sh.union_all(
            [
                sh.box(-40.89, 92.67, 39.46, 143.92),
                self.water.buffer(2.94, join_style="mitre", mitre_limit=1.6),
            ]
        )
        self.inside = sh.segmentize(self.inside, 12.37)
        self.cutout = sh.transform(
            self.inside.buffer(2.193, join_style="mitre"), self.world
        )

    def height(self, x, z):
        if z < 143.925:
            if z < 123:
                return STREET + 0.057 * (z - 104) / 19
            return float(np.interp(z, [123, 138, 143.92], [11.944, 11.856, LEVEL]))
        return LEVEL

    def floors(self, g):
        self.transition(g, PATH)
        # A continuous bed avoids a second river reflection below the canal.
        # The vertical quays and open ramps above the dry bed are built below.
        g.slab(self.water, WATER, BASIN)
        # Bring the buried strip back to the exact pavement level along
        # the outer boundary, including the tile joints crossed by the quay.
        inset = self.inside.buffer(-0.146, join_style="mitre")
        border = self.inside.boundary
        g.slab(inset.difference(self.water), WATER, (0, (81, 77, 68)))
        g.slab(
            self.inside.difference(inset),
            lambda x, z: (
                self.height(x, z) if border.distance(sh.Point(x, z)) < 1e-6 else WATER
            ),
            MASONRY,
        )

    def banks(self, g):
        # The apron wraps the railway. It must not fill the water or the
        # foot passage next to it with a solid block.
        stairs = sh.box(7.51, 99.84, 14.18, 125.718)
        top = sh.Polygon(
            [
                (-40.89, 92.67),
                (39.46, 92.67),
                (39.46, 125.005),
                (-6.0, 125.84),
                (-14.11, 124.87),
                (-24.13, 120.41),
                (-33.66, 113.78),
                (-40.89, 119.74),
            ]
        )
        lip = top.difference(sh.box(-5.43, 103.71, 7.51, 127)).difference(stairs)
        apron = self.inside.difference(self.water)
        north = sh.intersection(apron, lip)
        south = apron.difference(lip)
        # The quay is divided so the side walls have short, well-localised
        # triangles even when the facade is seen end-on.
        for region, y, mat in [
            (north, STREET, PATH),
            (south, LEVEL, (36, (169, 158, 135))),
        ]:
            for poly in sh.get_parts(region):
                if poly.geom_type != "Polygon" or poly.area < 0.01:
                    continue
                g.slab(poly, y, mat)
                for boundary in (poly.exterior, *poly.interiors):
                    for a, b in pairwise(boundary.coords):
                        if np.linalg.norm(np.subtract(a, b)) < 0.001:
                            continue
                        g.wall(a, b, WATER - 0.361, y, MASONRY)
        # Vertical north wall, eased corners, limestone coping and railings.
        for x, z, d in [(-5.62, 104.1, -1), (14.493, 99.62, 1)]:
            g.box(
                x - 0.23, z, x + 0.23, 125.863, LEVEL - 0.11, STREET + 0.803, CONCRETE
            )
            g.box(x - 0.27, z, x + 0.27, 125.863, STREET + 0.8, STREET + 1.018, LIME)
            for t in np.arange(z + 0.37, 124.67, 2.38):
                g.beam(
                    (x - 0.246 * d, t, 4.0),
                    (x - 0.246 * d, t, 12.64),
                    0.034,
                    WARM,
                    CLOSE,
                )
            g.beam(
                (x - 0.254 * d, z, 11.933),
                (x - 0.254 * d, 125.763, 11.933),
                0.057,
                NIGHT,
                MID,
            )
        g.box(-5.91, 103.191, 7.55, 103.71, 7.522, STREET + 0.814, CONCRETE)
        g.box(-5.94, 103.151, 7.61, 103.756, STREET + 0.811, STREET + 1.017, LIME)
        g.box(-5.44, 103.695, 7.651, 103.756, WATER - 0.1, 7.524, DARK)
        for k in range(-5, 8):
            g.beam((k, 103.781, WATER), (k, 103.781, 7.52), 0.097, IRON, MID)
        g.box(-5.552, 103.611, 7.5, 103.914, 7.472, 7.761, SHADOW)
        # Narrow walkway on the west side under the bridge.
        g.box(-9.27, 125.64, -5.04, 143.22, LEVEL - 0.19, LEVEL + 0.035, CONCRETE)
        # Trim and bollards are aligned to the actual basin outline.
        for a, b in sides(BANK):
            p, q = np.array(a), np.array(b)
            if min(a[1], b[1]) < 143.24:
                if max(a[1], b[1]) > 142.9 and abs(a[1] - b[1]) > 10:
                    g.wall(a, b, WATER - 0.251, LEVEL, MASONRY)
                continue
            h = np.linalg.norm(q - p)
            n = (q - p) / h
            away = np.array([n[1], -n[0]])
            g.beam((*p, LEVEL + 0.016), (*q, LEVEL + 0.016), 0.314, CONCRETE, FAR, 0.16)
            g.beam((*p, WATER + 0.183), (*q, WATER + 0.183), 0.142, SHADOW, MID, 0.202)
            if h < 9:
                continue
            for u in np.arange(3.128, h, 9.742):
                x, z = p + u * n + away * 0.32
                lathe(
                    g,
                    x,
                    z,
                    [
                        (LEVEL - 0.032, 0.197),
                        (LEVEL + 0.07, 0.206),
                        (LEVEL + 0.117, 0.115),
                        (LEVEL + 0.315, 0.116),
                        (LEVEL + 0.353, 0.175),
                        (LEVEL + 0.433, 0.153),
                    ],
                    DARK,
                    MID,
                    8,
                    True,
                )
                g.beam(
                    (x - away[0] * 0.43, z - away[1] * 0.43, WATER + 0.094),
                    (x - away[0] * 0.43, z - away[1] * 0.43, LEVEL - 0.135),
                    0.243,
                    SHADOW,
                    MID,
                    0.229,
                )


def stairway(g):
    # 55 limestone treads in three flights, separated by the two actual
    # landings. Set the top landing to the forecourt, the bottom to the quay.
    x0, x1 = 7.51, 14.18
    flights = [(99.84, 102.281, 6), (104.182, 112.918, 24), (114.907, 124.367, 25)]
    drop = (STREET - LEVEL) / sum(n for _, _, n in flights)
    y = STREET
    prev = flights[0][0]
    for begin, end, n in flights:
        if begin > prev:
            g.box(x0, prev, x1, begin, LEVEL - 0.12, y, STONE, FAR, cap=LIME)
            for x in (10.681, 10.971):
                g.beam((x, prev, y + 0.938), (x, begin, y + 0.938), 0.058, IRON, MID)
        step = (end - begin) / n
        for j in range(n):
            a = begin + step * j
            # Only faces exposed to the air. No coplanar internal staircase.
            g.quad(
                (x0, a, y - drop), (x1, a, y - drop), (x1, a, y), (x0, a, y), WARM, FAR
            )
            y -= drop
            b = a + step
            if y > LEVEL + 0.001:
                g.quad((x0, a, y), (x0, b, y), (x1, b, y), (x1, a, y), LIME, FAR)
            g.beam(
                (x0, a + 0.015, y + 0.027),
                (x1, a + 0.015, y + 0.027),
                0.028,
                NIGHT,
                CLOSE,
                0.053,
            )
        for x in (7.823, 10.681, 10.971, 13.946):
            for j in range(0, n + 1, 4):
                z = begin + step * j
                h = y + (n - j) * drop
                g.beam((x, z, h - 0.191), (x, z, h + 0.938), 0.052, IRON, MID)
            g.beam(
                (x, begin, y + n * drop + 0.938), (x, end, y + 0.938), 0.061, IRON, MID
            )
            g.beam(
                (x, begin, y + n * drop + 0.817),
                (x, end, y + 0.817),
                0.027,
                IRON,
                CLOSE,
            )
        # Low sloping coping on the water side, in front of the deep opening.
        for x in (7.47,):
            if begin > prev:
                g.box(
                    x - 0.206,
                    prev,
                    x + 0.206,
                    begin,
                    WATER - 0.05,
                    y + n * drop + 1.062,
                    STONE,
                )
            top = y + n * drop + 1.062
            base = y + 1.062
            for i in (-0.206, 0.206):
                g.quad(
                    (x + i, begin, WATER - 0.076),
                    (x + i, end, WATER - 0.076),
                    (x + i, end, base),
                    (x + i, begin, top),
                    WARM,
                )
            g.beam((x, begin, top), (x, end, base), 0.439, LIME, FAR, 0.106, True)
        prev = end
    if abs(y - LEVEL) > 0.001:
        raise ValueError("Stair height mismatch")
    g.box(7.267, prev, 7.679, 125.72, LEVEL - 0.123, LEVEL + 1.05, STONE)
    # Tactile strips and the lights running down the upper side of the stair.
    for z, b, t in [(99.46, x0 + 0.47, x1 - 0.47), (125.27, x0 + 0.41, x1 - 0.41)]:
        h = STREET if z < 100 else LEVEL
        for i in np.arange(b, t, 0.142):
            g.beam(
                (i, z - 0.167, h + 0.014),
                (i, z + 0.167, h + 0.014),
                0.049,
                IRON,
                TRIM,
                0.019,
            )


def path_bend(x):
    return -0.018 * (x + 3) - 0.01021 * max(0.0, -x - 5.8) ** 2


def viaduct(g):
    """Line 1 follows a curve at the west end. Deck, platforms and skylight
    are separated so a flight over the running rails sees the track bed."""

    def point(x, v, h):
        return x, v + path_bend(x), h + 0.0023 * x

    def span(a, b, l, r, lo, hi, mat, reach=FAR):
        floor = [point(a, l, lo), point(b, l, lo), point(b, r, lo), point(a, r, lo)]
        ceiling = [point(a, l, hi), point(b, l, hi), point(b, r, hi), point(a, r, hi)]
        g.quad(*floor, mat, reach)
        g.quad(*ceiling[::-1], mat, reach)
        for i in (0, 2):
            g.quad(floor[i], floor[i + 1], ceiling[i + 1], ceiling[i], mat, reach)

    # Real canal supports sit outside both the water and the open towpath.
    for a, b in [(-40.72, -9.41), (16.47, 39.4)]:
        g.box(a, 126.44, b, 141.59, WATER - 0.38, 7.279, MASONRY)
        for z in (126.801, 139.59):
            g.box(a - 0.19, z - 0.49, b + 0.19, z + 0.49, 6.186, 7.404, CONCRETE)
        for i in np.arange(a + 1.5, b - 1, 4.417):
            g.box(i - 0.547, 141.21, i + 0.547, 142.27, LEVEL - 0.44, 7.102, CONCRETE)
    g.box(-6.145, 125.98, -4.91, 141.89, WATER - 0.37, 7.258, MASONRY)
    g.box(6.947, 125.84, 7.617, 141.731, WATER - 0.37, 7.258, MASONRY)
    for x in (-5.546, 7.284):
        g.box(x - 0.868, 141.022, x + 0.868, 142.304, WATER - 0.29, 7.088, CONCRETE)
        g.box(x - 1.11, 141.011, x + 1.11, 142.567, 6.312, 7.186, STONE)
    # Cap nearest the visible south towpath, stone retaining walls at the sides.
    for a, b in [(-40.746, -33.51), (27.29, 39.41)]:
        g.box(a, 131.045, b, 144.27, LEVEL - 0.391, 11.971, MASONRY)
        g.box(a - 0.07, 141.13, b + 0.07, 144.405, 11.917, 12.158, CONCRETE)
        g.box(a - 0.016, 144.011, b + 0.016, 144.346, 12.054, 12.871, WARM)
    for a, b in [(-40.736, -34.17), (33.111, 39.41)]:
        g.box(a, 118.971, b, 141.334, 6.451, 11.937, MASONRY)
    # Ribbed underside. Restrict transverse beams to the width of the bridge.
    for j in range(9):
        z = 126.535 + 1.796 * j
        g.beam((-9.38, z, 6.947), (16.62, z, 6.947), 0.279, SHADOW, FAR, 0.498)
        g.beam((-9.38, z, 6.717), (16.62, z, 6.717), 0.426, STEEL, MID, 0.103)
    for i in np.linspace(-9.7, 16.9, 14):
        g.beam((i, 126.238, 6.979), (i, 140.928, 6.979), 0.163, SHADOW, MID, 0.381)
    for x in (8.942, 13.42):
        for z in (127.51, 130.9, 134.311, 137.813):
            g.box(
                x - 0.102, z - 0.43, x + 0.102, z + 0.43, 6.869, 6.926, LANTERN, CLOSE
            )
    bounds = np.linspace(-40.46, 39.429, 39)
    for a, b in pairwise(bounds):
        span(a, b, 125.79, 141.481, 7.105, 7.489, SHADOW)
        span(a, b, 130.582, 136.128, 7.487, 7.541, (0, (81, 73, 71)))
        for z in (131.067, 132.688, 134.013, 135.634):
            g.beam(point(a, z, 7.694), point(b, z, 7.694), 0.133, STEEL, MID, 0.193)
        for i in np.linspace(a, b, 4, endpoint=False):
            g.beam(
                point(i, 130.682, 7.592),
                point(i, 135.983, 7.592),
                0.169,
                DARK,
                CLOSE,
                0.113,
            )
        for side in (-1, 1):
            outer = 133.369 + side * 7.741
            inner = 133.369 + side * 2.83
            l, r = sorted([outer, inner])
            span(a, b, l, r, 7.421, 7.946, PATH)
            g.beam(
                point(a, inner + 0.241 * side, 7.968),
                point(b, inner + 0.241 * side, 7.968),
                0.224,
                PAINT,
                MID,
                0.031,
            )
            # Slim glazed curtain, framed panels and real daylight between the rafters.
            for lo, hi, mat in [
                (7.962, 8.677, STEEL),
                (8.67, 10.954, BALUSTRADE),
                (10.954, 11.711, SKY),
            ]:
                g.quad(
                    point(a, outer, lo),
                    point(b, outer, lo),
                    point(b, outer, hi),
                    point(a, outer, hi),
                    mat,
                    FAR,
                )
            for h in (7.541, 8.666, 9.738, 10.969, 11.71):
                g.beam(
                    point(a, outer, h),
                    point(b, outer, h),
                    0.127,
                    LIME if h > 10 else STEEL,
                    MID,
                    0.147,
                )
            g.beam(point(a, outer, 7.33), point(a, outer, 11.912), 0.138, CONCRETE, FAR)
            g.beam(point(a, inner, 7.928), point(a, inner, 11.73), 0.091, COPPER, MID)
            g.beam(
                point(a, inner, 10.713),
                point(a, inner + side * 1.126, 11.765),
                0.079,
                STEEL,
                MID,
            )
            span(a, b, l - 0.064, r + 0.064, 11.717, 12.009, CONCRETE)
            g.beam(point(a, inner, 11.742), point(a, outer, 11.742), 0.122, STEEL, MID)
            g.beam(
                point(a, outer + side * 0.045, 7.712),
                point(b, outer + side * 0.045, 8.651),
                0.087,
                GREEN,
                MID,
            )
            g.beam(
                point(a, outer + side * 0.055, 8.651),
                point(b, outer + side * 0.055, 7.712),
                0.087,
                GREEN,
                MID,
            )
        if abs(a) < 29:
            g.beam(
                point(a, 130.619, 11.795),
                point(a, 136.152, 11.795),
                0.204,
                STEEL,
                MID,
                0.232,
            )
    # Low parapet, periodic slate roof seams and trims.
    for i in range(-31, 34, 4):
        for v in (126.491, 140.144):
            g.beam(
                point(i, v - 0.54, 12.037),
                point(i, v + 0.73, 12.037),
                0.059,
                WARM,
                CLOSE,
            )
    for x in (-27, -14, -1, 12, 25):
        a, b = x - 2.31, x + 2.31
        v = 138.712
        g.beam(
            point(a, v, 8.47), point(b, v, 8.47), 0.449, (0, (129, 61, 44)), MID, 0.149
        )
        for k in (x - 1.763, x + 1.763):
            g.beam(point(k, v, 7.91), point(k, v, 8.41), 0.14, IRON, MID)
        f = lambda u, h, d, x=x: point(x + u, 139.97 + d, h)
        g.quad(
            f(-1.69, 10.03, 0),
            f(1.69, 10.03, 0),
            f(1.69, 10.94, 0),
            f(-1.69, 10.94, 0),
            (0, (27, 53, 85)),
            MID,
        )
        lettering(g, f, "BASTILLE", 10.258, 0.086, 0.061, PAINT, CLOSE)
    # The lock approach has two small enamel signs on the eastern abutment,
    # offset from the cut stone piers and the towpath opening.
    for x, rows in [
        (19.188, [("VHF", 5.606, 0.037), ("20", 5.354, 0.043)]),
        (20.012, [("4,27", 5.431, 0.032)]),
    ]:
        f = lambda u, h, d, x=x: (x + u, 141.731 + d, h)
        g.box(
            x - 0.399,
            141.523,
            x + 0.399,
            141.682,
            5.193,
            5.942,
            (0, (164, 30, 31)),
            MID,
        )
        g.box(x - 0.333, 141.653, x + 0.333, 141.728, 5.241, 5.886, PAINT, MID)
        for text, bottom, size in rows:
            lettering(g, f, text, bottom, size, 0.011, DARK, CLOSE)
    for x in (-4.64, 4.64):
        for s, material in [(-1, GREEN), (1, PAINT)]:
            g.tri(
                (x, 142.413, 6.752),
                (x + s * 0.415, 142.413, 7.173),
                (x, 142.413, 7.594),
                material,
                MID,
            )
    for i in np.arange(-4.81, 6.69, 0.537):
        for sign in (-1, 1):
            g.beam(
                (i, 142.016, 6.989 + 0.196 * sign),
                (i + 0.517, 142.016, 6.989 - 0.196 * sign),
                0.05,
                GREEN,
                MID,
            )
    for i in np.arange(7.91, 26.24, 4.752):
        g.post((i, 144.163), 0.116, LEVEL - 0.048, LEVEL + 0.219, DARK, MID)
        g.post((i, 144.163), 0.155, LEVEL + 0.214, LEVEL + 0.277, IRON, MID)


class GildedColumn(Castings):
    def emit(self):
        for layer, detail, faces in super().emit():
            # The generic pipe builder makes matte end caps. The torch and
            # limbs are one gilded casting right through their end faces.
            high = faces["p"][:, :, 1].min(axis=1) > 57.76
            faces["id"][high] = 44
            faces["tag"][high] = 221
            yield layer, detail, faces


def liberty(g):
    # Gilded sphere, supporting foot, opposite leg in suspension and a
    # countertwist of the shoulders. Points in a local metre frame.
    bulb(g, frame(), (0, 0, 57.154), (0.691, 0.691, 0.691), AUREATE, FAR, 32, 18)
    p = frame(-1.019, (0, 0, 57.797))

    def stroke(points, r, material=AUREATE, reach=FAR, n=9):
        pipe(g, [p(*a) for a in points], r, material, reach, n, True)

    def form(c, r, material=AUREATE, reach=FAR, n=10, m=6):
        bulb(g, p, c, r, material, reach, n, m)

    # Left toe on the ball, right knee bent. Calves and ankles narrow
    # independently of the thighs. The upper leg merges into the hip belt.
    stroke(
        [
            (0.027, 0.047, 0.044),
            (0.049, -0.089, 0.201),
            (0.065, -0.194, 0.392),
            (0.067, -0.178, 0.594),
            (0.079, -0.131, 0.841),
            (0.078, -0.219, 1.116),
            (0.064, -0.309, 1.474),
            (0.049, -0.351, 1.649),
        ],
        [0.058, 0.094, 0.069, 0.119, 0.096, 0.173, 0.221, 0.162],
        n=14,
    )
    stroke(
        [
            (-0.168, -0.301, 1.53),
            (-0.19, -0.344, 1.357),
            (-0.253, -0.523, 1.101),
            (-0.334, -0.72, 0.901),
            (-0.44, -0.996, 1.071),
            (-0.527, -1.333, 1.233),
            (-0.584, -1.51, 1.295),
            (-0.67, -1.584, 1.198),
            (-0.721, -1.671, 1.018),
        ],
        [0.171, 0.201, 0.175, 0.119, 0.146, 0.094, 0.065, 0.089, 0.033],
        n=13,
    )
    for k in range(5):
        form(
            (-0.04 + 0.032 * k, 0.089 + 0.011 * sin(k), 0.029),
            (0.021, 0.065, 0.034),
            BRASS,
            TRIM,
            7,
            3,
        )
    # Continuous anatomy through waist, ribs and clavicles.
    rings = []
    for z, x, v, a, b, twist in [
        (1.309, -0.055, -0.314, 0.196, 0.181, -0.16),
        (1.535, -0.071, -0.323, 0.306, 0.242, -0.1),
        (1.69, -0.114, -0.286, 0.263, 0.173, -0.042),
        (1.873, -0.138, -0.242, 0.228, 0.151, 0.018),
        (2.116, -0.161, -0.211, 0.288, 0.209, 0.081),
        (2.331, -0.173, -0.197, 0.366, 0.237, 0.117),
        (2.488, -0.176, -0.183, 0.413, 0.18, 0.134),
        (2.569, -0.153, -0.149, 0.173, 0.135, 0.062),
        (2.692, -0.139, -0.132, 0.119, 0.115, 0.029),
    ]:
        rings.append(
            [
                p(
                    x + a * cos(t),
                    v + b * sin(t) + twist * cos(t),
                    z + 0.05 * sin(t - 0.81),
                )
                for t in np.arange(20) * tau / 20
            ]
        )
    loft(g, rings, AUREATE, FAR, cap=True)
    head(g, p, -0.167, -0.073, 2.911, 0.196, AUREATE, GILT, FAR)
    for i in range(13):
        t = i * tau / 13
        form(
            (
                -0.161 + 0.193 * cos(t),
                -0.113 + 0.179 * sin(t),
                3.008 + 0.063 * cos(3 * t),
            ),
            (0.072, 0.081, 0.088),
            BRASS,
            CLOSE,
            8,
            4,
        )
    for s in (-1, 1):
        for j in range(3):
            stroke(
                [
                    (0.10 * s - 0.104, -0.172, 1.718 + j * 0.127),
                    (0.125 * s - 0.146, -0.03, 1.806 + j * 0.134),
                    (0.019 * s - 0.128, -0.034, 1.912 + j * 0.153),
                ],
                [0.046, 0.043, 0.027],
                BRASS,
                CLOSE,
                7,
            )
    for path in [
        [
            (-0.47, -0.273, 2.409),
            (-0.596, -0.229, 2.53),
            (-0.845, -0.087, 2.758),
            (-0.938, 0.017, 2.916),
            (-0.976, 0.147, 3.126),
            (-0.966, 0.279, 3.375),
        ],
        [
            (0.126, -0.08, 2.399),
            (0.289, 0.027, 2.341),
            (0.561, 0.181, 2.357),
            (0.708, 0.245, 2.454),
            (0.818, 0.284, 2.599),
            (0.955, 0.29, 2.799),
        ],
    ]:
        stroke(path, [0.157, 0.159, 0.119, 0.082, 0.107, 0.064], n=11)
        x, v, h = path[-1]
        form((x, v + 0.031, h + 0.082), (0.093, 0.096, 0.108))
        for t in np.linspace(-0.073, 0.047, 4):
            stroke(
                [
                    (x - 0.052, v + 0.061, h + 0.078 + t),
                    (x + 0.019, v + 0.131, h + 0.07 + t),
                    (x + 0.076, v + 0.059, h + 0.091 + t),
                ],
                0.022,
                BRASS,
                TRIM,
                6,
            )
    # Torch in the right hand, laurel-like split flame and a tipped star.
    stroke(
        [
            (-0.915, 0.271, 3.194),
            (-0.973, 0.324, 3.58),
            (-1.023, 0.375, 3.704),
            (-1.038, 0.386, 3.735),
        ],
        [0.047, 0.063, 0.151, 0.151],
        GILT,
        FAR,
        14,
    )
    for j in range(-2, 3):
        stroke(
            [
                (-1.038, 0.385, 3.704),
                (-1.057 + 0.058 * j, 0.39 + 0.027 * j, 3.854),
                (-1.117 + 0.081 * j, 0.457, 3.984 - 0.032 * abs(j)),
                (-1.053 + 0.091 * j, 0.453, 4.089 - 0.095 * abs(j)),
            ],
            [0.068, 0.064, 0.043, 0.006],
            BRASS if j % 2 == 0 else AUREATE,
            FAR,
            7,
        )
    g.beam(p(-0.173, 0.032, 3.064), p(-0.173, 0.032, 3.31), 0.033, AUREATE, MID)
    for a in np.arange(5) * tau / 5:
        g.tri(
            p(-0.173 - 0.049 * cos(a), 0.039, 3.282 - 0.049 * sin(a)),
            p(-0.173 + 0.037 * cos(a), 0.039, 3.282 + 0.037 * sin(a)),
            p(-0.173 - 0.15 * sin(a), 0.039, 3.282 + 0.15 * cos(a)),
            BRASS,
            MID,
        )
    # The broken chain returns from the left wrist, each second ring is rotated.
    for j in range(11):
        x = 0.983 + 0.174 * sin(0.31 * j) + 0.033 * j
        z = 0.295 - 0.077 * j
        y = 2.859 + 0.206 * sin(0.41 * j) - 0.056 * j
        stroke(
            [
                (
                    x + 0.069 * cos(t),
                    z + 0.025 * cos(t) + 0.031 * sin(t) * (j % 2),
                    y + 0.096 * sin(t),
                )
                for t in np.linspace(0.31 if j == 10 else 0, tau, 13)
            ],
            0.018,
            BRASS,
            CLOSE,
            6,
        )
    # Two non-planar wings, with a folded leading edge, individual primary
    # feathers, shorter coverts, and raised shafts on front and back.
    for s in (-1, 1):
        hip = np.array([-0.154 + 0.163 * s, -0.309, 2.371])
        shoulder = np.array([-0.078 + 0.561 * s, -0.529, 2.924 + 0.097 * s])
        tip = np.array([-0.083 + 1.317 * s, -1.181, 3.783 + 0.069 * s])
        stroke([hip, shoulder, tip], [0.14, 0.103, 0.015], GILT, n=12)
        for tier, n in [(0, 13), (1, 10), (2, 8)]:
            for j in range(n):
                t = j / (n - 1)
                root = hip * (1 - t * 0.514) + shoulder * t * 0.514
                target = (1 - t) * np.array([0.561 * s, -0.97, 2.173]) + t * tip
                end = root + (target - root) * (1 - 0.212 * tier)
                mid = (root + end) * 0.5 + [s * 0.087, 0.052 * tier, 0.019 + 0.075 * t]
                v = np.array([0.068 * s, -0.025, -0.091]) * (1.07 - 0.12 * tier)
                front = mid + [0, 0.071, 0]
                back = mid - [0, 0.073, 0]
                edge = [root, mid + v, end, mid - v]
                for a, b in sides(edge):
                    g.tri(
                        p(*a),
                        p(*b),
                        p(*front),
                        BRASS if (j + tier) % 3 == 1 else AUREATE,
                        FAR,
                    )
                    g.tri(p(*b), p(*a), p(*back), GILT, FAR)
                stroke([root, front, end], [0.014, 0.021, 0.005], BRASS, CLOSE, 5)


def july(g):
    # The base remains registered to the last stone collar in the resident city.
    # Turned shaft and the narrow gilt belts separating its three registers.
    lathe(
        g,
        0,
        0,
        [
            (24.501, 2.018),
            (24.722, 2.038),
            (25.096, 2.01),
            (33.234, 1.957),
            (41.092, 1.916),
            (49.701, 1.884),
        ],
        COPPER,
        FAR,
        64,
        True,
    )
    for i, y in enumerate((25.171, 33.233, 41.11, 49.12)):
        r = 2.013 - 0.043 * i
        lathe(
            g,
            0,
            0,
            [
                (y - 0.126, r + 0.069),
                (y - 0.078, r + 0.105),
                (y + 0.078, r + 0.105),
                (y + 0.124, r + 0.067),
            ],
            GREEN,
            MID,
            64,
        )
        for v in (-0.069, 0.069):
            lathe(
                g,
                0,
                0,
                [(y + v - 0.019, r + 0.122), (y + v + 0.019, r + 0.122)],
                AUREATE,
                MID,
                48,
            )
        for t in np.arange(68) * tau / 68:
            q = frame(t)
            g.beam(
                q(-0.044, r + 0.119, y + 0.025),
                q(0.041, r + 0.119, y - 0.023),
                0.036,
                GILT,
                CLOSE,
            )
    # Small incised gilded strokes in vertical tablets. They indicate the
    # memorial registers without inventing a list of historical names.
    for i, h in enumerate((26.281, 34.488, 42.406)):
        for t in np.arange(12) * tau / 12:
            p = frame(t)
            for k in range(18):
                y = h + k * 0.282
                r = 2.013 - 0.0053 * (y - 25.0)
                for j in range(3):
                    a = -0.277 + 0.174 * j
                    length = 0.068 + 0.023 * ((k + 3 * j + i) % 4)
                    g.quad(
                        p(a, r + 0.009, y),
                        p(a + length, r + 0.009, y),
                        p(a + length, r + 0.009, y + 0.023),
                        p(a, r + 0.009, y + 0.023),
                        (44, (177, 145, 86), 221),
                        TRIM,
                    )
    lathe(
        g,
        0,
        0,
        [
            (49.677, 1.893),
            (49.816, 1.991),
            (49.871, 2.123),
            (49.991, 2.114),
            (50.14, 1.957),
            (51.19, 2.081),
            (52.087, 2.342),
            (52.272, 2.53),
            (52.38, 2.572),
            (52.76, 3.084),
            (53.055, 3.523),
            (53.317, 3.571),
        ],
        GREEN,
        FAR,
        64,
        True,
    )
    for j in range(24):
        p = frame(j * tau / 24)
        crest(g, p, 0, 1.992, 50.101, 0.362, 1.215, GREEN, OXIDE, MID)
        crest(g, p, 0, 2.136, 51.097, 0.414, 0.876, COPPER, OXIDE, MID)
    for j in range(8):
        p = frame(tau * j / 8)
        g.beam(p(0, 2.024, 50.863), p(0, 3.665, 52.994), 0.31, COPPER, FAR, 0.33)
        for side in (-1, 1):
            pipe(
                g,
                [
                    p(
                        side * 0.31,
                        3.061 + (0.693 - 0.086 * t) * cos(t),
                        52.379 + (0.693 - 0.086 * t) * sin(t),
                    )
                    for t in np.linspace(0, 6.9, 22)
                ],
                0.084,
                OXIDE,
                MID,
                7,
            )
        for k in (-1, 1):
            pipe(
                g,
                [
                    p(2.85 * sin(t), 2.85 * cos(t), 51.333 + 0.832 * (t / 0.3927) ** 2)
                    for t in np.linspace(k * 0.022, k * pi / 8, 9)
                ],
                0.083,
                GREEN,
                MID,
                8,
            )
        bulb(g, p, (0, 2.952, 51.28), (0.238, 0.222, 0.241), GREEN, MID, 9, 6)
        crest(g, p, 0, 2.88, 50.769, 0.193, 0.641, COPPER, OXIDE, MID)
    # Gallery, openwork rail and consoles, followed by the cupola.
    lathe(
        g, 0, 0, [(53.28, 3.644), (53.416, 3.644), (53.462, 3.57)], GREEN, FAR, 64, True
    )
    for y, r in [(53.586, 0.054), (54.419, 0.061), (54.512, 0.043)]:
        pipe(
            g,
            [(3.466 * cos(t), 3.466 * sin(t), y) for t in np.linspace(0, tau, 81)],
            r,
            GREEN,
            FAR,
            6,
        )
    for i in range(24):
        p = frame(i * tau / 24)
        g.beam(p(0, 3.465, 53.42), p(0, 3.465, 54.604), 0.078, COPPER, MID)
        bulb(g, p, (0, 3.463, 54.587), (0.084, 0.083, 0.101), OXIDE, CLOSE, 7, 4)
        for s in (-1, 1):
            pipe(
                g,
                [
                    p(s * (0.226 + 0.148 * cos(t)), 3.431, 54.002 + 0.317 * sin(t))
                    for t in np.linspace(0, tau, 17)
                ],
                0.025,
                OXIDE,
                CLOSE,
                5,
            )
    lathe(
        g,
        0,
        0,
        [
            (53.438, 2.13),
            (53.744, 2.118),
            (53.863, 1.89),
            (54.901, 1.815),
            (55.045, 1.958),
            (55.233, 1.903),
            (55.346, 1.766),
            (55.824, 1.367),
            (56.121, 0.897),
            (56.479, 0.663),
            (56.588, 0.717),
        ],
        COPPER,
        FAR,
        48,
        True,
    )
    for i in range(24):
        p = frame(i * tau / 24)
        pipe(
            g,
            [
                p(0, r, y)
                for r, y in [
                    (1.781, 55.348),
                    (1.392, 55.84),
                    (0.931, 56.141),
                    (0.667, 56.473),
                ]
            ],
            0.042,
            GREEN,
            MID,
            6,
        )
    liberty(g)


def parvis(g):
    # Limestone plinth, dark iron fence and radiating bronze marks. The
    # historic round paving and its three surveyed steps remain below.
    center = (-0.45, 0.31)
    gate = pi + 0.062
    p = frame(gate, (*center, 0))

    def xy(t, r, h):
        return p(r * cos(t), r * sin(t), h)

    for i in range(32):
        a, b = (i - 0.5) * tau / 32, (i + 0.5) * tau / 32
        if i not in (0,):
            for r, lo, hi, mat in [
                (14.825, 11.347, 12.284, WARM),
                (14.832, 12.284, 12.428, LIME),
            ]:
                loop = [
                    xy(a, r - 0.25, 0)[:2],
                    xy(b, r - 0.25, 0)[:2],
                    xy(b, r + 0.25, 0)[:2],
                    xy(a, r + 0.25, 0)[:2],
                ]
                g.solid(loop, lo, hi, mat)
        for h in (12.518, 13.512, 13.634):
            g.beam(xy(a, 14.82, h), xy(b, 14.82, h), 0.066, SHADOW, MID, 0.084)
        # 32 piers with fitted caps. Alternate stone and cast iron.
        q = frame(gate + a - pi / 2, xy(a, 14.82, 0))
        heavy = i % 4 == 0 or i in (0, 1)
        if heavy:
            for d, lo, hi, c in [
                (0.381, 11.388, 12.475, STONE),
                (0.323, 12.47, 13.628, LIME),
                (0.389, 13.628, 13.748, WARM),
                (0.438, 13.742, 13.93, LIME),
            ]:
                block(g, q, -d, d, -d, d, lo, hi, c)
            bulb(g, q, (0, 0, 13.99), (0.152, 0.152, 0.162), GREEN, MID, 8, 4)
        else:
            g.beam(q(0, 0, 12.372), q(0, 0, 13.812), 0.155, SHADOW, MID)
            bulb(g, q, (0, 0, 13.832), (0.104, 0.104, 0.173), GREEN, CLOSE, 8, 4)
        for t in np.linspace(a, b, 18)[1:-1]:
            x, z, _ = xy(t, 14.763, 0)
            g.beam((x, z, 12.392 if i else 11.802), (x, z, 13.758), 0.036, SHADOW, MID)
            g.tri(
                xy(t - 0.0036, 14.764, 13.737),
                xy(t + 0.0036, 14.764, 13.737),
                xy(t, 14.764, 13.899),
                GREEN,
                CLOSE,
            )
        if i != 0:
            continue
        for sign in (-1, 1):
            g.beam(
                p(14.75, sign * 1.41, 12.451), p(14.75, 0, 13.576), 0.062, COPPER, CLOSE
            )
        g.beam(p(14.82, -1.34, 11.814), p(14.82, 1.34, 11.814), 0.097, IRON, MID)
        g.beam(p(14.82, 0, 11.765), p(14.82, 0, 13.764), 0.093, IRON, MID)
    # Low limestone seats and a discontinuous ring of stone bollards.
    for i in range(30):
        t = i * tau / 30
        if abs(sin(2 * t)) < 0.32:
            continue
        x, z, _ = xy(t, 17.42, 0)
        lathe(
            g,
            x,
            z,
            [
                (11.337, 0.172),
                (11.751, 0.168),
                (12.147, 0.151),
                (12.219, 0.176),
                (12.309, 0.149),
            ],
            CONCRETE,
            MID,
            10,
            True,
        )
    for x, z, h, t in [
        (-14, 38, 11.593, 0.054),
        (16, 44, 11.582, 0.144),
        (18, 53, 11.562, 0.064),
        (-12, 63, 11.567, 0.043),
        (17, 75, 11.718, 0.083),
        (-9, 85, 11.736, 0.071),
        (-4.3, 96, 11.878, 0.053),
        (20, 101, 11.872, 0.037),
    ]:
        q = frame(t, (x, z, h))
        for sign in (-1, 1):
            block(
                g,
                q,
                -0.281,
                0.281,
                sign * 1.54 - 0.203,
                sign * 1.54 + 0.203,
                -0.398,
                0.326,
                STONE,
                MID,
            )
        block(g, q, -0.454, 0.454, -1.995, 1.995, 0.312, 0.538, LIME, MID)
        for j in np.linspace(-1.83, 1.83, 15):
            g.beam(q(-0.434, j, 0.541), q(0.434, j, 0.541), 0.019, WARM, CLOSE, 0.011)


def boat(g, x, z, angle, length, width, index):
    """Fixed moored craft. Origins and heading follow the orthophoto moorings."""
    p = frame(angle, (x, z, WATER))
    hull = [
        (0, (215, 211, 198)),
        (43, (49, 73, 81)),
        (43, (125, 61, 46)),
        (0, (187, 191, 182)),
    ][index % 4]
    gunwale = (43, (51, 62, 69))
    shape = [
        (-0.36, -0.491),
        (0.36, -0.491),
        (0.484, -0.421),
        (0.5, 0.142),
        (0.398, 0.334),
        (0.228, 0.449),
        (0, 0.513),
        (-0.228, 0.449),
        (-0.398, 0.334),
        (-0.5, 0.142),
        (-0.484, -0.421),
    ]
    free = 0.501 + 0.022 * length
    rings = [
        [p(i * width * s, j * length * s, y) for i, j in shape]
        for y, s in [(-0.238, 0.86), (0.086, 0.92), (free * 0.883, 1.0), (free, 1.0)]
    ]
    loft(g, rings[:3], hull, FAR, cap=False)
    loft(g, rings[2:], gunwale, FAR)
    g.slab(sh.Polygon(np.asarray(rings[-1])[:, :2]), WATER + free, PATH)
    a = width * 0.369
    front = length * (0.198 if index % 3 else 0.091)
    back = -length * 0.256
    block(g, p, -a, a, back, front, free - 0.07, free + 0.824, PAINT)
    block(
        g,
        p,
        -a - 0.04,
        a + 0.04,
        back - 0.08,
        front + 0.075,
        free + 0.819,
        free + 1.317,
        GLASS,
    )
    block(
        g,
        p,
        -a - 0.104,
        a + 0.104,
        back - 0.137,
        front + 0.132,
        free + 1.305,
        free + 1.438,
        PAINT,
    )
    block(
        g,
        p,
        -0.68,
        0.677,
        front * 0.133 - 0.321,
        front * 0.133 + 0.379,
        free + 1.427,
        free + 1.586,
        STEEL,
        MID,
    )
    for s in (-1, 1):
        for u in np.linspace(back, front, 6):
            g.beam(
                p(s * (a + 0.06), u, free + 0.781),
                p(s * (a + 0.06), u, free + 1.321),
                0.079,
                PAINT,
                MID,
            )
        for u in (back * 0.98, front, front * 0.3):
            bulb(
                g,
                p,
                (s * width * 0.524, u, free * 0.777),
                (0.142, 0.147, 0.366),
                PAINT,
                MID,
                6,
                3,
            )
        g.beam(
            p(s * 0.159 * width, -0.453 * length, free + 0.019),
            p(0.17 * s * width, -0.552 * length, 1.311),
            0.022,
            IRON,
            CLOSE,
        )
    for a, b in sides(shape):
        u, v = (
            p(a[0] * width * 0.95, a[1] * length * 0.95, free + 0.528),
            p(b[0] * width * 0.95, b[1] * length * 0.95, free + 0.528),
        )
        g.beam(u, v, 0.039, STEEL, MID)
        g.beam(u, (*u[:2], u[2] - 0.543), 0.036, STEEL, MID)
    if index % 5 == 1:
        g.beam(p(0, 0, free + 1.329), p(0, 0, free + length * 0.683), 0.088, PAINT, MID)
        for s in (-1, 1):
            g.beam(
                p(0, 0, free + length * 0.661),
                p(0, 0.419 * s * length, free + 0.527),
                0.021,
                STEEL,
                CLOSE,
            )
        g.tri(
            p(0, 0, free + length * 0.683),
            p(0, 0.875, free + length * 0.683 - 0.073),
            p(0, 0, free + length * 0.683 - 0.431),
            (0, (172, 43, 32)),
            MID,
        )


def marina(g):
    # Leave an uninterrupted centre aisle between the two rows of pontoons.
    for i, z in enumerate(
        [148.87, 153.6, 163.08, 173.55, 183.88, 198.24, 207.61, 220.12, 234.74]
    ):
        length = [19.8, 14.4, 16.3, 18.1, 14.8, 12.7, 14.6, 11.8, 14.2][i]
        boat(g, -32.67 + 0.5 * length, z, -pi / 2, length, 3.682, i)
        if i not in (0,):
            g.box(
                -33.34, z + 2.344, -20.44, z + 2.985, WATER - 0.13, WATER + 0.54, WOOD
            )
    for i, z in enumerate(
        [
            269,
            309,
            332,
            349,
            364,
            379,
            399,
            414,
            430,
            442,
            491,
            514,
            535,
            558,
            602,
            639,
            672,
        ]
    ):
        length = 10.63 + ((7 * i) % 4)
        boat(g, -30.13 + (z - 275) * 0.0019, z, 0.018, length, 3.614, i + 12)
        if i % 3 == 0:
            b = float(np.interp(z, [300, 504, 608, 685], [3.1, 4.84, 20.55, 34.41]))
            boat(
                g,
                b - 4.77,
                z + 0.971,
                -0.009 if z < 506 else -0.168,
                length + 0.93,
                3.438,
                i + 6,
            )
    for i, z in enumerate((185.62, 207.67, 227.16)):
        boat(g, 30.09 - 0.256 * (z - 150.66) - 3.812, z, 0.245, 16.73, 3.752, 1 + i)
    # Passerelle de Mornay. Keep the centre free at canal level.
    h = 10.527
    for s in (-1, 1):
        v = 462.0 + s * 1.711
        g.beam((-39.41, v, h - 0.36), (9.773, v, h - 0.36), 0.284, STEEL, FAR, 0.817)
        for x in np.linspace(-39.41, 9.773, 34):
            g.beam((x, v, h), (x, v, h + 1.166), 0.056, GREEN, MID)
        for k in (0.144, 0.598, 1.149):
            g.beam((-39.41, v, h + k), (9.773, v, h + k), 0.076, COPPER, MID)
        for a, b in pairwise(np.linspace(-39.4, 9.773, 27)):
            g.beam((a, v, h + 0.195), (b, v, h + 1.13), 0.055, STEEL, MID)
            g.beam((b, v, h + 0.195), (a, v, h + 1.13), 0.055, STEEL, MID)
        g.beam((-39.4, v, 4.315), (-28.13, v, h - 0.31), 0.286, GREEN, FAR, 0.467)
        g.beam((9.773, v, 4.083), (0.109, v, h - 0.31), 0.286, GREEN, FAR, 0.467)
    g.box(-39.41, 460.23, 9.773, 463.77, h - 0.28, h, IRON, FAR, cap=PATH, bottom=True)
    for x in (-35.35, 6.42):
        g.box(x - 0.863, 460.27, x + 0.914, 463.73, WATER - 0.11, h - 0.125, CONCRETE)
    # Double mitre gate below the boulevard. No smooth flat water into the road.
    for x in (-18.05, -10.51):
        g.beam((x, 695.52, 4.18), (-14.21, 693.72, 4.18), 0.58, STEEL, FAR, 3.15)
        g.beam((x, 695.52, 5.811), (-14.21, 693.72, 5.811), 0.15, IRON, MID)


def main(out):
    patch = Overlay(ROOT, (*LAYERS, "faubourg.ikh", "nation.ikh"))
    site = Arsenal()
    remove_station(patch, site.water)
    weld(patch, site)
    for design in (july, parvis, site.banks, stairway, viaduct, marina):
        g = GildedColumn(BASE.world) if design == july else Mesh(BASE.world)
        design(g)
        patch.add(g)
    patch.save(out / "arsenal.ikh")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=ROOT)
    main(parser.parse_args().out)
