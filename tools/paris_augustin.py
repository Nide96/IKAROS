"""Galerie des apôtres, rose et tambour de Saint-Augustin.

The façade plane and the drum facets follow the resident mesh. IGN points
constrain the apex of the front cross. The carvings are interpretations.
"""

from math import cos, sin, tau, pi
from paris_halles_mesh import FAR, MID, CLOSE, LIME, STONE, WARM, SHADE, circle, sides
from paris_industrial import lathe
from paris_ordres import STAINED, side, column, SHUTTER
from paris_paroisses import course
from paris_eustache import arc
from paris_quais import band
from paris_statues import robed

GILT = (43, (216, 171, 82))
HONEY = (0, (205, 157, 73))
BLONDE = (21, (233, 219, 187))


def rose(g, f):
    u, y = 0.03, 31.76

    # The window in the installed, simplified nave is slightly elliptical.
    def w(x, h, d=0):
        return f(u + 1.079 * x, y + 0.982 * h, d)

    for a, c in sides(circle((0, 0), 4.03, 64)):
        g.tri(
            w(0, 0, 0.151),
            w(*a, 0.151),
            w(*c, 0.151),
            STAINED,
            FAR,
            [(4, 4), (4 + a[0], 4 + a[1]), (4 + c[0], 4 + c[1])],
        )
    for r, l, d, mat in [
        (0.29, 0.12, 0.377, GILT),
        (0.88, 0.16, 0.339, GILT),
        (1.96, 0.144, 0.352, HONEY),
        (3.74, 0.19, 0.3, GILT),
        (3.96, 0.24, 0.31, LIME),
        (4.25, 0.14, 0.471, WARM),
        (4.41, 0.2, 0.506, BLONDE),
    ]:
        arc(g, w, 0, 0, r, l, d, mat, FAR, 64, True)
    for i in range(24):
        a = tau * i / 24
        c, s = cos(a), sin(a)

        def p(r, d):
            return w(r * c, r * s, d)

        g.beam(
            p(0.965 if i % 2 else 0.34, 0.27),
            p(3.9, 0.27),
            0.083 if i % 2 else 0.117,
            GILT,
            MID,
            0.103,
        )
        for r, v, k in [(3.27, 0.352, 24), (1.57, 0.304, 24), (0.611, 0.179, 12)]:
            if k == 12 and i % 2:
                continue
            t = a + pi / k
            arc(
                g,
                w,
                r * cos(t),
                r * sin(t),
                v - 0.038,
                0.072,
                0.326 if k == 24 else 0.292,
                HONEY,
                MID,
                12,
                True,
            )
        g.beam(p(4.21, 0.342), p(4.46, 0.356), 0.111, BLONDE, CLOSE, 0.174)
    # Continuous arch above the rosace with paired shafts at its springing.
    for r, dr, d, mat in [
        (5.44, 0.22, 0.38, WARM),
        (5.73, 0.19, 0.63, LIME),
        (5.97, 0.29, 0.45, STONE),
        (6.34, 0.27, 0.68, BLONDE),
    ]:
        arc(g, f, u, 30.77, r, dr, d, mat, FAR, 40)
    for s in (-1, 1):
        for r in (5.64, 6.37):
            column(g, u + s * r, 38.85, 23.41, 30.77, 0.265, FAR, n=8)
    for j in range(30):
        a = pi * (j + 0.5) / 30
        g.beam(
            f(u + 5.95 * cos(a), 30.77 + 5.95 * sin(a), 0.487),
            f(u + 6.32 * cos(a), 30.77 + 6.32 * sin(a), 0.506),
            0.178,
            LIME,
            CLOSE,
            0.127,
        )


def augustin(g, h):
    f = side(38.51)
    rose(g, f)
    # Enclose the earlier empty, wider subdivisions in a single carved backing.
    g.box(-7.19, 38.39, 7.23, 38.98, 19.29, 22.72, WARM, FAR)
    for i in range(13):
        x = 0.03 + (i - 6) * 1.084
        band(g, f, x - 0.468, x + 0.468, 19.52, 22.07, SHADE, 0.512, MID)
        arc(g, f, x, 21.98, 0.423, 0.113, 0.725, LIME, MID, n=10, rise=0.36)
        if i != 12:
            column(g, x + 0.542, 39.12, 19.42, 22.0, 0.102, MID, n=6)
        g.box(x - 0.399, 38.93, x + 0.399, 39.35, 19.38, 19.595, LIME, MID)
        robed(
            g,
            (x, 39.137, 19.539),
            2.441 if i == 6 else 2.26 + (0.07 * (i % 3)),
            lean=1 if i < 6 or i == 12 else -1,
            depth=0.68,
            reach=CLOSE,
        )
        if i == 6:
            arc(g, f, x, 21.73, 0.308, 0.064, 0.677, GILT, CLOSE, 16, True)
    for h0 in (19.16, 22.76, 23.27, 39.79):
        course(g, f, -7.26, 7.3, h0, 0.285, 0.838, LIME)
    for i in range(26):
        x = -6.77 + i * 0.545
        g.beam(f(x, 22.88, 0.51), f(x, 23.23, 0.778), 0.195, WARM, MID, 0.28)
    for x in (-4.571, 0.03, 4.632):
        for rad, mat, d in [(1.667, STONE, 0.22), (1.89, LIME, 0.39), (2.108, WARM, 0.174)]:
            arc(g, f, x, 16.56, rad, 0.171, d, mat, FAR, 20)
        for s in (-1, 1):
            column(g, x + s * 1.873, 38.613, 7.731, 16.58, 0.221, FAR, n=10)
        # Gilded fanlights sit in the portals, recessed behind the stone.
        door = side(37.39)
        band(g, door, x - 1.534, x + 1.534, 7.84, 14.22, SHUTTER, 0.11, FAR)
        for i in range(6):
            u = x + (i - 2.5) * 0.49
            band(g, door, u - 0.195, u + 0.195, 8.36, 13.83, (0, (81, 66, 54)), 0.167, MID)
        g.beam(door(x - 1.59, 14.25, 0.19), door(x + 1.59, 14.25, 0.19), 0.161, HONEY, MID)
        for i in range(11):
            a = pi * i / 10
            g.beam(
                door(x, 14.28, 0.133),
                door(x + 1.56 * cos(a), 14.28 + 3.45 * sin(a), 0.133),
                0.06,
                HONEY,
                CLOSE,
            )
    for s in (-1, 1):
        for j in range(14):
            x = s * (0.25 + 0.504 * j)
            y = 44.45 - abs(x) * 0.655
            g.beam(f(x, y - 0.39, 0.18), f(x, y + 0.053, 0.26), 0.201, LIME, MID, 0.459)
        g.beam(f(0.03, 44.68, 0.176), f(s * 7.52, 39.84, 0.176), 0.416, BLONDE, FAR, 0.763)
    g.box(-0.61, 37.31, 0.69, 38.91, 43.95, 45.21, STONE, FAR)
    g.box(-0.133, 37.81, 0.195, 38.21, 45.16, h["rose"], LIME, FAR)
    g.box(-0.884, 37.862, 0.958, 38.16, h["rose"] - 1.13, h["rose"] - 0.798, BLONDE, FAR)
    # Sixteen facets, with clerestory openings between the dome ribs.
    z0 = -30.75
    for b in (40.04, 49.19):
        lathe(
            g,
            0,
            z0,
            [(b - 0.37, 15.11), (b - 0.22, 15.83), (b + 0.122, 15.81), (b + 0.23, 15.06)],
            LIME,
            FAR,
            64,
        )
    for j in range(16):
        a = tau * j / 16 + 0.24

        def wall(u, y, d=0):
            return ((15.366 + d) * cos(a) - u * sin(a), z0 + (15.366 + d) * sin(a) + u * cos(a), y)

        arc(g, wall, 0, 46.94, 1.181, 0.244, 0.268, BLONDE, MID, 14)
        course(g, wall, -2.61, 2.61, 41.51, 0.19, 0.334, STONE, MID)
        for s in (-1, 1):
            x, z, _ = wall(1.67 * s, 0, 0.043)
            column(g, x, z, 40.31, 48.87, 0.272, MID, n=8)
            band(g, wall, 0.4 * s - 0.047, 0.4 * s + 0.047, 41.68, 47.664, HONEY, 0.121, CLOSE)
        g.beam(wall(-1.32, 46.84, 0.13), wall(1.32, 46.84, 0.13), 0.089, HONEY, MID)
