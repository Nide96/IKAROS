"""Individual road crossings, dimensioned from AFGC sections and IGN profiles.

The two ends of the bridge axes are approximate bank tie-ins. Pier stations
are set from the clear spans rather than dividing the axis into equal parts.
See docs/v76 for surveys, photographs and interpretation of the end bays.
"""

from itertools import pairwise
from math import cos, pi, sin

import numpy as np
from paris_bridge_mesh import (
    BASE,
    BED,
    BLUE,
    BOTH,
    BRASS,
    CAST,
    CLOUD,
    COPPER,
    FACING,
    GREEN,
    IVORY,
    TIN,
    VERDIGRIS,
    Bridge,
    cuts,
    masonry,
    offset,
    strip,
)
from paris_halles_mesh import CLOSE, FAR, LIME, MID, STONE, WARM
from paris_industrial import lathe, loft


def stone_crossings():
    g = Bridge(
        "change",
        (4194, -5),
        (4153, 97),
        30,
        [
            (-3, 9.12),
            (5, 9.04),
            (16, 8.78),
            (36, 9.12),
            (57, 9.29),
            (77, 9.09),
            (96, 8.73),
            (114, 8.76),
        ],
    )
    posts = masonry(g, [31] * 3, [4.44, 4.73, 4.44], 4.7, 6, emblem="N")
    g.lamps([4, *posts, 106])
    yield g

    g = Bridge(
        "michel",
        (4027, 318),
        (3993, 365),
        30,
        [
            (-3, 8.03),
            (4, 8.05),
            (14, 8.13),
            (31, 8.39),
            (44, 8.25),
            (54, 8.16),
            (62, 8.29),
        ],
    )
    posts = masonry(g, [17] * 3, [4.8, 5.08, 4.8], 3.18, 6, emblem="N")
    g.lamps([2.5, *posts, 55])
    yield g

    g = Bridge(
        "petit",
        (4187, 415),
        (4175, 445),
        20,
        [(-3, 8.9), (5, 9.04), (17, 9.29), (28, 9.17), (36, 9.08)],
    )
    masonry(g, [32], [3.2], 0, 4, shape="circle", mat=WARM)
    g.lamps([2, 30])
    yield g

    g = Bridge(
        "philippe",
        (4757, 327),
        (4698, 421),
        15.2,
        [
            (-4, 8.25),
            (6, 8.33),
            (19, 8.68),
            (43, 9.05),
            (56, 9.18),
            (74, 8.98),
            (101, 8.54),
            (115, 8.34),
        ],
    )
    posts = masonry(
        g, [30, 32, 30], [4.07, 4.44, 4.07], 4.25, 2.6, style="baluster", emblem="eye"
    )
    g.lamps([5, *posts, 106])
    yield g

    g = Bridge(
        "archeveche",
        (4530, 596),
        (4504, 659),
        11,
        [
            (-3, 7.77),
            (12, 7.86),
            (28, 8.07),
            (40, 8.1),
            (53, 7.95),
            (64, 7.75),
            (72, 7.5),
        ],
    )
    posts = masonry(g, [15, 17, 15], [2.65, 2.95, 2.65], 3.1, 2, "wall", "circle", 1.56)
    g.lamps([*posts])
    yield g

    g = Bridge(
        "marie",
        (4971, 444),
        (4920, 536),
        22.6,
        [
            (-3, 10.05),
            (6, 10.04),
            (22, 10.75),
            (38, 11.23),
            (50, 11.31),
            (68, 10.97),
            (84, 10.47),
            (98, 9.97),
            (109, 9.86),
        ],
    )
    posts = masonry(
        g,
        [14, 15.2, 17.8, 15.8, 14],
        [6.36, 6.83, 7.65, 6.92, 6.02],
        4.02,
        4,
        "wall",
        "ellipse",
        1.95,
        mat=WARM,
        cutwater="point",
        center=49.6,
    )
    for x in posts:
        for s in BOTH:
            niche(g, x, s)
    g.lamps([3.5, *posts, 98], height=4.3)
    yield g

    g = Bridge(
        "austerlitz",
        (5641, 1314),
        (5507, 1428),
        30,
        [
            (-4, 10.16),
            (9, 10.23),
            (42, 10.69),
            (71, 11.02),
            (90, 11.19),
            (135, 10.73),
            (156, 10.6),
            (180, 10.22),
        ],
    )
    posts = masonry(
        g,
        [32] * 5,
        [4] * 5,
        3.43,
        5,
        shape="circle",
        drop=1.84,
        mat=(21, (190, 166, 148)),
        face=(21, (211, 185, 158)),
        emblem="N",
    )
    g.lamps([3, *posts, 173])
    yield g

    g = Bridge(
        "carrousel",
        (3182, -318),
        (3126, -171),
        33,
        [
            (-3, 7.76),
            (7, 7.8),
            (21, 8.3),
            (43, 8.9),
            (69, 9.47),
            (83, 9.28),
            (109, 8.56),
            (134, 8.23),
            (147, 7.68),
            (161, 7.47),
        ],
    )
    # Two short towpath bays and slightly pointed projecting caps.
    # No solid retaining wall across the low quays.
    for a, b in [(4, 11.5), (143.5, 151)]:
        g.vault(a, b, 1.08, "circle", band=0.44)
    g.backwall(g.start, 4)
    g.backwall(151, g.end)
    g.backwall(11.5, 16)
    g.backwall(139, 143.5)
    for a, b, h in [(16, 52, 4.17), (56.5, 98.5, 4.76), (103, 139, 4.17)]:
        g.vault(a, b, h, "circle", drop=1.53)
    for x in [54.25, 100.75]:
        g.pier(x, 4.5, 3.48)
        for s in BOTH:
            z = s * g.w
            for sign in BOTH:
                g.tri(
                    (x + sign * 2.35, z - 0.13 * s, 3.45),
                    (x, z + s * 2.28, 3.45),
                    (x, z - 0.14 * s, 5.53),
                    WARM,
                    MID,
                )
    g.deck(FACING, 6, GREEN)
    g.lamps([12, 54.25, 100.75, 143], height=4.4)
    yield g


def niche(g, x, s):
    """Empty sculptural niches above the pointed cutwaters of Pont Marie."""
    z = s * (g.w + 0.21)
    y = g.h(x) - 4.5
    g.box(x - 1.48, z - 0.69, x + 1.48, z + 0.69, y - 0.38, y, STONE, MID)
    g.box(x - 1.09, z - 0.35, x + 1.09, z + 0.35, y, y + 3.75, BED, MID)
    for d in BOTH:
        u = x + d * 1.03
        lathe(
            g,
            u,
            z + 0.53 * s,
            [(y, 0.26), (y + 0.36, 0.18), (y + 3, 0.175), (y + 3.27, 0.28)],
            FACING,
            MID,
            8,
        )
    for a, b in pairwise(np.linspace(0, pi, 13)):

        def point(t, r):
            return x + r * cos(t), z + s * 0.64, y + 2.92 + r * sin(t)

        g.quad(point(a, 0.8), point(b, 0.8), point(b, 1.24), point(a, 1.24), STONE, MID)
    g.box(x - 1.49, z - 0.69, x + 1.49, z + 0.69, y + 3.93, y + 4.19, FACING, MID)
    for d in BOTH:
        g.tri(
            (x + d * 1.52, z + 0.69 * s, y + 4.19),
            (x, z + 0.69 * s, y + 4.19),
            (x, z + 0.69 * s, y + 4.75),
            WARM,
            MID,
        )


def mixed(g, a, b, width, rise, finish, style, bay):
    start, end = a - width - bay, b + width + bay
    g.backwall(g.start, start)
    g.backwall(end, g.end)
    left = g.vault(start, a - width, 3.8, drop=1.89)
    right = g.vault(b + width, end, 3.8, drop=1.89)
    y = g.iron(a, b, rise, finish, 10, style, panels=22, depth=0.84)
    for x, h in ((a - width / 2, left), (b + width / 2, right)):
        g.pier(x, width, max(1.38, min(y, h) - 0.24))
        for s in BOTH:
            v = s * (g.w + 0.03)
            for i in range(1, 9):
                t = 1.06 + (g.h(x) - 1.51) * i / 10
                g.box(
                    x - width * 0.5,
                    v - 0.16,
                    x + width * 0.5,
                    v + 0.16,
                    t,
                    t + 0.095,
                    WARM,
                    MID,
                )
            g.box(
                x - width * 0.56,
                v - 0.38,
                x + width * 0.56,
                v + 0.38,
                g.h(x) - 0.65,
                g.h(x) - 0.24,
                FACING,
                MID,
            )
    g.deck(finish, 4, finish, "cross")
    g.lamps([a - width / 2, b + width / 2])


def iron_crossings():
    g = Bridge(
        "notre-dame",
        (4325, 60),
        (4288, 158),
        20,
        [
            (-4, 9.74),
            (4, 9.61),
            (18, 9.93),
            (34, 10.32),
            (53, 10.49),
            (72, 10.36),
            (91, 10.09),
            (104, 9.88),
            (109, 9.79),
        ],
    )
    mixed(g, g.mid - 30, g.mid + 30, 4.7, 5.75, VERDIGRIS, "curved", 17.1)
    yield g

    g = Bridge("sully-d", (5231, 717), (5142, 755), 20)
    mixed(g, g.mid - 21, g.mid + 21, 6.6, 4.48, GREEN, "posts", 15)
    yield g

    g = Bridge("sully-g", (5060, 793), (4922, 857), 20)
    # The last 16 m in the survey clear the lower bank road.
    for a, b in [(0, 46), (51.4, 100.4), (105.8, 151.8)]:
        g.iron(a, b, 4.41, VERDIGRIS, 9, panels=18)
    for x in (48.7, 103.1):
        g.pier(x, 5.4, 2.25)
    g.backwall(-4, 0)
    g.backwall(151.8, 155)
    g.backwall(165, g.end)
    g.deck(VERDIGRIS, 4, GREEN, "cross")
    g.lamps([1, 48.7, 103.1, 153])
    yield g

    g = Bridge("arcole", (4475, 136), (4430, 226), 20)
    a, b = g.mid - 40, g.mid + 40
    g.backwall(g.start, a)
    g.backwall(b, g.end)
    g.iron(a, b, 4.68, CAST, 14, "x", depth=0.61, panels=26)
    g.deck(CAST, 4, CAST, "cross")
    g.lamps([a, b])
    for s in BOTH:
        for x in (a, b):
            y = g.h(x)
            v = s * g.w
            g.box(x - 1.42, v - 0.44, x + 1.42, v + 0.44, y - 1.58, y + 1.13, FACING)
            g.box(x - 1.55, v - 0.59, x + 1.55, v + 0.59, y + 1.13, y + 1.37, LIME, MID)
    yield g

    g = Bridge(
        "double",
        (4298, 491),
        (4281, 525),
        20,
        [
            (-3, 8.48),
            (4, 8.21),
            (12, 8.4),
            (20, 8.43),
            (30, 8.44),
            (35, 8.65),
            (41, 8.89),
        ],
    )
    a, b = g.mid - 15.5, g.mid + 15.5
    g.backwall(g.start, a)
    g.backwall(b, g.end)
    g.iron(a, b, 2.83, COPPER, 2, panels=28, depth=0.47)
    g.deck(COPPER, 0, COPPER, "cross", surface=(41, (167, 142, 121)))
    # Copper cladding and riveted band, independent of the iron core.
    for s in BOTH:
        for x in cuts(a, b, 0.72):
            y = g.h(x) - 0.54 - 2.83 * ((x - g.mid) / 15.5) ** 2
            z = s * (g.w - 0.02)
            g.box(
                x - 0.04, z - 0.07, x + 0.04, z + 0.07, y - 0.34, y - 0.26, BRASS, CLOSE
            )
    yield g

    g = Bridge("louis", (4575, 502), (4640, 482), 16)
    g.deck(TIN, 3.5, CLOUD, surface=(41, (147, 144, 135)))
    for s in BOTH:
        g.edge(g.start, g.end, s * 6.37, 1.43, -1.92, -0.52, BLUE)
        g.edge(g.start, g.end, s * 6.37, 1.53, -2.0, -1.89, CAST)
    for x in cuts(g.start, g.end, 3.4):
        g.beam(
            (x, -7.43, g.h(x) - 0.73),
            (x, 7.43, g.h(x) - 0.73),
            0.16,
            CAST,
            MID,
            depth=0.42,
        )
    g.backwall(g.start, g.mid - 33.5)
    g.backwall(g.mid + 33.5, g.end)
    yield g


def steel_crossings():
    g = Bridge(
        "gaulle",
        (5875, 1567),
        (5711, 1697),
        31.6,
        [
            (-3, 9.97),
            (5, 10.22),
            (22, 10.7),
            (58, 10.93),
            (92, 11.02),
            (138, 10.88),
            (166, 10.99),
            (197, 10.76),
            (214, 10.39),
        ],
    )
    g.deck(IVORY, 5, TIN)

    # Continuous convex wing across the width, with longitudinal box girders.
    def belly(x, z):
        return g.h(x) - 0.54 - 1.6 * (1 - (z / g.w) ** 2)

    for l, r in pairwise(g.xs()):
        for a, b in pairwise(np.linspace(-g.w, g.w, 17)):
            g.quad(
                (l, b, belly(l, b)),
                (l, a, belly(l, a)),
                (r, a, belly(r, a)),
                (r, b, belly(r, b)),
                CLOUD,
            )
    for s in BOTH:
        g.edge(g.start, g.end, s * 7.9, 1.34, -1.89, -0.53, IVORY)
    for x in (g.mid - 35.5, g.mid + 48.5):
        g.box(x - 1.67, -8.65, x + 1.67, 8.65, -1.0, 4.93, BASE, cap=FACING)
        for s in BOTH:
            v = s * 7.65
            lathe(
                g,
                x,
                v,
                [(-1, 1.84), (0.63, 1.82), (4.9, 1.62), (5.0, 1.62)],
                WARM,
                FAR,
                12,
                True,
            )
            rim = []
            for theta in np.linspace(0, 2 * pi, 16)[:-1]:
                a, b = cos(theta), sin(theta)
                u, z = x + 3.68 * a, v + 3.74 * b
                tip = (u, z, belly(u, z) - 0.06 if abs(z - v) > 0.88 else g.h(u) - 1.9)
                rim.append(tip)
                g.beam(
                    (x + 1.01 * a, v + 1.01 * b, 4.91), tip, 0.23, TIN, FAR, depth=0.24
                )
            g.strips(rim + [rim[0]], 0.28, CLOUD, FAR, 0.33)
    yield g

    for name, a, b, width, lanes, walk, supports, shade in [
        (
            "garigliano",
            (-1683, 1872),
            (-1511, 1993),
            26,
            6,
            3.5,
            [58.7, 151.7],
            VERDIGRIS,
        ),
        (
            "grenelle",
            (-805, 644),
            (-643, 802),
            30,
            7,
            4,
            [15.3, 100.3, 120.3, 205.3],
            GREEN,
        ),
    ]:
        g = Bridge(name, a, b, width)
        g.deck(shade, walk, TIN)
        gar = name == "garigliano"

        def low(x, supports=supports, g=g, gar=gar):
            d = min(abs(x - q) for q in supports)
            return (
                g.h(x)
                - (2.52 if gar else 2.21)
                - (1.78 if gar else 0.92) * max(0.0, 1 - d / 30) ** 2
            )

        stations = sorted(set(g.xs() + list(cuts(g.start, g.end, 4)) + supports))
        for z in np.linspace(-g.w + 1.61, g.w - 1.61, lanes):
            strip(g, stations, z - 0.134, z + 0.134, low, offset(g.h, -0.51), shade)
            strip(
                g,
                stations,
                z - 0.42,
                z + 0.42,
                lambda x: low(x) - 0.04,
                lambda x: low(x) + 0.11,
                shade,
                MID,
            )
        for x in cuts(g.start, g.end, 5.61):
            z = g.w - 1.68
            g.beam(
                (x, -z, g.h(x) - 0.98),
                (x, z, g.h(x) - 0.98),
                0.23,
                shade,
                MID,
                depth=1.1,
            )
        for x in supports:
            h = low(x)
            for s in BOTH:
                # Broad piers flare in both directions. The island passage
                # at Grenelle and the roadway behind it remain unobstructed.
                z = s * g.w * 0.51

                def ring(y, rx, rz, x=x, z=z):
                    return [
                        (x + dx * rx, z + dz * rz, y)
                        for dx, dz in ((1, 1), (-1, 1), (-1, -1), (1, -1))
                    ]

                loft(
                    g,
                    [
                        ring(-1, 1.76, 2.38),
                        ring(0.83, 1.7, 2.43),
                        ring(h - 0.25, 2.22, 4.44),
                        ring(h, 2.27, 4.5),
                    ],
                    (21, (172, 168, 155)),
                    FAR,
                    cap=True,
                )
            z = g.w - 1.4
            g.beam(
                (x, -z, h - 0.15),
                (x, z, h - 0.15),
                3.7,
                BASE,
                FAR,
                depth=0.54,
                ends=True,
            )
        for x in cuts(g.start + 4, g.end - 4, 36):
            for sign in BOTH:
                z = sign * (g.w - walk + 0.47)
                y = g.h(x)
                p = [
                    (x, z, y + 0.12),
                    (x, z, y + 5.23),
                    (x, z - sign * 0.51, y + 6.6),
                    (x, z - sign * 2.35, y + 7.61),
                ]
                g.strips(p, 0.139, TIN, MID)
                g.beam(
                    p[-1],
                    (x, z - sign * 3.4, y + 7.68),
                    0.38,
                    CLOUD,
                    MID,
                    depth=0.15,
                    ends=True,
                )
        yield g
