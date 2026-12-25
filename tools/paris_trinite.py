"""Ballu's Trinité façade after the removal of the temporary works."""

from math import cos, sin, pi
from paris_halles_mesh import FAR, MID, STONE, WARM, LIME
from paris_industrial import lathe
from paris_ordres import LEAD, STAINED, west, side, panel_door, column, vault, drum
from paris_eglises import cross, dial
from paris_auxerrois import wheel
from paris_eustache import arc, arch
from paris_paroisses import (
    CHALK,
    ZINC,
    aisle,
    walls,
    step,
    offset,
    course,
    balusters,
    basilica,
    niche,
    slit,
    apse,
)


def lantern(g, x, z, b, t, r, count=8):
    for k in range(count):
        a = k * 2 * pi / count
        column(g, x + r * cos(a), z + r * sin(a), b, t, r * 0.119, FAR, 1, 8)
    lathe(
        g,
        x,
        z,
        [(t - 0.17, 1.12 * r), (t + 0.06, 1.19 * r), (t + 0.25, 1.06 * r)],
        LIME,
        FAR,
        16,
        True,
    )
    drum(g, x, z, r * 1.04, t + 0.24, r * 0.92, LEAD, count)
    cross(g, x, z, t + r * 0.89, r * 0.91)


def campanile(g, h):
    # The scanner sees a 14 m wide flat enclosure at 78.59 in game
    # coordinates. The actual clock, belfry and crown step back above the nave.
    x = 1.86
    g.box(-3.17, -5.2, 7.19, 5.2, 39, 48.72, CHALK)
    for f in walls(2.01, 0, 5.18, 5.2):
        for v in (-1.84, 0, 1.84):
            slit(g, f, v, 43.72, 47.41, 0.63, FAR)
        for v in (-4.65, -3.76, 3.76, 4.65):
            a, c, _ = f(v, 42, 0.35)
            column(g, a, c, 42.57, 48.05, 0.34, FAR, 1, 9)
        for i in [42.27, 43.31, 48.15]:
            course(g, f, -5.38, 5.38, i, 0.36, 0.54)
        balusters(g, f, -5.07, 5.07, 48.72, 1.04)
    g.box(-3.58, -5.71, 7.61, 5.71, 48.29, 48.85, STONE, cap=ZINC, bottom=True)
    g.box(-2.18, -4.04, 5.9, 4.04, 48.8, 53.42, STONE)
    for f in walls(x, 0, 4.04):
        dial(g, f, 1.54, 51.25)
        course(g, f, -4.22, 4.22, 53.31, 0.45, 0.39)
        for s in (-1, 1):
            u, v, _ = f(3.43 * s, 49, 0.24)
            column(g, u, v, 48.9, 53.17, 0.39, FAR, 1)
    for k in range(4):
        a = k * pi / 2
        u = x + 6.01 * cos(a + pi / 4)
        v = 6.01 * sin(a + pi / 4)
        lathe(
            g, u, v, [(49, 0.54), (52.81, 0.42), (53.23, 0.56), (54.61, 0.12)], STONE, FAR, 8, True
        )
    # Octagonal transition and fluted mullions.
    r = 3.78
    lathe(g, x, 0, [(53.41, 4.46), (53.96, 4.06), (54.32, 3.97)], LIME, FAR, 16, True)
    lathe(g, x, 0, [(54.32, r), (60.72, r)], CHALK, FAR, 8, True)
    for i in range(8):
        a = (i + 0.5) * pi / 4

        def f(u, y, d=0):
            return (
                x + cos(a) * (r * cos(pi / 8) + d) - u * sin(a),
                sin(a) * (r * cos(pi / 8) + d) + u * cos(a),
                y,
            )

        slit(g, f, 0, 54.86, 60.06, 0.87, FAR)
        p, q, _ = f(-1.39, 54, 0.36)
        column(g, p, q, 54, 60.68, 0.37, FAR, 2, 10)
        g.beam(f(-1.55, 60.53, 0.1), f(0, 61.86, 0.28), 0.24, WARM, MID)
        g.beam(f(1.55, 60.53, 0.1), f(0, 61.86, 0.28), 0.24, WARM, MID)
    lathe(g, x, 0, [(60.61, 3.7), (61.07, 4.42), (61.54, 4.02)], LIME, FAR, 16, True)
    drum(g, x, 0, 3.91, 61.5, 2.88, LEAD, 12, True)
    lathe(g, x, 0, [(63.86, 1.98), (64.39, 2.16), (64.62, 1.7)], STONE, FAR, 16, True)
    lantern(g, x, 0, 64.62, 67.57, 1.61)


def porch(g, b):
    # All three deep bays and the two lateral passages stay open.
    g.box(-5.41, -13.21, 6.6, 13.21, b - 6.21, b, STONE, cap=CHALK)
    g.box(3.89, -12.49, 7.72, 12.49, b, 23.01, WARM)
    f = west(3.89)
    for v in (-8.32, 0, 8.32):
        panel_door(g, f, v, b + 0.14, b + 5.68, 1.95)
        course(g, f, v - 2.85, v + 2.85, b + 8.41, 0.42, 0.71)
    for v in (-12.49, -4.16, 4.16, 12.49):
        g.box(-3.56, v - 1.09, -1.03, v + 1.09, b, 22.64, STONE)
        g.box(-3.98, v - 1.27, -0.78, v + 1.27, b, b + 2.69, WARM)
        for t in (b + 2.77, b + 7.82, b + 8.28):
            g.box(-4.15, v - 1.36, -0.75, v + 1.36, t - 0.19, t + 0.17, LIME, bottom=True)
        niche(g, west(-3.56), v, b + 3.06, 2.91)
        for s in (-1, 1):
            column(g, -3.76, v + s * 1.02, b + 2.82, b + 7.69, 0.195, MID, 1, 8)
    for v in (-8.32, 0, 8.32):
        vault(g, west(-3.56), v, b + 7.85, 3.081, 3.15, 22.67, 2.53, n=18)
        arc(g, west(-3.56), v, b + 7.85, 3.45, 0.21, 0.23, CHALK, MID, 18, rise=3.43)
    for s in (-1, 1):
        vault(g, side(s * 13.58), 1.43, b + 7.9, 2.46, 2.41, 22.66, 1.25)
    g.box(-4.09, -13.96, 4.2, 13.96, 22.51, 23.26, LIME, bottom=True)


def trinite(g, h):
    ground = h["street"]
    floor = ground + 4.05
    step(g, -14.5, -5.41, 0, 4.37, ground + 0.12, floor, 23, 0.64)
    for s in (-1, 1):
        step(g, -13.04, -5.41, 8.47 * s, 2.97, ground + 0.27, floor, 22, 0.39)
        g.box(-5.42, min(12 * s, 17.13 * s), 5.16, max(12 * s, 17.13 * s), ground - 1, floor, WARM)
        balusters(g, west(-5.42), min(s * 11.87, s * 16.98), max(s * 11.87, s * 16.98), floor, 1.13)
    porch(g, floor)
    basilica(g, 6.91, 72.58, 12.76, ground, 32.66, h["ridge"], 9, 23.11, window=2.1)
    for s in (-1, 1):
        aisle(g, s, 8.81, 74.55, 12.72, 17.22, ground, 20.45, h["aisle"], 9, r=1.58, low=11.97)
        balusters(g, side(s * 12.69), 9.2, 71.35, 32.3, 1.16)
    apse(g, 72.17, 0, 8.65, ground - 1, 31.72, h["choir"], 7, height=8.24)
    apse(g, 73.41, 0, 10.96, ground - 2, 20.08, 23.27, 9, height=7.65)
    # The flanking turrets and recessed side chapels are not scaled copies
    # of the central campanile.
    for s in (-1, 1):
        z = s * 13.41
        g.box(3.91, z - 3.84, 9.87, z + 3.84, ground - 1, 35.18, STONE)
        for f in (offset(west(3.91), z), offset(side(z + s * 3.84), 6.89)):
            for y in (14.69, 23.14, 27.2, 34.02):
                course(g, f, -3.05, 3.05, y, 0.43, 0.49)
            for y in (15.63, 27.81):
                arch(g, f, 0, y, y + 3.92, 1.71, STAINED, divisions=2)
        g.box(3.22, z - 4.21, 10.15, z + 4.21, 34.95, 35.52, LIME, bottom=True)
        g.box(0.3, z - 2.09, 4.61, z + 2.09, 23.11, 39.52, CHALK)
        niche(g, west(0.3), z, 29.03, 3.28)
        lathe(
            g,
            2.51,
            z,
            [(38.72, 2.48), (39.61, 2.67), (40.13, 2.17), (42.5, 1.76)],
            STONE,
            FAR,
            8,
            True,
        )
        lantern(g, 2.51, z, 42.42, 44.82, 1.37)
    g.box(-1.55, -12.52, 7.34, 12.52, 23.26, 38.79, CHALK)
    f = west(-1.55)
    for y, width, depth in [
        (23.67, 0.37, 0.45),
        (26.42, 0.52, 0.57),
        (36.62, 0.36, 0.21),
        (38.21, 0.65, 0.82),
    ]:
        course(g, f, -12.85, 12.85, y, width, depth)
    for x in (-8.32, 0, 8.32):
        for j in range(-2, 3):
            slit(g, f, x + j * 1.03, 24.02, 25.89, 0.36)
        if x == 0:
            wheel(g, f, 0, 31.63, 3.27, 16)
            for r in (3.45, 3.81):
                arc(g, f, 0, 31.63, r, 0.23, 0.22, LIME, MID, 36, True)
        else:
            for j in (-1, 1):
                arch(g, f, x + 1.03 * j, 27.39, 32.56, 0.91, STAINED, divisions=2, tracery=False)
            arc(g, f, x, 32.35, 2.13, 0.18, 0.27, LIME, MID, 16)
            column(g, -1.79, x, 27.31, 32.71, 0.143, MID, 1, 8)
    for p in (-12.37, -4.58, 4.58, 12.37):
        g.box(-2.61, p - 0.89, -1.49, p + 0.89, 23.08, 38.57, STONE)
        niche(g, west(-2.61), p, 29.1, 3.37)
        for s in (-1, 1):
            column(g, -2.62, p + 0.87 * s, 27.27, 35.55, 0.23, FAR, 2, 8)
        g.box(-3.06, p - 1.26, -1.29, p + 1.26, 35.48, 36.14, LIME, bottom=True)
    g.box(-2.89, -13.53, 7.61, 13.53, 38.7, 39.54, LIME, bottom=True)
    balusters(g, west(-2.45), -12.72, 12.72, 39.53, 1.03)
    g.box(-2.69, -5.44, 7.41, 5.44, 39.51, 42.63, STONE)
    campanile(g, h)
