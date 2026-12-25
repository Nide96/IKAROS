"""Saint-Louis-en-l'Île. The public elevation and clock face the north aisle."""

from math import cos, sin, pi
from itertools import pairwise
from paris_halles_mesh import FAR, MID, CLOSE, TRIM, STONE, LIME, WARM, SHADE
from paris_industrial import lathe
from paris_ordres import STAINED, side, west, panel_door
from paris_eglises import roof, cross
from paris_eustache import arc, arch
from paris_paroisses import BRASS, CHALK, DARK, ZINC, basilica, aisle, walls, course


def perforated(g, x, z, b, t, r):
    """Octagonal masonry. Four faces carry actual holes, rims and reveals."""
    # Each strip of the spire has one round opening. Join the four corners
    # to the inner loop in angular order so no triangle crosses an opening.
    count = 8
    for j in range(count):
        a = j * pi / 4

        def v(h, w, d=0):
            rr = r * (t - h) / (t - b)
            return (x + cos(a) * (rr - d) - w * sin(a), z + sin(a) * (rr - d) + w * cos(a), h)

        def edge(h):
            return r * (t - h) / (t - b) * 0.41421356237

        stop = t - 0.39
        g.beam(v(b, edge(b)), v(stop, edge(stop)), 0.094, LIME, MID)
        if j % 2:
            g.quad(v(b, -edge(b)), v(b, edge(b)), v(stop, edge(stop)), v(stop, -edge(stop)), STONE)
            continue
        limits = [b + (t - b) * u for u in (0, 0.176, 0.33, 0.475, 0.601, 0.715, 0.811, 0.895)]
        for lo, hi in pairwise(limits):
            mid = (lo + hi) / 2
            radius = min(0.33 * (hi - lo), edge(mid) * 0.72)
            ring = []
            # With equal subdivisions on each side, the two outside
            # triangles at each corner have matching endpoints.
            for k in range(16):
                phi = -3 * pi / 4 + k * pi / 8
                u = cos(phi)
                q = sin(phi)
                f = 0.5 / max(abs(u), abs(q))
                h = mid + f * q * (hi - lo)
                h0 = mid + radius * q
                ring.append(
                    (
                        v(h, 2 * f * u * edge(h)),
                        v(h0, radius * u),
                        v(h0, radius * u, 0.13),
                        v(h, 2 * f * u * edge(h), 0.13),
                    )
                )
            for (p, q, w, f), (a1, b1, c1, d1) in pairwise(ring + ring[:1]):
                g.quad(p, q, b1, a1, CHALK)
                g.quad(q, w, c1, b1, SHADE)
                g.quad(f, d1, c1, w, WARM, MID)
        lo = limits[-1]
        g.quad(v(lo, -edge(lo)), v(lo, edge(lo)), v(stop, edge(stop)), v(stop, -edge(stop)), STONE)
    lathe(g, x, z, [(t - 0.41, 0.119), (t - 0.14, 0.036)], BRASS, FAR, 8, True)
    cross(g, x, z, t - 0.26, 1.08)


def hanging_clock(g, x, z, h):
    # The projecting wheel reads from both directions along the street.
    radius = 1.02
    for u in (-1, 1):
        for i in range(2):
            c = 0.92 - 1.6 * i
            g.beam(
                (x + 0.05 * u, z + 2, h + c * 1.72),
                (x + 0.05 * u, z - 0.82, h + c * 1.36),
                0.065,
                DARK,
                MID,
            )
            g.beam(
                (x + 0.05 * u, z + 1.9, h + c * 1.72),
                (x + 0.05 * u, z + 0.07, h + c * 0.46),
                0.065,
                DARK,
                CLOSE,
            )

        def f(w, y, d=0):
            return x + u * (0.084 + d), z + u * w, y

        verts = [(radius * cos(j * pi / 16), radius * sin(j * pi / 16)) for j in range(33)]
        for (a, b), (c, d) in pairwise(verts):
            g.tri(f(0, h), f(a, h + b), f(c, h + d), CHALK)
            if u == 1:
                g.quad(f(a, h + b), f(c, h + d), f(c, h + d, -0.168), f(a, h + b, -0.168), DARK)
        arc(g, f, 0, h, radius, 0.089, 0.057, DARK, MID, 32, True)
        for j in range(12):
            co, si = cos(j * pi / 6), sin(j * pi / 6)
            g.beam(
                f(0.78 * co, h + 0.78 * si, 0.06),
                f(0.94 * co, h + 0.94 * si, 0.06),
                0.048,
                DARK,
                CLOSE,
                0.062,
            )
        for a, b in [(-0.42, 0.34), (0.57, 0.48)]:
            g.beam(f(0, h, 0.08), f(a, h + b, 0.08), 0.068, DARK, MID)
        g.beam(f(0, h - 1.12, 0.04), f(0, h + 1.39, 0.04), 0.042, DARK, CLOSE)
        for a in (-1, 1):
            arc(g, f, 0.86, h + 0.74 * a, 0.36, 0.056, 0.043, DARK, TRIM, 12, True)


def louis(g, h):
    b = h["street"]
    basilica(g, 0.24, 32.57, 5.51, b, 29.03, h["ridge"], 5, 23.89, window=1.23)
    basilica(g, 32.46, 52.61, 8.1, b, 30.23, h["choir"], 4, 24.3, window=1.31)
    g.box(52.55, -13.06, 55.6, 12.41, b - 2, h["apse"], STONE, cap=ZINC)
    g.box(20.37, -8.25, 32.48, 10.8, b - 2, 28.28, WARM)
    roof(g, False, -8.38, 11.02, 6.21, 28.28, h["transept"], 26.31)
    g.box(0.26, 5.49, 23.89, 19.65, b - 2, 18.05, STONE)
    g.box(8.43, 19.45, 23.88, 22.26, b - 2, 17.92, STONE, cap=ZINC)
    roof(g, False, 4.59, 22.32, 4.93, 17.93, h["wing"], 12.42, ZINC)
    for s in (-1, 1):
        aisle(g, s, 31.89, 52.61, 8.09, 12.43, b, 21.81, 23.41, 4)
        g.beam((0.19, s * 5.58, 28.95), (30.61, s * 5.58, 28.95), 0.37, LIME, FAR)
    # The side portal, window bays and clock align with rue Saint-Louis.
    z = -13.38
    g.box(0.11, z, 32.61, -5.27, b - 2, 21.63, CHALK)
    g.quad((0, z, 21.63), (31.92, z, 21.63), (31.92, -5.42, 24.21), (0, -5.42, 24.21), ZINC)
    f = side(z)
    course(g, f, 0.14, 32.47, 21.57, 0.57, 0.45)
    course(g, f, 0.14, 32.47, 20.78, 0.26, 0.38, WARM)
    course(g, f, 0.14, 32.47, 9.3, 0.27, 0.25)
    for x in (11, 16.3, 21.6, 26.9):
        arch(g, f, x, b + 3.26, 17.75, 1.47, STAINED, divisions=3, rise=0.49, tracery=False)
        course(g, f, x - 1.84, x + 1.84, b + 3.18, 0.24, 0.31)
        for s in (-1, 1):
            g.beam(f(x + s * 1.71, b + 3, 0.15), f(x + s * 1.71, 17.86, 0.15), 0.19, LIME, MID)
        g.beam(f(x + 2.42, b, 0.26), f(x + 2.42, 20.74, 0.26), 0.146, DARK, MID)
    for u in (5.81, 30.68):
        panel_door(g, f, u, b + 0.15, 12.36, 1.74)
        for s in (-1, 1):
            g.box(u + s * 2.06 - 0.23, z - 0.47, u + s * 2.06 + 0.23, z, b, 15.59, LIME)
        course(g, f, u - 2.46, u + 2.46, 15.55, 0.37, 0.74)
        g.beam(f(u, 14, 0.32), f(u, 14.61, 0.32), 0.43, LIME, MID)
    # Narrow belfry and mouldings have clearances distinct from the nave.
    x, z = 1.86, -11.63
    g.box(x - 1.78, z - 1.81, x + 1.78, z + 1.81, b - 1, 29.18, STONE)
    for f in walls(x, z, 1.78, 1.81):
        for s in (-1, 1):
            g.beam(f(s * 1.59, 17.56, 0.12), f(s * 1.59, 28.87, 0.12), 0.34, LIME, MID)
        for y in (18.23, 22.34, 25.78, 28.43):
            course(g, f, -1.63, 1.63, y, 0.21, 0.23)
        arc(g, f, 0, 27.23, 0.67, 0.15, 0.25, LIME, MID, 20, True)
        for i in range(16):
            p = i * pi / 8
            q = p + pi / 8
            g.tri(
                f(0, 27.23, 0.1),
                f(0.67 * cos(p), 27.23 + 0.67 * sin(p), 0.1),
                f(0.67 * cos(q), 27.23 + 0.67 * sin(q), 0.1),
                DARK,
            )
        g.quad(
            f(-0.86, 23.52, 0.11),
            f(0.86, 23.52, 0.11),
            f(0.86, 25.01, 0.11),
            f(-0.86, 25.01, 0.11),
            SHADE,
        )
    for y, r, t in ((28.63, 1.99, 0.29), (28.92, 2.18, 0.33), (29.25, 2.04, 0.24)):
        g.box(x - r, z - r, x + r, z + r, y, y + t, LIME, FAR, bottom=True)
    perforated(g, x, z, 29.49, h["tower"], 1.75)
    hanging_clock(g, x, -15.27, 22.86)
    f = west(0.24)
    arch(g, f, 0, 19.58, 24.39, 2.74, STAINED, divisions=4)
    cross(g, 0.36, 0, h["ridge"] - 0.17, 1.58)
