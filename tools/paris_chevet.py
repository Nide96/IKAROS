"""Notre-Dame. Fit a new eastern envelope to the existing resident stone core.

Work exclusively behind the crossing. Every component is attached to the
resident fabric in the frame used by paris_cathedrale. In particular, keep
the restored roof, far proxy, spire and west portal byte for byte.
"""

from math import cos, sin, pi
from itertools import pairwise
import numpy as np
from paris_auxerrois import glass
from paris_eustache import arc
from paris_eglises import BED, PALE
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, LIME
from paris_ordres import LEAD, SLATE
from paris_industrial import lathe

CENTRE = -43.41
PANE = (35, (66, 77, 91), 3)
GREY = (21, (179, 165, 146))


def ray(t, r):
    """Metres along the tangent, elevation, metres from the wall."""
    a, b = sin(t), -cos(t)
    return lambda v, y, d=0: ((r + d) * a - v * b, CENTRE + (r + d) * b + v * a, y)


def trefoil(g, f, x, y, r, n=5):
    """Small rose, with a circular stone ring around each petal."""
    for a, b in pairwise(np.linspace(0, 2 * pi, 19)):
        g.tri(
            f(x, y, 0.111),
            f(x + r * cos(a), y + r * sin(a), 0.111),
            f(x + r * cos(b), y + r * sin(b), 0.111),
            PANE,
            FAR,
            ((0.0, 0.0), (r * cos(a), r * sin(a)), (r * cos(b), r * sin(b))),
        )
    arc(g, f, x, y, r, 0.106, 0.27, LIME, MID, n=22, full=True)
    for t in np.arange(n) * 2 * pi / n:
        u = x + 0.61 * r * cos(t)
        v = y + 0.61 * r * sin(t)
        arc(g, f, u, v, r * 0.314, 0.072, 0.264, WARM, CLOSE, n=8, full=True)
        g.beam(f(x, y, 0.223), f(u, v, 0.223), 0.048, LIME, CLOSE)


def balusters(g, f, r, y):
    for h in (y, y + 0.89):
        g.beam(f(-r, h, 0.21), f(r, h, 0.21), 0.37, LIME, MID, 0.169, True)
    p = []
    for i, x in enumerate(np.linspace(-r, r, 15)):
        p.append(f(x, y + 0.13 + 0.61 * (i % 2), 0.201))
    g.strips(p, 0.117, STONE, CLOSE)


def buttress(g, t, b):
    f = ray(t, 0)

    # This spine encloses the old diagonal bar. The soffit is curved
    # towards the masonry on the long span and free below the crown.
    def section(k):
        r = 9.0 + 14.22 * k
        top = 36.73 - 12.78 * k
        depth = 0.95 + 2.35 * k**6 + 0.47 * (1 - k) ** 4
        return r, top, top - depth

    for p, q in pairwise(np.linspace(0, 1, 13)):
        r, t0, s0 = section(p)
        u, t1, s1 = section(q)
        for side in (-0.58, 0.58):
            g.quad(f(side, t0, r), f(side, t1, u), f(side, s1, u), f(side, s0, r), STONE)
            g.beam(f(side, s0, r), f(side, s1, u), 0.196, WARM, MID)
        g.quad(f(-0.58, s0, r), f(0.58, s0, r), f(0.58, s1, u), f(-0.58, s1, u), GREY)
        g.quad(f(-0.58, t0, r), f(0.58, t0, r), f(0.58, t1, u), f(-0.58, t1, u), PALE)
        g.beam(f(0, t0 + 0.014, r), f(0, t1 + 0.014, u), 1.42, LIME, MID, 0.21)
    # A second arch spans the aisle roof. It leaves the upper span open.
    for i, j in pairwise(np.linspace(0, 1, 8)):

        def link(k):
            return f(0, 30.64 - 7.18 * k - 1.11 * k * k, 9 + 10.87 * k)

        g.beam(link(i), link(j), 0.712, STONE, FAR, 0.817)
    # Stone coping and a cluster of small finials around the plain core.
    pier = ray(t, 22.94)

    def ring(x, z, y0, y1, m):
        loop = [pier(u, 0, v)[:2] for u, v in ((-x, -z), (x, -z), (x, z), (-x, z))]
        g.solid(loop, y0, y1, m, bottom=True)

    ring(1.37, 1.49, b - 0.86, b + 0.81, BED)
    for y in (11.54, 16.59, 21.13, 23.28, 24.83):
        ring(1.35, 1.41, y - 0.149, y + 0.134, WARM)
    ring(1.02, 1.16, 24.94, 27.23, STONE)
    ring(1.22, 1.31, 26.8, 27.39, LIME)
    x, z, _ = pier(0, 27.0)
    lathe(
        g, x, z, [(27.25, 1.27), (27.87, 1.08), (30.61, 0.39), (31.66, 0.074)], LIME, FAR, 8, True
    )
    for side in (-1, 1):
        for v in (-0.98, 0.97):
            x, z, _ = pier(0.93 * side, 26, v)
            lathe(
                g,
                x,
                z,
                [(25.11, 0.159), (27.5, 0.191), (27.64, 0.282), (29.27, 0.048)],
                WARM,
                MID,
                6,
                True,
            )
        g.beam(pier(0.72 * side, 11, 1.22), pier(0.72 * side, 21.17, 1.22), 0.29, PALE, MID)
    g.beam(pier(0, 23.47, 1.01), pier(0, 23.64, 2.52), 0.331, GREY, MID, 0.32, True)
    g.beam(f(0, 33.08, 9.08), f(0, 39.86, 9.08), 0.61, PALE, FAR)


def straight_bays(g, sign):
    """Continue the two levels along the existing straight choir bays."""

    def f(u, y, d=0):
        return sign * (20.26 + d), u, y

    def high(u, y, d=0):
        return sign * (9.03 + d), u, y

    for z in (-33.41, -25.41, -17.41):
        # The old buttress follows two straight diagonals from the pier.
        # Stone shoes thicken each joint without blocking the path between.
        for bottom, top in ((21.81, 31.9), (25.93, 37.88)):
            pts = []
            for k in range(10):
                a = k / 9
                x = 23.61 - 14.83 * a
                y = bottom + (top - bottom) * a
                pts.append((x * sign, z, y))
            for j, (p, q) in enumerate(pairwise(pts)):
                g.beam(p, q, 0.982, STONE, FAR, 1.52 if j in (0, 8) else 0.83)
                g.beam((*p[:2], p[2] + 0.48), (*q[:2], q[2] + 0.48), 1.08, LIME, MID, 0.195)
        g.beam(high(z, 26.26), high(z, 39.75), 0.7, STONE, FAR)
    for u, v in pairwise((-43.25, -33.41, -25.41, -17.41, -12.1)):
        z = (u + v) * 0.5
        a, c = sorted([20.09 * sign, 20.26 * sign])
        g.box(a, u, c, v, 7.36, 22.16, PALE, cap=LEAD)
        a, c = sorted([8.27 * sign, 9.03 * sign])
        g.box(a, u, c, v, 24.71, 39.73, PALE, cap=LEAD)
        for t in (-1, 1):
            glass(g, f, z + t * 1.31, 10.36, 19.36, 2.14, 1, PANE)
            glass(g, high, z + t * 0.934, 27.26, 35.0, 1.54, 1, PANE)
        trefoil(g, high, z, 36.78, 1.44, 6)
        g.beam(f(u, 21.64, 0.136), f(v, 21.64, 0.136), 0.52, LIME, FAR, 0.43)
        g.beam(high(u, 39.65, 0.116), high(v, 39.65, 0.116), 0.65, WARM, FAR, 0.367)
        balusters(g, lambda x, y, d: high(x + z, y, d), 0.47 * (v - u), 39.87)


def chevet(g, h):
    b = h["street"]
    for sign in (-1, 1):
        straight_bays(g, sign)
    for t in np.linspace(-pi / 2, pi / 2, 9):
        buttress(g, t, b)
    # Fit the chapel polygon to the eight resident sectors. These are
    # visual bays, not an inventory of altars inside the cathedral.
    for i in range(8):
        t = -pi / 2 + (i + 0.5) * pi / 8
        level = min(22.62, h["first"] - 4.91)
        r = 21.64 if i in (3, 4) else 21.48
        low = ray(t, r)
        face = ray(t, 9.09)
        half = r * np.tan(pi / 16)
        # Intersect the core along the two radial joints, away from the glass.
        rear = 18.41
        loop = [
            ray(w, dist)(0, 0)[:2]
            for w, dist in [
                (t - pi / 16, rear),
                (t - pi / 16, r / cos(pi / 16)),
                (t + pi / 16, r / cos(pi / 16)),
                (t + pi / 16, rear),
            ]
        ]
        g.solid(loop, b - 1.67, level, PALE, cap=LEAD)
        g.beam(low(-half, level, 0.123), low(half, level, 0.123), 0.72, WARM, FAR, 0.31)
        g.beam(low(-half, 10.48, 0.06), low(half, 10.48, 0.06), 0.46, BED, FAR, 0.31)
        for u in (-1.84, 1.84):
            glass(g, low, u, b + 2.93, 20.72, 2.88, 2, PANE)
            trefoil(g, low, u, 18.53, 0.809)
            g.strips(
                [low(u - 1.65, 19.01, 0.299), low(u, 22.03, 0.299), low(u + 1.65, 19.01, 0.299)],
                0.184,
                WARM,
                MID,
            )
        for u in (-3.54, 0, 3.54):
            g.beam(low(u, b + 0.12, 0.071), low(u, 21.76, 0.071), 0.369, LIME, FAR)
            g.beam(low(u, 19.1, 0.312), low(u, 22.71, 0.297), 0.251, WARM, MID)
        balusters(g, low, half, level + 0.109)
        # Ribbed skirt under the restored choir roof.
        for s in (-1, 1):
            g.beam(
                low(half * s, level + 0.17, -0.28), face(s * 1.78, 26.22, 0.19), 0.148, LEAD, FAR
            )
        g.quad(
            low(-half, level + 0.126, -0.17),
            low(half, level + 0.126, -0.17),
            face(1.78, 26.18),
            face(-1.78, 26.18),
            SLATE,
        )
        for y in (26.11, 39.2, 39.87):
            g.beam(face(-1.85, y, 0.16), face(1.85, y, 0.16), 0.49, LIME, FAR, 0.251, True)
        # Narrow paired lancets below the round opening of each bay.
        for s in (-1, 1):
            glass(g, face, 0.735 * s, 27.11, 34.49, 1.166, 1, PANE)
        trefoil(g, face, 0, 35.9, 1.37, 8)
        g.strips(
            [
                face(-1.66, 35.76, 0.174),
                face(-1.49, 36.69, 0.174),
                face(0, 38.71, 0.174),
                face(1.49, 36.69, 0.174),
                face(1.66, 35.76, 0.174),
            ],
            0.211,
            WARM,
            MID,
        )
        balusters(g, face, 1.79, 39.99)
        for u in (-1.7, 1.7):
            g.beam(face(u, 26.23, 0.19), face(u, 39.29, 0.19), 0.375, PALE, FAR)
