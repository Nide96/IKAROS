"""Saint-Paul-Saint-Louis. Three orders facing north and a ribbed crossing dome."""

from itertools import pairwise
from math import cos, pi, sin, tau

import numpy as np
from paris_carrousel import LANTERN, lantern
from paris_eustache import arc, arch
from paris_halles_mesh import (
    CLOSE,
    FAR,
    GLASS,
    GOLD,
    IRON,
    LIME,
    MID,
    PAVING,
    SHADE,
    STONE,
    TRIM,
    WARM,
)
from paris_industrial import disc, lathe
from paris_maraissud_facades import OAK, PALE, front, hip, niche, pediment, side
from paris_ordres import LEAD, SLATE, STAINED, column
from paris_paroisses import balusters, course
from paris_quais import band
from paris_statues import bulb

RED = (0, (131, 36, 49))
RAISED = (0, (157, 51, 58))
RIM = (43, (64, 66, 71))
GILT = (44, (226, 169, 68), 221)
WHITE = (0, (244, 237, 214))
SHADOW = (0, (46, 40, 39))


def clock(g):
    y = 28.74
    f = front(0.49, -1)
    # A gilt Roman numeral dial inside the darker radial glazing.
    for r, d, m in (
        (2.311, 0.092, STAINED),
        (1.707, 0.162, GILT),
        (1.563, 0.238, WHITE),
    ):
        disc(g, f(0, y, d), (0, -1, 0), r, m, FAR, 48)
    arc(g, f, 0, y, 2.305, 0.24, 0.307, LIME, FAR, 36, True)
    arc(g, f, 0, y, 1.688, 0.092, 0.273, GILT, MID, 36, True)

    def pt(t, r, d):
        return f(r * sin(t), y + r * cos(t), d)

    for i in range(60):
        a = tau * i / 60
        g.beam(pt(a, 1.76, 0.148), pt(a, 2.30, 0.148), 0.043, GILT, MID)
        g.beam(
            pt(a, 1.403 if i % 5 else 1.335, 0.284),
            pt(a, 1.505, 0.284),
            0.025,
            RIM,
            CLOSE,
        )
    for i, s in enumerate(
        ("XII", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI")
    ):
        a = i * pi / 6
        for j, c in enumerate(s):
            b = (j - (len(s) - 1) / 2) * 0.186

            def pos(w, r, a=a, b=b):
                return f(
                    r * sin(a) + (b + w) * cos(a),
                    y + r * cos(a) - (b + w) * sin(a),
                    0.306,
                )

            if c == "I":
                g.beam(pos(0, 1.014), pos(0, 1.291), 0.042, RIM, CLOSE)
            else:
                for k in (-1, 1):
                    g.beam(
                        pos(0 if c == "V" else -0.071 * k, 1.014),
                        pos(0.071 * k, 1.291),
                        0.042,
                        RIM,
                        CLOSE,
                    )
    for a, r in ((pi / 3, 1.277), (-pi * 0.31, 0.89)):
        g.beam(pt(a, -0.202, 0.365), pt(a, r, 0.365), 0.073, RIM, MID)
    disc(g, f(0, y, 0.416), (0, -1, 0), 0.121, GILT, MID, 12)


def leaf(g, x, z, b, r, spring):
    f = front(z, -1, x)
    clear = r * 0.606
    high = b + (3.10 if r > 1.5 else 2.55)
    for k in (-1, 1):
        a, c = sorted([k * clear, k * r])
        g.box(x + a, z, x + c, z + 0.494, b - 0.05, spring, RED)
        u = (a + c) / 2
        for j in range(3):
            y = b + 0.205 + j * (high - b - 0.129) / 3
            band(g, f, a + 0.065, c - 0.065, y, y + 0.71, RAISED, 0.056, MID)
        g.beam(f(u, b + 0.11, 0.077), f(u, high - 0.12, 0.077), 0.033, OAK, CLOSE)
        g.beam(
            f(k * clear, b + 0.965, 0.108),
            f(k * clear, b + 1.314, 0.108),
            0.077,
            GOLD,
            MID,
        )
        # Door leaves folded into the stone returns.
        g.box(
            x + k * clear - 0.06,
            z + 0.416,
            x + k * clear + 0.06,
            z + 1.56,
            b,
            high,
            RED,
        )
        g.beam(
            f(k * (r + 0.194), b, 0.094),
            f(k * (r + 0.194), spring, 0.094),
            0.374,
            LIME,
            FAR,
        )
    g.box(x - clear, z, x + clear, z + 0.51, high, spring, RED, bottom=True)
    for k in (-1, 1):
        u = k * clear * 0.5
        band(
            g,
            f,
            u - 0.406 * clear,
            u + 0.406 * clear,
            high + 0.11,
            spring - 0.182,
            RAISED,
            0.065,
            MID,
        )
        if r > 1.5:
            for h in (high + 0.231, spring - 0.295):
                band(
                    g,
                    f,
                    u - 0.322 * clear,
                    u + 0.322 * clear,
                    h - 0.046,
                    h + 0.046,
                    RED,
                    0.091,
                    CLOSE,
                )
    course(g, f, -r, r, high + 0.019, 0.157, 0.187, RED)
    arch(g, f, 0, spring - 0.06, spring, r, RED, 0.105, frame=False)
    arc(g, f, 0, spring, r, 0.299, 0.251, LIME, FAR, 18)
    course(g, f, -r, r, spring, 0.135, 0.252, OAK, MID)
    for i in range(11):
        t = i * pi / 10
        g.beam(
            f(0, spring, 0.167),
            f(r * cos(t), spring + r * sin(t), 0.167),
            0.052,
            OAK,
            CLOSE,
        )
        if r > 1.5 and i % 2:
            bulb(
                g,
                lambda u, d, y: f(u, y, d),
                (0.68 * r * cos(t), 0.179, spring + 0.68 * r * sin(t)),
                (0.058, 0.034, 0.058),
                GILT,
                CLOSE,
                6,
                4,
            )
    for k in (-1, 1):
        bulb(
            g,
            lambda u, d, y: f(u, y, d),
            (0.43 * r * k, 0.179, (high + spring) / 2),
            (0.119, 0.047, 0.174),
            GILT,
            MID,
            7,
            5,
        )


def vestibule(g, b):
    # All three portals open to a short common vestibule. The darker screen
    # at its rear closes the scene before the nave.
    for i in range(5):
        g.box(
            -12.97,
            -3.194 + i * 0.381,
            12.97,
            2.27,
            b - 0.38,
            b + 0.149 * (i + 1),
            STONE,
        )
    landing = b + 0.745
    g.box(-12.92, 2.27, 13.07, 5.63, b - 0.31, landing, PAVING)
    g.box(-13.08, 4.96, 13.16, 30.47, 5.45, 19.624, STONE)
    g.box(-13.05, 1.742, -12.78, 5.06, 5.38, 16.79, WARM)
    g.box(12.81, 1.742, 13.16, 5.06, 5.38, 16.79, WARM)
    for x, z, r, spring, a, c in (
        (0, 0.45, 1.836, 14.642, -5.75, 5.75),
        (-9.56, 1.794, 0.994, 11.893, -13.21, -5.61),
        (9.56, 1.794, 0.994, 11.893, 5.61, 13.21),
    ):
        for l, h in ((a, x - r), (x + r, c)):
            g.box(l, z, h, 2.274, 5.44, spring, LIME)
        g.box(a, z, c, 2.274, spring, 17.386, LIME, bottom=True)
        leaf(g, x, z - 0.085, landing, r, spring)
        f = front(4.96, -1)
        arch(g, f, x, landing, 12.531, 1.744, SHADOW, 0.054, frame=False)
        arc(g, f, x, 12.531, 1.744, 0.258, 0.261, WARM, MID, 12)
        for k in range(-5, 6):
            a = x + k * 0.30
            g.beam(f(a, landing, 0.119), f(a, 12.531, 0.119), 0.035, IRON, CLOSE)
        for y in (8.74, 11.27, 12.56):
            course(g, f, x - 1.785, x + 1.785, y, 0.109, 0.171, OAK, MID)
    g.box(-13.031, 2.243, 13.03, 5.121, 14.862, 19.62, WARM, bottom=True)
    for x in (-5.85, 5.85):
        column(g, x, 3.031, landing, 14.88, 0.389, FAR, 1, 10)
    for x in (-7.81, -3.91, 3.91, 7.81):
        g.box(
            x - 0.126,
            4.534,
            x + 0.126,
            4.875,
            11.223,
            11.74,
            (14, (230, 200, 143)),
            MID,
            bottom=True,
        )
        g.beam((x, 4.77, 11.13), (x, 4.995, 11.13), 0.125, IRON, MID)


def cartouche(g, f, y, z, size):
    """Shield, moulded scrolls and draped stone on the centre of a tympanum."""

    def p(x, d, h):
        return f(x * size, y + h * size, z + d * size)

    path = [
        (-0.57, 0.663),
        (0, 0.793),
        (0.57, 0.663),
        (0.484, -0.224),
        (0, -0.685),
        (-0.484, -0.224),
        (-0.57, 0.663),
    ]
    for (a, b), (u, v) in pairwise(path):
        g.tri(p(0, 0.239, 0), p(a, 0.126, b), p(u, 0.126, v), STONE, MID)
        g.beam(p(a, 0.178, b), p(u, 0.178, v), 0.114 * size, LIME, MID)
    for k in (-1, 1):
        chain = [
            (0.411, -0.472),
            (0.817, -0.128),
            (0.641, 0.301),
            (0.851, 0.525),
            (1.134, 0.388),
            (0.95, 0.238),
        ]
        g.strips([p(x * k, 0.154, h) for x, h in chain], 0.157 * size, PALE, MID)
        for j in range(2):
            g.strips(
                [
                    p(
                        (0.872 + 2.376 * i / 12) * k,
                        0.142,
                        0.094 - 0.19 * j - 0.42 * sin(pi * i / 12),
                    )
                    for i in range(13)
                ],
                0.132 * size,
                LIME,
                CLOSE,
            )
        for i in range(6):
            bulb(
                g,
                p,
                ((1.129 + 0.34 * i) * k, 0.126, 0.27 - 0.236 * sin(i * pi / 5)),
                (0.276 * size, 0.132 * size, 0.127 * size),
                STONE,
                CLOSE,
                6,
                4,
            )


def facade(g, h):
    b = h["forecourt"][1]
    wall = h["shoulder"][1]
    top = h["pediment"][1]
    vestibule(g, b)
    # Separate returns project at both edges of the central bay.
    g.box(-5.726, 0.49, 5.726, 5.64, 17.379, wall + 0.33, LIME)
    g.box(-13.204, 1.815, 13.204, 4.34, 17.38, wall, STONE)
    g.box(-5.98, 0.996, 5.98, 4.69, wall + 0.25, top - 2.32, STONE)
    f = front(0.45, -1)
    for y, w, d in (
        (19.04, 0.346, 0.946),
        (19.48, 0.778, 0.813),
        (20.097, 0.232, 1.09),
        (20.477, 0.261, 1.253),
        (33.14, 0.453, 0.832),
        (34.04, 0.59, 0.925),
        (34.73, 0.353, 1.072),
    ):
        course(g, f, -5.96, 5.96, y, w, d)
    pediment(g, f, 0, 20.72, 5.756, 2.44, True, 1.108)
    cartouche(g, f, 21.721, 1.107, 1.135)
    cartouche(g, f, 17.713, 0.04, 0.731)
    for k in (-1, 1):
        band(
            g,
            f,
            min(0.96 * k, 2.415 * k),
            max(0.96 * k, 2.415 * k),
            17.139,
            18.424,
            WARM,
            0.037,
            MID,
        )
        band(
            g,
            f,
            min(1.034 * k, 2.328 * k),
            max(1.034 * k, 2.328 * k),
            17.213,
            18.35,
            STONE,
            0.072,
            MID,
        )
    for i in range(33):
        t = pi * i / 32
        x, y = 5.644 * cos(t), 20.714 + 2.178 * sin(t)
        g.beam(f(x, y, 0.81), f(x, y, 1.236), 0.19, PALE, CLOSE, 0.196, True)
    for k in (-1, 1):
        a = front(1.796, -1)
        x = k * 9.56
        for y, w, d in (
            (8.841, 0.27, 0.39),
            (18.98, 0.31, 0.544),
            (19.57, 0.553, 0.524),
            (20.31, 0.379, 0.876),
            (22.44, 0.207, 0.421),
            (32.807, 0.259, 0.634),
            (33.72, 0.634, 0.578),
            (34.64, 0.316, 0.83),
        ):
            if y > 9:
                course(g, a, 5.795 * k, 13.551 * k, y, w, d)
            else:
                for u, v in ((5.83, 8.48), (10.67, 13.42)):
                    course(g, a, u * k, v * k, y, w, d)
        for u in (3.57, 5.104, 6.704, 12.53):
            z = 0.124 if u < 6 else 1.324
            r = 0.6 if u < 6 else 0.5
            px = k * u
            g.box(px - 0.754, z - 0.701, px + 0.754, z + 0.79, b + 0.73, 9.43, STONE)
            column(g, px, z, 9.36, 18.909, r, FAR, 2, 12)
            column(g, px, z, 20.438, 32.96, r * 0.954, FAR, 2, 12)
            if u < 6:
                column(g, px, 0.96, 34.99, 43.53, r * 0.85, FAR, 2, 12)
        # Side doors have triangular stone heads and inscribed panels.
        pediment(g, a, x, 13.833, 1.81, 0.788)
        band(g, a, x - 1.696, x + 1.696, 15.524, 17.672, WARM, 0.103, FAR)
        band(g, a, x - 1.49, x + 1.49, 15.69, 17.5, STONE, 0.157, MID)
        for i in range(5):
            y = 15.92 + i * 0.322
            band(g, a, x - 1.18, x + 1.18, y, y + 0.041, SHADE, 0.187, TRIM)
        niche(g, a, x, 23.73, 5.864, k)
        pediment(g, a, x, 29.984, 1.725, 0.77, True)
        balusters(g, a, *sorted((k * 6.28, k * 12.88)), wall, 1.109)
        for u in (12.74, 7.265):
            x = k * u
            lathe(
                g,
                x,
                2.014,
                [
                    (wall - 0.11, 0.582),
                    (wall + 1.209, 0.532),
                    (wall + 1.404, 0.338),
                    (wall + 1.964, 0.642),
                    (wall + 2.151, 0.644),
                    (wall + 2.612, 0.15),
                    (wall + 2.93, 0.038),
                ],
                LIME,
                MID,
                10,
                True,
            )
    for k in range(-21, 22):
        x = k * 0.572
        z = -0.43 if abs(x) < 5.76 else 1.09
        g.box(x - 0.149, z, x + 0.149, z + 0.43, 19.893, 20.252, PALE, CLOSE)
    clock(g)
    a = front(0.996, -1)
    niche(g, a, 0, 35.81, 5.916, 1)
    course(g, a, -6.12, 6.12, 43.734, 0.542, 0.77, LIME)
    pediment(g, a, 0, 44.22, 6.122, top - 44.22, False, 0.894)
    cartouche(g, a, 45.154, 0.892, 1.013)
    for s in (-1, 1):
        g.tri((s * 6.122, 0.971, 44.22), (0, 0.971, top), (0, 4.69, top), LEAD)
        g.tri((s * 6.122, 0.971, 44.22), (s * 6.122, 4.69, 44.22), (0, 4.69, top), LEAD)
        g.tri((s * 6.122, 4.69, 44.22), (0, 4.69, 44.22), (0, 4.69, top), STONE)
    g.beam((0, 0.761, top - 0.12), (0, 0.761, top + 1.76), 0.2, IRON, FAR, ends=True)
    g.beam(
        (-0.62, 0.761, top + 1.227),
        (0.62, 0.761, top + 1.227),
        0.187,
        IRON,
        FAR,
        ends=True,
    )


def dome(g, h):
    x, z = -0.1, 38.70
    b = h["cornice"][1]
    lantern = h["lantern"][1]
    cap = h["cap"][1]
    cross = h["cross"][1]
    lathe(
        g,
        x,
        z,
        [
            (32.8, 7.66),
            (35.9, 7.593),
            (44.53, 7.14),
            (46.825, 7.48),
            (b - 0.135, 8.013),
            (b, 8.013),
        ],
        STONE,
        FAR,
        48,
        True,
    )
    for i in range(12):
        a = tau * i / 12

        def f(u, y, d=0, a=a):
            return (
                x + (7.625 + d) * cos(a) - u * sin(a),
                z + (7.625 + d) * sin(a) + u * cos(a),
                y,
            )

        arch(g, f, 0, 36.611, 43.169, 1.096, STAINED, 0.022, tracery=False)
        column(g, *f(1.835, 0, -0.077)[:2], 35.301, 46.116, 0.326, MID, 0, 8)
    profile = [
        (b - 0.083, 7.646),
        (49.25, 7.258),
        *[(y, r) for y, _, r in h["profile"]],
        (56.92, 2.094),
    ]
    lathe(g, x, z, profile, SLATE, FAR, 48, True)
    for i in range(12):
        a = tau * i / 12
        g.strips(
            [
                (x + (r + 0.038) * cos(a), z + (r + 0.038) * sin(a), y)
                for y, r in profile
            ],
            0.178,
            LEAD,
            FAR,
        )
    for y, r in (
        (b - 0.4, 7.92),
        (b + 0.61, 7.637),
        (56.813, 2.619),
        (lantern - 0.12, 2.624),
    ):
        lathe(
            g,
            x,
            z,
            [(y - 0.125, r - 0.192), (y, r), (y + 0.184, r)],
            LIME,
            FAR,
            32,
            True,
        )
    lathe(g, x, z, [(56.75, 1.863), (lantern, 1.89)], GLASS, FAR, 24, True)
    for i in range(8):
        a = i * pi / 4
        column(
            g, x + 2.02 * cos(a), z + 2.02 * sin(a), 56.94, lantern, 0.233, MID, 0, 8
        )
    lathe(
        g,
        x,
        z,
        [
            (lantern, 2.483),
            (lantern + 0.913, 2.207),
            (cap - 0.844, 1.462),
            (cap - 0.382, 0.76),
            (cap, 0.212),
        ],
        SLATE,
        FAR,
        24,
        True,
    )
    lathe(
        g,
        x,
        z,
        [
            (cap - 0.121, 0.24),
            (cap + 0.415, 0.149),
            (cap + 0.591, 0.363),
            (cap + 0.916, 0.157),
        ],
        GILT,
        FAR,
        10,
        True,
    )
    g.beam((x, z, cap + 0.91), (x, z, cross), 0.146, GILT, FAR, ends=True)
    g.beam(
        (x - 1.206, z, cross - 0.323),
        (x + 1.206, z, cross - 0.323),
        0.129,
        GILT,
        FAR,
        ends=True,
    )


def body(g, h):
    nave = h["nave"][1]
    crest = h["ridge"][1]
    base = h["aisle"][1]
    g.box(-7.634, 4.019, 7.634, 53.42, 14.86, nave, LIME)
    g.box(-14.305, 30.227, 14.273, 46.982, 5.273, nave, STONE)
    g.box(-13.613, 46.91, 7.014, 53.427, 5.58, base, WARM)
    hip(g, -7.056, 4.15, 7.056, 53.56, nave, crest, 0.057, True)
    hip(g, -13.23, 31.623, 13.24, 45.612, nave, crest, 1.857)
    for s in (-1, 1):
        f = side(s * 13.083, s)
        course(g, f, 4.31, 30.23, base - 0.181, 0.358, 0.488)
        course(g, side(s * 7.634, s), 4.31, 30.23, nave - 0.216, 0.422, 0.419)
        for a, b in ((4.31, 30.218), (46.934, 53.41)):
            if a > 30 and s > 0:
                continue
            u = s * 13.158 if a < 30 else -13.678
            g.quad(
                (u, a, base),
                (u, b, base),
                (s * 7.516, b, 25.102),
                (s * 7.516, a, 25.102),
                SLATE,
            )
            for end in (a, b):
                g.tri(
                    (u, end, base),
                    (s * 7.516, end, base),
                    (s * 7.516, end, 25.102),
                    STONE,
                )
            for z in np.arange(a + 1.21, b, 6.22):
                g.beam(
                    (u, z, base - 0.125),
                    (s * 7.516, z, 30.825),
                    0.761,
                    LIME,
                    FAR,
                    0.799,
                )
                g.beam((u, z, 6.32), (u, z, base), 0.478, WARM, FAR)
        for i in range(4):
            z = 8.973 + i * 6.126
            arch(g, f, z, 10.574, 16.722, 1.304, STAINED, 0.187, tracery=False)
            arch(
                g,
                side(s * 7.634, s),
                z,
                25.88,
                30.132,
                1.561,
                STAINED,
                0.143,
                tracery=False,
            )
        f = side(-14.305 if s < 0 else 14.273, s)
        arch(g, f, 38.644, 19.486, 28.312, 3.17, STAINED, 0.094, divisions=5)
        for z in (31.263, 46.041):
            g.beam(f(z, 6.51, 0.19), f(z, nave, 0.19), 0.728, LIME, FAR)
            for y in (18.825, 31.963):
                course(g, f, z - 0.69, z + 0.69, y, 0.431, 0.719)
        for z in (33.182, 44.122):
            arch(g, f, z, 21.408, 27.295, 0.831, STAINED, 0.094, tracery=False)
        for y in (18.402, 18.964):
            course(g, f, 30.19, 46.97, y, 0.326, 0.399)
        course(g, f, 30.19, 46.97, nave - 0.162, 0.471, 0.42)
        pediment(g, f, 38.651, nave, 7.534, 2.477, False, 0.47)
    # Semicircular chevet and the short belfry midway along the ridge.
    pts = [
        (0.173 + 7.82 * cos(a), 52.993 + 7.813 * sin(a)) for a in np.linspace(0, pi, 17)
    ]
    g.solid(pts, 5.646, nave, STONE, cap=SLATE)
    for i, (a, b) in enumerate(pairwise(pts)):
        g.tri((*a, nave), (*b, nave), (0.173, 52.993, crest), SLATE)
        if i % 2 == 0:
            g.beam((*a, nave), (0.173, 52.993, crest), 0.125, LEAD, MID)
            g.beam((*a, 7.198), (*a, nave), 0.46, LIME, MID)
            angle = pi * (i + 1) / 16

            def pane(u, y, d=0, angle=angle):
                return (
                    0.173 + (7.847 + d) * cos(angle) - u * sin(angle),
                    52.993 + (7.847 + d) * sin(angle) + u * cos(angle),
                    y,
                )

            arch(g, pane, 0, 22.114, 30.161, 0.932, STAINED, 0.062, tracery=False)
            if 1 < i < 13:
                arch(g, pane, 0, 10.884, 17.441, 0.801, STAINED, 0.062, tracery=False)
        for y in (19.29, nave - 0.263):
            g.beam((*a, y), (*b, y), 0.473, LIME, FAR, 0.354)
    bell = h["bell"][1]
    g.box(-1.214, 16.008, 1.182, 18.421, 41.231, 46.337, SLATE)
    for f in (front(16.008, -1), front(18.421)):
        arch(g, f, 0, 43.693, 45.207, 0.543, SHADOW, 0.061, frame=False)
    lathe(
        g,
        0,
        17.205,
        [
            (46.18, 1.72),
            (46.799, 1.012),
            (47.817, 1.144),
            (48.963, 0.481),
            (bell - 0.54, 0.152),
            (bell, 0.053),
        ],
        LEAD,
        FAR,
        12,
        True,
    )
    dome(g, h)


def forecourt(g, street):
    # Keep a clear path between the side lamps. The existing cycleway
    # and the full pedestrian envelope run outside this line of bollards.
    for x in (-11.986, 11.961):
        z = -5.79
        h = street.height(x, z)
        lantern(g, x, z, h)
        for k in (-1, 1):
            u = x + 0.806 * k
            g.strips(
                [
                    (x, z, h + 3.983),
                    (x + k * 0.356, z, h + 4.602),
                    (u, z, h + 4.79),
                    (u, z, h + 5.109),
                ],
                0.101,
                IRON,
                MID,
            )
            g.post((u, z), 0.211, h + 5.063, h + 5.602, LANTERN, MID, 6)
            lathe(
                g,
                u,
                z,
                [
                    (h + 5.58, 0.312),
                    (h + 5.664, 0.312),
                    (h + 5.805, 0.13),
                    (h + 5.972, 0.031),
                ],
                IRON,
                MID,
                8,
                True,
            )
    for x in (-11.35, -7.72, -4.58, -1.69, 1.69, 4.58, 7.72, 11.35):
        z = -10.677 - 0.023 * x
        h = street.height(x, z)
        lathe(
            g,
            x,
            z,
            [
                (h - 0.123, 0.184),
                (h + 0.073, 0.191),
                (h + 0.561, 0.174),
                (h + 0.598, 0.205),
                (h + 0.658, 0.201),
                (h + 0.685, 0.181),
            ],
            STONE,
            FAR,
            10,
            True,
        )


def church(g, floor):
    h = floor.data["church"]
    facade(g, h)
    body(g, h)
    forecourt(g, floor.street)
