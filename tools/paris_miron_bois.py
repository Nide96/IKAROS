"""Half-timbered gables at the corner of Miron and Cloche-Perce."""

from itertools import pairwise
from math import pi, sin

import numpy as np
from paris_cite_letters import inscription
from paris_halles_mesh import (
    CLOSE,
    FAR,
    GLASS,
    IRON,
    LIME,
    MID,
    SHADE,
    SLATE,
    STONE,
    TRIM,
    ZINC,
)
from paris_industrial import loft, pipe
from paris_marais_hotels import Face

COB = (0, (215, 187, 156))
LATH = (0, (227, 203, 169))
OAK = (0, (91, 67, 52))
AGED = (0, (119, 95, 78))
BROWN = (0, (65, 48, 39))
CHERRY = (0, (110, 50, 37))
WALNUT = (0, (72, 39, 31))
BLACK = (0, (39, 36, 34))
CREAM = (0, (244, 224, 179))
BLUE = (0, (31, 57, 78))
GREEN = (0, (20, 85, 67))
SLATE_GLASS = (19, (49, 64, 69))
CURTAIN = (0, (178, 164, 146))
V = 0.02
W = 5.04


def timber(f, a, low, b, high, width=0.145, material=OAK, d=0.076, reach=MID):
    """Beam face with a worn arris running along the grain."""
    p = f.p
    g = f.g
    g.beam(p(a, low, d), p(b, high, d), width, material, reach, width, True)
    if abs(high - low) > 1.3 and width > 0.12:
        s = width * 0.22
        f.g.quad(
            p(a - s, low, d + width * 0.52),
            p(a - s + 0.016, low, d + width * 0.52),
            p(b - s + 0.008, high, d + width * 0.52),
            p(b - s, high, d + width * 0.52),
            AGED,
            TRIM,
        )


def window(f, x, bottom, top, w, row, *, open_leaf=False, planter=False):
    """Two casements and their leaded panes. A few have an open right leaf."""
    p, g = f.p, f.g
    ink = (WALNUT, CHERRY, OAK, CHERRY)[row % 4]
    f.panel(x, w + 0.08, bottom - 0.055, top + 0.036, 0.055, BLACK)
    for side in (-1, 1):
        cx = x + side * w * 0.244
        if open_leaf and side == 1:
            f.panel(cx, w * 0.45, bottom + 0.06, top - 0.06, 0.088, (0, (31, 26, 22)))
            # The leaf opens inwards. One edge is in shadow behind the reveal.
            f.panel(
                cx + w * 0.148, w * 0.063, bottom + 0.05, top - 0.05, 0.117, ink, CLOSE
            )
            continue
        glass = (
            CURTAIN if row == 1 and x < 2 else GLASS if row % 3 == 2 else SLATE_GLASS
        )
        f.panel(cx, w * 0.472, bottom + 0.03, top - 0.03, 0.082, glass)
        f.panel(cx, 0.029, bottom + 0.03, top - 0.03, 0.123, ink, CLOSE)
        for h in np.linspace(bottom, top, max(4, round((top - bottom) / 0.34) + 1))[
            1:-1
        ]:
            f.panel(cx, w * 0.475, h - 0.017, h + 0.017, 0.128, ink, CLOSE)
    for u in (x - w / 2, x, x + w / 2):
        f.panel(u, 0.074, bottom - 0.026, top + 0.028, 0.139, ink)
    for h in (bottom, top):
        f.band(x, w + 0.11, h, 0.077, 0.171, ink, CLOSE)
    if top - bottom > 1.8:
        f.band(x, w + 0.04, top - 0.46, 0.088, 0.153, ink, CLOSE)
    if row < 3:
        for dy in (0.09, 0.28):
            g.beam(
                p(x - 0.57 * w, bottom + dy, 0.205),
                p(x + 0.57 * w, bottom + dy, 0.205),
                0.033,
                IRON,
                CLOSE,
            )
        for dx in (-0.46, 0.46):
            g.beam(
                p(x + dx * w, bottom, 0.205),
                p(x + dx * w, bottom + 0.29, 0.205),
                0.04,
                IRON,
                CLOSE,
            )
    if planter:
        for i in range(-1, 2):
            u, v, _ = p(x + i * 0.17, bottom, 0.249)
            g.post((u, v), 0.091, bottom - 0.17, bottom + 0.048, IRON, TRIM, 7)
            g.post(
                (u, v),
                0.077,
                bottom + 0.044,
                bottom + 0.124 + 0.035 * (i == 0),
                (0, (73, 97, 48)),
                TRIM,
                6,
            )


def storey(f, a, b, bottom, top, row, right):
    """The Faucheur is close-studded, the Mouton has braces and a side cross."""
    centres = (1.03, 2.96) if right else (-2.77, -1.053)
    w = 1.28 if right else 1.06
    low = bottom + (0.70 if right else 0.96)
    high = top - 0.215
    if row == 2 and right:
        low += 0.35
    for j, u in enumerate(centres):
        for v in (u - w * 0.5 - 0.087, u + w * 0.5 + 0.087):
            timber(f, v, bottom, v, top, 0.146, AGED)
        if right:
            for k in (-1, 0, 1):
                timber(f, u + k * w * 0.466, bottom + 0.055, u, low - 0.04, 0.103, AGED)
        else:
            for k in (-1, 1):
                timber(
                    f,
                    u + k * 0.175,
                    bottom + 0.04,
                    u + k * 0.175,
                    low - 0.03,
                    0.11,
                    AGED,
                )
        window(
            f,
            u,
            low,
            high,
            w,
            row,
            open_leaf=(not right and row in (0, 3) and j == 1),
            planter=row == 2,
        )
    if right:
        for l, r in [(3.72, 4.91), (4.91, 3.72)]:
            timber(f, l, bottom + 0.05, r, top - 0.02, 0.13, OAK)
        timber(f, 1.81, bottom, 2.17, top, 0.126, OAK)
    else:
        timber(f, a + 0.10, bottom, -3.39, top, 0.144, AGED)
        timber(f, -1.865, bottom, -1.87, top, 0.147, OAK)
    for u in (a + 0.067, b - 0.064):
        timber(f, u, bottom, u, top, 0.178, OAK, 0.088)
    # The first three floor beams meet at the party wall. A continuous beam
    # avoids drawing the two coincident end caps at each junction.
    if not right:
        end = W if row < 3 else b
        f.band((a + end) * 0.5, end - a, top, 0.205, 0.194, OAK)
        f.band((a + end) * 0.5, end - a, top - 0.071, 0.036, 0.204, AGED, CLOSE)


def gable(g, f, a, b, top, h, ridge, *, right):
    # The projecting hood of the Mouton has its own truss separated from
    # the plaster infill. Both roofs run perpendicular to the street.
    m = 2.39 if right else -2.30
    mat = COB if right else LATH
    back = -10.22
    g.tri((a, V, h), (b, V, h), (m, V, ridge), mat)
    g.tri((m, back, ridge), (b, back, h), (a, back, h), mat)
    out = 0.51 if right else 0.255
    for x in (a, b):
        g.quad(
            (x, back - 0.08, h),
            (x, out, h),
            (m, out, ridge),
            (m, back - 0.08, ridge),
            SLATE,
        )
        g.beam((x, out, h), (m, out, ridge), 0.185, OAK, FAR, 0.19, True)
        g.beam(
            (x, out + 0.026, h + 0.106),
            (m, out + 0.026, ridge + 0.094),
            0.095,
            ZINC,
            MID,
        )
        g.beam((x, back, h), (x, out, h), 0.124, ZINC, MID)
        g.beam((x, V, h - 0.59), (x, out, h), 0.134, OAK, CLOSE)
        for r in (0.19, 0.48, 0.74):
            ux = x + (m - x) * r
            y = h + (ridge - h) * r - 0.082
            g.beam((ux, V, y), (ux, out, y), 0.109, BROWN, CLOSE)
    g.beam((m, back - 0.07, ridge), (m, out, ridge), 0.09, ZINC, FAR)
    crown = ridge - (0.79 if right else 1.31)
    sill = top + (0.92 if right else 1.09)
    width = 1.33 if right else 1.18
    window(f, m, sill, crown, width, 4, open_leaf=right)
    for sign in (-1, 1):
        x = m + sign * (width / 2 + 0.088)
        timber(f, x, top, x, crown + 0.04, 0.14, OAK)
        if right:
            timber(f, x, top + 0.044, m, sill, 0.124, AGED)
            timber(f, m + sign * 1.50, top, m + sign * 1.50, h + 0.40, 0.147, AGED)
        else:
            x = m + sign * 1.25
            corner = a if sign < 0 else b
            timber(
                f,
                x,
                top,
                x,
                ridge - (ridge - h) * abs((x - m) / (corner - m)),
                0.134,
                AGED,
            )
    for x in (a + 0.084, b - 0.084):
        timber(f, x, top, x, h + 0.09, 0.159, OAK)
        timber(f, x, h, m, ridge, 0.165, OAK)
    timber(f, m, top, m, sill, 0.106, AGED)
    timber(f, m, crown, m, ridge, 0.153, OAK)
    f.band(m, width + 0.33, crown + 0.045, 0.118, 0.165, OAK)
    if right:
        beam = ridge - 0.93
        timber(f, m - 1.03, beam, m + 1.16, beam, 0.157, OAK, out - 0.03)
        timber(f, m, beam, m, ridge, 0.172, OAK, out - 0.03)
        for s in (-1, 1):
            p = [
                (
                    m + s * (1.60 - 0.93 * t),
                    out - 0.11,
                    h + 0.03 + (beam - h) * sin(t * pi / 2),
                )
                for t in np.linspace(0, 1, 7)
            ]
            g.strips(p, 0.117, AGED, CLOSE)
    else:
        g.box(-3.89, -4.18, -3.41, -3.18, h - 0.32, ridge + 0.23, STONE, cap=ZINC)
        g.box(-3.97, -4.25, -3.33, -3.1, ridge + 0.19, ridge + 0.32, SHADE)


def side(g, levels, eaves, grade):
    f = Face(g, (W, 0), (W, -1))
    for j, (lo, hi) in enumerate(pairwise([*levels, eaves])):
        for pos in (0.15, 1.02, 2.78, 4.45, 6.16, 7.63, 9.82):
            timber(f, pos, lo, pos, hi, 0.146, AGED)
        for a, b in [(1.02, 2.78), (2.78, 4.45), (4.45, 6.16)]:
            if j < 3 or b < 4:
                timber(f, a, lo, b, hi, 0.143, AGED)
                if a < 2:
                    timber(f, b, lo, a, hi, 0.124, OAK)
        f.band(5.1, 10.18, hi, 0.165, 0.178, OAK)
        if j < 3:
            window(f, 8.77, lo + 0.91, hi - 0.22, 1.17, j)
            f.panel(6.76, 0.36, lo + 0.28, lo + 0.55, 0.079, BLACK, CLOSE)
    f.band(5.04, 10.35, levels[0] - 0.178, 0.38, 0.205, BROWN)
    for i, c in enumerate((2.02, 4.42, 6.67, 9.11)):
        y = grade + (0.15 if i in (0, 3) else 1.03)
        width = 1.27 if i == 0 else 0.78
        f.panel(c, width, y, grade + 2.64, 0.045, BLACK)
        for u in np.linspace(c - width / 2, c + width / 2, 8):
            f.panel(u, 0.046, y, grade + 2.67, 0.077, IRON, CLOSE)
        f.band(c, width + 0.24, grade + 2.78, 0.23, 0.087, STONE)
    f.panel(0.427, 0.556, grade + 2.04, grade + 2.674, 0.078, GREEN, CLOSE)
    f.panel(0.427, 0.494, grade + 2.066, grade + 2.627, 0.093, BLUE, CLOSE)
    for text, dy in (("RUE", 2.50), ("CLOCHE", 2.36), ("PERCE", 2.22)):
        letters(f, text, 0.427, grade + dy, 0.106, 0.014, CREAM, TRIM)
    pipe(g, [(W + 0.144, -1.02, y) for y in (grade - 0.2, eaves)], 0.067, ZINC, MID, 7)


def letters(f, text, x, y, d, size, colour, reach=CLOSE):
    inscription(f.g, lambda u, z, h: f.p(x + u, h, z), text, y, d, size, colour, reach)


def shopfronts(g, y):
    # The stone ground floor sits behind the heavy beam at the foot of the
    # plaster. Dark frames at No. 11, red-brown bar windows at No. 13.
    f = Face(g, (0, V), (1, V))
    for u, w in [
        (-3.98, 0.2),
        (-1.73, 0.27),
        (-0.272, 0.29),
        (0.34, 0.52),
        (4.46, 1.16),
    ]:
        f.band(u, w, y + 1.39, 3.24, 0.146, STONE, FAR)
        f.band(u, w + 0.084, y + 2.98, 0.108, 0.188, LIME)
        for yy in np.arange(0.46, 2.87, 0.445):
            f.panel(u, w, y + yy - 0.012, y + yy + 0.012, 0.151, SHADE, TRIM)
    # The wine cellar occupies only the left-hand portion.
    f.panel(-2.87, 2.034, y - 0.17, y + 2.82, 0.06, BLACK)
    for u in (-3.38, -2.36):
        f.panel(u, 0.941, y + 0.26, y + 2.58, 0.082, SLATE_GLASS)
    for k in range(3):
        h = y + 0.38 + 0.46 * k
        f.band(-2.365, 0.926, h, 0.055, 0.116, AGED, CLOSE)
        for j in range(5):
            u = -2.7 + 0.17 * j
            col = (GREEN, WALNUT, AGED)[(j + k) % 3]
            f.panel(u, 0.107, h, h + 0.213, 0.124, col, TRIM)
            f.panel(u, 0.05, h + 0.195, h + 0.308, 0.129, col, TRIM)
            f.panel(u, 0.094, h + 0.056, h + 0.153, 0.132, CREAM, TRIM)
    f.panel(-0.961, 1.02, y - 0.126, y + 2.488, 0.058, (0, (74, 84, 71)))
    for u in np.linspace(-1.32, -0.61, 6):
        f.panel(u, 0.018, y, y + 2.45, 0.073, BROWN, CLOSE)
    f.band(-2.849, 2.28, y + 2.938, 0.347, 0.199, (0, (210, 181, 115)))
    letters(f, "VINOSFERA", -2.85, y + 2.849, 0.235, 0.044, BLACK)
    g.beam(
        f.p(-2.646, y + 3.035, 0.235), f.p(-2.602, y + 3.076, 0.235), 0.018, BLACK, TRIM
    )
    letters(f, "CAVE A VINS", -2.375, y + 2.011, 0.123, 0.018, CREAM, TRIM)
    f.band(-1.72, 0.081, y + 3.031, 0.54, 0.701, BLACK, CLOSE)
    for sign in (-1, 1):
        plaque = Face(
            g, (-1.72 + 0.045 * sign, 0.435), (-1.72 + 0.045 * sign, 0.435 - sign)
        )
        letters(plaque, "VINO", 0, y + 3.04, 0.012, 0.021, CREAM, TRIM)
        letters(plaque, "CAVE", 0, y + 2.889, 0.012, 0.012, CREAM, TRIM)
    # Three opaque lower panes, a narrow door and an unbroken transom.
    f.panel(2.26, 3.36, y - 0.157, y + 2.996, 0.069, WALNUT)
    f.panel(1.0, 0.746, y - 0.17, y + 2.23, 0.085, (0, (46, 26, 22)))
    f.band(2.64, 2.53, y + 0.412, 1.071, 0.102, STONE)
    f.band(2.64, 2.60, y + 1.046, 0.109, 0.185, LIME)
    for x in (1.84, 2.646, 3.45):
        f.panel(x, 0.719, y + 1.146, y + 2.251, 0.097, (19, (93, 102, 108)))
    for u in np.linspace(0.80, 3.703, 8):
        f.panel(u, 0.352, y + 2.371, y + 2.88, 0.094, SLATE_GLASS)
    letters(f, "MAISON FAUST", 2.22, y + 2.335, 0.158, 0.048, CREAM)
    for u in (-2.08, 2.49):
        f.band(u, 4.04 if u < 0 else 5.13, y + 3.308, 0.415, 0.194, BROWN, FAR)
        f.band(u, 4.04 if u < 0 else 5.13, y + 3.382, 0.126, 0.213, OAK, CLOSE)
    f.panel(4.44, 0.621, y + 2.055, y + 2.739, 0.19, GREEN, CLOSE)
    f.panel(4.44, 0.559, y + 2.096, y + 2.705, 0.207, BLUE, CLOSE)
    for word, h in (("RUE", 2.56), ("FRANCOIS", 2.412), ("MIRON", 2.256)):
        letters(f, word, 4.44, y + h, 0.225, 0.0133, CREAM, TRIM)


def lantern(g, y):
    # The bracket belongs to the party wall. A non-emissive glazing material
    # keeps the municipal point-source catalogue unchanged.
    g.beam((0, 0.03, y + 0.52), (0, 0.80, y + 0.52), 0.058, IRON, CLOSE)
    g.beam((0, 0.03, y + 0.25), (0, 0.68, y + 0.52), 0.042, IRON, CLOSE)
    g.beam((0, 0.75, y + 0.52), (0, 0.75, y + 0.38), 0.045, IRON, CLOSE)

    def ring(r, h):
        return [(x, 0.75 + z, y + h) for x, z in [(-r, -r), (r, -r), (r, r), (-r, r)]]

    low, high = ring(0.113, -0.23), ring(0.18, 0.18)
    loft(g, [low, high], (19, (188, 173, 124)), MID, cap=True)
    loft(g, [ring(0.22, 0.18), ring(0.049, 0.34)], IRON, MID, cap=True)
    for a, b in zip(low, high):
        g.beam(a, b, 0.023, IRON, TRIM)


def houses(g, h):
    y = h["street"]
    courses = [y + 3.55, y + 6.46, y + 9.57, y + 12.69, y + 15.78]
    f = Face(g, (0, V), (1, V))
    for right, a, b, roof, eaves in [
        (False, -4.108, 0.022, h["faucheur"], h["valley"]),
        (True, 0.022, W, h["mouton"], h["eaves"] - 0.47),
    ]:
        levels = courses[:-1] if right else courses
        g.box(a, -10.22, b, V, y - 1.63, levels[0], STONE)
        g.box(a, -10.22, b, V, levels[0], eaves, COB if right else LATH)
        for row, (lo, hi) in enumerate(pairwise(levels)):
            storey(f, a, b, lo, hi, row, right)
        gable(g, f, a, b, levels[-1], eaves, roof, right=right)
    # The BD TOPO object merged two houses with the return behind them.
    # Retain this return, including the low single-storey section on the lane.
    g.solid(
        [
            (-4.081, -16.108),
            (-1.852, -13.845),
            (0.14, -13.805),
            (0.27, -14.782),
            (2.18, -14.85),
            (2.18, -10.13),
            (-4.1, -10.13),
        ],
        y - 1.67,
        h["rear"] - 1.32,
        STONE,
        cap=SLATE,
    )
    g.box(
        -3.4, -13.86, 2.18, -10.08, h["rear"] - 1.44, h["rear"] - 0.515, SHADE, cap=ZINC
    )
    for x in (-3.4, 2.18):
        g.quad(
            (x, -13.86, h["rear"] - 0.5),
            (x, -10.08, h["rear"] - 0.5),
            (-0.38, -10.08, h["rear"]),
            (-0.38, -13.86, h["rear"]),
            ZINC,
        )
    for v in (-13.86, -10.08):
        g.tri(
            (-3.4, v, h["rear"] - 0.53),
            (2.18, v, h["rear"] - 0.53),
            (-0.38, v, h["rear"]),
            STONE,
        )
    g.box(2.17, -14.93, W, -10.19, y - 1.64, h["annex"], STONE, cap=ZINC)
    side(g, courses[:-1], h["eaves"] - 0.47, y)
    shopfronts(g, y)
    for x, y0, y1 in [
        (-4.04, y - 0.3, h["valley"]),
        (0.011, y - 0.23, h["valley"]),
        (W - 0.04, courses[0], h["eaves"] - 0.47),
    ]:
        pipe(g, [(x, 0.266, y0), (x, 0.266, y1)], 0.067, ZINC, MID, 7)
        for y2 in np.arange(y0 + 0.57, y1 - 0.21, 2.58):
            g.post((x, 0.266), 0.086, y2, y2 + 0.067, IRON, TRIM, 7)
    lantern(g, y + 3.845)
