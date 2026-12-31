"""Saint-Antoine-des-Quinze-Vingts, main entrance at 66 avenue Ledru-Rollin.
Metric stonework and paired lancets. The west end follows the diagonal parcel.
"""

from math import sin, cos, pi, tau
import numpy as np
from paris_halles_mesh import Mesh, FAR, MID, LIME, IRON, SLATE, ZINC, STONE, SHADE
from paris_onze.venues import world
from paris_cite_letters import inscription, GLYPHS

BASE = 6.6
BRICK = (8, (201, 182, 154))
CREAM = (21, (232, 220, 196))
SAND = (21, (194, 166, 135))
GRAPHITE = (0, (53, 54, 52))
VITRAL = (0, (59, 68, 78), 230)
PORTAL = (0, (56, 49, 46))
GOLD = (0, (192, 153, 79))
BLUE = (0, (55, 69, 87))
CLOSE = 82
GLYPHS.update(
    {
        "S": ("34 14 03 12 22 31 20 00",),
        "T": ("04 34", "14 10"),
        "E": ("34 04 00 30", "02 22"),
        "O": ("01 03 14 24 33 31 20 10 01",),
        "Y": ("04 12 34", "12 10"),
    }
)


def arch(g, p, x, z, y, w, rise, material, trim=0.117):
    r = w / 2
    h = y + rise - r
    g.quad(p(x - r, z, y), p(x + r, z, y), p(x + r, z, h), p(x - r, z, h), material)
    g.beam(p(x - r - 0.02, z + 0.03, y), p(x - r - 0.02, z + 0.03, h), trim, CREAM, MID)
    g.beam(p(x + r + 0.02, z + 0.03, y), p(x + r + 0.02, z + 0.03, h), trim, CREAM, MID)
    for i in range(16):

        def pt(j, b, depth=0):
            a = pi * j / 16
            return p(x + cos(a) * (r + b), z + depth, h + sin(a) * (r + b))

        g.tri(p(x, z, h), pt(i, 0), pt(i + 1, 0), material)
        g.quad(
            pt(i, -0.013, 0.044),
            pt(i, trim, 0.044),
            pt(i + 1, trim, 0.044),
            pt(i + 1, -0.013, 0.044),
            CREAM if i % 2 else STONE,
            MID,
        )
    if material == VITRAL:
        for i in (-1, 0, 1):
            u = x + i * r * 0.43
            g.beam(
                p(u, z + 0.034, y), p(u, z + 0.034, h + 0.88 * r), 0.045, IRON, CLOSE
            )
        for t in (0.33, 0.66, 0.92):
            a = y + t * (h - y)
            g.beam(p(x - r, z + 0.035, a), p(x + r, z + 0.035, a), 0.05, IRON, CLOSE)


def tower(g):
    cx, cv = 6.76, -3.04
    g.box(cx - 2.86, cv - 2.9, cx + 2.86, cv + 2.9, 5.25, 33.23, BRICK)
    for y, t, w in (
        (12.1, 0.19, 2.96),
        (19.36, 0.27, 2.99),
        (23.16, 0.22, 3.0),
        (24.14, 0.44, 3.12),
        (31.56, 0.33, 3.04),
        (32.4, 0.51, 3.18),
        (33.01, 0.31, 3.28),
    ):
        g.box(cx - w, cv - w, cx + w, cv + w, y, y + t, CREAM)
    for i in range(4):
        a = i * pi / 2

        def p(u, v, h):
            return cx + cos(a) * u - sin(a) * v, cv + sin(a) * u + cos(a) * v, h

        for x in (-2.52, 2.52):
            g.beam(p(x, 2.96, 19.7), p(x, 2.96, 32.4), 0.33, STONE)
        for x in (-0.956, 0.956):
            arch(g, p, x, 2.96, 25.12, 1.43, 5.89, GRAPHITE, 0.2)
            for k in range(15):
                y = 25.17 + 0.302 * k
                g.beam(
                    p(x - 0.69, 3.034, y),
                    p(x + 0.69, 3.034, y),
                    0.082,
                    (0, (101, 87, 74)),
                    CLOSE,
                )
        for k in range(10):
            u = (k - 4.5) * 0.546
            g.beam(p(u, 3.04, 31.89), p(u, 3.04, 32.45), 0.23, CREAM, MID)

        # Four-sided arrow with a short cusp near the cross, and small louvers.
        def at(t, r, y):
            return p(t * r, r, y)

        for low, high, r, s in [
            (33.29, 34.83, 3.42, 2.81),
            (34.83, 44.72, 2.81, 0.59),
            (44.72, 47.91, 0.59, 0.16),
        ]:
            g.quad(at(-1, r, low), at(1, r, low), at(1, s, high), at(-1, s, high), BLUE)
            for t in (-1, -0.5, 0, 0.5):
                g.beam(at(t, r + 0.045, low), at(t, s + 0.045, high), 0.085, IRON, MID)
        g.tri(
            p(-0.86, 2.995, 34.95), p(0.86, 2.995, 34.95), p(0, 2.79, 37.18), GRAPHITE
        )
        for s in (-1, 1):
            g.beam(p(s * 0.89, 3, 34.95), p(0, 2.83, 37.22), 0.15, ZINC, MID)
    g.post((cx, cv), 0.19, 47.81, 48.4, IRON, FAR)
    g.beam((cx, cv, 48.2), (cx, cv, 49.6), 0.105, GOLD, FAR)
    g.beam((cx - 0.48, cv, 49.03), (cx + 0.48, cv, 49.03), 0.123, GOLD, FAR)
    # Cylindrical staircase against the inside corner.
    g.post((4.08, -5.65), 1.17, 7, 30.42, SAND, FAR, 12)
    for y in (18, 23.5, 29.9):
        g.post((4.08, -5.65), 1.26, y, y + 0.26, CREAM, MID, 12)
    for j in range(12):

        def rim(k):
            return (
                4.08 + 1.42 * cos(k * tau / 12),
                -5.65 + 1.42 * sin(k * tau / 12),
                30.42,
            )

        g.tri(rim(j + 1), rim(j), (4.08, -5.65, 33.02), BLUE)


def church():
    g = Mesh(world((6178.5, 964), (0.879, 0.477)))
    p = lambda x, z, y: (x, z, y)
    # Main aisle, aisles at eaves level, crossing and lantern.
    # The choir closes on the oblique line of rue Traversière (OSM 94236417).
    g.solid(
        [
            (-9.45, -0.65),
            (-8.04, -72.02),
            (-5.96, -72.26),
            (11.90, -65.21),
            (10.69, -60.40),
            (9.43, -0.65),
        ],
        5,
        16.42,
        BRICK,
        cap=ZINC,
    )
    g.post((-6.88, -72.03), 1.27, 5.0, 17.88, SAND, FAR, 12)
    g.post((-6.88, -72.03), 1.38, 17.87, 18.09, ZINC, FAR, 12)
    for j in range(12):

        def cap(k):
            return (
                -6.88 + 1.39 * cos(k * tau / 12),
                -72.03 + 1.39 * sin(k * tau / 12),
                18.09,
            )

        g.tri(cap(j), cap(j + 1), (-6.88, -72.03, 20.44), SLATE)
    # Hipped apse roof and tall paired windows.
    for j in range(8):

        def end(k):
            return (-5.61 * cos(k * pi / 8), -60.92 - 5.61 * sin(k * pi / 8))

        a, b = end(j), end(j + 1)
        g.wall(a, b, 16.38, 20.06, BRICK)
        g.tri((*a, 20.06), (*b, 20.06), (0, -60.92, 23.32), SLATE)
        g.beam((*a, 20.12), (0, -60.92, 23.38), 0.09, ZINC, MID)
        t = (j + 0.5) * pi / 8

        def around(u, v, h):
            return (-cos(t) * v + u * sin(t), -60.92 - sin(t) * v - u * cos(t), h)

        for k in (-0.48, 0.48):
            arch(g, around, k, 5.55, 16.96, 0.68, 2.52, VITRAL)
    for i in range(7):
        x = -4.9 + 2.48 * i
        v = -72.26 + (x + 5.96) * 0.3947

        def rear(u, d, h):
            return (x + 0.930 * u + 0.367 * d, v + 0.367 * u - 0.930 * d, h)

        arch(g, rear, 0, 0.065, 9.25, 1.44, 5.26, VITRAL)
        g.beam(rear(-1.04, 0.05, 6.11), rear(-1.04, 0.05, 16.58), 0.31, STONE, MID)
    g.beam((-5.93, -72.29, 16.42), (11.94, -65.23, 16.42), 0.34, CREAM)
    g.box(-5.61, -60.92, 5.61, -0.3, 15.92, 20.06, BRICK)
    for sign in (-1, 1):

        def side(u, v, y):
            return (sign * v, -sign * u, y)

        g.quad(
            (0, -61.03, 23.32),
            (0, -0.17, 23.32),
            (5.94 * sign, -0.17, 20.07),
            (5.94 * sign, -61.03, 20.07),
            SLATE,
        )
        for j in range(14):
            v = -6.66 - j * 3.93
            g.beam((0, v, 23.38), (sign * 5.88, v, 20.14), 0.106, ZINC, MID)
            for k in (-0.71, 0.71):
                arch(g, side, -sign * v + k, 5.66, 16.94, 0.97, 2.61, VITRAL)
            g.box(
                sign * 5.61 - 0.23,
                v - 1.91,
                sign * 5.61 + 0.23,
                v - 1.54,
                16.06,
                20.04,
                STONE,
                MID,
            )
    g.box(-9.43, -30.1, 9.43, -20.3, 16.39, 23.09, SAND, cap=ZINC)
    g.post((0, -25.1), 5.03, 22.94, 24.78, CREAM, FAR, 16)
    for i in range(16):

        def ring(k, j):
            r, h = [(5.43, 24.69), (4.13, 26.24), (1.6, 26.99)][j]
            a = k * tau / 16
            return (r * cos(a), -25.1 + r * sin(a), h)

        for j in (0, 1):
            g.quad(
                ring(i, j),
                ring(i + 1, j),
                ring(i + 1, j + 1),
                ring(i, j + 1),
                (0, (112, 150, 155)),
            )
            g.beam(ring(i, j), ring(i, j + 1), 0.115, IRON, MID)
    g.post((0, -25.1), 1.62, 26.91, 27.28, ZINC, FAR, 16)
    # Main portal with a carved arch, tympanum and three lancets.
    g.box(-9.47, -5.66, 3.93, 0.15, 4.87, 18.48, BRICK)
    g.box(-4.57, -1.34, 4.36, 0.37, 4.82, 20.01, BRICK)
    g.tri((-4.57, 0.37, 20.01), (4.36, 0.37, 20.01), (-0.1, 0.37, 23.42), BRICK)
    for s in (-1, 1):
        g.beam((-0.1, 0.52, 23.62), (-0.1 + s * 4.74, 0.52, 20.01), 0.38, CREAM)
        g.beam(
            (-0.1 + s * 4.33, 0.51, 6.51), (-0.1 + s * 4.33, 0.51, 20.01), 0.46, STONE
        )
        for k in range(6):
            u = -0.1 + s * (0.46 + k * 0.67)
            g.post((u, 0.51), 0.126, 22.8 - 0.49 * k, 23.04 - 0.49 * k, LIME, MID, 6)
    for x, w, h in ((-2.51, 1.52, 4.9), (-0.10, 1.96, 6.36), (2.31, 1.52, 4.9)):
        arch(g, p, x, 0.421, 14.61, w, h, VITRAL, 0.226)
    for y in (13.25, 14.23):
        g.box(-4.36, 0.41, 4.16, 0.79, y, y + 0.16, CREAM)
    inscription(g, p, "SAINT ANTOINE", 13.59, 0.465, 0.104, GRAPHITE, CLOSE)
    arch(g, p, -0.1, 0.456, 6.58, 4.82, 5.98, PORTAL, 0.31)
    for i in range(3):
        radius = 2.78 + 0.152 * i
        for j in range(32):

            def a(k):
                return (
                    -0.1 + radius * cos(k * pi / 32),
                    0.58,
                    10.15 + radius * sin(k * pi / 32),
                )

            g.beam(a(j), a(j + 1), 0.141, [STONE, CREAM, SAND][i], MID)
    for s in (-1, 1):
        for m in range(3):
            u = -0.1 + s * (2.76 + m * 0.19)
            g.post((u, 0.55), 0.14, 6.52, 10.06, STONE, MID)
            g.post((u, 0.55), 0.214, 9.86, 10.19, CREAM, MID)
        for j in range(3):
            u = -0.1 + s * (0.23 + 0.82 * j)
            g.beam((u, 0.503, 6.68), (u, 0.503, 9.84), 0.06, (0, (110, 89, 65)), CLOSE)
    g.box(-2.51, 0.49, 2.31, 0.61, 9.88, 10.08, IRON, MID)
    for i in range(10):
        a = pi * (i + 0.5) / 10
        g.beam(
            (-0.1, 0.52, 10.1),
            (-0.1 + 2.32 * cos(a), 0.52, 10.1 + 2.32 * sin(a)),
            0.067,
            IRON,
            CLOSE,
        )
    for u in (-8.32, -6.93, -5.55):
        for y in (8, 13.61):
            arch(g, p, u, 0.201, y, 0.8, 3.42, VITRAL)
    g.box(-9.5, -0.05, -4.54, 0.41, 18.35, 18.67, CREAM)
    for i in range(13):
        u = -9.34 + 0.39 * i
        g.post((u, 0.25), 0.071, 18.68, 19.41, STONE, MID, 6)
    g.beam((-9.5, 0.25, 19.41), (-4.47, 0.25, 19.41), 0.18, CREAM)
    tower(g)
    for x in (5.66, 6.86, 8.06):
        arch(g, p, x, 0.18, 14.57, 0.74, 3.52, VITRAL)
    # Iron clock under the twin openings.
    for i in range(48):

        def dial(k, r):
            return (6.76 + r * cos(tau * k / 48), 0.251, 21.51 + r * sin(tau * k / 48))

        def face(k, r):
            u, _, h = dial(k, r)
            return (u, 0.187, h)

        g.tri(
            face(0, 0), face(i, 1.33), face(i + 1, 1.33), (0, (236, 229, 205), 229), MID
        )
        g.beam(dial(i, 1.33), dial(i + 1, 1.33), 0.089, IRON, MID)
        if i % 4 == 0:
            g.beam(dial(i, 0.97), dial(i, 1.26), 0.072, IRON, MID)
    for j, r in ((5, 0.98), (16, 0.79)):
        g.beam(dial(0, 0), dial(j, r), 0.109, GRAPHITE, MID)
    return g
