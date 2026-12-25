"""The paired Miron shops, narrow half-timbered light well and high roof."""

import numpy as np
import shapely as sh
from paris_asnier_detail import (
    PIPE,
    SASH,
    ZINC,
    block,
    dormer,
    eave,
    frame,
    light,
    panel,
    rail,
    slate,
    stack,
)
from paris_asnier_survey import HOUSE
from paris_eustache import arc
from paris_halles_mesh import CLOSE, FAR, IRON, LIME, MID, STONE, TRIM, WARM
from paris_montmartre import lettering
from paris_paroisses import CHALK, course
from paris_quais import band
from paris_sens_detail import CHISEL, GLASS, LIGHT, REVEAL, shifted

SAGE = (0, (151, 166, 146))
MINT = (0, (197, 207, 187))
MOSS = (0, (95, 112, 97))
SIGN = (0, (77, 82, 84))
INK = (0, (48, 63, 99))
CARMINE = (0, (143, 64, 54))
MAP = (0, (203, 172, 140))
OAK = (0, (88, 58, 43))
TIMBER = (0, (71, 53, 43))
BOOKS = [
    (0, c)
    for c in (
        (166, 77, 66),
        (175, 156, 111),
        (74, 91, 97),
        (225, 215, 195),
        (124, 123, 93),
    )
]
WINDOW = (24, (136, 165, 164), 240)
VINE = (0, (78, 120, 51))


def poster(g, f, x, y, w, h, d):
    band(g, f, x - w, x + w, y, y + h, SASH, d, MID)
    band(
        g,
        f,
        x - 0.86 * w,
        x + 0.86 * w,
        y + h * 0.32,
        y + h * 0.89,
        MAP,
        d + 0.004,
        CLOSE,
    )
    band(
        g,
        f,
        x - 0.82 * w,
        x + 0.82 * w,
        y + h * 0.19,
        y + h * 0.229,
        SIGN,
        d + 0.005,
        TRIM,
    )
    for k in range(3):
        band(
            g,
            f,
            x - 0.82 * w,
            x + (0.78 - 0.23 * k) * w,
            y + (0.059 + 0.034 * k) * h,
            y + (0.071 + 0.034 * k) * h,
            SIGN,
            d + 0.005,
            TRIM,
        )


def shopfront(g, f, x, number):
    p = shifted(f, x, 0)
    active = number == "46"
    for side in (-1, 1):
        a, b = sorted((side * 0.882, side * 2.355))
        band(g, p, a, b, 8.84, 11.89, SAGE, 0.148, FAR)
        u = 1.415 * side
        band(g, p, u - 0.506, u + 0.506, 9.79, 11.816, GLASS, 0.161, FAR)
        panel(g, p, u, 9.79, 11.816, 0.525, MINT, 0.202, 0.04, MID)
        course(g, p, u - 0.587, u + 0.587, 9.76, 0.083, 0.234, MINT, MID)
        for y in (8.963, 9.064, 9.173):
            course(g, p, a, b, y, 0.064, 0.212, MINT, CLOSE)
        panel(g, p, u, 9.223, 9.62, 0.451, MINT, 0.189, 0.031)
        panel(g, p, 2.139 * side, 9.231, 11.757, 0.152, MINT, 0.186, 0.033)
        for i, k in enumerate([0.955, 1.942, 2.319]):
            g.beam(
                p(side * k, 8.881, 0.151),
                p(side * k, 11.862, 0.151),
                0.113,
                MINT if i == 0 else SAGE,
                MID,
                0.165,
            )
        for j in range(3):
            poster(
                g, p, u + (j - 1) * 0.243, 9.813, 0.095, 0.193 + 0.057 * (j % 2), 0.198
            )
    band(g, p, -0.936, 0.936, 11.392, 11.853, GLASS, 0.114, FAR)
    for y in (11.396, 11.84):
        course(g, p, -1.01, 1.01, y, 0.114, 0.198, MINT, FAR)
    for s in (-1, 1):
        # The right-hand leaf of the 46 is held open into the shop.
        if active and s > 0:
            leaf = lambda a, y, d=0: p(0.889 + d, y, a - 0.762)
        else:
            leaf = shifted(p, s * 0.448, 0.119)
        band(g, leaf, -0.451, 0.451, 8.864, 9.774, SAGE, 0, FAR)
        panel(g, leaf, 0, 9.178, 9.602, 0.318, MINT, 0.047, 0.03)
        band(g, leaf, -0.416, 0.416, 9.748, 11.344, WINDOW if active else GLASS, 0, FAR)
        for t in (-1, 1):
            g.beam(
                leaf(t * 0.41, 8.918), leaf(t * 0.41, 11.374), 0.078, MINT, FAR, 0.073
            )
        for y in (9.103, 9.749, 11.333):
            g.beam(leaf(-0.42, y, 0.016), leaf(0.42, y, 0.016), 0.096, MINT, MID, 0.093)
        g.beam(
            leaf(-s * 0.302, 10.06, 0.079),
            leaf(-s * 0.302, 10.249, 0.079),
            0.031,
            PIPE,
            CLOSE,
            0.053,
            True,
        )
        if s < 0:
            poster(g, leaf, -0.031, 9.923, 0.236, 0.65, 0.061)
    # Front cornice and two independently readable grey signboards.
    block(g, p, -2.373, 2.373, -0.068, 0.183, 11.847, 12.422, SAGE)
    band(g, p, -1.797, 1.797, 11.994, 12.308, SIGN, 0.199, FAR)
    panel(g, p, 0, 11.985, 12.327, 1.818, MINT, 0.218, 0.031, MID)
    course(g, p, -2.419, 2.419, 12.435, 0.093, 0.316, MOSS)
    course(g, p, -2.439, 2.439, 12.526, 0.101, 0.368, SAGE, MID)
    for s in (-1, 1):
        panel(g, p, 2.108 * s, 12.015, 12.315, 0.166, MINT, 0.216, 0.026)
    lettering(
        g, shifted(p, 0.359, 0), "PARIS HISTORIQUE", 12.075, 0.0335, 0.231, LIGHT, CLOSE
    )
    lettering(g, shifted(p, -1.256, 0), "SAUVEGARDE", 12.186, 0.0114, 0.231, LIGHT)
    lettering(
        g, shifted(p, -1.256, 0), "ET MISE EN VALEUR DU", 12.066, 0.0095, 0.231, LIGHT
    )
    u = 2.105 * (1 if not active else -1)
    band(g, p, u - 0.128, u + 0.128, 12.062, 12.268, INK, 0.236, MID)
    lettering(g, shifted(p, u, 0), number, 12.107, 0.023, 0.255, LIGHT, CLOSE)


def bookshop(g, h):
    """Short public vestibule. Conjectural fittings end at a closed back door."""
    top = h["well"]
    g.box(-0.104, 0.137, 0.071, 8.63, 8.63, top, CHALK)
    g.box(0.071, 8.467, 4.876, 8.624, 8.698, top, CHALK)
    g.quad(
        (0.017, 0.003, top),
        (5.09, 0.003, top),
        (4.874, 8.486, top),
        (0.017, 8.486, top),
        CHALK,
    )
    back = lambda u, y, d=0: (2.499 - u, 8.467 - d, y)
    band(g, back, -0.703, 0.703, 8.896, 11.67, OAK, 0.054, FAR)
    panel(g, back, 0, 9.24, 11.464, 0.547, WARM, 0.071, 0.023)
    for i in (-1, 1):
        for y in (9.39, 10.39):
            panel(g, back, 0.271 * i, y, y + 0.831, 0.211, CHISEL, 0.08, 0.019)
    for z in (0.47, 2.85, 5.23, 7.61):
        g.beam((0.021, z, top - 0.083), (4.971, z, top - 0.083), 0.187, OAK, MID, 0.19)
    for sign, x in [(1, 0.083), (-1, 4.817)]:

        def wall(u, y, d=0, x=x, sign=sign):
            return x + sign * d, 4.211 - sign * u, y

        band(g, wall, -4.227, 4.083, 8.71, top, CHALK, 0.01, FAR)
        course(g, wall, -4.21, 4.08, 9.147, 0.223, 0.071, OAK, MID)
        for j, c in enumerate((-2.878, -0.815, 1.381)):
            block(g, wall, c - 0.962, c + 0.962, 0.023, 0.166, 8.78, 11.524, TIMBER)
            for k in range(5):
                y = 9.274 + k * 0.413
                block(
                    g, wall, c - 0.975, c + 0.975, 0.143, 0.393, y - 0.056, y, OAK, MID
                )
                for i in range(13):
                    a = c - 0.897 + i * 0.137
                    t = 0.22 + 0.025 * ((2 * i + j + 3 * k) % 6)
                    band(
                        g,
                        wall,
                        a,
                        a + 0.123,
                        y,
                        y + t,
                        BOOKS[(i + 2 * j + 3 * k) % 5],
                        0.332,
                        CLOSE,
                    )
                    band(
                        g,
                        wall,
                        a + 0.03,
                        a + 0.09,
                        y + 0.073,
                        y + 0.092,
                        SASH,
                        0.337,
                        TRIM,
                    )
            for u in (c - 0.936, c + 0.936):
                g.beam(
                    wall(u, 9.044, 0.269),
                    wall(u, 11.552, 0.269),
                    0.071,
                    OAK,
                    MID,
                    0.253,
                )
        poster(g, wall, 3.257, 9.809, 0.397, 1.263, 0.113)
    g.box(3.21, 3.332, 4.02, 6.273, 8.9, 9.868, OAK)
    g.box(3.147, 3.258, 4.073, 6.351, 9.855, 9.93, WARM)
    for i in range(5):
        z = 3.414 + i * 0.549
        g.box(3.262, z, 3.644, z + 0.287, 9.928, 10 + 0.032 * (i % 3), BOOKS[i], MID)


def miron(g, h, e):
    f, w = frame(HOUSE[3], HOUSE[0])
    band(g, f, -w, w, 12.367, e, LIME, 0, FAR)
    for a, b in [(-w, -4.98), (-0.239, w)]:
        band(g, f, a, b, 8.596, 12.367, STONE, 0, FAR)
    for x, num in [(-2.611, "46"), (2.611, "44")]:
        shopfront(g, f, x, num)
    for y, mat in [(10.45, INK), (10.928, CARMINE)]:
        band(g, f, -0.156, 0.156, y - 0.155, y + 0.154, LIGHT, 0.064, MID)
        g.quad(
            f(-0.099, y, 0.071),
            f(0, y - 0.098, 0.071),
            f(0.099, y, 0.071),
            f(0, y + 0.099, 0.071),
            mat,
            CLOSE,
        )
        arc(g, f, 0, y, 0.031, 0.013, 0.087, LIGHT, TRIM, 8, True)
    g.beam(f(0, 12.078), f(0, 12.078, 0.453), 0.058, IRON, MID)
    block(g, f, -0.108, 0.108, 0.264, 0.478, 11.62, 11.991, REVEAL, MID)
    eave(g, f, w, e, False)
    course(g, f, -w, w, 16.403, 0.094, 0.111, WARM, MID)
    for x in (-1.409, 1.409):
        for j in range(15):
            b = 12.71 + j * 0.448
            band(g, f, x - 0.16, x + 0.186, b, b + 0.437, LIGHT, 0.033, CLOSE)
    for i, (b, t) in enumerate([(12.995, 15.872), (16.821, 19.249)]):
        for x in (-4.238, -2.816, -0.872, 0.872, 2.816, 4.238):
            main = abs(x) == 2.816
            wide = 0.697 if main else 0.322
            light(
                g,
                f,
                x,
                b + (0 if main else 0.21),
                t,
                wide,
                8 - i if main else 7 - i,
                4 if main else 2,
                0,
                LIME,
                stone=main,
            )
            if main:
                rail(g, f, x, b, 0.761, high=0.423)
                g.beam(
                    f(x - 0.757, b + 0.222, 0.321),
                    f(x + 0.757, b + 0.222, 0.321),
                    0.038,
                    IRON,
                    CLOSE,
                )
            else:
                course(g, f, x - 0.416, x + 0.416, b + 0.149, 0.057, 0.168, IRON, CLOSE)
    for x in (-2.816, 2.816):
        dormer(g, f, x, e, 1.016, 1.903, "cap", 2.63, 0.623)
        for s in (-1, 1):
            g.beam(
                f(x + s * 0.887, e + 0.27, 0.064),
                f(x + s * 0.887, e + 1.954, 0.064),
                0.213,
                LIME,
                MID,
                0.156,
            )
    # Stone caps and slender metal vanes flanking the two pediments.
    for sign in (-1, 1):
        g.post(f(sign * 4.799, 0, -0.453)[:2], 0.062, e + 0.11, e + 1.879, PIPE, n=6)
        g.post(f(sign * 4.799, 0, -0.453)[:2], 0.131, e + 1.172, e + 1.429, ZINC, n=6)
    bookshop(g, h)


def well(g, h):
    # The low unclassified returns do not coincide with street grade.
    # Preserve the raised light well and the little projecting gallery.
    b = h["well"]
    t = h["rear"]
    loop = [(-2.66, 11.57), (2.122, 11.57), (2.122, 14.035), (-2.66, 14.035)]
    g.slab(sh.Polygon(loop), b, (34, (87, 101, 109), 5))
    for x in np.linspace(-2.55, 2, 7):
        g.beam((x, 11.58, b + 0.04), (x, 14.02, b + 0.04), 0.054, IRON, MID)
    for z in (12.404, 13.153):
        g.beam((-2.65, z, b + 0.059), (2.119, z, b + 0.059), 0.044, IRON, MID)
    for j in range(4):
        f, w = frame(loop[j - 1], loop[j])
        band(g, f, -w, w, b, t, CHALK, 0, FAR)
        for y in (b + 0.122, 15.446, 18.479, t - 0.192):
            course(g, f, -w, w, y, 0.166, 0.171, TIMBER)
        for k in range(3):
            lo = [b + 0.164, 15.507, 18.558][k]
            hi = [15.35, 18.411, t - 0.25][k]
            for u in np.linspace(-w + 0.084, w - 0.084, round(w * 3.85) + 1):
                g.beam(f(u, lo, 0.059), f(u, hi, 0.059), 0.116, OAK, MID, 0.136)
            s = (-1) ** (j + k)
            g.beam(
                f(-s * (w - 0.12), lo, 0.089),
                f(-s * (w - 0.949), hi, 0.089),
                0.146,
                TIMBER,
                MID,
                0.126,
            )
            if j in (1, 3):
                u = 0.869 if (j == 1 or k == 0) else -0.698
                p = shifted(f, u, 0.172)
                block(g, p, -0.623, 0.623, -0.153, 0.016, lo + 0.637, hi - 0.193, OAK)
                light(
                    g, p, 0, lo + 0.758, hi - 0.28, 0.497, 5, 3, 0, STONE, stone=False
                )
            elif k == 1:
                p = shifted(f, 0, 0.19)
                block(g, p, -0.541, 0.541, -0.13, 0, lo + 0.883, hi - 0.243, OAK)
                light(
                    g, p, 0, lo + 0.975, hi - 0.329, 0.454, 5, 3, 0, STONE, stone=False
                )
        course(g, f, -w, w, t + 0.044, 0.104, 0.218, ZINC, FAR)
    # Partial overhang with braces and restrained ivy around its corner.
    g.box(-2.651, 11.58, -1.952, 14.024, 18.306, 18.497, TIMBER, bottom=True)
    for z in (11.682, 12.704, 13.896):
        g.beam((-2.52, z, 17.425), (-1.999, z, 18.332), 0.142, OAK, MID)
        g.beam((-2.022, z, 18.433), (-2.022, z, t), 0.114, OAK, MID)
    for z in (11.689, 13.924):
        g.strips(
            [
                (-2.437, z, t - 0.101),
                (-2.007, z, t - 0.743),
                (-1.974, z, 20.07),
                (-2.355, z, 19.43),
            ],
            0.043,
            VINE,
            CLOSE,
        )
        for k in range(17):
            y = t - 0.18 - k * 0.139
            x = -2.039 - 0.212 * (k % 3)
            g.tri(
                (x, z, y),
                (x - 0.212, z + 0.043, y + 0.142),
                (x - 0.19, z - 0.093, y - 0.219),
                VINE,
                CLOSE,
            )
    return loop


def ourscamp(g, h):
    e = h["eave"] + 0.25
    t = h["rear"]
    ridge = h["ridge"]
    miron(g, h, e)
    hole = well(g, h)
    a, d, c, b = HOUSE

    def point(side, z):
        p, q = side
        return (p[0] + (z - p[1]) / (q[1] - p[1]) * (q[0] - p[0]), z)

    sides = [(a, d), (b, c)]
    left, right = [point(s, 6.081) for s in sides]
    rear = [point(s, 10.06) for s in sides]
    slate(g, [(*a, e), (*b, e), (*right, ridge), (*left, ridge)], 10.2)
    slate(g, [(*left, ridge), (*right, ridge), (*rear[1], t), (*rear[0], t)], 10.16)
    g.beam((*left, ridge), (*right, ridge), 0.127, ZINC, FAR)
    for j, (p, q) in enumerate(sides):
        mid = (left, right)[j]
        g.wall(p, q, 8.5, e, STONE)
        g.tri((*p, e), (*mid, e), (*mid, ridge), LIME)
        g.quad((*mid, e), (*rear[j], e), (*rear[j], t), (*mid, ridge), LIME)
        g.wall(rear[j], q, e, t, CHALK)
    g.wall(c, d, 8.5, t, STONE)
    # Surround the light well instead of capping it with a generic roof.
    g.slab(sh.Polygon([*rear, c, d], [hole]), t, ZINC)
    stack(g, 4.381, 6.743, 0.418, 0.756, 24.5, h["stack"], 3)
