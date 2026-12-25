"""Small sculptural volumes in the four local survey frames.

These are original, stylised carvings. The recovered heights constrain
silhouettes, never individual folds, faces or the poses of the figures.
"""

from math import cos, sin, pi, tau

import numpy as np
from paris_halles_mesh import CLOSE, FAR, MID, TRIM, LIME, STONE, IVORY, SHADE, circle
from paris_industrial import loft, pipe

GILT = (44, (186, 125, 43), 221)
AUREATE = (44, (224, 166, 68), 221)
PATINA = (44, (82, 116, 103))
MARBLE = (0, (220, 209, 187))
MANTLE = (0, (193, 179, 155))


def frame(angle=0, center=(0, 0, 0), scale=(1, 1, 1)):
    """Horizontal, outward, up in a facade/tangent frame."""
    c, s = cos(angle), sin(angle)
    x, z, y = center

    def p(i, j, h):
        u, v = i * scale[0], j * scale[1]
        return x + c * u - s * v, z + s * u + c * v, y + h * scale[2]

    return p


def block(g, p, l, r, back, front, bottom, top, mat, reach=FAR, cap=None):
    outer = [p(u, v, 0)[:2] for u, v in [(l, back), (r, back), (r, front), (l, front)]]
    g.solid(outer, p(0, 0, bottom)[2], p(0, 0, top)[2], mat, reach, cap)


def panel(g, p, a, b, depth, low, high, mat, reach=MID):
    g.quad(
        p(b, depth, high),
        p(a, depth, high),
        p(a, depth, low),
        p(b, depth, low),
        mat,
        reach,
    )


def bulb(g, p, center, radii, mat, reach=CLOSE, n=7, m=4):
    x, z, y = center
    a, b, c = radii
    rings = []
    for angle in np.linspace(-pi / 2, pi / 2, m + 1):
        rings.append(
            [
                p(x + a * i, z + b * j, y + c * sin(angle))
                for i, j in circle((0, 0), cos(angle), n)
            ]
        )
    loft(g, rings, mat, reach)


def head(g, p, x, z, y, w, mat, hair, reach=CLOSE):
    bulb(g, p, (x, z, y), (0.83 * w, 0.83 * w, 1.26 * w), mat, reach, 8, 5)
    bulb(
        g,
        p,
        (x, z - 0.26 * w, y + 0.46 * w),
        (0.99 * w, 0.98 * w, 1.04 * w),
        hair,
        reach,
    )
    # Brow, eye sockets, ridge of the nose and swept locks.
    inset = (0, (98, 62, 20)) if mat == AUREATE else (0, (130, 111, 86))
    for sign in (-1, 1):
        bulb(
            g,
            p,
            (x + sign * 0.318 * w, z + 0.72 * w, y + 0.027 * w),
            (0.162 * w, 0.055 * w, 0.071 * w),
            inset,
            TRIM,
            5,
            3,
        )
        bulb(
            g,
            p,
            (x + sign * 0.309 * w, z + 0.69 * w, y + 0.171 * w),
            (0.238 * w, 0.081 * w, 0.066 * w),
            mat,
            TRIM,
            5,
            3,
        )
    bulb(
        g,
        p,
        (x, z + 0.698 * w, y - 0.495 * w),
        (0.232 * w, 0.055 * w, 0.041 * w),
        inset,
        TRIM,
        5,
        3,
    )
    g.tri(
        p(x - 0.20 * w, z + 0.73 * w, y - 0.31 * w),
        p(x, z + 1.12 * w, y - 0.28 * w),
        p(x, z + 0.79 * w, y + 0.46 * w),
        mat,
        TRIM,
    )
    g.tri(
        p(x + 0.20 * w, z + 0.73 * w, y - 0.31 * w),
        p(x, z + 1.12 * w, y - 0.28 * w),
        p(x, z + 0.79 * w, y + 0.46 * w),
        mat,
        TRIM,
    )
    for sign in (-1, 1):
        bulb(
            g,
            p,
            (x + 0.78 * w * sign, z - 0.29 * w, y),
            (0.25 * w, 0.67 * w, 0.89 * w),
            hair,
            TRIM,
            5,
            3,
        )


def plumage(g, p, side, mat, highlight, reach=MID):
    """Folded feather fan. The trailing edge is scalloped in profile."""

    def edge(t, v):
        x = 0.078 + 0.238 * t + (0.068 - 0.08 * t) * v
        h = 0.775 - 0.12 * t + 0.052 * sin(t * pi) - v * (0.34 + 0.084 * t)
        return p(side * x, -0.045 - 0.024 * t - 0.052 * v + 0.034 * sin(v * pi), h)

    for j in range(10):
        l, r = j / 10, (j + 1) / 10
        a, b = edge(l, 0), edge(r, 0)
        c, d = edge(l, 0.83), edge(r, 0.83)
        end = edge((l + r) * 0.5, 1.03 - 0.09 * sin(j * 0.8))
        g.quad(a, b, d, c, mat, reach)
        g.tri(c, d, end, highlight, reach)
        g.beam(a, c, 0.013, highlight, CLOSE)
    for j in range(5):
        a, b = edge(0.18 * j, 0), edge(0.18 * j + 0.26, 0.25)
        g.beam(a, b, 0.032, mat, CLOSE)


def robed(g, origin, height, angle=0, style="saint", lean=1, depth=1, reach=MID, *, gilded=False, bronze=False):
    """One unit tall. Recessed reliefs have a compressed front-to-back axis."""
    p = frame(angle, origin, (height, height * depth, height))
    victory = style == "victory"
    principal = style in ("victory", "pilgrim", "pascal")
    robe = GILT if victory else MANTLE if style in ("pilgrim", "pascal") else MARBLE
    skin = AUREATE if victory else IVORY
    accent = AUREATE if victory else LIME
    if gilded:
        robe, skin, accent = GILT, AUREATE, AUREATE
    elif bronze:
        robe, skin, accent = PATINA, PATINA, PATINA

    def rod(path, width, color=skin, lod=reach):
        pipe(g, [p(*a) for a in path], height * np.asarray(width), color, lod, 6)

    count = 20 if principal else 12
    rings = []
    # Uneven hem and twisted, pleated skirt, cinched waist and shoulders.
    for h, x, z, a, b in [
        (0.064, 0, -0.015, 0.15, 0.099),
        (0.18, 0.005, 0, 0.136, 0.092),
        (0.41, 0.026, 0, 0.106, 0.08),
        (0.52, 0.011, 0.008, 0.12, 0.099),
        (0.617, -0.013, 0.003, 0.073, 0.061),
        (0.722, -0.019, 0.011, 0.114, 0.079),
        (0.779, -0.015, 0, 0.132, 0.063),
        (0.822, 0, 0, 0.052, 0.044),
    ]:
        ring = []
        for t in np.arange(count) * tau / count:
            r = 1 + (0.098 if h < 0.62 else 0.046) * sin(count * 0.5 * t + 1.8 * h)
            slit = (
                0.15 * max(0, sin(t + 0.45)) ** 4 * max(0, 1 - h / 0.42)
                if victory
                else 0
            )
            ring.append(
                p(
                    lean * (x + a * cos(t) * r),
                    z + b * sin(t) * r,
                    h + slit + 0.009 * cos(t * 3),
                )
            )
        rings.append(ring)
    loft(g, rings, robe, reach, cap=True)
    for s in (-1, 1):
        shoe = (0.048 * s, 0.049 * s, 0.035)
        rod(
            [shoe, (0.044 * s, 0.034 * s, 0.23), (0.054 * s, 0, 0.45)],
            [0.024, 0.049, 0.063],
            skin,
        )
        bulb(g, p, shoe, (0.032, 0.073, 0.028), skin, reach, 6, 3)
    rod([(0, 0, 0.77), (0, 0.008, 0.884)], [0.046, 0.043])
    head(g, p, -lean * 0.012, 0.025, 0.901, 0.064, skin, robe, reach)
    for sign in (-1, 1):
        s = lean * sign
        arm = [(0.11 * s, 0, 0.762)]
        if victory:
            arm.extend([(0.264 * s, 0.025, 0.866), (0.329 * s, 0.099, 1.01)])
            plumage(g, p, s, GILT, AUREATE)
        elif style == "pilgrim":
            arm.extend(
                [
                    (0.148 * s, 0.086, 0.605),
                    (0.203, 0.229, 0.69) if sign > 0 else (-0.039, 0.137, 0.534),
                ]
            )
        elif style == "nymph":
            arm.extend(
                [
                    (0.168 * s, 0.071, 0.686),
                    (0.148 * s, 0.061, 0.942)
                    if sign > 0
                    else (-0.053 * s, 0.178, 0.536),
                ]
            )
        elif style == "allegory":
            arm.extend([(0.208 * s, 0.021, 0.693), (0.269 * s, -0.073, 0.716)])
        else:
            arm.extend(
                [
                    (0.143 * s, 0.033, 0.556),
                    (0.028 * s, 0.156, 0.64 if sign > 0 else 0.59),
                ]
            )
        rod(arm, [0.042, 0.031, 0.023], skin if victory or style == "nymph" else robe)
        bulb(g, p, arm[-1], (0.028, 0.036, 0.038), skin, reach, 5, 3)
        if victory:
            # Raised laurel wreaths, tilted towards the eye.
            def wreath(t):
                return p(
                    0.329 * s + 0.084 * cos(t),
                    0.1 + 0.069 * sin(t),
                    1.028 + 0.028 * sin(t),
                )

            pipe(
                g,
                [wreath(t) for t in np.linspace(0, tau, 17)],
                0.013 * height,
                robe,
                reach,
                5,
            )
            for t in np.arange(10) * tau / 10:
                bulb(
                    g,
                    p,
                    (
                        0.329 * s + 0.087 * cos(t),
                        0.1 + 0.07 * sin(t),
                        1.035 + 0.026 * sin(t),
                    ),
                    (0.013, 0.018, 0.016),
                    accent,
                    TRIM,
                    4,
                    2,
                )
    if victory:
        for i in range(-3, 4):
            t = i / 3
            # Layered golden drapery and a rolled sash around the waist.
            rod(
                [
                    (0.093 * t, 0.088 - 0.027 * abs(t), 0.51),
                    (0.065 * t - 0.011, 0.067, 0.617),
                    (0.099 * t - 0.016, 0.093 - 0.032 * t * t, 0.73),
                    (0.112 * t - 0.015, 0.052, 0.795),
                ],
                0.006,
                accent,
                CLOSE,
            )
        for t in np.linspace(-1, 1, 7):
            rod(
                [
                    (0.075 * t, 0.061, 0.616),
                    (0.083 * t, 0.074, 0.546),
                    (0.097 * t, 0.096, 0.504 - 0.034 * abs(t)),
                ],
                [0.008, 0.012, 0.008],
                accent,
                TRIM,
            )
    if style == "pilgrim":
        rod([(0.202, 0.224, 0.002), (0.202, 0.224, 1.17)], 0.014, STONE)
        bulb(g, p, (0.202, 0.224, 1.168), (0.026, 0.026, 0.031), IVORY, MID)
        bulb(g, p, (0, 0, 0.955), (0.127, 0.131, 0.03), robe, MID, 11)
        bulb(g, p, (0, -0.01, 0.983), (0.081, 0.076, 0.057), robe, MID, 9)
        rod(
            [(-0.111, 0.051, 0.747), (0.093, 0.084, 0.524), (0.116, 0, 0.436)],
            0.017,
            STONE,
        )
    if style == "nymph":
        bulb(g, p, (-lean * 0.122, 0.106, 0.514), (0.072, 0.086, 0.092), GILT if gilded else MANTLE, TRIM)
    if style == "pascal":
        block(g, p, -0.123, 0.07, 0.092, 0.159, 0.58, 0.716, IVORY, CLOSE)
    for k in (-1, 0, 1):
        rod(
            [
                (0.069 * k, 0.07, 0.086 + 0.016 * k),
                (0.051 * k + 0.015, 0.078, 0.28),
                (0.044 * k, 0.068, 0.535),
            ],
            [0.012, 0.013, 0.008],
            accent,
            TRIM,
        )
    return p


def sphinx(g, p):
    # Recumbent on the radial plinth, front paws either side of the spill.
    bulb(g, p, (0, 3.04, 11.67), (0.495, 1.05, 0.44), MANTLE, FAR, 12, 6)
    bulb(g, p, (0, 3.72, 11.91), (0.43, 0.58, 0.665), MARBLE, FAR, 10, 5)
    head(g, p, 0, 3.93, 12.76, 0.29, IVORY, MANTLE, FAR)
    bulb(g, p, (0, 3.78, 12.765), (0.423, 0.349, 0.479), MANTLE, FAR, 10, 6)
    for s in (-1, 1):
        pipe(
            g,
            [
                p(s * x, v, y)
                for x, v, y in [
                    (0.29, 3.6, 11.82),
                    (0.32, 3.95, 11.48),
                    (0.34, 4.59, 11.43),
                ]
            ],
            [0.203, 0.153, 0.127],
            MARBLE,
            FAR,
            7,
        )
        bulb(g, p, (s * 0.346, 4.62, 11.444), (0.159, 0.196, 0.138), LIME, MID)
        bulb(g, p, (s * 0.368, 2.52, 11.711), (0.214, 0.55, 0.416), MARBLE, MID, 8, 5)
        pipe(
            g,
            [
                p(s * 0.313, 3.826, 12.956),
                p(s * 0.37, 3.945, 12.576),
                p(s * 0.311, 4.05, 12.18),
            ],
            [0.114, 0.141, 0.083],
            MANTLE,
            MID,
            7,
            True,
        )
        for i in (-1, 0, 1):
            g.beam(
                p(s * 0.343 + 0.066 * i, 4.56, 11.486),
                p(s * 0.343 + 0.066 * i, 4.806, 11.435),
                0.056,
                IVORY,
                TRIM,
            )
    g.beam(p(0, 4.035, 12.673), p(0, 4.243, 12.669), 0.102, SHADE, MID, ends=True)
    return p(0, 4.225, 12.663)


def beast(g, p, kind):
    """Three winged attributes above the tower, plus its stone drain spouts."""
    gargoyle = kind == "spout"
    body = STONE if gargoyle else MARBLE
    if gargoyle:
        pipe(
            g,
            [p(0, z, h) for z, h in [(0, 0), (0.62, 0.15), (1.39, 0.21), (1.84, 0.43)]],
            [0.24, 0.205, 0.168, 0.13],
            body,
            MID,
            7,
        )
        bulb(g, p, (0, 1.919, 0.437), (0.189, 0.263, 0.235), LIME, MID)
        g.beam(
            p(0, 1.93, 0.426), p(0, 2.25, 0.48), 0.17, body, MID, depth=0.141, ends=True
        )
        g.beam(
            p(0, 1.93, 0.315),
            p(0, 2.16, 0.31),
            0.144,
            body,
            CLOSE,
            depth=0.063,
            ends=True,
        )
        for s in (-1, 1):
            g.tri(
                p(0, 1.81, 0.59),
                p(0.14 * s, 2.035, 0.565),
                p(0.234 * s, 1.8, 0.821),
                body,
                CLOSE,
            )
            g.strips(
                [
                    p(0.09 * s, 1.14, 0.186),
                    p(0.209 * s, 0.97, -0.064),
                    p(0.112 * s, 0.62, 0.06),
                ],
                0.107,
                LIME,
                CLOSE,
            )
        return
    bulb(g, p, (0, 0, 0.389), (0.266, 0.298, 0.387), body, FAR, 9, 5)
    bulb(g, p, (0, 0.226, 0.734), (0.211, 0.236, 0.253), body, FAR, 9, 5)
    bulb(g, p, (0, 0.4, 0.69), (0.181, 0.166, 0.146), LIME, MID)
    for s in (-1, 1):
        pipe(
            g,
            [
                p(s * 0.128, 0.113, 0.511),
                p(s * 0.138, 0.231, 0.049),
                p(s * 0.13, 0.327, 0.044),
            ],
            [0.088, 0.065, 0.058],
            LIME,
            MID,
            6,
            True,
        )
        g.tri(
            p(s * 0.144, 0, 0.614),
            p(s * 0.529, -0.28, 0.985),
            p(s * 0.322, -0.31, 0.261),
            MANTLE,
            FAR,
        )
        for u in np.linspace(0.08, 0.27, 4):
            g.beam(
                p(s * 0.198, 0, 0.66),
                p(s * (0.29 + u), -0.292, 0.382 + u * 2),
                0.07,
                body,
                CLOSE,
            )
        if kind == "bull":
            pipe(
                g,
                [
                    p(s * 0.16, 0.23, 0.785),
                    p(s * 0.305, 0.22, 0.877),
                    p(s * 0.284, 0.286, 0.996),
                ],
                [0.06, 0.039, 0.004],
                STONE,
                MID,
                5,
            )
        if kind == "lion":
            for angle in np.linspace(0.16, 2.9, 5):
                bulb(
                    g,
                    p,
                    (s * 0.201 * sin(angle), 0.219, 0.689 + 0.217 * cos(angle)),
                    (0.071, 0.109, 0.114),
                    MANTLE,
                    CLOSE,
                    6,
                    3,
                )
    if kind == "eagle":
        pipe(
            g,
            [p(0, 0.35, 0.77), p(0, 0.581, 0.742), p(0, 0.59, 0.63)],
            [0.154, 0.072, 0.013],
            STONE,
            MID,
            8,
        )


def carrousel_figure(g, x, z, h, victory):
    """Gérard's seated allegories facing the Louvre. Simplified limestone."""
    p = frame(-pi / 2, (x, z, h))
    # Square plinth, chamfer, two projecting courses and the statue's base.
    for a, b, w, d, mat in [
        (-0.19, 0.25, 1.56, 1.85, STONE),
        (0.25, 0.39, 1.49, 1.76, LIME),
        (0.39, 0.57, 1.42, 1.69, STONE),
        (0.57, 3.54, 1.31, 1.57, LIME),
        (3.54, 3.67, 1.39, 1.65, STONE),
        (3.67, 3.79, 1.48, 1.73, MANTLE),
        (3.79, 3.92, 1.57, 1.85, LIME),
        (3.92, 4.05, 1.49, 1.76, STONE),
        (4.05, 4.31, 1.13, 1.42, MARBLE),
    ]:
        block(g, p, -w, w, -d, d, a, b, mat)
    p = frame(-pi / 2, (x, z, h + 4.31))
    block(g, p, -0.55, 0.55, -0.77, 0.18, 0, 1.13, STONE)
    # Drapery falls from the knees to the feet, with a higher hem where
    # the tablet or the extended foot changes the folds.
    rings = []
    for y, front, width, depth in [
        (0.04, 0.21, 0.76, 0.76),
        (0.34, 0.18, 0.72, 0.69),
        (0.91, 0.26, 0.68, 0.67),
        (1.19, 0.17, 0.58, 0.77),
        (1.34, -0.16, 0.5, 0.44),
        (1.66, -0.16, 0.354, 0.31),
        (2.03, -0.125, 0.49, 0.332),
        (2.14, -0.16, 0.47, 0.216),
        (2.26, -0.15, 0.202, 0.17),
    ]:
        ring = []
        for t in np.arange(24) * tau / 24:
            r = 1 + 0.088 * sin(10 * t + 1.93 * y)
            ring.append(
                p(
                    width * r * cos(t),
                    front + depth * r * sin(t),
                    y + 0.048 * cos(4 * t + 0.66 * y),
                )
            )
        rings.append(ring)
    loft(g, rings, MARBLE, FAR, cap=True)
    head(g, p, 0, -0.116, 2.489, 0.232, MARBLE, MANTLE, FAR)
    for s in (-1, 1):
        # The high shoulder and the arched leading edge survive at a distance.
        bulb(g, p, (s * 0.562, -0.58, 1.79), (0.207, 0.336, 0.68), STONE, FAR, 8, 6)
        for i in range(6):
            offset = 0.054 * i
            pipe(
                g,
                [
                    p(s * (0.55 + offset), -0.473, 2.38 - i * 0.092),
                    p(s * (0.58 + offset), -0.72, 2.14 - i * 0.103),
                    p(s * (0.45 + offset), -0.78, 1.16 - i * 0.085),
                ],
                [0.066, 0.098, 0.021],
                LIME,
                CLOSE,
                5,
            )
        bulb(g, p, (s * 0.321, 0.699, 1.075), (0.27, 0.29, 0.26), MARBLE, MID)
        bulb(g, p, (s * 0.32, 0.885, 0.132), (0.169, 0.294, 0.13), STONE, MID)
        hand = (
            (s * 0.79, 0.571 if s == -1 else 0.166, 1.346)
            if victory
            else (s * 0.562, 0.692 if s == 1 else 0.37, 1.414)
        )
        pipe(
            g,
            [p(s * 0.434, -0.16, 2.04), p(s * 0.61, 0.045, 1.64), p(*hand)],
            [0.152, 0.133, 0.085],
            MARBLE,
            FAR,
            8,
        )
        bulb(g, p, hand, (0.116, 0.13, 0.145), MARBLE, FAR, 6, 4)
        for j in range(4):
            path = [
                p(s * (0.145 + 0.133 * j), 0.806 - 0.065 * j, 1.072),
                p(s * (0.147 + 0.124 * j), 0.77 - 0.055 * j, 0.72),
                p(s * (0.195 + 0.113 * j), 0.936 - 0.059 * j, 0.092),
            ]
            pipe(g, path, [0.049, 0.086, 0.07], LIME, CLOSE, 5)
    if victory:
        # Crested helmet, sceptre, sword and round shield.
        bulb(g, p, (0, -0.18, 2.722), (0.28, 0.29, 0.164), STONE, FAR)
        bulb(g, p, (0, -0.265, 2.897), (0.108, 0.32, 0.201), MANTLE, FAR)
        g.beam(p(-0.797, 0.55, 0.055), p(-0.797, 0.55, 2.51), 0.056, STONE, MID)
        bulb(g, p, (-0.8, 0.55, 2.53), (0.12, 0.114, 0.146), LIME, MID)
        g.beam(p(0.802, 0.163, 0.098), p(0.802, 0.163, 1.536), 0.109, MARBLE, MID)
        g.beam(p(0.631, 0.163, 1.24), p(0.99, 0.163, 1.24), 0.076, MARBLE, MID)
        rings = [
            [
                p(a, -0.148 + 0.56 * cos(t), 0.67 + 0.619 * sin(t))
                for t in np.arange(16) * tau / 16
            ]
            for a in (0.744, 0.845)
        ]
        loft(g, rings, STONE, MID, cap=True)
    else:
        # Clio has a wreath and rests her tablet across the lap.
        for i in range(12):
            t = tau * i / 12
            bulb(
                g,
                p,
                (0.235 * cos(t), -0.15 + 0.227 * sin(t), 2.691 + 0.051 * sin(t)),
                (0.096, 0.083, 0.086),
                LIME,
                MID,
                5,
                3,
            )
        block(g, p, -0.59, 0.537, 0.296, 0.906, 1.288, 1.37, LIME)
        g.beam(p(0.382, 0.771, 1.37), p(0.669, 0.614, 1.62), 0.031, MANTLE, CLOSE)
