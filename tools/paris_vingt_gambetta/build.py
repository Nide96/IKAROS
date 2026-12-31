"""Gambetta, La Colline. Run from the game root with PYTHONPATH=tools."""

import argparse
import re
from itertools import pairwise
from math import cos, hypot, pi, sin, tau

import numpy as np
import shapely as sh
from paris_architecture import ROOT
from paris_cite_letters import inscription
from paris_fontaines import POOL, jet, plume, water_plane
from paris_halles import Overlay
from paris_halles_mesh import (
    CLOSE,
    FAR,
    LIME,
    MID,
    SHADE,
    SLATE,
    STONE,
    WARM,
    ZINC,
    Mesh,
    circle,
)
from paris_industrial import lathe
from paris_onze_eglises.build import check, components
from paris_onze_places.mairie import (
    BRASS,
    CREAM,
    DAY,
    IRON,
    LEAD,
    NIGHT,
    arched,
    flag,
    mansard,
    rect,
    ring,
)


def frame(center, n):
    x, z = n
    r = np.array([[z, -x], [x, z]]) / hypot(x, z)
    return Mesh(lambda p: p @ r + center)


def letters(g, s, x, y, d, size, mat=SHADE):
    inscription(g, lambda u, v, h: (x + u, v, h), s, y, d, size, mat, CLOSE)


def lantern(g):
    # The clock is on a solid drum. Above the balustrade four stone
    # piers carry the lantern, leaving the bell visible through each arch.
    g.box(-1.64, -3, 1.64, 0.36, 77.4, 82.74, CREAM)
    for y, r, m in [(78.88, 1.74, STONE), (82.2, 1.8, STONE), (82.65, 1.98, LIME)]:
        g.box(-r, -1.34 - r, r, r - 1.34, y, y + 0.22, m)
    for a, b, d, m in [
        (0, 0.83, 0.4, (0, (238, 234, 216))),
        (0.83, 0.94, 0.46, IRON),
        (0.94, 1.08, 0.49, STONE),
        (1.08, 1.15, 0.52, LIME),
    ]:
        ring(g, 0, d, 80.68, a, b, m, 40, reach=FAR)
    for i in range(60):
        a = tau * i / 60

        def p(r, d=0.51, a=a):
            return r * sin(a), d, 80.68 + r * cos(a)

        g.beam(
            p(0.58 if i % 5 == 0 else 0.7),
            p(0.79),
            0.06 if i % 5 == 0 else 0.026,
            IRON,
            CLOSE,
        )
    for angle, length in [(-0.968, 0.49), (0.942, 0.71)]:
        g.beam(
            (0, 0.6, 80.68),
            (length * sin(angle), 0.6, 80.68 + length * cos(angle)),
            0.088,
            IRON,
            MID,
        )
    ring(g, 0, 0.68, 80.68, 0, 0.085, BRASS, 16)
    for s in (-1, 1):
        for i in range(6):
            w = 0.23 * i
            g.box(
                s * 1.6 + w * s - 0.16,
                0.07,
                s * 1.6 + w * s + 0.16,
                0.39,
                78.43,
                79.18 + 1.6 * (1 - i / 6) ** 2,
                STONE,
                MID,
            )
        ring(g, s * 2.35, 0.46, 79.13, 0.14, 0.29, LIME)
        g.box(s * 1.35 - 0.13, 0.2, s * 1.35 + 0.13, 0.59, 79.24, 82.25, STONE)
    for a, b in pairwise(
        [(-1.26, -0.1), (1.26, -0.1), (1.26, -2.62), (-1.26, -2.62), (-1.26, -0.1)]
    ):
        x, z = a
        g.box(x - 0.28, z - 0.28, x + 0.28, z + 0.28, 82.81, 87.48, LIME)
        for h in [83.5, 85.94, 87.25]:
            g.box(x - 0.36, z - 0.36, x + 0.36, z + 0.36, h, h + 0.21, STONE, MID)
        g.post((x, z), 0.14, 87.47, 87.96, LEAD, MID)

        def point(u, y, x=x, z=z, b=b):
            return x + (b[0] - x) * u, z + (b[1] - z) * u, y

        g.beam(point(0, 83.48), point(1, 83.48), 0.094, IRON)
        for t in np.arange(0.15, 0.9, 0.085):
            g.beam(point(t, 82.86), point(t, 83.46), 0.05, IRON, CLOSE)
        for t, h in [(0, 82.64), (0.5, 82.64)]:
            g.beam(point(t, h), point(t, 82.31), 0.19, LIME)
        for l, r in pairwise(np.linspace(0, pi, 15)):

            def edge(t):
                return 0.5 + 0.396 * cos(t), 86.1 + 0.94 * sin(t)

            p, y = edge(l)
            q, w = edge(r)
            g.quad(point(p, y), point(q, w), point(q, 87.48), point(p, 87.48), STONE)
            g.beam(point(p, y), point(q, w), 0.14, LIME, MID)
    lathe(
        g,
        0,
        -1.34,
        [
            (85.3, 0.72),
            (85.46, 0.75),
            (85.76, 0.49),
            (86.38, 0.42),
            (86.59, 0.18),
            (87.4, 0.09),
        ],
        (43, (87, 74, 57)),
        MID,
        16,
        True,
    )
    g.box(-1.62, -2.96, 1.62, 0.28, 87.45, 87.73, LEAD)
    lathe(
        g,
        0,
        -1.34,
        [
            (87.7, 1.55),
            (87.97, 1.54),
            (88.06, 1.39),
            (88.7, 1.15),
            (89.18, 0.74),
            (89.39, 0.36),
            (89.53, 0.14),
            (89.76, 0.09),
        ],
        ZINC,
        FAR,
        20,
        True,
    )
    for x, z in circle((0, 0), 1, 8):
        g.strips(
            [
                (x * r, z * r - 1.34, h)
                for h, r in [(88, 1.53), (88.7, 1.2), (89.2, 0.78), (89.53, 0.18)]
            ],
            0.067,
            LEAD,
        )
    g.post((0, -1.34), 0.043, 89.65, 90.88, IRON, FAR)
    g.beam((-0.33, -1.34, 90.4), (0.33, -1.34, 90.4), 0.065, IRON)


def facade(g):
    g.box(-9.43, -3.9, 9.43, 0, 57.8, 77.28, CREAM)
    for lo, hi, d, m in [
        (59.05, 60.9, 0.13, WARM),
        (60.9, 61.03, 0.22, STONE),
        (66.67, 66.89, 0.32, LIME),
        (66.90, 67.17, 0.23, STONE),
        (75.58, 75.81, 0.32, STONE),
        (75.81, 76.94, 0.16, LIME),
        (76.95, 77.21, 0.49, STONE),
        (77.23, 77.46, 0.58, LIME),
    ]:
        g.box(-9.46, -0.41, 9.46, d, lo, hi, m)
    for x, word in zip((-5.52, 0, 5.52), ("LIBERTE", "EGALITE", "FRATERNITE")):
        arched(g, x, 59.71, 63.72, 1.7, 0.0, (34, (39, 43, 51), 4), STONE)
        red = (43, (115, 34, 41))
        for t in np.arange(-1.6, 1.65, 0.18):
            g.beam(
                (x + t, 0.215, 59.87),
                (x + t, 0.215, 62.93 + 0.26 * cos(t * 1.8)),
                0.067,
                red,
                CLOSE,
            )
        for y in [60.23, 60.83, 62.72]:
            g.box(x - 1.73, 0.19, x + 1.73, 0.32, y, y + 0.095, red)
        g.box(x - 1.71, 0.14, x + 1.71, 0.24, 59.84, 60.78, red)
        g.box(x - 1.25, 0, x + 1.25, 0.1, 67.95, 72.96, NIGHT)
        for dx in [-1.34, 0, 1.34]:
            w = 0.11 if dx else 0.075
            g.box(x + dx - w, 0, x + dx + w, 0.25, 67.83, 73.07, LIME, MID)
        for y, w, d, h in [
            (67.78, 1.59, 0.38, 0.21),
            (71.19, 1.24, 0.21, 0.17),
            (72.93, 1.48, 0.3, 0.2),
            (73.13, 1.41, 0.2, 0.39),
            (73.54, 1.62, 0.37, 0.18),
        ]:
            g.box(x - w, 0.042, x + w, d, y, y + h, STONE, MID)
        for y in (70.26, 72.09):
            g.beam((x - 1.21, 0.14, y), (x + 1.21, 0.14, y), 0.061, LEAD, CLOSE)
        for i in range(-9, 10):
            g.beam(
                (x + i * 0.135, 0.36, 68),
                (x + i * 0.135, 0.36, 68.83),
                0.049,
                IRON,
                CLOSE,
            )
        g.beam((x - 1.32, 0.36, 68.84), (x + 1.32, 0.36, 68.84), 0.094, IRON, MID)
        letters(g, word, x, 74.55, 0.055, 0.074, (0, (152, 121, 75)))
    for x in (-7.99, -2.74, 2.74, 7.99):
        g.box(x - 0.14, 0.03, x + 0.14, 0.37, 63.93, 64.78, IRON, MID)
        g.beam((x, 0.28, 64.3), (x, 0.74, 64.67), 0.081, IRON, CLOSE)
        lathe(
            g,
            x,
            0.67,
            [(64.5, 0.1), (64.68, 0.22), (65.11, 0.26), (65.32, 0.08)],
            (33, (227, 202, 145)),
            MID,
            6,
            True,
        )
        lathe(
            g, x, 0.67, [(65.12, 0.31), (65.31, 0.1), (65.43, 0.04)], IRON, MID, 6, True
        )
        ring(g, x, 0.13, 65.94, 0, 0.37, STONE, 20)
        ring(g, x, 0.21, 65.94, 0.37, 0.45, LIME, 20)
        for t in range(8):
            a = t * tau / 8
            g.beam(
                (x, 0.25, 65.94),
                (x + 0.31 * cos(a), 0.25, 65.94 + 0.31 * sin(a)),
                0.067,
                LIME,
                CLOSE,
            )
    for x in (-7.94, 7.94):
        g.box(x - 0.56, 0.1, x + 0.56, 0.19, 61.78, 62.24, IRON, MID)
        for h in (61.89, 62.07):
            g.beam((x - 0.45, 0.23, h), (x + 0.46, 0.23, h), 0.04, BRASS, CLOSE)
    flag(g, -0.65, 68.22, 0.78, 0.4)
    for x in [-8.38, -3.17, -2.31, 2.31, 3.17, 8.38]:
        for y, Y, w, d, m in [
            (67.15, 68.14, 0.47, 0.32, STONE),
            (68.14, 68.35, 0.48, 0.42, LIME),
            (68.33, 75.14, 0.355, 0.27, STONE),
            (75.03, 75.28, 0.434, 0.33, LIME),
            (75.28, 75.6, 0.47, 0.48, STONE),
        ]:
            g.box(x - w, -0.1, x + w, d, y, Y, m, MID)
        for t in (-0.22, 0.22):
            ring(g, x + t, 0.52, 75.34, 0.059, 0.145, LIME, 12, reach=CLOSE)
    for x in np.arange(-9.18, 9.24, 0.44):
        g.box(x - 0.094, 0.15, x + 0.094, 0.46, 76.72, 76.96, STONE, CLOSE)
    letters(g, "REPUBLIQUE FRANCAISE", 0, 76.11, 0.217, 0.108)
    g.box(-3.3, -1.1, 3.3, 0.42, 77.4, 78.81, STONE)
    g.box(-3.46, -1.2, 3.46, 0.52, 78.67, 78.84, LIME)
    letters(g, "MAIRIE DU XX", 0, 77.77, 0.5, 0.093, IRON)
    for side in (-1, 1):
        x = side * 5.49
        g.box(x - 0.54, -1.62, x + 0.54, 0.08, 77.45, 77.65, STONE, MID)
        ring(g, x, 0.09, 77.92, 0, 0.44, STONE, 24)
        ring(g, x, 0.13, 77.92, 0.36, 0.48, LIME, 24)
        ring(g, x, 0.16, 77.92, 0.14, 0.24, WARM, 20)
        for u in (-1, 1):
            g.box(
                x + 0.54 * u - 0.08,
                -0.79,
                x + 0.54 * u + 0.08,
                0.06,
                77.54,
                77.99,
                LIME,
                MID,
            )
    for x in [-8.61, -3.24, 3.24, 8.61]:
        g.box(x - 0.43, -0.65, x + 0.43, 0.52, 77.43, 78.43, STONE)
        lathe(
            g,
            x,
            -0.1,
            [(78.34, 0.38), (78.54, 0.19), (78.86, 0.42), (79.06, 0.36), (79.24, 0.11)],
            LIME,
            MID,
            12,
            True,
        )
    mansard(
        g,
        rect(0.04, -9.6, 9.5, 9.5),
        rect(-2.87, -7.12, 7.69, 7.69),
        rect(-4.76, -5.27, 6.35, 6.35),
        77.45,
        83.07,
        83.47,
    )
    lantern(g)


def mairie():
    g = frame([8009, -851.85], (-0.885, 0.466))
    # Preserve the twin courtyards and the inclined party walls of the wings.
    envelope = [
        (-9.45, -2.4),
        (9.45, -2.4),
        (12.8, -2.6),
        (20, -13.6),
        (17.4, -15.1),
        (34.4, -42.7),
        (37, -41.1),
        (44, -52.6),
        (39.8, -60.1),
        (-40, -59.5),
        (-44, -52.2),
        (-37.1, -41),
        (-34.6, -42.6),
        (-17.4, -15),
        (-19.8, -13.5),
        (-12.8, -2.4),
    ]
    court = [
        (3.7, -20.2),
        (3.6, -22.1),
        (2.1, -22.1),
        (2, -35),
        (9, -35),
        (9, -46.7),
        (19.3, -46.8),
        (22.2, -41.9),
        (9.1, -20.2),
    ]
    poly = sh.orient_polygons(
        sh.Polygon(envelope, [court, [(-x, z) for x, z in court]]), exterior_cw=True
    )
    g.slab(poly, 74.42, SLATE)
    for loop in [poly.exterior, *poly.interiors]:
        for a, b in pairwise(loop.coords):
            g.wall(a, b, 54, 74.42, STONE)
            dx, dz = np.subtract(b, a)
            L = hypot(dx, dz)
            if L < 3.2 or (a == envelope[0]):
                continue

            def p(t, d, h, a=a, dx=dx, dz=dz, L=L):
                return a[0] + dx * t - dz * d / L, a[1] + dz * t + dx * d / L, h

            for y in [60.24, 66.74, 73.95]:
                g.beam(p(0, 0.1, y), p(1, 0.1, y), 0.33, LIME, MID)
            n = round(L / 3.64)
            for i in range(n):
                t = (i + 0.5) / n
                for j, (lo, hi) in enumerate(
                    [(60.8, 62.92), (63.69, 66.06), (67.5, 70.08), (70.87, 73.4)]
                ):
                    u, v = t - 0.76 / L, t + 0.76 / L
                    g.quad(
                        p(u, 0.075, lo),
                        p(v, 0.075, lo),
                        p(v, 0.075, hi),
                        p(u, 0.075, hi),
                        NIGHT if (3 * i + j) % 5 else DAY,
                    )
                    g.beam(p(u, 0.13, lo), p(v, 0.13, lo), 0.17, LIME, MID)
                    g.beam(p(t, 0.12, lo), p(t, 0.12, hi), 0.083, CREAM, CLOSE)
    mansard(
        g,
        rect(-2.28, -20.21, 12.85, 9),
        rect(-5.65, -17.2, 11.67, 7.46),
        rect(-7.13, -9.2, 10.64, 6.44),
        74.4,
        77.7,
        78.64,
    )
    mansard(
        g,
        rect(-46.6, -59.8, 39.8, 39.8),
        rect(-50, -56.95, 37.4, 37.4),
        rect(-52, -53.6, 35, 35),
        74.4,
        78.88,
        79.92,
    )
    mansard(
        g,
        rect(-7.69, -36.7, 2.51, 2.1),
        rect(-8.64, -35.28, 1.38, 1.34),
        rect(-10.2, -34.9, 0.51, 0.51),
        74.4,
        80.13,
        80.72,
    )
    # Raised roof of the meeting hall between both courtyards.
    mansard(
        g,
        rect(-35.04, -47, 9.12, 9.12),
        rect(-37.54, -44.86, 7, 7),
        rect(-40, -41, 5.51, 5.51),
        74.38,
        78.24,
        78.96,
    )
    for x in [-34, -25, -14, -4, 4, 14, 25, 34]:
        g.box(x - 0.48, -54.4, x + 0.48, -53.2, 77.92, 80.8, STONE)
        g.box(x - 0.61, -54.53, x + 0.61, -53.07, 80.78, 81.01, LIME, MID)
        for a in [-0.27, 0.27]:
            g.post((x + a, -53.88), 0.17, 81.0, 81.48, (21, (162, 95, 67)), MID)
    for x in range(-32, 33, 4):
        g.box(x - 0.64, -58.56, x + 0.64, -57.1, 74.55, 77.69, LEAD, MID)
        g.wall((x - 0.47, -58.61), (x + 0.47, -58.61), 76.23, 77.57, NIGHT, MID)
        g.box(x - 0.72, -58.7, x + 0.72, -57.09, 77.68, 77.82, ZINC, MID)
    for s in (-1, 1):

        def wing(a, b, c, d, s=s):
            return [(s * a, -8), (s * b, -8), (s * c, -49), (s * d, -49)]

        mansard(
            g,
            wing(1.7, 14, 39.4, 26.63),
            wing(5, 11, 36, 29.4),
            wing(7, 7.7, 33, 32.3),
            74.39,
            77.46,
            78.53,
        )
        for v in range(6):
            x = s * (14.22 + 3.01 * v)
            z = -15.3 - 5.3 * v
            g.box(x - 0.42, z - 0.68, x + 0.42, z + 0.68, 76.1, 79.37, STONE)
            g.box(x - 0.47, z - 0.75, x + 0.47, z + 0.75, 79.37, 79.61, LIME)
    facade(g)
    return g


def fountain():
    g = frame([7972, -831.42], (0, 1))
    # Two distinct rings of stone form the step and the flared coping.
    lathe(
        g,
        0,
        0,
        [
            (59.95, 5.63),
            (60.92, 5.63),
            (60.95, 5.53),
            (60.95, 5.09),
            (61.09, 5.09),
            (61.09, 4.78),
            (61.14, 4.78),
            (61.14, 3.98),
            (60.91, 3.96),
        ],
        (21, (173, 165, 155)),
        FAR,
        64,
    )
    lathe(
        g,
        0,
        0,
        [
            (61.1, 4.84),
            (61.19, 4.84),
            (61.59, 4.18),
            (61.61, 4.12),
            (61.61, 3.93),
            (61.04, 3.93),
        ],
        (21, (190, 149, 123)),
        FAR,
        64,
    )
    lathe(
        g,
        0,
        0,
        [(60.998, 1.98), (61.61, 1.98), (61.95, 1.58), (62.16, 0.83)],
        (43, (50, 68, 71)),
        FAR,
        32,
        True,
    )
    # Opaque translucent-looking glass uses a tinted inner facet and a thin
    # rim. Actual water is separately sorted by Mesh.emit for the spray pass.
    ends = []
    for i in range(12):
        t = tau * i / 12

        def p(a, b, y, t=t):
            return a * cos(t) - b * sin(t), a * sin(t) + b * cos(t), y

        h = 62.44 if i % 2 else 63.53
        a = 2.16 if i % 2 else 1.14
        w = 0.63 if i % 2 else 0.81
        g.beam(p(0.58, 0, 61.51), p(a + 0.34, 0, h + 0.33), 0.14, IRON, FAR)
        for side in (-1, 1):
            # Two folded lozenges angled outwards from a radial steel arm.
            for j in [0, 1]:
                r = a + 0.78 * j
                y = h - 0.44 * j
                width = w * (1 - 0.15 * j)
                top = p(r + 0.41, 0, y + width * 1.41)
                tip = p(r + 0.29, side * width, y + 0.18)
                toe = p(r - 0.3, 0, y - width * 0.94)
                rib = p(r - 0.26, 0, y + 0.34)
                blue = (44, (129 + 9 * j, 183 + 8 * side, 184 + 8 * j))
                g.tri(top, tip, rib, blue)
                g.tri(tip, toe, rib, (44, (95 + 8 * side, 150 + 10 * j, 158 + 10 * j)))
                g.beam(top, tip, 0.044, (0, (197, 226, 223)), MID)
                g.beam(tip, toe, 0.047, (43, (86, 133, 145)), MID)
        start = p(1.63, 0.32, 62.17)
        end = p(3.57, 0.82, 61.26)
        ends.append(jet(g, start, end, 0.81, 0.039))
        g.post(p(1.63, 0.32, 0)[:2], 0.062, 61.29, 62.18, LEAD, MID)
    water_plane(g, sh.Polygon(circle((0, 0), 3.94, 64)), 61.32, np.round(ends, 5), POOL)
    plume(g, 62.03, 4.44, 0.226)
    return g


def colline():
    # The glass wall faces rue Malte-Brun. Recessing the curtain wall
    # keeps the steel mullions and entrance canopy inside the cadastral line.
    g = frame([7905.65, -797.955], (0.617, -0.788))
    concrete = (21, (196, 188, 168))
    deep = (43, (51, 61, 65))
    frame_m = (43, (121, 129, 130))
    glass = (34, (74, 96, 98), 4)
    outline = [
        (13, -46.8),
        (-1.3, -46.7),
        (-1.3, -39.1),
        (-11, -40),
        (-15.27, -1.7),
        (15.7, -1.7),
        (19.2, -27.8),
        (12.5, -28),
    ]
    g.solid(outline, 57.1, 78.44, concrete, cap=ZINC)
    for x, z, w, d, y in [
        (-13.24, -3.04, 1.34, 1.25, 79.8),
        (11.3, -14, 5.28, 5.46, 81.49),
        (-0.49, -10, 1.21, 6.51, 79.26),
    ]:
        g.box(x - w, z - d, x + w, z + d, 78.31, y, concrete, FAR, ZINC)
        g.box(
            x - w - 0.09, z - d - 0.1, x + w + 0.09, z + d + 0.1, y, y + 0.12, LEAD, MID
        )
        for i in range(5):
            g.beam(
                (x - w, z - d + i * d * 0.4, y + 0.15),
                (x + w, z - d + i * d * 0.4, y + 0.15),
                0.08,
                IRON,
                CLOSE,
            )
    for x in (-15.02, 14.95):
        g.box(x - 0.42, -2, x + 0.42, 0.01, 57.4, 77.82, concrete)
    g.box(-14.63, -1.77, 14.62, -1.47, 57.3, 73.28, deep)
    g.box(-15.02, -1.96, 15.03, -0.52, 73.15, 77.73, concrete)
    for x in np.linspace(-13.34, 13.34, 11):
        g.wall((x - 0.81, -0.44), (x + 0.81, -0.44), 73.89, 76.8, glass)
        g.box(x - 0.91, -0.6, x + 0.91, -0.26, 73.72, 73.89, STONE, MID)
        g.beam((x, -0.31, 73.89), (x, -0.31, 76.8), 0.085, frame_m, MID)
        g.box(x - 1.08, -0.6, x + 1.08, -0.38, 77.12, 77.38, LEAD, MID)
    for j in range(16):
        x = -14.56 + 1.82 * j
        for i, (l, h) in enumerate(
            [(59.6, 62.11), (62.11, 65.53), (65.53, 69.26), (69.26, 73.08)]
        ):
            m = (
                (34, (75 + j % 4 * 3, 96 + i * 6, 101 + j % 3 * 5), 4)
                if j not in (2, 3, 7, 10) or i
                else (33, (204, 156, 98))
            )
            g.wall((x, -1.35), (x + 1.82, -1.35), l, h, m)
            g.beam((x, -1.26, h), (x + 1.82, -1.26, h), 0.085, frame_m, MID)
        g.beam((x, -1.19, 59.37), (x, -1.19, 73.21), 0.123, frame_m)
    for x in (-9.1, 9.1):
        g.box(x - 0.54, -1.5, x + 0.54, 0.11, 58.4, 73.2, concrete)
        g.beam((x, -0.15, 60), (x, -0.15, 73.22), 0.15, LEAD, MID)
    for x in (-5.46, 0, 5.46):
        g.post((x, -0.18), 0.12, 59.23, 73.42, frame_m, FAR, 12)
        for h in (62.11, 66.1, 69.26, 72.88):
            g.beam((x, -1.42, h), (x, -0.18, h), 0.115, frame_m, MID)
    for sign in (-1, 1):
        for i in range(4):
            x = sign * (0.84 + i * 1.77)
            g.box(x - 0.82, -1.35, x + 0.82, -1.06, 59.66, 62.33, frame_m, MID)
            g.wall((x - 0.72, -1.02), (x + 0.72, -1.02), 59.85, 62.22, DAY, MID)
            for w in (-0.58, 0.58):
                g.beam((x + w, -0.94, 60.57), (x + w, -0.94, 61.33), 0.045, LEAD, CLOSE)
    g.box(-8.57, -1.56, 8.57, 0.02, 62.47, 62.65, frame_m)
    for v in (-1, 1):
        x = v * 12.01
        for h in [61.22, 64.76, 68.3]:
            g.box(x - 2.14, -1.4, x + 2.14, -0.94, h, h + 0.19, LEAD, MID)
            g.beam(
                (x - 2.07, -0.92, h + 0.94),
                (x + 2.07, -0.92, h + 0.94),
                0.055,
                IRON,
                CLOSE,
            )
            for u in range(-6, 7):
                g.beam(
                    (x + 0.32 * u, -0.92, h),
                    (x + 0.32 * u, -0.92, h + 0.94),
                    0.046,
                    IRON,
                    CLOSE,
                )
    g.box(-7.07, -0.5, 7.07, 0.05, 62.63, 64.22, deep)
    letters(g, "LA COLLINE", 0, 63.02, 0.116, 0.207, (0, (246, 236, 218)))
    for i in range(6):
        x = (i - 2.5) * 1.95
        g.box(x - 0.85, -1.36, x + 0.85, -0.95, 65.8, 68.41, IRON, MID)
        tint = [(201, 105, 73), (211, 193, 157), (47, 95, 111)][i % 3]
        g.wall((x - 0.78, -0.89), (x + 0.78, -0.89), 65.88, 68.31, (0, tint), MID)
        g.tri(
            (x - 0.77, -0.85, 66.21),
            (x + 0.64, -0.85, 68.29),
            (x + 0.43, -0.85, 66.6),
            CREAM,
            MID,
        )
        for j in range(3):
            g.beam(
                (x - 0.47, -0.81, 66.0 + j * 0.09),
                (x + 0.42, -0.81, 66.0 + j * 0.09),
                0.041,
                IRON,
                CLOSE,
            )
    for x in (-14.97, 14.97):
        g.box(x - 0.39, -0.07, x + 0.39, 0.25, 61.53, 70.43, IRON)
        inscription(
            g,
            lambda u, v, h, x=x: (x + h, v, 65.98 + u),
            "LA COLLINE",
            -0.18,
            0.29,
            0.12,
            (0, (222, 222, 215)),
            CLOSE,
        )
    return g


def verify(model):
    """Check all visibility ranges together, after float32 packing."""
    parts = []
    for _, _, q in model.emit():
        assert np.isin(q["id"], (24, 30)).all() or not np.isin(q["id"], (24, 30)).any()
        parts.append(q["p"])
    points = np.concatenate(parts)
    a, b, c = points.astype(float).transpose(1, 0, 2)
    normals = np.cross(a - b, a - c)
    assert (
        np.isfinite(normals).all() and np.min(np.linalg.norm(normals, axis=1)) > 1.0e-5
    )
    keys = np.sort(np.ascontiguousarray(points).view("V12").reshape(-1, 3), axis=1)
    assert len(np.unique(keys, axis=0)) == len(points)


def pavement(patch):
    """Traced crossings and iron standards on the two eastern pavements."""
    import zlib

    from paris_architecture import VERTEX
    from paris_est68.trees import GroundQuery

    tiles = []
    for idx in (50325, 50326):
        path, offset, count, size, _ = patch.ground[idx]
        with path.open("rb") as f:
            f.seek(offset)
            tiles.append(
                np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(count, 3)
            )
    ground = GroundQuery(tiles)
    g = Mesh(lambda p: p)
    for x, z, ux, uz, n in [
        (8000.28, -831.70, 1, 0.04, 9),
        (8000.02, -825.52, 1, 0.04, 6),
        (7942.01, -834.77, 1, 0.02, 8),
        (7986, -857.55, 0.47, -0.883, 9),
        (7985.50, -805.83, 0.43, 0.90, 9),
        (7958.24, -858.36, 0.45, 0.893, 9),
    ]:

        def point(u, v, x=x, z=z, ux=ux, uz=uz):
            a, b = x + u * ux - v * uz, z + u * uz + v * ux
            return a, b, ground.height(a, b) + 0.033

        for i in range(n):
            v = (i - (n - 1) * 0.5) * 0.84
            for k in range(5):
                a = (k - 2.5) * 0.65
                b = a + 0.65
                g.quad(
                    point(a, v - 0.215),
                    point(b, v - 0.215),
                    point(b, v + 0.215),
                    point(a, v + 0.215),
                    (0, (195, 194, 179)),
                    MID,
                )
    for x, z in [
        (7991, -851),
        (7998, -838),
        (7963, -854),
        (7981, -811),
        (7950, -816),
        (7950, -844),
    ]:
        y = ground.height(x, z)
        print(f"    {{{x}.f, {y + 4.24:.3f}f, {z}.f}},")
        for r, l, h in [
            (0.21, -0.18, 0.21),
            (0.137, 0.20, 0.71),
            (0.17, 0.55, 0.64),
            (0.088, 0.69, 3.98),
            (0.14, 3.74, 3.85),
            (0.21, 3.96, 4.03),
        ]:
            g.post((x, z), r, y + l, y + h, IRON, MID)
        g.post((x, z), 0.24, y + 4.02, y + 4.53, (14, (205, 181, 137)), MID)
        g.post((x, z), 0.31, y + 4.53, y + 4.59, IRON, MID)
        g.post((x, z), 0.064, y + 4.59, y + 4.89, IRON, MID)
        for dx in (-0.166, 0.166):
            for dz in (-0.166, 0.166):
                g.beam(
                    (x + dx, z + dz, y + 4.02),
                    (x + dx, z + dz, y + 4.53),
                    0.034,
                    IRON,
                    MID,
                )
    return g


def build():
    txt = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        txt[
            txt.index("districtFiles") : txt.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    patch = Overlay(ROOT, names[: names.index("reuilly.ikh") + 1])
    for idx, slot, count in [(50964, 10, 1492), (50944, 27, 628)]:
        assert patch.structures[idx][0].name == "toits.ikh"
        q = patch.building(idx)
        mask = components(q) == slot
        assert mask.sum() == count
        patch.rebuild_structure(idx, q[~mask])
    for maker in (mairie, fountain, colline):
        print(maker.__name__)
        model = maker()
        verify(model)
        patch.add(model)
    patch.add(pavement(patch))
    return patch


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    layer = build()
    output = ROOT / "gambetta.ikh"
    if args.check:
        check(layer, output)
    else:
        layer.save(output)
