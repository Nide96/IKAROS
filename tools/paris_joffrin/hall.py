"""Mairie du XVIIIe, on a local axis normal to its triple arcade."""

from math import cos, pi, sin, tau

import numpy as np
from paris_halles_mesh import (
    CLOSE,
    FAR,
    LIME,
    MID,
    SHADE,
    STONE,
    WARM,
    ZINC,
    Mesh,
)
from paris_industrial import lathe
from paris_onze_places.mairie import (
    BRASS,
    CREAM,
    DAY,
    IRON,
    LEAD,
    NIGHT,
    arched,
    flag,
    mansard,
    rect,
    ring,
)
from paris_statues import robed
from paris_vingt_gambetta.build import letters

ORIGIN = np.array([4044.38, -3918.365])
ROT = np.array([[-12.54, -4.53], [4.53, -12.54]]) / np.hypot(12.54, 4.53)


def attic(g):
    g.box(-2.31, -8.8, 2.31, -3.11, 51.25, 57.82, CREAM)
    for h, w, d in [
        (52.09, 2.5, -2.89),
        (52.5, 2.36, -2.97),
        (57.65, 2.53, -2.94),
        (57.95, 2.65, -2.82),
    ]:
        g.box(-w, -7.6, w, d, h, h + 0.21, LIME)
    for s in (-1, 1):
        for h, r, H in [(52.58, 0.27, 53.01), (53, 0.19, 57.2), (57.15, 0.28, 57.62)]:
            g.post((2 * s, -3.05), r, h, H, LIME)
        g.beam((2.61 * s, -2.8, 58.12), (0, -2.8, 59.55), 0.26, LIME, FAR)
    g.tri((-2.57, -3.08, 58.03), (2.57, -3.08, 58.03), (0, -3.08, 59.49), STONE)
    for i in range(-9, 10):
        g.box(
            0.25 * i - 0.07, -3.36, 0.25 * i + 0.07, -2.93, 57.45, 57.76, STONE, CLOSE
        )
    for a, b, d, m in [
        (0, 1.08, -3.07, (0, (247, 243, 225))),
        (1.08, 1.15, -3, IRON),
        (1.15, 1.33, -2.96, STONE),
        (1.33, 1.4, -2.93, LIME),
    ]:
        ring(g, 0, d, 54.95, a, b, m, 48, reach=FAR)
    for i in range(60):
        a = tau * i / 60

        def mark(r, a=a):
            return sin(a) * r, -2.98, 54.95 + cos(a) * r

        g.beam(
            mark(0.82 if i % 5 == 0 else 0.96),
            mark(1.02),
            0.085 if i % 5 == 0 else 0.024,
            IRON,
            MID,
        )
    for a, r in [(-1.04, 0.59), (0.997, 0.85)]:
        g.beam(
            (0, -2.89, 54.95), (r * sin(a), -2.89, 54.95 + r * cos(a)), 0.11, IRON, FAR
        )
    ring(g, 0, -2.8, 54.95, 0, 0.112, BRASS, 16)
    ring(g, 0, -2.97, 58.6, 0.19, 0.33, LIME, 24)
    for x in (-10, -4, 4, 10):
        g.box(x - 1, -6.8, x + 1, -4.02, 52.02, 53.75, ZINC)
        arched(g, x, 52.22, 53.68, 0.74, -4, NIGHT, LEAD, True)
        ring(g, x, -3.94, 53.68, 0, 1.065, ZINC, 20, True, FAR)
    for s in (-1, 1):
        x = s * 12
        g.box(x - 0.48, -14, x + 0.48, -8, 53, 61.38, STONE)
        g.box(x - 0.61, -14.1, x + 0.61, -7.86, 60.89, 61.31, LIME)
        for z in (-8.55, -10.65, -13.3):
            g.post((x, z), 0.24, 61.3, 61.98, SHADE, FAR)
        for x in (s * 6.86, s * 12.22):
            g.box(x - 0.41, -4.24, x + 0.41, -3.35, 51.83, 52.71, STONE, MID)
            lathe(
                g,
                x,
                -3.82,
                [
                    (52.68, 0.32),
                    (52.89, 0.2),
                    (53.35, 0.49),
                    (53.6, 0.45),
                    (54.01, 0.22),
                    (54.25, 0.04),
                ],
                LIME,
                MID,
                12,
                True,
            )


def facade(g):
    # The projecting balcony is 13.34 metres across and set forward almost 4 m.
    for h, H, w, d, m in [
        (32.33, 32.78, 12.95, -3.45, WARM),
        (39.93, 40.31, 13.07, -3.33, STONE),
        (40.33, 40.63, 13.1, -3.23, LIME),
        (48.15, 48.47, 13.1, -3.35, STONE),
        (48.63, 48.78, 13.25, -3.27, LIME),
        (50.92, 51.28, 13.28, -3.42, WARM),
        (51.35, 51.75, 13.46, -3.21, LIME),
        (51.8, 52.06, 13.58, -3.09, CREAM),
    ]:
        g.box(-w, -4.15, w, d, h, H, m)
    for x in np.linspace(-12.72, 12.72, 53):
        g.box(x - 0.134, -3.85, x + 0.134, -3.29, 51.06, 51.45, CREAM, CLOSE)
    for x in (-12.21, -6.63, 6.63, 12.21):
        for h, H, w, d, m in [
            (32.02, 34.4, 0.74, -3.23, WARM),
            (34.35, 40, 0.64, -3.42, CREAM),
            (40.55, 41.28, 0.78, -3.27, LIME),
            (41.23, 47.51, 0.59, -3.43, STONE),
            (47.5, 48.21, 0.85, -3.24, LIME),
        ]:
            g.box(x - w, -4.32, x + w, d, h, H, m, MID)
        for k in range(-3, 4):
            g.beam(
                (x + k * 0.147, -3.4, 41.28),
                (x + k * 0.147, -3.4, 47.49),
                0.058,
                LIME,
                CLOSE,
            )
    for k in range(-2, 3):
        x = k * 4.59
        if abs(k) == 2:
            arched(
                g,
                x,
                32.53,
                36.85,
                1.43,
                -3.87,
                (34, (62, 58, 50), 4),
                (0, (137, 82, 55)),
            )
            for side in (-1, 1):
                g.box(
                    x + 0.68 * side - 0.58,
                    -3.82,
                    x + 0.68 * side + 0.58,
                    -3.71,
                    32.53,
                    33.48,
                    (0, (150, 87, 51)),
                    MID,
                )
        g.box(x - 1.42, -4.04, x + 1.42, -3.82, 40.99, 45.46, SHADE)
        g.wall((x - 1.27, -3.758), (x + 1.27, -3.758), 41.02, 45.25, NIGHT, FAR)
        for dx in (-1.18, 0, 1.18):
            g.beam((x + dx, -3.695, 41.03), (x + dx, -3.695, 45.23), 0.116, CREAM, MID)
        for h in (41.7, 42.4, 43.1, 43.8, 44.5):
            g.beam(
                (x - 1.22, -3.68, h),
                (x + 1.22, -3.68, h),
                0.097 if h == 44.5 else 0.026,
                CREAM,
                CLOSE,
            )
        for s in (-1, 1):
            lathe(
                g,
                x + s * 1.48,
                -3.73,
                [
                    (40.75, 0.28),
                    (41.24, 0.31),
                    (41.36, 0.235),
                    (44.92, 0.201),
                    (45.16, 0.33),
                    (45.39, 0.31),
                ],
                LIME,
                MID,
                10,
            )
        g.box(x - 1.76, -4.3, x + 1.76, -3.25, 45.42, 45.68, CREAM, MID)
        ring(g, x, -3.845, 46.6, 0, 0.63, WARM, 20, reach=MID)
        ring(g, x, -3.74, 46.6, 0.64, 0.8, LIME, 20)
        ring(g, x, -3.61, 46.61, 0.91, 1.06, STONE, 20, True)
        if k:
            g.wall((x - 0.86, -3.82), (x + 0.86, -3.82), 48.81, 50.09, DAY)
            g.beam((x, -3.76, 48.8), (x, -3.76, 50.15), 0.13, LIME, MID)
            for s in (-1, 1):
                xx = x + s * 1.12
                g.box(xx - 0.16, -4.12, xx + 0.16, -3.61, 48.71, 50.88, LIME, MID)
    letters(g, "MAIRIE DU XVIII", 0, 49.34, -3.79, 0.047)
    g.box(-6.72, -4.3, 6.72, -0.38, 30, 40.5, STONE)
    for x, word in [(-4.52, "LIBERTE"), (0, "EGALITE"), (4.52, "FRATERNITE")]:
        arched(g, x, 32.29, 37.31, 1.68, -0.36, (34, (67, 76, 80), 4), WARM)
        for s in (-1, 1):
            g.wall(
                (x + s * 1.72, -0.38), (x + s * 1.72, 0.23), 32.47, 37.31, STONE, FAR
            )
            g.box(
                x + s * 1.85 - 0.15,
                -0.46,
                x + s * 1.85 + 0.15,
                0.23,
                32.39,
                37.31,
                CREAM,
                MID,
            )
        for j in range(17):
            a, b = j * pi / 17, (j + 1) * pi / 17

            def q(a, r, d, x=x):
                return x + r * cos(a), d, 37.31 + r * sin(a)

            g.quad(
                q(a, 1.72, -0.38),
                q(a, 1.72, 0.22),
                q(b, 1.72, 0.22),
                q(b, 1.72, -0.38),
                WARM,
            )
            r = 2.302 if j == 8 else 2.094
            d = 0.33 if j == 8 else 0.225
            g.quad(
                q(a, 1.72, 0.22),
                q(a, r, d),
                q(b, r, d),
                q(b, 1.72, 0.22),
                LIME if j % 2 else STONE,
            )
            g.beam(q(a, 1.76, 0.231), q(a, r, d), 0.022, SHADE, CLOSE)
            g.quad(q(a, r, d), q(a, r, -0.39), q(b, r, -0.39), q(b, r, d), STONE, MID)
        for i in range(-9, 10):
            u = x + i * 0.172
            g.beam((u, 0.202, 32.37), (u, 0.202, 35.42), 0.037, IRON, CLOSE)
            g.beam((u, 0.211, 36.69), (u, 0.211, 36.91), 0.046, BRASS, CLOSE)
        for h in (32.81, 33.75, 35.37):
            g.beam((x - 1.719, 0.2, h), (x + 1.719, 0.2, h), 0.066, IRON, MID)
        for h in (33.95, 35.55):
            for i in range(-4, 5):
                ring(g, x + i * 0.356, 0.219, h, 0.117, 0.154, IRON, 9, reach=CLOSE)
        for h in (35.95, 36.66):
            g.beam((x - 1.69, 0.184, h), (x + 1.69, 0.184, h), 0.097, IRON, MID)
        for i in range(-8, 9):
            u = x + i * 0.189
            g.beam((u, 0.2, 35.22), (u, 0.2, 36.87), 0.038, IRON, CLOSE)
        g.box(x - 1.75, -0.42, x + 1.75, 0.39, 37.06, 37.49, IRON, MID)
        letters(
            g,
            "VILLE DE PARIS" if x < 0 else ("MAIRIE DU XVIII" if x > 0 else "ENTREE"),
            x,
            37.18,
            0.419,
            0.042,
            (0, (242, 238, 216)),
        )
        letters(g, word, x, 40.61, 0.353, 0.068)
    for h, H, w, d, m in [
        (39.41, 39.8, 7.13, 0.53, WARM),
        (39.82, 40.18, 7.22, 0.62, LIME),
        (40.16, 41.24, 7.08, 0.29, CREAM),
        (41.2, 41.44, 7.22, 0.48, LIME),
    ]:
        g.box(-w, -3.9, w, d, h, H, m)
    for x in (-6.77, -2.26, 2.26, 6.77):
        for h, H, w, d in [
            (31.8, 34.03, 0.54, 0.42),
            (34, 39.48, 0.46, 0.25),
            (39.12, 39.47, 0.65, 0.36),
            (40.17, 41.46, 0.38, 0.43),
        ]:
            g.box(x - w, -0.84, x + w, d, h, H, LIME, MID)
        for i in range(8):
            h = 34.14 + i * 0.637
            g.box(x - 0.484, -0.1, x + 0.484, 0.27, h, h + 0.52, STONE, CLOSE)
    for s in (-1, 1):
        g.box(6.6 * s - 0.58, -0.59, 6.6 * s + 0.58, 0.6, 41.44, 41.69, WARM)
        robed(g, (6.6 * s, -0.06, 41.69), 2.65, -s * 0.35, style="sage")
        flag(g, 4.8 * s, 41.26, 1.12, 0.06)
    flag(g, -0.56, 41.26, 1.36, 0.08)
    for i in range(3):
        g.box(
            -7.3 - i * 0.13,
            -0.33,
            7.3 + i * 0.13,
            0.7 + i * 0.36,
            31.43,
            32.48 - i * 0.16,
            WARM,
        )


def windows(g, a, b, n, rows):
    u, v = np.subtract(b, a)
    length = np.hypot(u, v)
    u, v = u / length, v / length

    def p(i, d):
        return a[0] + i * u - v * d, a[1] + i * v + u * d

    for i in range(n):
        c = length * (i + 0.5) / n
        for j, (y, h) in enumerate(rows):
            l, r = p(c - 0.85, 0.06), p(c + 0.85, 0.06)
            g.wall(l, r, y, h, NIGHT if (i + j) % 3 else DAY)
            g.beam((*p(c - 0.98, 0.19), y), (*p(c + 0.98, 0.19), y), 0.17, CREAM, MID)
            for k in [-0.84, 0, 0.84]:
                g.beam((*p(c + k, 0.11), y), (*p(c + k, 0.11), h), 0.098, CREAM, CLOSE)
            g.beam(
                (*p(c - 0.86, 0.09), h - 0.71),
                (*p(c + 0.86, 0.09), h - 0.71),
                0.09,
                CREAM,
                MID,
            )


def mairie():
    g = Mesh(lambda p: p @ ROT + ORIGIN)
    g.box(-12.8, -19.4, 12.8, -3.92, 29, 51.71, CREAM)
    mansard(
        g,
        rect(-3.59, -19.84, 13.02, 13.02),
        rect(-6.93, -16.71, 11.56, 11.56),
        rect(-10.92, -12.33, 9.3, 9.3),
        51.77,
        58.35,
        61.54,
    )
    facade(g)
    attic(g)
    for s in (-1, 1):
        a, b = sorted([s * 11.4, s * 19.42])
        g.box(a, -66, b, -9.41, 29.03, 50.05, STONE)
        g.box(a - 0.18, -66.19, b + 0.18, -9.2, 49.5, 50.27, CREAM)
        cx = (a + b) / 2
        mansard(
            g,
            [(x + cx, z) for x, z in rect(-9.13, -66.28, 4.17, 4.17)],
            [(x + cx, z) for x, z in rect(-11, -64, 2.1, 2.1)],
            [(x + cx, z) for x, z in rect(-13, -62, 0.47, 0.47)],
            50.27,
            52.22,
            53.38,
        )
        rows = [(34.85, 38.93), (40.05, 44.28), (45.18, 48.44)]
        windows(g, (a, -9.41), (b, -9.41), 2, rows)
        z, t = (-9.41, -66) if s == 1 else (-66, -9.41)
        windows(g, (s * 19.42, z), (s * 19.42, t), 16, rows)
        windows(g, (s * 11.4, t), (s * 11.4, z), 14, rows[1:])
        for y in (39.63, 44.56):
            g.box(a - 0.14, -66.14, b + 0.14, -9.27, y, y + 0.23, LIME, MID)
        g.box(a - 0.02, -21, b + 0.02, -9.43, 49.93, 51.18, CREAM)
        mansard(
            g,
            [(x + cx, z) for x, z in rect(-9.23, -21.2, 4.15, 4.15)],
            [(x + cx, z) for x, z in rect(-12, -19.55, 2.53, 2.53)],
            [(x + cx, z) for x, z in rect(-13, -18.54, 0.59, 0.59)],
            51.18,
            55.41,
            57.88,
        )
    g.box(-13.1, -68.5, 13.1, -54, 29.2, 51.03, STONE)
    windows(
        g,
        (13.1, -68.5),
        (-13.1, -68.5),
        8,
        [(35.34, 39.26), (40, 44.4), (45.22, 49.71)],
    )
    mansard(
        g,
        rect(-53.64, -68.7, 13.45, 13.45),
        rect(-57.4, -65.94, 12.14, 12.14),
        rect(-60.17, -63, 8.35, 8.35),
        51.05,
        54.08,
        56.74,
    )
    g.box(-7.6, -55, 7.6, -19.1, 30.77, 50.59, WARM)
    mansard(
        g,
        rect(-18.51, -55.14, 7.9, 7.9),
        rect(-20, -53.6, 5.4, 5.4),
        rect(-22.86, -48, 1.32, 1.32),
        50.59,
        52.21,
        54.1,
    )
    return g
