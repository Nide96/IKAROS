"""Chalon-Luxembourg, its entrance wing, courtyard, logis and garden."""

from itertools import pairwise
from math import cos, pi, sin

import numpy as np
from paris_asnier_detail import (
    PIPE,
    ZINC,
    block,
    dormer,
    eave,
    flower,
    frame,
    light,
    rail,
    slate,
    stack,
)
from paris_asnier_portal import opening, tympanum
from paris_asnier_survey import LOGIS, STREET
from paris_eustache import arc, frustum
from paris_halles_mesh import CLOSE, FAR, IRON, LIME, MID, STONE, TRIM, WARM
from paris_paroisses import CHALK, course
from paris_quais import band
from paris_sens_detail import CHISEL, LIGHT, REVEAL, SHINGLE, shifted
from paris_statues import bulb, head

BRICK = (0, (151, 84, 59))
JOINT = (0, (206, 163, 132))
PANEL = (21, (179, 161, 136))
LEAF = (0, (56, 94, 46))
GROWTH = (0, (75, 111, 51))
WOOD = (0, (123, 121, 111))
PAINT = (0, (153, 147, 135))


def at(a, b, v):
    return a[0] + (b[0] - a[0]) * (v - a[1]) / (b[1] - a[1]), v


def grille(g, f, x, b, t, w):
    light(g, f, x, b, t, w, 6, 2, 0, LIME, stone=False)
    for u in np.linspace(x - w + 0.043, x + w - 0.043, max(3, round(10 * w))):
        g.beam(f(u, b, 0.155), f(u, t, 0.155), 0.034, IRON, MID)
    for y in [b + 0.121, (b + t) * 0.5, t - 0.121]:
        g.beam(f(x - w, y, 0.179), f(x + w, y, 0.179), 0.043, IRON, CLOSE)


def street(g, h):
    f, w = frame(*STREET[:2])
    back, bw = frame(*STREET[2:])
    cap = h["gate_eave"] - 0.24
    opening(g, f, w, cap, back, bw)
    tympanum(g, f)
    # The angle of the stone portal and its widely spaced bars on the
    # ground floor are visible in the October 2026 view from the south.
    eave(g, f, w, cap, False)
    for y in (18.406,):
        course(g, f, -w, w, y, 0.126, 0.118, STONE, MID)
    for s in (-1, 1):
        for x, r in ((4.089, 0.298), (5.797, 0.628)):
            grille(g, f, s * x, 10.899, 13.366, r)
        course(g, f, 3.54 * s, (w - 0.13) * s, 14.038, 0.103, 0.155, STONE, MID)
        for x, r in ((4.277, 0.311), (5.793, 0.576)):
            light(
                g, f, s * x, 15.032, 17.425, r, 6, 2 if r < 0.42 else 4, 0, stone=False
            )
            rail(g, f, s * x, 15.019, r, 0.292, 0.219)
        for x in (1.491, 4.827):
            light(g, f, s * x, 19.031, 20.933, 0.524, 5, 4, 0, stone=False)
        grille(g, f, s * 4.38, 9.755, 10.26, 0.283)
    # Court side — asymmetric garage and two gridded ground-floor bays.
    eave(g, back, bw, cap, False)
    for y in (14.725, 18.733):
        course(g, back, -bw, bw, y, 0.154, 0.168, STONE)
    band(g, back, -6.526, -2.047, 9.998, 14.024, REVEAL, 0.057, FAR)
    band(g, back, -6.476, -2.102, 10.084, 13.961, WOOD, 0.087, FAR)
    band(g, back, -6.476, -2.102, 12.668, 13.961, PAINT, 0.107, MID)
    for x in np.linspace(-6.411, -2.162, 21):
        band(g, back, x - 0.019, x + 0.019, 10.09, 13.954, CHISEL, 0.117, CLOSE)
    for x in (3.024, 5.789):
        light(g, back, x, 10.813, 13.94, 0.571, 7, 3)
    for x in (-5.691, -2.881, 0, 2.88, 5.69):
        light(g, back, x, 15.061, 17.939, 0.579, 8, 4)
        rail(g, back, x, 15.057, 0.623, 0.435, 0.249, True)
        light(g, back, x, 18.978, 20.814, 0.581, 5, 4, 0)
        head(
            g,
            lambda u, v, h: back(u, h, v),
            x,
            0.106,
            18.454,
            0.134,
            STONE,
            WARM,
            CLOSE,
        )
    for s in (-1, 1):
        for x in (2.784, 5.432):
            dormer(g, back, s * x, cap, 0.603, 1.176, "slate", 2.63, 0.37)
        g.post(back(1.759 * s, 0, 0.378)[:2], 0.269, 9.81, 10.738, WARM, n=9)
        g.post(back(1.759 * s, 0, 0.378)[:2], 0.281, 10.512, 10.618, PIPE, n=9)
    dormer(g, back, 0, cap, 0.739, 1.837, "hoist", 3.928, 0.668)
    g.beam(
        back(0, cap + 2.318, -0.538),
        back(0, cap + 2.318, 0.766),
        0.102,
        IRON,
        MID,
        0.103,
        True,
    )
    g.beam(back(0, cap + 2.327, 0.672), back(0, cap + 1.891, 0.672), 0.038, IRON, CLOSE)
    a, b, c, d = STREET
    l, r = at(a, d, -5.197), at(b, c, -5.197)
    peak = h["gate_ridge"]
    slate(g, [(*a, cap), (*b, cap), (*r, peak), (*l, peak)], 14.155)
    slate(g, [(*d, cap), (*c, cap), (*r, peak), (*l, peak)], 14.355)
    g.beam((*l, peak), (*r, peak), 0.146, ZINC, FAR)
    for i, j, k in ((a, d, l), (b, c, r)):
        g.wall(i, j, 8.781, cap, STONE)
        g.tri((*i, cap), (*j, cap), (*k, peak), LIGHT)
    stack(g, -6.893, -4.55, 0.429, 2.483, 22.102, h["gate_stack"], 6)
    stack(g, 1.744, -7.428, 0.39, 0.538, 22.972, 26.421, 2)


def crest(g, p, b):
    g.post(p, 0.061, b - 0.157, b + 0.851, PIPE, MID, n=6)
    for i in range(3):
        y = b + 0.106 + 0.196 * i
        frustum(g, p, 0.103 - 0.017 * i, 0.039, y, y + 0.154, PIPE, MID, 6)
    frustum(g, p, 0.063, 0.003, b + 0.72, b + 1.012, PIPE, MID, 6)


def roof(g, h, e):
    # Two distinct LiDAR ridges separated by a raised central platform
    # and lower side valleys. Keep the adjoining higher block at u > 6.
    a, b, c, d, q, r, s, t = LOGIS
    first = h["front_peak"]
    last = h["garden_peak"]
    valley = h["valley"]

    def section(v, wings, ends):
        l = at(a, t, v)
        rr = at(b, c, v)
        return [
            (*l, e),
            (-5.272, v, ends),
            (-3.79, v, wings),
            (2.825, v, wings),
            (4.565, v, ends),
            (*rr, e),
        ]

    rows = [
        [(*a, e), (*b, e)],
        section(-29.115, first, first - 0.134),
        section(-30.351, valley, valley - 0.581),
        section(-33.341, valley, 24.09),
        section(-35.472, valley, valley - 0.597),
        section(-36.565, last, last - 0.178),
        [(*at(a, t, r[1]), e), (*r, e), (*q, e), (*at(b, c, q[1]), e)],
    ]
    for row in rows[1], rows[-2]:
        g.strips(row[1:5], 0.131, ZINC, FAR)
        for p in (row[1], row[-2]):
            crest(g, p[:2], p[2])
    for p, q0 in pairwise(rows[1:-1]):
        for i in range(5):
            mat = ZINC if i == 2 and valley == p[2][2] == q0[2][2] else SHINGLE
            g.quad(p[i], p[i + 1], q0[i + 1], q0[i], mat)
    for i, j in [(0, 1), (-1, -2)]:
        row = rows[j]
        left = rows[i][0]
        right = rows[i][-1]
        g.tri(left, row[0], row[1], SHINGLE)
        g.tri(right, row[-2], row[-1], SHINGLE)
        slate(g, [left, right, row[-2], row[1]], 14.52)
        for p, q0 in ((left, row[1]), (right, row[-2])):
            g.beam(p, q0, 0.107, ZINC, MID)
    for loop in (
        [rows[-1][0], (*r, e), (*s, e), (*t, e)],
        [(*q, e), rows[-1][-1], (*c, e), (*d, e)],
    ):
        u, v, _ = np.mean(loop, axis=0)
        peak = (u, v, 24.316)
        for p, q0 in pairwise([*loop, loop[0]]):
            g.tri(p, q0, peak, SHINGLE)
            g.beam(p, peak, 0.064, ZINC, MID)
        crest(g, (u, v), peak[2])
    stack(g, 2.436, -37.456, 0.381, 0.46, 24.982, h["chimney"], 2)


def frontage(g, f, w, e, garden):
    bays = (
        [-4.189, -1.399, 1.399, 4.189] if garden else [-5.673, -2.836, 0, 2.836, 5.673]
    )
    for y in (11.231, 15.954, 16.978, 20.991):
        course(g, f, -w, w, y, 0.143, 0.169, LIME)
    eave(g, f, w, e)
    for a, c in pairwise(bays):
        x = (a + c) * 0.5
        for y, t in ((11.342, 15.802), (17.089, 20.879)):
            band(g, f, x - 0.554, x + 0.554, y, t, BRICK, 0.041, FAR)
            for u in np.arange(y + 0.093, t, 0.111):
                band(g, f, x - 0.55, x + 0.55, u, u + 0.012, JOINT, 0.051, TRIM)
            block(
                g,
                f,
                x - 0.351,
                x + 0.351,
                0.052,
                0.098,
                y + 0.213,
                t - 0.211,
                PANEL,
                MID,
            )
            for v in (y + 0.384, t - 0.384):
                flower(g, f, x, v, 0.145, 0.116, CHISEL)
    for x in bays:
        for i, (y, t) in enumerate(((11.342, 15.193), (17.092, 20.341))):
            light(g, f, x, y, t, 0.707, 10 - i, 4, 0.755, LIGHT)
            if i:
                rail(g, f, x, y, 0.783, 0.566, 0.356, True)
            head(
                g,
                lambda u, v, h: f(u, h, v),
                x,
                0.153,
                t + 0.432,
                0.139,
                STONE,
                WARM,
                CLOSE,
            )
            for side in (-1, 1):
                for k in (1, 2, 3):
                    g.beam(
                        f(x + side * 0.189 * k, t + 0.18, 0.135),
                        f(x + side * 0.25 * k, t + 0.59, 0.135),
                        0.021,
                        CHISEL,
                        CLOSE,
                    )
        course(g, f, x - 1.11, x + 1.11, 21.071, 0.159, 0.246, LIGHT, MID)
        flower(g, f, x, 21.48, 0.239, 0.186, WARM)
        for s in (-1, 1):
            g.strips(
                [
                    f(x + s * (0.067 + 0.889 * t), 21.53 - 0.166 * sin(pi * t), 0.191)
                    for t in np.linspace(0, 1, 10)
                ],
                0.067,
                LIME,
                CLOSE,
            )
        eye = abs(x) > 3.35
        dormer(
            g,
            f,
            x,
            e,
            0.642 if eye else 0.905,
            1.399,
            "eye" if eye else "round",
            1.787,
            0.568,
        )
        grille(g, f, x, 10.521, 11.132, 0.448)
    if garden:
        block(g, f, -2.316, 2.316, 0, 1.026, 10.324, 11.34, STONE)
        for k in range(5):
            block(
                g,
                f,
                -0.854,
                0.854,
                1.026 + k * 0.324,
                1.35 + k * 0.324,
                10.18,
                11.2 - 0.143 * k,
                LIGHT,
            )
        for s in (-1, 1):
            rail(g, f, s * 1.617, 11.368, 0.731, 0.679, 1.02, True)
    else:
        for s in (-1, 1):
            p = lambda u, y, d=0, s=s: f(s * u, y, d)
            block(g, p, 1.981, 3.892, 0, 1.491, 10.168, 11.345, STONE)
            rail(g, p, 2.941, 11.349, 0.957, 0.773, 1.482, True)
            for k in range(5):
                block(
                    g,
                    p,
                    0.479 + 0.302 * k,
                    0.781 + 0.302 * k,
                    0,
                    1.464,
                    10.239,
                    10.743 + 0.119 * k,
                    LIGHT,
                )
                g.beam(
                    p(0.637 + 0.302 * k, 10.748 + 0.119 * k, 1.404),
                    p(0.637 + 0.302 * k, 11.542 + 0.119 * k, 1.404),
                    0.036,
                    IRON,
                    MID,
                )
            g.beam(p(0.49, 11.481, 1.404), p(1.988, 12.107, 1.404), 0.055, IRON, MID)
            for x in (1.849, 4.393, 6.263):
                g.post(p(x, 0, 2.07)[:2], 0.155, 10.161, 11.028, WARM, n=7)
        g.beam(f(-2.902, 15.776, 0.073), f(-2.902, 15.776, 1.616), 0.079, IRON, MID)
        arc(
            g,
            shifted(f, -2.902, 0),
            0,
            15.876,
            0.174,
            0.046,
            1.473,
            IRON,
            CLOSE,
            16,
            True,
        )
        block(g, f, -3.123, -2.68, 1.273, 1.68, 14.864, 15.553, LIGHT, MID, True)
        for y in (14.901, 15.535):
            block(
                g, f, -3.177, -2.628, 1.226, 1.73, y - 0.043, y + 0.059, IRON, MID, True
            )


def grounds(g, h):
    for x in (-7.29, 6.214):
        for a, b, y in ((-25.641, -11.16, 16.157), (-65.956, -44.184, 14.725)):
            g.box(x - 0.117, a, x + 0.119, b, 9.779, y, STONE)
            g.box(x - 0.151, a, x + 0.151, b, y - 0.046, y + 0.093, CHALK, MID)
    g.box(-7.298, -66.094, 6.239, -65.899, 10.86, 14.193, WARM)
    for x in (-4.051, 2.663):
        for z in (-47.426, -61.68):
            g.post((x, z), 0.139, 10.642, 12.32, WOOD)
            bulb(
                g,
                lambda u, v, y: (u, v, y),
                (x, z, 12.736),
                (1.282, 1.389, 1.973),
                LEAF,
                FAR,
                12,
                8,
            )
            for angle in np.linspace(0, 2 * pi, 9)[:-1]:
                bulb(
                    g,
                    lambda u, v, y: (u, v, y),
                    (x + 0.851 * cos(angle), z + 0.96 * sin(angle), 12.53),
                    (0.546, 0.597, 1.497),
                    GROWTH,
                    MID,
                    6,
                    4,
                )
    for x in (-5.146, 3.654):
        g.box(x - 0.32, -63.529, x + 0.32, -49.192, 10.891, 11.696, LEAF)


def chalon(g, h):
    street(g, h)
    e = h["rear"] - 0.894
    for i, (a, b) in enumerate(pairwise([*LOGIS, LOGIS[0]])):
        g.wall(a, b, 9.313, e, LIME)
        f, w = frame(a, b)
        if i in (0, 4):
            frontage(g, f, w, e, i == 4)
        elif i in (2, 3, 5, 6):
            light(g, f, 0, 16.931, 20.567, 0.331, 9, 2)
            eave(g, f, w, e, False)
    roof(g, h, e)
    grounds(g, h)
