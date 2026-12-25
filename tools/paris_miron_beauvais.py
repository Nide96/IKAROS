"""Street front of the Hôtel de Beauvais. The doors are closed on rue Miron."""

from itertools import pairwise
from math import cos, pi, sin, tau

import numpy as np
import shapely as sh
from paris_cite_letters import inscription
from paris_halles_mesh import (
    CLOSE,
    FAR,
    GLASS,
    GOLD,
    IRON,
    LIME,
    MID,
    SHADE,
    SLATE,
    STONE,
    TRIM,
    ZINC,
)
from paris_industrial import lathe, loft
from paris_marais_hotels import Face, chimney

AXIS = 14.24
BOW = 13.18
FRONT = -0.067
BACK = 16.61
BALCONY = 16.18
CORNICE = 22.88
TRAVES = (-11.55, -8.38, -5.13, 0, 5.13, 8.38, 11.55)
CUT = (21, (214, 195, 166))
SAND = (21, (203, 184, 158))
PALE = (21, (225, 210, 187))
PAINT = (0, (228, 219, 196))
LEAD = (43, (79, 86, 99))
WALNUT = (0, (78, 42, 30))
DARK = (0, (50, 30, 26))
GLOSS = (0, (122, 73, 48))


def ellipse(f, u, h, d, w, r, mat, reach=TRIM, n=14):
    points = [
        f.p(u + w * cos(a), h + r * sin(a), d) for a in np.linspace(0, tau, n + 1)
    ]
    for a, b in pairwise(points):
        f.g.tri(f.p(u, h, d), a, b, mat, reach)


def head(f, u, h, d, scale=1):
    """Stylised mascaron cut into the projecting keystone."""
    g, p = f.g, f.p
    s = scale
    ellipse(f, u, h, d, 0.27 * s, 0.35 * s, SHADE, CLOSE)
    ellipse(f, u, h, d + 0.013, 0.208 * s, 0.29 * s, LIME, CLOSE)
    for sign in (-1, 1):
        ellipse(
            f,
            u + sign * 0.083 * s,
            h + 0.064 * s,
            d + 0.028,
            0.056 * s,
            0.033 * s,
            SHADE,
            TRIM,
            7,
        )
        g.beam(
            p(u + sign * 0.15 * s, h + 0.094 * s, d + 0.03),
            p(u + sign * 0.018 * s, h + 0.106 * s, d + 0.066),
            0.032 * s,
            STONE,
            TRIM,
        )
    g.tri(
        p(u, h + 0.097 * s, d + 0.046),
        p(u - 0.063 * s, h - 0.063 * s, d + 0.082),
        p(u + 0.058 * s, h - 0.063 * s, d + 0.148),
        STONE,
        TRIM,
    )
    ellipse(f, u, h - 0.134 * s, d + 0.03, 0.081 * s, 0.026 * s, SHADE, TRIM, 8)
    for j in range(5):
        a = j * pi / 4
        ellipse(
            f,
            u + 0.201 * s * cos(a),
            h + 0.265 * s * sin(a),
            d + 0.04,
            0.07 * s,
            0.09 * s,
            STONE,
            TRIM,
            7,
        )


def arch_light(f, u, width, y, h, r, *, bars=4, frame=PAINT):
    """Segmental fanlight above deeply recessed glass and a stone sill."""
    half = width / 2
    p, g = f.p, f.g
    if y < h:
        f.panel(u, width, y, h, 0.04, GLASS)
        f.panel(u, width, y, y + 0.08, 0.086, frame, CLOSE)
        for t in np.arange(y + 0.61, h, 0.615):
            f.panel(u, width, t - 0.029, t + 0.029, 0.093, frame, CLOSE)
    path = [(u + half * cos(t), h + r * sin(t)) for t in np.linspace(0, pi, 15)]
    for a, b in pairwise(path):
        g.tri(p(u, h, 0.04), p(*a, 0.04), p(*b, 0.04), GLASS, MID)
        g.quad(p(*a, 0.048), p(*b, 0.048), p(*b, 0.2), p(*a, 0.2), SHADE, CLOSE)
    g.strips([p(x, t, 0.165) for x, t in path], 0.127, LIME, CLOSE)
    for x in np.linspace(-half, half, bars + 1):
        f.panel(
            u + x,
            0.065,
            y,
            h + r * max(0, 1 - (x / half) ** 2) ** 0.5,
            0.103,
            frame,
            CLOSE,
        )
    f.panel(u, width, h - 0.031, h + 0.031, 0.121, frame, CLOSE)
    f.band(u, width + 0.25, y - 0.095, 0.165, 0.225, CUT)


def rustication(f, x, w, lo, hi, depth):
    f.band(x, w - 0.064, (lo + hi) / 2, hi - lo, depth * 0.79, CUT)
    levels = np.linspace(lo, hi, max(2, round((hi - lo) / 0.42) + 1))
    for j, (a, b) in enumerate(pairwise(levels)):
        f.band(
            x,
            w,
            (a + b) * 0.5,
            b - a - 0.037,
            depth + (j % 2) * 0.012,
            PALE if j % 5 == 1 else CUT,
            CLOSE,
        )


def balusters(f, x, y, w, depth, bow=0):
    """The centre balcony swells in plan, the two side balconies are flat."""
    p, g = f.p, f.g

    def at(t, dy):
        return p(x + t * w * 0.5, y + dy, depth + bow * (1 - t * t))

    grid = np.linspace(-1, 1, 13 if bow else 2)
    lip = [at(t, 0.035) for t in grid]
    g.strips(lip, 0.225, LIME, FAR, 0.19)
    for a, b in pairwise(grid):
        for dy in (0.041, -0.152):
            g.quad(
                at(a, dy),
                at(b, dy),
                p(x + b * w / 2, y + dy),
                p(x + a * w / 2, y + dy),
                CUT,
                FAR,
            )
    for s in (-1, 1):
        g.quad(
            at(s, 0.041),
            at(s, -0.152),
            p(x + s * w / 2, y - 0.152),
            p(x + s * w / 2, y + 0.041),
            CUT,
            FAR,
        )
    g.strips(
        [at(t, 0.86) for t in np.linspace(-1, 1, 13 if bow else 2)],
        0.171,
        CUT,
        MID,
        0.14,
    )
    if bow:
        f.g.beam(at(0, 0.01), at(0, 0.89), 0.30, CUT, MID)
    for t in np.linspace(-0.97, 0.97, 2 * round(w * 1.6) + 1):
        if bow and abs(t) < 0.05:
            continue
        a, b, _ = at(t, 0)
        lathe(
            g,
            a,
            b,
            [
                (y + 0.12, 0.097),
                (y + 0.21, 0.068),
                (y + 0.37, 0.11),
                (y + 0.55, 0.052),
                (y + 0.71, 0.062),
                (y + 0.76, 0.094),
            ],
            PALE,
            CLOSE,
            6,
        )


def rail(f, u, h, w):
    """Forged pairs of inward scrolls flanking a small gilt rosette."""
    g, p = f.g, f.p
    for dy in (0, 0.79):
        g.beam(
            p(u - w * 0.5, h + dy, 0.386),
            p(u + w * 0.5, h + dy, 0.386),
            0.052,
            IRON,
            MID,
        )
    for sign in (-1, 1):
        x = u + sign * w * 0.479
        g.beam(p(x, h, 0.39), p(x, h + 0.881, 0.39), 0.057, IRON, MID)
        g.beam(p(x, h + 0.76, 0.39), p(x, h + 0.76, 0.031), 0.041, IRON, CLOSE)
        ring = []
        for a in np.linspace(-pi / 2, 1.9 * pi, 15):
            r = 0.34 - 0.03 * a
            ring.append(
                p(u + sign * (0.616 + r * cos(a)), h + 0.441 + r * sin(a), 0.391)
            )
        g.strips([p(u, h + 0.04, 0.391), *ring], 0.032, IRON, TRIM)
    ellipse(f, u, h + 0.413, 0.42, 0.072, 0.135, GOLD, CLOSE, 9)
    g.beam(p(u, h + 0.04, 0.38), p(u, h + 0.81, 0.38), 0.052, IRON, CLOSE)


def cloth(f, side):
    """Two standards carried on the central balcony."""
    g, p = f.g, f.p
    x = 0.56 * side
    ink = ((0, (28, 49, 94)), (0, (239, 232, 214)), (0, (175, 52, 48)))
    azure = (0, (35, 63, 122))
    g.beam(
        p(x, BALCONY + 0.04, 0.71),
        p(x + 0.31 * side, BALCONY + 3.46, 1.253),
        0.038,
        IRON,
        CLOSE,
    )

    def point(a, b):
        return p(
            x + side * (0.29 - 0.51 * a - 0.234 * b),
            BALCONY + 3.373 - 1.865 * b - 0.71 * a,
            1.24 + 0.411 * a - 0.18 * b + 0.12 * sin(2 * pi * a),
        )

    for i in range(6):
        a, b = i / 6, (i + 1) / 6
        g.quad(
            point(a, 0),
            point(b, 0),
            point(b, 1),
            point(a, 1),
            ink[i // 2] if side < 0 else azure,
            CLOSE,
        )
    if side > 0:
        for i in range(12):
            u, v, h = point(
                0.51 + 0.31 * cos(i * pi / 6), 0.5 + 0.119 * sin(i * pi / 6)
            )
            g.tri(
                (u - 0.027, v - 0.02, h),
                (u + 0.027, v - 0.02, h),
                (u, v - 0.028, h + 0.057),
                GOLD,
                TRIM,
            )


def door(g, f, base):
    # A real recess ending on the paired leaves. Keep the vestibule reachable
    # from the columned court, without a gap through the street entrance.
    p = f.p
    g.box(AXIS - 1.93, 0.89, AXIS + 1.93, 1.075, 7.36, 15.07, DARK)
    leaves = Face(g, (AXIS, 0.89), (AXIS - 1, 0.89))
    for sign in (-1, 1):
        x = 0.812 * sign
        leaves.panel(x, 1.555, base - 0.29, base + 5.416, 0.032, WALNUT)
        for cy, w, r, sides_count in [
            (0.804, 0.649, 0.629, 8),
            (2.006, 0.668, 0.556, 4),
            (3.36, 0.669, 0.651, 4),
        ]:
            if sides_count == 4:
                path = [(-1, -1), (1, -1), (1, 1), (-1, 1)]
            else:
                path = [
                    (cos(a), sin(a))
                    for a in np.linspace(pi / 8, 2 * pi + pi / 8, 8, endpoint=False)
                ]

            def moulding(scale, depth, x=x, w=w, cy=cy, r=r, path=path):
                return [
                    leaves.p(x + dx * w * scale, base + cy + dy * r * scale, depth)
                    for dx, dy in path
                ]

            loft(
                g,
                [
                    moulding(1, 0.044),
                    moulding(0.9, 0.117),
                    moulding(0.74, 0.12),
                    moulding(0.61, 0.046),
                ],
                GLOSS,
                CLOSE,
            )
            if cy < 3:
                loft(
                    g,
                    [moulding(0.54, 0.048), moulding(0.38, 0.151)],
                    WALNUT,
                    CLOSE,
                    cap=True,
                )
        for y in (0.16, 1.41, 2.658, 4.11, 4.28):
            leaves.band(x, 1.49, base + y, 0.085, 0.131, GLOSS, CLOSE)
        for r, d, mat in (
            (0.391, 0.08, DARK),
            (0.322, 0.11, GLOSS),
            (0.256, 0.143, WALNUT),
        ):
            ellipse(leaves, x, base + 3.376, d, r, r, mat, CLOSE, 20)
        # Carved profiles face one another inside the two medallions.
        silhouette = [
            (-0.089, -0.148),
            (-0.048, -0.072),
            (-0.127, 0.011),
            (-0.12, 0.126),
            (-0.042, 0.19),
            (0.083, 0.15),
            (0.099, 0.066),
            (0.148, 0.003),
            (0.113, -0.012),
            (0.087, -0.085),
            (0.022, -0.091),
            (0.098, -0.166),
        ]
        profile = [
            leaves.p(x - sign * dx, base + 3.376 + dy, 0.187) for dx, dy in silhouette
        ]
        for a, b in pairwise([*profile, profile[0]]):
            g.tri(leaves.p(x, base + 3.38, 0.239), a, b, GLOSS, TRIM)
        for j in range(5):
            ellipse(
                leaves,
                x + 0.097 * sign,
                base + 3.359 + 0.032 * j,
                0.21,
                0.046,
                0.039,
                GLOSS,
                TRIM,
                7,
            )
        for j in range(13):
            t = j * pi / 6.5
            ellipse(
                leaves,
                x + 0.359 * cos(t),
                base + 3.376 + 0.359 * sin(t),
                0.113,
                0.021,
                0.022,
                GLOSS,
                TRIM,
                6,
            )
        for x1 in (0.072, 1.53):
            leaves.band(x1 * sign, 0.129, base + 2.10, 4.07, 0.131, WALNUT, CLOSE)
        for j in range(2):
            u, v, _ = p(sign * 1.54, base, 0.024 + 0.012 * j)
            if j == 0:
                lathe(
                    g,
                    u,
                    v,
                    [
                        (base - 0.061, 0.31),
                        (base + 0.18, 0.332),
                        (base + 0.38, 0.151),
                        (base + 0.55, 0.235),
                        (base + 0.81, 0.085),
                        (base + 0.913, 0.128),
                        (base + 0.99, 0.026),
                    ],
                    CUT,
                    FAR,
                    n=9,
                    cap=True,
                )
    leaves.band(0, 0.096, base + 2.011, 4.227, 0.183, GLOSS, CLOSE)
    garland = [
        leaves.p(x, base + 4.539 + 0.272 * x * x, 0.143)
        for x in np.linspace(-1.43, 1.43, 18)
    ]
    g.strips(garland, 0.142, WALNUT, CLOSE)
    for j in (-1, 1):
        for x in (1.666, 1.755):
            f.band(x * j, 0.115, base + 2.90, 6.51, 0.258, LIME)
    crown = [(x, base + 6.678 - 0.142 * x * x) for x in np.linspace(-1.83, 1.83, 15)]
    for a, b in pairwise(crown):
        g.quad(
            p(*a, 0.288),
            p(*b, 0.288),
            p(b[0], BALCONY, 0.288),
            p(a[0], BALCONY, 0.288),
            CUT,
            FAR,
        )
        g.quad(p(*a, 0.288), p(*b, 0.288), p(*b, -1.0), p(*a, -1.0), SAND, FAR)
        g.quad(
            p(*a, 0.317),
            p(*b, 0.317),
            p(b[0], b[1] + 0.31, 0.378),
            p(a[0], a[1] + 0.31, 0.378),
            LIME,
            MID,
        )
    # The principal carved head is viewed from close range under the balcony.
    from paris_figures import portrait

    portrait(
        g,
        lambda u, z, h: p(u, h, z),
        (0, 0.414, BALCONY - 0.48),
        0.223,
        PALE,
        SAND,
        small=True,
        reach=TRIM,
    )
    f.panel(-1.94, 0.309, base + 4.13, base + 4.363, 0.464, PALE, CLOSE)
    # Both figures on the original limestone number tile.
    for k, segments in ((-2.01, "acdefg"), (-1.899, "abcdefg")):
        for t in segments:
            x0, y0, x1, y1 = {
                "a": (0, 2, 1, 2),
                "b": (1, 2, 1, 1),
                "c": (1, 1, 1, 0),
                "d": (0, 0, 1, 0),
                "e": (0, 1, 0, 0),
                "f": (0, 2, 0, 1),
                "g": (0, 1, 1, 1),
            }[t]
            g.beam(
                p(k + 0.069 * x0, base + 4.17 + 0.067 * y0, 0.474),
                p(k + 0.069 * x1, base + 4.17 + 0.067 * y1, 0.474),
                0.013,
                IRON,
                TRIM,
            )
    f.panel(2.42, 1.042, base + 2.33, base + 2.996, 0.493, LIME, CLOSE)
    for j, word in enumerate(("COUR", "ADMINISTRATIVE", "D APPEL DE PARIS")):
        inscription(
            g,
            lambda u, z, h: p(2.42 + u, h, z),
            word,
            base + 2.817 - j * 0.14,
            0.504,
            0.011,
            IRON,
            TRIM,
        )


def street(g, h):
    f = Face(g, (AXIS, FRONT), (AXIS - 1, FRONT))
    y = h["door"] + 0.18
    e = h["cornice"]
    door(g, f, y)
    for top, height, d, mat in [
        (BALCONY - 0.24, 0.142, 0.338, SHADE),
        (BALCONY - 0.083, 0.243, 0.517, CUT),
        (BALCONY + 0.06, 0.096, 0.611, LIME),
        (CORNICE - 0.124, 0.198, 0.308, CUT),
        (CORNICE + 0.121, 0.138, 0.395, LIME),
        (e - 0.581, 0.153, 0.279, LIME),
        (e - 0.188, 0.259, 0.635, CUT),
        (e, 0.142, 0.736, LIME),
    ]:
        f.band(0, 29.24, top, height, d, mat, FAR)
    for x in np.linspace(-13.92, 13.92, 44):
        f.band(x, 0.193, e - 0.396, 0.294, 0.472, CUT, CLOSE)
    for s in (-1, 1):
        for lo, hi in ((y - 0.5, BALCONY - 0.29), (BALCONY + 0.16, CORNICE - 0.21)):
            rustication(f, 2.492 * s, 1.131, lo, hi, 0.433)
        rustication(f, 13.946 * s, 0.831, y - 0.25, e - 0.712, 0.234)
        # Floral urns flank the central upper window.
        u, v, _ = f.p(2.66 * s, CORNICE, 0.325)
        lathe(
            g,
            u,
            v,
            [
                (CORNICE, 0.222),
                (CORNICE + 0.31, 0.165),
                (CORNICE + 0.64, 0.441),
                (CORNICE + 0.96, 0.491),
                (CORNICE + 1.084, 0.381),
                (CORNICE + 1.189, 0.517),
            ],
            PALE,
            CLOSE,
            8,
            cap=True,
        )
        for j in range(7):
            ellipse(
                f,
                2.66 * s + 0.36 * cos(j * pi / 6),
                CORNICE + 1.11 + 0.42 * sin(j * pi / 6),
                0.643,
                0.119,
                0.149,
                CUT,
                TRIM,
                8,
            )
        cloth(f, s)
    for i, x in enumerate(TRAVES):
        boss = i % 2 == 1
        if not boss:
            f.light(x, 2.34, y + 0.09, y + 3.378, door=True)
            arch_light(f, x, 2.69, y + 4.26, y + 4.38, 1.57)
            head(f, x, y + 6.26, 0.227, 0.827)
        elif x != 0:
            f.panel(x, 0.784, y, y + 3.41, 0.054, PAINT)
            f.panel(x, 0.69, y + 2.649, y + 3.339, 0.068, GLASS)
            f.light(x, 0.79, y + 4.12, y + 5.52)
            for s in (-1, 1):
                g.beam(
                    f.p(x + s * 1.095, y + 5.24, 0.103),
                    f.p(x + s * 1.095, BALCONY - 0.25, 0.78),
                    0.265,
                    SAND,
                    MID,
                )
                ellipse(
                    f, x + 1.093 * s, BALCONY - 0.41, 0.821, 0.203, 0.222, LIME, CLOSE
                )
        f.light(x, 2.116 if x else 2.317, BALCONY + 0.128, CORNICE - 1.69)
        f.light(x, 1.804, CORNICE + 0.286, e - 1.247)
        if boss:
            f.band(x, 2.82, CORNICE - 1.106, 0.215, 0.536, LIME, MID)
            for s in (-1, 1):
                f.band(x + s * 1.083, 0.174, CORNICE - 1.381, 0.448, 0.415, CUT, CLOSE)
            balusters(
                f,
                x,
                BALCONY,
                3.713 if x == 0 else 2.977,
                0.612 if x == 0 else 0.981,
                0.60 if x == 0 else 0,
            )
            rail(f, x, CORNICE + 0.233, 2.52)
        else:
            rail(f, x, BALCONY + 0.106, 2.30)
    for x in TRAVES:
        u = AXIS - x
        g.box(
            u - 0.724, 0.56, u + 0.724, 3.76, e + 0.153, e + 2.164, LEAD, FAR, cap=SLATE
        )
        dormer = Face(g, (u, 0.56), (u - 1, 0.56))
        dormer.panel(0, 1.127, e + 0.33, e + 1.94, 0.037, GLASS)
        dormer.panel(0, 0.066, e + 0.33, e + 1.94, 0.076, PAINT, CLOSE)
        for t in (0.923, 1.483):
            dormer.panel(0, 1.132, e + t, e + t + 0.049, 0.078, PAINT, CLOSE)
        dormer.band(0, 1.721, e + 2.151, 0.147, 0.175, ZINC)


def shell(g, h):
    """The carriageway has two parallel jambs and no invisible cross-wall."""
    e = h["cornice"]
    a, b = (-0.372, FRONT), (28.838, FRONT)
    c, d = (27.195, 10.617), (24.858, 16.336)
    j, k = (4.774, BACK), (-4.046, BACK)
    left = [a, (AXIS - 1.837, FRONT), (BOW - 1.84, BACK), j, k]
    right = [(AXIS + 1.837, FRONT), b, c, d, (BOW + 1.84, BACK)]
    for loop in (left, right):
        g.solid(loop, 6.81, 15.033, CUT)
    upper = [a, b, c, d, (BOW + 1.84, BACK), j, k]
    g.solid(upper, 15.033, e, STONE, bottom=True)
    g.solid(
        [k, j, (4.872, 24.369), (-7.507, 24.441), (-4.614, 19.16)],
        6.81,
        27.18,
        CUT,
        cap=SLATE,
    )
    # The ridge runs parallel to the street. Clip both slopes to the actual
    # party boundaries, including the staggered corner on the east.
    roof = sh.Polygon(upper)

    def pitch(z):
        return float(np.interp(z, [FRONT, 8.10, BACK], [e, h["ridge"], h["back"]]))

    for z0, z1 in ((-0.4, 8.1), (8.1, 17.0)):
        field = sh.intersection(roof, sh.box(-6, z0, 30, z1))
        g.slab(field, lambda x, z: pitch(z), SLATE)
        for (x, y), (xx, yy) in pairwise(field.exterior.coords):
            if y == yy == 8.1:
                continue
            g.quad((x, y, e), (xx, yy, e), (xx, yy, pitch(yy)), (x, y, pitch(y)), CUT)
    g.beam((-2.15, 8.1, h["ridge"]), (27.5, 8.1, h["ridge"]), 0.122, ZINC)
    for x in (-0.86, 26.755):
        chimney(g, x, 7.435, 31.8, 35.04)
    wing = sh.Polygon([k, j, (4.872, 24.369), (-7.507, 24.441), (-4.614, 19.16)])
    for a, b in ((15, 20.18), (20.18, 26.0)):
        field = wing.intersection(sh.box(-10, a, 8, b))

        def top(x, z):
            return float(np.interp(z, [16.25, 20.18, 24.45], [28.17, h["wing"], 27.18]))

        g.slab(field, top, ZINC)
        for u, v in pairwise(field.exterior.coords):
            if u[1] == v[1] == 20.18:
                continue
            g.quad((*u, 27.18), (*v, 27.18), (*v, top(*v)), (*u, top(*u)), CUT)
    # Ribbed soffit and the inner side of the solid street door.
    for z in np.linspace(2.18, 15.91, 5):
        x = AXIS + (BOW - AXIS) * (z - FRONT) / (BACK - FRONT)
        g.beam((x - 1.887, z, 14.894), (x + 1.887, z, 14.894), 0.221, SAND, FAR, 0.283)
        for s in (-1, 1):
            g.box(
                x + s * 1.717 - 0.137,
                z - 0.115,
                x + s * 1.717 + 0.137,
                z + 0.115,
                7.26,
                14.944,
                SAND,
            )
            g.box(
                x + s * 1.717 - 0.188,
                z - 0.161,
                x + s * 1.717 + 0.188,
                z + 0.161,
                14.50,
                14.794,
                PALE,
            )
    gate = Face(g, (AXIS, 1.075), (AXIS + 1, 1.075))
    for x in (-0.811, 0.811):
        gate.panel(x, 1.54, 8.6, 13.933, 0.034, WALNUT)
        for y in (9.5, 11.02, 12.54):
            gate.band(x, 1.28, y, 1.22, 0.131, GLOSS, CLOSE)
            gate.panel(x, 1.11, y - 0.55, y + 0.55, 0.152, WALNUT, CLOSE)


def hotel(g, h):
    from paris_miron_cour import courtyard

    shell(g, h)
    street(g, h)
    courtyard(g, h)
