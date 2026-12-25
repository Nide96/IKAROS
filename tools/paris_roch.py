"""Rue Saint-Honoré, two orders, cruciform nave and chapel of the Virgin."""

from math import cos, sin, pi
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, SHADE, LIME
from paris_industrial import lathe
from paris_ordres import LEAD, STAINED, west, side, column, tympanum, drum, panel_door
from paris_eglises import cross, dial, effigy, roof
from paris_eustache import arc, arch
from paris_portiques import leaves
from paris_paroisses import BRASS, CHALK, SLATE, ZINC, aisle, step, offset, course, basilica, apse


def front(g, h):
    b = h["street"] + 2.32
    step(g, -0.62, 4.36, 0, 9.76, h["street"] + 0.08, b, 13, 0.44)
    g.box(4.31, -13.02, 9.86, 13.07, b - 3.17, 20.54, CHALK)
    g.box(4.83, -7.12, 12.41, 7.12, 20.42, 33.23, STONE)
    f = west(4.31)
    panel_door(g, f, 0, b, 14.84, 2.1)
    for s in (-1, 1):
        p = 9.09 * s
        leaves(g, f, p, b - 0.21, 4.77, 1.14)
        arc(g, f, p, 14.16, 2.4, 0.22, 0.21, LIME, MID, 18, rise=1.89)
        arc(g, f, p, 14.16, 2.19, 0.14, 0.12, SHADE, MID, 18, rise=1.69)
        for u in (2.99, 5.5, 6.51, 11.96, 12.76):
            z = s * u
            g.box(3.21, z - 0.63, 4.43, z + 0.63, b - 1.42, b + 1.97, WARM)
            column(g, 3.54, z, b + 1.93, 18.42, 0.51, FAR, 1)
        for x, z in [(3.94, 4.23 * s), (3.96, 11.77 * s)]:
            g.box(x - 0.77, z - 1.92, x + 0.65, z + 1.92, 18.43, 20.92, STONE)
        effigy(g, f, 4.17 * s, b + 2.44, 2.54)
        for u in (3.17, 5.61, 6.72):
            column(g, 4.04, s * u, 21.14, 31.1, 0.48, FAR, 2)
        effigy(g, west(4.83), s * 4.29, 22.26, 2.95)
        # A quarter-circle scroll joins the side cornice to the central bay.
        chain = [
            (5.01, s * (11.22 - 4.19 * cos(i * pi / 32)), 25.34 - 4.19 * sin(i * pi / 32))
            for i in range(17)
        ]
        for p, q in zip(chain, chain[1:]):
            g.quad(p, q, (q[0], q[1], 20.52), (p[0], p[1], 20.52), WARM)
        g.strips(chain, 0.37, LIME, FAR)
        arc(g, west(4.51), s * 10.4, 21.33, 0.68, 0.17, 0.24, CHALK, MID, 16, True)
        g.box(3.54, s * 12.16 - 1.04, 5.93, s * 12.16 + 1.04, 20.68, 22.54, CHALK)
        effigy(g, west(4.18), s * 12.16, 22.57, 2.07)
    for y, width, d in [
        (18.5, 0.51, 1.49),
        (19.19, 0.18, 0.54),
        (20.49, 0.61, 1.76),
        (20.88, 0.18, 2.02),
    ]:
        course(g, f, -13.56, 13.56, y, width, d)
    f = west(4.83)
    arch(g, f, 0, 20.71, 26.99, 2.17, STAINED, divisions=5)
    dial(g, offset(f, 0, 0.26), 1.2, 26.83)
    arc(g, f, 0, 27.05, 2.79, 0.61, 0.45, LIME, FAR, 18)
    for s in (-1, 1):
        course(g, f, 2.41 * s, 7.71 * s, 31.43, 0.68, 1.84)
        course(g, f, 2.55 * s, 7.91 * s, 32.59, 0.66, 2.1)
    tympanum(g, west(4.65), 32.94, 7.61, h["facade"] - 32.94, 0.67)
    # Radial ornament above the central clock.
    for j in range(22):
        a = j * pi / 11
        g.beam(
            (3.93, 0.36 * cos(a), 32.43 + 0.36 * sin(a)),
            (3.92, 1.22 * cos(a), 32.43 + 1.22 * sin(a)),
            0.11,
            BRASS,
            CLOSE,
        )
    cross(g, 4.31, 0, h["facade"], 1.66)


def roch(g, h):
    front(g, h)
    b = h["street"]
    basilica(g, 8.43, 72.71, 7.48, b, 28.28, h["ridge"], 10, 23.64, window=1.61)
    g.box(40.48, -17.01, 54.44, 17.1, b - 2, 28.4, STONE)
    roof(g, False, -17.22, 17.31, 7.01, 28.4, h["transept"], 47.46)
    for s in (-1, 1):
        for a, t, n in [(9.81, 40.5, 5), (54.41, 73.11, 3)]:
            aisle(g, s, a, t, 7.49, 16.78, b, 20.21, h["aisle"] + 1.44, n)
        f = side(17.1 if s == 1 else -17.01)
        arch(g, f, 47.43, 14.41, 23.31, 3.59, STAINED, divisions=5)
        for u in (41.39, 53.42):
            column(g, u, s * 17.24, 10.03, 27.97, 0.47, FAR, 1)
        tympanum(g, offset(f, 47.46), 28.4, 6.98, h["transept"] - 28.4, 0.32)
    apse(g, 72.69, 0, 7.53, 19.92, 28.31, h["choir"], 7, height=5.43)
    cross(g, 12.66, 0, h["ridge"] - 0.17, h["cross"] - h["ridge"] + 0.17)
    g.box(70.91, -13.63, 94.45, 13.51, b - 2, 20.09, CHALK, cap=ZINC)
    x, z = 94.29, 0.34
    # Lower annular roof, octagonal transition, windows and ribbed dome.
    lathe(
        g,
        x,
        z,
        [(b - 2, 15.77), (20.34, 15.77), (20.52, 16.21), (21.03, 16.21), (26.42, 9.28)],
        WARM,
        FAR,
        32,
        True,
    )
    lathe(g, x, z, [(21.01, 16.33), (26.63, 9.48)], ZINC, FAR, 32)
    lathe(g, x, z, [(25.11, 9.62), (34.87, 9.62), (35.28, 10.29)], STONE, FAR, 16, True)
    for j in range(16):
        a = (j + 0.5) * pi / 8

        def f(u, y, d=0):
            return (
                x + cos(a) * (9.62 * cos(pi / 16) + d) - u * sin(a),
                z + sin(a) * (9.62 * cos(pi / 16) + d) + u * cos(a),
                y,
            )

        arch(g, f, 0, 27.13, 32.34, 1.08, STAINED, divisions=2)
        g.beam(f(1.81, 26.21, 0.1), f(1.81, 34.9, 0.1), 0.43, LIME, MID)
        g.beam(
            (x + 16.23 * cos(a), z + 16.23 * sin(a), 21.23),
            (x + 9.57 * cos(a), z + 9.57 * sin(a), 26.87),
            0.148,
            LEAD,
            MID,
        )
    drum(g, x, z, 10.13, 35.27, h["dome"] - 36.96, SLATE, 16, True)
    lathe(
        g,
        x,
        z,
        [(h["dome"] - 1.77, 1.38), (h["dome"] - 1.59, 1.52), (h["dome"] - 0.58, 0.37)],
        LEAD,
        FAR,
        12,
        True,
    )
    cross(g, x, z, h["dome"] - 0.63, 1.38)
    g.box(104.27, -6.22, 122.04, 5.18, b - 2, 19.83, STONE)
    g.box(114.22, -14.17, 124.83, 12.18, b - 2, 19.22, WARM)
    roof(g, True, 104.27, 128.37, 6.31, 19.83, h["chapel"], 0, ZINC)
    roof(g, False, -14.29, 12.34, 5.52, 19.22, 23.22, 119.54, ZINC)
    apse(g, 123.51, 0, 6.56, b - 2, 19.8, 22.19, 7, height=6.9)
