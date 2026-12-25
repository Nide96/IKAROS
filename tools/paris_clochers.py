"""Masonry of the medieval stair tower and the Romanesque abbey tower."""

from math import cos, sin, pi
from itertools import pairwise
import numpy as np
from paris_auxerrois import glass
from paris_eustache import arc, arch
from paris_eglises import cross, roof, BED, DARK
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, SHADE, LIME, plane
from paris_ordres import (
    LEAD,
    SLATE,
    TRIMSTONE,
    STAINED,
    RIB,
    west,
    side,
    column,
    tympanum,
    vault,
    panel_door,
    engaged,
)
from paris_industrial import lathe

BRICK = (21, (178, 113, 78))
OCHRE = (4, (174, 105, 66))
PATINA = (43, (77, 92, 98))
CHALK = (21, (222, 215, 196))


def vent(g, f, u, b, w, h, mat=DARK):
    g.quad(
        f(u - w * 0.5, b, 0.053),
        f(u + w * 0.5, b, 0.053),
        f(u + w * 0.5, b + h, 0.053),
        f(u - w * 0.5, b + h, 0.053),
        mat,
    )
    for y in [b - 0.06, b + h + 0.06]:
        g.beam(f(u - w * 0.61, y, 0.12), f(u + w * 0.61, y, 0.12), 0.23, LIME, MID, 0.14)
    for s in (-1, 1):
        g.beam(f(u + s * 0.55 * w, b, 0.1), f(u + s * 0.55 * w, b + h, 0.1), 0.116, STONE, MID)


def hipped(g, start, end, center, extent, base, crest, hip, mat):
    """Hipped roof above a rectangular wall."""
    a = (start + hip, center, crest)
    b = (end - hip, center, crest)
    for sign in (-1, 1):
        g.quad(
            (start, center + sign * extent, base), (end, center + sign * extent, base), b, a, mat
        )
    for x, p in [(start, a), (end, b)]:
        g.tri((x, center - extent, base), (x, center + extent, base), p, mat)
        for side in (-1, 1):
            g.beam((x, center + side * extent, base), p, 0.128, mat, FAR)
    g.beam(a, b, 0.16, mat, FAR)


def bourgogne(g, h):
    """South gable towards rue Étienne-Marcel, west side against the school."""
    base = h["street"] - 1.42
    g.box(-5.3, -2.61, 5.63, 2.83, base, 29.03, CHALK)
    g.box(-5.41, -2.68, 5.7, 2.91, base, 10.43, BED)
    for y in (10.13, 13.13, 15.01, 21.13, 22.37, 27.83, 28.28):
        size = 0.23 if y in (10.13, 15.01, 21.13, 27.83) else 0.14
        g.box(
            -5.38 - size,
            -2.65 - size,
            5.67 + size,
            2.91 + size,
            y - 0.17,
            y + 0.09,
            STONE,
            bottom=True,
        )
    f = west(-5.41)
    panel_door(g, f, 0.02, 6.53, 8.43, 1.05)
    arch(g, west(-5.3), 0.12, 15.12, 19.12, 0.91, SHADE, divisions=1, tracery=False)
    arch(g, west(-5.34), 0.12, 15.37, 18.79, 0.65, DARK, divisions=1, tracery=False)
    vent(g, west(-5.3), -0.12, 22.94, 0.63, 1.26)
    for v in (-0.62, 1.43):
        vent(g, west(-5.3), v, 26.35, 0.24, 0.89)
    # Deep corbels and projecting brick parapet over the crown walk.
    eaves = h["side"] - 0.72
    g.box(-6.07, -3.26, 6.31, 3.54, 28.96, eaves, BRICK, cap=LEAD, bottom=True)
    corners = [(-5.3, -2.61), (5.63, -2.61), (5.63, 2.83), (-5.3, 2.83), (-5.3, -2.61)]
    for i, (a, b) in enumerate(pairwise(corners)):
        f, width = plane(b, a)
        count = 9 if i % 2 == 0 else 5
        for u in np.linspace(0.11, width - 0.11, count):
            for y, depth in [(27.78, 0.29), (28.09, 0.49), (28.41, 0.7), (28.72, 0.84)]:
                g.beam(f(u, y - 0.04), f(u, y, depth), 0.45, WARM, FAR, 0.33, True)
        for y in (28.99, 29.37, eaves):
            g.beam(f(-0.85, y, 0.79), f(width + 0.85, y, 0.79), 0.39, LIME, FAR, 0.23, True)
        if i == 2:
            arch(g, f, 7.23, 7.48, 12.01, 1.2, DARK, divisions=1, tracery=False)
            arch(g, f, 3.71, 7.48, 12.01, 1.21, DARK, divisions=1, tracery=False)
            for x in (2.31, 5.52, 8.79):
                vent(g, f, x, 17.92, 0.47, 1.66)
                vent(g, f, x, 23.41, 0.74, 1.19)
                vent(g, f, x, 26.62, 0.24, 0.8)
        elif i == 1:
            for y in (17.46, 24.38):
                vent(g, f, width * 0.5, y, 0.87, 1.3)
    # The brick gables sit inside the coping. The ridge follows the
    # medieval stair rather than the principal direction of the school.
    roof(g, True, -5.75, 6.06, 3.18, eaves, h["ridge"], 0.15, OCHRE)
    for s, x in [(-1, -5.76), (1, 6.07)]:
        g.tri((x, -3.02, eaves - 0.03), (x, 3.32, eaves - 0.03), (x, 0.15, h["ridge"]), BRICK)
        for v, y in [(0, 0.77), (-0.98, 0.44), (0.98, 0.44)]:
            v += 0.15
            g.beam(
                (x + s * 0.08, v, eaves + y * 4),
                (x + s * 0.08, v, eaves + y * 4 + 0.29),
                0.23,
                DARK,
                CLOSE,
            )
        for v in [-3.02, 3.32]:
            g.beam(
                (x + s * 0.07, v, eaves), (x + s * 0.07, 0.15, h["ridge"] + 0.05), 0.19, LIME, FAR
            )
    for x in (-5.47, 5.91):
        g.post((x, 0.16), 0.071, h["ridge"], h["ridge"] + 0.97, PATINA, MID, 6)


def abbey_tower(g, h):
    base = h["street"]
    eave = h["return"]
    top = h["spire"]
    g.box(-5.12, -4.99, 5.66, 5.16, base - 1.22, eave, LIME)
    corners = [(-5.12, -4.99), (5.66, -4.99), (5.66, 5.16), (-5.12, 5.16), (-5.12, -4.99)]
    for i, (a, b) in enumerate(pairwise(corners)):
        f, w = plane(b, a)
        for off in (0.82, w - 0.82):
            g.beam(f(off, base, 0.51), f(off, 22, 0.48), 1.53, STONE, FAR)
            g.beam(f(off, 21.52, 0.40), f(off, 35.63, 0.37), 1.19, CHALK, FAR)
            g.beam(f(off, 35.25, 0.4), f(off, 36.16, 0.19), 1.35, WARM, FAR)
        for dx in [-1.46, 1.46]:
            u = w * 0.5 + dx
            for y0, y1, r in [(30.82, 33.02, 0.92), (36.62, 40.44, 1.19)]:
                arch(g, f, u, y0, y1, r, DARK, divisions=1, tracery=False)
                for y in np.arange(y0 + 0.24, y1, 0.34):
                    g.beam(f(u - r, y, 0.18), f(u + r, y, 0.18), 0.161, PATINA, MID, 0.23)
                g.beam(f(u, y0, 0.16), f(u, y1 + 0.77 * r, 0.16), 0.087, RIB, CLOSE)
            arc(g, f, u, 40.44, 1.41, 0.25, 0.38, LIME, MID, n=16)
        for u in (w * 0.5 - 3.52, w * 0.5 - 3, w * 0.5, w * 0.5 + 3, w * 0.5 + 3.52):
            x, z, _ = f(u, 0, 0.25)
            column(g, x, z, 36.31, 40.44, 0.22, MID, 1, 8)
        for yy in (35.96, 36.34, eave - 0.27):
            g.beam(f(-0.3, yy, 0.29), f(w + 0.3, yy, 0.29), 0.79, LIME, FAR, 0.37, True)
        for u in np.arange(0.16, w, 0.57):
            g.beam(f(u, eave - 0.68, 0.18), f(u, eave - 0.33, 0.39), 0.28, WARM, CLOSE)
    # Perforated panel and pale clock above the west entrance.
    f = west(-5.12)
    arch(g, f, 0, 17.82, 21.29, 1.19, CHALK, divisions=1, tracery=False)
    arch(g, f, 0, 24.01, 28.08, 1.24, CHALK, divisions=1, tracery=False)
    for low, count in [(18.43, 7), (24.27, 8)]:
        for i in range(count):
            for u in (-0.74, -0.26, 0.26, 0.74):
                y = low + 0.441 * i
                p = f(u, y, 0.099)
                for a, b in pairwise(np.linspace(0, 2 * pi, 7)):
                    g.tri(
                        p,
                        f(u + 0.13 * cos(a), y + 0.156 * sin(a), 0.099),
                        f(u + 0.13 * cos(b), y + 0.156 * sin(b), 0.099),
                        DARK,
                        CLOSE,
                    )
    arc(g, f, 0, 28.38, 0.93, 0.12, 0.17, WARM, MID, 28, True)
    for i in range(12):
        a = i * pi / 6
        g.beam(
            f(0.69 * cos(a), 28.38 + 0.69 * sin(a), 0.12),
            f(0.83 * cos(a), 28.38 + 0.83 * sin(a), 0.12),
            0.067,
            DARK,
            CLOSE,
        )
    for a, b in ((-0.37, 0.42), (0.76, -0.19)):
        g.beam(f(0, 28.38, 0.165), f(a, 28.38 + b, 0.165), 0.065, DARK, MID)
    for (x, z), (u, v) in pairwise(corners):
        g.tri((x, z, eave), (u, v, eave), (0, 0, top - 0.58), SLATE)
        g.beam((x, z, eave), (0, 0, top - 0.58), 0.14, LEAD, FAR)
        # Roof over the small corner turret at the foot of the spire.
        lathe(g, x * 0.89, z * 0.89, [(eave - 0.07, 0.77), (eave + 1.86, 0.09)], LEAD, FAR, 8, True)
    cross(g, 0, 0, top - 0.63, 2.73)


def abbey_house(g, h):
    """The western porch is recessed and the presbytery continues to the south."""
    b = h["street"]
    for s in (-1, 1):
        u, v = sorted([s * 2.35, s * 4.06])
        g.box(-10.93, u, -4.98, v, b - 0.89, 16.79, BED)
    f = west(-10.94)
    vault(g, f, 0, 13.32, 2.35, 2.16, 16.76, 1.24, n=17)
    for y in [15.92, 16.61]:
        g.beam(f(-4.14, y, 0.18), f(4.14, y, 0.18), 0.58, LIME, FAR, 0.32, True)
    g.box(-10.92, -4.17, -5.05, 4.17, 16.71, 16.94, STONE, bottom=True)
    roof(g, True, -10.98, -4.98, 4.13, 16.85, h["porch"])
    tympanum(g, f, 16.79, 4.27, h["porch"] - 16.87, 0.52)
    panel_door(g, west(-5.12), 0, b + 0.03, 13.13, 1.86)
    g.box(-10.74, 4.03, 7.97, 23.54, b - 1.45, 17.92, WARM)
    hipped(g, -10.93, 8.04, 13.89, 9.78, 17.91, 22.13, 5.2, SLATE)
    f = west(-10.74)
    for i, u in enumerate((5.72, 8.61, 11.44, 14.32, 17.18, 20.06, 22.45)):
        for y in (9.74, 13.61, 18.11):
            if y > 18:
                g.box(-10.75, u - 0.84, -8.33, u + 0.84, y - 0.37, y + 1.76, STONE, cap=LEAD)
            if i == 2 and y < 10:
                panel_door(g, f, u, b, 11.77, 0.68)
                continue
            vent(g, f, u, y, 1.17, 1.51 if y > 18 else 2.19)
            for v in (-0.18, 0.18):
                g.beam(
                    f(u + v, y, 0.12),
                    f(u + v, y + (1.51 if y > 18 else 2.19), 0.12),
                    0.065,
                    TRIMSTONE,
                    CLOSE,
                )
    g.box(-15.53, 19.42, 5.91, 23.89, b - 0.97, 18.48, STONE)
    hipped(g, -15.86, 6.17, 21.67, 2.49, 18.44, h["chapel"] - 3.54, 2.03, SLATE)
    arch(g, west(-15.53), 21.69, 12.41, 15.31, 0.93, SHADE, divisions=1, tracery=False)


def germain(g, h):
    """Romanesque nave, smaller crossing, radial Gothic choir and Lady Chapel."""
    b = h["street"] - 1.42
    g.box(3.55, -4.99, 70.21, 4.99, b, 28.73, CHALK)
    roof(g, True, 3.54, 69.94, 5.36, 28.71, h["ridge"])
    g.box(40.85, -15.88, 51.18, 16.15, b, 28.84, WARM)
    roof(g, False, -16.11, 16.37, 5.54, 28.76, h["transept"], 46.12)
    for sign in (-1, 1):
        for start, end, lim, n, y0 in (
            (-3.42, 40.93, 11.21, 7, 18.42),
            (51.12, 70.01, 15.71, 4, 19.86),
        ):
            z = sign * lim
            inner = 4.96 * sign
            g.box(start, min(inner, z), end, max(inner, z), b, y0, STONE)
            f = side(z)
            high = side(sign * 4.99)
            step = (end - start) / n
            for j in range(n):
                u = start + step * j
                x = u + 0.5 * step
                g.quad(
                    (u, inner, y0 + 3.46),
                    (u, z, y0),
                    (u + step, z, y0),
                    (u + step, inner, y0 + 3.46),
                    SLATE,
                )
                if start < 0:
                    arch(g, f, x, 11.3, 15.27, 1.42, STAINED, divisions=2)
                    if j > 0:
                        arch(g, high, x, 22.58, 26.26, 1.14, STAINED, divisions=1, tracery=False)
                else:
                    glass(g, f, x, 11.44, y0 - 0.83, 2.38, 2)
                    glass(g, high, x, 23.44, 28.03, 2.45, 2)
                    g.beam(f(u, y0 + 1.23), high(u, 26.36, 0.15), 0.53, LIME, FAR, 0.87)
                    g.beam(f(u, y0), f(u, y0 + 3.24), 0.83, LIME, FAR)
                g.beam(f(u, b, 0.14), f(u, y0 + 0.39, 0.34), 0.6, STONE, FAR)
                g.beam(f(u, y0), high(u, y0 + 3.68), 0.28, RIB, MID)
            g.beam(f(start, y0), f(end, y0), 0.51, LIME, FAR, 0.31)
            g.beam(high(start, 28.34), high(end, 28.34), 0.48, LIME, FAR, 0.36)
            for x in (start, end):
                g.tri((x, inner, y0), (x, inner, y0 + 3.46), (x, z, y0), WARM)
        f = side(-15.88 if sign < 0 else 16.15)
        glass(g, f, 46.13, 15.04, 27.43, 6.6, 4)
        for u in (41.51, 50.57):
            engaged(g, f, u, 9.12, 28.37, 0.94)
        for y in (14.69, 28.39):
            g.beam(f(40.62, y), f(51.34, y), 0.51, LIME, FAR)
    # Radial buttresses permit passes between the choir and the garden.
    for a, c in pairwise(np.linspace(-pi / 2, pi / 2, 10)):

        def pt(t, r):
            return 70.0 + r * cos(t), r * sin(t)

        for r, y0, y1, top in [(15.69, b, 19.86, 23.24), (5.23, 19.86, 28.71, h["apse"])]:
            p, q = pt(a, r), pt(c, r)
            f, w = plane(q, p)
            g.wall(p, q, y0, y1, CHALK)
            g.tri((*p, y1), (*q, y1), (70.0, 0, top), SLATE)
            g.beam((*p, y1), (*q, y1), 0.31, LIME, FAR)
            glass(g, f, w / 2, 11.4 if r > 6 else 22.44, y1 - 0.91, min(w * 0.67, 2.5), 2)
        g.beam((*pt(a, 15.67), b), (*pt(a, 15.67), 21.69), 0.66, LIME, FAR)
        g.beam((*pt(a, 15.67), 21.42), (*pt(a, 5.2), 27.31), 0.48, STONE, FAR, 0.76)
    g.box(80.68, -4.32, 92.61, 4.96, b, 19.12, STONE)
    hipped(g, 80.43, 92.84, 0.32, 4.77, 19.09, 24.57, 2.06, SLATE)
    for u in (-2.47, 0.31, 3.11):
        glass(g, lambda z, y, d=0: (92.61 + d, z, y), u, 11.4, 18.52, 1.86, 2)
    cross(g, 46.11, 0, h["transept"], 1.63)
    abbey_tower(g, h)
    abbey_house(g, h)
