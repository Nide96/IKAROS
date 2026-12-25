"""Galeries Lafayette. Two chamfers, recessed roof terrace and glass lantern."""

from itertools import pairwise
from math import cos, sin, pi
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles_mesh import FAR, MID, CLOSE, TRIM, STONE, WARM, LIME, plane, circle
from paris_paroisses import CHALK, ZINC, offset
from paris_quais import STEEL, PANEL, TEAL, band, glass_grid, pitch
from paris_ordres import RIB
from paris_montmartre import lettering
from paris_industrial import lathe

BEIGE = (21, (214, 193, 157))
SHAFT = (43, (77, 92, 87))
RUBY = (43, (142, 23, 34))
GOLD = (14, (244, 208, 151))
GREEN = (0, (70, 99, 55))
WALL = (34, (82, 102, 108), 5)
ROOF = (34, (95, 131, 129), 3)
DECK = (4, (178, 160, 131))


def facade(g, a, c, b, top, feature=None):
    f, w = plane(a, c)
    n = max(2, round(w / 4.2))
    h = w / n
    z = b + 5.23
    r = top - 3.23
    g.beam(f(0, z, 0.82), f(w, z, 0.82), 2.71, STEEL, FAR, 0.39)
    for i in range(n):
        u = (i + 0.5) * h
        glass_grid(g, f, u - h * 0.47, u + h * 0.47, b - 0.33, z - 0.25, 2, 2, WALL, SHAFT, 0.181)
        for j in range(4):
            floor = z + 1.23 + (r - z - 1.42) * j / 4
            height = (r - z - 1.42) / 4
            l = u - h * 0.336
            right = u + h * 0.336
            if j == 3:
                pitch(
                    g,
                    f,
                    u,
                    floor,
                    h * 0.336,
                    floor + height * 0.56,
                    height * 0.29,
                    WALL,
                    LIME,
                    4,
                    0.178,
                    MID,
                )
            else:
                band(g, f, l, right, floor, floor + height * 0.81, WALL, 0.177, FAR)
                band(g, f, u - 0.06, u + 0.06, floor, floor + height * 0.81, LIME, 0.246, CLOSE)
                band(
                    g,
                    f,
                    l,
                    right,
                    floor + height * 0.58,
                    floor + height * 0.58 + 0.12,
                    LIME,
                    0.283,
                    CLOSE,
                )
                band(
                    g,
                    f,
                    l - 0.17,
                    right + 0.17,
                    floor + height * 0.81,
                    floor + height * 0.81 + 0.25,
                    CHALK,
                    0.32,
                    MID,
                )
            if j == 2:
                for v in (0.23, 1.04):
                    g.beam(f(l, floor + v, 0.62), f(right, floor + v, 0.62), 0.1, STEEL, CLOSE)
                for k in range(7):
                    x = l + (right - l) * k / 6
                    g.beam(f(x, floor, 0.62), f(x, floor + 1.04, 0.62), 0.063, STEEL, TRIM)
        g.beam(f(u - h * 0.47, z + 0.31, 0.31), f(u - h * 0.47, r, 0.31), 0.35, CHALK, MID, 0.51)
        band(g, f, u - h * 0.31, u + h * 0.31, r + 0.89, top - 0.49, PANEL, 0.177, MID)
    for y, m in ((z + 1.0, LIME), (r - 0.21, LIME), (r + 0.54, CHALK), (top - 0.41, LIME)):
        g.beam(f(0.02, y, 0.25), f(w - 0.02, y, 0.25), 0.77, m, FAR, 0.34)
    if feature:
        q = offset(f, w * 0.5)
        band(g, q, -w * 0.5, w * 0.5, b + 3.33, b + 5.54, RUBY, 2.211, FAR)
        lettering(g, q, "GALERIES LAFAYETTE", b + 3.99, min(0.207, w / 99), 2.311, GOLD)
        if feature == "corner":
            for j, text in enumerate(("LAFAYETTE", "GALERIES")):
                y = top - 6.64 + j * 2.15
                band(g, q, -w * 0.477, w * 0.477, y - 0.33, y + 1.82, SHAFT, 0.86, FAR)
                lettering(g, q, text, y, w / 52, 1.012, GOLD)
            for s in (-1, 1):
                u = s * (w / 2 - 0.16)
                for i in range(3):
                    g.beam(
                        q(u + i * 0.146 * s, z + 1, 0.62),
                        q(u + i * 0.146 * s, r - 0.14, 0.62),
                        0.093,
                        BEIGE,
                        MID,
                    )


def lantern(g, x, z, b, t):
    # The upper metal and glass envelope, measured separately from the
    # lower stained glass dome suspended over the retail floors.
    rings = [
        (b - 0.14, 16.09),
        (b + 0.54, 16.09),
        (b + 1.64, 13.48),
        (b + 3.42, 9.74),
        (b + 4.78, 6.86),
        (b + 6.11, 4.42),
        (b + 6.58, 3.54),
        (t - 2.42, 3.15),
        (t - 1.95, 3.39),
        (t - 1.01, 2.91),
        (t - 0.41, 2.11),
        (t, 0.62),
    ]
    lathe(g, x, z, rings, ROOF, FAR, 72, True)
    for i in range(72):
        q = pi * i / 36

        def p(r, y):
            return x + cos(q) * r, z + sin(q) * r, y

        points = [p(r + 0.027, y + 0.076) for y, r in rings]
        g.strips(points[:7], 0.093, STEEL, MID)
        if i % 3 == 0:
            g.strips(points[6:], 0.12, TEAL, FAR)
        if i % 2 == 0:
            a = p(16.66, b - 0.09)
            c = p(16.66, b + 1.37)
            g.beam(a, c, 0.086, SHAFT, FAR)
    for y, r in (rings[1], rings[2], rings[3], rings[5], rings[8], (b + 1.38, 16.66)):
        loop = circle((x, z), r + 0.064, 72)
        g.strips([(*p, y + 0.12) for p in loop + [loop[0]]], 0.151, SHAFT, FAR)
    g.post((x, z), 0.164, t, t + 0.46, RIB, MID, 8)


def lafayette(g, h, site):
    f = Frame(*site["frame"])
    original = sh.transform(sh.union_all([sh.from_wkt(v) for v in site["plots"].values()]), f.local)
    shell = original.simplify(0.95)
    top = h["front"]
    b = h["street"]
    elevation = 38.52
    g.solid(list(shell.exterior.coords)[:-1], b - 2.74, top, BEIGE, FAR, ZINC)
    for a, c in pairwise(list(shell.exterior.coords)):
        # Plane projects to its left. Reverse an inward-facing edge.
        if sh.is_ccw(shell.exterior):
            a, c = c, a
        if sh.Point(a).distance(sh.Point(c)) < 6:
            continue
        feature = None
        if a[0] > 59 and c[0] > 59:
            feature = "corner"
        if min(a[1], c[1]) > 42 and abs(a[0] - c[0]) > 80:
            feature = "boulevard"
        facade(g, a, c, b, top, feature)
    set_back = shell.buffer(-2.87, join_style="mitre")
    g.solid(list(set_back.exterior.coords)[:-1], top - 0.17, elevation, STONE, FAR, DECK)
    for a, c in pairwise(list(set_back.exterior.coords)):
        if sh.is_ccw(set_back.exterior):
            a, c = c, a
        p, w = plane(a, c)
        if w < 1:
            continue
        for i in range(max(1, round(w / 3.3))):
            dw = w / max(1, round(w / 3.3))
            band(
                g,
                p,
                i * dw + 0.21,
                (i + 1) * dw - 0.21,
                top + 0.59,
                elevation - 0.43,
                PANEL,
                0.147,
                MID,
            )
        g.beam(p(0, elevation + 0.11, 0.13), p(w, elevation + 0.11, 0.13), 0.44, CHALK, FAR)
        g.beam(p(0, elevation + 1.11, 0.15), p(w, elevation + 1.11, 0.15), 0.089, STEEL, MID)
    for x0, z0, x1, z1, t in (
        (-48, -23, -29, 17, h["west"]),
        (-33, -35, 13, -24, h["north"] - 2.6),
        (-21, -27, 4, -8.17, h["north"]),
        (4.1, -32, 23, -9.2, h["flank"]),
        (16.0, -8.92, 36.0, -4.1, h["flank"] - 2.71),
        (-31, -8.0, -23.0, 17.0, h["terrace"] + 2.99),
        (16.21, 6.7, 22.0, 25.0, h["terrace"] + 0.45),
    ):
        g.box(x0, z0, x1, z1, elevation - 0.04, t, CHALK, FAR, ZINC)
        for sign in (-1, 1):
            p = lambda u, y, d=0: (u, z0 - d if sign < 0 else z1 + d, y)
            if t - elevation > 3.1:
                glass_grid(
                    g,
                    p,
                    x0 + 0.67,
                    x1 - 0.67,
                    elevation + 0.49,
                    t - 0.87,
                    max(2, round((x1 - x0) / 2.11)),
                    max(1, round((t - elevation) / 4)),
                    PANEL,
                    RIB,
                )
    for i in range(7):
        x = -38 + 10.51 * i
        z = 33.17 + 0.115 * x
        g.box(x - 4.3, z - 0.93, x + 4.3, z + 0.86, elevation, elevation + 0.56, WARM)
        g.box(
            x - 4.28, z - 0.83, x + 4.28, z + 0.79, elevation + 0.55, elevation + 1.19, GREEN, MID
        )
        for s in (-1, 1):
            g.post((x + s * 3.23, z), 0.074, elevation + 1.11, h["south"], STEEL, FAR, 6)
        g.box(
            x - 4.52,
            z - 2.06,
            x + 4.51,
            z + 2.06,
            h["south"] - 0.13,
            h["south"],
            LIME,
            FAR,
            CHALK,
            True,
        )
    lantern(g, -3.15, 10.76, elevation, h["lantern"])
