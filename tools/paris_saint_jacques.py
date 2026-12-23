"""Square, vaulted entrance and Gothic belfry of Saint-Jacques.

Courses are in the measured arcade/terrace datum. Architectural infill is
an interpretation of the north, corner and soffit views in docs/v59.
"""

from math import atan2, cos, sin, pi, tau

import numpy as np
from paris_halles_mesh import (
    CLOSE,
    FAR,
    MID,
    LIME,
    STONE,
    WARM,
    SHADE,
    IRON,
    IVORY,
    WOOD,
    circle,
)
from paris_industrial import disc, pipe, lathe
from paris_statues import (
    MARBLE,
    MANTLE,
    robed,
    plumage,
    block,
    panel,
    bulb,
    frame,
    beast,
)

LOUVRE = (38, (91, 89, 85), 4)
FRIEZE = (38, (154, 142, 125), 5)
COOL = (21, (178, 168, 153))
MOULD = (0, (228, 216, 195))
DUSK = (0, (73, 68, 65))
GATE = (43, (64, 76, 71))
AXES = (0, pi / 2, pi, 3 * pi / 2)


def ogive(x, r, h):
    # Two intersecting circular arcs, right and left half.
    k = (h * h - r * r) / (2 * r)
    return max(0, (k + r) ** 2 - (abs(x) + k) ** 2) ** 0.5


def square(g, s):
    pl, base, e = s["platform"], s["arcade"], s["extent"]
    g.box(-e, -e, e, e, s["park"] - 0.153, pl - 0.143, COOL)
    g.box(
        -e - 0.084, -e - 0.084, e + 0.084, e + 0.084, pl - 0.176, pl, STONE, cap=MANTLE
    )
    g.box(-6.486, -6.486, 6.486, 6.486, pl - 0.017, (pl + base) * 0.5, COOL)
    g.box(-6.223, -6.223, 6.223, 6.223, (pl + base) * 0.5 - 0.022, base, STONE)
    # Opposite stairs rest against the raised stone retaining wall.
    for i, angle in enumerate(AXES):
        p = frame(angle)
        gate = i % 2 == 0
        if gate:
            for j in range(12):
                z = e + 0.025 + 0.275 * (11 - j)
                y = pl - (pl - s["park"] - 0.021) * (11 - j) / 12
                block(
                    g,
                    p,
                    -1.421,
                    1.421,
                    z,
                    z + 0.286,
                    s["park"] - 0.093,
                    y,
                    COOL,
                    cap=STONE,
                )
        for side in (-1, 1):
            a = 1.48 if gate else 0.028
            for y in (0.16, 0.858):
                g.beam(p(a * side, e, pl + y), p(side * e, e, pl + y), 0.047, GATE, MID)
            for x in np.linspace(a, e, 9):
                block(
                    g,
                    p,
                    side * x - 0.044,
                    side * x + 0.044,
                    e - 0.041,
                    e + 0.041,
                    pl,
                    pl + 0.992,
                    GATE,
                    MID,
                )
            for x in np.arange(a + 0.144, e, 0.203):
                g.beam(
                    p(side * x, e, pl + 0.038),
                    p(side * x, e, pl + 0.976),
                    0.019,
                    GATE,
                    CLOSE,
                )
            if gate:
                g.beam(
                    p(1.48 * side, e, pl + 0.869),
                    p(1.48 * side, e + 3.32, s["park"] + 0.981),
                    0.056,
                    GATE,
                    MID,
                )
                for t in (0.26, 0.57, 0.97):
                    g.beam(
                        p(1.48 * side, e + 3.32 * t, pl - 2.06 * t),
                        p(1.48 * side, e + 3.32 * t, pl + 0.918 - 2.06 * t),
                        0.05,
                        GATE,
                        MID,
                    )
            # Clipped evergreen shrubs and herbaceous borders along the walks.
            for j in range(6):
                u = side * (4.67 + 1.348 * j)
                v = 11.467 + 0.365 * sin(j * 4.652 + i)
                color = (
                    0,
                    [(84, 118, 61), (100, 133, 64), (84, 104, 51), (63, 105, 66)][
                        (i + j) % 4
                    ],
                )
                size = 0.644 + 0.134 * cos(i * 7.23 + j)
                bulb(
                    g,
                    p,
                    (u, v, s["park"] + 0.256),
                    (0.963, 0.734, size),
                    color,
                    MID,
                    7,
                    4,
                )
                for t in (-1, 1):
                    bulb(
                        g,
                        p,
                        (u + 0.368 * t, v + 0.354, s["park"] + 0.397),
                        (0.351, 0.391, 0.429),
                        color,
                        CLOSE,
                        5,
                        3,
                    )
            x = side * 2.965
            for t in (-0.653, 0.653):
                block(
                    g,
                    p,
                    x + t - 0.043,
                    x + t + 0.043,
                    11.563,
                    11.974,
                    s["park"],
                    s["park"] + 0.432,
                    IRON,
                    MID,
                )
                g.beam(
                    p(x + t, 11.59, s["park"] + 0.388),
                    p(x + t, 11.48, s["park"] + 0.861),
                    0.044,
                    IRON,
                    CLOSE,
                )
            for v, h in [
                (11.587, 0.457),
                (11.74, 0.457),
                (11.893, 0.457),
                (11.561, 0.659),
                (11.528, 0.808),
            ]:
                g.beam(
                    p(x - 0.941, v, s["park"] + h),
                    p(x + 0.941, v, s["park"] + h),
                    0.125,
                    WOOD,
                    MID,
                    0.052 if h < 0.5 else 0.123,
                    True,
                )


def portico(g, p, h):
    spring = h + 4.41
    span, rise = 2.383, 2.967
    top = h + 8.37
    block(g, p, span, 5.793, span, 5.793, h - 0.025, top, STONE)

    # Four pointed openings with deep, converging archivolts.
    def arc(t, r, z, k=0):
        return p(t * r, z, spring + ogive(t * r, r, rise + k))

    steps = np.linspace(-1, 1, 25)
    for a, b in zip(steps, steps[1:]):
        for d in (span, 5.792):
            g.quad(
                arc(a, span, d),
                arc(b, span, d),
                p(b * span, d, top),
                p(a * span, d, top),
                STONE,
            )
        g.quad(
            arc(a, span, span),
            arc(a, span, 5.792),
            arc(b, span, 5.792),
            arc(b, span, span),
            WARM,
        )
    for j in range(4):
        r = span + j * 0.182
        d = 5.823 + 0.057 * j
        mat = (MANTLE, LIME, WARM, MOULD)[j]
        g.strips(
            [p(-r, d, h), *[arc(t, r, d, 0.178 * j) for t in steps], p(r, d, h)],
            0.153,
            mat,
            MID,
            0.18,
        )
    # The octagonal ribs spring from all four piers and meet a central boss.
    g.strips(
        [
            p(span * t, span * t, h + 8.12 - 2.686 * (t**1.72))
            for t in np.linspace(0, 1, 9)
        ],
        0.144,
        LIME,
        MID,
    )
    for u in (-2.891, 2.891):
        block(g, p, u - 0.41, u + 0.41, 5.64, 6.036, h, h + 0.498, COOL)
    panel(g, p, -2.496, 2.496, 5.872, top - 0.161, top + 0.794, FRIEZE)
    for j in (-0.235, 0.791):
        block(g, p, -2.73, 2.73, 5.426, 5.97, top + j, top + j + 0.118, LIME, MID)


def pascal(g, h):
    for a, lo, hi, mat in [
        (1.48, 0, 0.172, COOL),
        (1.256, 0.171, 0.414, STONE),
        (1.069, 0.411, 0.652, COOL),
        (0.891, 0.647, 2.28, STONE),
        (0.99, 2.279, 2.466, MANTLE),
        (1.069, 2.462, 2.584, LIME),
    ]:
        g.box(-a, -a, a, a, h + lo, h + hi, mat)
    for angle in AXES:
        p = frame(angle)
        disc(g, p(0, 0.902, h + 1.422), p(0, 1, 0), 0.534, (0, (137, 86, 75)), MID, 24)
        pipe(
            g,
            [
                p(0.57 * cos(t), 0.922, h + 1.422 + 0.57 * sin(t))
                for t in np.linspace(0, tau, 22)
            ],
            0.072,
            IVORY,
            CLOSE,
            5,
        )
    robed(g, (0, 0, h + 2.576), 3.251, 0, "pascal", reach=FAR)
    lathe(
        g,
        0,
        0,
        [(h + 8.016, 0.516), (h + 8.277, 0.742), (h + 8.392, 0.758)],
        LIME,
        MID,
        16,
        True,
    )


def arch_grid(g, p, u, d, low, high):
    span = 0.889
    spring = high - 1.144
    panel(g, p, u - span, u + span, d + 0.017, low, spring, LOUVRE, FAR)
    for sign in (-1, 1):
        block(
            g,
            p,
            u + span * sign - 0.139,
            u + span * sign + 0.139,
            d - 0.077,
            d + 0.524,
            low,
            spring,
            LIME,
            FAR,
        )
        block(
            g,
            p,
            u + span * sign - 0.191,
            u + span * sign + 0.191,
            d + 0.416,
            d + 0.565,
            spring - 0.092,
            spring + 0.067,
            STONE,
            MID,
        )
        g.beam(
            p(u + span * sign, d + 0.553, low),
            p(u + span * sign, d + 0.553, spring),
            0.136,
            MOULD,
            MID,
        )
    for a, b in zip(np.linspace(-1, 1, 13)[:-1], np.linspace(-1, 1, 13)[1:]):

        def tip(t, z):
            return p(u + span * t, z, spring + ogive(t * span, span, 1.144))

        aa, bb = tip(a, d + 0.02), tip(b, d + 0.02)
        g.quad(
            aa,
            bb,
            p(u + span * b, d + 0.02, spring),
            p(u + span * a, d + 0.02, spring),
            DUSK,
        )
        g.quad(aa, bb, tip(b, d + 0.512), tip(a, d + 0.512), WARM)
        g.beam(tip(a, d + 0.532), tip(b, d + 0.532), 0.171, LIME, FAR)
    # Deep slats, strap iron and iron rings across both lancets.
    for y in np.arange(low + 0.153, spring - 0.136, 0.326):
        g.quad(
            p(u - 0.739, d + 0.076, y + 0.135),
            p(u + 0.741, d + 0.076, y + 0.135),
            p(u + 0.741, d + 0.189, y),
            p(u - 0.739, d + 0.189, y),
            SHADE,
            CLOSE,
        )
    for y in np.linspace(low + 1.011, spring - 0.99, int((spring - low) / 1.613) + 1):
        g.beam(
            p(u - 0.815, d + 0.193, y - 0.276),
            p(u + 0.815, d + 0.193, y - 0.276),
            0.068,
            IRON,
            MID,
        )
        pipe(
            g,
            [
                p(u + 0.227 * cos(a), d + 0.227, y + 0.227 * sin(a))
                for a in np.linspace(0, tau, 10)
            ],
            0.036,
            IRON,
            CLOSE,
            4,
        )
    block(g, p, u - 1.043, u + 1.043, d, d + 0.578, low - 0.204, low + 0.058, COOL, FAR)


def pinnacle(g, p, x, z, y, h, reach=MID):
    u, v, _ = p(x, z, 0)
    lathe(
        g,
        u,
        v,
        [(y, 0.165), (y + h * 0.317, 0.168), (y + h * 0.421, 0.206), (y + h, 0.025)],
        MOULD,
        reach,
        6,
    )
    for sign in (-1, 1):
        g.beam(
            p(x, z, y + 0.577 * h),
            p(x + sign * 0.224, z, y + 0.696 * h),
            0.085,
            LIME,
            CLOSE,
        )


def buttress(g, p, sign, index):
    # The stepped piers withdraw progressively above the arcade.
    u = 3.529 * sign
    for lo, hi, z, width in [
        (11.62, 21.511, 6.135, 1.069),
        (21.457, 27.296, 5.963, 1.016),
        (27.281, 34.308, 5.849, 1.034),
        (34.279, 44.831, 5.474, 0.97),
        (44.789, 57.512, 5.211, 0.919),
        (57.472, 61.958, 5.048, 0.875),
    ]:
        block(g, p, u - width, u + width, 3.257, z, lo, hi, STONE)
        block(
            g,
            p,
            u - width - 0.091,
            u + width + 0.091,
            3.808,
            z + 0.134,
            hi - 0.262,
            hi - 0.074,
            COOL,
            MID,
        )
        block(
            g,
            p,
            u - width - 0.144,
            u + width + 0.144,
            3.726,
            z + 0.209,
            hi - 0.086,
            hi + 0.046,
            LIME,
            MID,
        )
        if lo < 27:
            continue
        for sign2 in (-1, 1):
            x = u + sign2 * width * 0.805
            col = p(x, z, 0)
            lathe(
                g,
                col[0],
                col[1],
                [
                    (lo, 0.213),
                    (lo + 0.556, 0.169),
                    (hi - 0.534, 0.152),
                    (hi - 0.2, 0.239),
                ],
                LIME,
                MID,
                6,
            )
            g.beam(
                p(x, z + 0.164, lo + 0.495),
                p(x, z + 0.164, hi - 0.462),
                0.067,
                MOULD,
                CLOSE,
            )
        if lo > 33:
            block(
                g,
                p,
                u - 0.494,
                u + 0.494,
                z - 0.067,
                z + 0.013,
                lo + 0.784,
                hi - 0.813,
                COOL,
                MID,
            )
            g.strips(
                [
                    p(u - 0.464, z + 0.171, hi - 1.51),
                    p(u, z + 0.2, hi - 0.582),
                    p(u + 0.464, z + 0.171, hi - 1.51),
                ],
                0.108,
                IVORY,
                MID,
            )
    for y, d in [(34.825, 5.454), (47.212, 5.194)]:
        # Projecting niches with an octagonal canopy. Vary the draped figures.
        x, z, _ = p(u, d, 0)
        lathe(
            g,
            x,
            z,
            [(y - 0.59, 0.29), (y - 0.184, 0.733), (y, 0.741)],
            MANTLE,
            MID,
            8,
            True,
        )
        angle = AXES[index]
        robed(g, p(u, d + 0.237, y), 3.181, angle, "saint", sign, 0.671, CLOSE)
        lathe(
            g,
            x,
            z,
            [
                (y + 3.41, 0.816),
                (y + 3.623, 0.862),
                (y + 3.793, 0.568),
                (y + 4.898, 0.085),
            ],
            LIME,
            MID,
            8,
            True,
        )
        for t in (-1, 0, 1):
            pinnacle(g, p, u + 0.52 * t, d + 0.669 - 0.177 * abs(t), y + 3.49, 1.272)
    for y, d in ((44.692, 5.279), (57.36, 5.08), (61.709, 4.994)):
        beast(g, frame(AXES[index], p(u, d - 0.122, y)), "spout")
    pinnacle(g, p, u, 4.679, 59.577, 3.578)


def tracery(g, p, d, lo, hi):
    """Crocketed gables and intersecting stone tracery above the paired openings."""
    for side in (-1, 1):
        u = 1.109 * side
        for x in (-1, 1):
            xx = u + x * 0.974
            g.beam(p(xx, d, lo - 0.546), p(xx, d, hi), 0.094, LIME, MID)
            g.strips(
                [
                    p(xx, d, lo + 0.143),
                    p(u + 0.267 * x, d + 0.206, lo + 1.566),
                    p(u, d + 0.281, hi - 0.139),
                ],
                0.143,
                MOULD,
                MID,
            )
            for k in range(3):
                g.beam(
                    p(u + (0.856 - k * 0.257) * x, d + 0.108, lo + 0.416 + k * 0.496),
                    p(u + (1.014 - k * 0.257) * x, d + 0.119, lo + 0.627 + k * 0.496),
                    0.106,
                    LIME,
                    CLOSE,
                )
        for j in (-1, 1):
            for k in range(3):
                angle = tau * k / 3
                pipe(
                    g,
                    [
                        p(
                            u + 0.549 * j + 0.156 * cos(angle) + 0.167 * cos(t),
                            d + 0.037,
                            hi - 0.839 + 0.177 * sin(angle) + 0.211 * sin(t),
                        )
                        for t in np.linspace(0, tau, 9)
                    ],
                    0.041,
                    LIME,
                    CLOSE,
                    4,
                )
        pinnacle(g, p, u, d + 0.069, hi - 1.046, 1.189)
    for u in np.linspace(-2.086, 2.086, 11):
        block(
            g,
            p,
            u - 0.09,
            u + 0.09,
            d - 0.169,
            d + 0.078,
            hi - 0.349,
            hi - 0.06,
            LIME,
            MID,
        )


def terrace(g, p, s):
    y = s["terrace"]
    top = s["rail"]
    # Pierced balustrade. Its openings remain open from either side.
    block(g, p, -4.43, 4.43, 4.102, 4.46, y - 0.097, y + 0.119, MANTLE)
    block(g, p, -4.443, 4.443, 4.079, 4.463, top - 0.116, top, LIME)
    for x in np.linspace(-4.171, 4.171, 15):
        block(g, p, x - 0.104, x + 0.104, 4.137, 4.415, y + 0.088, top - 0.064, STONE)
        for side in (-1, 1):
            g.beam(
                p(x, 4.271, top - 0.359),
                p(x + side * 0.272, 4.269, top - 0.074),
                0.117,
                LIME,
                MID,
                0.191,
            )
    for x in (-2.364, 2.364):
        pinnacle(g, p, x, 4.199, y - 0.292, 1.625)


def deck_cover(g, s):
    """Octagonal sheet-metal cover. Joint strips follow the folds in the photo."""
    top = s["cover"]
    x, z = top["centre"]
    y = s["terrace"]
    lip, edge, peak = top["ledge"], top["rim"], top["cap"]
    metal, seam = (43, (99, 110, 122)), (43, (144, 153, 163))
    profile = [
        (y - 0.038, 2.911),
        (y + 0.132, 2.36),
        (y + 0.303, 1.467),
        (lip - 0.202, 1.281),
        (lip - 0.066, 1.264),
        (lip - 0.014, 1.208),
        (lip + 0.019, 0.937),
        (lip + 0.059, 0.883),
        (edge - 0.099, 0.866),
        (edge - 0.068, 0.889),
        (edge, 0.895),
        (peak, 0.073),
    ]
    lathe(g, x, z, profile, metal, FAR, 8, True)
    for dx, dz in circle((0, 0), 1.0, 8):
        strand = [(x + dx * r, z + dz * r, h + 0.014) for h, r in profile]
        g.strips(strand, 0.041, seam, MID, 0.035)
        # Oblique flashings stop at the flat deck, clear of the stair entrance.
        if abs(dx) < 0.1 or abs(dz) < 0.1:
            g.beam(
                (x + 1.49 * dx, z + 1.49 * dz, y + 0.298),
                (3.86 * dx, 3.86 * dz, y + 0.013),
                0.093,
                metal,
                MID,
                0.037,
            )
    lathe(g, x, z, [(peak - 0.024, 0.105), (peak + 0.024, 0.092)], seam, MID, 8, True)


def corner_base(g, s, kind, x, z, low):
    """The north-west stair entrance is taller than the three pedestals."""
    h = s["terrace"]
    access = kind == "eagle"
    a = 0.953 if access else 0.807
    p = frame(-pi / 2 if access else 0, (x, z, h))
    dz = low - h
    block(g, p, -a, a, -a, a, -0.065, dz - 0.219, STONE)
    block(g, p, -a - 0.04, a + 0.04, -a - 0.04, a + 0.04, 0.016, 0.185, COOL)
    block(
        g, p, -a - 0.075, a + 0.075, -a - 0.075, a + 0.075, dz - 0.303, dz - 0.182, LIME
    )
    block(
        g, p, -a - 0.103, a + 0.103, -a - 0.103, a + 0.103, dz - 0.182, dz - 0.127, COOL
    )
    block(
        g,
        p,
        -a + 0.066,
        a - 0.066,
        -a + 0.066,
        a - 0.066,
        dz - 0.149,
        dz - 0.061,
        STONE,
    )
    block(g, p, -a + 0.136, a - 0.136, -a + 0.136, a - 0.136, dz - 0.066, dz, LIME)
    if access:
        # Closed door to the spiral staircase. Interior is outside the flight area.
        panel(g, p, -0.477, 0.477, a + 0.046, 0.031, 1.982, SHADE, FAR)
        block(g, p, -0.419, 0.419, a + 0.041, a + 0.087, 0.037, 1.952, WOOD)
        for side in (-1, 1):
            u = 0.527 * side
            block(
                g,
                p,
                u - 0.061,
                u + 0.061,
                a - 0.011,
                a + 0.153,
                0.014,
                2.096,
                LIME,
                MID,
            )
        for y in (0.16, 0.981, 1.824):
            block(g, p, -0.402, 0.402, a + 0.088, a + 0.118, y, y + 0.086, DUSK, MID)
        block(g, p, -0.602, 0.602, a - 0.019, a + 0.167, 1.986, 2.142, STONE)
        bulb(g, p, (0.323, a + 0.142, 0.898), (0.043, 0.079, 0.049), IRON, CLOSE)
    else:
        for i in AXES:
            q = frame(i, (x, z, h))
            for u in (-0.641, 0.641):
                block(
                    g,
                    q,
                    u - 0.069,
                    u + 0.069,
                    a - 0.035,
                    a + 0.05,
                    0.115,
                    dz - 0.273,
                    MANTLE,
                    MID,
                )


def summit(g, s):
    deck_cover(g, s)
    for (x, z, hi), low, kind in zip(
        s["heads"], s["bases"], ("eagle", "lion", "bull", "angel"), strict=True
    ):
        angle = atan2(-x, z)
        corner_base(g, s, kind, x, z, low)
        h = hi - low
        p = frame(angle, (x, z, low), (h, h, h))
        if kind == "angel":
            robed(g, (x, z, low), h, angle, "saint", reach=FAR)
            for side in (-1, 1):
                plumage(g, p, side, MARBLE, STONE)
        else:
            beast(g, p, kind)
    # The north-west apostle stands on a separate, openwork canopy over
    # the eagle. The finial is constrained by the high returns only.
    x, z = s["pilgrim"]
    h = s["summit"] - 3.682
    for u, v in circle((x, z), 1.122, 4, pi * 0.25):
        lathe(
            g,
            u,
            v,
            [(s["terrace"] - 0.035, 0.267), (h - 1.91, 0.197), (h - 1.737, 0.265)],
            STONE,
            FAR,
            8,
        )
        pipe(
            g,
            [
                (u, v, h - 1.83),
                (0.78 * u + 0.22 * x, 0.78 * v + 0.22 * z, h - 0.857),
                (x, z, h - 0.194),
            ],
            [0.21, 0.179, 0.226],
            LIME,
            FAR,
            7,
        )
    lathe(
        g,
        x,
        z,
        [(h - 0.571, 0.232), (h - 0.109, 0.684), (h, 0.637)],
        LIME,
        FAR,
        12,
        True,
    )
    robed(g, (x, z, h), 3.146, pi * 0.249, "pilgrim", reach=FAR)


def tower(g, s):
    square(g, s)
    pascal(g, s["arcade"])
    for a, lo, hi, mat in [
        (5.616, s["arcade"] + 8.336, 23.467, STONE),
        (5.093, 23.414, 27.297, COOL),
        (4.38, 27.281, 34.369, STONE),
        (3.966, 34.328, 44.604, COOL),
        (3.861, 44.569, 61.988, WARM),
        (4.39, 61.891, s["terrace"], STONE),
    ]:
        g.box(-a, -a, a, a, lo, hi, mat, bottom=True)
    for y, a in [
        (23.437, 5.716),
        (27.27, 5.318),
        (34.286, 4.639),
        (44.59, 4.491),
        (61.821, 4.619),
    ]:
        g.box(-a, -a, a, a, y - 0.179, y + 0.068, LIME, bottom=True)
        g.box(
            -a + 0.047,
            -a + 0.047,
            a - 0.047,
            a - 0.047,
            y - 0.318,
            y - 0.128,
            WARM,
            bottom=True,
        )
    for i, angle in enumerate(AXES):
        p = frame(angle)
        portico(g, p, s["arcade"])
        # Slits and projecting balconies below the glazed upper registers.
        for u in (-1.158, 1.158):
            panel(g, p, u - 0.168, u + 0.168, 5.108, 24.145, 26.674, DUSK)
            panel(g, p, u - 0.155, u + 0.155, 4.401, 28.76, 31.385, SHADE)
        if i % 2:
            for d, y in ((5.117, 24.423), (4.39, 31.481)):
                u = -1.477
                block(
                    g,
                    p,
                    u - 0.753,
                    u + 0.753,
                    d - 0.071,
                    d + 0.948,
                    y - 0.19,
                    y + 0.072,
                    COOL,
                )
                block(
                    g,
                    p,
                    u - 0.81,
                    u + 0.81,
                    d + 0.783,
                    d + 0.936,
                    y + 0.76,
                    y + 0.912,
                    LIME,
                )
                for k in range(-2, 3):
                    g.beam(
                        p(u + 0.32 * k, d + 0.869, y),
                        p(u + 0.32 * k, d + 0.869, y + 0.825),
                        0.122,
                        STONE,
                        MID,
                    )
        for side in (-1, 1):
            buttress(g, p, side, i)
            arch_grid(g, p, side * 1.099, 3.966, 34.721, 43.462)
            arch_grid(g, p, side * 1.099, 3.861, 44.971, 57.459)
        g.beam(p(0, 4.397, 34.531), p(0, 4.397, 57.862), 0.223, MOULD, FAR)
        tracery(g, p, 4.072, 57.167, 61.519)
        terrace(g, p, s)
    summit(g, s)
