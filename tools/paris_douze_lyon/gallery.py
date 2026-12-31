"""Station hall side: iron gallery, two sweeping flights of steps and restaurant windows."""

from math import cos, pi, sin

import numpy as np
from paris_cite_letters import inscription
from paris_douze_lyon.carving import (
    COPPER,
    GLOW,
    IRON,
    MID,
    NAVY,
    NEAR,
    PEARL,
    casing,
    ellipse,
    fan,
    line,
    mould,
)
from paris_halles_mesh import FAR, GLASS, LIME, SHADE, STONE, WARM
from paris_industrial import lathe
from paris_statues import block, bulb, frame, panel

RAIL = (0, (46, 43, 41))
HINGE = (44, (162, 119, 51), 221)
WHITE = (14, (208, 176, 127))
LAMP = (14, (192, 153, 95))
VERDIGRIS = (0, (129, 155, 134))
GREEN = (0, (90, 115, 97))
OAK = (0, (88, 58, 43))
FLOOR = (0, (147, 120, 96))
AXIS = -39.42
DECK = 17.42
P = frame(pi, (AXIS, -14.42, 0))


def column(g, x, d, h):
    X, Z, _ = P(x, d, 0)
    lathe(
        g,
        X,
        Z,
        [
            (12.255, 0.217),
            (12.439, 0.218),
            (12.511, 0.173),
            (12.829, 0.149),
            (12.887, 0.17),
            (12.97, 0.112),
            (h - 0.59, 0.099),
            (h - 0.47, 0.159),
            (h - 0.29, 0.154),
            (h - 0.19, 0.212),
            (h, 0.224),
        ],
        VERDIGRIS,
        FAR,
        n=8,
    )
    for t in (12.97, h - 0.46):
        g.post((X, Z), 0.168, t, t + 0.073, GREEN, MID, n=8)


def rear_bay(g, x, central, opening):
    p = frame(pi, (x, -14.42, 0))
    y = 20.29
    r = 2.899
    fan(g, p, 0, 0.063, y, r, r, 17.114, GLOW, n=19)
    for outer, width, d, dep, mat in [
        (2.957, 0.164, 0.099, 0.022, OAK),
        (3.124, 0.193, 0.196, 0.112, STONE),
        (3.292, 0.194, 0.228, 0.045, WARM),
        (3.415, 0.148, 0.312, 0.093, PEARL),
        (3.694, 0.301, 0.346, 0.041, LIME),
        (3.787, 0.118, 0.398, 0.062, STONE),
    ]:
        casing(g, p, 0, d, y, outer, outer, 16.894, width, mat, FAR, dep, n=16)
    for i in range(-4, 5):
        a = i * 0.596
        panel(
            g,
            p,
            a - 0.041,
            a + 0.041,
            0.137,
            17.217,
            y + (2.792**2 - a * a) ** 0.5,
            RAIL,
            MID,
        )
    for h in (17.324, 19.616, 20.291):
        panel(g, p, -2.841, 2.841, 0.139, h, h + 0.089, OAK, FAR)
    for i in range(8):
        t = pi * (i + 0.5) / 8
        line(
            g,
            p,
            1.633 * cos(t),
            y + 1.633 * sin(t),
            2.849 * cos(t),
            y + 2.849 * sin(t),
            0.145,
            0.042,
            OAK,
            NEAR,
        )
    mould(g, p, 0, 0.171, y, 1.724, 1.724, 0.097, OAK, FAR, pi, 18)
    if central:
        # Narrow, illuminated lettering remains legible from the opposite platform.
        condensed = frame(pi, (x, -14.42, 0), (0.735, 1, 1))
        ellipse(g, p, 0, 0.214, 20.835, 2.337, 0.684, COPPER, MID, n=26)
        ellipse(g, p, 0, 0.252, 20.835, 2.246, 0.596, NAVY, MID, n=26)
        inscription(g, condensed, "LE TRAIN BLEU", 20.667, 0.291, 0.084, WHITE, NEAR)
        block(g, p, -1.667, 1.667, -0.062, 0.288, 19.462, 19.916, NAVY)
        inscription(g, condensed, "RESTAURANT", 19.527, 0.337, 0.081, WHITE, MID)
        for t in (-1.184, 0, 1.184):
            block(g, p, t - 0.042, t + 0.042, 0.066, 0.19, 17.352, 19.541, COPPER, MID)
    else:
        ellipse(g, p, 0, 0.231, 20.796, 0.953, 0.463, COPPER, MID, n=20)
        mould(g, p, 0, 0.279, 20.796, 0.813, 0.361, 0.042, LIME, NEAR, n=20)
        for h in (17.593, 18.248):
            block(g, p, -2.845, 2.845, 0.213, 0.308, h, h + 0.072, GREEN, MID)
        for t in np.arange(-2.797, 2.859, 0.259):
            panel(g, p, t - 0.021, t + 0.021, 0.278, 17.624, 18.277, GREEN, NEAR)
    # Small chandelier reflections in the fanlights.
    for s in (-1, 1):
        for j in range(4):
            u = s * (1.585 + j * 0.211)
            ellipse(
                g, p, u, 0.193, 20.692 + 0.166 * (j % 2), 0.064, 0.097, LAMP, NEAR, n=6
            )
    if not opening:
        panel(g, p, -2.904, 2.904, 0.061, 12.213, 16.039, OAK)
        for j in range(5):
            u = (j - 2) * 1.123
            panel(g, p, u - 0.489, u + 0.489, 0.114, 12.731, 15.752, GLASS, FAR)
            panel(g, p, u - 0.507, u + 0.507, 0.178, 14.764, 14.864, BRONZE, MID)
    # Deep lintels can be seen from below on the way out of the hall.
    for r, depth, h, top, mat in (
        (3.117, 0.486, 16.107, 16.297, OAK),
        (3.136, 0.398, 16.872, 17.104, WARM),
    ):
        g.box(x - r, -14.42 - depth, x + r, -14.36, h, top, mat, bottom=True)
    for j in range(-4, 5):
        u = j * 0.616
        panel(g, p, u - 0.213, u + 0.213, 0.196, 16.409, 16.769, OAK, MID)
        ellipse(g, p, u, 0.225, 16.59, 0.131, 0.131, HINGE, NEAR, n=7)


BRONZE = (0, (121, 93, 64))


def rail(g, a, b, n):
    a = np.asarray(a)
    b = np.asarray(b)

    def f(t, h):
        return P(*(a + (b - a) * t + [0, 0, h]))

    for h, w, m, reach in [
        (0, 0.106, GREEN, FAR),
        (0.104, 0.069, RAIL, MID),
        (0.864, 0.067, RAIL, FAR),
        (0.957, 0.086, COPPER, FAR),
    ]:
        g.beam(f(0, h), f(1, h), w, m, reach)
    for i in range(n):
        g.beam(f(i / n, 0.006), f(i / n, 0.939), 0.048, RAIL, MID)
        # Interleaved forged oval links and central bronze bosses.
        for sign in (-1, 1):
            t = (i + 0.5) / n
            path = [
                f(t, 0.091),
                f(t + sign * 0.366 / n, 0.37),
                f(t + sign * 0.34 / n, 0.629),
                f(t, 0.879),
            ]
            g.strips(path, 0.033, RAIL, NEAR)
        if i % 2 == 0:
            bulb(g, frame(), f(t, 0.482), (0.102, 0.102, 0.127), HINGE, NEAR, n=6, m=3)
    g.beam(f(1, 0.012), f(1, 0.956), 0.048, RAIL, MID)


def staircase(g, s):
    # Alternating flights and an intermediate landing. The last nine steps turn
    # gently away from the building, flaring towards the platform.
    def point(j, side, y):
        if j <= 17:
            return [s * (4.137 + j * 0.337), 2.1 + side * 1.249, y]
        k = j - 17
        a = k * pi / 22
        return [
            s * (9.866 + (2.249 - side * (1.249 + 0.015 * k)) * sin(a)),
            4.349 - (2.249 - side * (1.249 + 0.015 * k)) * cos(a),
            y,
        ]

    def height(j):
        return DECK + (12.32 - DECK) * j / 28

    for j in range(28):
        high, low = height(j), height(j + 1)
        ends = [
            point(j, -1, low),
            point(j, 1, low),
            point(j + 1, 1, low),
            point(j + 1, -1, low),
        ]
        if j < 27:
            g.quad(*(P(*q) for q in ends), FLOOR)
        # One riser, plus a fascia below the tread on either side. An extra
        # side panel here would be coplanar with the stair stringer.
        a, b = ends[:2]
        g.quad(P(*a), P(*b), P(*b[:2], high), P(*a[:2], high), STONE)
        g.beam(P(*a[:2], high - 0.021), P(*b[:2], high - 0.021), 0.053, COPPER, MID)
        A, B, C, D = ends
        g.quad(
            P(*A[:2], high - 0.403),
            P(*B[:2], high - 0.403),
            P(*C[:2], low - 0.403),
            P(*D[:2], low - 0.403),
            VERDIGRIS,
        )
        for f0, f1 in ((A, D), (B, C)):
            g.quad(
                P(*f0[:2], high - 0.403),
                P(*f1[:2], low - 0.403),
                P(*f1),
                P(*f0),
                VERDIGRIS,
            )
    for side in (-1, 1):
        rail(g, point(0, side, DECK), point(17, side, height(17)), 10)
        for j in range(17, 28):
            rail(g, point(j, side, height(j)), point(j + 1, side, height(j + 1)), 1)
        for j in (0, 17, 28):
            t = point(j, side, height(j))
            g.beam(P(*t), P(*t[:2], t[2] + 1.063), 0.139, RAIL, MID)
            bulb(
                g,
                P,
                (*t[:2], t[2] + 1.097),
                (0.128, 0.128, 0.159),
                HINGE,
                MID,
                n=7,
                m=3,
            )
        column(g, 9.832 * s, 2.1 + 1.25 * side, height(17) - 0.12)
        column(g, 4.118 * s, 2.1 + 1.25 * side, DECK - 0.31)


def restaurant(g, bays, openings):
    for x in bays:
        rear_bay(g, x, x == AXIS, x in openings)
    for x in (-78.517, -65.61, -54.56, -43.641, -35.195, -24.12, -13.125, -2.347):
        p = frame(pi, (x, -14.42, 0))
        column(g, AXIS - x, 0.411, 24.512)
        for s in (-1, 1):
            g.beam(p(0, 0.456, 23.021), p(s * 1.286, 0.456, 24.354), 0.14, GREEN, MID)
        g.beam(p(0, 0.25, 17.76), p(0, 0.99, 18.213), 0.084, IRON, MID)
        bulb(g, p, (0, 0.974, 18.33), (0.148, 0.148, 0.221), LAMP, MID, n=8, m=4)
    for h, d, t, m in [
        (24.244, 0.312, 0.196, WARM),
        (24.417, 0.433, 0.144, LIME),
        (24.548, 0.64, 0.227, PEARL),
        (24.768, 0.511, 0.237, SHADE),
    ]:
        block(g, P, -43.533, 43.712, -0.195, d, h, h + t, m)
    # Underside of the deck leaves the central passage entirely clear.
    block(g, P, -4.144, 4.144, -0.174, 3.38, DECK - 0.378, DECK, VERDIGRIS)
    g.quad(
        P(-4.121, 0, DECK - 0.377),
        P(4.121, 0, DECK - 0.377),
        P(4.121, 3.38, DECK - 0.377),
        P(-4.121, 3.38, DECK - 0.377),
        WARM,
    )
    rail(g, (-4.138, 3.349, DECK), (4.138, 3.349, DECK), 15)
    for s in (-1, 1):
        staircase(g, s)
        block(
            g, P, 3.68 * s, 3.769 * s, 0.046, 0.897, DECK - 0.52, DECK + 0.01, VERDIGRIS
        )
        # Quad-facing posters flanking the staircases.
        p = frame(pi, (AXIS + s * 17.651, -14.42, 0))
        panel(g, p, -1.127, 1.127, 0.084, 12.882, 15.466, BRONZE, MID)
        panel(g, p, -1.024, 1.024, 0.119, 12.961, 15.39, NAVY, MID)
        inscription(g, p, "TRAIN BLEU", 14.797, 0.161, 0.035, WHITE, NEAR)
        for i in range(6):
            panel(
                g,
                p,
                -0.843,
                0.723 - 0.141 * (i % 3),
                0.159,
                14.232 - 0.131 * i,
                14.261 - 0.131 * i,
                WARM,
                NEAR,
            )
