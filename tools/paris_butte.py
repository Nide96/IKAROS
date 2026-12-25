"""Sacré-Cœur, the porches, two stone terraces and the upper Louise-Michel steps."""

from itertools import pairwise
import shapely as sh
import numpy as np
from paris_halles_mesh import FAR, MID, STONE, LIME, WARM
from paris_plantes import Parterre
from paris_paroisses import balusters
from paris_ordres import side
from paris_industrial import lathe

PATH = (36, (186, 182, 168))
STRIP = (36, (141, 139, 133))
SAND = (36, (199, 186, 159), 5)
GRASS = (31, (106, 137, 68), 22)
DECK = (4, (204, 201, 187))
IRON = (43, (49, 66, 61))
TRIM = (21, (233, 229, 212))
FACES = (21, (176, 172, 157))
LANDING = 98.577
UPPER = 95.912
LOWER = 88.582


class Paliers(Parterre):
    ground_ids = (5, 20)

    def __init__(self, site):
        self.setup(
            site,
            [
                -30.311,
                -24.49,
                -21.56,
                -20.71,
                -18.96,
                -18.36,
                -11.441,
                -10.65,
                -9.873,
                -9.49,
                -3.27,
                -2.897,
                2.897,
                3.27,
                9.49,
                9.873,
                10.65,
                11.441,
                18.36,
                18.96,
                20.71,
                21.56,
                24.49,
                30.311,
            ],
            [
                38.89,
                43.21,
                52.61,
                56.32,
                57.88,
                59.42,
                62.682,
                64.068,
                66.713,
                67.229,
                71.754,
                72.126,
                75.288,
                77.518,
                78.119,
                83.62,
                84.671,
                90.172,
                91.221,
                96.722,
                97.561,
                100.96,
            ],
        )

    def height(self, u, v):
        # The installed twelve porches' treads run from 98.62 to 97.091.
        # Keep the new grade below their entire span, including the corners.
        h = self.levels
        a = h["court_plaza"][1]
        z = [
            38,
            57.77,
            59.42,
            62.682,
            64.068,
            66.713,
            75.288,
            77.518,
            78.119,
            83.62,
            84.671,
            90.172,
            91.221,
            96.722,
            97.561,
            100.96,
        ]
        if v < 57.88:
            y = 96.77 + min(1, max(0, (57.77 - v) / 14)) * 0.183
        else:
            y = np.interp(
                v,
                z,
                [
                    96.88,
                    96.77,
                    96.77,
                    96.77,
                    a - 0.042,
                    a,
                    h["court_edge"][1],
                    UPPER,
                    UPPER - 0.36,
                    93.092,
                    93.039,
                    90.604,
                    90.543,
                    LOWER - 0.386,
                    LOWER,
                    h["court_lowest"][1],
                ],
            )
        # Blend the two lateral terraces before the existing flanking roads.
        if v > 75.288 and abs(u) > 10.65:
            y += min(1, (abs(u) - 10.65) / 11.7) * float(
                np.interp(v, [75.288, 81, 92, 98, 101], [0, 0.51, 1.121, 0.417, 0])
            )
        return float(y - 0.004 * u * max(0, min(1, (75.283 - v) / 6)))

    def floors(self, g):
        self.transition(g, PATH)
        for i, (l, r) in enumerate(pairwise(self.xx)):
            for j, (a, b) in enumerate(pairwise(self.zz)):
                x = (l + r) * 0.5
                mat = PATH
                if a >= 78.11 and b < 97.58:
                    mat = GRASS if 10.64 < abs(x) < 24.49 else SAND
                elif b <= 75.288 and a >= 64:
                    mat = STRIP if j in (8, 10) or (r - l) < 0.582 else PATH
                elif a < 52.6 and abs(x) > 23:
                    mat = SAND
                g.slab(sh.box(l, a, r, b), self.height, mat)


def flight(g, a, c, z, end, h, low, n):
    """Individual upward-facing treads, no stacked internal faces."""
    for i in range(n):
        v = z + (end - z) * i / n
        w = z + (end - z) * (i + 1) / n
        t = h + (low - h) * i / n
        b = h + (low - h) * (i + 1) / n
        g.quad((a, v, t), (a, w, t), (c, w, t), (c, v, t), DECK)
        g.quad((a, w, t), (c, w, t), (c, w, b), (a, w, b), FACES)
        for x in (a, c):
            g.quad((x, v, t), (x, w, t), (x, w, b - 0.634), (x, v, b - 0.634), STONE)


def baluster(g, sign, height):
    x = sign * 20.319
    f = lambda u, h, d=0: (x + sign * d, u, h)
    balusters(g, f, 43.293, 56.449, height, 1.201)
    balusters(g, side(56.598), *sorted((sign * 11.973, sign * 20.306)), height, 1.09)
    for z in (44.162, 50.273, 56.328):
        g.box(
            x - 0.399, z - 0.416, x + 0.399, z + 0.416, height - 0.065, height + 1.314, STONE, FAR
        )
        lathe(
            g,
            x,
            z,
            [
                (height + 1.27, 0.41),
                (height + 1.449, 0.392),
                (height + 1.496, 0.254),
                (height + 1.762, 0.078),
            ],
            TRIM,
            MID,
            8,
            True,
        )


def sacre(g, h, site):
    paliers = Paliers(site)
    for sign in (-1, 1):
        a, b = sorted((sign * 11.416, sign * 20.617))
        g.box(a, 42.43, b, 56.593, 95.27, LANDING, STONE, FAR, cap=DECK)
        baluster(g, sign, LANDING)
        for i in range(10):
            x = sign * (11.437 + i * 0.863)
            g.beam((x, 56.641, 96.861), (x, 56.641, 98.365), 0.217, WARM, MID)
        g.box(a - 0.066, 56.391, b + 0.066, 56.836, 98.233, 98.594, TRIM, FAR)
        for k in range(4):
            x = sign * (12.331 + k * 2.302)
            g.box(x - 0.194, 56.506, x + 0.194, 56.963, 96.721, 98.482, LIME, FAR)
        # Cheeks and upper railings sit outside the existing doors and steps.
        x = sign * 11.669
        g.beam((x, 52.79, 98.752), (x, 58.066, 97.091), 0.431, LIME, FAR, 0.421)
        g.beam((x, 52.764, 99.944), (x, 58.11, 98.277), 0.124, IRON, FAR)
        for i in range(8):
            z = 52.779 + i * 0.752
            t = 99.942 - i * 0.235
            g.post((x, z), 0.062, t - 1.244, t, IRON, MID, n=6)
        for x in (11.52, 18.269, 24.47):
            y = paliers.height(sign * x, 75.499)
            g.box(
                sign * x - 0.303, 75.117, sign * x + 0.303, 75.773, y - 0.19, y + 1.142, STONE, FAR
            )
        g.beam((sign * 10.772, 75.448, 96.902), (sign * 24.482, 75.448, 96.902), 0.192, LIME, FAR)
        for i in range(22):
            x = sign * (10.808 + 0.631 * i)
            g.beam((x, 75.451, 95.843), (x, 75.451, 96.842), 0.133, IRON, MID)
    # Three flights with two horizontal breaks lead to the sloping lawns.
    edges = [(78.119, 83.62), (84.671, 90.172), (91.221, 96.722)]
    for j, (a, b) in enumerate(edges):
        hi = UPPER - j * (UPPER - LOWER) / 3
        low = UPPER - (j + 1) * (UPPER - LOWER) / 3
        flight(g, -10.378, 10.378, a, b, hi, low, 15)
        if j < 2:
            g.box(-10.378, b, 10.378, edges[j + 1][0], low - 0.57, low, WARM, FAR, cap=DECK)
        for x in (-10.068, -3.303, 3.303, 10.068):
            g.beam((x, a, hi + 1.038), (x, b, low + 1.038), 0.089, IRON, FAR)
            for i in range(6):
                g.post(
                    (x, a + i * (b - a) / 5),
                    0.041,
                    hi - i * (hi - low) / 5 - 0.131,
                    hi - i * (hi - low) / 5 + 1.066,
                    IRON,
                    MID,
                    n=6,
                )
            if j < 2:
                g.beam((x, b, low + 1.038), (x, edges[j + 1][0], low + 1.038), 0.089, IRON, FAR)
        for sign in (-1, 1):
            x = sign * 10.469
            g.beam((x, a, hi - 0.152), (x, b, low - 0.152), 0.612, TRIM, FAR, 0.926)
            if j < 2:
                g.beam(
                    (x, b, low - 0.152), (x, edges[j + 1][0], low - 0.152), 0.612, TRIM, FAR, 0.926
                )
    g.box(-10.375, 77.442, 10.375, 78.121, 95.387, UPPER, STONE, FAR, cap=DECK)
    g.box(-10.375, 96.722, 10.375, 97.528, LOWER - 0.48, LOWER, STONE, FAR, cap=DECK)
