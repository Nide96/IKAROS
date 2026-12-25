"""Saint-Étienne-du-Mont. Two separate towers on the Sainte-Geneviève hill."""

from math import cos, sin, pi
from itertools import pairwise
import numpy as np
from paris_auxerrois import glass, wheel
from paris_clochers import hipped, vent
from paris_eglises import roof, cross, effigy, PALE, BED, trim
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, SHADE, LIME, plane
from paris_eustache import arc, arch
from paris_industrial import lathe
from paris_ordres import (
    SLATE,
    LEAD,
    SHUTTER,
    TRIMSTONE,
    west,
    side,
    column,
    tympanum,
    drum,
    engaged,
    panel_door,
)

PATINA = (43, (64, 74, 78))
OCHRE = (21, (190, 166, 135))


def pinnacle(g, x, z, b, h):
    g.post((x, z), 0.38, b - 0.26, b + 0.61, STONE, FAR, 6)
    lathe(g, x, z, [(b + 0.62, 0.44), (b + 0.81, 0.26), (b + h, 0.024)], LIME, FAR, 6, True)
    g.post((x, z), 0.103, b + h - 0.31, b + h + 0.31, TRIMSTONE, MID, 6)


def portal(g, h):
    b = h["street"]
    peak = h["pediment"]
    for i in range(7):
        g.box(-2.01 + 0.348 * i, -14.89, 6.91, 14.89, b - 1.42, b + 0.158 * (i + 1), BED)
    floor = b + 1.106
    g.box(1.37, -6.49, 8.33, 6.51, b - 1.93, 53.35, PALE)
    g.box(2.66, -6.39, 7.44, 6.46, 53.04, 55.91, STONE)
    f = west(1.37)
    # Deep carved central portal and the twin niches.
    for sign in (-1, 1):
        for v in (2.96, 5.08):
            u = v * sign
            column(g, 0.58, u, floor, 40.44, 0.43, FAR, 2)
            g.box(0.05, u - 0.61, 1.53, u + 0.61, 40.42, 41.19, LIME)
        arch(g, f, 4.1 * sign, 31.89, 35.53, 0.61, SHADE, divisions=1, tracery=False)
        effigy(g, f, 4.1 * sign, 32.13, 3.54)
        for u in (4.11, 5.94):
            column(g, 0.88, sign * u, 41.92, 52.46, 0.39, FAR, 2)
        arch(g, f, 5.03 * sign, 45.46, 49.17, 0.73, SHADE, divisions=1, tracery=False)
        effigy(g, f, 5.03 * sign, 45.56, 3.96)
    panel_door(g, f, 0, floor, 36.73, 2.01)
    for r in (2.24, 2.56):
        arc(g, f, 0, 36.76, r, 0.21, 0.33 + (r - 2.24), LIME, MID, n=22)
    for y in (40.4, 41, 41.63, 52.32, 53.05):
        trim(g, -0.16, 4.51, 6.87, y)
    tympanum(g, west(0.56), 41.52, 6.95, 3.68, 1.19)
    for i in range(-4, 5):
        effigy(g, west(-0.62), i * 1.14, 41.61, 3.01 - abs(i) * 0.56)
    # The round middle pediment stands in front of the steep upper gable.
    for a, c in pairwise(np.linspace(-6.49, 6.49, 27)):

        def upper(v):
            return 53.12 + 3.46 * (1 - (v / 6.49) ** 2)

        g.quad(
            f(a, 52.95, 1.16), f(c, 52.95, 1.16), f(c, upper(c), 1.16), f(a, upper(a), 1.16), STONE
        )
        g.quad(
            f(a, upper(a), 1.16),
            f(c, upper(c), 1.16),
            f(c, upper(c), -1.46),
            f(a, upper(a), -1.46),
            LEAD,
        )
        g.beam(f(a, upper(a), 1.24), f(c, upper(c), 1.24), 0.46, LIME, FAR)
    for i in range(-4, 5):
        effigy(g, west(0.21), 1.21 * i, 53.13, 2.97 - abs(i) * 0.37)
    wheel(g, f, 0, 48.31, 3.41, 12)
    high = west(2.56)
    tympanum(g, high, 55.66, 6.91, peak - 55.66, 0.47)
    wheel(g, west(1.99), 0, 59.15, 1.71, 8)
    cross(g, 2.17, 0, peak - 0.27, 2.19)
    for s in (-1, 1):
        lo, hi = sorted([6.21 * s, 15.92 * s])
        x = 0.39 if s > 0 else 6.43
        g.box(x, lo, 9.89, hi, b - 1.43, 46.24, WARM, cap=LEAD)
        g.box(x + 0.26, lo, 9.89, hi, 45.73, 49.78, STONE, cap=LEAD)
        f = west(x)
        panel_door(g, f, 8.18 * s, floor, 35.27, 1.14)
        arch(g, f, 8.18 * s, 35.62, 36.18, 1.56, STONE, divisions=1, tracery=False, rise=0.64)
        glass(g, f, s * 13.26, 32.91, 37.31, 1.32, 1)
        for u in (6.59, 10.38, 15.44):
            engaged(g, f, s * u, floor, 49.41, 0.63)
            pinnacle(g, x - 0.32, s * u, 49.71, 2.51)
        for y in (38.38, 39.12, 49.38):
            g.beam(f(lo, y, 0.27), f(hi, y, 0.27), 0.82, LIME, FAR, 0.39, True)
        for u in (11.93, 14.24):
            glass(g, f, u * s, 39.3, 48.01, 1.75, 2)
        wheel(g, f, s * 8.46, 47.51, 0.91, 6)
        g.beam(f(s * 6.38, 52.07, 0.39), f(s * 15.69, 49.61, 0.39), 0.37, LIME, FAR)
        g.tri(f(s * 6.38, 52.07), f(s * 15.69, 49.61), f(s * 6.38, 49.41), WARM)
        effigy(g, f, s * 10.24, 51.25, 2.74)
        effigy(g, f, 15.43 * s, 49.87, 2.16)


def belfry(g, h):
    x, z = 12.34, -6.39
    r = 3.12
    top = h["tower"]
    g.box(x - r, z - r, x + r, z + r, 28, 69.91, PALE, cap=LEAD)
    for i in range(4):
        t = i * pi / 2

        def f(u, y, d=0):
            return x + (r + d) * cos(t) - u * sin(t), z + (r + d) * sin(t) + u * cos(t), y

        for y in (52.91, 57.66, 62.88, 68.54, 69.44):
            g.beam(f(-3.54, y, 0.14), f(3.54, y, 0.14), 0.71, LIME, FAR, 0.33)
        for v in (-2.72, 2.72):
            engaged(g, f, v, 53.01, 69.28, 0.6)
            a, b, _ = f(v, 69.02, 0.37)
            pinnacle(g, a, b, 69.36, 2.42)
        for v in (-1.02, 1.02):
            glass(g, f, v, 63.26, 67.59, 1.31, 1, SHUTTER)
        for u in np.linspace(-2.8, 2.8, 10):
            g.beam(f(u, 69.5, 0.27), f(u, 70.54, 0.27), 0.16, STONE, MID)
        g.beam(f(-3.42, 70.53, 0.28), f(3.42, 70.53, 0.28), 0.23, LIME, FAR)
        wheel(g, f, 0, 60.09, 1.31, 8)
    x0, z0 = x - 3.23, z - 2.29
    lathe(
        g,
        x0,
        z0,
        [(47.65, 1.03), (69.07, 1.03), (69.34, 1.21), (69.66, 1.12)],
        STONE,
        FAR,
        12,
        True,
    )
    lathe(g, x0, z0, [(69.56, 1.24), (72.68, 0.04)], SLATE, FAR, 12, True)
    for y in [55.78, 60.88, 66.11]:
        vent(g, west(x0 - 1.01), z0, y, 0.31, 1.4)
    for y, r in [(70.01, 2.86), (70.71, 2.74), (77.16, 2.65), (77.71, 2.76)]:
        lathe(g, x, z, [(y - 0.18, r - 0.38), (y, r), (y + 0.21, r)], LEAD, FAR, 16, True)
    for j in range(8):
        t = (j + 0.5) * pi / 4
        a, b = x + 2.17 * cos(t), z + 2.17 * sin(t)
        column(g, a, b, 70.62, 77.13, 0.207, FAR, 0, 8)
        g.beam((a, b, 75.61), (a, b, 77.31), 0.48, PATINA, MID)
    lathe(
        g, x, z, [(72.71, 1.02), (73.23, 0.62), (74.61, 0.55), (75.14, 0.28)], PATINA, MID, 12, True
    )
    drum(g, x, z, 2.61, 77.72, 2.68, LEAD, 12, True)
    lathe(g, x, z, [(80.3, 0.51), (81.17, 0.32), (81.43, 0.57), (82.71, 0.19)], PALE, FAR, 8, True)
    cross(g, x, z, 82.64, top - 82.64)


def clovis(g, h):
    """The abbey stair turret and the openwork parapet next to the school."""
    x, z = 34.13, 41.28
    r = 4.26
    cap = h["clovis"] - 2.63
    g.box(x - r, z - r, x + r, z + r, 27.19, cap, PALE, cap=LEAD)
    for i in range(4):
        t = i * pi / 2

        def face(w, y, d=0):
            return x + (r + d) * cos(t) - w * sin(t), z + (r + d) * sin(t) + w * cos(t), y

        for y in (46.26, 52.74, 60.89, 69.92, cap - 0.27):
            g.beam(face(-4.49, y, 0.18), face(4.49, y, 0.18), 0.69, LIME, FAR, 0.39, True)
        for w in (-1.23, 1.23):
            for low, high in ((53.4, 60.27), (61.49, 69.26)):
                glass(g, face, w, low, high, 1.83, 1, SHUTTER)
                for y in np.arange(low + 0.66, high - 1, 1.18):
                    g.beam(
                        face(w - 0.85, y, 0.23), face(w + 0.85, y, 0.23), 0.28, PATINA, MID, 0.16
                    )
        p, q, _ = face(-4.02, 0, 0.026)
        engaged(g, face, -4.02, 43.32, cap - 0.23, 0.84)
        if i != 0:
            pinnacle(g, p, q, cap - 0.23, 2.52)
        for j in np.linspace(-3.92, 3.92, 10):
            g.beam(face(j, cap - 0.14), face(j, cap + 1.24), 0.135, LIME, MID)
            arc(g, face, j + 0.435, cap + 0.36, 0.346, 0.081, 0.094, LIME, CLOSE, n=7, rise=0.69)
        g.beam(face(-4.24, cap + 1.27), face(4.24, cap + 1.27), 0.31, LIME, FAR, 0.21)
    # Cylindrical staircase on the north-east corner. Narrow staggered slits.
    x, z = 38.67, 38.03
    lathe(
        g,
        x,
        z,
        [(39.76, 1.61), (h["clovis"] - 0.36, 1.57), (h["clovis"], 1.73)],
        PALE,
        FAR,
        20,
        True,
    )
    for i in range(6):
        b = 43.13 + i * 5.45
        lathe(g, x, z, [(b, 1.58), (b + 0.09, 1.76), (b + 0.31, 1.67)], LIME, FAR, 20)
        t = -1.52 + i * 0.76
        vent(
            g,
            lambda u, y, d=0: (
                x + (1.59 + d) * cos(t) - u * sin(t),
                z + (1.59 + d) * sin(t) + u * cos(t),
                y,
            ),
            0,
            b + 1.68,
            0.22,
            0.93,
        )


def etienne(g, h):
    b = h["street"] - 2.76
    eave = 54.27
    g.box(3.21, -6.47, 55.98, 6.45, b, eave, STONE)
    # The long roof steps down slightly on the east side of the crossing.
    for sign in (-1, 1):
        for (u, y), (v, t) in pairwise(
            [
                (3.13, h["pediment"] - 1.42),
                (6.37, h["ridge"] + 0.23),
                (26.87, h["ridge"] - 0.17),
                (34.31, h["apse"] + 1.12),
                (56.0, h["apse"]),
            ]
        ):
            g.quad((u, sign * 6.67, eave), (v, sign * 6.67, eave), (v, 0, t), (u, 0, y), SLATE)
            if sign > 0:
                g.beam((u, 0, y), (v, 0, t), 0.27, LEAD, FAR)
        z = -17.66 if sign < 0 else 17.45
        f = side(z)
        high = side(-6.47 if sign < 0 else 6.45)
        for start, end, n in [
            (8.92 if sign < 0 else 1.66, 26.99, 4 if sign < 0 else 5),
            (36.43, 54.16, 4),
        ]:
            lo, hi = sorted((z, 6.24 * sign))
            g.box(start, lo, end, hi, b, 43.47, PALE)
            step = (end - start) / n
            for j in range(n):
                u = start + step * j
                x = u + 0.5 * step
                glass(g, f, x, 32.62, 42.45, 3.13, 2)
                glass(g, high, x, h["aisle"] - 0.28, 53.79, 2.93, 2)
                for dx in (0, step):
                    d = u + dx
                    if j == 0 or dx == step:
                        g.tri(
                            (d, z, 43.47),
                            (d, 6.24 * sign, 43.47),
                            (d, 6.24 * sign, h["aisle"]),
                            STONE,
                        )
                g.quad(
                    (u, z, 43.47),
                    (u + step, z, 43.47),
                    (u + step, 6.24 * sign, h["aisle"]),
                    (u, 6.24 * sign, h["aisle"]),
                    LEAD,
                )
                g.beam(f(u, b, 0.29), f(u, 45.41, 0.32), 0.76, LIME, FAR)
                chain = [
                    (u, z * (1 - t) + sign * 6.33 * t, 44.88 + t * 8.01 + sin(pi * t) * 1.84)
                    for t in np.linspace(0, 1, 8)
                ]
                g.strips(chain, 0.52, PALE, FAR, 0.78)
                g.beam((u, z, 46.01), (u, 6.31 * sign, 54.22), 0.51, STONE, FAR, 0.45)
                pinnacle(g, u, z, 45.37, 2.73)
            g.beam(f(start, 43.47), f(end, 43.47), 0.51, LIME, FAR)
    g.box(26.77, -17.91, 36.78, 17.97, b, 54.17, PALE)
    roof(g, False, -18.04, 18.07, 5.17, 54.16, h["transept"], 31.77)
    for z in (-17.91, 17.97):
        f = side(z)
        for x in (29.59, 33.89):
            glass(g, f, x, 32.77, 42.07, 3.39, 3)
            glass(g, f, x, 43.23, 53.76, 3.34, 3)
        f0 = lambda u, y, d=0: f(u + 31.77, y, d)
        tympanum(g, f0, 54.18, 5.12, h["transept"] - 54.16, 0.52)
        wheel(g, lambda u, y, d=0: f(u + 31.77, y, d + 0.56), 0, 56.31, 1.22, 5)
        for x in (26.87, 31.76, 36.61):
            engaged(g, f, x, 29.52, 54.18, 0.59)
            if x != 31.76:
                pinnacle(g, x, z, 54.12, 3.18)
    for a, c in pairwise(np.linspace(-pi / 2, pi / 2, 10)):
        for r, low, high, peak in [(16.68, b, 43.45, h["aisle"]), (6.46, 43.31, eave, h["apse"])]:
            p, q = [(54.11 + r * cos(t), r * sin(t)) for t in (a, c)]
            f, w = plane(q, p)
            g.wall(p, q, low, high, PALE)
            g.tri((*p, high), (*q, high), (54.11, 0, peak), LEAD if r > 7 else SLATE)
            glass(g, f, w / 2, 32.84 if low < 30 else 49.45, high - 0.48, w * 0.67, 2)
            g.beam((*p, high), (*q, high), 0.29, LIME, FAR)
            if low < 30:
                g.beam((*p, low), (*p, high + 0.58), 0.68, STONE, FAR)
    g.box(65.81, -4.83, 74.18, 5.91, b, 44.31, WARM)
    hipped(g, 65.47, 74.38, 0.49, 5.71, 44.29, h["chapel"], 4.09, SLATE)
    for z in (-2.72, 0.59, 3.91):
        glass(g, lambda u, y, d=0: (74.18 + d, u, y), z, 34.41, 43.42, 2.19, 2)
    portal(g, h)
    belfry(g, h)
    clovis(g, h)
