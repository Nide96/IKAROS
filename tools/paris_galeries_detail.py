"""Interior ironwork and four original portals. All elevations relative to the walking surface."""

from itertools import pairwise
from math import cos, sin, pi
import numpy as np
from paris_halles_mesh import Mesh, FAR, CLOSE, TRIM, STONE, LIME, SHADE, IRON, GLASS
from paris_industrial import CLEAR
from paris_montorgueil_marche import _letters
from paris_galeries_boutiques import boutiques

CREAM = (0, (234, 218, 191))
GREEN = (48, (69, 102, 84))
OAK = (48, (138, 77, 46))
GILT = (49, (206, 164, 92))
DARK = (32, (53, 50, 45))
LIT = (14, (244, 196, 129))


def gallery(f):
    g = Mesh(lambda p: p)
    boutiques(g, f.cerf, *f.shop)
    nave(g, f)
    porches(g, f)
    for reach, faces in g.batches.items():
        p = np.array([face[0] for face in faces], float)
        p[:, :, 2] += f.floor(p[:, :, 0])
        p[:, :, :2] = f.world(p[:, :, :2])
        g.batches[reach] = [(pts, *face[1:]) for pts, face in zip(p, faces)]
    return g


def lamp(g, u, y):
    # A hanging hexagonal lantern with a gilt suspension and peaked hood.
    g.beam((u, 0, y + 0.34), (u, 0, y + 0.86), 0.026, DARK, CLOSE)
    for i in range(6):

        def p(j, r, h):
            return u + r * cos(j * pi / 3), r * sin(j * pi / 3), y + h

        a, b = p(i, 0.205, 0.28), p(i + 1, 0.205, 0.28)
        c, d = p(i + 1, 0.132, -0.08), p(i, 0.132, -0.08)
        g.quad(a, b, c, d, LIT)
        g.tri(a, b, p(0, 0, 0.444), DARK)
        g.tri(c, d, p(0, 0, -0.16), GILT)
        g.beam(a, d, 0.018, DARK, CLOSE)
        g.beam(a, b, 0.021, GILT, CLOSE)


def dial(g, u, direction):
    # The clock and barometer face one another. The hour strokes stay legible in FPV.
    y = 5.39
    for radius, depth, mat in [
        (0.545, 0.025, GILT),
        (0.476, 0.043, DARK),
        (0.44, 0.056, CREAM),
    ]:

        def point(a):
            return u + direction * depth, radius * cos(a), y + radius * sin(a)

        for a, b in pairwise(np.linspace(0, 2 * pi, 33)):
            g.tri((u + direction * depth, 0, y), point(a), point(b), mat, CLOSE)
    for i in (range(60) if direction > 0 else range(-22, 23)):
        a = i * pi / 30

        def spoke(r):
            return u + direction * 0.069, r * sin(a), y + r * cos(a)

        g.beam(
            spoke(0.32 if i % 5 == 0 else 0.39),
            spoke(0.423),
            0.027 if i % 5 == 0 else 0.011,
            DARK,
            TRIM,
        )
    if direction < 0:
        g.beam(
            (u - 0.078, -0.153, y - 0.15),
            (u - 0.078, 0.153, y - 0.15),
            0.026,
            GILT,
            CLOSE,
        )
        g.beam(
            (u - 0.078, -0.1, y - 0.21), (u - 0.078, 0.1, y - 0.21), 0.014, DARK, CLOSE
        )
    for a, r in (
        [(1.26, 0.224), (-0.83, 0.354)]
        if direction > 0
        else [(0.7, 0.35), (-2.44, 0.14)]
    ):
        g.beam(
            (u + direction * 0.085, 0, y),
            (u + direction * 0.085, r * sin(a), y + r * cos(a)),
            0.038,
            DARK,
            CLOSE,
        )


def nave(g, f):
    a, b = f.glass
    timber = OAK if f.cerf else GREEN

    # Ground floor, glazed mezzanine, then a clerestory above the walkways.
    def eave(u):
        return f.ridge - f.rise - f.floor(u)

    def roof(u, t):
        if f.cerf:
            return u, 1.5 * t, eave(u) + f.rise * (1 - 0.65 * abs(t) - 0.35 * t * t)
        return u, 1.5 * sin(t * pi / 2), eave(u) + f.rise * cos(t * pi / 2)

    bays = 18 if f.cerf else 6
    centres = np.linspace(a, b, bays + 1)
    ribs = np.linspace(-1, 1, 9 if f.cerf else 15)
    for t, s in pairwise(ribs):
        g.quad(roof(a, t), roof(b, t), roof(b, s), roof(a, s), CLEAR)
    for t in ribs:
        g.beam(
            roof(a, t), roof(b, t), 0.065 if t == 0 else 0.038, IRON, FAR, depth=0.065
        )
    for i, u in enumerate(np.linspace(a, b, bays * 4 + 1)):
        main = i % 4 == 0
        g.strips(
            [roof(u, t) for t in ribs],
            0.068 if main else 0.024,
            DARK if main else IRON,
            FAR if main else CLOSE,
            depth=0.092 if main else 0.028,
        )
        if not main:
            continue
        if f.cerf:
            y = eave(u)
            g.beam((u, -1.5, y - 0.56), (u, 1.5, y - 0.56), 0.052, DARK, FAR)
            for s in (-1, 1):
                g.beam((u, 0, y + 1.32), (u, s * 1.41, y - 0.54), 0.037, IRON, CLOSE)
                g.beam(
                    (u, s * 1.48, y - 0.58), (u, s * 1.48, y + 0.08), 0.09, IRON, FAR
                )
        if i and i < 4 * bays and i % 8 == 4:
            h = 6.54 if f.cerf else 5.79
            g.beam((u, -1.5, h), (u, 1.5, h), 0.055, IRON, FAR)
            lamp(g, u, h - 0.86)
    for sign in (-1, 1):
        v = sign * 1.516
        for left, right in pairwise(centres):
            g.quad(
                (left, v, 3.45),
                (right, v, 3.45),
                (right, v, eave(right) + 0.08),
                (left, v, eave(left) + 0.08),
                CREAM,
            )
            high = 6.30 if f.cerf else 5.77
            for y in [3.51, high + 0.075]:
                g.beam(
                    (left, sign * 1.463, y),
                    (right, sign * 1.463, y),
                    0.116,
                    timber,
                    FAR,
                    depth=0.148,
                )
                g.beam(
                    (left, sign * 1.397, y + 0.057),
                    (right, sign * 1.397, y + 0.057),
                    0.027,
                    GILT,
                    CLOSE,
                )
            top = eave(right) - 0.15
            g.beam(
                (left, sign * 1.48, eave(left) - 0.061),
                (right, sign * 1.48, eave(right) - 0.061),
                0.144,
                LIME,
                FAR,
            )
            for u in (left, left + (right - left) * 0.5):
                g.beam(
                    (u, sign * 1.455, 3.45),
                    (u, sign * 1.455, eave(u)),
                    0.095,
                    timber,
                    FAR,
                )
                g.box(
                    u - 0.08,
                    sign * 1.454 - 0.075,
                    u + 0.08,
                    sign * 1.454 + 0.075,
                    high - 0.17,
                    high + 0.19,
                    GILT,
                    CLOSE,
                )
            for x1, x2 in pairwise(np.linspace(left + 0.08, right - 0.08, 5)):
                for low, hi in [(3.68, high - 0.07)] + (
                    [(high + 0.34, top - 0.12)] if f.cerf else []
                ):
                    g.wall(
                        (x1 + 0.022, sign * 1.495),
                        (x2 - 0.022, sign * 1.495),
                        low,
                        hi,
                        GLASS,
                    )
                    for y in (low + 0.35 * (hi - low), low + 0.72 * (hi - low)):
                        g.beam(
                            (x1, sign * 1.47, y),
                            (x2, sign * 1.47, y),
                            0.034,
                            timber,
                            CLOSE,
                        )
                    g.beam(
                        (x1, sign * 1.48, low),
                        (x1, sign * 1.48, hi),
                        0.045,
                        timber,
                        CLOSE,
                    )
            if f.cerf:
                g.beam(
                    (left, sign * 1.307, 7.53),
                    (right, sign * 1.307, 7.53),
                    0.046,
                    IRON,
                    CLOSE,
                )
                for x in np.linspace(left + 0.125, right - 0.125, 14):
                    g.beam(
                        (x, sign * 1.307, 6.53),
                        (x, sign * 1.307, 7.53),
                        0.018,
                        IRON,
                        TRIM,
                    )
    # Keep the tympanum inside the end rib, clear of the zinc cut face.
    for u, sign in ((a + 0.024, 1), (b - 0.024, -1)):
        for t, s in pairwise(ribs):
            x, p, yp = roof(u, t)
            _, q, yq = roof(u, s)
            g.quad((x, p, f.soffit), (x, q, f.soffit), (x, q, yq), (x, p, yp), LIME)
        g.beam((u, -1.48, f.soffit), (u, 1.48, f.soffit), 0.12, GILT, FAR)
        if not f.cerf:
            dial(g, u, sign)
            for t, s in pairwise(ribs):
                _, p, yp = roof(u, t)
                _, q, yq = roof(u, s)
                x = u + sign * 0.026
                g.quad((x, p, 5.99), (x, q, 5.99), (x, q, yq), (x, p, yp), GLASS)
                g.beam((x, p, 5.99), (x, p, yp), 0.036, OAK, CLOSE)
        else:
            for v in [-1, 0, 1]:
                g.wall(
                    (u + sign * 0.032, v - 0.43),
                    (u + sign * 0.032, v + 0.43),
                    6.37,
                    9.52,
                    GLASS,
                )
    if f.cerf:
        for i in [3, 8, 13, 16]:
            u = centres[i]
            g.box(u - 0.56, -1.5, u + 0.56, 1.5, 6.32, 6.54, STONE, bottom=True)
            for s in (-1, 1):
                x = u + 0.54 * s
                g.box(x - 0.034, -1.5, x + 0.034, 1.5, 7.46, 7.53, IRON)
                for v in np.linspace(-1.4, 1.4, 19):
                    g.beam((x, v, 6.54), (x, v, 7.49), 0.021, IRON, CLOSE)
                for v in np.linspace(-1.25, 1.25, 6):
                    g.strips(
                        [
                            (x, v + 0.212 * cos(t), 7 + 0.335 * sin(t))
                            for t in np.linspace(0, 2 * pi, 13)
                        ],
                        0.019,
                        GILT,
                        TRIM,
                    )


def caryatid(g, v):
    # Fluted skirt, belt, shoulders and capital. Sculptural interpretation
    # of the paired allegories on the Palestro arch.
    def ring(x, z, y, r, w):
        return [(x + cos(t) * r, v + z + sin(t) * w, y) for t in np.arange(12) * pi / 6]

    rings = [
        ring(*spec)
        for spec in [
            (0.21, 0, 2.95, 0.19, 0.245),
            (0.26, 0.02, 3.11, 0.22, 0.21),
            (0.25, -0.03, 3.7, 0.17, 0.165),
            (0.22, 0.04, 4.07, 0.2, 0.187),
            (0.235, 0.01, 4.24, 0.146, 0.14),
            (0.24, 0, 4.55, 0.18, 0.245),
            (0.225, 0, 4.64, 0.155, 0.224),
            (0.231, 0, 4.68, 0.083, 0.086),
            (0.266, 0, 4.74, 0.116, 0.111),
            (0.256, 0, 4.89, 0.145, 0.145),
            (0.21, 0, 5.04, 0.159, 0.147),
            (0.21, 0, 5.12, 0.096, 0.117),
        ]
    ]
    for a, b in pairwise(rings):
        for i in range(12):
            g.quad(a[i - 1], a[i], b[i], b[i - 1], STONE, CLOSE)
    # Hair, eyelids and nose in shallow relief, distinct drapery on each side.
    sign = np.sign(v)
    g.tri(
        (0.386, v - 0.028, 4.797),
        (0.386, v + 0.028, 4.797),
        (0.44, v, 4.81),
        LIME,
        TRIM,
    )
    g.tri((0.403, v, 4.888), (0.386, v - 0.028, 4.797), (0.44, v, 4.81), STONE, TRIM)
    g.tri((0.403, v, 4.888), (0.386, v + 0.028, 4.797), (0.44, v, 4.81), LIME, TRIM)
    g.beam((0.395, v - 0.038, 4.778), (0.395, v + 0.038, 4.778), 0.012, SHADE, TRIM)
    for k in range(3):
        g.strips(
            [
                (0.33, v - sign * 0.21, 4.61 - 0.036 * k),
                (0.426, v, 4.5 - 0.037 * k),
                (0.383, v + sign * 0.122, 4.46 - 0.042 * k),
                (0.319, v + sign * 0.174, 4.38 - 0.043 * k),
            ],
            0.029,
            LIME,
            TRIM,
        )
    for side in (-1, 1):
        g.beam(
            (0.4, v + side * 0.022, 4.854),
            (0.376, v + side * 0.09, 4.866),
            0.019,
            SHADE,
            TRIM,
        )
        g.beam(
            (0.398, v + side * 0.02, 4.89),
            (0.367, v + side * 0.098, 4.90),
            0.021,
            LIME,
            TRIM,
        )
        for k in range(3):
            g.strips(
                [
                    (0.38 - 0.03 * k, v, 4.952 + 0.038 * k),
                    (0.343 - 0.028 * k, v + side * 0.097, 4.933 + 0.036 * k),
                    (0.305 - 0.026 * k, v + side * (0.138 + 0.015 * k), 4.832),
                    (0.275 - 0.022 * k, v + side * 0.129, 4.69),
                ],
                0.036,
                LIME,
                TRIM,
            )
        g.strips(
            [
                (0.22, v + side * 0.183, 4.53),
                (0.315, v + side * 0.251, 4.17),
                (0.395, v + side * 0.09, 4.04),
            ],
            0.12,
            LIME,
            CLOSE,
        )
    for i in (0, 1, 2, 10, 11):
        g.strips([ring[i] for ring in rings[:5]], 0.032, LIME, CLOSE)
    g.box(0.024, v - 0.27, 0.51, v + 0.27, 2.83, 2.95, LIME)
    g.box(0.024, v - 0.27, 0.51, v + 0.27, 5.09, 5.22, STONE, bottom=True)


def porches(g, f):
    for end, (origin, skew) in enumerate(f.portals):
        s = end * 2 - 1
        limit = f.glass[end]
        start = f.shop[end]
        h = f.soffit
        for v in (-1.5, 1.5):
            u = origin + v * skew
            g.wall((u, v), (start, v), -0.18, 3.45, STONE)
            g.wall((u, v), (limit, v), 3.45, h, LIME)
            for y in (0.32, 3.33):
                g.beam((u, v * 0.98, y), (start, v * 0.98, y), 0.085, SHADE, CLOSE)
        g.quad(
            (origin - 1.5 * skew, -1.5, h),
            (limit, -1.5, h),
            (limit, 1.5, h),
            (origin + 1.5 * skew, 1.5, h),
            CREAM,
        )
        for u in np.linspace(
            origin - 1.1 * s, limit + 0.48 * s, round(abs(limit - origin) / 2.45)
        ):
            g.beam((u, -1.5, h - 0.065), (u, 1.5, h - 0.065), 0.142, STONE, FAR)
            lamp(g, u, h - 0.92)
        face = Mesh(lambda p: p)
        # Use the outward normal at each end for legible signs on both sides.
        accent = DARK if f.cerf and not end else STONE
        for v in (-1.69, 1.69):
            face.box(0.01, v - 0.2, 0.175, v + 0.2, 0, h + 0.25, accent)
            for y in (0.22, 2.87, h - 0.12):
                face.box(
                    0.01,
                    v - 0.246,
                    0.266,
                    v + 0.246,
                    y,
                    y + 0.116,
                    LIME,
                    CLOSE,
                    bottom=True,
                )
            for dv in (-0.122, 0, 0.122):
                face.beam((0.19, v + dv, 0.4), (0.19, v + dv, 2.87), 0.038, LIME, CLOSE)
            if not f.cerf and end:
                caryatid(face, v)
        face.box(0.014, -1.988, 0.248, 1.988, h - 0.01, h + 0.596, STONE, bottom=True)
        face.box(0.018, -2.066, 0.392, 2.066, h + 0.595, h + 0.728, LIME, bottom=True)
        rise = 1.38 if not (f.cerf and end) else 0.18
        arch = [
            (1.5 * cos(t), h - 0.075 - rise * (1 - sin(t)))
            for t in np.linspace(0, pi, 21)
        ]
        for (v, y), (w, z) in pairwise(arch):
            face.quad((0.096, v, y), (0.096, w, z), (0.096, w, h), (0.096, v, h), LIME)
            face.quad((-0.12, v, y), (-0.12, w, z), (-0.12, w, h), (-0.12, v, h), STONE)
            face.quad(
                (0.096, v, y), (0.096, w, z), (-0.12, w, z), (-0.12, v, y), accent
            )
            face.beam((0.125, v, y), (0.125, w, z), 0.075, accent, FAR)
        title = "PASSAGE DU GRAND CERF" if f.cerf else "PASSAGE DU BOURG L’ABBÉ"
        # Palestro has a narrower inscription between the two sculpted heads.
        width = 2.71 if not f.cerf and end else 3.57
        _letters(
            face, title, 0.259, 0, h + 0.283, width, 0.062, CLOSE, (0, (97, 52, 39))
        )
        if not f.cerf and end:
            for v in np.linspace(-1.32, 1.32, 17):
                face.box(
                    0.233,
                    v - 0.045,
                    0.358,
                    v + 0.045,
                    h + 0.502,
                    h + 0.602,
                    LIME,
                    TRIM,
                    bottom=True,
                )
            face.box(
                0.12,
                -0.128,
                0.33,
                0.128,
                h - 0.215,
                h + 0.087,
                LIME,
                CLOSE,
                bottom=True,
            )
            for radius, depth, thick, mat in [
                (1.566, 0.169, 0.045, SHADE),
                (1.603, 0.184, 0.058, LIME),
            ]:
                face.strips(
                    [
                        (depth, radius * cos(t), h - 1.455 + (radius - 0.12) * sin(t))
                        for t in np.linspace(0.075, pi - 0.075, 21)
                    ],
                    thick,
                    mat,
                    CLOSE,
                )

        if f.cerf and end:
            # Simplified relief of the Paris ship above Le Pas Sage.
            def shield(v, y):
                return 0.305, v, h + 0.71 + y

            face.quad(
                shield(-0.45, 0),
                shield(0.45, 0),
                shield(0.45, 0.64),
                shield(-0.45, 0.64),
                STONE,
                CLOSE,
            )
            face.tri(shield(-0.45, 0), shield(0, -0.18), shield(0.45, 0), STONE, CLOSE)

            def gold(v, y):
                return 0.33, v, h + 0.71 + y

            face.quad(
                gold(-0.371, 0.17),
                gold(0.36, 0.17),
                gold(0.206, 0.035),
                gold(-0.22, 0.035),
                GILT,
                CLOSE,
            )
            face.beam(gold(0, 0.14), gold(0, 0.61), 0.033, GILT, CLOSE)
            for sign in (-1, 1):
                face.tri(
                    gold(sign * 0.034, 0.535),
                    gold(sign * 0.034, 0.218),
                    gold(sign * 0.302, 0.22),
                    GILT,
                    CLOSE,
                )
            face.beam(shield(-0.52, 0.62), shield(0.52, 0.62), 0.095, LIME, CLOSE)
        for reach, faces in face.batches.items():
            for points, *attributes in faces:
                p = np.array(points, float)
                p[:, 1] *= s
                p[:, 0] = origin + p[:, 1] * skew + s * p[:, 0]
                g.batches[reach].append((p, *attributes))
