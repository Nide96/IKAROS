"""Pont des Arts. Seven open iron spans and a profiled wooden footway."""

from math import hypot, cos, sin, pi
from itertools import pairwise
import numpy as np
from paris_halles_mesh import FAR, MID, WARM, STONE, LIME
from paris_industrial import lathe

IRON = (43, (64, 74, 73))
EDGE = (43, (87, 99, 97))
BASE = (21, (133, 128, 112))
OAK = (4, (150, 121, 90))
DECK = ((4, (161, 135, 105)), (4, (154, 129, 103)), (4, (159, 132, 99)), (4, (164, 137, 108)))
LIGHT = (14, (244, 219, 168))


def pier(g, x, b):
    # The abutment is round in the direction of the stream. The crown
    # receives the foot of the iron rib, leaving the spandrel open.
    for a, h, r, t in [
        (-1.0, 0.51, 1.52, BASE),
        (0.51, b - 0.39, 1.35, WARM),
        (b - 0.39, b - 0.25, 1.41, STONE),
        (b - 0.25, b, 1.53, LIME),
    ]:
        loop = [
            (x + r * cos(k * pi / 10), s * 4.77 + r * sin(k * pi / 10))
            for s, start in ((1, 0), (-1, 10))
            for k in range(start, start + 11)
        ]
        g.solid(loop, a, h, t)
    for z in (-5.1, -2.61, 0, 2.61, 5.1):
        g.box(x - 0.82, z - 0.41, x + 0.82, z + 0.41, b - 0.01, b + 0.31, IRON)
        g.beam((x - 0.51, z, b + 0.31), (x + 0.51, z, b + 0.31), 0.51, EDGE, FAR, 0.19, True)


def arts(g, h, site):
    # Median returns classified as deck. The outer two short aprons blend
    # to the lower game quays and maintain dry overlap at both ends.
    steps = [-76, -63, -48, -30, -16, 0, 16, 30, 48, 63, 76]
    heights = [site["controls"][f"deck_{i}"][1] for i in range(len(steps))]

    def walk(x):
        return float(
            np.interp(
                x,
                [-79.1, -75.1, *steps[1:-1], 75.1, 79.8],
                [7.74, 7.92, *heights[1:-1], 7.93, 7.68],
            )
        )

    span = hypot(49, 141) / 7
    half = 3.5 * span
    stations = np.linspace(-79.1, 79.8, 496)
    for i, (l, r) in enumerate(pairwise(stations)):
        y, t = walk(l), walk(r)
        g.quad((l, -5.5, y), (l, 5.5, y), (r, 5.5, t), (r, -5.5, t), DECK[(i * 7 + i // 5) % 4])
        g.quad(
            (r, -5.5, t - 0.21), (r, 5.5, t - 0.21), (l, 5.5, y - 0.21), (l, -5.5, y - 0.21), OAK
        )
    for x in [stations[0], stations[-1]]:
        g.wall((x, -5.5), (x, 5.5), walk(x) - 0.21, walk(x), OAK)
    for s in (-1, 1):
        z = s * 5.34
        cuts = np.linspace(-half - 3.1, half + 3.45, 64)
        for l, r in pairwise(cuts):
            u, v = walk(l), walk(r)
            g.beam((l, z, u + 1.12), (r, z, v + 1.12), 0.132, IRON, FAR, 0.109)
            g.beam((l, z, u + 0.13), (r, z, v + 0.13), 0.089, EDGE, MID, 0.094)
            g.beam((l, z, u - 0.31), (r, z, v - 0.31), 0.36, EDGE, FAR, 0.53)
            g.beam((l, z, u - 0.56), (r, z, v - 0.56), 0.48, IRON, MID, 0.09)
            g.beam((l, z, u - 0.06), (l, z, u + 1.16), 0.132, IRON, FAR, 0.119, True)
            for a, b in ((0.14, 1.06), (1.06, 0.14)):
                g.beam((l, z, u + a), (r, z, v + b), 0.064, IRON, MID, 0.075)
        # Perimeter fascia closes the last few boards beyond the ironwork.
        for l, r in ((stations[0], cuts[0]), (cuts[-1], stations[-1])):
            g.beam((l, z, walk(l) - 0.138), (r, z, walk(r) - 0.138), 0.32, IRON, FAR, 0.221)
    for i in range(1, 7):
        x = i * span - half
        pier(g, x, walk(x) - 4.77)
    for i in range(7):
        center = (i - 3) * span
        for z in (-5.1, -2.61, 0, 2.61, 5.1):
            rib = []
            for j in range(19):
                a = (j - 9) / 9
                x = center + a * (span * 0.5 - 0.46)
                y = walk(x) - 0.81 - 3.49 * a * a
                rib.append((x, z, y))
                if abs(a) > 0.28 and j % 2 == 0:
                    g.beam((x, z, y), (x, z, walk(x) - 0.35), 0.155, IRON, FAR, 0.162)
                if z in (-5.1, 5.1) and abs(a) > 0.34 and j % 2 == 0 and 1 < j < 17:
                    v = center + (abs(a) - 2 / 9) * (1 if a > 0 else -1) * (span * 0.5 - 0.46)
                    g.beam((x, z, y + 0.09), (v, z, walk(v) - 0.41), 0.13, EDGE, MID, 0.115)
            g.strips(rib, 0.315, IRON, FAR, 0.345)
            g.strips([(x, z, t - 0.18) for x, z, t in rib], 0.43, EDGE, MID, 0.082)
            g.beam(
                (center - span / 2, z, walk(center - span / 2) - 0.369),
                (center + span / 2, z, walk(center + span / 2) - 0.369),
                0.212,
                IRON,
                FAR,
                0.284,
            )
        for j in range(-3, 4):
            x = center + span * j / 7
            g.beam((x, -5.21, walk(x) - 0.47), (x, 5.21, walk(x) - 0.47), 0.19, EDGE, FAR, 0.35)
    # Back-to-back benches on the centre line. No collision proxy spans
    # the side walks or the opening under any of the seven arches.
    for i in (-2.5, -1.5, -0.5, 0.5, 1.5, 2.5):
        x = span * i
        b = walk(x)
        for u in (-1.36, 1.36):
            g.box(x + u - 0.092, -0.54, x + u + 0.092, 0.54, b - 0.06, b + 0.45, IRON)
        for j in range(-3, 4):
            g.box(
                x - 1.72,
                j * 0.176 - 0.076,
                x + 1.72,
                j * 0.176 + 0.076,
                b + 0.41,
                b + 0.52,
                OAK,
                MID,
            )
        for u in (-1.53, 1.53):
            g.beam((x + u, 0, b + 0.38), (x + u, 0, b + 1.01), 0.11, IRON, FAR)
        for j in range(3):
            y = b + 0.61 + j * 0.146
            g.box(x - 1.68, -0.08, x + 1.68, 0.08, y, y + 0.12, OAK, MID)
        dx = x + 2.55
        b = walk(dx)
        lathe(
            g,
            dx,
            0,
            [
                (b - 0.04, 0.17),
                (b + 0.54, 0.135),
                (b + 0.89, 0.085),
                (b + 4, 0.059),
                (b + 4.18, 0.182),
            ],
            IRON,
            FAR,
            10,
            True,
        )
        lathe(g, dx, 0, [(b + 4.16, 0.19), (b + 4.68, 0.29)], LIGHT, MID, 6, True)
        lathe(g, dx, 0, [(b + 4.67, 0.321), (b + 4.91, 0.068)], IRON, FAR, 6, True)
