"""Interprétations architecturales et sculpturales du 9e. Voir docs/v96."""

from math import atan2, cos, pi, sin

import numpy as np
from paris_beaubourg_frame import Frame
from paris_boulevards_detail import BULB
from paris_halles_mesh import (
    BRONZE,
    CLOSE,
    FAR,
    GLASS,
    GOLD,
    IRON,
    LIME,
    SHADE,
    STONE,
    TRIM,
    ZINC,
    Mesh,
    circle,
)
from paris_industrial import lathe, pipe
from paris_montorgueil_marche import _letters
from paris_statues import bulb, frame, robed

PATINA = (32, (66, 89, 82))
RED = (0, (151, 32, 31))
GILT = (32, (202, 157, 72))
CREAM = (21, (233, 222, 200))


def theatres(patch):
    # +u towards the street. Each front has its own bays, lettering and depth.
    for name, origin, axis, y, w, top in [
        ("FOLIES BERGÈRE", (4048.66, -1883.4), (-0.4, 24.1), 6.58, 11.86, 22.94),
        ("MOGADOR", (3048.4, -2035.75), (17.5, -3), 6.24, 8.48, 20.86),
        ("SAINT GEORGES", (3503.65, -2339.08), (20.6, 4), 13.58, 8.35, 25.24),
    ]:
        g = Mesh(Frame(*origin, atan2(axis[1], axis[0])).world)
        g.box(-0.25, -w, 0.20, w, y - 0.66, top, CREAM)
        g.box(0.12, -w, 0.40, w, top - 0.36, top, LIME)
        g.box(0.12, -w, 0.30, w, y - 0.36, y + 0.48, SHADE)
        for side in (-1, 1):
            t = side * (w - 0.47)
            g.box(0.18, t - 0.28, 0.4, t + 0.28, y - 0.23, top - 0.43, LIME)
            for z in np.arange(y + 0.81, top - 0.54, 0.74):
                g.box(0.398, t - 0.28, 0.42, t + 0.28, z, z + 0.034, SHADE, TRIM)
        count = 5 if name.startswith("F") else 3
        for i in range(-count // 2 + 1, count // 2 + 1):
            t = 2.52 * i
            g.box(0.195, t - 1.25, 0.36, t + 1.25, y - 0.34, y + 3.01, IRON)
            for d in (-0.57, 0.57):
                g.wall(
                    (0.371, t + d - 0.51),
                    (0.371, t + d + 0.51),
                    y + 0.21,
                    y + 2.55,
                    GLASS,
                )
                g.beam(
                    (0.40, t + d * 0.19, y + 0.73),
                    (0.40, t + d * 0.19, y + 1.34),
                    0.043,
                    GILT,
                    CLOSE,
                )
            g.box(0.35, t - 1.19, 0.395, t + 1.19, y + 2.56, y + 2.87, BRONZE)
        for side in (-1, 1):
            t = side * (1.26 * count + 1.46)
            g.box(0.21, t - 0.81, 0.39, t + 0.81, y + 0.55, y + 2.96, IRON)
            g.wall((0.40, t - 0.74), (0.40, t + 0.74), y + 0.63, y + 2.88, RED)
            for j in range(5):
                q = 0.64 - 0.078 * j
                g.box(
                    0.404,
                    t - q,
                    0.426,
                    t + q,
                    y + 2.41 - j * 0.20,
                    y + 2.48 - j * 0.20,
                    GOLD,
                    TRIM,
                )
        if name.startswith("F"):
            # Central gilt bas-relief with curved ribbons and a low wine-red canopy.
            g.box(0.2, -w + 0.8, 1.71, w - 0.8, y + 3.02, y + 3.42, RED, bottom=True)
            g.box(1.69, -w + 0.76, 1.75, w - 0.76, y + 3.30, y + 3.46, GILT)
            _letters(g, name, 0.37, 0, top - 1.56, 17, 0.265, CLOSE, BRONZE)
            mid = y + 9.1
            g.box(0.18, -4.04, 0.46, 4.04, mid - 3.85, mid + 3.85, STONE)
            g.box(0.44, -3.58, 0.51, 3.58, mid - 3.45, mid + 3.45, GILT)
            for j in range(7):
                angles = np.linspace(0.52 * pi, 2.1 * pi, 29)
                points = [
                    (
                        0.63,
                        2.36 * cos(t) + 0.15 * j - 0.54,
                        mid + 2.29 * sin(t) + 0.13 * j - 0.4,
                    )
                    for t in angles
                ]
                pipe(g, points, 0.083, GOLD, CLOSE, 6)
            robed(
                g,
                (0.71, 0.10, mid - 2.67),
                5.31,
                -pi / 2,
                "victory",
                depth=0.27,
                gilded=True,
            )
            for side in (-1, 1):
                for j in range(6):
                    t = side * (4.4 + j * 0.44)
                    g.box(
                        0.19, t - 0.075, 0.32, t + 0.075, mid - 3.75, mid + 3.74, LIME
                    )
                t = side * 8.63
                g.box(0.20, t - 0.81, 0.42, t + 0.81, y + 3.45, y + 9.64, STONE)
                g.wall((0.44, t - 0.6), (0.44, t + 0.6), y + 3.48, y + 9.44, GILT)
        else:
            for j in range(-2, 3):
                v = j * 2.88
                for z in (y + 5.88, y + 8.94):
                    g.box(0.19, v - 0.87, 0.27, v + 0.87, z - 0.08, z + 2.28, STONE)
                    g.wall((0.28, v - 0.78), (0.28, v + 0.78), z, z + 2.15, GLASS)
                    g.box(0.28, v - 0.046, 0.32, v + 0.046, z, z + 2.15, LIME, CLOSE)
                    g.box(0.26, v - 0.94, 0.45, v + 0.94, z - 0.11, z + 0.06, LIME)
            if name == "MOGADOR":
                g.box(
                    0.21,
                    -w + 0.44,
                    2.08,
                    w - 0.44,
                    y + 3.03,
                    y + 4.22,
                    IRON,
                    bottom=True,
                )
                g.wall((2.1, -w + 0.62), (2.1, w - 0.62), y + 3.14, y + 4.12, BULB)
                _letters(g, name, 2.13, 0, y + 3.65, 11, 0.19, CLOSE, RED)
                for side in (-1, 1):
                    v = side * (w - 0.52)
                    g.box(
                        0.36,
                        v - 0.47,
                        1.21,
                        v + 0.47,
                        y + 4.23,
                        top - 0.5,
                        IRON,
                        bottom=True,
                    )
                    for j, char in enumerate(name):
                        _letters(
                            g,
                            char,
                            1.26,
                            v,
                            top - 1.45 - 1.32 * j,
                            1.15,
                            0.22,
                            CLOSE,
                            GOLD,
                        )
                for v in np.arange(-7.6, 7.61, 0.39):
                    g.post((1.96, v), 0.048, y + 2.94, y + 3.04, BULB, TRIM, 6)
            else:
                g.box(0.21, -5.7, 0.49, 5.7, y + 3.05, y + 5.77, CREAM)
                for j, line in enumerate(("THÉÂTRE", "ST GEORGES")):
                    _letters(
                        g, line, 0.54, 0, y + 5.03 - j * 1.25, 10.6, 0.236, CLOSE, RED
                    )
        patch.add(g)


def printemps(patch):
    # Two peaks and the lower central lantern on the 4 m IGN cross-sections.
    from paris_industrial import loft

    for x, z, w, d, top in [
        (2866.7, -1876.1, 10.48, 10.65, 51.2),
        (2909.57, -1873.53, 10.4, 10.56, 51.35),
        (2888, -1874.7, 9.3, 15.2, 47.48),
    ]:
        g = Mesh(Frame(x, z, 0.061).world)
        points = circle((0, 0), 1, 32)
        profile = [
            (1, 33.62),
            (1, 37.83),
            (0.97, 38.17),
            (0.9, 40.44),
            (0.74, 42.85),
            (0.53, 44.31),
            (0.28, 45.39),
        ]
        rings = [[(u * w * r, v * d * r, y) for u, v in points] for r, y in profile]
        loft(g, rings, (10, (86, 99, 110), 128), FAR)
        for j in range(0, 32, 2):
            pipe(g, [p[j] for p in rings[1:]], 0.103, ZINC, FAR, 6)
        for row in rings[1:3]:
            pipe(g, row + [row[0]], 0.155, BRONZE, FAR, 6)
        if top > 50:
            lathe(
                g,
                0,
                0,
                [(45.27, 3.04), (45.64, 3.04), (45.66, 2.52), (47.76, 2.52)],
                GLASS,
                FAR,
                24,
            )
            lathe(
                g,
                0,
                0,
                [
                    (47.68, 2.76),
                    (48.05, 2.76),
                    (49.68, 1.98),
                    (top - 0.35, 0.7),
                    (top, 0.14),
                ],
                ZINC,
                FAR,
                24,
                True,
            )
            for a, b in circle((0, 0), 2.54, 16):
                g.post((a, b), 0.114, 45.47, 47.99, GILT, FAR)
        else:
            loft(g, [rings[-1], [(0, 0, top)] * 32], ZINC, FAR)
        patch.add(g)


def edouard(patch):
    g = Mesh(Frame(2894.51, -1579.27, 0.14).world)
    for w, d, y, t, m in [
        (1.26, 1.98, 7.99, 8.56, SHADE),
        (1.11, 1.76, 8.56, 8.8, STONE),
        (0.94, 1.56, 8.8, 10.73, LIME),
        (1.05, 1.64, 10.73, 10.93, STONE),
        (1, 1.54, 10.93, 11.06, PATINA),
    ]:
        g.box(-w, -d, w, d, y, t, m)
    p = frame(center=(0, 0, 11.06))

    def volume(c, r):
        bulb(g, p, c, r, PATINA, FAR, 12, 7)

    def tube(points, r):
        pipe(g, [p(*a) for a in points], r, PATINA, FAR, 8, True)

    volume((0, 0, 1.21), (0.39, 0.99, 0.42))
    tube(
        [
            (0, 0.54, 1.17),
            (0, 0.80, 1.68),
            (0, 1.03, 1.99),
            (0, 1.29, 1.84),
            (0, 1.46, 1.61),
        ],
        [0.36, 0.281, 0.20, 0.175, 0.12],
    )
    tube(
        [(0, -0.8, 1.38), (0, -1.23, 1.17), (0, -1.65, 1.04), (0, -1.79, 0.73)],
        [0.12, 0.15, 0.13, 0.06],
    )
    for s in (-1, 1):
        for side in (-1, 1):
            height = 0.33 if s == 1 and side == 1 else 0
            tube(
                [
                    (0.2 * s, 0.62 * side, 1.16),
                    (0.23 * s, 0.74 * side, 0.7),
                    (0.235 * s, 0.83 * side, 0.18 + height),
                    (0.25 * s, 0.91 * side, height),
                ],
                [0.15, 0.095, 0.055, 0.083],
            )
        tube(
            [(0.1 * s, -0.2, 1.74), (0.41 * s, 0.13, 1.41), (0.45 * s, 0.07, 0.87)],
            [0.14, 0.095, 0.069],
        )
        tube(
            [(0.20 * s, -0.23, 2.11), (0.26 * s, -0.17, 1.83), (0.18 * s, 0.21, 1.8)],
            [0.09, 0.07, 0.06],
        )
        tube([(0.11 * s, 1.04, 2.1), (0.12 * s, 1.0, 2.28)], [0.069, 0.023])
        pipe(
            g,
            [p(0.18 * s, 0.21, 1.8), p(0.22 * s, 0.7, 1.56), p(0.145 * s, 1.36, 1.75)],
            0.021,
            BRONZE,
            CLOSE,
            5,
        )
    volume((0, -0.18, 1.93), (0.27, 0.20, 0.46))
    volume((0, -0.16, 2.47), (0.154, 0.17, 0.22))
    g.post((0, -0.16), 0.242, 13.64, 13.69, PATINA, FAR, 14)
    g.post((0, -0.16), 0.165, 13.69, 13.91, PATINA, FAR, 14)
    patch.add(g)


def monuments(patch):
    from paris_fontaines import POOL, jet

    printemps(patch)
    edouard(patch)
    g = Mesh(Frame(3514.86, -2368.19, 0).world)
    lathe(
        g,
        0,
        0,
        [
            (14.0, 2.46),
            (14.54, 2.46),
            (14.54, 2.27),
            (14.69, 2.27),
            (14.69, 1.73),
            (15.12, 1.73),
            (15.12, 1.45),
            (15.36, 1.45),
            (15.62, 1.02),
            (17.96, 0.81),
            (18.1, 1.06),
            (18.31, 1.06),
            (18.42, 0.77),
        ],
        STONE,
        FAR,
        32,
        True,
    )
    for j, (x, z) in enumerate(circle((0, 0), 1.04, 6)):
        robed(g, (x, z, 15.19), 1.41, j * pi / 3 - pi / 2, depth=0.68, reach=CLOSE)
        g.post((x * 1.72, z * 1.72), 0.46, 14.57, 14.82, SHADE, FAR, 14)
        g.post((x * 1.72, z * 1.72), 0.4, 14.82, 14.86, POOL, CLOSE, 14)
    robed(g, (0, 0, 18.42), 1.92, 0.1, style="pilgrim", reach=FAR)
    for x, z in circle((0, 0), 2.72, 48):
        g.post((x, z), 0.027, 14.14, 15.27, IRON, CLOSE, 6)
    for h in (14.63, 15.21):
        chain = [(*a, h) for a in circle((0, 0), 2.72, 48)]
        pipe(g, chain + [chain[0]], 0.04, IRON, CLOSE, 6)
    patch.add(g)
    g = Mesh(Frame(3495.87, -2783.77, 0).world)
    lathe(
        g,
        0,
        0,
        [
            (34.84, 5.37),
            (35.94, 5.37),
            (36.03, 5.46),
            (36.11, 5.46),
            (36.11, 5.07),
            (35.98, 5.07),
        ],
        STONE,
        FAR,
        56,
    )
    g.post((0, 0), 5.08, 35.87, 35.98, POOL, FAR, 56)
    lathe(
        g,
        0,
        0,
        [
            (35.89, 0.83),
            (36.37, 0.83),
            (36.59, 0.61),
            (37.9, 0.38),
            (38.15, 0.71),
            (38.33, 1.52),
            (38.49, 1.55),
            (38.5, 0.51),
            (38.73, 0.27),
        ],
        PATINA,
        FAR,
        32,
        True,
    )
    for x, z in circle((0, 0), 1, 16):
        jet(
            g,
            (0.49 * x, 0.49 * z, 36.98),
            (2.81 * x, 2.81 * z, 35.94),
            0.44,
            0.023,
            CLOSE,
        )
    patch.add(g)
    g = Mesh(Frame(2777.25, -2943.87, 0.42).world)
    lathe(
        g,
        0,
        0,
        [
            (32.13, 3.52),
            (33.01, 3.52),
            (33.01, 3.23),
            (33.34, 3.23),
            (33.34, 2.91),
            (33.61, 2.91),
            (34.57, 2.48),
            (34.74, 2.26),
            (38.86, 2.05),
            (39.10, 2.37),
            (39.36, 2.37),
            (39.57, 1.94),
        ],
        LIME,
        FAR,
        36,
        True,
    )
    for k, (x, z) in enumerate(circle((0, 0), 1.23, 4)):
        robed(
            g,
            (x, z, 39.56),
            2.68,
            k * pi / 2 - pi / 2,
            depth=0.78,
            bronze=True,
            reach=FAR,
        )
    robed(g, (0, 0, 39.56), 5.38, 0, style="pilgrim", bronze=True, reach=FAR)
    g.beam((0.96, 0.01, 40), (0.96, 0.01, 45.69), 0.096, PATINA, FAR)
    for j in range(8):

        def flag(t, y):
            return 0.96 + t, 0.15 * sin(t * 3), y - 0.28 * t

        u = j * 0.22
        g.quad(
            flag(u, 45.61),
            flag(u + 0.22, 45.61),
            flag(u + 0.22, 44.29),
            flag(u, 44.29),
            PATINA,
        )
    patch.add(g)
