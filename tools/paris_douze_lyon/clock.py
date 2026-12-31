"""Lyon, the clock tower. Four glass dials, sculpted brackets and ribbed crown."""

import itertools
from math import cos, pi, sin, tau

import numpy as np
from paris_douze_lyon.carving import (
    COPPER,
    EDGE,
    GLOW,
    IRON,
    MID,
    MILK,
    NAVY,
    NEAR,
    NIGHT,
    PEARL,
    RIB,
    SOOT,
    ZINC,
    casing,
    ellipse,
    fan,
    line,
    mould,
)
from paris_halles_mesh import FAR, LIME, SHADE, STONE, WARM
from paris_industrial import loft
from paris_statues import block, bulb, frame, panel


def numeral(g, p, j, glyphs):
    # Gilt separators sit between numerals. Use IIII on the clock, not IV.
    theta = j * tau / 12
    c, s = cos(theta), sin(theta)

    def map_uv(u, v):
        return u * c + (2.43 + v) * s, 48.91 - u * s + (2.43 + v) * c

    def mark(u, v, x, y, w):
        line(g, p, *map_uv(u, v), *map_uv(x, y), 5.355, w, NAVY)

    span = sum(0.25 if glyph == "I" else 0.52 for glyph in glyphs)
    u = -span / 2
    for glyph in glyphs:
        w = 0.25 if glyph == "I" else 0.52
        if glyph == "I":
            mark(u + 0.125, -0.435, u + 0.125, 0.435, 0.109)
        elif glyph == "X":
            mark(u + 0.072, 0.44, u + 0.449, -0.44, 0.103)
            mark(u + 0.454, 0.44, u + 0.074, -0.44, 0.059)
        else:
            mark(u + 0.07, 0.432, u + 0.254, -0.455, 0.108)
            mark(u + 0.46, 0.428, u + 0.27, -0.452, 0.064)
        mark(u + 0.012, 0.438, u + w - 0.012, 0.438, 0.046)
        if glyph != "V":
            mark(u + 0.012, -0.438, u + w - 0.012, -0.438, 0.046)
        u += w


def dial(g, p):
    y = 48.91
    # Milk-white glass and chase-work. All faces show 10:09.
    ellipse(g, p, 0, 5.292, y, 3.37, 3.37, MILK, n=52)
    for r, width, d, mat, reach in [
        (3.33, 0.115, 5.314, SOOT, FAR),
        (3.25, 0.04, 5.327, COPPER, MID),
        (3.022, 0.028, 5.328, IRON, FAR),
        (2.961, 0.031, 5.353, COPPER, MID),
        (1.953, 0.044, 5.364, COPPER, FAR),
        (1.87, 0.024, 5.368, IRON, MID),
        (1.793, 0.046, 5.363, COPPER, FAR),
        (0.734, 0.035, 5.368, COPPER, NEAR),
    ]:
        mould(g, p, 0, d, y, r, r, width, mat, reach, n=52)
    for j in range(60):
        a = tau * j / 60
        c, s = cos(a), sin(a)
        if j % 5 == 0:
            ellipse(g, p, 3.12 * s, 5.34, y + 3.12 * c, 0.064, 0.064, NAVY, MID, n=8)
        else:
            line(
                g,
                p,
                3.067 * s,
                y + 3.067 * c,
                3.167 * s,
                y + 3.167 * c,
                5.342,
                0.04,
                NAVY,
                MID,
            )
        if j % 5 != 0:
            continue
        a += pi / 12
        c, s = cos(a), sin(a)

        def segment(u, v, x, z, w, d, mat, reach, s=s, c=c):
            line(
                g,
                p,
                s * v + c * u,
                y + c * v - s * u,
                s * z + c * x,
                y + c * z - s * x,
                d,
                w,
                mat,
                reach,
            )

        segment(0, 0.29, 0, 3.19, 0.062, 5.373, IRON, FAR)
        segment(0, 0.38, 0, 3.16, 0.037, 5.388, COPPER, MID)
        for side in (-1, 1):
            segment(0, 1.63, side * 0.102, 1.838, 0.05, 5.384, SOOT, MID)
            segment(side * 0.102, 1.838, 0, 2.035, 0.05, 5.384, SOOT, MID)
            segment(0, 2.74, side * 0.087, 2.93, 0.038, 5.381, SOOT, NEAR)
            segment(side * 0.087, 2.93, 0, 3.01, 0.04, 5.381, SOOT, NEAR)
            # Fine tracery from centre disc to chapter ring.
            segment(0, 0.60, side * 0.09, 1.02, 0.024, 5.35, COPPER, NEAR)
            segment(side * 0.09, 1.02, 0, 1.36, 0.024, 5.35, COPPER, NEAR)
    for j, digits in enumerate(
        ("XII", "I", "II", "III", "IIII", "V", "VI", "VII", "VIII", "IX", "X", "XI")
    ):
        numeral(g, p, j, digits)
    # Hands are built in relief, including the tail and pear-shaped terminals.
    for a, r, w, d in [
        (tau * (10 + 9 / 60) / 12, 2.10, 0.109, 5.444),
        (tau * 9 / 60, 3.073, 0.081, 5.514),
    ]:
        c, s = cos(a), sin(a)

        def f(u, v, c=c, s=s, d=d):
            return p(c * u + s * v, d, y + c * v - s * u)

        curve = [
            (-0.74, 0),
            (-0.58, w),
            (-0.34, 0.116),
            (-0.28, 0.071),
            (0.3, 0.078),
            (0.5, 0.128),
            (0.7, 0.117),
            (0.92, 0.088),
            (r - 0.59, w * 1.14),
            (r - 0.51, w * 1.65),
            (r - 0.43, w * 1.39),
            (r - 0.37, w * 1.99),
            (r - 0.24, w * 2.0),
            (r - 0.15, w * 0.94),
            (r - 0.07, w),
            (r, 0.0),
        ]
        for (x0, w0), (x1, w1) in itertools.pairwise(curve):
            g.quad(f(-w0, x0), f(w0, x0), f(w1, x1), f(-w1, x1), NAVY)
        line(
            g,
            p,
            -s * 0.59,
            y - c * 0.59,
            s * (r - 0.22),
            y + c * (r - 0.22),
            d + 0.014,
            0.033,
            (0, (40, 81, 136)),
            MID,
        )
    bulb(g, p, (0, 5.517, y), (0.241, 0.14, 0.241), NAVY, FAR, n=12)
    ellipse(g, p, 0, 5.663, y, 0.083, 0.083, COPPER, MID, n=12)

    # The stone moulding throws a short shadow onto the actual dial plane.
    for r, width, d, z, mat in [
        (4.009, 0.12, 5.348, 0.117, SHADE),
        (3.889, 0.261, 5.508, 0.160, LIME),
        (3.628, 0.183, 5.507, -0.084, PEARL),
        (3.445, 0.121, 5.424, -0.138, WARM),
    ]:
        mould(g, p, 0, d, y, r, r, width, mat, FAR, n=56, depth=-z)
    # Wreath of low-poly egg-and-dart reliefs. Each facet retains its bevel.
    for i in range(48):
        a = tau * i / 48
        c, s = cos(a), sin(a)

        def bead(u, v, d, c=c, s=s):
            return p(u * c + v * s, d, y + v * c - u * s)

        for e in (-1, 1):
            g.quad(
                bead(0, 3.406, 5.512),
                bead(e * 0.212, 3.571, 5.552),
                bead(e * 0.184, 3.84, 5.541),
                bead(0, 3.913, 5.479),
                LIME,
                MID,
            )
            g.tri(
                bead(0, 3.406, 5.512),
                bead(e * 0.212, 3.571, 5.553),
                bead(0, 3.71, 5.695),
                PEARL,
                MID,
            )
            g.quad(
                bead(e * 0.212, 3.571, 5.553),
                bead(e * 0.184, 3.84, 5.541),
                bead(0, 3.913, 5.479),
                bead(0, 3.71, 5.695),
                STONE,
                MID,
            )
    for i in range(4):
        a = pi * 0.5 * i
        c, s = cos(a), sin(a)

        def corner(u, v, h, c=c, s=s):
            return p(u * c - h * s, v, y + h * c + u * s)

        for dx, dy in ((3.83, 2.69), (2.69, 3.83), (3.245, 3.245)):
            r = 0.34 if dx == dy else 0.245
            mould(
                g, corner, dx, 5.37, dy, r, r, r * 0.75, PEARL, MID, n=10, depth=0.104
            )
            ellipse(g, corner, dx, 5.28, dy, r * 0.29, r * 0.29, SHADE, MID, 8)
        for sx, sy in (
            ((4.07, 2.64), (4.07, 4.07)),
            ((2.64, 4.07), (4.07, 4.07)),
            ((3.8, 3.8), (2.72, 2.72)),
        ):
            line(g, corner, *sx, *sy, 5.296, 0.089, PEARL, MID)
        bulb(g, corner, (0, 5.40, 4.025), (0.43, 0.279, 0.412), STONE, MID, n=6, m=3)
        for sign in (-1, 1):
            line(
                g,
                corner,
                0.154 * sign,
                4.08,
                0.67 * sign,
                4.27,
                5.459,
                0.114,
                PEARL,
                NEAR,
            )


def gallery(g, p):
    # Gallery under the clocks. Projecting dentils are corbelled into the shaft.
    for x in np.linspace(-4.44, 4.44, 7):
        for d, w, y, t, color in [
            (4.72, 0.258, 40.5, 41.08, WARM),
            (4.994, 0.291, 41.08, 41.72, STONE),
            (5.288, 0.336, 41.72, 42.15, LIME),
            (5.43, 0.395, 42.15, 42.36, PEARL),
        ]:
            block(g, p, x - w, x + w, 4.34, d, y, t, color, MID)
        bulb(g, p, (x, 4.684, 40.51), (0.218, 0.142, 0.294), LIME, NEAR, n=6, m=3)
    # A dormer, balustrade and the narrow cornice over the dial.
    block(g, p, -3.39, 3.39, 5.19, 5.77, 54.32, 54.53, LIME)
    block(g, p, -2.62, 2.62, 5.22, 5.953, 54.49, 54.79, WARM)
    block(g, p, -2.77, 2.77, 5.2, 5.983, 55.55, 55.71, LIME, MID)
    for x in np.linspace(-2.51, 2.51, 16):
        block(g, p, x - 0.068, x + 0.068, 5.654, 5.839, 54.746, 55.579, STONE, MID)
        block(g, p, x - 0.093, x + 0.093, 5.637, 5.88, 55.013, 55.335, PEARL, NEAR)
    for s in (-1, 1):
        block(g, p, 4.02 * s, 5.22 * s, 4.31, 5.24, 55.26, 57.12, LIME)
        block(g, p, 3.91 * s, 5.32 * s, 4.29, 5.391, 57.1, 57.43, PEARL)
        block(g, p, 3.94 * s, 5.28 * s, 4.36, 5.309, 56.82, 56.94, WARM, MID)
        bulb(
            g, p, (4.581 * s, 4.856, 57.713), (0.36, 0.36, 0.404), STONE, MID, n=8, m=4
        )
    block(g, p, -1.265, 1.265, 4.26, 5.23, 55.14, 57.07, LIME)
    panel(g, p, -0.633, 0.633, 5.265, 55.33, 56.89, NIGHT, FAR)
    for x in (-0.38, 0, 0.38):
        panel(g, p, x - 0.052, x + 0.052, 5.313, 55.33, 56.95, IRON, NEAR)
    g.tri(p(-1.61, 5.33, 57.12), p(1.61, 5.33, 57.12), p(0, 5.33, 58.087), STONE)
    for s in (-1, 1):
        g.beam(p(s * 1.67, 5.31, 57.09), p(0, 5.31, 58.092), 0.214, PEARL, FAR, 0.348)
    block(g, p, -1.63, 1.63, 4.31, 5.48, 57.0, 57.22, PEARL)


def shaft(g, p, front):
    # Slit windows, rosette and arched balcony below the clock.
    for x in (-1.71, 0, 1.71):
        fan(g, p, x, 4.448, 38.17, 0.411, 0.42, 36.03, NIGHT, n=8)
        casing(g, p, x, 4.531, 38.17, 0.58, 0.584, 36.02, 0.134, STONE, MID, 0.064, n=8)
        for h in np.arange(36.17, 38.19, 0.235):
            panel(g, p, x - 0.386, x + 0.386, 4.494, h, h + 0.042, RIB, NEAR)
    if not front:
        return
    block(g, p, -1.89, 1.89, 4.28, 4.956, 17.38, 18.05, STONE)
    panel(g, p, -1.154, 1.154, 4.453, 18.05, 24.594, GLOW, FAR)
    for x in (-1.34, 1.34):
        block(g, p, x - 0.119, x + 0.119, 4.33, 4.61, 18.046, 24.721, LIME)
    for x in (-0.7, 0, 0.7):
        panel(g, p, x - 0.052, x + 0.052, 4.513, 18.049, 24.64, NIGHT, MID)
    for h in (19.3, 20.36, 21.42, 22.48, 23.54):
        panel(g, p, -1.15, 1.15, 4.517, h, h + 0.071, NIGHT, MID)
    for d, w, y, t, m in [
        (4.89, 1.556, 24.621, 24.92, LIME),
        (4.77, 1.83, 24.92, 25.79, WARM),
        (5.165, 1.874, 25.79, 26.01, LIME),
        (5.445, 2.279, 26.27, 26.71, STONE),
        (5.59, 2.407, 26.68, 27.05, PEARL),
        (5.511, 2.371, 27.05, 28.015, STONE),
        (5.638, 2.44, 28.015, 28.122, PEARL),
    ]:
        block(g, p, -w, w, 4.21, d, y, t, m)
    for x in (-1.51, -0.81, 0, 0.81, 1.51):
        g.beam(p(x, 4.432, 24.72), p(x, 5.261, 26.53), 0.278, LIME, MID)
    for x in np.arange(-2, 2.015, 0.255):
        panel(g, p, x - 0.038, x + 0.038, 5.543, 27.23, 27.89, WARM, MID)
    fan(g, p, 0, 4.52, 31.43, 1.468, 1.836, 27.41, GLOW)
    casing(g, p, 0, 4.725, 31.43, 1.636, 2.022, 27.31, 0.191, SOOT)
    casing(g, p, 0, 4.913, 31.43, 1.985, 2.376, 27.31, 0.364, WARM, FAR, 0.196)
    casing(g, p, 0, 5.048, 31.43, 2.213, 2.64, 27.74, 0.241, PEARL, FAR, 0.133)
    for x in np.arange(-1.115, 1.2, 0.37):
        panel(
            g,
            p,
            x - 0.04,
            x + 0.04,
            4.554,
            27.92,
            31.411 + 1.828 * (1 - (x / 1.49) ** 2) ** 0.5,
            SOOT,
            MID,
        )
    panel(g, p, -1.449, 1.449, 4.589, 29.89, 30.019, SOOT, FAR)
    mould(g, p, 0, 5.225, 31.43, 2.428, 2.914, 0.279, ZINC, FAR, pi, 21, 0.224)
    for x in (-3.72, 3.72):
        block(g, p, x - 0.208, x + 0.208, 4.34, 4.64, 35.04, 40.4, LIME, MID)
        for h in (35.18, 35.82, 39.46, 39.97):
            block(g, p, x - 0.389, x + 0.389, 4.34, 4.81, h, h + 0.188, WARM, MID)
        bulb(g, p, (x, 4.714, 38.839), (0.417, 0.3, 0.619), STONE, MID)
    bulb(g, p, (0, 5.165, 34.399), (0.431, 0.405, 0.627), LIME)
    for sign in (-1, 1):
        bulb(g, p, (sign * 1.63, 4.782, 23.89), (0.381, 0.31, 0.674), LIME, MID, n=7)
        g.beam(
            p(sign * 1.64, 4.49, 23.025), p(sign * 1.64, 5.08, 24.671), 0.25, WARM, MID
        )
    panel(g, p, -1.44, 1.44, 4.523, 11.67, 15.92, NIGHT, FAR)
    for h in (12.57, 15.065):
        panel(g, p, -1.44, 1.44, 4.548, h, h + 0.073, IRON, MID)


def crown(g):
    # The curved cap is a dome of four folded sectors with raised metal seams.
    profile = [
        (58.71, 4.465),
        (59.2, 4.29),
        (60.3, 4.211),
        (61.3, 4.117),
        (62.34, 3.935),
        (63.4, 3.635),
        (64.45, 3.133),
        (65.5, 2.588),
        (66.37, 2.055),
        (67.16, 1.645),
    ]
    for i in range(4):
        p = frame(i * pi / 2)

        def rib(u, h, r, p=p):
            return p(r * u, r * (1 - 0.09 * u * u), h)

        for j in range(10):
            a, b = (j - 5) * 0.18182, (j - 4) * 0.18182
            for (h, r), (H, R) in itertools.pairwise(profile):
                g.quad(rib(a, h, r), rib(b, h, r), rib(b, H, R), rib(a, H, R), ZINC)
            if j % 2 == 0:
                g.strips(
                    [rib(a, h, r + 0.051) for h, r in profile], 0.113, RIB, FAR, 0.133
                )
            else:
                g.strips(
                    [rib(a, h, r + 0.039) for h, r in profile], 0.058, EDGE, MID, 0.064
                )
        block(g, p, -1.28, 1.28, 1.29, 1.65, 68.115, 70.0, RIB)
        ellipse(g, p, 0, 1.687, 69.07, 0.52, 0.52, SOOT)
        mould(g, p, 0, 1.729, 69.07, 0.608, 0.608, 0.094, EDGE, MID, n=16)
        for x in (-1.265, 1.265):
            block(g, p, x - 0.092, x + 0.092, 1.51, 1.715, 68.3, 69.996, EDGE, MID)
    for y, h, r, m in [
        (67.09, 67.349, 1.788, EDGE),
        (67.346, 67.831, 1.562, RIB),
        (67.819, 68.117, 1.795, ZINC),
        (68.104, 68.314, 1.93, EDGE),
        (68.255, 70.117, 1.571, RIB),
        (70.093, 70.344, 1.818, EDGE),
    ]:
        g.box(-r, -r, r, r, y, h, m)
    rings = [
        [(x * r, z * r, y) for x, z in [(-1, -1), (1, -1), (1, 1), (-1, 1)]]
        for y, r in [(70.298, 1.822), (70.87, 1.377), (71.58, 0.967), (72.238, 0.131)]
    ]
    loft(g, rings, ZINC, FAR)
    g.post((0, 0), 0.064, 72.19, 74.817, SOOT, FAR)
    bulb(g, frame(), (0, 0, 72.329), (0.157, 0.157, 0.21), COPPER, FAR)
    g.beam((-0.486, 0, 73.867), (0.486, 0, 73.867), 0.061, SOOT, MID)


def clocktower(g):
    g.box(-4.379, -4.393, 4.379, 4.393, 10.06, 42.45, LIME)
    for y, h, r, m in [
        (11.57, 12.715, 4.455, WARM),
        (12.715, 12.954, 4.507, STONE),
        (39.968, 40.202, 4.61, STONE),
        (40.203, 40.467, 4.741, PEARL),
        (41.758, 42.359, 5.039, WARM),
        (42.359, 42.668, 5.461, STONE),
        (42.661, 43.142, 5.665, PEARL),
        (43.142, 43.365, 5.488, WARM),
        (43.365, 54.716, 5.206, LIME),
        (53.964, 54.273, 5.391, STONE),
        (54.266, 54.548, 5.715, WARM),
        (54.536, 54.993, 5.879, PEARL),
        (54.991, 56.883, 4.779, STONE),
        (56.873, 57.148, 4.916, PEARL),
        (57.092, 59.108, 4.321, WARM),
        (58.727, 59.139, 4.589, EDGE),
    ]:
        g.box(-r, -r, r, r, y, h, m, bottom=(r > 4.5))
    for i in range(4):
        p = frame(i * pi / 2)
        shaft(g, p, i in (0, 3))
        gallery(g, p)
        dial(g, p)
    crown(g)
