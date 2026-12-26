"""Small original objects for the seven Forum displays, in metres.

Each shelf uses local (depth, left-to-right, height). Ground and ceiling
are already in the Halles frame. Only small decorative pieces fade at 58 m.
"""

from math import cos, sin, tau

from paris_halles_mesh import CLOSE, IRON, IVORY, TRIM, WOOD
from paris_industrial import lathe

INK = (0, (37, 45, 54))
MILK = (0, (238, 224, 195))
BRASS = (49, (191, 142, 70))
WIRE = (32, (76, 80, 77))
CLOTH = (
    (0, (190, 53, 56)),
    (0, (43, 119, 133)),
    (0, (245, 181, 56)),
    (0, (96, 93, 162)),
    (0, (219, 116, 88)),
    (0, (62, 92, 75)),
    (0, (145, 182, 180)),
)


def books(g, k):
    if k % 3 == 1:
        for i in range(5):
            z, h = ((i + k) % 3 - 1) * 0.025, i * 0.058
            g.box(
                -0.154,
                z - 0.212,
                0.163,
                z + 0.212,
                h,
                h + 0.055,
                CLOTH[(i + k) % 7],
                CLOSE,
            )
            g.wall(
                (-0.156, z - 0.196),
                (-0.156, z + 0.196),
                h + 0.008,
                h + 0.044,
                MILK,
                TRIM,
            )
        return
    for i in range(8):
        z = (i - 3.5) * 0.084
        h = 0.32 + 0.03 * ((k + 3 * i) % 6)
        g.box(
            -0.141,
            z - 0.04,
            0.131,
            z + 0.04,
            0,
            h,
            CLOTH[(k + 5 * i) % 7],
            CLOSE,
            cap=MILK,
        )
        for t in (0.034, h - 0.09):
            g.wall((-0.144, z - 0.035), (-0.144, z + 0.035), t, t + 0.018, IVORY, TRIM)


def knit(g, k):
    if k % 4 == 2:
        for i in range(4):
            h, c = 0.086 * i, CLOTH[(i + 2 * k) % 7]
            g.box(-0.18, -0.21, 0.17, 0.21, h, h + 0.083, c, CLOSE)
            g.box(-0.19, -0.13, -0.178, 0.13, h + 0.048, h + 0.079, c, TRIM)
        return
    # Short raglan sleeves, contrasting cuffs and neck on a central stand.
    c = CLOTH[k % 7]
    g.post((0.06, 0), 0.024, 0, 0.584, WIRE, CLOSE, 5)
    g.box(-0.093, -0.159, 0.062, 0.159, 0.069, 0.514, c, CLOSE, bottom=True)
    g.box(-0.101, -0.162, 0.069, 0.162, 0.051, 0.081, MILK, TRIM)
    g.box(-0.104, -0.083, 0.076, 0.083, 0.50, 0.541, MILK, CLOSE)
    for s in (-1, 1):
        g.beam((0, s * 0.118, 0.45), (0, s * 0.308, 0.274), 0.14, c, CLOSE, 0.135, True)
        g.beam(
            (0, s * 0.294, 0.289), (0, s * 0.321, 0.262), 0.144, MILK, TRIM, 0.14, True
        )
    if k % 2:
        for h in (0.18, 0.29, 0.4):
            g.wall((-0.096, -0.156), (-0.096, 0.156), h, h + 0.041, MILK, TRIM)


def sneaker(g, k):
    # Rubber outsole, heel, sloping tongue and toe. The shelf is shallow
    # enough that both the side profile and the lacing can be seen in FPV.
    c = CLOTH[k % 7]
    g.box(-0.126, -0.32, 0.126, 0.316, 0, 0.063, MILK, CLOSE)
    g.box(-0.118, -0.307, 0.118, -0.13, 0.061, 0.282, c, CLOSE)
    g.box(-0.109, 0.121, 0.109, 0.30, 0.062, 0.143, c, CLOSE)
    g.beam((0, -0.183, 0.173), (0, 0.182, 0.094), 0.237, c, CLOSE, 0.159, True)
    g.box(-0.087, -0.281, 0.087, -0.16, 0.281, 0.294, INK, TRIM)
    for i in range(4):
        z = -0.108 + 0.056 * i
        g.beam(
            (-0.104, z, 0.219 - 0.217 * z),
            (0.104, z, 0.219 - 0.217 * z),
            0.017,
            MILK,
            TRIM,
        )
    g.beam((-0.123, -0.216, 0.123), (-0.123, -0.07, 0.162), 0.024, IVORY, TRIM, 0.031)
    g.beam((-0.123, -0.07, 0.162), (-0.123, 0.04, 0.113), 0.024, IVORY, TRIM, 0.031)


def computer(g, k):
    case = (0, (135, 151, 154)) if k % 2 else INK
    g.box(-0.213, -0.271, 0.16, 0.271, 0, 0.029, case, CLOSE)
    g.box(-0.215, -0.079, -0.133, 0.079, 0.03, 0.032, IRON, TRIM)
    for i in range(5):
        d = -0.095 + 0.042 * i
        g.box(d, -0.244, d + 0.03, 0.244, 0.029, 0.035, INK, TRIM)
    # Tilt the panel away from the aisle. Insets follow the actual LCD plane.
    g.beam((0.132, 0, 0.02), (0.202, 0, 0.392), 0.54, case, CLOSE, 0.026, True)

    def panel(a, b, h, t, depth, colour):
        def p(z, y):
            return (0.132 + (y - 0.02) * 0.07 / 0.372 - depth, z, y)

        g.quad(p(a, h), p(b, h), p(b, t), p(a, t), colour, TRIM)

    panel(-0.251, 0.251, 0.052, 0.368, 0.017, (14, (44, 91, 133)))
    panel(-0.24, 0.24, 0.055, 0.083, 0.019, (14, (122, 178, 180)))
    for i in range(3):
        h = 0.122 + 0.061 * i
        panel(
            -0.206,
            0.03 + 0.053 * ((i + k) % 4),
            h,
            h + 0.023,
            0.021,
            (14, (107, 154, 158)),
        )


def plant(g, k):
    lathe(
        g,
        0,
        0,
        [(0, 0.097), (0.19, 0.132), (0.205, 0.147), (0.234, 0.147)],
        CLOTH[(k + 4) % 7],
        CLOSE,
        8,
    )
    g.post((0, 0), 0.132, 0.212, 0.231, WOOD, TRIM, 8)
    for i in range(9):
        a = i * tau / 9 + k
        r = 0.13 + 0.039 * (i % 3)

        def p(t, w, y, a=a):
            return (t * cos(a) - w * sin(a), t * sin(a) + w * cos(a), y)

        h = 0.604 - 0.09 * (i % 3)
        c = (0, (62 + 15 * (i % 4), 118 + 18 * (i % 3), 59 + 12 * (i % 5)))
        spine = p(0.67 * r, 0, h - 0.071)
        for s in (-1, 1):
            wing = p(0.51 * r, s * 0.062, h - 0.137)
            g.tri(p(0, 0, 0.216), wing, spine, c, CLOSE)
            g.tri(spine, wing, p(r, 0, h), c, CLOSE)
    if k % 2:
        for i in range(3):
            a = i * tau / 3 + k
            x, z = 0.057 * cos(a), 0.057 * sin(a)
            g.post((x, z), 0.008, 0.224, 0.563, c, TRIM, 4)
            g.post((x, z), 0.046, 0.552, 0.602, CLOTH[2 if k % 3 else 0], TRIM, 6)


def lamp(g, k):
    c = CLOTH[(k + 2) % 7]
    g.post((0, 0), 0.138, 0, 0.035, c, CLOSE)
    g.post((0, 0), 0.023, 0.032, 0.419, BRASS, CLOSE, 6)
    r = 0.123 if k % 2 else 0.057
    lathe(
        g,
        0,
        0,
        [(0.322, 0.209), (0.345, 0.216), (0.536, r), (0.548, r - 0.009)],
        c,
        CLOSE,
        9,
        True,
    )
    g.post((0, 0), 0.215, 0.31, 0.324, (14, (194, 141, 74)), CLOSE, 9)
    g.post((0, 0), 0.027, 0.545, 0.577, BRASS, TRIM, 6)


def bag(g, k):
    c = CLOTH[(k + 3) % 7]
    w = 0.203 + 0.022 * (k % 3)
    g.box(-0.113, -w, 0.113, w, 0, 0.322, c, CLOSE)
    g.box(-0.131, -w - 0.008, 0.118, w + 0.008, 0.216, 0.337, WOOD, CLOSE, bottom=True)
    g.box(-0.142, -0.042, -0.13, 0.042, 0.192, 0.252, BRASS, TRIM)
    for d in (-0.053, 0.053):
        g.strips(
            [
                (d, -0.113, 0.333),
                (d, -0.092, 0.47),
                (d, 0, 0.505),
                (d, 0.092, 0.47),
                (d, 0.113, 0.333),
            ],
            0.028,
            INK,
            CLOSE,
        )
    for s in (-1, 1):
        z = s * 0.148
        g.box(-0.135, z - 0.022, -0.108, z + 0.022, 0.024, 0.313, INK, TRIM)
        g.box(-0.144, z - 0.028, -0.135, z + 0.028, 0.194, 0.23, BRASS, TRIM)


# Fictional shop names and colours. The order follows the seven east bays.
SHOPS = (
    ("PAPIER 7", (48, (34, 78, 97)), (0, (232, 173, 92)), books),
    ("FILOURSE", (48, (136, 54, 76)), (0, (245, 179, 161)), knit),
    ("PIED VIF", (48, (191, 58, 27)), (0, (251, 199, 62)), sneaker),
    ("PIXELUNE", (48, (39, 55, 104)), (0, (91, 189, 213)), computer),
    ("BRIN DE RUE", (48, (37, 102, 77)), (0, (188, 209, 127)), plant),
    ("HALO 9", (48, (122, 76, 45)), (0, (247, 191, 93)), lamp),
    ("PLI POP", (48, (86, 49, 116)), (0, (209, 145, 192)), bag),
)
