"""The boulevard de Clichy cabaret and the two timber post mills on the hill."""

from math import cos, sin, pi
from itertools import pairwise
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles_mesh import FAR, MID, CLOSE, TRIM, STONE, WARM, LIME, plane
from paris_ordres import LEAD, side
from paris_eustache import arc
from paris_industrial import lathe
from paris_cite_letters import inscription
from paris_paroisses import CHALK, SLATE, ZINC, offset, course, balusters

RED = (0, (185, 24, 34))
DARK_RED = (43, (133, 24, 32))
NEON = (14, (244, 49, 46))
GOLD = (14, (220, 149, 67))
WHITE = (14, (220, 214, 188))
BULB = (14, (233, 216, 151))
BLUE = (0, (32, 62, 102))
HOT = (14, (164, 38, 53))
TIMBER = (0, (124, 83, 54))
WALNUT = (0, (78, 56, 48))
GRILLE = (43, (74, 84, 86))
GLASS = (34, (39, 55, 61), 5)


def lettering(g, f, words, h, size, d, material, reach=TRIM):
    inscription(g, lambda u, w, y: f(u, y, w), words, h, d, size, material, reach)


def wall_panel(g, f, a, b, h, t, mat, depth=0.12, lod=MID):
    g.quad(
        f(a, h, depth),
        f(b, h, depth),
        f(b, t, depth),
        f(a, t, depth),
        mat,
        lod,
        ((0, 0), (b - a, 0), (b - a, t - h), (0, t - h)),
    )


def windows(g, f, n, a, t, b, h):
    w = (t - a) / n
    for i in range(n):
        u = a + i * w
        wall_panel(g, f, u + 0.12, u + w - 0.12, b, h, GLASS, 0.09, FAR)
        for v in (u + 0.09, u + w - 0.09):
            g.beam(f(v, b, 0.16), f(v, h, 0.16), 0.14, GRILLE, MID)
    for y in (b, h - 0.74, h):
        course(g, f, a, t, y, 0.1, 0.19, GRILLE, MID)


def back(g, site, b, h):
    # Clip the backstage block to the measured outline of the theatre and
    # its three neighbours. No solid bounding rectangle inside the passages.
    f = Frame(*site["frame"])
    shape = sh.transform(sh.from_wkt(site["plots"]["2496154729"]), f.local)
    for i, (rect, y) in enumerate(
        [
            ((-19, -37, 32, -4.75), h["hall"]),
            ((-33, -68.07, 33.02, -37), h["cabaret"]),
            ((33.02, -68.07, 58, -32), h["annex"]),
            ((-33, -81, 35, -68.07), 57.94),
        ]
    ):
        for part in sh.get_parts(sh.intersection(shape, sh.box(*rect))):
            if part.area < 1:
                continue
            g.slab(part, y, ZINC)
            for p, q in pairwise(part.exterior.coords):
                g.wall(p, q, b - 3.04, y, STONE)
                if i:
                    g.beam((*p, y), (*q, y), 0.24, WARM, FAR)
    g.box(-8.47, -36.96, 9.81, -7.97, 45.68, h["shoulder"], WARM, cap=ZINC)
    g.box(-2.39, -72.19, 16.58, -66.32, 54.46, 64.68, WARM, cap=LEAD)
    for x in (-19.51, -12.24, -3.48, 5.75, 16.64, 24.8):
        g.box(
            x - 1.49,
            -57.2,
            x + 1.49,
            -43.1,
            h["cabaret"] - 0.07,
            h["cabaret"] + 0.77,
            GRILLE,
            cap=LEAD,
        )
        for u in (-1, 1):
            g.quad(
                (x + 1.51 * u, -57.19, h["cabaret"] + 0.77),
                (x + 1.51 * u, -43.1, h["cabaret"] + 0.77),
                (x, -43.1, h["cabaret"] + 1.64),
                (x, -57.19, h["cabaret"] + 1.64),
                GLASS,
            )
        for j in range(8):
            z = -57.19 + j * 2
            g.strips(
                [
                    (x - 1.53, z, h["cabaret"] + 0.76),
                    (x, z, h["cabaret"] + 1.65),
                    (x + 1.53, z, h["cabaret"] + 0.76),
                ],
                0.096,
                LIME,
                MID,
            )


def rouge(g, h, site):
    b = h["street"]
    back(g, site, b, h)
    # Terrace and underside of the deep marquee.
    g.box(-10.94, -4.79, 11.38, 6.69, b - 1.42, h["terrace"], WARM, cap=ZINC)
    f = side(6.69)
    windows(g, f, 10, -10.71, 11.22, b + 0.07, 39.75)
    for i in range(3):
        x = -9.81 + i * 6.92
        wall_panel(g, f, x, x + 5.52, 36.69, 39.45, RED, 0.28)
        # Three original cabaret panels, drawn as pleated fans and stars.
        x += 2.76
        for j in range(14):
            a = pi * (j / 14)
            q = pi * ((j + 1) / 14)
            g.tri(
                f(x, 36.81, 0.32),
                f(x + 2.55 * cos(a), 36.81 + 2.23 * sin(a), 0.32),
                f(x + 2.55 * cos(q), 36.81 + 2.23 * sin(q), 0.32),
                [HOT, GOLD, NEON, DARK_RED][(i + j) % 4],
                MID,
            )
        arc(g, f, x, 37.14, 1.04, 0.061, 0.41, WHITE, MID, 18)
    g.box(-11.11, 6.64, 11.63, 8.36, 39.73, 41.01, LIME, cap=LEAD, bottom=True)
    for j in range(109):
        u = -10.89 + j * 0.205
        g.beam((u, 6.69, 39.74), (u, 8.28, 39.74), 0.047, BULB, CLOSE)
        g.beam((u, 8.4, 39.74), (u, 8.4, 41.01), 0.059, CHALK, CLOSE)
    for y in (39.78, 40.92):
        course(g, side(8.36), -11.14, 11.59, y, 0.11, 0.14, BULB, MID)
    g.box(-8.71, 7.36, 8.71, 7.72, 41, 42.57, DARK_RED)
    lettering(g, side(7.72), "MOULIN ROUGE", 41.27, 0.254, 0.123, WHITE)
    for s in (-1, 1):
        for j in range(4):
            x = s * (0.87 + 2.64 * j)
            g.beam((x, 6.14, 42.99), (x, 7.55, 41.43), 0.12, GRILLE, MID)
        g.beam((s * 10.62, 7.81, b - 0.46), (s * 10.62, 7.81, 39.77), 0.36, GRILLE, FAR)
    balusters(g, side(6.35), -10.89, 10.96, h["terrace"], 0.67)
    # Projecting, semi-circular theatre entrance with its own crown.
    g.box(11.02, -14.01, 17.26, 4.91, b - 1, h["east"], CHALK, cap=ZINC)
    g.box(16.68, -5.75, 19.41, 4.77, b - 2, 49.34, STONE, cap=ZINC)
    tower = side(4.91)
    for i in range(3):
        windows(g, tower, 3, 11.4, 16.99, 44.88 + 2.68 * i, 47.02 + 2.68 * i)
    course(g, tower, 11, 17.22, 53.35, 0.39, 0.39)
    x, z = 15.12, 4.28
    lathe(
        g,
        x,
        z,
        [(b - 1, 4.08), (39.51, 4.08), (39.73, 4.42), (43.32, 4.42)],
        DARK_RED,
        FAR,
        48,
        True,
    )
    for y, r, t, material in (
        (39.26, 4.14, 0.28, NEON),
        (39.66, 4.46, 0.21, WHITE),
        (39.89, 4.49, 0.18, NEON),
        (40.31, 4.51, 0.13, GOLD),
        (43.27, 4.52, 0.17, NEON),
        (43.49, 4.56, 0.16, GOLD),
    ):
        lathe(g, x, z, [(y, r), (y + t, r)], material, MID, 48)

    def marquee(u, y, d=0):
        return x + (4.5 + d) * sin(u / 4.5), z + (4.5 + d) * cos(u / 4.5), y

    for j in range(-23, 24):
        u = j * 0.26
        g.beam(marquee(u, 40.36), marquee(u, 43.32), 0.072, HOT, MID)
    lettering(g, marquee, "MOULIN ROUGE", 40.91, 0.197, 0.133, NEON)
    lettering(g, marquee, "BAL", 43.89, 0.32, 0.113, GOLD)
    for j in range(-3, 4):
        u = j * 0.93
        wall_panel(g, marquee, u - 0.429, u + 0.429, b + 0.09, 39.18, GLASS, -0.318, FAR)
        g.beam(marquee(u - 0.459, b, -0.29), marquee(u - 0.459, 39.29, -0.29), 0.099, NEON, MID)
    # The moving spars are supplied by paris_moulin.hpp in the common
    # street mesh. The red casing, windows and axle are static obstacles.
    lathe(
        g,
        0,
        0,
        [(42.98, 3.55), (44.59, 3.36), (48.15, 3.06), (49.55, 3.27), (49.92, 3.55)],
        RED,
        FAR,
        48,
        True,
    )
    lathe(
        g,
        0,
        0,
        [(49.89, 3.78), (50.48, 3.47), (51.43, 2.77), (h["tower"], 0.19)],
        DARK_RED,
        FAR,
        48,
        True,
    )
    for y, r in ((43.2, 3.57), (44.27, 3.51), (48.29, 3.26), (49.69, 3.56), (50.02, 3.76)):
        lathe(g, 0, 0, [(y, r), (y + 0.14, r)], NEON, FAR, 48)
    for j in range(16):
        a = j * pi / 8

        def win(u, y, d=0):
            r = 3.36 - 0.082 * (y - 44.59) + d
            return r * sin(a) + u * cos(a), r * cos(a) - u * sin(a), y

        if j % 2 == 0:
            wall_panel(g, win, -0.45, 0.45, 45.34, 47.48, BULB, 0.08, FAR)
            for v in (-0.45, 0.0, 0.45):
                g.beam(win(v, 45.33, 0.16), win(v, 47.49, 0.16), 0.087, DARK_RED, MID)
            for v in (45.36, 46.47, 47.42):
                g.beam(win(-0.45, v, 0.17), win(0.45, v, 0.17), 0.092, DARK_RED, MID)
            g.strips(
                [win(-0.57, 47.69, 0.13), win(0, 48.08, 0.24), win(0.57, 47.69, 0.13)],
                0.116,
                WHITE,
                MID,
            )
        g.beam(
            (3.72 * sin(a), 3.72 * cos(a), 49.96),
            (0.31 * sin(a), 0.31 * cos(a), 52.83),
            0.071,
            HOT,
            MID,
        )
    g.beam((0, 0.93, 50.96), (0, 4.66, 50.96), 0.54, DARK_RED, FAR, 0.54, True)
    f = side(4.88)
    for i in range(24):
        a = pi * i / 12
        b1 = pi * (i + 1) / 12
        g.tri(
            f(0, 50.96),
            f(0.51 * cos(a), 50.96 + 0.51 * sin(a)),
            f(0.51 * cos(b1), 50.96 + 0.51 * sin(b1)),
            NEON,
            FAR,
        )
    arc(g, f, 0, 50.96, 0.52, 0.1, 0.063, WHITE, FAR, 24, True)


def timber_mill(g, axis, base, crest, blute):
    x, z, count, a, d, scatter = axis

    def p(u, v, h):
        return x + u * cos(a) - v * sin(a), z + v * cos(a) + u * sin(a), h

    back = -3.37 if blute else -3.1
    front = d - 0.72
    half = 2.24 if blute else 1.94
    b = base + (3.17 if blute else 1.69)
    t = crest - 1.6
    cols = (TIMBER, WALNUT) if blute else ((0, (142, 85, 50)), (0, (109, 70, 44)))
    for k in (-1, 1):
        for j in (-1, 1):
            g.beam(
                p(1.84 * k, 1.3 * j, base),
                p(0.21 * k, 0.23 * j, b + 1.41),
                0.41,
                WALNUT,
                FAR,
                0.39,
                True,
            )
            g.beam(
                p(1.9 * k, 1.31 * j, base), p(1.54 * k, 1.31 * j, b), 0.21, cols[0], FAR, 0.22, True
            )
    g.beam(p(0, 0, base), p(0, 0, b + 1.6), 0.81, TIMBER, FAR)
    for u, v in [(-half, -half), (half, half)]:
        g.beam(p(u, back - 0.28, b), p(v, front + 0.16, b), 0.29, WALNUT, FAR, 0.41, True)
    g.solid(
        [p(u, v, b)[:2] for u, v in [(-half, back), (half, back), (half, front), (-half, front)]],
        b,
        t,
        cols[0],
        bottom=True,
    )
    for s in (-1, 1):
        u = (half + 0.25) * s
        g.quad(
            p(u, back - 0.18, t),
            p(0, back - 0.18, crest),
            p(0, front + 0.19, crest),
            p(u, front + 0.19, t),
            SLATE,
        )
        v = front if s == 1 else back
        g.tri(p(-half, v, t), p(half, v, t), p(0, v, crest), cols[0])
        for i in range(1, 23):
            y = b + (t - b) * i / 23
            g.beam(p(u * 0.9, back, y), p(u * 0.9, front, y), 0.048, cols[1], CLOSE)
            g.beam(p(-half, v + s * 0.032, y), p(half, v + s * 0.032, y), 0.049, cols[1], CLOSE)
        for t0 in (back, front):
            g.beam(p(half * s, t0, b), p(half * s, t0, t), 0.169, cols[1], MID)
        g.beam(p(half * s, back - 0.08, t), p(half * s, front + 0.04, t), 0.158, cols[1], MID)
    if blute:
        # Long tail pole and ladder on the uphill side.
        g.beam(p(0, back, b + 0.36), p(0, -10.51, base - 0.29), 0.23, TIMBER, FAR, 0.27, True)
        for s in (-1, 1):
            g.beam(p(s * 0.62, back, b + 0.21), p(s * 0.62, -6.32, base - 0.48), 0.17, WALNUT, FAR)
        for i in range(10):
            v = back - (6.32 + back) * i / 10
            g.beam(p(-0.71, v, b - 0.33 * i), p(0.71, v, b - 0.33 * i), 0.28, TIMBER, MID, 0.12)
    hub = crest - (1.26 if blute else 1.33)
    g.beam(p(0, front - 0.22, hub), p(0, d + 0.25, hub), 0.45, WALNUT, FAR, 0.45, True)
    length = 7.6 if blute else 6.61
    rod = GRILLE if not blute else WALNUT
    for i in range(4):
        angle = i * pi / 2 + (0.824 if blute else 0.681)

        def spar(r, w=0):
            return p(r * cos(angle) - w * sin(angle), d, hub + r * sin(angle) + w * cos(angle))

        g.beam(spar(0), spar(length), 0.154, rod, FAR, 0.17, True)
        for w in (-0.58, 0.51):
            g.beam(spar(1.21, w), spar(length, w), 0.083, rod, FAR, 0.096, True)
        for j in range(15):
            r = 1.21 + j * (length - 1.21) / 14
            g.beam(spar(r, -0.61), spar(r, 0.55), 0.076, rod, FAR, 0.092, True)


def galette(g, h, site):
    b = h["street"]
    x, z = site["axes"][1][:2]
    base = site["controls"]["court_blute"][1]
    # The Radet stands above the eastern corner restaurant. The more
    # westerly Blute-fin has its own terrace, foundation and downhill rail.
    g.solid(
        [
            (-9.24, 2.7),
            (-4.84, 5.62),
            (-3.52, 4.36),
            (3.46, 4.38),
            (5.09, 5.34),
            (9.78, 1.58),
            (4.59, -5.24),
            (-4.59, -4.58),
        ],
        b - 2.27,
        85.16,
        STONE,
        cap=ZINC,
    )
    for u, v in [
        ((-9.24, 2.7), (-4.84, 5.62)),
        ((-3.52, 4.36), (3.46, 4.38)),
        ((5.09, 5.34), (9.78, 1.58)),
    ]:
        f, w = plane(u, v)
        windows(g, f, 4, 0, w, b + 0.04, 84.84)
        course(g, f, 0, w, 84.95, 0.32, 0.49, BLUE)
        g.quad(f(0, 84.38, 0.18), f(w, 84.38, 0.18), f(w, 83.84, 1.32), f(0, 83.84, 1.32), BLUE)
        course(g, f, 0, w, 85.54, 0.9, 0.26, (0, (68, 103, 54)))
        for j in range(16):
            p = f(j * w / 15, 85.1, 0.11)
            g.post(
                p[:2],
                w * 0.043,
                85.16,
                85.89 + (j % 3) * 0.117,
                (0, [(66, 97, 46), (83, 111, 52), (74, 104, 54)][j % 3]),
                CLOSE,
                6,
            )
    lettering(g, side(4.51), "MOULIN DE LA GALETTE", 84.54, 0.058, 0.18, CHALK)
    # Freestanding round arch over a walk-through entrance.
    from paris_ordres import vault

    for s in (-1, 1):
        g.box(-3.96 + 0.96 * s, 5.1, -3.66 + 0.96 * s, 5.98, b - 0.69, 83.0, CHALK)
    vault(g, offset(side(5.98), -3.81), 0, 83, 0.81, 0.92, 84.19, 0.88, CHALK)
    timber_mill(g, site["axes"][0], 85.15, h["radet"], False)
    lathe(
        g,
        x,
        z,
        [(base - 3.92, 4.28), (base + 0.11, 4.28), (base + 0.54, 3.98)],
        WARM,
        FAR,
        16,
        True,
    )
    timber_mill(g, site["axes"][1], base + 0.52, h["blute"], True)
    for j in range(19):
        u = x - 9 + j
        for h0 in (0.37, 1.06):
            if j:
                g.beam((u - 1, z + 8.23, base + h0), (u, z + 8.23, base + h0), 0.087, GRILLE, MID)
        g.beam((u, z + 8.23, base - 0.98), (u, z + 8.23, base + 1.17), 0.092, GRILLE, FAR)
    for j in range(6):
        u = x - 8.72 + j * 2.7
        g.box(u, z + 7.61, u + 2.7, z + 8.42, base - 3.49, base - 0.08, STONE, cap=LEAD)
