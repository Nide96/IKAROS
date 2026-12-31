"""Street furniture on Ornano and the T3b stop on boulevard Ney."""

import itertools

import numpy as np
from paris_halles_mesh import BALUSTRADE, CLOSE, FAR, IRON, MID, STONE, WOOD, ZINC, Mesh
from paris_joffrin.station import NAVY, PAPER, SHADE, STEEL, inscription, local
from paris_onze_places.mairie import ring
from paris_ornano.metro import BLACK, JADE, LANTERN, PAINT

ORANGE = (0, (228, 131, 31))
CONCRETE = (36, (141, 137, 129))
EDGE = (36, (209, 202, 183))
GLASS = (24, (139, 181, 173), 177)
# Centre line from tram stop nodes and westbound track, elevation envelope of
# 7.2 m wide paved reservation sampled on the original triangulation, metres.
PROFILE = [
    # Taper below street level, leaving no exposed vertical end caps.
    (3966, -4538.01, 23.79),
    (3970, -4538.13, 24.25),
    (3988, -4538.70, 24.36),
    (4008, -4539.27, 24.58),
    (4025, -4540.68, 24.70),
    (4036, -4541.74, 24.74),
    (4052, -4543.56, 24.78),
    (4064, -4545.20, 24.63),
    (4078, -4546.75, 24.38),
    (4084, -4547.44, 24.27),
    (4096, -4548.78, 24.04),
    (4108, -4550.11, 23.79),
    (4120, -4551.45, 23.43),
    (4138, -4553.42, 22.98),
    (4164, -4556.20, 22.48),
    (4192, -4559.11, 21.94),
    (4210, -4560.53, 21.70),
    (4214, -4560.85, 21.31),
]
X, Z, Y = np.array(PROFILE).T


def position(x, d=0, h=0):
    return (x, np.interp(x, X, Z) + d, np.interp(x, X, Y) + h)


def shelter(pt, axis, y, line, name):
    tram = line == "T3B"
    g = Mesh(local(pt, axis))
    w = 3.36 if tram else 1.94
    u = 3.04 if tram else 2.67
    for x in (-w + 0.126, 0, w - 0.126):
        g.post((x, -0.46), 0.055, y - 0.29, y + u, PAINT, FAR)
        g.post((x, -0.46), 0.096, y - 0.087, y + 0.178, BLACK, MID)
        g.beam((x, -0.46, y + u - 0.52), (x, 0.59, y + u - 0.03), 0.078, PAINT, MID)
    g.box(-w, -0.85, w, 0.984, y + u - 0.074, y + u, ZINC, FAR, STEEL, True)
    g.box(-w - 0.035, -0.873, w + 0.035, 1.012, y + u - 0.12, y + u - 0.048, PAINT, MID)
    g.box(
        -w + 0.12,
        0.78,
        w - 0.12,
        0.87,
        y + u - 0.135,
        y + u - 0.091,
        LANTERN,
        MID,
        bottom=True,
    )
    for s in (-1, 1):
        a, b = sorted((0, s * (w - 0.11)))
        g.wall((a, -0.453), (b, -0.453), y + 0.115, y + u - 0.26, GLASS, MID)
        for t in (0.126, 1.12, u - 0.247):
            g.beam((a, -0.46, y + t), (b, -0.46, y + t), 0.041, PAINT, MID)
        if s < 0:
            g.wall(
                (-w + 0.13, -0.41),
                (-w + 0.13, 0.781),
                y + 0.12,
                y + u - 0.26,
                BALUSTRADE,
                MID,
            )
        if tram or s == 1:
            for t in (a + 0.33, b - 0.33):
                g.beam((t, -0.44, y + 0.18), (t, -0.33, y + 0.763), 0.062, PAINT, MID)
                g.beam((t, -0.45, y + 0.121), (t, 0.09, y + 0.443), 0.088, IRON, MID)
            for i in range(4):
                g.box(
                    a + 0.2,
                    -0.311 + i * 0.116,
                    b - 0.2,
                    -0.209 + i * 0.116,
                    y + 0.427,
                    y + 0.503,
                    WOOD,
                    MID,
                )
            g.box(a + 0.2, -0.365, b - 0.2, -0.299, y + 0.598, y + 0.784, WOOD, MID)
    g.post((w - 0.12, 0.907), 0.044, y + u - 0.112, y + u + 0.47, PAINT, MID)
    g.post((-w + 0.128, 0.767), 0.034, y + 0.102, y + u - 0.067, PAINT, MID)
    # Framed timetable. A block pattern suggests the route diagram at close range.
    cx = -w + 0.849
    g.box(cx - 0.598, -0.554, cx + 0.598, -0.353, y + 0.803, y + 2.205, BLACK, MID)
    for s in (-1, 1):
        d = -0.45 + s * 0.122
        g.wall((cx - 0.543, d), (cx + 0.543, d), y + 0.864, y + 2.146, PAPER, MID)
        for i, col in enumerate((NAVY, JADE, ORANGE)):
            t = y + 1.925 - 0.34 * i
            g.beam(
                (cx - 0.47, d + s * 0.018, t),
                (cx + 0.47, d + s * 0.018, t),
                0.019,
                col,
                CLOSE,
                depth=0.104,
            )
            for j in range(3):
                g.beam(
                    (cx - 0.469, d + s * 0.021, t - 0.082 - 0.052 * j),
                    (cx + 0.364, d + s * 0.021, t - 0.082 - 0.052 * j),
                    0.015,
                    IRON,
                    CLOSE,
                    depth=0.014,
                )
    g.box(
        -1.419,
        0.929,
        1.419,
        1.092,
        y + u - 0.406,
        y + u - 0.077,
        NAVY,
        MID,
        bottom=True,
    )
    inscription(
        g,
        name,
        1.113,
        y + u - 0.319,
        1.42 if name == "SIMPLON" else 2.579,
        0.144,
        LANTERN,
    )
    # Round transport marker with the line colour underneath.
    g.post((w - 0.12, -0.46), 0.043, y + u - 0.04, y + u + 0.295, PAINT, MID)
    for t in (0.16, 0.27):
        g.beam(
            (w - 0.12, -0.46, y + u + t),
            (w - 0.12, 0.917, y + u + t),
            0.046,
            BLACK,
            MID,
        )
    # Close the edge of the double-faced transit disc and anchor its bracket.
    rim = [
        (w - 0.12 + 0.299 * np.cos(t), y + u + 0.716 + 0.299 * np.sin(t))
        for t in np.linspace(0, 2 * np.pi, 23)
    ]
    for (a, ya), (b, yb) in itertools.pairwise(rim):
        g.quad((a, 0.85, ya), (a, 0.964, ya), (b, 0.964, yb), (b, 0.85, yb), NAVY, MID)
    for s in (-1, 1):
        d = 0.907 + s * 0.056
        ring(g, w - 0.12, d, y + u + 0.716, 0, 0.298, NAVY, n=22)
        ring(g, w - 0.12, d + 0.008 * s, y + u + 0.716, 0, 0.245, PAPER, n=22)
        if tram:
            for p, q in [
                ((w - 0.12, -0.136), (w - 0.12, 0.135)),
                ((w - 0.244, 0.135), (w + 0.004, 0.135)),
            ]:
                g.beam(
                    (p[0], d + 0.026 * s, y + u + 0.716 + p[1]),
                    (q[0], d + 0.026 * s, y + u + 0.716 + q[1]),
                    0.052,
                    NAVY,
                    CLOSE,
                )
    g.box(
        w - 0.521,
        0.807,
        w + 0.281,
        1.007,
        y + u + 0.054,
        y + u + 0.404,
        ORANGE if tram else JADE,
        MID,
        bottom=True,
    )
    # Re-use the same glyph generator with the origin translated to the sign.
    for s in (-1, 1):
        stamp = Mesh(None)
        inscription(
            stamp, line, 0.907 + s * 0.123, y + u + 0.133, 0.532, 0.179, PAPER, s
        )
        if not tram:
            inscription(
                stamp, "BUS", 0.907 + s * 0.151, y + u + 0.659, 0.387, 0.135, NAVY, s
            )
        for reach, faces in stamp.batches.items():
            for xyz, m, c, tag, uv in faces:
                g.tri(*(np.asarray(xyz) + [w - 0.12, 0, 0]), (m, c, tag), reach, uv)
    return g


def track():
    g = Mesh(lambda p: p)
    for x, k in itertools.pairwise(X):
        for a, b, y, mat in [(-3.52, 3.52, 0, CONCRETE), (-0.066, 0.066, 0.028, IRON)]:
            g.quad(
                position(x, a, y),
                position(x, b, y),
                position(k, b, y),
                position(k, a, y),
                mat,
            )
        for s in (-1, 1):
            d = s * 3.52
            g.quad(
                position(x, d),
                position(k, d),
                position(k, d, -0.61),
                position(x, d, -0.61),
                CONCRETE,
            )
            for p in (-0.7175, 0.7175):
                r = s * 1.87 + p
                for a, b, y, m in [
                    (-0.112, 0.112, 0.025, SHADE),
                    (-0.05, 0.05, 0.052, STEEL),
                ]:
                    g.quad(
                        position(x, r + a, y),
                        position(x, r + b, y),
                        position(k, r + b, y),
                        position(k, r + a, y),
                        m,
                        MID,
                    )
    for x in np.arange(3971, 4210, 2):
        for a, b in [(-3.52, -0.126), (0.126, 3.52)]:
            g.beam(
                position(x, a, 0.012),
                position(x, b, 0.012),
                0.022,
                IRON,
                CLOSE,
                depth=0.006,
            )
    for s in (-1, 1):
        # A continuous raised platform with short tapered ends and tactile strips.
        stations = (4059.0, 4063.0, 4078.0, 4084.0, 4096.0, 4106.0, 4110.0)
        for x, k in itertools.pairwise(stations):
            y = 0.119 if x < 4063 else 0.304
            v = 0.119 if k > 4106 else 0.304
            for a, b, h, m in [
                (3.49, 8.87, 0, CONCRETE),
                (3.49, 3.81, 0.034, EDGE),
                (3.935, 4.343, 0.033, STONE),
                (4.46, 4.56, 0.032, EDGE),
            ]:
                g.quad(
                    position(x, s * a, y + h),
                    position(x, s * b, y + h),
                    position(k, s * b, v + h),
                    position(k, s * a, v + h),
                    m,
                )
            for a in (3.49, 8.87):
                g.quad(
                    position(x, s * a, y),
                    position(k, s * a, v),
                    position(k, s * a, -0.53),
                    position(x, s * a, -0.53),
                    STONE,
                )
        for x in (4059.0, 4110.0):
            g.quad(
                position(x, 3.49 * s, 0.119),
                position(x, 8.87 * s, 0.119),
                position(x, 8.87 * s, -0.53),
                position(x, 3.49 * s, -0.53),
                STONE,
            )
        for x in np.arange(4064.0, 4106.0, 1.5):
            g.beam(
                position(x, s * 4.65, 0.315),
                position(x, s * 8.784, 0.315),
                0.024,
                IRON,
                CLOSE,
                depth=0.012,
            )
        for x in (4065.0, 4070.0, 4098.0, 4103.0):
            a, d, h = position(x, 8.44 * s, 0.304)
            g.post((a, d), 0.064, h - 0.18, h + 4.581, PAINT, MID)
            g.beam((a, d, h + 4.47), (a, d - s * 0.966, h + 4.47), 0.112, PAINT, MID)
            g.beam(
                (a, d - s * 0.64, h + 4.39),
                (a, d - s * 1.28, h + 4.39),
                0.238,
                LANTERN,
                MID,
                depth=0.103,
            )
    # Contact wire suspended across both tracks, with a gentle sag.
    poles = (3976, 4010, 4059, 4084, 4110, 4143, 4175, 4204)
    for x in poles:
        for s in (-1, 1):
            a, d, h = position(x, s * (8.61 if 4059 <= x <= 4110 else 4.18))
            g.post((a, d), 0.096, h - 0.682, h + 6.46, PAINT, MID, 10)
            g.beam((a, d, h + 6.282), position(x, 0, 5.97), 0.042, BLACK, MID)
            g.beam(
                position(x, s * 1.87, 6.12),
                position(x, s * 1.87, 5.7),
                0.051,
                BLACK,
                MID,
            )
    for a, b in itertools.pairwise(poles):
        for s in (-1, 1):
            points = [
                position(x, s * 1.87, 5.7 - 0.115 * np.sin(np.pi * (x - a) / (b - a)))
                for x in np.linspace(a, b, 7)
            ]
            g.strips(points, 0.032, IRON, MID)
    return g


def models():
    yield track()
    name = "PORTE DE CLIGNANCOURT"
    for s in (-1, 1):
        for x in (4078, 4090):
            a, d, y = position(x, s * 6.28, 0.304)
            yield shelter((a, d), (s * 0.111, s), y, "T3B", name)
    for x, z, dx, dz, h, line in [
        (4260.4, -4102.37, -1, 0.49, 25.289, "N14"),
        (4099.24, -4529.57, -0.114, -1, 23.81, "341"),
        (4043.13, -4502.50, -1, 0.51, 25.176, "N44"),
        (4055.82, -4509.05, 1, -0.51, 25.114, "N14"),
    ]:
        yield shelter((x, z), (dx, dz), h, line, "SIMPLON" if x > 4200 else name)
