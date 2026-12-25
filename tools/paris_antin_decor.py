"""West door, attic reliefs and bronze groups of the Palais d'Antin.

The silhouettes and poses are interpretations of the street photographs.
Work in a local facade frame, with positive depth toward the avenue.
"""

from math import cos, sin, pi
import numpy as np
from paris_statues import bulb, robed, frame
from paris_halles_mesh import LIME, STONE, WARM, MID, CLOSE, TRIM
from paris_industrial import pipe, loft
from paris_cite_letters import inscription
from paris_eustache import arc
from paris_ordres import west, COPPER, TRIMSTONE

BRONZE = (44, (71, 89, 80))
PATINA = (44, (104, 124, 111))
GILT = (43, (188, 155, 96))
LETTER = (0, (98, 83, 56))


def group(g, v, sign):
    """High central rider, rearing horse and supporting figures."""

    def p(i, d, y):
        return -28.15 - d, v + sign * i, 11.37 + y

    def rod(path, width, color=BRONZE, reach=CLOSE):
        pipe(g, [p(*a) for a in path], width, color, reach, 7, True)

    # The hind legs and the tail carry the rearing mount.
    for s in (-1, 1):
        rod(
            [(0.22 * s, 0.25 * s, 0.07), (0.28 * s, -0.33, 0.68), (0.29 * s, 0.06, 1.52)],
            [0.085, 0.14, 0.24],
        )
        rod(
            [
                (0.23 * s, 0.51, 1.84),
                (0.32 * s, 1.09, 1.54 + 0.34 * s),
                (0.39 * s, 1.29, 0.89 + 0.36 * s),
            ],
            [0.18, 0.098, 0.077],
        )
        bulb(g, p, (s * 0.29, 1.28, 0.86 + 0.36 * s), (0.106, 0.13, 0.14), BRONZE, CLOSE)
    rod(
        [(0, 0, 1.61), (-0.28, -0.35, 0.96), (-0.5, -0.51, 0.35), (-0.32, -0.55, 0.09)],
        [0.21, 0.17, 0.13, 0.041],
    )
    rod(
        [(0, -0.17, 1.35), (0, 0.22, 1.84), (0.04, 0.67, 2.38), (0.08, 0.74, 2.82)],
        [0.43, 0.57, 0.42, 0.24],
        BRONZE,
        MID,
    )
    rod([(0.06, 0.68, 2.73), (0.32, 1, 2.72), (0.49, 1.21, 2.51)], [0.22, 0.25, 0.13], PATINA, MID)
    for s in (-1, 1):
        rod([(0.13 + 0.14 * s, 0.82, 2.89), (0.18 + 0.21 * s, 0.85, 3.12)], [0.082, 0.021])
        rod(
            [(0.13 * s, -0.17, 2.28), (0.46 * s, 0.09, 1.96), (0.51 * s, -0.17, 1.37)],
            [0.187, 0.15, 0.082],
        )
        # Each companion has a tapered gown, head and bent arms.
        x = s * 0.95
        rings = [
            [p(x + dx + 0.36 * r * cos(t), 0.27 * r * sin(t), y) for t in np.arange(10) * pi / 5]
            for y, dx, r in [
                (0.02, 0.12 * s, 1.27),
                (0.94, 0.07 * s, 0.76),
                (1.39, 0, 0.62),
                (1.71, -0.1 * s, 0.84),
                (1.88, -0.14 * s, 0.39),
            ]
        ]
        loft(g, rings, BRONZE, MID, cap=True)
        bulb(g, p, (x - 0.17 * s, 0.06, 2.05), (0.17, 0.18, 0.22), PATINA, MID)
        rod(
            [(x - 0.04 * s, 0, 1.71), (s * 0.66, 0.14, 1.93), (s * 0.44, 0.41, 2.16)],
            [0.102, 0.088, 0.061],
        )
        rod(
            [(x + 0.05 * s, 0, 1.68), (s * 1.21, 0.16, 1.37), (s * 1.07, 0.27, 1.03)],
            [0.104, 0.094, 0.069],
        )
    rod(
        [(0, -0.21, 2.12), (-0.05, -0.13, 2.66), (0.04, -0.05, 3.15), (0, -0.1, 3.34)],
        [0.3, 0.24, 0.35, 0.14],
        BRONZE,
        MID,
    )
    bulb(g, p, (0, -0.062, 3.51), (0.193, 0.193, 0.263), PATINA, MID)
    rod(
        [(-0.17, -0.09, 3.09), (-0.64, 0.17, 3.23), (-0.99, 0.23, 3.56)],
        [0.131, 0.097, 0.063],
        PATINA,
        MID,
    )
    rod(
        [(0.2, -0.12, 3.07), (0.49, 0.04, 3.48), (0.56, -0.11, 4.01)],
        [0.134, 0.094, 0.061],
        PATINA,
        MID,
    )
    for i in np.linspace(0, 1, 6):
        a, b = -1 - 0.51 * i, 3.54 + 0.46 * i
        rod([(a, 0.23, b), (a - 0.23, 0.28, b + 0.06)], [0.061, 0.014], PATINA, TRIM)
        rod([(a, 0.23, b), (a - 0.07, 0.25, b + 0.24)], [0.054, 0.015], PATINA, TRIM)
    f = west(-29.35)
    arc(g, f, v, 9.3, 0.92, 0.21, 0.27, LIME, CLOSE, 20, True)
    arc(g, f, v, 9.3, 0.61, 0.09, 0.19, WARM, TRIM, 16, True)
    for s in (-1, 1):
        g.strips(
            [
                f(v + s * (0.78 + 0.78 * t), 10.02 - 0.71 * t - 0.31 * sin(pi * t), 0.17)
                for t in np.linspace(0, 1, 10)
            ],
            0.17,
            LIME,
            CLOSE,
        )


def cartouche(g):
    for line, y in [
        ("CE MONUMENT A ETE CONSACRE", 29.31),
        ("PAR LA REPUBLIQUE", 28.58),
        ("A LA GLOIRE DE L ART FRANCAIS", 27.84),
    ]:
        inscription(g, frame(pi / 2, (-27.64, 0, 0)), line, y, 0.041, 0.067, LETTER)
    for sign in (-1, 1):
        for v in (6.91, 13.71):
            u = sign * v
            g.box(-28.14, u - 1.42, -27.1, u + 1.42, 27.28, 30.74, STONE)
            g.box(-28.81, u - 1.72, -27.16, u + 1.72, 27.25, 27.61, LIME)
            for s in [-1, 1]:
                robed(
                    g,
                    (-28.2, u + s * 0.51, 27.57),
                    2.29 if s < 0 else 2.71,
                    pi / 2 + s * 0.28,
                    "saint",
                    s,
                    0.62,
                    TRIM,
                )
    for u in np.linspace(-15.06, 15.06, 52):
        g.box(-28.03, u - 0.082, -27.19, u + 0.082, 30.21, 30.62, TRIMSTONE, TRIM)


def gate(g, b):
    # Wrought iron scrolls with a circular fanlight under the inner arch.
    f = west(-24.63)
    for x in np.linspace(-3.78, 3.78, 19):
        h = 15.92 + (4.14**2 - x * x) ** 0.5
        g.beam(f(x, b, 0.146), f(x, h, 0.146), 0.075, COPPER, CLOSE)
    for y in [b + 0.47, b + 3.26, b + 6.04, 15.92]:
        g.beam(f(-4.11, y, 0.163), f(4.11, y, 0.163), 0.139, COPPER, CLOSE)
    for k in range(-4, 5):
        cx = k * 0.842
        for sign in (-1, 1):
            for cy in [b + 1.76, b + 4.64, b + 7.61]:
                pts = []
                for t in np.linspace(0, 1, 14):
                    r = 0.075 + 0.37 * t
                    a = t * pi * 2.52
                    pts.append(
                        f(cx + sign * (0.23 + 0.46 * r * cos(a)), cy + 1.73 * r * sin(a), 0.207)
                    )
                g.strips(pts, 0.053, GILT, TRIM)
    for r in (0.64, 1.18, 2.45, 3.61):
        arc(g, f, 0, 15.92, r, 0.082, 0.231, GILT, CLOSE, n=21)
    # A scalloped shell fills the lunette above the door.
    g.beam(f(-3.73, 19.93, 0.32), f(3.73, 19.93, 0.32), 0.7, LIME, MID, 0.31)
    for a in np.linspace(0.09, pi - 0.09, 17):
        g.beam(
            f(0, 20.12, 0.13),
            f(3.42 * cos(a), 20.12 + 3.64 * sin(a), 0.213),
            0.164,
            TRIMSTONE,
            CLOSE,
        )
    p = frame(pi / 2, (-25.08, 0, 20.07))

    # Reclining, draped allegory.
    def limb(pts, widths, mat=LIME):
        pipe(g, [p(*a) for a in pts], widths, mat, TRIM, 7, True)

    limb(
        [(-2.01, 0.22, 0.11), (-0.91, 0.24, 0.32), (-0.11, 0.16, 0.41), (0.45, 0.17, 0.41)],
        [0.12, 0.31, 0.44, 0.28],
        STONE,
    )
    limb(
        [(0.14, 0.08, 0.28), (0.19, 0.12, 0.81), (0.27, 0.01, 1.31), (0.16, 0.02, 1.54)],
        [0.35, 0.27, 0.39, 0.18],
    )
    bulb(g, p, (0.15, 0.09, 1.71), (0.19, 0.21, 0.25), LIME, TRIM)
    limb([(0.51, 0.08, 1.26), (0.91, 0.18, 0.85), (1.39, 0.26, 0.56)], [0.123, 0.111, 0.074])
    limb([(0.04, 0.06, 1.26), (-0.13, 0.37, 0.69), (-0.23, 0.52, 0.32)], [0.132, 0.099, 0.071])
    for y in (0.22, 0.36, 0.48):
        limb(
            [(-1.89, 0.32, 0.107), (-0.85, 0.54, 0.11 + y * 0.43), (0.02, 0.49, y)],
            [0.061, 0.07, 0.092],
            WARM,
        )
