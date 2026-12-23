"""The west octagon, Renaissance fountain and Palmier in their survey frames."""

from math import atan2, cos, sin, tau, pi

import numpy as np
import shapely as sh
from paris_halles_mesh import (
    CLOSE,
    FAR,
    MID,
    TRIM,
    STONE,
    LIME,
    WARM,
    SHADE,
    IRON,
    IVORY,
    circle,
    sides,
)
from paris_industrial import pipe, lathe, loft
from paris_statues import (
    GILT,
    PATINA,
    MARBLE,
    MANTLE,
    robed,
    block,
    panel,
    bulb,
    frame,
    sphinx,
)
from paris_stravinsky import water_plane, SPRAY

POOL = (29, (46, 98, 106), 2)
STILL = (29, (48, 99, 104), 3)
VERTICAL = (30, (212, 224, 224), 2)
SHEET = (30, (197, 219, 222), 4)
COPING = (21, (179, 172, 156))
WASH = (0, (151, 142, 120))
BRIGHT = (0, (226, 217, 198))
NICHES = (38, (180, 163, 136), 6)
PEDESTAL = (38, (190, 179, 161), 7)
RIBS = (43, (115, 123, 128))
FACES = (0, pi / 2, pi, 3 * pi / 2)


def jet(g, start, end, arc, size, reach=MID):
    t = np.linspace(0, 1, 13)
    path = np.outer(1 - t, start) + np.outer(t, end)
    path[:, 2] += 4 * arc * t * (1 - t)
    pipe(g, path, size * (1 + 1.12 * t * t), SPRAY, reach, 6)
    return end[:2]


def plume(g, h, rise, radius, reach=MID):
    lathe(
        g,
        0,
        0,
        [
            (h - 0.039, radius),
            (h + 0.48 * rise, 0.76 * radius),
            (h + 0.76 * rise, 1.34 * radius),
            (h + rise, radius * 2.7),
        ],
        VERTICAL,
        reach,
        11,
    )


def rim(g, shape, width, base, top, mat, nose=0.065):
    """Continuous inner face, bevel and walking surface, no overlapping discs."""
    inner = shape.buffer(-width, join_style="mitre")
    shoulder = shape.buffer(-nose, join_style="mitre")
    g.slab(shoulder.difference(inner), top, mat)
    g.slab(
        shape.difference(shoulder),
        lambda u, v: (
            top - 0.042 if shape.boundary.distance(sh.Point(u, v)) < 0.002 else top
        ),
        mat,
    )
    for line, y in [(shape, top - 0.042), (inner, top)]:
        for a, b in sides(list(line.exterior.coords)[:-1]):
            g.wall(a, b, base, y, mat)
    return inner


def chair(g, x, z, y, angle, lean, color):
    p = frame(angle, (x, z, y))
    for i in (-1, 1):
        a = i * 0.239
        g.strips(
            [p(a, -0.314, 0), p(a, -0.173, 0.403), p(a, -0.203 - lean, 0.795)],
            0.027,
            color,
            CLOSE,
        )
        g.beam(p(a, 0.28, 0.002), p(a, 0.187, 0.412), 0.028, color, CLOSE)
        g.strips(
            [p(a, 0.135, 0.399), p(a, 0.112, 0.584), p(a, -0.24 - lean * 0.46, 0.576)],
            0.024,
            color,
            TRIM,
        )
    for k in range(3):
        z = -0.21 + 0.143 * k
        g.beam(
            p(-0.27, z + 0.055, 0.407),
            p(0.27, z + 0.055, 0.407),
            0.12,
            color,
            CLOSE,
            0.021,
            True,
        )
        a = (k + 0.5) / 3
        g.beam(
            p(-0.259, -0.181 - (0.021 + lean) * a, 0.462 + 0.346 * a),
            p(0.259, -0.181 - (0.021 + lean) * a, 0.462 + 0.346 * a),
            0.03,
            color,
            CLOSE,
            0.102,
            True,
        )


def tuileries(g, place):
    path = place.s["path"]
    water = path - 0.141
    pool = place.basin
    shape = pool.buffer(0.67, join_style="mitre")
    inner = rim(g, shape, 0.91, water - 0.444, path + 0.208, COPING)
    shore = pool.buffer(0.79, join_style="mitre")
    g.slab(shore.difference(shape), path + 0.052, WASH)
    for a, b in sides(list(shore.exterior.coords)[:-1]):
        g.wall(a, b, path - 0.206, path + 0.052, WASH)
    # A thin central plume, a low spray and eight inward corner jets.
    # The oblique west view distinguishes these from surface ripples.
    # Only the water plane and actual nozzles can stop the aircraft.
    lathe(g, 0, 0, [(water - 0.1, 0.476), (water + 0.127, 0.326)], IRON, MID, 16, True)
    plume(g, water + 0.051, 8.94, 0.127, FAR)
    ends = [(0, 0)]
    for vertex in list(inner.exterior.coords)[:-1]:
        corner = np.asarray(vertex)
        inward = -corner / np.linalg.norm(corner)
        x, z = corner + 0.343 * inward
        lathe(
            g, x, z, [(water - 0.038, 0.14), (water + 0.191, 0.079)], IRON, MID, 8, True
        )
        landing = corner + 12.81 * inward
        ends.append(
            jet(g, (x, z, water + 0.152), (*landing, water - 0.016), 2.061, 0.059, FAR)
        )
    for i, (x, z) in enumerate(circle((0, 0), 1, 20)):
        reach = 1.97 + 0.354 * sin(i * 1.6) + 0.151 * cos(i * 0.741)
        h = 1.181 + 0.243 * cos(i * 1.27)
        ends.append(
            jet(
                g,
                (x * 0.117, z * 0.117, water + 0.09),
                (reach * x, reach * z, water - 0.021),
                h,
                0.049,
                FAR if i % 2 == 0 else MID,
            )
        )
    water_plane(g, inner, water, ends, POOL)
    rng = np.random.default_rng(16754)
    for i, (a, b) in enumerate(sides(list(pool.exterior.coords)[:-1])):
        a = np.array(a)
        edge = b - a
        normal = np.array([-edge[1], edge[0]]) / np.linalg.norm(edge)
        if normal @ a < 0:
            normal = -normal
        for distance in np.arange(1, np.linalg.norm(edge) - 0.3, 1.663):
            q = a + distance * edge / np.linalg.norm(edge)
            g.beam(
                (*(q - 0.224 * normal), path + 0.212),
                (*(q + 0.596 * normal), path + 0.212),
                0.017,
                SHADE,
                TRIM,
                0.009,
            )
        for t in (
            (0.126, 0.165, 0.391, 0.43, 0.475, 0.744, 0.891)
            if i % 3
            else (0.25, 0.29, 0.514, 0.557, 0.79)
        ):
            q = a + edge * t + normal * rng.uniform(1.59, 2.77)
            yaw = atan2(normal[0], -normal[1]) + rng.uniform(-0.645, 0.645)
            mat = (
                43,
                [(66, 92, 55), (69, 108, 76), (62, 84, 67)][int(rng.integers(3))],
            )
            chair(g, *q, place.height(*q) - 0.017, yaw, rng.uniform(0.058, 0.222), mat)


def arcade(g, p, base, top, r, d, inner):
    """Carve the round opening through the pavilion, with an intrados."""
    spring = top - r - 0.339

    def arc(t, radius, depth):
        return p(radius * cos(t), depth, spring + radius * sin(t))

    for a, b in zip(np.linspace(0, pi, 23)[:-1], np.linspace(0, pi, 23)[1:]):
        for z, mat in [(d, STONE), (inner, SHADE)]:
            g.quad(
                arc(a, r, z),
                arc(b, r, z),
                p(r * cos(b), z, top),
                p(r * cos(a), z, top),
                mat,
            )
        g.quad(arc(a, r, d), arc(a, r, inner), arc(b, r, inner), arc(b, r, d), WARM)
        for rr, width, delta, mat in [
            (r + 0.018, 0.078, 0.115, LIME),
            (r + 0.106, 0.097, 0.079, WARM),
            (r + 0.203, 0.044, 0.061, BRIGHT),
        ]:
            x, y = arc(a, rr, d + delta), arc(b, rr, d + delta)
            g.quad(
                x,
                y,
                arc(b, rr + width, d + delta),
                arc(a, rr + width, d + delta),
                mat,
                MID,
            )
            g.quad(x, y, arc(b, rr, d), arc(a, rr, d), mat, MID)
    for sign in (-1, 1):
        u = sign * (r + 0.138)
        block(
            g,
            p,
            u - 0.16,
            u + 0.16,
            d - 0.027,
            d + 0.141,
            spring - 0.135,
            spring + 0.023,
            LIME,
            MID,
        )
        block(
            g, p, u - 0.082, u + 0.082, d - 0.033, d + 0.089, base, spring - 0.11, WARM
        )
        # Winged figures over both sides of the arch.
        x = sign * (r - 0.11)
        bulb(g, p, (x, d + 0.067, top - 0.273), (0.098, 0.097, 0.106), IVORY, CLOSE)
        for j in range(3):
            g.beam(
                p(x, d + 0.055, top - 0.357),
                p(x - sign * (0.27 + j * 0.117), d + 0.09, top - 0.117 - 0.017 * j),
                0.051,
                LIME,
                CLOSE,
            )
    block(g, p, -0.108, 0.108, d, d + 0.169, top - 0.405, top - 0.082, LIME, MID)


def spillway(g, p, r, y, depth, low, half):
    # The four curved bowls on each step do not form one circular stair.
    # Their short waterfalls run over the rolled lip to the next level.
    base = r - depth

    def row(t, dy, out):
        return p(half * sin(t), base + (depth + out) * cos(t), y + dy)

    sections = np.linspace(-pi / 2, pi / 2, 17)
    rings = [
        [row(t, dy, out) for t in sections]
        for dy, out in [
            (min(-0.36, low - y - 0.068), -0.19),
            (-0.17, -0.112),
            (-0.09, -0.004),
            (0, 0),
            (0.026, -0.037),
            (0.031, -0.113),
        ]
    ]
    loft(g, rings, COPING, FAR, closed=False)
    for j in range(len(sections) - 1):
        a, b = rings[-1][j : j + 2]
        g.quad(
            a,
            b,
            p(half * sin(sections[j + 1]), base, y + 0.031),
            p(half * sin(sections[j]), base, y + 0.031),
            STILL,
        )
    for side in (-1, 1):
        g.beam(
            p(side * half, base - 0.17, y),
            p(side * half, base + 0.04, y),
            0.11,
            LIME,
            MID,
        )
    ends = []
    for a, b in zip(sections[1:-2], sections[2:-1]):

        def line(t, s):
            return row(t, (low - y - 0.073) * s * s + 0.054, 0.336 * s - 0.041)

        part = [[line(a, t), line(b, t)] for t in (0, 0.23, 0.55, 0.81, 1)]
        loft(g, part, SHEET, MID, closed=False)
        ends.append(line((a + b) * 0.5, 1)[:2])
    return ends


def innocents(g, s):
    water = s["path"] + 0.121
    base, top, cor, half = s["arcade"], s["entablature"], s["cornice"], s["half"]
    pool = sh.Polygon(circle((0, 0), 8.56, 64))
    inner = rim(g, pool, 0.426, water - 0.437, water + 0.097, STONE)
    steps = s["steps"]
    # Setbacks follow the measured nosings. Retain four square shoulders
    # at each corner and the four projecting flights of shallow bowls.
    ends = []
    for j, (r, h) in enumerate(steps):
        lo = water if not j else steps[j - 1][1]
        a = [3.444, 3.271, 3.096, 2.911, 2.74][j]
        g.box(-a, -a, a, a, lo - 0.111, h - 0.034, WARM, cap=STONE)
        g.box(-a - 0.049, -a - 0.049, a + 0.049, a + 0.049, h - 0.084, h + 0.022, LIME)
        for angle in FACES:
            p = frame(angle)
            edge = spillway(g, p, r, h, r - a + 0.119, lo, 2.12 - 0.114 * j)
            if j == 0:
                ends.extend(edge)
    # Break the exact fourfold symmetry of the impact sites below a
    # millimetre. Cocircular quadruples produce ambiguous Voronoi vertices.
    seeds = np.asarray(ends) + np.random.default_rng(1520).uniform(
        -0.00029, 0.00029, (len(ends), 2)
    )
    water_plane(g, inner, water, seeds, POOL)
    d = half - 0.267
    g.box(-d, -d, d, d, steps[-1][1], base - 0.154, STONE)
    g.box(
        -d - 0.097, -d - 0.097, d + 0.097, d + 0.097, base - 0.17, base, WARM, cap=LIME
    )
    r = 1.145
    # Four corner piers, leaving both axes open. Thin bronze bowl in the
    # middle as visible through the arches in the restored fountain.
    for angle in FACES:
        p = frame(angle)
        block(g, p, r, d, r, d, base - 0.023, top, STONE)
        arcade(g, p, base, top, r, d, r)
        for side in (-1, 1):
            u = side * 1.873
            panel(
                g, p, u - 0.264, u + 0.264, d + 0.013, base + 0.181, top - 1.11, MANTLE
            )
            panel(
                g, p, u - 0.219, u + 0.219, d + 0.023, top - 1.044, top - 0.489, SHADE
            )
            panel(
                g, p, u - 0.235, u + 0.235, d + 0.043, base - 1.28, base - 0.229, NICHES
            )
            robed(
                g,
                p(u, d + 0.039, base + 0.265),
                3.49,
                angle,
                "nymph",
                side,
                0.29,
                CLOSE,
            )
            for x in (side * 1.472, side * 2.311):
                block(
                    g,
                    p,
                    x - 0.127,
                    x + 0.127,
                    d - 0.034,
                    d + 0.178,
                    base + 0.047,
                    top - 0.34,
                    MARBLE,
                )
                block(
                    g,
                    p,
                    x - 0.198,
                    x + 0.198,
                    d - 0.042,
                    d + 0.246,
                    base + 0.026,
                    base + 0.219,
                    LIME,
                    MID,
                )
                for k in (-1, 0, 1):
                    g.beam(
                        p(x + 0.077 * k, d + 0.181, base + 0.259),
                        p(x + 0.077 * k, d + 0.181, top - 0.494),
                        0.025,
                        WARM,
                        CLOSE,
                    )
                for k in (-0.115, 0, 0.115):
                    bulb(
                        g,
                        p,
                        (x + k, d + 0.177, top - 0.292),
                        (0.081, 0.091, 0.156),
                        IVORY,
                        CLOSE,
                        5,
                        3,
                    )
                block(
                    g,
                    p,
                    x - 0.216,
                    x + 0.216,
                    d - 0.067,
                    d + 0.274,
                    top - 0.144,
                    top,
                    LIME,
                    MID,
                )
            block(
                g, p, u - 0.3, u + 0.3, d, d + 0.152, base - 1.172, base - 0.252, WARM
            )
            for k in (-1, 1):
                g.beam(
                    p(u + k * 0.309, d + 0.149, base - 1.231),
                    p(u + k * 0.309, d + 0.149, base - 0.213),
                    0.071,
                    LIME,
                    CLOSE,
                )
            panel(
                g, p, u - 0.278, u + 0.278, d + 0.16, base - 1.167, base - 0.271, NICHES
            )
        panel(g, p, -1.558, 1.558, d + 0.019, base - 1.174, base - 0.228, NICHES)
        # Repeated wreath medallions and relief of the attic.
        face = half - 0.203
        for sign in (-1, 1):
            u = sign * 2.072
            pipe(
                g,
                [
                    p(u + 0.274 * cos(a), face + 0.051, cor - 0.524 + 0.331 * sin(a))
                    for a in np.linspace(0, tau, 13)
                ],
                0.064,
                LIME,
                CLOSE,
                5,
            )
            g.strips(
                [
                    p(0.19 * sign, face + 0.047, cor - 0.535),
                    p(0.772 * sign, face + 0.069, cor - 0.674),
                    p(1.279 * sign, face + 0.048, cor - 0.311),
                ],
                0.097,
                LIME,
                CLOSE,
            )
        for u in (-1.463, -0.617, 0.617, 1.463):
            bulb(
                g,
                p,
                (u, face + 0.041, cor - 0.381),
                (0.17, 0.064, 0.163),
                MARBLE,
                CLOSE,
            )
        for u in np.linspace(-2.569, 2.569, 23):
            block(
                g,
                p,
                u - 0.049,
                u + 0.049,
                d + 0.081,
                half - 0.014,
                top + 0.176,
                top + 0.376,
                LIME,
                CLOSE,
            )
        # Pediment with projecting drip moulding.
        apex = cor + 0.846
        for z, mat in [(face, STONE), (face - 0.398, WARM)]:
            g.tri(p(-1.91, z, cor), p(1.91, z, cor), p(0, z, apex), mat)
        for side in (-1, 1):
            g.quad(
                p(side * 1.91, face, cor),
                p(0, face, apex),
                p(0, face - 0.398, apex),
                p(side * 1.91, face - 0.398, cor),
                LIME,
            )
            g.beam(
                p(side * 2.065, face + 0.026, cor - 0.02),
                p(0, face + 0.026, apex + 0.058),
                0.174,
                LIME,
                FAR,
                0.16,
                True,
            )
            g.beam(
                p(side * 1.591, face + 0.058, cor),
                p(0, face + 0.058, apex - 0.154),
                0.061,
                WARM,
                MID,
            )
    for a, b, y, mat in [
        (d + 0.06, top, top + 0.234, WARM),
        (half, top + 0.212, top + 0.437, LIME),
        (half - 0.203, top + 0.43, cor - 0.126, STONE),
        (half - 0.089, cor - 0.165, cor, LIME),
    ]:
        g.box(-a, -a, a, a, b, y, mat, bottom=True)
    # Segmented metal cupola, ribs and finial.
    dome = [
        (cor - 0.015, 2.42),
        (cor + 0.407, 2.263),
        (cor + 0.826, 1.911),
        (cor + 1.23, 1.417),
        (cor + 1.521, 0.779),
        (cor + 1.657, 0.241),
    ]
    lathe(g, 0, 0, dome, (44, (161, 165, 164)), FAR, 32, True)
    for x, z in circle((0, 0), 1, 16):
        g.strips([(x * r, z * r, y) for y, r in dome], 0.042, RIBS, MID)
    lathe(
        g,
        0,
        0,
        [
            (cor + 1.57, 0.196),
            (cor + 1.77, 0.265),
            (cor + 1.87, 0.104),
            (cor + 2.03, 0.168),
            (cor + 2.11, 0.073),
            (s["crown"], 0.028),
        ],
        IRON,
        FAR,
        12,
        True,
    )
    lathe(
        g,
        0,
        0,
        [
            (base - 0.048, 0.429),
            (base + 0.21, 0.261),
            (base + 0.616, 0.217),
            (base + 0.867, 0.752),
            (base + 0.953, 0.793),
            (base + 1.006, 0.831),
        ],
        PATINA,
        FAR,
        20,
        True,
    )
    plume(g, base + 0.996, 1.259, 0.088)
    for x, z in circle((0, 0), 1, 12):
        jet(
            g,
            (0.187 * x, 0.187 * z, base + 1.067),
            (0.871 * x, 0.871 * z, base + 0.023),
            0.326,
            0.024,
            CLOSE,
        )


def palmier(g, s):
    water = s["path"] + 0.178
    pool = sh.Polygon(circle((0, 0), 7.813, 72))
    inner = rim(g, pool, 0.372, s["path"] - 0.858, water + 0.218, COPING)
    # Two concentric overflowing bowls, visible between the four sphinxes.
    for r, lower, y in ((4.73, water, 10.367), (3.86, 10.367, 11.114)):
        lathe(
            g,
            0,
            0,
            [
                (lower - 0.17, r - 0.296),
                (y - 0.266, r - 0.197),
                (y - 0.118, r - 0.112),
                (y - 0.084, r + 0.018),
                (y, r),
                (y + 0.016, r - 0.149),
            ],
            COPING,
            FAR,
            48,
        )
        lathe(g, 0, 0, [(y + 0.023, r - 0.144), (y + 0.023, 0.011)], STILL, FAR, 48)
        lathe(
            g,
            0,
            0,
            [
                (y + 0.035, r - 0.096),
                (y + 0.011, r + 0.021),
                (y - 0.117, r + 0.118),
                (lower - 0.012, r + 0.192),
            ],
            SHEET,
            MID,
            48,
        )
    g.box(-2.218, -2.218, 2.218, 2.218, 10.421, 13.119, PEDESTAL)
    g.box(-2.364, -2.364, 2.364, 2.364, 13.034, 13.244, LIME)
    lathe(
        g,
        0,
        0,
        [(13.21, 2.391), (13.53, 2.128), (13.78, 1.946), (14.231, 1.805)],
        MANTLE,
        FAR,
        24,
        True,
    )
    g.box(-1.442, -1.442, 1.442, 1.442, 14.078, 16.98, PEDESTAL)
    for r, lo, hi, mat in [
        (1.699, 14.113, 14.381, MANTLE),
        (1.546, 14.351, 14.493, LIME),
        (1.576, 16.771, 16.976, SHADE),
        (1.809, 16.951, 17.177, MARBLE),
        (1.648, 17.155, s["ring"], STONE),
    ]:
        g.box(-r, -r, r, r, lo, hi, mat, bottom=True)
    impacts = []
    for angle in FACES:
        p = frame(angle)
        block(g, p, -0.859, 0.859, 2.031, 4.977, water - 0.21, 11.169, COPING)
        block(g, p, -0.934, 0.934, 2.129, 5.076, 11.133, 11.324, MARBLE)
        start = sphinx(g, p)
        impacts.append(jet(g, start, p(0, 6.42, water - 0.022), 0.562, 0.146))
        for side in (-1, 1):
            jet(g, start, p(side * 0.217, 6.269, water - 0.025), 0.537, 0.043, CLOSE)
            # Cornucopias flanking the imperial eagle.
            pipe(
                g,
                [
                    p(side * u, v, h)
                    for u, v, h in [
                        (0.42, 1.455, 14.404),
                        (0.722, 1.707, 14.25),
                        (1.014, 1.812, 14.461),
                        (1.339, 1.79, 15.097),
                        (1.327, 1.601, 15.575),
                    ]
                ],
                [0.064, 0.113, 0.19, 0.253, 0.367],
                MANTLE,
                MID,
                8,
                True,
            )
            for i in range(5):
                bulb(
                    g,
                    p,
                    (
                        side * (1.346 + 0.132 * cos(1.7 * i)),
                        1.644 + 0.153 * sin(1.7 * i),
                        15.579 + i * 0.056,
                    ),
                    (0.128, 0.114, 0.135),
                    MARBLE,
                    CLOSE,
                )
            g.tri(
                p(0, 1.52, 15.867),
                p(0.846 * side, 1.51, 16.292),
                p(0.432 * side, 1.523, 15.472),
                MARBLE,
                MID,
            )
            for x in (0.12, 0.21, 0.30, 0.39, 0.48, 0.57):
                g.beam(
                    p(side * x, 1.544, 15.56),
                    p(side * x * 1.35, 1.563, 16.02 + x * 0.394),
                    0.055,
                    IVORY,
                    CLOSE,
                )
        bulb(g, p, (0, 1.571, 15.682), (0.229, 0.181, 0.393), LIME, MID)
        bulb(g, p, (0, 1.631, 16.084), (0.163, 0.16, 0.163), MARBLE, MID)
    water_plane(g, inner, water, np.round(impacts, 5), POOL)
    # Four virtues, shoulder to shoulder around the lower drum.
    lo = s["ring"]
    radius = s["radius"]
    lathe(
        g,
        0,
        0,
        [
            (lo - 0.04, 1.021),
            (lo + 0.429, 0.941),
            (lo + 2.656, 0.858),
            (lo + 2.897, radius + 0.067),
            (s["cap"] - 0.411, radius - 0.063),
            (s["cap"] - 0.251, 0.871),
            (s["cap"], 0.779),
        ],
        STONE,
        FAR,
        28,
        True,
    )
    for i, angle in enumerate(FACES):
        p = frame(angle)
        robed(
            g, p(0, 1.182, lo), 2.76, angle, "allegory", -1 if i % 2 else 1, reach=FAR
        )
        for sign in (-1, 1):
            pipe(
                g,
                [p(sign * 0.616, 1.143, lo + 1.903), p(sign * 0.839, 0.85, lo + 1.964)],
                0.078,
                MARBLE,
                MID,
                6,
            )
    for j, h in enumerate(np.linspace(lo + 2.899, s["cap"] - 0.591, 6)):
        r = radius + 0.081 - j * 0.024
        lathe(
            g,
            0,
            0,
            [
                (h - 0.112, r - 0.007),
                (h - 0.075, r + 0.069),
                (h + 0.129, r + 0.067),
                (h + 0.167, r - 0.007),
            ],
            WARM,
            FAR,
            28,
        )
        for dy in (-0.072, 0.122):
            lathe(
                g,
                0,
                0,
                [(h + dy - 0.017, r + 0.074), (h + dy + 0.017, r + 0.074)],
                GILT,
                MID,
                28,
            )
    for angle in np.linspace(0, tau, 15, endpoint=False):
        p = frame(angle)
        g.tri(
            p(0, 0.554, s["cap"] - 0.45),
            p(0.161, 0.702, s["cap"] + 0.054),
            p(-0.161, 0.702, s["cap"] + 0.054),
            GILT,
            MID,
        )
    # Survey the finial separately. Never let a nearby crown extend it.
    cap = s["cap"]
    bulb(g, frame(), (0, 0, cap + 0.139), (0.583, 0.583, 0.342), GILT, FAR, 16, 6)
    robed(
        g,
        (0, 0, cap + 0.377),
        (s["summit"] - cap - 0.377) / 1.07,
        0,
        "victory",
        reach=FAR,
    )


def grand_rond(g, place):
    """The circular forecourt fountain on the approach from Carrousel."""
    s = place.s
    path = s["path"]
    water = s["core_median"] + 0.062
    bowl, r = s["bowl"], s["radius"]
    inner = rim(
        g,
        place.basin.buffer(0.464, join_style="mitre"),
        0.629,
        water - 0.399,
        path + 0.219,
        STONE,
    )
    # The cup is a solid obstacle. Seven higher, unclassified returns do
    # not justify a taller pedestal. Fountain photographs show spray there.
    lathe(
        g,
        0,
        0,
        [
            (water - 0.091, 0.592),
            (water + 0.191, 0.492),
            (water + 0.274, 0.497),
            (water + 0.349, 0.306),
            (bowl - 0.38, 0.286),
            (bowl - 0.282, 0.606),
            (bowl - 0.127, r - 0.041),
            (bowl - 0.069, r + 0.045),
            (bowl, r),
        ],
        STONE,
        FAR,
        28,
        True,
    )
    plume(g, bowl, 3.722, 0.122, FAR)
    ends = [(0, 0)]
    for j, (x, z) in enumerate(circle((0, 0), 1, 18)):
        radius = 1.416 + 0.152 * cos(j * 2.761)
        ends.append(
            jet(
                g,
                (0.053 * x, 0.053 * z, bowl + 0.087),
                (radius * x, radius * z, water - 0.025),
                1.481 + 0.452 * sin(1.82 * j),
                0.025,
                MID,
            )
        )
    water_plane(g, inner, water, ends, POOL)
    rng = np.random.default_rng(1168)
    for i, angle in enumerate(np.linspace(0, tau, 28, endpoint=False)):
        if i % 7 not in (0, 1, 3, 4, 6):
            continue
        for da in (-0.03, 0.024):
            a = angle + da
            radius = 21.706 + rng.uniform(-0.248, 0.433)
            x, z = radius * cos(a), radius * sin(a)
            chair(
                g,
                x,
                z,
                place.height(x, z) - 0.014,
                a + pi * 0.5 + rng.uniform(-0.177, 0.323),
                rng.uniform(0.066, 0.181),
                (43, (61, 95, 58)),
            )
