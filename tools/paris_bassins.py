"""Two park basins with different plans, aprons, furniture and water features."""

import itertools
from math import atan2, cos, pi, sin, tau

import numpy as np
from paris_fontaines import POOL, chair, jet, rim
from paris_halles_mesh import (
    CLOSE,
    FAR,
    IRON,
    LIME,
    MID,
    SHADE,
    STONE,
    TRIM,
    WOOD,
    circle,
    sides,
)
from paris_industrial import lathe, loft, pipe
from paris_royal import arcades
from paris_statues import bulb, frame, head, robed
from paris_stravinsky import water_plane

CAP = (21, (190, 182, 163))
BRASS = (44, (148, 124, 78))
CHAIR = (43, (77, 112, 86))
SAGE = (43, (96, 131, 100))
HULL = (0, (87, 46, 24))
COTTON = (0, (240, 227, 188))
SAILS = [
    (0, c)
    for c in [
        (195, 54, 33),
        (244, 184, 39),
        (22, 98, 153),
        (83, 137, 104),
        (52, 56, 64),
        (226, 107, 51),
    ]
]
BLOSSOM = [
    (0, c) for c in [(231, 84, 55), (224, 167, 80), (255, 237, 199), (169, 102, 188)]
]
BOX = (31, (80, 111, 59), 23)
LEAVES = (31, (107, 135, 68), 23)


def sailing(g, x, z, water, angle, colour, scale):
    # A toy gaff-rigged boat, not a full-size yacht. The sheer and the
    # heel change from one model to the next without changing the waterline.
    f = frame(angle, (x, z, water), (scale,) * 3)
    heel = 0.074 * sin(x * 17)

    def p(i, j, h):
        return f(i, j + h * heel, h - j * heel)

    bow = [
        (-0.476, -0.114),
        (-0.143, -0.138),
        (0.188, -0.102),
        (0.563, 0),
        (0.188, 0.102),
        (-0.143, 0.138),
        (-0.476, 0.114),
    ]
    loops = [
        [p(i * r, j * r, y + (0.016 if i > 0.18 else 0)) for i, j in bow]
        for r, y in [(0.781, -0.061), (0.974, 0.018), (1, 0.076), (1.003, 0.109)]
    ]
    loft(g, loops[:3], HULL, FAR)
    loft(g, loops[2:], colour, FAR)
    for a, b in sides(loops[-1]):
        g.tri(p(0, 0, 0.117), a, b, WOOD, MID)
    for low, high, r in [
        ((0, 0, 0.082), (0, 0, 1.255), 0.014),
        ((0.034, 0, 0.207), (-0.559, 0.064, 0.238), 0.012),
        ((0, 0, 0.868), (-0.296, 0.057, 1.162), 0.009),
    ]:
        pipe(g, [p(*low), p(*high)], r, WOOD, FAR, 5)
    # Curved cotton, a contrasting jib and a small pennant.
    for sign, mat in [(-1, colour), (1, COTTON)]:

        def sail(t, s, sign=sign):
            width = (0.526 - 0.245 * s) if sign < 0 else 0.471 * (1 - 0.974 * s)
            height = (
                (0.229 + 0.66 * s + t * s * 0.257) if sign < 0 else 0.164 + 0.887 * s
            )
            return p(
                sign * (0.016 + t * width),
                0.147 * t * (1 - t) * sin(0.43 + 2 * s) + 0.06 * t,
                height,
            )

        for t in (0, 0.25, 0.5, 0.75):
            for s in (0, 0.333, 0.666):
                g.quad(
                    sail(t, s),
                    sail(t + 0.25, s),
                    sail(t + 0.25, s + 0.333),
                    sail(t, s + 0.333),
                    mat,
                    FAR,
                )
        pipe(g, [p(sign * 0.48, 0, 0.096), p(0, 0, 1.113)], 0.0045, IRON, TRIM, 4)
    g.tri(p(0, 0, 1.242), p(-0.197, 0.046, 1.216), p(0, 0, 1.158), SAILS[0], CLOSE)


def promenade(g, p, royal):
    # Place groups on the path side of the coping rather than on the
    # nominal circle that encloses an octagon. Keep two clear axes.
    rng = np.random.default_rng(1804)
    shore = p.basin.buffer(1.666, join_style="mitre").exterior
    for j in range(13 if royal else 28):
        t = (j + 0.21 + rng.uniform(-0.19, 0.25)) / (13 if royal else 28)
        a = shore.interpolate(t, normalized=True)
        if abs(a.x) < 2.66 or abs(a.y) < 2.87:
            continue
        yaw = atan2(a.x, -a.y)
        for i in range(1 + (j % 4 != 1)):
            x = a.x + 0.946 * i * cos(yaw)
            z = a.y + 0.946 * i * sin(yaw)
            chair(
                g,
                x,
                z,
                p.height(x, z) + 0.005,
                yaw + rng.uniform(-0.42, 0.42),
                rng.uniform(0.013, 0.142),
                SAGE if j % 3 else CHAIR,
            )


def bloom(g, f, u, v, h, angle, colour):
    # Separate cupped petals around a small disc. Keep these out of the
    # distant mesh so individual flowers cannot turn into flickering points.
    hub = f(u, v, h - 0.017)
    for t in np.arange(5) * tau / 5 + angle:
        x, z = cos(t), sin(t)
        r = 0.087 + 0.012 * sin(t * 4)
        tip = f(u + x * r, v + z * r, h + 0.022 + 0.025 * cos(t))
        p = f(u + x * 0.043 - z * 0.041, v + z * 0.043 + x * 0.041, h + 0.036)
        q = f(u + x * 0.043 + z * 0.041, v + z * 0.043 - x * 0.041, h + 0.027)
        g.tri(hub, p, tip, colour, TRIM)
        g.tri(hub, tip, q, colour, TRIM)
    g.tri(
        f(u - 0.026, v - 0.009, h + 0.01),
        f(u, v + 0.032, h + 0.017),
        f(u + 0.026, v - 0.018, h + 0.01),
        (0, (244, 181, 70)),
        TRIM,
    )
    g.tri(
        f(u - 0.014, v, h - 0.154),
        f(u, v, h),
        f(u + 0.013, v + 0.011, h - 0.146),
        LEAVES,
        TRIM,
    )


def borders(g, p):
    rng = np.random.default_rng(1898)
    for j, bed in enumerate(p.beds):
        # A clipped box border inside each curved or straight edge and
        # clusters of three-coloured planting, aligned with the real beds.
        line = bed.buffer(-0.63, join_style="mitre").exterior
        for a, b in itertools.pairwise(line.coords):
            fa = (*a, p.height(*a) + 0.137)
            fb = (*b, p.height(*b) + 0.137)
            g.beam(fa, fb, 0.576, BOX, FAR, 0.283, True)
        count = round(line.length / 0.999)
        row = bed.buffer(-1.32, join_style="mitre").exterior
        for i in range(count):
            if i % 16 in (0, 1):
                continue
            u, v = row.interpolate(i / count, normalized=True).coords[0]
            y = p.height(u, v)
            h = rng.uniform(0.244, 0.407)
            f = frame(i * 1.908, (u, v, y))
            bulb(g, f, (0, 0, h * 0.41), (0.422, 0.333, h * 0.484), LEAVES, CLOSE, 6, 3)
            for k in (-1, 0, 1):
                a = k * 0.155
                b = rng.uniform(-0.094, 0.143)
                t = h + rng.uniform(0.002, 0.064)
                colour = BLOSSOM[(i // 9 + j + (k == 0)) % 4]
                bloom(g, f, a, b, t, i + 2.17 * k, colour)
        # Classical urns on the axes of the two lateral parterres.
        x, z = bed.centroid.coords[0]
        if j < 2 and p.key == "royal":
            continue
        y = p.height(x, z)
        g.box(x - 0.666, z - 0.666, x + 0.666, z + 0.666, y - 0.372, y + 0.539, SHADE)
        g.box(x - 0.61, z - 0.61, x + 0.61, z + 0.61, y + 0.448, y + 1.079, STONE)
        lathe(
            g,
            x,
            z,
            [
                (y + 1.063, 0.59),
                (y + 1.196, 0.571),
                (y + 1.323, 0.259),
                (y + 1.598, 0.239),
                (y + 1.731, 0.529),
                (y + 1.952, 0.679),
                (y + 2.106, 0.596),
                (y + 2.17, 0.746),
            ],
            LIME,
            FAR,
            14,
            True,
        )


def vasque(g, s):
    """Enfants supportant une vasque. The 11 upper returns place the bowl.
    Figure poses, drapery and overflow are a separate photographic study.
    """
    x, z, r, top = s["cup"]
    water = s["water"]
    marble = (0, (228, 218, 191))
    drape = (0, (211, 198, 168))
    g.box(
        x - 0.793,
        z - 0.771,
        x + 0.793,
        z + 0.771,
        water - 0.44,
        water + 0.194,
        (21, (123, 107, 81)),
    )
    lathe(
        g,
        x,
        z,
        [
            (water + 0.186, 0.515),
            (water + 0.29, 0.459),
            (water + 0.348, 0.368),
            (water + 0.438, 0.182),
            (top - 0.43, 0.146),
            (top - 0.39, 0.311),
        ],
        STONE,
        FAR,
        16,
        True,
    )
    h = water + 0.331
    for i in range(3):
        p = frame(0.18 + i * tau / 3, (x, z, h))

        # The figures stand back to back with both hands against the lower lip.
        def tube(pts, rad, material=marble, reach=MID, p=p):
            pipe(g, [p(*a) for a in pts], rad, material, reach, 7)

        for side in (-1, 1):
            t = side * (1 if i % 2 else -1)
            tube(
                [
                    (0.089 * side, 0.233, 0.498),
                    (0.122 * side, 0.267 + 0.046 * t, 0.275),
                    (0.089 * side, 0.246 + 0.071 * t, 0.049),
                ],
                [0.098, 0.076, 0.049],
            )
            bulb(
                g,
                p,
                (0.091 * side, 0.276 + 0.073 * t, 0.043),
                (0.049, 0.096, 0.043),
                marble,
            )
            tube(
                [
                    (0.122 * side, 0.231, 0.898),
                    (0.242 * side, 0.222, 0.998),
                    (0.247 * side, 0.164, 1.165),
                    (0.202 * side, 0.162, top - h - 0.441),
                ],
                [0.081, 0.067, 0.061, 0.041],
            )
            bulb(
                g,
                p,
                (0.204 * side, 0.174, top - h - 0.43),
                (0.057, 0.061, 0.068),
                marble,
            )
        tube(
            [
                (0, 0.237, 0.379),
                (0.017, 0.244, 0.559),
                (0.011, 0.231, 0.744),
                (0, 0.224, 0.893),
                (0.019, 0.235, 0.981),
            ],
            [0.187, 0.171, 0.124, 0.171, 0.096],
            drape,
            FAR,
        )
        for off in (0.046, 0.126, 0.184):
            tube(
                [
                    (-0.15, 0.269, 0.408 + off),
                    (-0.082, 0.384, 0.434 + off),
                    (0.061, 0.384, 0.548 + off),
                    (0.134, 0.284, 0.571 + off),
                ],
                0.022,
                marble,
                TRIM,
            )
        head(g, p, 0.016, 0.259, 1.121, 0.139, marble, drape, MID)
    lathe(
        g,
        x,
        z,
        [
            (top - 0.502, 0.324),
            (top - 0.454, 0.479),
            (top - 0.386, 0.484),
            (top - 0.355, 0.436),
            (top - 0.153, 0.556),
            (top - 0.112, r),
            (top - 0.027, r + 0.015),
            (top, r - 0.02),
            (top - 0.026, r - 0.077),
            (top - 0.194, r - 0.179),
            (top - 0.211, 0.037),
        ],
        marble,
        FAR,
        24,
    )
    lathe(g, x, z, [(top - 0.215, 0.071), (top + 0.017, 0.035)], BRASS, MID, 8, True)
    for a, b in sides(circle((0, 0), r - 0.074, 24)):
        g.tri(
            (x, z, top - 0.041),
            (x + a[0], z + a[1], top - 0.041),
            (x + b[0], z + b[1], top - 0.041),
            POOL,
            MID,
            ((0, 0), a, b),
        )
    # A fifth ripple centre directly under the plinth also keeps the four
    # equidistant outflows from sharing a degenerate Voronoi vertex.
    ends = [(x, z)]
    for u, v in circle((0, 0), 1, 4, 0.372):
        lip = (x + u * r, z + v * r, top - 0.073)
        bulb(g, frame(), lip, (0.081, 0.081, 0.072), marble, CLOSE)
        ends.append(
            jet(
                g, lip, (x + u * 1.126, z + v * 1.126, water - 0.022), 0.527, 0.017, FAR
            )
        )
    lathe(
        g,
        x,
        z,
        [
            (top + 0.011, 0.019),
            (top + 0.88, 0.014),
            (top + 1.106, 0.037),
            (top + 1.286, 0.078),
        ],
        (30, (212, 224, 224), 2),
        FAR,
        9,
    )
    return ends


def palm(g, p, x, z, phi):
    # Square wooden orange-tree boxes. Palms stand on the broad diagonal
    # paths clear of the chairs, the walking loops and the waterline.
    soil = p.height(x, z)
    pots = (43, (79, 115, 91))
    stem = (0, (133, 98, 63))
    g.box(
        x - 0.747,
        z - 0.747,
        x + 0.747,
        z + 0.747,
        soil - 0.07,
        soil + 1.167,
        pots,
        cap=(0, (79, 60, 46)),
    )
    for y in (0.22, 0.688, 1.123):
        g.box(
            x - 0.79,
            z - 0.79,
            x + 0.79,
            z + 0.79,
            soil + y - 0.042,
            soil + y + 0.015,
            CHAIR,
            MID,
        )
    for a in (-1, 1):
        for b in (-1, 1):
            u, v = x + 0.696 * a, z + 0.696 * b
            g.box(
                u - 0.107,
                v - 0.107,
                u + 0.107,
                v + 0.107,
                soil - 0.09,
                soil + 1.244,
                CHAIR,
            )
            bulb(g, frame(), (u, v, soil + 1.281), (0.089, 0.089, 0.129), CHAIR, CLOSE)
    crown = soil + 5.46 + 0.47 * sin(phi)
    levels = np.linspace(soil + 1.112, crown, 24)
    lathe(
        g,
        x,
        z,
        [
            (y, 0.206 + 0.057 * sin(j * 0.27) + 0.031 * (j % 2))
            for j, y in enumerate(levels)
        ],
        stem,
        FAR,
        9,
    )
    # A folded rachis and individual blades at close range. At distance
    # a low-poly centre keeps the silhouette and preserves the gaps.
    for j in range(22):
        layer = j % 3
        f = frame(phi + j * 2.39996, (x, z, crown))
        extent = 2.92 - 0.653 * layer + 0.211 * sin(j * 9)
        rise = 2.92 + 1.33 * layer
        drop = 4.106 - 0.162 * layer
        blade = (0, [(66, 98, 54), (82, 126, 69), (105, 143, 69)][layer])

        def at(t, off=0, f=f, j=j, extent=extent, rise=rise, drop=drop):
            return f(
                extent * t + 0.067,
                off + 0.216 * t * t * sin(j),
                rise * t - drop * t * t - 0.406 * abs(off),
            )

        for a, b in itertools.pairwise(np.linspace(0, 1, 7)):
            for sign in (-1, 1):
                g.quad(
                    at(a),
                    at(a, sign * (0.063 + 0.096 * sin(pi * a))),
                    at(b, sign * (0.063 + 0.096 * sin(pi * b))),
                    at(b),
                    blade,
                    FAR,
                )
        for t in np.linspace(0.113, 0.941, 14):
            width = 0.106 + 0.344 * sin(t * pi)
            for sign in (-1, 1):
                g.tri(at(t), at(t + 0.083), at(t + 0.067, sign * width), blade, CLOSE)


def sprays(g, p, inner):
    s = p.s
    water = s["water"]
    if p.key == "luxembourg":
        water_plane(g, inner, water, np.round(vasque(g, s), 5), POOL)
        return
    dx, dz, r = *s["circle"][:2], 1.337
    lathe(
        g,
        dx,
        dz,
        [(water - 0.156, r), (water + 0.059, r * 0.92), (water + 0.135, r * 0.618)],
        CAP,
        FAR,
        20,
        True,
    )
    lathe(
        g, dx, dz, [(water + 0.128, 0.174), (water + 0.274, 0.13)], BRASS, MID, 10, True
    )

    def origin(q):
        return lambda u, v: (dx + q * u, dz + q * v)

    ends = [(dx, dz)]
    for j, (u, v) in enumerate(circle((0, 0), 1, 12)):
        start = (*origin(0.581)(u, v), water + 0.15)
        lathe(
            g,
            *start[:2],
            [(water + 0.127, 0.072), (water + 0.214, 0.052)],
            IRON,
            MID,
            6,
            True,
        )
        flight = origin(2.344 if j % 2 else 4.216)(u, v)
        ends.append(
            jet(
                g,
                start,
                (*flight, water - 0.033),
                (2.741 if j % 2 else 1.497),
                0.054,
                FAR,
            )
        )
    for i in (-1, 1):
        for j in (-1, 1):
            ends.append(
                jet(
                    g,
                    (dx + 0.137 * i, dz + 0.137 * j, water + 0.091),
                    (dx + 0.821 * i, dz + 0.823 * j, water - 0.012),
                    3.861,
                    0.042,
                )
            )
    # plume() is centred at the origin. Translate its few rings before
    # converting to world coordinates, retaining its original motion UVs.
    h = water + 0.254
    high = 5.263
    radius = 0.116
    lathe(
        g,
        dx,
        dz,
        [
            (h, radius),
            (h + 0.48 * high, 0.76 * radius),
            (h + 0.76 * high, 1.34 * radius),
            (h + high, 2.7 * radius),
        ],
        (30, (212, 224, 224), 2),
        FAR,
        11,
    )
    water_plane(g, inner, water, np.round(ends, 5), POOL)


def garden(g, p):
    s = p.s
    royal = p.key == "royal"
    water = s["water"]
    width = 0.767 if royal else 0.906
    lip = s["coping"] if royal else water + 0.492
    shape = p.basin.buffer(0.51, join_style="mitre")
    inner = rim(g, shape, width, water - 0.426, lip, CAP, 0.107)
    # Coping joints count from a common seam. Only the upper arris has a
    # fine score, not a second nearly coplanar ring.
    outside = shape.buffer(-0.135, join_style="mitre").exterior
    inside = inner.exterior
    for i in range(round(inside.length / 1.398)):
        a = outside.interpolate(i * 1.398 / inside.length, normalized=True).coords[0]
        b = inside.interpolate(i * 1.398 / inside.length, normalized=True).coords[0]
        g.beam((*a, lip + 0.007), (*b, lip + 0.007), 0.026, SHADE, CLOSE, 0.011)
    sprays(g, p, inner)
    promenade(g, p, royal)
    borders(g, p)
    if royal:
        arcades(g)
    else:
        boats = [
            (-16, 18, 0.38, 0, 1.09),
            (4.1, 23.5, -0.35, 2, 1.083),
            (12, 17, -2.36, 1, 0.97),
            (-11.6, 4.6, 0.59, 4, 1.11),
            (16.4, -5.7, 1.08, 0, 1.044),
            (10.2, -19.2, 0.23, 3, 0.97),
            (-6.5, -17.5, 2.81, 5, 1.087),
            (-18.5, -7, -0.491, 1, 1.12),
            (2, -9.6, -2.483, 2, 0.927),
        ]
        for x, z, a, c, scale in boats:
            sailing(g, x, z, water, a, SAILS[c], scale)
        for i in (-1, 1):
            for j in (-1, 1):
                palm(g, p, i * 26.981, j * 28.929, 0.891 * i + 1.127 * j)
                x, z = i * 22.87, j * 40.93
                y = p.height(x, z)
                g.box(
                    x - 0.624,
                    z - 0.621,
                    x + 0.624,
                    z + 0.621,
                    y - 0.08,
                    y + 0.293,
                    SHADE,
                )
                g.box(
                    x - 0.529,
                    z - 0.528,
                    x + 0.529,
                    z + 0.528,
                    y + 0.237,
                    y + 1.15,
                    STONE,
                )
                g.box(
                    x - 0.59, z - 0.587, x + 0.59, z + 0.587, y + 1.128, y + 1.318, LIME
                )
                robed(g, (x, z, y + 1.305), 1.857, atan2(x, -z), lean=i * j, reach=MID)
