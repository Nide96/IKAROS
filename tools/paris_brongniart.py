"""The cross-shaped Palais Brongniart, its portico and paired roof lights."""

from math import pi
from paris_halles_mesh import FAR, MID, STONE, WARM, LIME, SHADE
from paris_ordres import LEAD, SKY, RIB, column
from paris_paroisses import CHALK
from paris_gares import elevated
from paris_montmartre import lettering
from paris_eglises import roof
from paris_quais import PANEL, STEEL, TEAL, glass_grid, pitch
from paris_statues import robed

COPPER = (43, (102, 125, 109))
FOOT = (4, (204, 193, 166))


def hip(g, x, z, a, b, u, v, t, h, mat):
    def ring(r, s, y):
        return [(x - r, z - s, y), (x + r, z - s, y), (x + r, z + s, y), (x - r, z + s, y)]

    lower = ring(a, b, t)
    upper = ring(u, v, h)
    for i in range(4):
        g.quad(lower[i - 1], lower[i], upper[i], upper[i - 1], mat)
        g.beam(lower[i], upper[i], 0.24, RIB, FAR)
        for k in range(1, 11):
            a, c = lower[i - 1], lower[i]
            b1, d = upper[i - 1], upper[i]
            p = lambda r, s: (
                r[0] + (s[0] - r[0]) * k / 11,
                r[1] + (s[1] - r[1]) * k / 11,
                r[2] + 0.061,
            )
            g.beam(p(a, c), p(b1, d), 0.092, TEAL, MID)
    g.quad(*upper, mat)


def plinth(g, site, b):
    # The side porticoes fold back onto the two later wings. Leave a
    # walkable inner gallery and no invisible wall between the shafts.
    for sign in (-1, 1):
        for j in range(13):
            x0, x1 = sorted((sign * (35.47 + j * 0.363), sign * (35.84 + j * 0.363)))
            h = b - 0.223 * j
            g.box(x0, -23.89, x1, 23.89, 6.98, h, LIME, FAR, FOOT)
        for j in range(14):
            z = -23.32 + j * (46.64 / 13)
            column(g, sign * 34.54, z, b, 25.61, 0.841, FAR, 2, 12)
        for j in range(12):
            x = -19.73 + j * 39.46 / 11
            column(g, x, sign * 38.06, b, 25.61, 0.82, FAR, 2, 12)
        for s in (-1, 1):
            for j in range(3):
                column(g, s * (23.62 + j * 3.59), sign * 23.35, b, 25.61, 0.841, FAR, 2, 12)
            u = sign * 38.27
            v = 19.83 * s
            x0, x1 = u - 0.94, u + 0.94
            g.box(x0 - 0.28, v - 1.11, x1 + 0.28, v + 1.11, 7.41, b + 0.18, STONE)
            g.box(x0, v - 0.91, x1, v + 0.91, b + 0.17, b + 1.67, WARM)
            g.box(x0 - 0.17, v - 1.04, x1 + 0.17, v + 1.04, b + 1.62, b + 1.97, LIME)
            robed(g, (u, v, b + 2.0), 3.42, -sign * pi / 2, lean=s, depth=0.98, reach=MID)
    # The same cross silhouette defines the stylobate and cornice.
    for j, (u, v, lo, t, mat) in enumerate(
        (
            (35.67, 24.73, 6.95, b, STONE),
            (35.88, 24.96, 25.53, 26.24, LIME),
            (35.73, 24.84, 26.24, 28.22, STONE),
            (36.23, 25.24, 28.22, 28.94, CHALK),
        )
    ):
        x1 = 21.36 + u - 35.67
        z1 = 39.67 + v - 24.73
        points = [
            (-u, -v),
            (-x1, -v),
            (-x1, -z1),
            (x1, -z1),
            (x1, -v),
            (u, -v),
            (u, v),
            (x1, v),
            (x1, z1),
            (-x1, z1),
            (-x1, v),
            (-u, v),
        ]
        g.solid(points, lo, t, mat, FAR, FOOT if j == 0 else LIME, j == 1)
    for x in (-35.73, 35.73):
        sign = -1.0 if x < 0 else 1.0
        f = lambda u, y, d=0: (x + sign * d, -sign * u, y)
        lettering(g, f, "PALAIS BRONGNIART", 26.81, 0.177, 0.083, SHADE)
        for j in range(62):
            u = -24.22 + j * 0.793
            g.beam(f(u, 28.04, 0.16), f(u, 28.33, 0.16), 0.24, WARM, MID)


def brongniart(g, h):
    b = h["street"] + 2.86
    plinth(g, h, b)
    # Two inner entrance faces, two side wings and inset arched windows.
    g.box(-27.93, -18.54, 27.93, 18.54, b - 0.15, 25.62, WARM)
    for sign in (-1, 1):
        a, c = sorted([sign * 18.31, sign * 32.61])
        g.box(-15.53, a, 15.53, c, b - 0.11, 25.48, STONE)
        f = lambda u, y, d=0: (sign * (27.93 + d), -sign * u, y)
        a1 = lambda u, y, d=0: (u, sign * (32.61 + d), y)
        for wall, n in ((f, 9), (a1, 7)):
            for j in range(n):
                u = 3.784 * (j - 0.5 * (n - 1))
                pitch(g, wall, u, b + 0.28, 1.31, b + 9.36, 1.31, PANEL, LIME, 5, 0.127)
                for t in (b + 4.41, b + 8.49):
                    g.beam(wall(u - 1.37, t, 0.21), wall(u + 1.37, t, 0.21), 0.208, CHALK, MID)
        for s in (-1, 1):
            elevated(
                g,
                lambda u, y, d=0: (u, sign * (18.54 + d), y),
                3,
                min(15.82 * s, 27.59 * s),
                3.892,
                b,
                25.61,
                6.55,
                1,
            )
            elevated(
                g,
                lambda u, y, d=0: (s * (15.53 + d), u, y),
                3,
                min(18.84 * sign, 32.27 * sign),
                4.4,
                b,
                25.54,
                5.75,
                1,
            )
    # Glass ridge along the centre, flanked by distinct square lanterns.
    hip(g, 0, 0, 35.43, 24.23, 16.31, 8.64, 28.99, h["roofside"], COPPER)
    roof(g, True, -15.71, 15.71, 6.41, h["roofside"] + 0.04, h["ridge"], 0, SKY)
    for i in range(19):
        x = -15.43 + i * 1.72
        for sign in (-1, 1):
            g.beam(
                (x, sign * 6.43, h["roofside"] + 0.16), (x, 0, h["ridge"] + 0.09), 0.159, STEEL, MID
            )
    for sign, top in ((1, h["wing_s"]), (-1, h["wing_n"])):
        z = 20.56 * sign
        hip(g, 0, z, 20.98, 18.96, 8.96, 8.01, 28.97, 35.63, LEAD)
        g.box(-8.97, z - 8.04, 8.97, z + 8.04, 35.62, 38.44, PANEL, FAR, LEAD)
        for d in (-1, 1):
            glass_grid(
                g,
                lambda u, y, t=0: (u, z + d * (8.04 + t), y),
                -8.92,
                8.92,
                35.69,
                38.35,
                12,
                1,
                SKY,
                RIB,
            )
            glass_grid(
                g,
                lambda u, y, t=0: (d * (8.97 + t), z + u, y),
                -8.02,
                8.02,
                35.65,
                38.39,
                11,
                1,
                SKY,
                RIB,
            )
        hip(g, 0, z, 9.32, 8.39, 2.38, 1.98, 38.45, top, SKY)
