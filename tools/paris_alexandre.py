"""Four gilded groups, cast balusters and garlands on Pont Alexandre III.

The four registration points belong to the existing crossing. The survey
sets the height of each group. The arch is fitted before collision indexing.
"""

from math import cos, sin, pi
from paris_halles_mesh import FAR, MID, CLOSE, TRIM, STONE, LIME, WARM
from paris_industrial import pipe, loft
from paris_statues import frame, bulb, head, GILT, AUREATE
from paris_paroisses import course
from paris_portes import wreath

HAIR = (44, (166, 99, 26), 221)
SHADE = (43, (77, 80, 74))
GOLD = (43, (203, 155, 72))


def wing(g, p, s, t):
    # Curved leading edge and overlapping primaries, each with a separate
    # tip and a finite back. Left and right wings have a different incidence.
    def w(u, v, h):
        return p(s * (0.261 + u), v + 0.172 * t * u, 2.214 + h)

    bones = [
        (0.011, 0.331, 0.164),
        (0.533, 0.374, 0.647),
        (1.116, 0.201, 1.414),
        (1.873, -0.138, 2.054),
        (2.593, -0.423, 2.545),
    ]
    pipe(
        g,
        [w(*point) for point in bones],
        [0.183, 0.213, 0.174, 0.091, 0.012],
        AUREATE,
        FAR,
        7,
        True,
    )
    for i in range(10):
        k = i / 9
        u = 0.998 - 0.755 * k
        a = 0.068 - 0.34 * k
        y = 1.428 - 1.11 * k
        tip = (2.597 - 1.443 * k, -0.421 - 0.956 * k, 2.546 - 1.469 * k)
        rings = []
        for r, v in ((0, 0.144), (0.38, 0.178), (0.74, 0.136), (0.94, 0.046), (1, 0.006)):
            x = u + r * (tip[0] - u) + 0.09 * sin(r * pi)
            z = a + r * (tip[1] - a)
            h = y + r * (tip[2] - y) + 0.168 * sin(r * pi)
            rings.append(
                [
                    w(x + v * 0.37 * cos(angle), z + v * sin(angle), h + v * 0.48 * sin(angle))
                    for angle in (j * pi / 3 for j in range(6))
                ]
            )
        loft(g, rings, AUREATE if i % 2 else GILT, FAR, True, True)
    for i in range(5):
        bulb(
            g,
            w,
            (0.467 + 0.157 * i, 0.057 - 0.057 * i, 0.521 + 0.198 * i),
            (0.324, 0.258, 0.28),
            GILT,
            MID,
            7,
            4,
        )


def horse(g, p, t):
    # A rearing body with both front hooves bent away from the parapet.
    def rod(path, width, mat=GILT, lod=FAR):
        pipe(g, [p(*a) for a in path], width, mat, lod, 8, True)

    bulb(g, p, (0, -0.442, 1.497), (0.465, 0.592, 0.526), GILT, FAR, 12, 7)
    bulb(g, p, (0, 0.022, 1.84), (0.443, 0.673, 0.632), GILT, FAR, 12, 7)
    bulb(g, p, (0, 0.48, 2.146), (0.411, 0.55, 0.548), AUREATE, FAR, 11, 6)
    rod(
        [
            (0, 0.438, 2.254),
            (0.02, 0.728, 2.704),
            (0.08 * t, 0.866, 3.126),
            (0.14 * t, 1.061, 3.483),
        ],
        [0.421, 0.363, 0.284, 0.241],
    )
    bulb(g, p, (0.129 * t, 1.156, 3.45), (0.251, 0.333, 0.274), AUREATE, FAR, 9, 5)
    rod(
        [(0.124 * t, 1.225, 3.50), (0.192 * t, 1.444, 3.28), (0.209 * t, 1.623, 3.051)],
        [0.211, 0.154, 0.143],
        AUREATE,
    )
    bulb(g, p, (0.199 * t, 1.617, 3.033), (0.176, 0.159, 0.124), GILT, MID, 8, 5)
    for s in (-1, 1):
        a = 0.209 * s * t
        rod(
            [(0.111 * s, 0.976, 3.598), (0.161 * s, 1.004, 3.787), (0.225 * s, 0.948, 3.895)],
            [0.09, 0.064, 0.007],
        )
        bulb(g, p, (0.124 * t + 0.235 * s, 1.273, 3.479), (0.031, 0.058, 0.046), HAIR, CLOSE, 6, 3)
        rod(
            [
                (0.243 * s, -0.391, 1.58),
                (0.261 * s, -0.146, 1.012),
                (0.274 * s, -0.682, 0.681),
                (0.289 * s, -0.638 + a, 0.156),
                (0.289 * s, -0.426 + a, 0.065),
            ],
            [0.246, 0.221, 0.112, 0.08, 0.134],
        )
        rod(
            [
                (0.216 * s, 0.633, 2.211),
                (0.341 * s, 1.137 + a, 2.083 + a),
                (0.341 * s, 1.396 + a, 2.32 + a),
                (0.353 * s, 1.109 + a, 1.803 + a),
                (0.327 * s, 1.129 + a, 1.699 + a),
            ],
            [0.207, 0.151, 0.117, 0.075, 0.096],
            AUREATE,
        )
        wing(g, p, s, t * s)
    rod(
        [
            (0, -0.828, 1.655),
            (0.131 * t, -1.317, 1.509),
            (0.297 * t, -1.534, 0.857),
            (0.167 * t, -1.291, 0.389),
            (0.065 * t, -1.715, 0.204),
        ],
        [0.115, 0.212, 0.209, 0.138, 0.011],
        HAIR,
    )
    for i in range(6):
        a = 0.139 * i
        rod(
            [
                (0, 0.864 - a * 0.47, 3.677 - a),
                (-0.172 * t, 0.641 - a * 0.49, 3.589 - a),
                (-0.294 * t, 0.372 - a * 0.48, 3.321 - a),
            ],
            [0.11, 0.12, 0.021],
            HAIR,
            MID,
        )


def fame(g, p, s, j):
    def a(u, v, h):
        return p(s * (1.042 + u), 0.127 + v, h)

    def line(path, width, mat=AUREATE, reach=FAR):
        pipe(g, [a(*pt) for pt in path], width, mat, reach, 7, True)

    rings = []
    for h, u, v, r in [
        (0.063, -0.021, -0.08, 0.332),
        (0.435, 0.074, 0.028, 0.384),
        (1.22, 0.116, 0.097, 0.238),
        (1.488, 0.112, 0.138, 0.183),
        (1.926, 0.182, 0.193, 0.279),
        (2.184, 0.237, 0.242, 0.292),
        (2.268, 0.256, 0.263, 0.093),
    ]:

        def point(t):
            d = r * (1 + 0.139 * cos(7 * t + 1.723 * h))
            return a(u + d * cos(t), v + 0.7 * d * sin(t), h + 0.037 * cos(4 * t))

        rings.append([point(pi * k / 8) for k in range(16)])
    loft(g, rings, GILT, FAR, True, True)
    head(g, a, 0.257, 0.244, 2.433, 0.171, AUREATE, HAIR, MID)
    line(
        [(-0.087, 0.173, 2.048), (-0.451, 0.441, 2.228), (-0.643, 0.914, 2.607)],
        [0.112, 0.084, 0.057],
    )
    line(
        [(0.411, 0.212, 2.099), (0.627, 0.458, 2.638), (0.983, 0.545, 3.106)], [0.131, 0.109, 0.063]
    )
    bulb(g, a, (0.979, 0.548, 3.118), (0.083, 0.108, 0.103), AUREATE, MID, 7, 4)
    line([(0.826, 0.559, 2.878), (1.51, 0.449, 4.039)], 0.031, HAIR, MID)
    if j % 2:
        g.tri(a(1.476, 0.456, 3.986), a(1.084, 0.041, 3.86), a(1.266, 0.493, 3.661), AUREATE, MID)
    else:
        line([(1.287, 0.48, 3.776), (1.516, 0.446, 4.128)], [0.084, 0.016], AUREATE, MID)
    line(
        [
            (-0.65, 0.915, 2.607),
            (-0.506, 1.043, 2.558),
            (-0.799, 1.379, 2.71),
            (-0.932, 1.457, 3.086),
        ],
        0.022,
        HAIR,
        CLOSE,
    )
    for k in (-1, 0, 1):
        line(
            [
                (0.122 * k - 0.021, 0.154, 0.12),
                (0.133 * k + 0.058, 0.284, 0.531),
                (0.118 * k + 0.141, 0.247, 1.051),
                (0.113 * k + 0.106, 0.302, 1.415),
            ],
            0.021,
            AUREATE,
            TRIM,
        )


def pylon(g, x, z):
    # The terrain projection bent the old 4.10 m cap across the end of the
    # carriageway. Give it a horizontal profile and a continuously supported
    # gilded plinth. The four original foundations stay on the bridge axes.
    profile = [
        (6.329, 2.369, WARM),
        (8.941, 2.369, LIME),
        (9.144, 2.29, STONE),
        (9.231, 2.126, STONE),
        (10.019, 2.126, WARM),
        (10.192, 2.211, LIME),
        (10.383, 2.211, STONE),
        (10.626, 1.947, LIME),
        (11.043, 1.947, STONE),
        (11.231, 1.738, WARM),
        (23.134, 1.738, STONE),
        (23.361, 1.822, LIME),
        (24.513, 1.822, STONE),
        (24.817, 2.077, WARM),
        (25.144, 2.077, STONE),
        (25.365, 2.302, LIME),
        (25.586, 2.302, STONE),
        (25.837, 2.461, WARM),
        (26.007, 2.461, LIME),
        (26.145, 2.029, STONE),
        (26.273, 1.685, WARM),
        (26.588, 1.685, STONE),
        (26.664, 1.874, LIME),
        (26.807, 1.874, STONE),
    ]

    def corners(y, r):
        return [(x + u * r, z + v * r, y) for u, v in ((-1, -1), (-1, 1), (1, 1), (1, -1))]

    a, r, _ = profile[0]
    for b, w, mat in profile[1:]:
        aa, bb = corners(a, r), corners(b, w)
        for k in range(4):
            g.quad(aa[k - 1], aa[k], bb[k], bb[k - 1], mat, FAR)
        a, r = b, w
    g.quad(*corners(a, r), STONE, FAR)


def alexandre(g, h):
    for j, (x, z, key) in enumerate(
        [
            (-17.35, 71.59, "horse_sw"),
            (16.65, 71.58, "horse_se"),
            (-17.42, -69.8, "horse_nw"),
            (16.59, -69.81, "horse_ne"),
        ]
    ):
        s = 1 if x > 0 else -1
        t = 1 if z > 0 else -1
        a = -0.18 * s + (pi if t > 0 else 0)
        b = 27.257
        p = frame(a, (x, z, b), (0.934, 0.964, (h[key] - b) / 4.76))
        pylon(g, x, z)
        g.box(x - 1.634, z - 1.789, x + 1.634, z + 1.789, 26.787, 26.975, GOLD, FAR)
        g.box(x - 1.427, z - 1.583, x + 1.427, z + 1.583, 26.942, b, GILT, FAR)
        horse(g, p, s)
        fame(g, p, s * t, j)
        for k in range(4):
            q = frame(pi * k / 2, (x, z, 0))
            f = lambda u, y, d=0: q(u, 1.732 + d, y)
            course(g, f, -1.89, 1.89, 24.954, 0.256, 0.717, LIME, FAR)
            course(g, f, -1.583, 1.583, 23.147, 0.251, 0.562, WARM, MID)
            for i in range(-2, 3):
                g.beam(f(i * 0.68, 23.63, 0.036), f(i * 0.68, 24.831, 0.339), 0.321, STONE, MID)
                for side in (-1, 1):
                    u = i * 0.68 + side * 0.121
                    path = [
                        f(
                            u,
                            24.527 + 0.203 * (1 - t * 0.58) * cos(8.42 * t),
                            0.439 + 0.202 * (1 - t * 0.58) * sin(8.42 * t),
                        )
                        for t in (l / 14 for l in range(15))
                    ]
                    g.strips(path, 0.077, LIME, CLOSE)
            for i in range(-7, 8):
                u = i * 0.286
                g.beam(f(u, 25.607, 0.593), f(u, 25.808, 0.647), 0.153, LIME, MID)
            wreath(g, f, 0, 21.64, 0.718, 0.122)
    # The on-deck parapets bow toward mid-span. No geometry is added
    # underneath the arch, the bank tunnels or across the traffic lanes.
    for sign in (-1, 1):

        def wall(u, y, d=0):
            # Keep the new balustrade on the recovered carriageway level.
            v = abs(u - 0.89)
            deck = 8.96 - 0.00025 * v * v if v < 55 else 8.205 - 0.0282 * (v - 55)
            return -0.385 + 0.00044 * u + sign * (19.89 + d), u, y + deck - 8.225

        for i in range(-10, 10):
            a, c = 0.867 + 5.953 * i, 0.867 + 5.953 * (i + 1)
            g.beam(wall(a, 9.403, 0.073), wall(c, 9.403, 0.073), 0.408, GOLD, FAR, 0.147)
            g.beam(wall(a, 8.329, 0.046), wall(c, 8.329, 0.046), 0.441, LIME, FAR, 0.221)
            u = (a + c) * 0.5
            g.beam(wall(a, 8.255, 0.151), wall(a, 9.386, 0.151), 0.369, LIME, MID)
            for k in range(1, 11):
                x = a + (c - a) * k / 11
                g.strips(
                    [wall(x, 8.376, 0.098), wall(x, 8.867, 0.098), wall(x, 9.363, 0.098)],
                    0.158,
                    STONE,
                    MID,
                )
                g.beam(wall(x, 8.629, 0.102), wall(x, 8.833, 0.102), 0.251, LIME, CLOSE)
            g.strips(
                [
                    wall(u + v * 2.7, 7.833 - 0.552 * (1 - v * v), 0.174)
                    for v in (k / 8 for k in range(-8, 9))
                ],
                0.11,
                GOLD,
                MID,
            )
            g.beam(wall(u - 0.256, 7.271, 0.192), wall(u + 0.256, 7.271, 0.192), 0.142, GOLD, CLOSE)
