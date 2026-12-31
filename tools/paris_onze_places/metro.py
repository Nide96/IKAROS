"""Line 9 portals. The paved steps terminate at a sealed shadow wall."""

from math import atan2

import numpy as np
import shapely as sh
from mairie import BRASS, CREAM, LEAD
from paris_cite_letters import inscription
from paris_halles_mesh import CLOSE, FAR, IVORY, MID, STONE, TRIM
from paris_industrial import lathe
from paris_statues import block, bulb, frame, panel

FONTE = (43, (37, 69, 60))
NOIR = (43, (39, 39, 39))
ENTREES = (0, (151, 40, 36))
PANNEAU = (0, (42, 55, 108))
GLOBE = (33, (231, 219, 182))
TREAD = (36, (141, 139, 130))
WALL = (21, (116, 113, 105))
SHADE = (0, (27, 31, 34))
# The last metre is adjusted to the game kerb, not the geocoded doorway.
VOLTAIRE = (
    (6661.03, -27.68, 0.675, 0.737, 0, 5.51),
    (6669.68, -18.13, -0.675, -0.737, 0, 5.51),
)
CHARONNE = (
    (6997.45, 308.51, 0.715, 0.698, 1.0, 6.0),
    (7008.06, 318.89, -0.715, -0.698, -1.0, 6.0),
    (7024.28, 307.03, 0.74, 0.675, -1.0, 4.93),
)


def sign(g, p, y):
    # A red enamel blade and opal globe, seen from either pavement.
    x, z, _ = p(0.12, -1.13, 0)
    lathe(
        g,
        x,
        z,
        [
            (y - 0.18, 0.109),
            (y + 0.21, 0.133),
            (y + 0.38, 0.083),
            (y + 3.09, 0.064),
            (y + 3.19, 0.151),
            (y + 3.27, 0.152),
        ],
        FONTE,
        MID,
        8,
        True,
    )
    bulb(g, frame(), (x, z, y + 3.46), (0.22, 0.22, 0.22), GLOBE, MID, 10, 6)

    def face(i, d, h):
        return p(0.12 + d, -i - 1.13, h)

    block(g, face, -0.624, 0.624, -0.108, 0.108, y + 2.55, y + 3.06, FONTE, MID)
    for k in (-1, 1):

        def front(i, d, h, k=k):
            return face(i * k, d * k, h + y)

        panel(g, front, -0.58, 0.58, 0.119, 2.60, 3.01, ENTREES, MID)
        inscription(g, front, "METRO", 2.719, 0.136, 0.045, IVORY, CLOSE)
        g.beam(
            front(-0.16, 0.145, 2.963), front(-0.1, 0.145, 3.001), 0.016, IVORY, TRIM
        )


def area_map(g, p, L, y, name):
    # An enamel nameplate and an original diagram of chromatic lines.
    def face(i, d, h):
        return p(L + d, -i, h + y)

    for i in (-0.77, 0.77):
        g.beam(face(i, 0, 0.53), face(i, 0, 2.89), 0.097, FONTE, MID)
    block(g, face, -0.89, 0.89, -0.107, 0.107, 1.12, 2.92, FONTE, MID)
    for k in (-1, 1):

        def front(i, d, h, k=k):
            return face(i * k, d * k, h)

        panel(g, front, -0.78, 0.78, 0.119, 1.22, 2.50, (0, (211, 204, 182)), MID)
        panel(g, front, -0.8, 0.8, 0.122, 2.59, 2.854, PANNEAU, MID)
        inscription(g, front, name, 2.657, 0.137, 0.033, IVORY, CLOSE)
        for j, c in enumerate(
            (
                (78, 127, 162),
                (165, 68, 61),
                (153, 127, 62),
                (61, 115, 75),
                (115, 77, 124),
            )
        ):
            points = [
                (-0.68, 1.3 + 0.23 * j),
                (-0.39, 1.3 + 0.23 * j),
                (-0.18, 1.53 + 0.19 * j),
                (0.36, 1.53 + 0.19 * j),
                (0.58, 1.75 + 0.16 * j),
                (0.7, 1.75 + 0.16 * j),
            ]
            g.strips([front(i, 0.14, h) for i, h in points], 0.016, (0, c), TRIM)
        g.strips(
            [
                front(i, 0.149, h)
                for i, h in [
                    (-0.56, 2.34),
                    (-0.38, 2.15),
                    (-0.38, 1.65),
                    (-0.07, 1.34),
                    (0.4, 1.34),
                ]
            ],
            0.018,
            LEAD,
            TRIM,
        )


def stair(g, spec, ground, name, show_map):
    x, z, a, b, adjust, L = spec
    cx, cz = x - adjust * b, z + adjust * a
    y = ground.at(cx, cz)
    p = frame(atan2(b, a), (cx, cz, 0))
    n = round(L / 0.298)
    h = 0.153
    bottom = y - n * h - 0.21
    r = 1.135
    footprint = sh.Polygon(
        [p(d, t, 0)[:2] for d, t in ((0, -r), (L, -r), (L, r), (0, r))]
    )
    ground.cut(footprint, bottom)
    for i in range(n):
        low, high = L * i / n, L * (i + 1) / n
        top = y + 0.076 - i * h
        g.quad(
            p(low, -r, top), p(low, r, top), p(high, r, top), p(high, -r, top), TREAD
        )
        g.quad(
            p(high, -r, top),
            p(high, r, top),
            p(high, r, top - h),
            p(high, -r, top - h),
            WALL,
        )
        g.beam(p(high, -r, top + 0.012), p(high, r, top + 0.012), 0.029, STONE, CLOSE)
    for k in (-1, 1):
        t = k * r
        block(
            g,
            p,
            -0.07,
            L + 0.12,
            t - 0.14,
            t + 0.14,
            bottom - 0.04,
            y + 0.195,
            WALL,
            FAR,
            STONE,
        )
        block(
            g,
            p,
            -0.09,
            L + 0.127,
            t - 0.158,
            t + 0.158,
            y + 0.178,
            y + 0.251,
            CREAM,
            MID,
        )
        g.beam(
            p(0.05, t - k * 0.19, y + 0.915),
            p(L - 0.25, t - k * 0.19, y + 0.915 - (n - 1) * h),
            0.058,
            BRASS,
            MID,
        )
        for d in np.linspace(0.08, L, 5):
            g.beam(p(d, t, y + 0.2), p(d, t, y + 1.31), 0.064, FONTE, MID)
            g.beam(
                p(d, t, y + 0.914 - d * 0.5),
                p(d, t - k * 0.19, y + 0.914 - d * 0.5),
                0.041,
                FONTE,
                CLOSE,
            )
        for u in (0.38, 1.09, 1.24):
            g.beam(p(0, t, y + u), p(L, t, y + u), 0.063, FONTE, MID)
        for d in np.linspace(0.15, L - 0.1, round(L * 5)):
            g.beam(p(d, t, y + 0.39), p(d, t, y + 1.16), 0.026, FONTE, CLOSE)
    block(g, p, L - 0.137, L + 0.142, -r, r, bottom - 0.01, y + 0.218, WALL, FAR, STONE)
    # The access is not a tunnel. Shadow closes the deepest end of the stairs.
    g.wall(
        p(L - 0.15, -r, bottom)[:2],
        p(L - 0.15, r, bottom)[:2],
        bottom + 0.028,
        y - 0.66,
        SHADE,
        FAR,
    )
    for u in (0.39, 1.1, 1.24):
        g.beam(p(L, -r, y + u), p(L, r, y + u), 0.063, FONTE, MID)
    for t in np.linspace(-r, r, 14):
        g.beam(p(L, t, y + 0.39), p(L, t, y + 1.16), 0.026, FONTE, CLOSE)
    sign(g, p, y)
    if show_map:
        area_map(g, p, L, y, name)
