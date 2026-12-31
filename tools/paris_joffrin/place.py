"""Street furniture and fairground on the terrace by Notre-Dame-de-Clignancourt."""

from math import cos, sin, tau

import numpy as np
from paris_halles_mesh import CLOSE, FAR, MID, STONE, Mesh
from paris_industrial import lathe
from paris_joffrin.hall import ORIGIN, ROT
from paris_joffrin.station import BULB, NAVY, OCHRE, PAPER, RED
from paris_onze_places.mairie import BRASS, IRON
from paris_statues import bulb, frame

CARMINE = (0, (151, 38, 38))
CELADON = (0, (76, 141, 137))
CANVAS = (0, (243, 216, 159))
ROSEWOOD = (0, (110, 56, 41))


def horse(g, a, rise, color, saddle):
    p = frame(a + tau / 4, (2.75 * cos(a), 2.75 * sin(a), 32.04 + rise))
    bulb(g, p, (0, 0, 0.02), (0.45, 0.162, 0.18), color, MID, 8, 4)
    bulb(g, p, (0.398, 0, 0.39), (0.144, 0.112, 0.128), color, MID, 7, 4)
    g.beam(p(0.23, 0, 0.062), p(0.36, 0, 0.41), 0.19, color, MID)
    g.beam(p(0.434, 0, 0.409), p(0.604, 0, 0.274), 0.143, color, MID, ends=True)
    g.beam(p(0.16, 0, 0.135), p(0.334, 0, 0.499), 0.105, ROSEWOOD, CLOSE)
    g.beam(p(-0.38, 0, 0.078), p(-0.669, 0, -0.234), 0.124, ROSEWOOD, MID)
    g.beam(p(-0.669, 0, -0.234), p(-0.744, 0, -0.212), 0.066, ROSEWOOD, MID)
    bulb(g, p, (-0.071, 0, 0.167), (0.205, 0.198, 0.071), saddle, MID, 8, 3)
    for s in (-1, 1):
        g.beam(
            p(0.376, s * 0.069, 0.458), p(0.36, s * 0.069, 0.589), 0.044, color, CLOSE
        )
        g.beam(
            p(0.441, s * 0.099, 0.401),
            p(0.461, s * 0.099, 0.409),
            0.035,
            IRON,
            CLOSE,
            ends=True,
        )
        for k in (-1, 1):
            t = 0.11 * s
            knee = p(k * 0.341 + t, t, -0.213)
            foot = p(k * 0.313 + t * 1.14 + 0.053, t, -0.446 + t * 0.27)
            g.beam(p(k * 0.258, t, 0.031), knee, 0.091, color, MID)
            g.beam(knee, foot, 0.066, color, MID)
            g.beam(foot, np.array(foot) + [0, 0, -0.077], 0.084, IRON, MID, ends=True)


def carousel():
    g = Mesh(lambda p: p + [4062.7, -3946.53])
    lathe(g, 0, 0, [(30.32, 4.14), (31.18, 4.14), (31.22, 4.04)], STONE, FAR, 48, True)
    lathe(g, 0, 0, [(31.22, 3.98), (31.37, 3.98), (31.4, 3.93)], CANVAS, FAR, 48, True)
    lathe(
        g,
        0,
        0,
        [(31.39, 0.964), (31.58, 1.02), (31.8, 0.82), (33.63, 0.808), (33.92, 1.28)],
        CARMINE,
        FAR,
        20,
    )
    for y, r in [
        (31.25, 4.01),
        (31.38, 3.99),
        (31.52, 1.045),
        (31.75, 0.885),
        (33.58, 0.85),
        (34.18, 4.08),
    ]:
        lathe(g, 0, 0, [(y - 0.034, r), (y + 0.034, r)], BRASS, MID, 48)
    for i in range(10):
        a = tau * i / 10

        def at(t, r, h, a=a):
            return cos(a + t * tau / 10) * r, sin(a + t * tau / 10) * r, h

        horse(
            g,
            a,
            0.139 * (i % 3),
            [PAPER, OCHRE, ROSEWOOD][i % 3],
            [NAVY, CARMINE, CELADON][i % 3],
        )
        for r in (0.867, 2.75):
            g.post(at(0, r, 0)[:2], 0.038, 31.387, 33.94, BRASS, MID)
        for s in (0.05, 0.05 + 1 / 3, 0.05 + 2 / 3):
            t = s + 1 / 3
            g.quad(
                at(s, 4.077, 34.11),
                at(t, 4.077, 34.11),
                at(t, 0.22, 35.6),
                at(s, 0.22, 35.6),
                [CANVAS, CELADON, CANVAS][int(s * 3)],
            )
        g.beam(at(0.05, 3.864, 31.33), at(0.05, 3.864, 34.71), 0.128, CANVAS, FAR)
        g.beam(at(0.05, 3.956, 31.4), at(0.05, 3.956, 34.284), 0.052, BRASS, MID)
        g.beam(at(0.05, 0.817, 33.81), at(0.05, 4.13, 33.81), 0.18, CANVAS, FAR)
        g.quad(
            at(0.05, 4.12, 33.77),
            at(1.05, 4.12, 33.77),
            at(1.05, 4.12, 34.32),
            at(0.05, 4.12, 34.32),
            CANVAS,
        )
        g.quad(
            at(0.05, 4.133, 33.898),
            at(1.05, 4.133, 33.898),
            at(1.05, 4.133, 34.018),
            at(0.05, 4.133, 34.018),
            CARMINE,
            MID,
        )

        # Scalloped gilded crowns and painted inserts on each facet.
        def rim(t):
            return (
                34.811
                - 0.041 * sin(t * tau / 2)
                + 0.139 * cos(t * tau)
                + 0.103 * cos(t * 2 * tau)
            )

        for j in range(10):
            t, u = j * 0.1, (j + 1) * 0.1
            g.quad(
                at(t + 0.05, 4.09, 34.285),
                at(u + 0.05, 4.09, 34.285),
                at(u + 0.05, 4.09, rim(u)),
                at(t + 0.05, 4.09, rim(t)),
                NAVY if i % 2 else CELADON,
            )
            for h, h1 in [(rim(t), rim(u)), (34.303, 34.303)]:
                g.beam(at(t + 0.05, 4.1, h), at(u + 0.05, 4.1, h1), 0.064, BRASS, MID)
            x, z, y = at(t + 0.05, 4.146, rim(t))
            g.post((x, z), 0.043, y - 0.026, y + 0.043, BULB, CLOSE, 5)
        bulb(
            g,
            lambda x, z, y: (x, z, y),
            at(0.05, 4.104, 34.602),
            (0.153, 0.153, 0.275),
            BRASS,
            MID,
            7,
            4,
        )
    lathe(
        g,
        0,
        0,
        [(35.54, 0.314), (35.69, 0.303), (35.81, 0.121), (36, 0.044)],
        CARMINE,
        FAR,
        16,
        True,
    )
    g.post((0, 0), 0.035, 35.88, 36.57, BRASS, MID)
    g.tri((0, 0, 36.52), (0.47, 0.043, 36.31), (0, 0, 36.12), CARMINE, MID)
    return g


def street(G):
    g = Mesh(lambda p: p)
    for x, z in [
        (4057.82, -3943.01),
        (4068.16, -3946.53),
        (4044.77, -3938.49),
        (4035.81, -3951.52),
        (4036.12, -3923.32),
        (4054.37, -3916.76),
    ]:
        y = G.height(x, z)
        print(f"    {{{x}f, {y + 4.016:.3f}f, {z}f}},")
        lathe(
            g,
            x,
            z,
            [
                (y - 0.21, 0.182),
                (y + 0.24, 0.181),
                (y + 0.31, 0.135),
                (y + 0.811, 0.102),
                (y + 0.95, 0.075),
                (y + 3.47, 0.062),
                (y + 3.62, 0.12),
                (y + 3.686, 0.196),
            ],
            IRON,
            MID,
            8,
        )
        lathe(
            g,
            x,
            z,
            [(y + 3.674, 0.13), (y + 3.954, 0.239), (y + 4.135, 0.24)],
            BULB,
            MID,
            8,
            True,
        )
        lathe(
            g,
            x,
            z,
            [
                (y + 4.131, 0.326),
                (y + 4.226, 0.344),
                (y + 4.262, 0.18),
                (y + 4.37, 0.117),
                (y + 4.483, 0.049),
            ],
            IRON,
            MID,
            8,
            True,
        )
        for s in (-1, 1):
            g.beam(
                (x + s * 0.141, z, y + 3.674),
                (x + s * 0.245, z, y + 4.145),
                0.035,
                IRON,
                MID,
            )
    for x, z, a, b, n in [
        (4064.35, -3923.07, 0.898, 0.44, 12),
        (4031.66, -3932.42, 0.95, 0.313, 12),
        (4027.96, -3944.25, 0.331, -0.943, 7),
        (4070.54, -3911.35, 0, 1, 10),
        (4019.91, -3926.83, 0.384, -0.923, 9),
    ]:

        def p(u, v, x=x, z=z, a=a, b=b):
            X = x + u * a - v * b
            Z = z + v * a + u * b
            return X, Z, G.height(X, Z) + 0.029

        for i in range(n):
            v = (i - (n - 1) * 0.5) * 0.873
            for j in range(-2, 2):
                u = j * 0.767
                g.quad(
                    p(u, v - 0.211),
                    p(u + 0.767, v - 0.211),
                    p(u + 0.767, v + 0.211),
                    p(u, v + 0.211),
                    (0, (194, 189, 173)),
                    MID,
                )
    return g


def flowers(G):
    g = Mesh(lambda p: p @ ROT + ORIGIN)
    for x in (-12.49, -7.12, -3.6, 3.6, 7.12, 12.49):
        y = G.height(*(np.array([x, 3.88]) @ ROT + ORIGIN))
        g.box(x - 1.024, 3.53, x + 1.024, 4.211, y - 0.12, y + 0.389, IRON, MID)
        g.box(
            x - 0.911,
            3.579,
            x + 0.911,
            4.152,
            y + 0.354,
            y + 0.425,
            (0, (79, 64, 46)),
            MID,
        )
        for j in range(6):
            a = x - 0.764 + j * 0.31
            b = 3.884 + 0.12 * sin(j * 3.67)
            h = y + 0.453 + 0.115 * cos(j * 9.67)
            bulb(
                g,
                lambda x, z, h: (x, z, h),
                (a, b, h),
                (0.292, 0.235, 0.164),
                (31, (71 + j * 6, 110 + j * 7, 53), 22),
                MID,
                6,
                3,
            )
            for i in range(3):
                g.post(
                    (a + 0.15 * sin(i * 2.091), b + 0.135 * cos(i * 2.091)),
                    0.049,
                    h + 0.125,
                    h + 0.202,
                    [PAPER, RED, OCHRE][(j + i) % 3],
                    CLOSE,
                    5,
                )
    return g
