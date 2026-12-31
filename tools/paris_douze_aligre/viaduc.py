"""Brick vaults, shopfronts and the elevated walk along avenue Daumesnil."""

import itertools
import random
from math import cos, pi, sin, sqrt

import numpy as np
from paris_cite_letters import inscription
from paris_halles_mesh import (
    CLOSE,
    FAR,
    IRON,
    LIME,
    MID,
    SHADE,
    STONE,
    TRIM,
    WARM,
    WOOD,
    Mesh,
)
from paris_statues import block, bulb, frame

ORIGIN = np.array([6270.87, 1095.43])
ROT = np.array([[0.803, 0.596], [-0.596, 0.803]]) / np.linalg.norm([0.803, 0.596])
START, END = -314.65, 581.76
WALK = 16.615
# Middle of the landing for each of the two dog-leg flights.
STAIRS = (-268.65, 189.48)
WIDTH = 4.94
GLAZED = (19, (64, 74, 78))
WALNUT = (0, (87, 52, 39))
STEEL = (43, (54, 71, 81))
DARK = (0, (35, 41, 38))
BURNT = (21, (143, 79, 63))
GREEN = (0, (26, 71, 59))
PATINA = (43, (53, 90, 81))
PALE = (0, (227, 215, 189))
PATH = (36, (195, 175, 148), 5)
MEADOW = (31, (119, 140, 69), 22)
YELLOW = (0, (241, 175, 84), 230)
CORNICE = (21, (233, 216, 185))
IVY = (31, (62, 109, 48), 23)
PINK = (0, (242, 139, 145))
# Cross streets keep their full, measured street clearances. Small shifts in
# span lengths reconcile the historic plan with the mapped pavement.
SECTIONS = (
    (-301.15, -262.15, 3),
    (-231.25, -145.39, 7),
    (-134.17, -16.43, 10),
    (0.33, 123.82, 10),
    (134.85, 195.55, 5),
    (231.36, 409.24, 15),
    (409.24, 421.55, 1),
    (421.55, 572.04, 13),
)
SHOPS = [
    "VERRE",
    "LUTHERIE",
    "PAPIER",
    "SCULPTURE",
    "BOIS",
    "ATELIER",
    "ORFEVRE",
    "CERAMIQUE",
    "CAFE",
    "CUIR",
    "DESSIN",
    "TISSAGE",
    "ENCADREMENT",
]


def place(p):
    return np.asarray(p) @ ROT + ORIGIN


def local(p):
    return (np.asarray(p) - ORIGIN) @ ROT.T


def brick(g, a, b, c, d, material):
    # Use the joint-filtered horizontal relief of the setts material at the
    # physical 22 by 7.5 cm course pitch in the vertical facade plane.
    uv = [(x * 1.2091, y * 2.2933) for x, z, y in (a, b, c, d)]
    g.quad(a, b, c, d, material, FAR, uv)


def turned(g, x, z, h, index, ink):
    # Revolved pieces, with an inset glaze in the mouth of each vessel.
    profile = [
        [(0.1, 0), (0.175, 0.148), (0.146, 0.351), (0.067, 0.443), (0.077, 0.523)],
        [(0.063, 0), (0.127, 0.099), (0.21, 0.368), (0.205, 0.401)],
        [(0.098, 0), (0.209, 0.162), (0.168, 0.247), (0.051, 0.344), (0.052, 0.621)],
        [(0.068, 0), (0.116, 0.059), (0.178, 0.151), (0.211, 0.296)],
    ][index % 4]
    ring = []
    for r, y in profile:
        pts = [
            (x + r * cos(a * pi / 4), z + r * sin(a * pi / 4), h + y) for a in range(8)
        ]
        if ring:
            for j in range(8):
                g.quad(ring[j - 1], ring[j], pts[j], pts[j - 1], ink, TRIM)
        ring = pts
    for j in range(8):
        g.tri(ring[j - 1], ring[j], (x, z, h + profile[-1][1] - 0.047), WALNUT, TRIM)


def emblem(g, x, r, y, spring, kind, index, z):
    # Pier-mounted blades viewed in profile when flying along Daumesnil.
    if index % 3 == 1:
        u = x + r + 0.775
        g.beam(
            (u, WIDTH - 0.11, y + 3.817),
            (u, WIDTH + 1.031, y + 3.817),
            0.051,
            DARK,
            CLOSE,
        )
        for t in (0.326, 0.862):
            g.beam(
                (u, WIDTH + t, y + 3.815), (u, WIDTH + t, y + 3.627), 0.037, DARK, TRIM
            )
        g.box(
            u - 0.036,
            WIDTH + 0.214,
            u + 0.036,
            WIDTH + 0.978,
            y + 2.712,
            y + 3.669,
            DARK,
            CLOSE,
        )
        for s in (-1, 1):
            t = u + s * 0.048
            g.wall(
                (t, WIDTH + 0.275),
                (t, WIDTH + 0.917),
                y + 2.777,
                y + 3.604,
                [WALNUT, GREEN, PATINA][(index // 3) % 3],
                CLOSE,
            )
            g.tri(
                (u + s * 0.058, WIDTH + 0.37, y + 3.421),
                (u + s * 0.058, WIDTH + 0.6, y + 2.971),
                (u + s * 0.058, WIDTH + 0.839, y + 3.421),
                PALE,
                CLOSE,
            )
            g.tri(
                (u + s * 0.069, WIDTH + 0.492, y + 3.455),
                (u + s * 0.069, WIDTH + 0.6, y + 3.172),
                (u + s * 0.069, WIDTH + 0.717, y + 3.455),
                DARK,
                CLOSE,
            )
        g.wall(
            (u - 0.22, WIDTH + 0.022),
            (u + 0.22, WIDTH + 0.022),
            y + 2.19,
            y + 2.67,
            (0, (29, 65, 112)),
            TRIM,
        )
    if kind == "LUTHERIE":
        # Cut-out cello hanging in front of the upper glass.
        H = spring + 0.423
        d = z + 0.25
        for sign in (-1, 1):
            l = [
                (0.137, 0.0),
                (0.34, 0.093),
                (0.43, 0.281),
                (0.391, 0.504),
                (0.245, 0.681),
                (0.202, 0.863),
                (0.292, 1.069),
                (0.323, 1.24),
                (0.238, 1.429),
                (0.047, 1.54),
            ]
            for (p, a), (q, b) in itertools.pairwise(l):
                g.quad(
                    (x, d, H + a),
                    (x + sign * p, d, H + a),
                    (x + sign * q, d, H + b),
                    (x, d, H + b),
                    (0, (180, 83, 27)),
                    CLOSE,
                )
            for j in range(2):
                u = x + sign * (0.074 + j * 0.049)
                g.beam(
                    (u, d + 0.016, H + 0.544),
                    (u + sign * 0.055, d + 0.016, H + 0.894),
                    0.041,
                    DARK,
                    CLOSE,
                )
        g.box(
            x - 0.078, d - 0.02, x + 0.078, d + 0.061, H + 1.09, H + 2.311, DARK, CLOSE
        )
        g.beam(
            (x, d, H + 2.28),
            (x, d, spring + (15.54 - spring) * 0.77),
            0.022,
            IRON,
            CLOSE,
        )
        for ang in (-1, 1):
            g.beam(
                (x + ang * 0.051, d + 0.067, H + 0.41),
                (x + ang * 0.036, d + 0.067, H + 2.199),
                0.012,
                PALE,
                TRIM,
            )
    elif kind == "CAFE":
        for side in (-1, 1):
            for i in (-1, 0, 1):
                u = x + side * 2.938 + i * 0.741
                h = spring - 0.676 - 0.17 * cos(3 * u)
                g.beam(
                    (u, z + 0.33, spring - 0.111), (u, z + 0.33, h), 0.018, DARK, TRIM
                )
                bulb(
                    g,
                    frame(),
                    (u, z + 0.34, h),
                    (0.171, 0.18, 0.172),
                    YELLOW,
                    CLOSE,
                    n=7,
                    m=3,
                )
    # Continuous curved projecting cap, shallower where it meets the stone.
    for j in range(6):
        a, b = 2 * j / 6 - 1, 2 * (j + 1) / 6 - 1
        l = x + r * a
        u = x + r * b
        p = z + 0.688 - 0.384 * a * a
        q = z + 0.688 - 0.384 * b * b
        H = spring + 0.259
        g.quad((l, z + 0.09, H), (u, z + 0.09, H), (u, q, H), (l, p, H), DARK, MID)
        g.wall((l, p), (u, q), H - 0.082, H, DARK, CLOSE)


def metal_shop(g, x, r, y, spring, kind, index, face):
    # A tall timber-framed tympanum at the back of the intrados.
    z = WIDTH - 0.94

    def ytop(u):
        return spring + sqrt(max(0, 1 - (u / r) ** 2)) * (15.54 - spring)

    g.wall((x - r, z), (x + r, z), 5.40, spring, GLAZED, FAR)
    for k in range(10):
        c = k * pi / 10
        d = c + pi / 10
        g.tri(
            (x + r * cos(c), z, ytop(r * cos(c))),
            (x + r * cos(d), z, ytop(r * cos(d))),
            (x, z, spring),
            GLAZED,
            FAR,
        )
    for j in range(-4, 5):
        u = (r - 0.055) * j / 4
        h = ytop(u) - 0.09
        if h > y + 0.16:
            g.box(
                x + u - 0.054,
                z - 0.02,
                x + u + 0.054,
                z + 0.114,
                y - 0.41,
                h,
                WALNUT,
                MID,
            )
    for h in (
        spring,
        spring + (15.54 - spring) * 0.38,
        spring + (15.54 - spring) * 0.77,
    ):
        w = r * sqrt(max(0, 1 - ((h - spring) / (15.54 - spring)) ** 2))
        g.wall(
            (x - w, z + 0.123), (x + w, z + 0.123), h - 0.059, h + 0.059, DARK, CLOSE
        )
    g.box(
        x - r,
        z - 0.13,
        x + r,
        z + 0.295,
        spring - 0.14,
        spring + 0.233,
        WALNUT,
        FAR,
        bottom=True,
    )
    g.wall(
        (x - r, z + 0.323), (x + r, z + 0.323), spring - 0.09, spring + 0.091, DARK, MID
    )
    # Recessed paired entrance leaves between the window plinths.
    for side in (-1, 1):
        a, b = sorted([x + side * 1.167, x + side * r])
        g.box(a, z - 0.02, b, z + 0.148, 5.63, y + 0.35, WALNUT, FAR)
        g.wall((a, z + 0.154), (b, z + 0.154), y + 0.24, y + 0.335, WOOD, CLOSE)
        for off in (0.046, 1.08):
            g.wall(
                (x + side * off - 0.044, z + 0.147),
                (x + side * off + 0.044, z + 0.147),
                y - 0.26,
                spring - 0.132,
                WALNUT,
                112,
            )
        g.beam(
            (x + side * 0.189, z + 0.174, y + 0.85),
            (x + side * 0.189, z + 0.174, y + 1.4),
            0.048,
            PALE,
            TRIM,
        )
        g.wall(
            (a + 0.18, z + 0.19),
            (b - 0.18, z + 0.19),
            y + 0.486,
            y + 1.98,
            (0, (56, 49, 40), 236 if (index + side) % 5 else 0),
            CLOSE,
        )
        g.wall(
            (a + 0.07, z + 0.21), (b - 0.09, z + 0.21), y + 0.42, y + 0.54, WOOD, CLOSE
        )
        # Individual windows show ceramics, timber bowls or coloured panels.
        for j in range(4):
            u = a + 0.24 + (b - a - 0.48) * (j + 0.5) / 4
            value = (index * 13 + 12 * j + side) % 23
            ink = [
                (0, (158, 93, 57)),
                (0, (100, 143, 148)),
                (0, (189, 147, 66)),
                PALE,
                (0, (195, 105, 73)),
            ][value % 5]
            h = y + 0.57 + 0.032 * value
            g.box(u - 0.299, z + 0.182, u + 0.299, z + 0.394, y + 0.49, h, WOOD, TRIM)
            if kind in ("CERAMIQUE", "VERRE", "SCULPTURE", "CAFE"):
                turned(
                    g,
                    u,
                    z + 0.333,
                    h,
                    index + j + int(side),
                    ink if kind != "CAFE" else PALE,
                )
            elif index % 3 == 0:
                g.post((u, z + 0.25), 0.168, h, h + 0.41, ink, TRIM, 7)
                g.post((u, z + 0.25), 0.095, h + 0.39, h + 0.53, ink, TRIM, 7)
            elif index % 3 == 1:
                g.wall(
                    (u - 0.198, z + 0.224),
                    (u + 0.198, z + 0.224),
                    h,
                    h + 0.53,
                    ink,
                    TRIM,
                )
            else:
                bulb(
                    g,
                    frame(),
                    (u, z + 0.29, h + 0.174),
                    (0.193, 0.168, 0.192),
                    ink,
                    TRIM,
                    n=5,
                    m=3,
                )
        g.wall(
            (a + 0.185, z + 0.268),
            (b - 0.185, z + 0.268),
            y + 1.949,
            y + 2.013,
            YELLOW,
            CLOSE,
        )
    emblem(g, x, r, y, spring, kind, index, z)
    # One marquee per shop, beneath the horizontal beam.
    if kind:
        g.box(
            x - 2.46,
            z + 0.21,
            x + 2.46,
            z + 0.34,
            spring - 0.35,
            spring + 0.173,
            DARK,
            MID,
        )
        inscription(g, face, kind, spring - 0.25, z + 0.363, 0.078, PALE, 78)


def vault(g, a, b, ground, index, passage=False):
    x = (a + b) * 0.5
    w = (b - a) * 0.5
    r = w - 0.889
    y = ground.height(*place((x, WIDTH)))
    assert 6.05 < y < 10.5
    spring = y + 2.873
    R = r + 0.476
    tan = 15.54 - spring
    material = (
        36,
        [(163, 82, 60), (173, 84, 59), (161, 78, 56), (177, 94, 66)][index % 4],
        6,
    )
    marble = [CORNICE, STONE, (21, (215, 203, 178)), LIME]
    is_stair = any(abs(x - s) < 0.05 for s in STAIRS)
    back = -WIDTH if passage else WIDTH - 0.94
    for sign in (-1, 1):
        l, u = sorted((x + sign * w, x + sign * r))
        brick(
            g,
            (l, WIDTH, 5.4),
            (u, WIDTH, 5.4),
            (u, WIDTH, spring),
            (l, WIDTH, spring),
            material,
        )
        g.wall((x + sign * r, back), (x + sign * r, WIDTH), 5.4, spring, SHADE, FAR)
        l, u = sorted((x + sign * w, x + sign * R))
        brick(
            g,
            (l, WIDTH, spring),
            (u, WIDTH, spring),
            (u, WIDTH, WALK - 0.235),
            (l, WIDTH, WALK - 0.235),
            material,
        )
        l, u = sorted((x + sign * R, x + sign * r))
        g.wall((l, WIDTH + 0.042), (u, WIDTH + 0.042), 5.4, spring, STONE, FAR)
        l, u = sorted((x + sign * (w - 0.004), x + sign * r))
        g.box(l, WIDTH - 0.016, u, WIDTH + 0.149, 5.49, y + 0.81, WARM, MID)
        g.box(l, WIDTH - 0.014, u, WIDTH + 0.221, y + 0.79, y + 0.962, CORNICE, MID)
        g.box(l, WIDTH - 0.051, u, WIDTH + 0.165, spring - 0.191, spring, STONE, MID)
        if passage:
            g.wall((l, -WIDTH), (u, -WIDTH), 5.4, spring, STONE, FAR)
            g.wall((l, -WIDTH), (u, -WIDTH), spring, WALK - 0.235, BURNT, FAR)
    for k in range(20):

        def curve(i, offset, depth=WIDTH):
            t = pi * i / 20
            return (x + cos(t) * (r + offset), depth, spring + sin(t) * (tan + offset))

        v, u = curve(k, 0.476), curve(k + 1, 0.476)
        brick(
            g, v, u, (u[0], WIDTH, WALK - 0.235), (v[0], WIDTH, WALK - 0.235), material
        )
        g.quad(
            curve(k, 0),
            curve(k + 1, 0),
            curve(k + 1, 0, back),
            curve(k, 0, back),
            SHADE if passage else WARM,
            FAR,
        )
        g.quad(curve(k, 0), curve(k + 1, 0), u, v, marble[(k * 7 + index) % 4], FAR)
        if k % 2 == 0:
            g.quad(
                curve(k, 0.402, WIDTH + 0.027),
                curve(k + 1, 0.402, WIDTH + 0.027),
                curve(k + 1, 0.496, WIDTH + 0.027),
                curve(k, 0.496, WIDTH + 0.027),
                CORNICE,
                CLOSE,
            )
        if passage:
            g.quad(
                curve(k, 0, back),
                curve(k + 1, 0, back),
                (u[0], back, WALK - 0.235),
                (v[0], back, WALK - 0.235),
                BURNT,
                FAR,
            )
        elif k % 2 == 0 and not is_stair:
            g.tri(
                curve(k, 0, back),
                curve(k + 1, 0, back),
                curve(k + 2, 0, back),
                GLAZED,
                FAR,
            )
    if not passage:
        g.wall((a, -WIDTH), (b, -WIDTH), 5.4, WALK - 0.235, BURNT, FAR)
        if is_stair:
            stairs(g, x, y, r)
        else:
            metal_shop(
                g,
                x,
                r,
                y,
                spring,
                SHOPS[(index * 5 + 2) % len(SHOPS)],
                index,
                frame(center=(x, 0, 0)),
            )
    else:
        inscription(
            g,
            frame(center=(x, 0, 0)),
            "PASSAGE HENNEL",
            16.073,
            WIDTH + 0.039,
            0.066,
            PALE,
            88,
        )
    # A cut keystone and the stone modillions casting shadows under the rim.
    g.box(
        x - 0.198, WIDTH - 0.055, x + 0.198, WIDTH + 0.124, 15.48, 16.08, CORNICE, MID
    )
    for t in np.linspace(a + 0.407, b - 0.407, round((b - a) / 0.817)):
        g.box(
            t - 0.135,
            WIDTH - 0.06,
            t + 0.135,
            WIDTH + 0.177,
            16.055,
            16.298,
            STONE,
            96,
            bottom=True,
        )


def stairs(g, x, y, r):
    # Two staircases through the thickness of the viaduct. The landing
    # turns 90 degrees, so neither flight cuts through the central footpath.
    floor = y - 0.081
    rise = (WALK - floor) / 54
    north = -4.31
    south = -1.94
    l = x - 8.5
    a = x - 1.16
    b = x + 1.16
    h = floor + 26 * rise
    g.wall((x - r, 4.0), (a, 4.0), 5.38, 11.67, WARM)
    g.wall((b, 4.0), (x + r, 4.0), 5.38, 11.67, WARM)
    g.wall((x - r, 4.0), (x + r, 4.0), 11.67, 15.77, WARM)
    for v in (-1, 1):
        g.box(
            x + 1.22 * v - 0.096,
            south,
            x + 1.22 * v + 0.096,
            4.097,
            5.51,
            16.33,
            SHADE,
            FAR,
        )
        g.beam(
            (x + 1.093 * v, 5.36, floor + 1.08),
            (x + 1.093 * v, south, h + 1.08),
            0.068,
            GREEN,
            MID,
        )
        g.beam(
            (x + 1.093 * v, 5.36, floor - 0.059),
            (x + 1.093 * v, 5.36, floor + 1.08),
            0.068,
            GREEN,
            MID,
        )
    for j in range(26):
        z = 5.36 - (5.36 - south) * j / 26
        z2 = 5.36 - (5.36 - south) * (j + 1) / 26
        top = floor + (j + 1) * rise
        g.quad((a, z, top), (b, z, top), (b, z2, top), (a, z2, top), STONE)
        g.wall((a, z), (b, z), top - rise, top, WARM)
    g.box(a, north, b, south, 5.44, h, WARM, FAR, cap=STONE)
    for j in range(28):
        u = a - (a - l) * j / 28
        u2 = a - (a - l) * (j + 1) / 28
        top = h + (j + 1) * rise
        g.quad(
            (u, north, top), (u, south, top), (u2, south, top), (u2, north, top), STONE
        )
        g.wall((u, south), (u, north), top - rise, top, WARM)
    for t in (north, south):
        g.wall((l, t), (a, t), 5.41, WALK, STONE)
        depth = t + (0.11 if t == north else -0.11)
        g.beam((a, depth, h + 1.07), (l, depth, WALK + 1.07), 0.063, GREEN, MID)
    g.wall((b, north), (b, south), 5.41, WALK, STONE)
    g.wall((l, north), (b, north), WALK - 0.245, WALK, SHADE)
    g.wall((a, south), (b, south), WALK - 0.245, WALK, SHADE)
    g.wall((l, north), (l, south), WALK - 0.245, WALK, SHADE)
    for z in [north, south]:
        for height in (0.31, 1.08):
            g.beam((l, z, WALK + height), (b, z, WALK + height), 0.074, GREEN, FAR)
        for u in np.linspace(l, b, 55):
            g.wall((u - 0.021, z), (u + 0.021, z), WALK, WALK + 1.075, GREEN, CLOSE)
        for u in np.linspace(l, b, 7):
            g.post((u, z), 0.052, WALK, WALK + 1.07, GREEN, MID, 5)
    for height in (0.31, 1.08):
        g.beam((b, north, WALK + height), (b, south, WALK + height), 0.074, GREEN, FAR)
    for z in np.linspace(north, south, 15):
        g.wall((b, z - 0.021), (b, z + 0.021), WALK, WALK + 1.078, GREEN, CLOSE)
    g.box(x - 2.56, 4.032, x + 2.56, 4.228, 11.85, 12.58, GREEN, FAR)
    inscription(
        g, frame(center=(x, 0, 0)), "COULEE VERTE", 12.042, 4.25, 0.079, PALE, 88
    )
    for z in (-0.38, 2.4):
        bulb(
            g,
            frame(),
            (a + 0.094, z, 12.93),
            (0.122, 0.175, 0.176),
            YELLOW,
            MID,
            n=6,
            m=3,
        )


def bridge(g, a, b):
    if b - a < 0.6:
        return
    for side in (-1, 1):
        z = side * WIDTH
        g.box(a, z - 0.1, b, z + 0.1, 15.17, WALK - 0.072, STEEL, FAR, bottom=True)
        for h in (15.19, 16.31, 17.58):
            g.box(a, z - 0.21, b, z + 0.21, h, h + 0.105, STEEL, MID, bottom=True)
        n = max(1, round((b - a) / 1.78))
        for j in range(n):
            u = a + (b - a) * j / n
            g.box(u - 0.052, z - 0.171, u + 0.052, z + 0.171, 15.21, 17.638, STEEL, MID)
            for k in range(7):
                m = u + (b - a) * (k + 0.5) / (7 * n)
                g.wall((m - 0.016, z), (m + 0.016, z), WALK, 17.65, IRON, 90)
    for k in range(1, round((b - a) / 2.86)):
        x = a + k * (b - a) / round((b - a) / 2.86)
        g.box(
            x - 0.17,
            -WIDTH,
            x + 0.17,
            WIDTH,
            15.32,
            WALK - 0.254,
            STEEL,
            CLOSE,
            bottom=True,
        )


def section(g, a, b, n, ground, start):
    for j in range(n):
        l = a + (b - a) * j / n
        u = a + (b - a) * (j + 1) / n
        vault(g, l, u, ground, start + j, a == 409.24)
    for x in (a, b):
        if x not in (409.24, 421.55):
            g.wall((x, -WIDTH), (x, WIDTH), 5.4, WALK - 0.235, WARM, FAR)
    for sign in (1, -1):
        z = sign * WIDTH
        g.box(
            a,
            z - 0.34,
            b,
            z + 0.34,
            WALK - 0.355,
            WALK - 0.085,
            STONE,
            FAR,
            bottom=True,
        )
        g.box(a, z - 0.244, b, z + 0.244, WALK - 0.112, WALK + 0.825, BURNT, FAR)
        g.box(
            a,
            z - 0.311,
            b,
            z + 0.311,
            WALK + 0.797,
            WALK + 0.944,
            LIME,
            MID,
            bottom=True,
        )


def rose(g, x, z, y, side, shade, scale=1.0):
    # A bent stem with two folded leaves and an uneven open corolla.
    u = x - 0.091 * scale
    v = z - side * 0.127 * scale
    c = (u, v, y)
    g.quad(
        (x - 0.013, z, y - 0.219),
        (x + 0.013, z, y - 0.204),
        (u + 0.016, v, y),
        (u - 0.014, v, y),
        GREEN,
        TRIM,
    )
    for dx in (-0.185, 0.198):
        g.quad(
            (x, z, y - 0.117),
            (x + dx * 0.5, v, y - 0.128),
            (x + dx, z, y - 0.021),
            (x + dx * 0.56, z, y - 0.048),
            shade,
            TRIM,
        )
    roses = [
        PINK,
        (0, (211, 85, 91)),
        (0, (245, 179, 164)),
        (0, (224, 129, 169)),
        (0, (188, 53, 85)),
        (0, (231, 190, 126)),
        PALE,
    ]
    blush = roses[int(31 + 4 * sin(2.7 * x) + 4 * cos(2.1 * y) + z * 3) % len(roses)]
    seed = (0, (244, 196, 131))
    turn = 0.34 + 0.65 * sin(17 * x + 12 * z + 9 * y)
    for k in range(6):
        a, b = k * pi / 3, (k + 1) * pi / 3
        r = (0.116 + 0.021 * cos(k * 8 + x)) * scale
        g.tri(
            c,
            (
                u + r * cos(a) * cos(turn),
                v - side * (0.048 + r * cos(a) * sin(turn)),
                y + r * sin(a),
            ),
            (
                u + r * cos(b) * cos(turn),
                v - side * (0.048 + r * cos(b) * sin(turn)),
                y + r * sin(b),
            ),
            blush if k != 1 else PINK,
            TRIM,
        )
    g.tri(
        (u - 0.027, v - side * 0.049, y - 0.026),
        (u + 0.036, v - side * 0.049, y - 0.026),
        (u, v - side * 0.051, y + 0.032),
        seed,
        TRIM,
    )


def hedge(g, x, v, y, side, h):
    # A different ridge and lateral growth for each shrub. The planter
    # edge remains independent of the dark lower branches.
    rng = random.Random(round(1000 * x) + side)
    rings = []
    for j in range(7):
        a = pi * (j + 0.22) / 6.44
        u = x - 1.742 * cos(a)
        z = v + rng.uniform(-0.058, 0.061)
        w = sin(a) * rng.uniform(0.638, 0.851)
        b = y + h * (0.12 + sin(a) * rng.uniform(0.679, 1.03))
        rings.append(
            [
                (u, z - side * w, WALK + 0.121),
                (u, z - side * (w + 0.025), b - rng.uniform(0.251, 0.393)),
                (u, z - side * 0.424 * w, b),
                (u, z + side * 0.56 * w, b - 0.057),
                (u, z + side * 0.82 * w, WALK + 0.122),
            ]
        )
    for p, q in itertools.pairwise(rings):
        for j in range(4):
            tone = (
                31,
                rng.choice(
                    [(62, 101, 49), (67, 106, 43), (68, 119, 53), (79, 119, 50)]
                ),
                23,
            )
            g.quad(p[j], p[j + 1], q[j + 1], q[j], tone, MID)
        # Young leaves break up the cut edge and catch the low sun.
        for j in range(3):
            u, z, y = p[1 + j % 2]
            s = rng.uniform(-0.29, 0.29)
            tint = rng.choice(
                [(0, (79, 115, 40)), (0, (86, 134, 48)), (0, (48, 91, 36))]
            )
            g.tri(
                (u, z, y - 0.083),
                (u + 0.2, z - side * 0.049, y - 0.151),
                (
                    u + s,
                    z - side * rng.uniform(0.08, 0.286),
                    y + rng.uniform(0.042, 0.217),
                ),
                tint,
                TRIM,
            )
    for p in (rings[0], rings[-1]):
        for j in (1, 2, 3):
            g.tri(p[0], p[j], p[j + 1], IVY, MID)


def trellis(g, x, run, rng):
    # Separate swept iron hoops. The 3.5 m central opening remains clear.
    a = 1.84
    flowers = random.Random(round(2367 * x) + 758)

    def curve(t, u):
        return (u, a * cos(t), WALK + 2.06 + 1.12 * sin(t))

    for edge in (x, x + run):
        for side in (-1, 1):
            # One lantern on each of the four terminal brackets.
            g.beam(
                (edge, side * 1.847, WALK + 1.691),
                (edge, side * 2.35, WALK + 2.538),
                0.064,
                GREEN,
                MID,
            )
            g.beam(
                (edge, side * 1.84, WALK + 2.03),
                (edge, side * 2.35, WALK + 2.55),
                0.055,
                GREEN,
                MID,
            )
            g.post(
                (edge, side * 2.35), 0.118, WALK + 2.496, WALK + 2.625, GREEN, MID, n=6
            )
            bulb(
                g,
                frame(),
                (edge, side * 2.35, WALK + 2.745),
                (0.186, 0.186, 0.194),
                YELLOW,
                MID,
                n=7,
                m=4,
            )
    for u in np.linspace(x, x + run, round(run / 2.5) + 1):
        path = (
            [(u, a, WALK)]
            + [curve(t, u) for t in np.linspace(0, pi, 13)]
            + [(u, -a, WALK)]
        )
        g.strips(path, 0.082, GREEN, FAR)
        for j in range(5):
            t = (j + 1) * pi / 6
            v, y = curve(t, u)[1:]
            g.beam(
                (u, v - 0.127, y - 0.159), (u, v + 0.112, y + 0.176), 0.039, IRON, CLOSE
            )
        for s in (-1, 1):
            for j in range(8):
                z = s * (a - rng.uniform(-0.19, 0.06))
                y = WALK + 0.67 + 0.207 * j
                bulb(g, frame(), (u, z, y), (0.316, 0.19, 0.207), IVY, CLOSE, n=5, m=3)
                if flowers.random() < 0.176:
                    continue
                rose(
                    g,
                    u - flowers.uniform(0.055, 0.191),
                    z - s * flowers.uniform(0.056, 0.117),
                    y + flowers.uniform(-0.09, 0.116),
                    s,
                    (0, (81, 124, 39)),
                    1.08 + 0.22 * sin(19 * y + x),
                )
            g.box(
                u - 0.29,
                s * a - 0.263,
                u + 0.29,
                s * a + 0.263,
                WALK,
                WALK + 0.276,
                WARM,
                MID,
            )
    for u in np.linspace(x + 0.13, x + run - 0.13, round(run / 0.341) + 1):
        for j in range(12):
            t = j * pi / 12
            g.quad(
                curve(t, u - 0.012),
                curve(t, u + 0.012),
                curve(t + pi / 12, u + 0.012),
                curve(t + pi / 12, u - 0.012),
                GREEN,
                TRIM,
            )
    for j in range(19):
        t = j * pi / 18
        g.beam(curve(t, x), curve(t, x + run), 0.034, PATINA, CLOSE)
    for s in (-1, 1):
        for j in range(5):
            y = WALK + 0.35 + j * 0.386
            g.beam((x, a * s, y), (x + run, a * s, y), 0.038, PATINA, CLOSE)
        for j in range(17):
            t = x + (j + 0.5) * run / 17.0
            z = s * (a + rng.uniform(-0.08, 0.32))
            y = WALK + 1.94 + rng.uniform(-0.11, 0.58)
            bulb(g, frame(), (t, z, y), (0.673, 0.259, 0.346), IVY, CLOSE, n=5, m=3)
            for op in (-0.166, 0.198):
                if flowers.random() < 0.2:
                    continue
                rose(
                    g,
                    t + op + flowers.uniform(-0.146, 0.113),
                    z - s * flowers.uniform(0.084, 0.179),
                    y + flowers.uniform(-0.084, 0.134),
                    s,
                    (0, (73, 117, 43)),
                    0.96 + 0.22 * sin(t * 24),
                )


def bench(g, x, side):
    c = frame(pi if side > 0 else 0, (x, side * 2.25, WALK))
    for j in (-0.8, 0.8):
        block(g, c, j - 0.081, j + 0.081, -0.28, 0.26, 0, 0.427, IRON, CLOSE)
        g.beam(c(j, -0.187, 0.08), c(j, -0.32, 0.94), 0.065, IRON, CLOSE)
    for j in range(3):
        z = j * 0.155 - 0.196
        block(g, c, -1.23, 1.23, z, z + 0.146, 0.4, 0.482, WOOD, CLOSE)
    for y in (0.63, 0.78):
        block(g, c, -1.23, 1.23, -0.33, -0.25, y, y + 0.13, WOOD, CLOSE)


def promenade(g):
    rng = random.Random(680224)
    # A continuous deck underneath the surface. Continuous soil strips stop
    # before bridge ends, leaving open lookouts across every street.
    edges = sorted(
        list(np.linspace(START, END, 181))
        + [v for u in STAIRS for v in (u - 8.5, u + 1.16)]
    )
    for a, b in itertools.pairwise(edges):
        for c, d in [(-WIDTH, -4.31), (-4.31, -1.94), (-1.94, WIDTH)]:
            if c == -4.31 and any(a >= x - 8.5 and b <= x + 1.16 for x in STAIRS):
                continue
            outline = [(a, c), (a, d), (b, d), (b, c)]
            g.quad(*[(x, z, WALK) for x, z in outline], PATH, FAR, uv=outline)
            g.quad(*[(x, z, WALK - 0.265) for x, z in reversed(outline)], WARM, FAR)
        for side in (-WIDTH, WIDTH):
            g.wall((a, side), (b, side), WALK - 0.265, WALK, SHADE, FAR)
    for x in (START, END):
        g.wall((x, -WIDTH), (x, WIDTH), WALK - 0.265, WALK, SHADE, FAR)

    for a, b, n in SECTIONS:
        for side in (-1, 1):
            z = side * 3.23
            spans = [(a, b)]
            for u in STAIRS:
                if a < u < b and side < 0:
                    spans = [(a, u - 8.5), (u + 1.16, b)]
            for left, right in spans:
                g.box(
                    left + 0.21,
                    z - 1.42,
                    right - 0.21,
                    z + 1.42,
                    WALK - 0.057,
                    WALK + 0.126,
                    STONE,
                    FAR,
                    cap=MEADOW,
                )
                g.box(
                    left + 0.173,
                    z - side * 1.426 - 0.06,
                    right - 0.173,
                    z - side * 1.426 + 0.06,
                    WALK - 0.02,
                    WALK + 0.157,
                    LIME,
                    CLOSE,
                )
            for j in range(round((b - a) / 2.6)):
                x = a + 1.46 + j * 2.6
                if side < 0 and any(u - 10.2 < x < u + 2.96 for u in STAIRS):
                    continue
                v = side * (4.08 + 0.063 * cos(0.5 * x))
                y = WALK + rng.uniform(0.31, 0.63)
                hedge(g, x, v, y, side, rng.uniform(0.487, 0.751))
                if rng.random() > 0.37:
                    tint = rng.choice(
                        [PINK, PALE, (0, (183, 57, 79)), (0, (192, 156, 194))]
                    )
                    for k in range(6):
                        u = x + rng.uniform(-1.04, 1.04)
                        z = v - rng.uniform(0.26, 0.55) * side
                        h = y + rng.uniform(0.135, 0.429)
                        # Crossed, folded sepals and leaves, never camera-facing sprites.
                        for dx, dz in ((0.119, 0.045), (-0.035, 0.112)):
                            g.quad(
                                (u - dx, z - dz, h + 0.065),
                                (u, z, h - 0.071),
                                (u + dx, z + dz, h + 0.087),
                                (u, z - side * 0.087, h + 0.096),
                                tint,
                                TRIM,
                            )
            for j in range(n):
                x = a + (j + 0.5) * (b - a) / n
                if side < 0 and any(u - 12.5 < x < u + 5.25 for u in STAIRS):
                    continue
                z = side * 1.95
                l = x - (b - a) / n * 0.24
                r = x + (b - a) / n * 0.24
                if j % 3 == 1:
                    g.box(
                        l, z - 0.14, r, z + 0.14, WALK + 0.11, WALK + 0.589, IVY, CLOSE
                    )
                elif (
                    j % 3 == 0
                    and b - a > 35
                    and not any(
                        l < x < r
                        for l, r in [
                            (-215, -191),
                            (-115, -82),
                            (139, 167),
                            (348, 370),
                            (521, 541),
                        ]
                    )
                ):
                    bench(g, x, side)
    for x, run in [
        (-209.0, 14.5),
        (-110.0, 17.5),
        (144.3, 17.6),
        (351.2, 15.8),
        (523.8, 14.7),
    ]:
        trellis(g, x, run, rng)


def viaduc(ground):
    g = Mesh(place)
    prior = START
    offset = 0
    for a, b, n in SECTIONS:
        bridge(g, prior, a)
        section(g, a, b, n, ground, offset)
        offset += n
        prior = b
    bridge(g, prior, END)
    promenade(g)
    return g
