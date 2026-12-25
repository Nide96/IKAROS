"""Saint-Nicolas-des-Champs and Saint-Laurent. Two oblique street fronts."""

from math import cos, sin, pi
from itertools import pairwise
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, SHADE, LIME
from paris_industrial import lathe
from paris_ordres import LEAD, west, side, column, drum, panel_door
from paris_eglises import cross, dial, roof
from paris_sainte_chapelle import pinnacle, ogive
from paris_auxerrois import glass, wheel
from paris_paroisses import (
    CHALK,
    SHUTTER,
    DARK,
    SLATE,
    ZINC,
    aisle,
    bays,
    walls,
    step,
    course,
    balusters,
    basilica,
    slit,
    apse,
)


def pointed(g, f, c, b, h, r, n):
    # A sequence of progressively smaller voussoirs carried by jambs.
    panel_door(g, f, c, b, h, r * 0.82)
    mat = [LIME, STONE, SHADE, CHALK, WARM]
    traces = []
    for i in range(n):
        rad = r + 0.211 * i
        d = 0.19 + 0.194 * i
        trace = [f(c + rad * k / 10, h + 1.414 * rad * ogive(k / 10), d) for k in range(-10, 11)]
        traces.append([f(c - rad, b, d), *trace, f(c + rad, b, d)])
        g.strips(traces[-1], 0.21, mat[i % 5], MID, 0.16)
        for s in (-1, 1):
            x, z, _ = f(c + s * rad, b, d)
            column(g, x, z, b, h, 0.11, MID, 1, 7)
    for o, p in pairwise(traces):
        for (a, q), (d, t) in zip(pairwise(o), pairwise(p)):
            g.quad(a, q, t, d, WARM, MID)


def shoulder(g, f, b, y, top, r):
    g.tri(f(-r, y), f(r, y), f(0, top), CHALK)
    for s in (-1, 1):
        p = f(s * r, y, 0.1)
        q = f(0, top, 0.1)
        g.beam(p, q, 0.39, LIME, FAR)
        g.beam(f(s * r - 0.21 * s, y - 0.11, 0.28), f(0, top - 0.43, 0.28), 0.19, WARM, MID)
        x, z, _ = f(s * (r - 0.41), b, 0.26)
        g.box(x - 0.61, z - 0.51, x + 0.51, z + 0.51, b - 0.48, y + 0.32, STONE)
        pinnacle(g, x, z, y, 3.83, 0.41, reach=FAR)
    course(g, f, -r, r, y, 0.41, 0.69)


def buttresses(g, u, v, n, s, r, top, extension):
    for i in range(n + 1):
        x = u + (v - u) * i / n
        z = r * s
        g.box(x - 0.47, z - 0.67, x + 0.47, z + 0.67, 3.68, top, WARM)
        for t in (top - 4.9, top - 1.11, top - 0.1):
            g.box(x - 0.54, z - 0.74, x + 0.54, z + 0.74, t, t + 0.23, CHALK, MID, bottom=True)
        if extension > 0:
            pinnacle(g, x, z, top, extension, 0.29, reach=MID)


def nicolas(g, h):
    b = h["street"]

    # The rue Saint-Martin front recedes east towards the south tower.
    def f(u, y, d=0):
        return 2.19 + 0.124 * u - d, u, y

    g.solid([f(-16.94, b)[:2], (8.81, -16.94), (8.81, 14.88), f(14.88, b)[:2]], b - 1, 16.56, STONE)
    g.solid([f(-5.83, b)[:2], (8.66, -5.83), (8.66, 5.83), f(5.83, b)[:2]], b - 1, 26.24, STONE)
    shoulder(g, f, b, 26.13, h["portal"] - 1.08, 5.97)
    glass(g, f, 0, 15.77, 25.39, 7.31, 5)
    wheel(g, f, 0, 29.14, 1.39, 7)
    cross(g, 2.19, 0, h["portal"] - 1.24, 1.79)
    pointed(g, f, 0, b + 0.23, 11.44, 2.12, 6)
    for x in (-12.11, -7.76, 8.48):
        glass(g, f, x, b + 1.78, 15.68, 2.16, 2)
    for s in (-1, 1):
        g.tri(f(5.64 * s, 26.28), f(16.85 * s, 16.47), f(5.64 * s, 16.47), STONE)
        g.beam(f(5.64 * s, 26.28), f(16.82 * s, 16.47), 0.39, LIME, FAR)
        wheel(g, f, s * 8.46, 19, 1.09, 4)
        pinnacle(g, *f(15.7 * s, 16.28, 0.13)[:2], 16.2, 3.05, 0.34)
    # Rectangular south bell tower with two stages of paired louvres.
    x, z, t = 8.42, 10.81, h["tower"]
    g.box(x - 3.54, z - 3.76, x + 3.54, z + 3.76, b - 2, t - 0.77, CHALK, cap=ZINC)
    for face in walls(x, z, 3.54, 3.76):
        for u in (-1.24, 1.24):
            for y, top in [(21.42, 29.27), (31.24, 39.16)]:
                slit(g, face, u, y, top, 0.96, FAR)
        for y in (18.71, 20.91, 30.12, 39.64, 40.34):
            course(g, face, -3.74, 3.74, y, 0.36, 0.36)
        for s in (-1, 1):
            g.beam(face(s * 3.23, b, 0.36), face(s * 3.23, t, 0.36), 0.79, WARM, FAR)
        balusters(g, face, -3.15, 3.15, t - 0.83, 0.91)
        slit(g, face, 0, b + 4.19, 17.19, 0.67)
    for u in (-1, 1):
        for v in (-1, 1):
            g.post((x + 3.59 * u, z + 3.73 * v), 0.67, t - 3, t + 0.95, STONE, FAR, 8)
    basilica(g, 2.98, 69.77, 5.51, b, 27.56, h["ridge"], 11, 24.49, gothic=True, window=0.94)
    for s, r in [(-1, 16.98), (1, 18.43)]:
        start = 4.17 if s < 0 else 12.21
        aisle(g, s, start, 69.84, 5.48, r, b, 20.25, 25.48, 10, gothic=True, r=1.96, low=11.42)
        buttresses(g, start, 69.84, 10, s, r, 20.97, 1.52)
    for a, t, z in ((7.67, 12.13, 22.26), (16.01, 20.18, 21.64), (27.92, 33.66, 23.79)):
        g.box(a, 14.56, t, z, b - 0.82, 18.64, WARM, cap=LEAD)
        glass(g, side(z), (a + t) / 2, 11.17, 17.52, 2.54, 2)
    apse(g, 69.73, 0, 17.11, b - 2, 20.13, h["apsidal"], 11, gothic=True, height=9.11, outer=0.87)
    apse(g, 69.73, 0, 5.55, 20, 27.43, h["ridge"], 5, gothic=True, height=3.63)
    apse(g, 86.49, 0, 6.32, b - 2, 18.86, h["chapel"], 5, height=7.21)


def open_spire(g, x, z, b, top):
    lathe(g, x, z, [(b - 0.24, 3.12), (b + 0.51, 3.27), (b + 0.79, 2.82)], LEAD, FAR, 8, True)
    # Individual posts, an open bell cage and the finials around its base.
    for j in range(8):
        a = j * pi / 4

        def p(radius, y):
            return x + radius * cos(a), z + radius * sin(a), y

        pinnacle(g, *p(2.84, b)[:2], b + 0.73, 6.26, 0.33, SHUTTER, reach=MID)
        g.beam(p(2.41, b + 0.42), p(1.46, b + 6.33), 0.24, DARK, FAR)
        g.beam(p(2.41, b + 1.33), p(1.28, b + 3.06), 0.16, SHUTTER, MID)
        g.beam(p(1.46, b + 6.28), p(0.08, top - 1.21), 0.136, DARK, FAR)
        for i in range(1, 9):
            y = (top - 1.15 - b - 6.12) * i / 10 + b + 6.12
            g.beam(p(1.62 - 0.146 * i, y), p(1.83 - 0.146 * i, y + 0.34), 0.111, SHUTTER, CLOSE)
    lathe(g, x, z, [(b + 5.88, 1.67), (b + 6.24, 1.51), (top - 1.02, 0.089)], SHUTTER, FAR, 8, True)
    cross(g, x, z, top - 1.09, 1.42)


def laurent(g, h):
    b = h["street"] + 1.05
    step(g, -1.47, 2.49, 0.22, 6.99, b - 1.11, b, 6)
    # The old roof breaks just behind the taller neo-Gothic entrance.
    basilica(g, 3.95, 19.04, 5.32, b, 34.19, h["ridge"], 3, 26.1, gothic=True, window=1.85)
    basilica(g, 18.95, 55.23, 4.51, b, 28.22, h["east"], 7, 24.55, gothic=True, window=1.13)
    for s, r in ((-1, 15.19), (1, 16.3)):
        for a, t, n in [(4.78, 32.97, 5), (42.16, 55.23, 2)]:
            aisle(g, s, a, t, 4.49, r, b - 1.64, 24.88, 26.59, n, gothic=True, r=1.77, low=16.78)
            buttresses(g, a, t, n, s, r, 25.29, 3.21)
        face = side(s * r)
        glass(g, face, 37.57, 18.13, 27.35, 6.43, 4)
        g.tri(face(32.94, 28.02), face(42.18, 28.02), face(37.56, 34.61), WARM)
    g.box(32.97, -15.19, 42.15, 16.3, b - 3.72, 28.13, STONE)
    roof(g, False, -15.36, 16.45, 4.62, 28.13, h["transept"], 37.56)
    g.box(2.63, -6.14, 6.46, 6.14, b - 2.42, 33.71, CHALK)
    g.box(4.41, -15.19, 6.53, 16.31, b - 2.42, 24.4, WARM)
    f = west(2.63)
    shoulder(g, f, b, 33.69, h["portal"], 6.17)
    wheel(g, f, 0, 36.03, 1.08, 10)
    glass(g, f, 0, 23.69, 33.18, 8.89, 6)
    pointed(g, f, 0, b + 0.17, 18.1, 2.24, 8)
    for s in (-1, 1):
        f1 = west(4.41)
        glass(g, f1, 9.17 * s, b + 1.27, 23.71, 2.82, 2)
        pointed(g, f1, s * 13.04, b, 17.89, 1.37, 3)
        for u in (6.06, 11.49, 15.03):
            x = 2.14 if u < 8 else 4.2
            g.box(x - 0.75, u * s - 0.69, x + 1.86, u * s + 0.69, b - 1.79, 25.19, CHALK)
            pinnacle(g, x, u * s, 25.06, 5.61, 0.71, reach=FAR)
        pinnacle(g, 2.43, 5.54 * s, 33.53, 5.48, 0.46, reach=FAR)
        for j in range(5):
            pinnacle(g, 2.54, s * (0.94 + j * 0.94), 32.76, 0.94, 0.18)
    course(g, f, -6.72, 6.72, 23.83, 0.86, 1.74)
    balusters(g, f, -6.13, 6.13, 24.18, 1.04)
    open_spire(g, 8.31, 0.38, h["ridge"] - 1.4, h["spire"])
    # Offset former bell tower and chapel on the garden elevation.
    x, z = 43.13, -6.34
    g.box(x - 3.16, z - 3.27, x + 3.16, z + 3.27, b - 4.27, 43.53, STONE)
    for face in walls(x, z, 3.16, 3.27):
        for a in (-1.06, 1.06):
            slit(g, face, a, 33.87, 40.46, 0.86, FAR)
        for y in (32.27, 41.08, 43.32):
            course(g, face, -3.42, 3.42, y, 0.37, 0.45)
        dial(g, face, 1.16, 41.72)
    lathe(g, x, z, [(43.51, 4.39), (46.07, 1.14), (47.53, 0.84)], SLATE, FAR, 8, True)
    lathe(
        g,
        x,
        z,
        [(46.18, 0.92), (48.13, 0.91), (48.48, 1.13), (h["tower"], 0.029)],
        LEAD,
        FAR,
        8,
        True,
    )
    apse(g, 55.1, 0, 9.91, b - 3.52, 23.76, 28.22, 7, gothic=True, height=8.35, outer=0.69)
    apse(g, 55.16, 0, 4.5, 23.62, 28.16, 34.39, 5, gothic=True, height=3.83)
    lathe(
        g,
        65.44,
        0,
        [(b - 3.42, 5.81), (24.13, 5.81), (24.36, 6.13), (h["chapel"], 0.21)],
        STONE,
        FAR,
        16,
        True,
    )
    drum(g, 65.44, 0, 6.15, 24.36, 5.22, SLATE, 8)
    g.box(34.79, 15.94, 60.31, 20.93, b - 3.4, 22.38, CHALK, cap=ZINC)
    bays(g, side(20.93), 35.03, 60.11, 5, 16.29, 21.47, 1.19)
