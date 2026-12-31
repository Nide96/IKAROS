"""Public side of the historic range, Place Louis-Armand."""

import itertools
from math import cos, pi, sin, tau

import numpy as np
from paris_cite_letters import inscription
from paris_douze_lyon.carving import (
    BLUE,
    COPPER,
    EDGE,
    GLOW,
    IRON,
    MID,
    NAVY,
    NEAR,
    NIGHT,
    PEARL,
    RIB,
    SLATE,
    SOOT,
    ZINC,
    casing,
    ellipse,
    fan,
    line,
    mould,
)
from paris_douze_lyon.posters import travel_print
from paris_halles_mesh import FAR, GLASS, LIME, SHADE, STONE, WARM
from paris_industrial import lathe, loft, pipe
from paris_statues import block, bulb, frame, head, panel, robed

BAYS = (-69.86, -61.36, -47.87, -39.42, -30.97, -17.35, -8.90)
PIERS = (-54.56, -24.12)
ENTRIES = (-78.54, *BAYS)
WHITE = (0, (228, 226, 209))
BRIGHT = (14, (201, 187, 154))
GLINT = (0, (118, 147, 163))
BRONZE = (44, (93, 78, 59), 221)
CHANNEL = (0, (82, 73, 60))


def swag(g, p, x, d, y, w, droop):
    # Folded garland hanging from two consoles.
    path = []
    for j in range(13):
        t = j / 6 - 1
        path.append(p(x + w * t, d + 0.026 * cos(j), y - droop * (1 - t * t)))
    pipe(g, path, [0.102 - 0.032 * cos(j * pi) for j in range(13)], WARM, NEAR, 5)
    for t in (-1, 1):
        bulb(g, p, (x + w * t, d, y), (0.123, 0.14, 0.208), PEARL, NEAR, 5, 3)


def medal(g, p, d, y, r=1.0):
    # The town arms are suggested by an escutcheon and foliage, not facsimiles.
    g.quad(
        p(-r * 0.34, d, y - r * 0.42),
        p(r * 0.34, d, y - r * 0.42),
        p(r * 0.44, d, y + r * 0.49),
        p(-r * 0.44, d, y + r * 0.49),
        WARM,
        MID,
    )
    g.tri(
        p(-r * 0.34, d, y - r * 0.42),
        p(0, d, y - r * 0.707),
        p(r * 0.34, d, y - r * 0.42),
        WARM,
        MID,
    )
    panel(
        g, p, -r * 0.45, r * 0.45, d + 0.032, y + 0.394 * r, y + 0.582 * r, PEARL, MID
    )
    for s in (-1, 1):
        for j in range(5):
            phi = 0.16 * j
            bulb(
                g,
                p,
                (
                    s * (0.46 + 0.158 * sin(4 * phi)) * r,
                    d + 0.04,
                    y + r * (-0.507 + 1.314 * phi),
                ),
                (0.119 * r, 0.078, 0.152 * r),
                LIME,
                NEAR,
                5,
                3,
            )
    ellipse(g, p, 0, d + 0.066, y, 0.211 * r, 0.274 * r, STONE, MID, 8)


def figure(g, p, sign):
    """Draped allegory above the keystone, set forward of a wheel relief."""
    x = 0.083 * sign
    mould(g, p, 0.339 * sign, 1.93, 23.12, 1.0, 1.0, 0.112, WARM, MID, n=18)
    for i in range(8):
        phi = tau * i / 8
        line(
            g,
            p,
            0.339 * sign,
            23.12,
            0.339 * sign + 0.941 * cos(phi),
            23.12 + 0.941 * sin(phi),
            1.914,
            0.087,
            SHADE,
            MID,
        )
    head(g, p, x, 2.1, 23.65, 0.226, PEARL, STONE, NEAR)
    # Limestone robe in high relief.
    sections = []
    for y, cx, z, r, h in [
        (20.67, -0.31, 1.803, 0.175, 0.213),
        (21.64, -0.172, 2.297, 0.349, 0.27),
        (22.15, 0.079, 2.3, 0.579, 0.361),
        (22.55, 0.09, 2.195, 0.372, 0.266),
        (23.028, 0.137, 2.083, 0.511, 0.241),
        (23.255, 0.151, 2.071, 0.404, 0.239),
        (23.435, 0.095, 2.073, 0.143, 0.119),
    ]:
        sections.append(
            [
                p(
                    cx * sign + r * cos(a),
                    z + h * sin(a) + 0.045 * sin(6 * a + y),
                    y + 0.08 * cos(a),
                )
                for a in np.arange(12) * pi / 6
            ]
        )
    loft(g, sections, LIME, NEAR, cap=True)
    for s in (-1, 1):
        offset = 0.08 if s < 0 else -0.05
        path = [
            p(x + s * 0.381, 2.13, 23.126),
            p(x + s * 0.871, 2.264, 22.941 + offset),
            p(x + s * 1.471, 2.112, 23.17 + offset),
        ]
        pipe(g, path, [0.144, 0.12, 0.088], PEARL, NEAR, 6)
        bulb(
            g,
            p,
            (x + s * 1.471, 2.112, 23.17 + offset),
            (0.126, 0.096, 0.126),
            LIME,
            NEAR,
            5,
            3,
        )
        path = [
            p(s * 0.21, 2.416, 22.19),
            p(s * 0.219 + sign * 0.024, 2.628, 21.916),
            p(s * 0.17 - sign * 0.163, 2.581, 21.49),
            p(s * 0.136 - sign * 0.338, 2.289, 20.916 + (s + 1) * 0.112),
        ]
        pipe(g, path, [0.165, 0.156, 0.121, 0.089], PEARL, NEAR, 6, True)
        corners = [
            p(s * 0.26, 1.94, 22.237),
            p(s * 1.66, 1.851, 23.592),
            p(s * 2.176, 1.858, 23.722),
            p(s * 2.045, 1.878, 23.443),
            p(s * 0.711, 2.131, 22.326),
        ]
        for a, b in zip(corners, corners[1:] + corners[:1]):
            g.tri(a, b, p(0.957 * s, 2.362, 22.912), STONE, MID)


def allegory(g, x, sign):
    p = frame(center=(x, 0, 0))
    block(g, p, -2.548, 2.548, -0.81, 2.997, 29.872, 31.521, STONE)
    block(g, p, -2.637, 2.637, -0.81, 3.126, 31.484, 31.656, WARM)
    block(g, p, -2.723, 2.723, -0.81, 3.179, 31.634, 31.846, PEARL)
    swag(g, p, 0, 3.065, 31.19, 1.338, 0.38)
    bulb(g, p, (0, 3.038, 30.917), (0.229, 0.126, 0.325), PEARL, MID, 6, 4)
    # Central seated figure, raised torch or staff, flanked by attendants.
    sections = []
    for y, cx, d, w, r in [
        (31.76, -0.22, 1.815, 1.299, 0.887),
        (32.437, -0.18, 1.85, 0.961, 0.621),
        (33.09, -0.07, 1.957, 0.864, 0.688),
        (33.505, 0.059, 1.53, 0.614, 0.441),
        (33.911, 0.112, 1.439, 0.691, 0.458),
        (34.127, 0.075, 1.341, 0.746, 0.411),
        (34.406, 0.064, 1.379, 0.219, 0.246),
    ]:
        sections.append(
            [
                p(
                    sign * cx + w * cos(a),
                    d + r * sin(a) + 0.074 * sin(7 * a + 0.7 * y),
                    y + 0.051 * sin(a * 3.0),
                )
                for a in np.arange(18) * tau / 18
            ]
        )
    loft(g, sections, LIME, MID, cap=True)
    head(g, p, 0.056 * sign, 1.42, 34.614, 0.299, PEARL, STONE, MID)
    for dx in (-0.211, 0, 0.211):
        block(g, p, dx - 0.08, dx + 0.08, 1.33, 1.59, 34.929, 35.205, LIME, NEAR)
    for s in (-1, 1):
        # Drapery folds follow the seated pose.
        for j in range(3):
            t = 0.23 * j + 0.21
            pipe(
                g,
                [
                    p(s * t, 2.041, 33.29),
                    p(0.846 * t * s, 2.62 - 0.21 * t, 32.915),
                    p(s * t - 0.106, 2.36, 32.353),
                    p(s * t - 0.19, 2.868, 31.85),
                ],
                [0.014, 0.113, 0.057, 0.091],
                PEARL,
                NEAR,
                5,
            )
        hand = p(sign * s * 1.019, 1.917, 34.526 if s > 0 else 33.25)
        pipe(
            g,
            [
                p(s * sign * 0.561, 1.508, 34.031),
                p(s * sign * 0.876, 1.967, 33.719),
                hand,
            ],
            [0.205, 0.162, 0.116],
            LIME,
            MID,
            7,
        )
        bulb(
            g,
            p,
            (s * sign * 1.019, 1.917, hand[2]),
            (0.134, 0.117, 0.161),
            PEARL,
            MID,
            n=6,
            m=3,
        )
    g.beam(
        p(0.967 * sign, 1.923, 32.887), p(1.087 * sign, 1.923, 35.405), 0.095, WARM, MID
    )
    bulb(g, p, (1.085 * sign, 1.923, 35.381), (0.124, 0.126, 0.227), PEARL, MID)
    # Seated attendant and a wheel stand for transport.
    robed(
        g,
        p(sign * 1.52, 1.72, 31.769),
        2.01,
        -0.29 * sign,
        style="allegory",
        lean=sign,
        reach=NEAR,
    )
    mould(g, p, -1.62 * sign, 2.09, 32.496, 0.71, 0.71, 0.146, STONE, MID, n=18)
    for j in range(8):
        a = j * tau / 8
        line(
            g,
            p,
            -1.62 * sign,
            32.496,
            -1.62 * sign + 0.624 * cos(a),
            32.496 + 0.624 * sin(a),
            2.029,
            0.073,
            WARM,
            MID,
        )
    bulb(g, p, (-1.62 * sign, 2.121, 32.48), (0.169, 0.192, 0.169), PEARL, MID)
    swag(g, p, -1.79 * sign, 2.114, 33.312, 0.382, 0.312)


def pier(g, x, sign):
    p = frame(center=(x, 0, 0))
    block(g, p, -2.281, 2.281, 1.52, 1.947, 11.337, 29.434, LIME)
    for w, d, y, h, m in [
        (2.328, 2.129, 12.314, 0.34, WARM),
        (1.371, 2.118, 16.726, 0.331, STONE),
        (1.413, 2.198, 22.964, 0.258, STONE),
        (2.3, 2.291, 24.019, 0.442, WARM),
        (2.472, 2.42, 24.394, 0.283, PEARL),
        (2.398, 2.337, 28.027, 0.399, WARM),
        (2.63, 2.823, 28.398, 0.366, LIME),
        (2.708, 3.151, 28.717, 0.547, STONE),
        (2.83, 3.293, 29.26, 0.322, PEARL),
        (2.681, 3.207, 29.54, 0.337, LIME),
    ]:
        block(g, p, -w, w, 1.52, d, y, y + h, m)
    panel(g, p, -0.911, 0.911, 1.99, 16.992, 22.943, GLOW, FAR)
    for u in (-0.947, -0.307, 0.307, 0.947):
        panel(g, p, u - 0.056, u + 0.056, 2.053, 17, 22.97, PEARL, MID)
    for h in (18.166, 20.124, 22.178):
        panel(g, p, -0.968, 0.968, 2.055, h, h + 0.085, PEARL, MID)
    ellipse(g, p, 0, 2.022, 26.398, 1.206, 1.206, GLOW)
    mould(g, p, 0, 2.227, 26.398, 1.421, 1.421, 0.263, WARM, FAR, n=24, depth=0.17)
    mould(g, p, 0, 2.287, 26.398, 1.324, 1.324, 0.11, PEARL, MID)
    for h in (-0.35, 0.35):
        panel(g, p, h - 0.057, h + 0.057, 2.114, 25.322, 27.434, PEARL, MID)
    panel(g, p, -1.184, 1.184, 2.12, 26.343, 26.448, PEARL, MID)
    for s in (-1, 1):
        u = s * 1.823
        block(g, p, u - 0.242, u + 0.242, 1.906, 2.298, 24.664, 27.896, STONE, MID)
        for y in (23.222, 24.586, 27.793):
            block(g, p, u - 0.341, u + 0.341, 1.929, 2.452, y, y + 0.243, PEARL, MID)
        for k in range(6):
            bulb(
                g,
                p,
                (u + 0.096 * cos(k * 2), 2.194, 21.161 + 0.386 * k),
                (0.142 + 0.019 * k, 0.171 + 0.01 * k, 0.27),
                STONE,
                NEAR,
                n=6,
                m=3,
            )
    swag(g, p, 0, 2.046, 23.796, 1.532, 0.503)
    allegory(g, x, sign)


def arched_bay(g, x, central):
    p = frame(center=(x, 0, 0))
    # The large round-headed windows of the Train Bleu.
    fan(g, p, 0, 1.688, 19.768, 3.143, 3.143, 16.402, GLOW, n=23)
    for d, r, w, depth, m, reach in [
        (1.736, 3.18, 0.124, 0.043, NIGHT, FAR),
        (1.811, 3.29, 0.129, 0.072, WARM, FAR),
        (1.948, 3.57, 0.289, 0.132, STONE, FAR),
        (2.035, 3.676, 0.128, 0.086, PEARL, FAR),
        (1.722, 3.967, 0.317, -0.206, LIME, FAR),
    ]:
        casing(g, p, 0, d, 19.768, r, r, 16.378, w, m, reach, depth, n=23)
    for i in range(19):
        t = pi * (i + 0.5) / 19
        ellipse(
            g,
            p,
            3.427 * cos(t),
            1.942,
            19.768 + 3.427 * sin(t),
            0.086,
            0.092,
            WARM,
            NEAR,
            n=6,
        )
    for i in range(13):
        t = pi * i / 12
        line(
            g,
            p,
            3.687 * cos(t),
            19.768 + 3.687 * sin(t),
            3.941 * cos(t),
            19.768 + 3.941 * sin(t),
            1.984,
            0.027,
            WARM,
            NEAR,
        )
    # Transoms and fanlight.
    casing(g, p, 0, 1.755, 19.72, 1.976, 1.968, 16.33, 0.115, PEARL, FAR, n=19)
    for i in range(7):
        a = pi * (i + 0.5) / 7
        line(
            g,
            p,
            1.975 * cos(a),
            19.736 + 1.971 * sin(a),
            3.072 * cos(a),
            19.745 + 3.071 * sin(a),
            1.743,
            0.048,
            IRON,
            MID,
        )
    for u in (-2.573, -0.732, 0.732, 2.573):
        panel(
            g,
            p,
            u - 0.039,
            u + 0.039,
            1.712,
            16.538,
            20.854 if abs(u) < 1 else 19.816,
            IRON,
            MID,
        )
    for h in (17.744, 19.691):
        panel(g, p, -3.068, 3.068, 1.746, h, h + 0.112, PEARL, MID)
    ellipse(g, p, 0, 1.774, 20.616, 0.921, 0.483, COPPER, MID, n=18)
    mould(g, p, 0, 1.798, 20.616, 0.857, 0.424, 0.04, PEARL, NEAR, n=18)
    if central:
        # Projecting individually striped blinds in the central three openings.
        y = 17.591 + (BAYS.index(x) - 2) * 0.452
        for j in range(35):
            a = (j - 17.5) * 0.167
            b = a + 0.167
            m = WHITE if j % 2 == 0 else BLUE
            g.quad(
                p(a, 1.821, 19.667),
                p(b, 1.821, 19.667),
                p(b, 2.898, y),
                p(a, 2.898, y),
                m,
                FAR,
            )
            panel(g, p, a, b, 2.898, y - 0.163, y, m, MID)
        for s in (-1, 1):
            g.beam(
                p(2.871 * s, 1.811, y - 0.31), p(2.871 * s, 2.924, y), 0.049, IRON, MID
            )
    # Ground floor has a different rhythm and set of materials than the arcade.
    if x not in OPENINGS:
        panel(g, p, -3.17, 3.17, 1.748, 11.72, 15.863, NIGHT, FAR)
        panel(g, p, -3.09, 3.09, 1.803, 11.818, 15.76, GLOW, FAR)
        for j in range(7):
            u = (j - 3) * 1.025
            block(g, p, u - 0.052, u + 0.052, 1.787, 1.921, 11.759, 15.81, EDGE, MID)
            if abs(j - 3) not in (0, 3):
                panel(g, p, u - 0.44, u + 0.44, 1.827, 12.258, 14.427, GLASS, MID)
        for h in (12.07, 12.77, 14.756, 15.686):
            panel(g, p, -3.152, 3.152, 1.881, h, h + 0.097, EDGE, MID)
        panel(g, p, -3.06, 3.06, 1.852, 14.917, 15.59, NAVY, FAR)
        name = {
            -61.36: "BILLETS",
            -47.87: "INFORMATION",
            -30.97: "SERVICES",
            -17.35: "LE TRAIN BLEU",
        }[x]
        inscription(g, p, name, 15.056, 1.913, 0.094, WHITE, NEAR)
    for i in (-1, 1):
        block(
            g,
            p,
            i * 3.512 - 0.353,
            i * 3.512 + 0.353,
            1.417,
            1.917,
            11.422,
            16.361,
            STONE,
        )
        block(
            g,
            p,
            i * 3.512 - 0.423,
            i * 3.512 + 0.423,
            1.517,
            2.003,
            11.454,
            12.588,
            SHADE,
            MID,
        )
    # Upper office lights in triplets.
    for j in (-1, 0, 1):
        u = 2.073 * j
        panel(g, p, u - 0.872, u + 0.872, 1.711, 24.609, 28.023, SHADE, FAR)
        panel(
            g, p, u - 0.77, u + 0.77, 1.739, 24.697, 27.863, GLOW if j else GLASS, FAR
        )
        panel(g, p, u - 0.054, u + 0.054, 1.78, 24.692, 27.878, WHITE, MID)
        panel(g, p, u - 0.771, u + 0.771, 1.787, 26.927, 27.041, WHITE, MID)
        for s in (-1, 1):
            panel(
                g,
                p,
                u + s * 0.818 - 0.068,
                u + s * 0.818 + 0.068,
                1.814,
                24.612,
                27.957,
                PEARL,
                MID,
            )
        block(g, p, u - 0.917, u + 0.917, 1.508, 1.915, 27.887, 28.042, STONE, MID)
        block(g, p, u - 0.917, u + 0.917, 1.508, 1.913, 24.571, 24.789, PEARL, MID)
    # Distinct dormer above each large arch.
    block(g, p, -1.662, 1.662, -0.56, 1.261, 29.46, 32.81, ZINC)
    panel(g, p, -1.421, 1.421, 1.302, 29.703, 32.368, GLASS, FAR)
    for u in (-1.416, -0.469, 0.469, 1.416):
        panel(g, p, u - 0.061, u + 0.061, 1.371, 29.687, 32.395, PEARL, MID)
    panel(g, p, -1.454, 1.454, 1.385, 31.539, 31.674, PEARL, FAR)
    fan(g, p, 0, 1.431, 32.61, 1.986, 0.819, 32.368, RIB, n=12)
    mould(g, p, 0, 1.717, 32.61, 2.024, 0.897, 0.185, EDGE, FAR, pi, 15, 0.194)
    block(g, p, -2.046, 2.046, -0.332, 1.771, 32.206, 32.477, IRON)
    for t in np.arange(-1.8, 1.85, 0.386):
        panel(g, p, t - 0.077, t + 0.077, 1.792, 32.093, 32.254, RIB, NEAR)


OPENINGS = (-69.86, -39.42, -8.90)


def stonework(g):
    B = g.box
    lo = -83.139
    # Infill each wall segment between portals. Leave the underside physically clear.
    for u in OPENINGS:
        B(lo, -14.42, u - 2.946, 1.591, 10.19, 16.068, LIME)
        lo = u + 2.946
    B(lo, -14.42, 4.145, 1.591, 10.19, 16.068, LIME)
    B(-83.139, -14.42, 4.145, 1.591, 16.068, 29.744, LIME, bottom=True)
    for h, t, d, m in [
        (23.981, 0.17, 1.82, WARM),
        (24.13, 0.185, 1.935, STONE),
        (24.283, 0.166, 2.079, PEARL),
        (24.447, 0.146, 1.878, STONE),
        (28.057, 0.115, 1.934, STONE),
        (28.166, 0.35, 2.049, WARM),
        (28.502, 0.194, 2.221, STONE),
        (28.687, 0.229, 2.437, LIME),
        (28.915, 0.348, 2.728, WARM),
        (29.251, 0.259, 2.841, PEARL),
        (29.508, 0.293, 2.71, STONE),
    ]:
        B(-83.249, 1.332, -4.13, d, h, h + t, m, bottom=True)
    for j in np.arange(-73.34, -5.43, 0.57):
        B(j - 0.063, 1.601, j + 0.063, 2.39, 28.594, 28.842, PEARL, NEAR)
    for x in np.linspace(-73.64, -4.86, 21):
        B(x - 0.224, 1.662, x + 0.224, 2.758, 29.738, 30.493, LIME, MID)
        B(x - 0.286, 1.654, x + 0.286, 2.814, 30.49, 30.597, PEARL, MID)
    for x in np.arange(-73.614, -4.641, 0.284):
        panel(g, frame(), x - 0.048, x + 0.048, 2.557, 29.771, 30.331, STONE, NEAR)
    B(-73.855, 2.219, -4.178, 2.834, 30.242, 30.43, PEARL, MID)
    for x in BAYS:
        arched_bay(g, x, x in BAYS[2:5])
    for i, x in enumerate(PIERS):
        pier(g, x, 1 if i else -1)
    for i, x in enumerate([-65.61, -43.645, -35.195, -13.125]):
        p = frame(center=(x, 0, 0))
        figure(g, p, (-1) ** i)
        medal(g, p, 1.684, 26.357, 1.58)
    # Terminal pavilion on the rue de Chalon side.
    x = -78.63
    p = frame(center=(x, 0, 0))
    block(g, p, -4.447, 4.432, 1.477, 2.24, 10.46, 29.883, LIME)
    for y, h, d, w, m in [
        (11.39, 1.244, 2.423, 4.444, WARM),
        (16.21, 0.35, 2.579, 4.417, LIME),
        (23.896, 0.631, 2.417, 4.426, STONE),
        (24.378, 0.304, 2.566, 4.432, LIME),
        (28.757, 0.413, 2.691, 4.483, WARM),
        (29.13, 0.593, 2.899, 4.563, PEARL),
    ]:
        block(g, p, -w, w, 2.201, d, y, y + h, m)
    for y, h, w, n in [
        (11.81, 3.98, 3.22, 5),
        (16.713, 6.263, 1.412, 3),
        (24.671, 3.747, 2.614, 5),
    ]:
        panel(g, p, -w - 0.13, w + 0.13, 2.298, y, y + h, WARM, FAR)
        panel(g, p, -w, w, 2.31, y + 0.092, y + h - 0.092, GLOW, FAR)
        for t in np.linspace(-w, w, n + 1):
            panel(
                g, p, t - 0.064, t + 0.064, 2.368, y + 0.078, y + h - 0.081, PEARL, MID
            )
        for t in np.linspace(y + 0.114, y + h - 0.114, 5):
            panel(g, p, -w, w, 2.392, t - 0.047, t + 0.047, PEARL, MID)
    for s in (-1, 1):
        block(
            g, p, s * 3.55 - 0.224, s * 3.55 + 0.224, 2.153, 2.531, 16.31, 28.73, PEARL
        )
        for j in range(7):
            bulb(
                g,
                p,
                (s * 2.731, 2.446, 21.103 + 0.41 * j),
                (0.189, 0.211, 0.344),
                STONE,
                NEAR,
                n=6,
                m=3,
            )
    swag(g, p, 0, 2.475, 23.911, 2.621, 0.655)
    fan(g, p, 0, 2.764, 29.671, 4.457, 2.149, 29.534, STONE)
    mould(g, p, 0, 2.927, 29.671, 4.526, 2.233, 0.27, LIME, FAR, pi, 24, 0.133)
    block(g, p, -1.62, 1.62, 0.814, 1.955, 30.859, 31.5, STONE, MID)
    for s in (-1, 1):
        robed(
            g,
            p(s * 1.268, 1.474, 31.32),
            3.439,
            s * 0.79,
            style="allegory",
            lean=-s,
            reach=NEAR,
        )
    medal(g, p, 2.211, 32.959, 1.83)
    ellipse(g, p, 0, 2.108, 32.768, 1.269, 1.32, LIME, MID, n=14)
    mould(g, p, 0, 2.405, 32.768, 1.309, 1.434, 0.17, PEARL, MID, n=14, depth=0.224)
    block(g, p, -0.937, 0.937, 1.371, 1.981, 31.094, 33.628, WARM, MID)
    # Blank return linking the rue de Chalon wing to the main facade.
    for y in (16.498, 24.629):
        g.box(-83.269, -13.043, -82.99, 2.194, y, y + 0.207, STONE)


def roof(g):
    B = g.box
    path = [
        (-14.538, 29.74),
        (-11.11, 39.589),
        (-6.59, 40.873),
        (-1.542, 39.146),
        (1.803, 29.74),
    ]
    for left, right in [(-83.274, -74.172), (-74.172, 4.291)]:
        for i, ((v, h), (w, z)) in enumerate(itertools.pairwise(path)):
            g.quad(
                (left, v, h),
                (right, v, h),
                (right, w, z),
                (left, w, z),
                SLATE if i in (0, 3) else ZINC,
            )
    for side in (-83.274, 4.291):
        for (v, h), (w, z) in itertools.pairwise(path):
            g.tri((side, -6.27, 29.445), (side, v, h), (side, w, z), SLATE)
    for v, h in path[1:-1]:
        B(-83.43, v - 0.127, 4.356, v + 0.127, h - 0.15, h + 0.21, EDGE)
    for t in np.arange(-83.113, 4.176, 1.047):
        g.strips([(t, v, h + 0.035) for v, h in path[1:-1]], 0.062, EDGE, MID, 0.052)
    for t in np.arange(-83.059, 4.046, 4.31):
        g.strips(
            [(t, v - 0.029, h + 0.024) for v, h in path[:2]], 0.075, RIB, MID, 0.068
        )
        if t < -4.27:
            g.strips(
                [(t, v + 0.036, h + 0.12) for v, h in path[-2:]], 0.078, RIB, MID, 0.07
            )
    for v, h in ((-1.583, 39.21), (-11.14, 39.662)):
        for t in np.arange(-83.182, -4.34, 2.845):
            g.beam((t, v, h), (t, v, h + 0.69), 0.04, IRON, NEAR)
        for b in (0.304, 0.671):
            g.beam((-83.187, v, h + b), (-4.34, v, h + b), 0.046, IRON, NEAR)
    # Small individual dormers recessed into the slope.
    for x in np.linspace(-72.478, -6.465, 17):
        p = frame(center=(x, 0, 0))
        block(g, p, -0.658, 0.658, -1.089, 0.332, 33.994, 35.81, SLATE)
        fan(g, p, 0, 0.37, 35.07, 0.573, 0.739, 34.019, GLASS, n=11)
        casing(
            g, p, 0, 0.523, 35.07, 0.751, 0.923, 34.013, 0.167, EDGE, FAR, 0.157, n=11
        )
        panel(g, p, -0.056, 0.056, 0.442, 34.103, 35.65, WHITE, MID)
        block(g, p, -0.774, 0.774, -0.385, 0.631, 33.889, 34.078, RIB, MID)
        block(g, p, -0.097, 0.097, -0.585, 0.473, 35.914, 36.153, EDGE, MID)
    # Northern hip, rear ventilation stacks and parallel roof lights.
    shell = []
    for y, dx, dz, z in [
        (29.707, 4.614, 8.371, -5.93),
        (40.883, 3.653, 4.638, -5.89),
        (42.509, 3.024, 4.184, -5.89),
        (44.21, 0.059, 0.116, -5.89),
    ]:
        shell.append(
            [
                (-78.684 + s * dx, z + t * dz, y)
                for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1))
            ]
        )
    loft(g, shell, SLATE, FAR, cap=True)
    for j in range(4):
        g.strips([s[j] for s in shell], 0.113, EDGE, FAR)
    B(-82.425, -10.761, -74.929, -1.107, 40.666, 40.942, RIB)
    for x in (-81.65, -79.977, -78.69, -77.423, -75.764):
        g.beam(
            (x, 2.44, 29.873),
            (-78.684 + (x + 78.684) * 0.787, -1.209, 40.753),
            0.082,
            RIB,
            MID,
        )
    # Oeil-de-boeuf on the end pavilion.
    for s in (-1, 1):
        x = -78.694 + s * 1.887
        p = frame(center=(x, 0, 0))
        ellipse(g, p, 0, 0.225, 36.788, 0.484, 0.544, GLASS, FAR, n=16)
        mould(g, p, 0, 0.378, 36.788, 0.737, 0.819, 0.319, EDGE, MID, n=18, depth=0.224)
        panel(g, p, -0.047, 0.047, 0.31, 36.314, 37.28, WHITE, MID)
    for x in (-65.54, -54.702, -24.12, -13.11):
        B(x - 0.624, -10.281, x + 0.624, -9.379, 39.652, 41.413, WARM)
        B(x - 0.745, -10.382, x + 0.745, -9.222, 41.359, 41.631, STONE)
        for j in (-1, 1):
            g.post((x + j * 0.267, -9.696), 0.172, 41.617, 42.063, RIB, MID, n=7)
    for x in (-48.276, -39.552, -30.828):
        g.quad(
            (x - 2.896, -8.112, 40.563),
            (x + 2.896, -8.112, 40.563),
            (x + 2.896, -6.664, 40.989),
            (x - 2.896, -6.664, 40.989),
            GLASS,
        )
        for j in np.linspace(x - 2.906, x + 2.906, 9):
            g.beam((j, -8.125, 40.597), (j, -6.616, 41.031), 0.067, RIB, MID)


def corridor(g, x):
    B = g.box

    # A shallow accessible ramp follows the different game heights of the square and track apron.
    def level(v):
        return 12.34 - (v + 11.7) * 0.506 / 13.7 if v > -11.7 else 12.34

    def paving(l, r, start, end, offset, m, reach=FAR):
        g.quad(
            (x + l, start, level(start) + offset),
            (x + l, end, level(end) + offset),
            (x + r, end, level(end) + offset),
            (x + r, start, level(start) + offset),
            m,
            reach,
        )

    for start, end in ((-15.42, -11.7), (-11.7, 2.0)):
        paving(-2.968, 2.968, start, end, 0, (36, (178, 168, 152)))
        for j in np.arange(-2, 2.1, 1):
            paving(j - 0.019, j + 0.019, start, end, 0.012, (0, (116, 108, 97)), NEAR)
        for k in (-1, 1):
            paving(2.352 * k, 2.668 * k, start, end, 0.018, (0, (88, 89, 85)), MID)
            for j in range(3):
                paving(
                    0.061 * k * (j + 1),
                    0.061 * k * (j + 1) + 0.031,
                    start,
                    end,
                    0.014,
                    BRONZE,
                    MID,
                )
    for t in range(-13, 2):
        paving(-2.9, 2.9, t - 0.019, t + 0.019, 0.009, (0, (129, 124, 111)), NEAR)
    g.quad(
        (x - 2.962, 2, 11.834),
        (x + 2.962, 2, 11.834),
        (x + 2.962, 2.79, 11.648),
        (x - 2.962, 2.79, 11.648),
        WARM,
    )
    # A continuous ceiling is shared with the upper storey; ribs and decorative lamps below.
    for t in np.linspace(-13.68, 1.043, 7):
        B(
            x - 2.946,
            t - 0.106,
            x + 2.946,
            t + 0.106,
            15.891,
            16.086,
            STONE,
            MID,
            bottom=True,
        )
        for k in (-1, 1):
            u = x + 2.885 * k
            B(u - 0.117, t - 0.18, u + 0.117, t + 0.18, 11.77, 15.957, WARM, MID)
            B(u - 0.16, t - 0.227, u + 0.16, t + 0.227, 15.59, 15.94, PEARL, MID)
            u = x + 1.876 * k
            B(
                u - 0.136,
                t - 0.155,
                u + 0.136,
                t + 0.155,
                15.794,
                15.929,
                IRON,
                MID,
                bottom=True,
            )
            B(
                u - 0.079,
                t - 0.113,
                u + 0.079,
                t + 0.113,
                15.736,
                15.808,
                BRIGHT,
                MID,
                bottom=True,
            )
    for k in (-1, 1):
        p = frame(-k * pi * 0.5, (x - 2.943 * k, 0, 0))
        for i, t in enumerate(np.linspace(-12.447, -0.17, 6)):
            a = -k * t
            panel(g, p, a - 0.861, a + 0.861, 0.037, 12.665, 15.351, WARM, MID)
            panel(g, p, a - 0.768, a + 0.768, 0.076, 12.799, 15.21, GLOW, MID)
            for j in (-1, 0, 1):
                panel(
                    g,
                    p,
                    a + 0.436 * j - 0.027,
                    a + 0.436 * j + 0.027,
                    0.124,
                    12.85,
                    15.15,
                    IRON,
                    NEAR,
                )
            panel(g, p, a - 0.78, a + 0.78, 0.147, 14.379, 14.441, IRON, NEAR)
            if i in (1, 4):
                travel_print(g, p, a, (OPENINGS.index(x) + k + i // 4) % 3)
    for sign, depth, name in [(1, 1.976, "HALL 1"), (-1, -14.654, "SORTIE")]:
        p = frame(0 if sign == 1 else pi, (x, depth, 0))
        block(g, p, -3.142, 3.142, -0.164, 0.036, 15.451, 16.047, NAVY)
        lit = (14, (152, 144, 128))
        inscription(g, p, name, 15.563, 0.093, 0.09, lit, MID)
        reverse = frame(pi if sign == 1 else 0, (x, depth, 0))
        destination = "PARVIS" if sign == 1 else "VOIES"
        inscription(g, reverse, destination, 15.578, 0.216, 0.083, lit, NEAR)
        for k in (-1, 1):
            block(
                g,
                p,
                2.898 * k - 0.142,
                2.898 * k + 0.142,
                -0.477,
                0.084,
                11.644,
                15.492,
                IRON,
            )
            panel(
                g,
                p,
                2.897 * k - 0.065,
                2.897 * k + 0.065,
                0.101,
                12.601,
                14.878,
                COPPER,
                NEAR,
            )
            line(g, p, 1.91 * k, 15.742, 2.228 * k, 15.742, 0.074, 0.042, WHITE, NEAR)
            g.tri(
                p(2.194 * k, 0.074, 15.646),
                p(2.194 * k, 0.074, 15.838),
                p(2.36 * k, 0.074, 15.742),
                WHITE,
                NEAR,
            )


def awning(g):
    B = g.box

    # Cantilevered metal and glass canopy. Actual shelter, with separate top and fascia.
    def h(v):
        return 16.364 + 0.051 * (v - 2.0)

    for j in range(10):
        left, right = -83.13 + 8.589 * j, -83.13 + 8.589 * (j + 1)
        for v, w in [(1.48, 4.52), (4.52, 7.348)]:
            # Fine framing is angular. Use glazing on the panes only.
            g.quad(
                (left, v, h(v)),
                (left, w, h(w)),
                (right, w, h(w)),
                (right, v, h(v)),
                (24, (127, 153, 163), 241),
                MID,
            )
        for sign in (-1, 1):
            t = left + 0.49 if sign < 0 else right - 0.55
            g.beam((t, 1.512, 16.203), (t, 7.349, 16.513), 0.108, IRON, FAR, 0.157)
            if min(abs(t - x) for x in OPENINGS) < 3.26:
                continue
            g.beam((t, 1.672, 15.434), (t, 5.631, 16.395), 0.111, IRON, MID)
            for u in (2.12, 2.77, 3.43, 4.09, 4.74):
                g.beam(
                    (t, u, 15.43 + 0.242 * (u - 1.6)),
                    (t, u, 16.2 + 0.051 * (u - 1.56)),
                    0.057,
                    IRON,
                    NEAR,
                )
        for t in np.linspace(left, right, 9, endpoint=False):
            g.beam((t, 1.52, h(1.52)), (t, 7.348, h(7.348)), 0.057, IRON, MID, 0.084)
        # Recessed strips, warm and not a bright line across the entire front.
        c = (left + right) / 2
        B(c - 1.66, 6.58, c + 1.66, 6.873, 16.207, 16.49, SOOT, MID, bottom=True)
        B(c - 1.496, 6.624, c + 1.496, 6.814, 16.087, 16.218, BRIGHT, MID, bottom=True)
        for side in (-1, 1):
            t = c + side * 2.347
            g.post((t, 3.737), 0.037, 16.066, 16.446, IRON, MID, n=6)
            g.post((t, 3.737), 0.264, 16.011, 16.139, IRON, MID, n=9)
            bulb(
                g,
                frame(),
                (t, 3.737, 15.978),
                (0.186, 0.186, 0.155),
                (14, (187, 146, 94)),
                MID,
                n=8,
                m=4,
            )
    for t in (2.246, 3.165, 4.532, 5.947):
        B(-83.165, t - 0.051, 2.866, t + 0.051, h(t) - 0.106, h(t) + 0.041, IRON, MID)
    B(-83.143, 7.174, 2.848, 7.424, 16.239, 16.668, SOOT, bottom=True)
    B(-83.219, 7.139, 2.943, 7.481, 16.618, 16.751, RIB)
    B(-83.149, 7.421, 2.922, 7.478, 16.289, 16.341, BRONZE, MID)
    for u in (-65.63, -13.125):
        p = frame(center=(u, 0, 0))
        B(u - 5.007, 7.233, u + 5.008, 7.43, 16.773, 16.891, IRON)
        for t in (-4.414, -1.47, 1.47, 4.414):
            B(u + t - 0.054, 7.24, u + t + 0.054, 7.391, 16.65, 17.78, SOOT, MID)
        gilded = (0, (244, 224, 172), 230)
        inscription(g, p, "GARE DE LYON", 16.952, 7.487, 0.161, gilded, MID)
        # Three thin rear braces hold the lettering against wind.
        for t in (-3.82, 0, 3.82):
            g.beam((u + t, 7.22, 17.456), (u + t, 6.269, 16.533), 0.071, IRON, MID)


def forecourt(g):
    # The Louis-Armand forecourt itself retains the surveyed ground and game collisions.
    # Low street furnishings flank the three unobstructed approaches.
    B = g.box
    for x in (-79.112, -54.561, -24.12, -2.14):
        v = 12.31
        lathe(
            g,
            x,
            v,
            [
                (11.27, 0.206),
                (12.189, 0.206),
                (12.267, 0.241),
                (12.509, 0.129),
                (16.883, 0.078),
                (17.104, 0.126),
                (17.287, 0.073),
                (17.581, 0.036),
            ],
            IRON,
            MID,
            n=8,
            cap=True,
        )
        for s in (-1, 1):
            chain = [
                (x, v, 16.604),
                (x + s * 0.246, v, 16.894),
                (x + s * 0.638, v, 16.938),
                (x + s * 0.83, v, 16.725),
                (x + s * 0.83, v, 16.602),
            ]
            g.strips(chain, 0.054, IRON, MID)
            g.beam((x, v, 16.25), (x + s * 0.459, v, 16.927), 0.043, IRON, NEAR)
            t = x + s * 0.833
            lathe(
                g,
                t,
                v,
                [(16.252, 0.233), (16.438, 0.177), (16.571, 0.092)],
                IRON,
                MID,
                n=9,
            )
            bulb(
                g, frame(), (t, v, 16.254), (0.147, 0.154, 0.134), BRIGHT, MID, n=7, m=3
            )
    # Arrival signs and pavement seats are placed out of the way of the three corridors.
    for x in (-60.718, -44.12, -20.56):
        B(x - 0.538, 8.936, x + 0.538, 9.247, 11.488, 14.289, SOOT, MID)
        B(x - 0.611, 8.851, x + 0.611, 9.329, 11.538, 11.966, IRON, MID)
        p = frame(center=(x, 0, 0))
        panel(g, p, -0.452, 0.452, 9.268, 12.241, 14.179, NAVY, MID)
        inscription(g, p, "PARIS", 13.894, 9.304, 0.03, WHITE, NEAR)
        for j in range(6):
            y = 13.632 - 0.202 * j
            panel(g, p, -0.38, -0.228, 9.284, y, y + 0.061, COPPER, NEAR)
            panel(
                g, p, -0.172, 0.308 - 0.056 * (j % 3), 9.284, y, y + 0.059, WHITE, NEAR
            )
    for x in (-75.456, -49.212, -29.89, -15.27):
        for s in (-1, 1):
            u = x + 0.806 * s
            B(u - 0.047, 10.05, u + 0.047, 10.583, 11.456, 12.207, IRON, NEAR)
        for j in range(5):
            B(
                x - 1.083,
                10.076 + 0.097 * j,
                x + 1.083,
                10.153 + 0.097 * j,
                12.194,
                12.245,
                (0, (128, 87, 53)),
                NEAR,
            )
        for side in (-1, 1):
            u = x + 1.689 * side
            B(u - 0.349, 9.973, u + 0.349, 10.663, 11.53, 12.314, IRON, MID)
            B(u - 0.381, 9.941, u + 0.381, 10.695, 12.289, 12.426, RIB, MID)
            for j in range(5):
                a = tau * j / 5
                t = u + 0.154 * cos(a)
                w = 10.318 + 0.164 * sin(a)
                bulb(
                    g,
                    frame(),
                    (t, w, 12.48 + 0.034 * j),
                    (0.208, 0.175, 0.273),
                    (0, (66 + 9 * j, 96 + 9 * j, 52)),
                    NEAR,
                    n=5,
                    m=3,
                )
    for x in (-34.0, -32.72, -58.72, -56.94, -4.76, -3.31):
        g.post((x, 9.791), 0.071, 11.46, 12.568, SOOT, MID, n=7)
        g.post((x, 9.791), 0.081, 12.49, 12.559, PEARL, NEAR, n=7)
        bulb(g, frame(), (x, 9.791, 12.572), (0.099, 0.099, 0.098), IRON, MID, n=7, m=3)


def station(g):
    from paris_douze_lyon.gallery import restaurant

    stonework(g)
    roof(g)
    awning(g)
    forecourt(g)
    for x in OPENINGS:
        corridor(g, x)
    restaurant(g, BAYS, OPENINGS)
