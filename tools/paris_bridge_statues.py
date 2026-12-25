"""Architectural profiles and sculpted landmarks on the Seine, in metres."""

from math import cos, pi, sin

import numpy as np
from paris_bridge_mesh import BOTH, FACING, Bridge, masonry
from paris_figures import (
    CHALK,
    FOLD,
    STONE,
    curved,
    drape,
    feather,
    folds,
    garment,
    hand,
    laurel,
    leaf,
    line,
    portrait,
    pose,
    sandal,
    swell,
)
from paris_halles_mesh import CLOSE, FAR, LIME, MID, WARM
from paris_industrial import lathe, loft


def face(g, p, x, z, y, w, style, turn=0):
    # A simple, recessed core persists beyond the near face and hair.
    swell(g, p, (x, z - 0.14 * w, y), (0.74 * w, 0.78 * w, 1.05 * w), FOLD, FAR, 9, 6)
    portrait(
        g,
        p,
        (x, z, y),
        w,
        STONE,
        FOLD,
        style,
        turn=turn,
        nod=-0.074,
        reach=CLOSE,
        small=True,
    )


def genevieve(g, x, z, base):
    """Tall mantle enclosing a child with the small ship of Paris, facing upstream."""

    def p(i, v, h):
        return x - i, z - v, base + h

    garment(
        g,
        p,
        [
            (0, 0, 0, 0.76, 0.62, 0.07, 0),
            (0.46, 0, 0.0, 0.76, 0.59, 0.08, 0.05),
            (2.18, 0, 0, 0.73, 0.53, 0.053, 0.17),
            (3.68, 0, 0, 0.67, 0.48, 0.06, 0.24),
            (4.28, 0, 0, 0.58, 0.395, 0.06, 0.44),
            (4.55, 0, 0.016, 0.32, 0.28, 0.05, 0.64),
            (4.91, 0, 0.04, 0.18, 0.2, 0.04, 0.84),
        ],
        STONE,
        FAR,
        28,
        8,
    )
    face(g, p, -0.014, 0.198, 4.984, 0.267, "virgin", -0.096)
    # Continuous hood and two long front folds.
    rings = []
    for h, r, d, a in [
        (2.6, 0.396, 0.44, 0.7),
        (4.29, 0.34, 0.28, 0.94),
        (4.8, 0.29, 0.26, 0.88),
        (5.19, 0.264, 0.216, 0.87),
        (5.33, 0.217, 0.22, 0.46),
        (5.421, 0.045, 0.18, 0),
    ]:
        rings.append(
            [
                p(r * sin(t), d + 0.314 * cos(t), h)
                for t in np.linspace(a, 2 * pi - a, 16)
            ]
        )
    loft(g, rings, FOLD, FAR, closed=False)
    for s in BOTH:
        curved(
            g,
            p,
            [
                (0.57 * s, 0.04, 4.18),
                (0.586 * s, 0.22, 3.54),
                (0.49 * s, 0.414, 2.95),
                (0.382 * s, 0.68, 2.61),
                (0.342 * s, 0.714, 2.47),
            ],
            [0.115, 0.131, 0.109, 0.081, 0.047],
            STONE,
            FAR,
        )
        curved(
            g,
            p,
            [
                (0.31 * s, 0.36, 4.19),
                (0.316 * s, 0.443, 3.24),
                (0.48 * s, 0.416, 1.55),
                (0.41 * s, 0.536, 0.06),
            ],
            [0.061, 0.071, 0.068, 0.096],
            FOLD,
            MID,
        )
        line(
            g,
            p,
            [
                (0.118 * s, 0.742, 0.139),
                (0.126 * s, 0.69, 0.848),
                (0.143 * s, 0.67, 1.16),
            ],
            [0.075, 0.111, 0.149],
            STONE,
            FAR,
        )
        swell(g, p, (0.12 * s, 0.816, 0.082), (0.097, 0.181, 0.085), STONE, FAR)
    garment(
        g,
        p,
        [
            (0.82, 0, 0.65, 0.235, 0.217, 0.19, 0.3),
            (1.2, 0.03, 0.69, 0.315, 0.23, 0.103, 0.2),
            (1.72, 0.0, 0.692, 0.261, 0.227, 0.08, 0.21),
            (2.18, -0.014, 0.677, 0.341, 0.19, 0.1, 0.11),
            (2.34, -0.014, 0.68, 0.141, 0.129, 0.03, 0.01),
        ],
        CHALK,
        FAR,
        18,
        6,
    )
    face(g, p, -0.047, 0.72, 2.537, 0.212, "child", -0.15)
    for s in BOTH:
        curved(
            g,
            p,
            [
                (0.261 * s, 0.683, 2.14),
                (0.345 * s, 0.883, 1.82),
                (0.16 * s, 0.984, 1.93),
                (0.018 * s, 1.022, 1.98),
            ],
            [0.098, 0.094, 0.069, 0.042],
            STONE,
            MID,
        )
    line(
        g,
        p,
        [(-0.24, 1, 1.957), (0, 1.04, 1.93), (0.25, 1, 1.963)],
        [0.017, 0.09, 0.028],
        FOLD,
        MID,
    )
    line(g, p, [(0, 1.064, 1.925), (0, 1.064, 2.301)], 0.021, CHALK, CLOSE)
    for s in BOTH:
        g.tri(
            p(0, 1.061, 2.29),
            p(0.18 * s, 1.042, 2.034),
            p(0, 1.093, 2.034),
            CHALK,
            CLOSE,
        )


def tournelle():
    g = Bridge(
        "tournelle",
        (4833, 679),
        (4770, 785),
        23,
        [
            (-3, 9.52),
            (8, 9.71),
            (24, 10.04),
            (43, 10.43),
            (62, 10.78),
            (75, 10.57),
            (96, 10.08),
            (110, 9.71),
            (122, 9.34),
            (127, 9.18),
        ],
    )
    g.backwall(-3, 3.75)
    g.vault(3.75, 14.75, 4.72, drop=1.81)
    # Three broad longitudinal barrels. Two galleries between them
    # continue under the stone skin up to the underside of the deck.
    for offset in (-8.32, 0, 8.32):
        g.vault(
            23.25, 97.25, 7, "circle", drop=1.62, offset=offset, width=6.14, band=0.82
        )
    g.vault(105.75, 118.25, 4.32, drop=1.79)
    g.backwall(118.25, g.end)
    for x in (19, 101.5):
        g.pier(x, 8.5, 2.23, "point")
    g.deck(FACING, 4, FACING, "wall")
    for s in BOTH:
        for x in np.linspace(1, 121, 98):
            v = s * g.w
            y = g.h(x)
            g.box(x - 0.17, v - 0.31, x + 0.17, v + 0.31, y - 0.88, y - 0.41, WARM, MID)
    # Cloud returns at s=100.5..102.5, offset -18.4..-15.9, top +30.45.
    # Join the stem continuously to the upstream cutwater. The two
    # buttresses frame actual openings rather than a solid extrusion.
    x = 101.5

    def rim(y, w, back, front):
        return [
            (x + dx, z, y)
            for dx, z in [
                (-w, back),
                (-w, front + 0.51),
                (-0.74 * w, front),
                (0.74 * w, front),
                (w, front + 0.51),
                (w, back),
            ]
        ]

    loft(
        g,
        [
            rim(-1, 4.24, -10.51, -18.68),
            rim(2.4, 4.11, -10.51, -18.62),
            rim(10.47, 3.43, -10.8, -18.42),
            rim(11.12, 3.46, -10.8, -18.4),
        ],
        FACING,
        FAR,
        cap=True,
    )
    loft(
        g,
        [
            rim(10.92, 1.57, -13.35, -18.57),
            rim(14.55, 1.52, -13.5, -18.56),
            rim(18.35, 1.25, -15.58, -18.51),
            rim(20.64, 0.92, -16.13, -18.48),
            rim(25.01, 0.795, -16.64, -18.41),
        ],
        FACING,
        FAR,
        cap=True,
    )
    for s in BOTH:
        a = x + 2.7 * s
        g.box(a - 0.33, -15.91, a + 0.33, -13.62, 11.0, 15.74, WARM)
        g.beam(
            (a, -14.75, 15.46),
            (x + 1.06 * s, -15.16, 18.48),
            0.82,
            FACING,
            FAR,
            depth=1.82,
        )
    g.box(x - 0.88, -18.52, x + 0.88, -16.63, 24.76, 25.015, LIME, MID)
    genevieve(g, x, -17.35, 25.01)
    return g


def mantle(g, p, sea):
    """The knee lifts the robe diagonally over the projecting foot."""
    dx = 0.59 if sea else -0.12
    drape(
        g,
        p,
        [
            ((-0.51, 0.81, 2.52), (0.49, 0.81, 2.47), 0.13, 0.027, 0.41),
            ((-0.77, 0.93, 2.19), (0.76, 1.0, 2.08), 0.44, 0.059, 0.84),
            ((-0.84, 1.193, 1.9), (0.86, 1.29, 1.78), 0.61, 0.062, 1.13),
            ((-0.82, 1.28, 1.53), (0.87, 1.45, 1.44), 0.57, 0.087, 1.88),
            ((-0.76, 1.18, 1.21), (0.68 + 0.33 * dx, 1.57, 0.911), 0.59, 0.096, 2.5),
            (
                (-0.69, 1.34, 0.66),
                (0.58 + 0.33 * dx, 1.72, 0.68 if sea else 0.98),
                0.45,
                0.065,
                2.91,
            ),
            (
                (-0.57, 1.42, 0.41),
                (0.56 + 0.31 * dx, 1.83, 0.77 if sea else 0.88),
                0.35,
                0.052,
                3.8,
            ),
        ],
        STONE,
        MID,
        33,
        6,
        0.034,
    )
    for k in range(5):
        x = -0.12 + 0.053 * k
        curved(
            g,
            p,
            [
                (x, 1.69, 2.218 - 0.098 * k),
                (x + 0.11, 1.88, 1.868 - 0.14 * k),
                (0.19 + 0.49 * dx, 1.904, 1.64 - 0.137 * k),
                (0.434 + 0.33 * dx, 1.72, 1.55 - 0.122 * k),
                (0.67, 1.42, 1.26 - 0.08 * k),
            ],
            [0.021, 0.036, 0.055, 0.041, 0.016],
            CHALK,
            CLOSE,
            5,
        )
    # Short folds converge from the shoulder to the belt.
    for s in BOTH:
        folds(
            g,
            p,
            [
                [
                    (s * (0.14 + 0.069 * i), 0.71 + 0.035 * i, 3.38 + 0.015 * i),
                    (
                        s * (0.051 + 0.068 * i),
                        0.874 + 0.031 * cos(i * pi),
                        3.181 - 0.048 * i,
                    ),
                    (
                        s * (0.025 + 0.086 * i),
                        0.897 + 0.047 * cos(i * pi),
                        2.93 - 0.042 * i,
                    ),
                    (
                        s * (0.071 + 0.073 * i),
                        0.867 + 0.033 * cos(i * pi),
                        2.61 - 0.016 * i,
                    ),
                ]
                for i in range(7)
            ],
            STONE,
            MID,
            2,
        )
        drape(
            g,
            p,
            [
                ((s * 0.29, 0.52, 3.41), (s * 0.51, 0.42, 3.38), 0.16, 0.024, 0.1),
                ((s * 0.42, 0.865, 3.23), (s * 0.96, 0.61, 3.18), 0.137, 0.041, 0.47),
                ((s * 0.68, 0.95, 2.81), (s * 1.12, 0.73, 3.056), 0.13, 0.05, 0.77),
                ((s * 0.63, 0.89, 2.62), (s * 1.17, 0.57, 2.815), 0.071, 0.067, 1.2),
            ],
            FOLD,
            MID,
            16,
            3,
            0.023,
        )
        drape(
            g,
            p,
            [
                ((s * 0.52, 0.381, 3.37), (s * 0.65, 0.22, 3.27), 0.065, 0.024, 0.3),
                ((s * 0.73, 0.62, 2.28), (s * 1.22, 0.44, 2.83), 0.086, 0.092, 0.44),
                ((s * 0.62, 1.286, 1.95), (s * 1.28, 0.616, 1.42), 0.095, 0.128, 0.84),
                ((s * 0.76, 1.2, 1.53), (s * 1.17, 0.61, 0.78), 0.065, 0.082, 1.2),
                ((s * 0.59, 0.94, 0.096), (s * 1.13, 0.713, 0.566), 0.06, 0.091, 1.71),
            ],
            FOLD,
            MID,
            18,
            4,
            0.037,
        )
    for i in range(3):
        curved(
            g,
            p,
            [
                (-0.39, 0.76, 3.355),
                (-0.21, 0.872, 3.15 - 0.094 * i),
                (0, 0.931, 3.08 - 0.109 * i),
                (0.21, 0.89, 3.19 - 0.076 * i),
                (0.49, 0.63, 3.38),
            ],
            [0.024, 0.038, 0.045, 0.033, 0.013],
            CHALK,
            CLOSE,
            5,
        )
    curved(
        g,
        p,
        [
            (-0.594, 0.686, 2.4),
            (-0.33, 0.973, 2.45),
            (0, 0.99, 2.52),
            (0.262, 0.954, 2.44),
            (0.5, 0.71, 2.36),
        ],
        [0.051, 0.063, 0.071, 0.061, 0.051],
        FOLD,
        MID,
    )


def victory(g, x, side, base):
    """Maritime and land Victories sit on opposite sides of the middle pier."""
    sea = side > 0

    def p(i, v, h):
        return x + i * side, side * (g.w + 0.14 + v), base + h

    # Two courses lift the allegory above the rounded cutwater.
    for lo, hi, w in [(-0.22, 0.055, 1.91), (0.045, 0.15, 1.79)]:
        rings = [
            [
                p(w * cos(a), w * 0.949 * sin(a) - 0.11, h)
                for a in np.linspace(0, pi, 15)
            ]
            for h in (lo, hi)
        ]
        loft(g, rings, FACING, FAR, cap=True)
    garment(
        g,
        p,
        [
            (0.14, 0.08, 0.51, 0.73, 0.68, 0.12, 0.1),
            (0.62, 0.06, 0.64, 0.76, 0.68, 0.158, 0.2),
            (1.51, -0.09, 0.76, 0.84, 0.83, 0.135, 0.39),
            (1.85, -0.13, 0.68, 0.78, 0.87, 0.108, 0.82),
            (2.43, 0, 0.4, 0.51, 0.51, 0.091, 0.67),
            (3.1, -0.03, 0.37, 0.659, 0.455, 0.12, 0.29),
            (3.4, 0.01, 0.32, 0.6, 0.35, 0.094, 0.2),
            (3.54, 0.02, 0.34, 0.21, 0.23, 0.053, 0.5),
            (3.81, 0.06, 0.37, 0.183, 0.192, 0, 0),
        ],
        STONE,
        FAR,
        26,
        8,
    )
    turn = 0.76 if sea else -0.54
    face(g, p, 0.041, 0.44, 3.98, 0.33, "wavy", turn)
    laurel(g, pose(p, (0.041, 0.44, 3.98), 0.333, turn=turn, nod=-0.074), FOLD)
    mantle(g, p, sea)
    curved(
        g,
        p,
        [
            (-0.34, 1.1, 1.84),
            (-0.286, 1.52, 1.66),
            (-0.311, 1.46, 0.63),
            (-0.28, 1.52, 0.23),
        ],
        [0.26, 0.254, 0.166, 0.11],
        FOLD,
        FAR,
    )
    sandal(g, p, (-0.28, 1.48, 0.154), 0.475, STONE, -0.14)
    if sea:
        curved(
            g,
            p,
            [
                (0.365, 0.77, 1.81),
                (-0.079, 1.586, 1.94),
                (0.24, 1.641, 1.25),
                (0.609, 1.807, 0.786),
            ],
            [0.31, 0.291, 0.212, 0.133],
            FOLD,
            FAR,
        )
        sandal(
            g, pose(p, (0.597, 1.795, 0.679), nod=0.55), (0, 0, 0), 0.508, STONE, 0.48
        )
    else:
        curved(
            g,
            p,
            [
                (0.398, 1.07, 1.83),
                (0.465, 1.51, 1.74),
                (0.417, 1.596, 0.79),
                (0.47, 1.748, 0.28),
            ],
            [0.29, 0.253, 0.165, 0.118],
            STONE,
            FAR,
        )
        sandal(g, p, (0.466, 1.73, 0.145), 0.513, STONE, 0.2)
    for s in BOTH:
        wrist, tip = (
            ((-1.046, 1.167, 1.823), (-1.06, 1.19, 1.55))
            if s < 0 and sea
            else (
                ((0.65, 1.178, 2.25), (0.524, 1.31, 2.055))
                if sea
                else (
                    ((-0.34, 1.43, 2.16), (-0.104, 1.52, 2.23))
                    if s < 0
                    else ((0.941, 1.12, 1.84), (0.96, 1.16, 1.56))
                )
            )
        )
        curved(
            g,
            p,
            [
                (s * 0.535, 0.364, 3.257),
                (s * 0.943, 0.76, 3.006),
                (s * 1.014, 0.914, 2.753 if s > 0 else 2.56),
                wrist,
            ],
            [0.19, 0.197, 0.159, 0.112],
            STONE,
            FAR,
        )
        hand(
            g,
            p,
            wrist,
            tip,
            (0.11, 0, 0) if abs(tip[0] - wrist[0]) < 0.16 else (0, 0, 0.117),
            STONE,
            CLOSE,
            thumb=-s,
            grip=0.52,
        )
        swell(g, p, (s * 1.03, -0.084, 2.794), (0.569, 0.288, 1.18), FOLD, FAR)
        for j in range(7):
            f = j / 6
            feather(
                g,
                p,
                [
                    (s * 0.49, 0.04, 3.04),
                    (s * (0.65 + 0.54 * f), 0.22, 3.75 - 0.69 * f),
                    (s * (1.21 + 0.21 * f), 0.21, 3.78 - 1.11 * f),
                    (s * (1.46 + 0.21 * f), 0.13, 3.43 - 2.02 * f),
                    (s * (1.58 + 0.1 * f), 0.22, 3.15 - 2.58 * f),
                ],
                0.156,
                CHALK if j % 2 else STONE,
                MID,
            )
    if sea:
        line(
            g,
            p,
            [(-1.36, 1.23, 0.17), (-1.057, 1.23, 1.75), (-0.853, 1.17, 3.1)],
            0.067,
            FOLD,
            MID,
        )
        for i in range(9):
            b = -0.982 + 0.019 * i
            k = 2.046 + 0.108 * i
            leaf(
                g,
                p,
                (b, 1.178, k),
                (b - 0.234 + 0.457 * (i % 2), 1.211, k + 0.26),
                0.086,
                STONE,
                CLOSE,
            )
        for s in BOTH:
            a, b, _ = p(s * 1.305, 0.639, 0.0)
            lathe(
                g,
                a,
                b,
                [
                    (base + h, r)
                    for h, r in (
                        (0.17, 0.13),
                        (0.67, 0.347),
                        (1.25, 0.39),
                        (1.58, 0.257),
                        (1.72, 0.23),
                        (1.98, 0.375),
                        (2.14, 0.45),
                    )
                ],
                STONE,
                MID,
                10,
                True,
            )
            for h in (0.56, 0.946, 1.32):
                lathe(
                    g,
                    a,
                    b,
                    [(base + h, 0.403), (base + h + 0.06, 0.408)],
                    FOLD,
                    CLOSE,
                    10,
                )
            curled = [
                (s * 1.33, 0.879, 1.737),
                (s * 1.551, 0.91, 2.264),
                (s * 1.7, 0.944, 2.22),
                (s * 1.674, 0.972, 2.102),
                (s * 1.619, 0.986, 2.12),
            ]
            curved(g, p, curled, [0.139, 0.138, 0.119, 0.079, 0.049], FOLD, MID)
    else:
        line(
            g,
            p,
            [(-1.39, 1.3, 0.43), (-0.7, 1.34, 0.42), (1.32, 1.34, 0.43)],
            [0.31, 0.211, 0.174],
            FOLD,
            MID,
            10,
            True,
        )
        for u, w in [(-1.41, 0.318), (-0.97, 0.279), (0.963, 0.204), (1.282, 0.218)]:
            line(
                g,
                p,
                [(u, 1.31, 0.43), (u + 0.078, 1.31, 0.43)],
                w,
                STONE,
                MID,
                10,
                True,
            )
        line(
            g,
            p,
            [(-1.415, 1.31, 0.43), (-1.431, 1.31, 0.43)],
            0.205,
            (44, (99, 94, 84), 227),
            CLOSE,
            10,
            True,
        )
        feather(
            g,
            p,
            [
                (0.06, 1.02, 1.2),
                (0.56, 1.09, 2.17),
                (1.031, 1.15, 3.11),
                (1.19, 1.16, 3.41),
            ],
            0.228,
            CHALK,
            MID,
        )


def trophy(g, x, s):
    """Relief, crossed standards and anchor at the outer cutwaters."""

    def p(i, v, h):
        return x + s * i, s * (g.w + v), h

    for k in BOTH:
        line(
            g,
            p,
            [(-k * 1.12, 0.25, 2.38), (k * 1.24, 0.23, 7.27)],
            0.087,
            FACING,
            MID,
            7,
            True,
        )
        curved(
            g,
            p,
            [
                (k * 1.21, 0.28, 6.99),
                (k * 1.16, 0.5, 5.83),
                (k * 1.22, 0.58, 4.52),
                (k * 0.72, 0.47, 3.83),
            ],
            [0.179, 0.257, 0.311, 0.111],
            FOLD,
            MID,
            7,
        )
        line(
            g,
            p,
            [
                (k * 1.33, 0.704, 6.97),
                (k * 1.354, 0.83, 6.02),
                (k * 1.295, 0.84, 5.69),
                (k * 1.116, 0.924, 5.61),
                (k * 0.91, 0.866, 6.65),
            ],
            0.052,
            STONE,
            CLOSE,
            5,
        )
        for i in range(5):
            point = (k * (0.121 + i * 0.103), 0.889, 6.239 + i * 0.112)
            leaf(
                g,
                p,
                point,
                (point[0] + k * 0.321, 0.896, point[2] + 0.16),
                0.104,
                STONE,
                CLOSE,
            )
    outline = [
        (-0.83, 6.012),
        (-0.49, 6.43),
        (0.49, 6.43),
        (0.83, 6.012),
        (0.83, 4.049),
        (0.48, 3.728),
        (-0.48, 3.728),
        (-0.83, 4.049),
    ]
    for r, t, a, b, material in [
        (0.99, 1.15, 0.011, 0.64, FOLD),
        (1.15, 1.0, 0.64, 0.8, CHALK),
        (0.97, 0.912, 0.78, 0.85, STONE),
    ]:
        loft(
            g,
            [
                [p(u * k, v, 5.09 + (h - 5.09) * k) for u, h in outline]
                for k, v in ((r, a), (t, b))
            ],
            material,
            MID,
            cap=True,
        )
    # A shallow mask set into the raised field of the shield.
    swell(g, p, (0, 0.883, 5.14), (0.436, 0.247, 0.577), FOLD, MID, 9, 6)
    swell(g, p, (0, 1.022, 5.061), (0.314, 0.21, 0.431), STONE, MID, 10, 7)
    for k in BOTH:
        line(
            g,
            p,
            [
                (0.039 * k, 1.224, 5.133),
                (0.146 * k, 1.232, 5.154),
                (0.234 * k, 1.176, 5.137),
            ],
            0.038,
            FOLD,
            CLOSE,
        )
        for j in range(3):
            u = k * (0.17 + 0.067 * j)
            curved(
                g,
                p,
                [
                    (0, 1.06, 5.53 + 0.065 * j),
                    (u, 1.154, 5.39 + 0.125 * j),
                    (k * 0.362, 1.136, 5.139 + 0.121 * j),
                    (k * 0.426, 1.011, 4.813 + 0.19 * j),
                ],
                [0.053, 0.076, 0.073, 0.021],
                FOLD,
                CLOSE,
                5,
            )
    line(
        g,
        p,
        [(0, 1.19, 5.16), (0, 1.31, 4.99), (0, 1.222, 4.931)],
        [0.046, 0.072, 0.074],
        CHALK,
        CLOSE,
    )
    if s > 0:
        for k in BOTH:
            curved(
                g,
                p,
                [(0, 1.15, 2.74), (0.63 * k, 1.107, 2.824), (1.037 * k, 1.054, 3.13)],
                [0.125, 0.106, 0.161],
                FOLD,
                MID,
            )
            g.tri(
                p(1.34 * k, 1.086, 3.426),
                p(0.713 * k, 1.117, 3.221),
                p(1.068 * k, 1.131, 2.972),
                STONE,
                MID,
            )
            for j in range(3):
                turn = [
                    p(
                        k * (0.808 + 0.34 * cos(t)),
                        0.89 - 0.098 * j,
                        3.24 + 0.375 * sin(t),
                    )
                    for t in np.linspace(0, 2 * pi, 16)
                ]
                g.strips(turn, 0.069, FOLD, CLOSE)
    for j in (-1, 0, 1):
        swell(
            g,
            p,
            (0.408 * j, 0.547, 3.271 - 0.339 * abs(j)),
            (0.349, 0.341, 0.358),
            FOLD,
            MID,
            9,
            5,
        )


def invalides():
    g = Bridge(
        "invalides",
        (1507, -810),
        (1510, -663),
        18,
        [
            (-5, 7.37),
            (5, 7.42),
            (17, 7.96),
            (37, 8.28),
            (55, 8.72),
            (74, 8.95),
            (91, 8.78),
            (114, 8.28),
            (135, 7.96),
            (152, 7.82),
        ],
    )
    posts = masonry(
        g,
        [34, 36, 36, 34],
        [4.32, 4.52, 4.52, 4.32],
        4.0,
        2,
        "baluster",
        "circle",
        1.53,
        mat=(21, (178, 168, 152)),
        face=FACING,
        center=74.0,
    )
    for s in BOTH:
        victory(g, posts[1], s, 2.85)
        for x in (posts[0], posts[2]):
            trophy(g, x, s)
    g.lamps([3, *posts, 145])
    return g


def anchor(g, abutment, direction, side):
    """Formigé ironwork at a springing, seen from either side of the river."""
    silver = (43, (188, 198, 200))
    dark = (43, (89, 103, 114))
    blue = (43, (127, 146, 153))

    def p(i, v, h):
        return abutment + direction * (2.87 + i), side * (4.87 + v), 5.87 + h

    def bar(a, b, width, finish, reach=MID):
        g.beam(p(*a), p(*b), width, finish, reach, ends=True)

    # A shield on a circular anchor and two arms supporting the trident.
    for sign in BOTH:
        bar((-0.94, -0.13, sign * 1.12), (2.71, -0.13, 1.53 + sign * 0.94), 0.21, blue)
    ring = [
        p(1.235 * cos(t), 0.046, 1.235 * sin(t)) for t in np.linspace(0, 2 * pi, 29)
    ]
    g.strips(ring, 0.149, silver, MID)
    chain = [
        p(0.946 * cos(t), 0.108, 0.946 * sin(t)) for t in np.linspace(-1.36, 3.8, 25)
    ]
    g.strips(chain, 0.089, dark, CLOSE)
    bar((-1.425, 0.086, 0.62), (1.425, 0.086, -0.62), 0.073, blue)
    bar((-0.26, 0.086, -1.23), (0.25, 0.086, 1.27), 0.12, silver)
    outline = [
        (-0.54, 0.42),
        (-0.39, 0.59),
        (0.39, 0.59),
        (0.54, 0.42),
        (0.391, -0.29),
        (0.216, -0.54),
        (0, -0.65),
        (-0.216, -0.54),
        (-0.391, -0.29),
    ]
    loft(
        g,
        [
            [p(x * r, v, z * r) for x, z in outline]
            for v, r in [(0.09, 0.97), (0.19, 1), (0.26, 0.94)]
        ],
        silver,
        MID,
        cap=True,
    )
    bar((-0.384, 0.224, 0.602), (0.384, 0.224, 0.602), 0.098, dark, MID)
    for i in range(-2, 3):
        bar((i * 0.159, 0.228, 0.61), (i * 0.159, 0.228, 0.767), 0.108, silver, CLOSE)
    # Paris's ship, pennant and waterline stand out from the shield.
    g.quad(
        p(-0.34, 0.27, -0.11),
        p(0.36, 0.27, -0.11),
        p(0.21, 0.27, -0.255),
        p(-0.157, 0.27, -0.255),
        dark,
        CLOSE,
    )
    for s in BOTH:
        g.tri(
            p(s * 0.021, 0.28, 0.287),
            p(s * 0.313, 0.28, -0.056),
            p(s * 0.018, 0.28, -0.051),
            blue,
            CLOSE,
        )
    bar((0, 0.28, -0.137), (0, 0.28, 0.325), 0.023, dark, CLOSE)
    bar((0.43, 0.101, 0.21), (4.32, 0.101, 2.29), 0.105, silver)
    for s in BOTH:
        line(
            g,
            p,
            [
                (3.27, 0.1, 1.72),
                (3.43 - 0.12 * s, 0.1, 1.81 + 0.28 * s),
                (4.01 - 0.18 * s, 0.1, 2.11 + 0.352 * s),
            ],
            [0.069, 0.073, 0.018],
            silver,
            CLOSE,
            5,
        )

        # Curled fish and fins following the shaft, above and below it.
        def fish(u, v, h, s=s):
            return p(u, v, 0.49 * u + s * h)

        body = [
            (1.14, 0.176, 0.24),
            (1.54, 0.166, 0.74),
            (2.01, 0.14, 0.903),
            (2.446, 0.1, 0.521),
            (2.81, 0.12, 0.646),
        ]
        curved(g, fish, body, [0.075, 0.232, 0.16, 0.069, 0.035], silver, CLOSE, 6)
        swell(g, fish, (1.477, 0.385, 0.607), (0.069, 0.046, 0.069), dark, CLOSE, 6, 4)
        for t in BOTH:
            g.tri(
                fish(2.81, 0.12, 0.63),
                fish(2.98, 0.12, 0.73 + t * 0.254),
                fish(3.21, 0.12, 0.77 + t * 0.302),
                silver,
                CLOSE,
            )
    g.tri(
        p(4.23, 0.118, 2.13), p(4.13, 0.118, 2.353), p(4.68, 0.118, 2.448), silver, MID
    )
