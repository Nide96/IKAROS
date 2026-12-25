"""The west gable, square cloister and compound east end of Saint-Martin."""

from math import cos, sin, pi
from paris_auxerrois import glass, wheel
from paris_eustache import arc, arch
from paris_halles_mesh import FAR, MID, STONE, WARM, LIME
from paris_industrial import lathe
from paris_ordres import LEAD, STAINED, west, side, column, panel_door
from paris_eglises import cross, roof
from paris_clochers import vent, hipped
from paris_paroisses import (
    CHALK,
    SLATE,
    ZINC,
    bays,
    offset,
    course,
    balusters,
    basilica,
    slit,
    apse,
)

TILE = (4, (142, 105, 61))


def turrets(g, h):
    for x, z in [(-1.75, -10.51), (-1.78, 10.31)]:
        lathe(
            g,
            x,
            z,
            [(h - 1, 2.13), (22.8, 2.11), (23, 1.93), (29.4, 1.94), (29.63, 2.09)],
            CHALK,
            FAR,
            8,
            True,
        )
        for t in (15.83, 20.54, 24.41, 29.52):
            lathe(g, x, z, [(t - 0.31, 2.02), (t, 2.22), (t + 0.16, 2.15)], STONE, FAR, 8)
        for j in range(8):
            a = pi * (j + 0.5) / 4

            def f(u, y, d=0):
                return x + cos(a) * (1.79 + d) - sin(a) * u, z + sin(a) * (1.79 + d) + cos(a) * u, y

            slit(g, f, 0, 25.08, 28.27, 0.31)
            for y in (11.64, 16.67, 21.14):
                vent(g, offset(f, 0, 0.19), 0, y, 0.31, 1.25)
        lathe(g, x, z, [(29.67, 2.36), (30.22, 2.02), (36.09, 0.12)], SLATE, FAR, 8, True)
        cross(g, x, z, 35.86, 1.28)


def choir(g, h):
    # Three radii, progressively lower towards rue Réaumur.
    x = 45.2
    g.box(x - 1.42, -7.72, 50.34, 7.77, 6, 27.18, CHALK)
    roof(g, True, x - 0.7, 50.36, 7.8, 27.18, h["choir"])
    apse(g, 50.31, 0.1, 7.83, 5.63, 27.21, h["choir"], 7, height=5.49, outer=0.51)
    g.box(43.94, -13.21, 52.07, 13.42, 5.69, 18.48, STONE, cap=ZINC)
    apse(g, 52.06, 0.08, 13.61, 5.69, 17.14, h["close"] - 2.32, 11, height=7.21, outer=0.42)
    g.box(60.53, -3.86, 68, 6.31, 5.37, 16.46, CHALK, cap=ZINC)
    apse(g, 67.17, 1.42, 7.6, 5.42, 16.54, h["chapel"], 9, height=7.53, outer=0.39)
    for s in (-1, 1):
        apse(g, 56.67, 9.33 * s, 4.92, 5.55, 17.07, 19.5, 5, height=6.22, outer=0.33)
        g.box(44.61, 9.15 * s - 3.47, 55.47, 9.15 * s + 3.46, 16.24, 17.16, WARM, cap=SLATE)
        for k in range(3):
            arch(g, side(s * 13.31), 46.74 + 1.91 * k, 10.12, 15.31, 0.62, STAINED, divisions=1)
    g.box(37.99, 9.65, 46.32, 18.94, 5.61, 23.61, STONE)
    hipped(g, 37.66, 46.47, 14.33, 4.92, 23.61, h["tower"], 3.49, TILE)
    f = side(18.94)
    for y in (11.14, 18.02):
        for x in (40.66, 43.72):
            arch(g, f, x, y, y + 3.23, 0.73, STAINED, divisions=1)
            arc(g, f, x, y + 3.23, 1.04, 0.21, 0.23, LIME, MID, 12)
        course(g, f, 38, 46.31, y - 0.39)
    for x in (38.37, 42.21, 45.98):
        column(g, x, 19.07, 9.86, 23.19, 0.23, MID, 1, 8)


def grille(g, b):
    # The historic entrance on rue Saint-Martin. The stone piers and
    # closely spaced iron bars are part of the near-surface obstacle mesh.
    x = -28.41
    iron = (43, (51, 57, 58))
    for s in (-1, 1):
        for c in (3.01, 8.15):
            z = s * c
            h = b + 4.46 if c == 3.01 else b + 3.18
            g.box(x - 0.51, z - 0.48, x + 0.51, z + 0.48, b - 1, h, LIME)
            for y in [b + 0.54, h - 0.31, h]:
                g.box(x - 0.66, z - 0.59, x + 0.66, z + 0.59, y - 0.13, y + 0.16, WARM, bottom=True)
            lathe(
                g,
                x,
                z,
                [(h + 0.11, 0.21), (h + 0.32, 0.42), (h + 0.61, 0.36), (h + 0.85, 0.08)],
                STONE,
                MID,
                8,
                True,
            )
    for z, r, t in [
        (0, 2.52, 4.21),
        (-5.59, 2.13, 3.01),
        (5.59, 2.13, 3.01),
        (-10, 1.43, 2.99),
        (10, 1.43, 2.99),
    ]:
        low = b + 0.21 if z == 0 else b + 0.87
        if z:
            g.box(x - 0.31, z - r, x + 0.31, z + r, b - 1, low, CHALK)
        n = round(2 * r / 0.237)
        for i in range(n + 1):
            u = z - r + 2 * r * i / n
            g.beam((x, u, low), (x, u, b + t + 0.11), 0.049, iron, FAR)
            g.beam((x, u, b + t + 0.1), (x, u, b + t + 0.25), 0.082, iron, MID, 0.052, True)
        for y in (low + 0.06, b + t - 0.58, b + t):
            g.beam((x, z - r, y), (x, z + r, y), 0.109, iron, FAR)
    for i in range(-4, 5):
        arc(g, west(x), i * 0.55, b + 3.94, 0.207, 0.04, 0.063, iron, MID, 10, True)


def prieure(g, h):
    b = h["street"]
    basilica(g, 0.05, 45.46, 9.74, b, 25.41, h["ridge"], 6, 15.47, gothic=True, window=2.31)
    f = west(0.05)
    for sign in (-1, 1):
        g.beam(f(9.92 * sign, 25.36, 0.1), f(0, h["ridge"], 0.1), 0.29, LIME, FAR)
        g.beam(f(4.41 * sign, b, 0.29), f(4.41 * sign, 25.47, 0.29), 0.72, WARM, FAR)
        glass(g, f, 6.83 * sign, 16.21, 22.69, 1.79, 1)
        slit(g, f, 0.39 * sign, 32.46, 34.41, 0.2)
    cross(g, 0.22, 0, h["ridge"] - 0.17, 1.98)
    panel_door(g, f, 0, b + 0.18, 11.67, 1.97)
    glass(g, f, 0, 15.08, 23.86, 6.47, 4)
    course(g, f, -9.59, 9.59, 14.56, 0.38, 0.37)
    balusters(g, f, -9.4, 9.4, 25.05, 0.86)
    wheel(g, f, 0, 28.61, 2.12, 10)
    grille(g, b)
    turrets(g, b)
    choir(g, h)
    # Continuous open museum court surrounded by four separate wings.
    for a, z, x, t, y in [
        (4.91, -52.49, 11.9, -9.81, h["wing"]),
        (11.81, -53.34, 43.01, -39.62, h["rear"]),
        (35.51, -39.67, 43.16, -17.71, h["annex"]),
        (9.74, -22.18, 35.69, -9.76, h["roof"]),
    ]:
        g.box(a, z, x, t, b - 2, y - 0.51, CHALK, cap=ZINC)
        g.box(a - 0.18, z - 0.15, x + 0.19, t + 0.19, y - 0.57, y, STONE, cap=LEAD, bottom=True)
    for f, a, t, n, y in [
        (side(-22.18), 12.11, 35.42, 6, 19.3),
        (west(35.51), -39.38, -22.37, 5, 13.07),
        (lambda u, y, d=0: (11.9 + d, u, y), -39.52, -22.22, 5, 15.69),
        (lambda u, y, d=0: (u, -39.62 + d, y), 12.17, 35.2, 6, 16.82),
    ]:
        bays(g, f, a, t, n, b + 0.31, b + 4.27, 1.05)
        if y > 15:
            bays(g, f, a, t, n, b + 5.33, y, 0.84)
    bays(g, west(4.91), -50.24, -11.44, 10, 8.35, 14.79, 1.12)
