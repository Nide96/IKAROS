"""Austerlitz, restored iron hall, river galleries and elevated crossing."""

from paris_halles_mesh import FAR, MID, STONE, WARM, LIME
from paris_ordres import LEAD, SKY, RIB, west, side
from paris_paroisses import CHALK, ZINC, offset
from paris_montmartre import lettering
from paris_eglises import dial
from paris_quais import STEEL, PANEL, pitch, glass_grid, span, tracks
from paris_gares import elevated

BLUE = (43, (51, 89, 116))
COBALT = (43, (51, 78, 94))
CREAM = (43, (202, 199, 186))
RAIL = (4, (97, 91, 85))


def auster(g, h):
    b = h["street"]
    level = h["court_rail"] + 0.88
    # Retain the natural river-bank tiles. The platform raft is entirely
    # inside the two iron halls. The central arcade admits the elevated line.
    g.box(-98.2, -10.51, 182.27, 40.46, b - 2, level, WARM, cap=RAIL)
    tracks(g, -1.62, -89.21, 269.6, level, 3, 14.83, (0, 2), True)
    base = h["valley"] - 1.11
    span(g, (-98.84, 14.91), (98.97, 14.91), 51.06, base, h["ridge"], COBALT, SKY, CREAM, 18, level)
    span(
        g,
        (99.12, 15.11),
        (182.27, 15.11),
        51.19,
        base + 2.56,
        h["annex"],
        COBALT,
        SKY,
        ZINC,
        8,
        level,
    )
    # End gable. The ground doors are glazed, the south exit stays open.
    f = offset(west(-98.97), 14.99)
    glass_grid(g, f, -25.5, 25.5, level, base, 27, 6, SKY, BLUE, 0.024)
    r = 25.5
    g.tri(f(-r, base), f(r, base), f(0, h["ridge"]), SKY)
    for i in range(-13, 14):
        u = i * 1.81
        g.beam(
            f(u, base, 0.084),
            f(u, h["ridge"] - (h["ridge"] - base) * abs(u) / r, 0.084),
            0.16,
            BLUE,
            FAR,
        )
    for sign in (-1, 1):
        g.beam(f(r * sign, base, 0.18), f(0, h["ridge"], 0.18), 0.47, BLUE, FAR)
        g.beam(f(r * sign, b - 0.28, 0.12), f(r * sign, base, 0.12), 0.66, BLUE, FAR)
    for i in range(-4, 5):
        u = i * 5.93
        pitch(g, f, u, level, 2.38, level + 4.13, 1.76, PANEL, BLUE, 5, 0.26)
    dial(g, offset(f, 0, 0.26), 1.81, base + 1.25)
    lettering(g, f, "AUSTERLITZ", level + 8.37, 0.462, 0.42, CHALK)
    g.beam(f(-25, level + 6.53, 1.42), f(25, level + 6.53, 1.42), 2.91, BLUE, FAR, 0.39)
    # East gallery, split into the short northern and longer southern run.
    for x0, x1, n in ((-88.03, -29.89, 6), (15.88, 73.53, 6)):
        span(g, (x0, -21.42), (x1, -21.42), 21.16, 23.1, h["side"], BLUE, SKY, ZINC, n, level)
        g.box(x0, -31.97, x1, -11.1, b - 1, b + 3.4, STONE)
        a = lambda u, y, d=0: (u, -31.96 - d, y)
        for k in range(n):
            x = x0 + (x1 - x0) * (k + 0.5) / n
            for j in range(3):
                pitch(g, a, x + (j - 1) * 2.87, b + 3.38, 1.367, 21.29, 1.73, SKY, BLUE, 4)
            g.beam(a(x - 4.81, b + 3.14, 0.42), a(x - 4.81, 23.18, 0.42), 0.63, BLUE, FAR)
            g.beam(a(x - 4.83, 18.42, 0.27), a(x + 4.84, 18.42, 0.27), 0.37, BLUE, MID)
        g.beam(a(x0, 23.23, 0.25), a(x1, 23.23, 0.25), 0.61, CREAM, FAR)
        glass_grid(g, lambda u, y, d=0: (u, -11.16 + d, y), x0, x1, 10.36, 23.17, 21, 3)
    # Transverse shed and metro bridge within the station boundaries.
    span(g, (-6.87, -40.38), (-6.87, 46.56), 44.18, 26.24, h["transept"], BLUE, SKY, LEAD, 8)
    g.box(-11.74, -41.15, -1.75, 53.01, 15.81, 17.05, BLUE, FAR, LEAD, True)
    for x in (-11.55, -1.96):
        for j in range(7):
            z = -35.6 + j * 13.39
            g.post((x, z), 0.4, b - 0.42, 15.86, BLUE, FAR, 8)
            for s in (-1, 1):
                g.beam((x, z, 13.43), (x, z + s * 4.68, 15.77), 0.43, BLUE, MID)
        g.beam((x, -41.16, 18.11), (x, 52.96, 18.11), 0.19, RIB, FAR)
        for z in range(-41, 53, 3):
            g.beam((x, z, 16.91), (x, z, 18.11), 0.123, BLUE, MID)
    for x in (-9.76, -8.32, -5.24, -3.8):
        g.beam((x, -41.14, 17.21), (x, 53, 17.21), 0.139, STEEL, MID)
    # High glazing around the elevated line. The crossing passes through
    # a real aperture and there is a second gap below the deck.
    front = lambda u, y, d=0: (u, -40.57 - d, y)
    for x0, x1 in ((-28.68, -11.96), (-1.54, 15.02)):
        glass_grid(g, front, x0, x1, b - 0.1, 26.52, 6, 6)
    glass_grid(g, front, -11.93, -1.55, 22.69, 26.52, 5, 1)
    g.tri(front(-28.97, 26.52), front(15.22, 26.52), front(-6.87, h["transept"]), SKY)
    for x in (-28.98, -12.07, -1.37, 15.11):
        g.beam(front(x, b, 0.16), front(x, 26.48, 0.16), 0.52, BLUE, FAR)
    for x in (-29.0, 15.26):
        g.beam(front(x, 26.38, 0.22), front(-6.87, h["transept"], 0.22), 0.49, BLUE, FAR)
    g.box(-98.69, 40.66, 99.02, 57.81, b - 1, h["slope"], STONE, cap=ZINC)
    elevated(g, side(57.81), 32, -97.88, 6.12, b, h["slope"], 5.04, 1)
    for a, c in ((72.38, 99.09), (99.21, 182.21)):
        g.box(a, 40.57, c, 70.44, b - 1, h["slope"] - 0.67, LIME, cap=LEAD)
        span(g, (a, 55.47), (c, 55.47), 29.73, h["slope"] - 0.61, base + 2.38, BLUE, SKY, ZINC)
        elevated(
            g,
            side(70.44),
            round((c - a) / 5.3),
            a,
            (c - a) / round((c - a) / 5.3),
            b,
            h["slope"] - 0.67,
            5.31,
            1,
        )
