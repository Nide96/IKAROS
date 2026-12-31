"""XI town hall in its own orthogonal frame. U towards avenue Parmentier,
V towards the statue. Heights are in the simulator's IGN69 datum.
"""

from itertools import pairwise
from math import cos, hypot, pi, sin, tau

import numpy as np
import shapely as sh
from paris_cite_letters import inscription
from paris_halles_mesh import (
    CLOSE,
    FAR,
    LIME,
    MID,
    SHADE,
    SLATE,
    STONE,
    TRIM,
    WARM,
    Mesh,
    circle,
)
from paris_industrial import lathe
from paris_statues import block, bulb, frame, panel

FRONT = np.array([6576.1, -131.6])
R = np.array([[0.805, -0.593], [0.593, 0.805]]) / hypot(0.805, 0.593)


def world(p):
    return p @ R + FRONT


CREAM = (21, (217, 204, 182))
SOOT = (21, (139, 124, 101))
BASE = (21, (176, 159, 134))
IRON = (43, (39, 51, 52))
FRAME = (43, (70, 76, 80))
BRASS = (44, (204, 159, 72), 221)
COPPER = (44, (96, 130, 121))
LEAD = (43, (96, 103, 113))
NIGHT = (34, (60, 83, 91), 4)
DAY = (34, (99, 123, 130), 4)
SLATE2 = (10, (70, 78, 94), 128)


def ring(g, x, d, z, ri, ro, mat, n=24, half=False, reach=MID):
    arc = np.linspace(0, pi if half else tau, n + 1)

    def point(r, angle):
        return x + r * cos(angle), d, z + r * sin(angle)

    for a, b in pairwise(arc):
        if ri:
            g.quad(point(ri, a), point(ro, a), point(ro, b), point(ri, b), mat, reach)
        else:
            g.tri((x, d, z), point(ro, a), point(ro, b), mat, reach)


def mansard(g, outside, crease, ridge, ha, hb, hc):
    # All four roof planes meet on a closed hip, including the short returns.
    for a, b, y, z, m in (
        (outside, crease, ha, hb, SLATE2),
        (crease, ridge, hb, hc, SLATE),
    ):
        for i in range(4):
            j = (i + 1) % 4
            g.quad((*a[i], y), (*a[j], y), (*b[j], z), (*b[i], z), m)
            g.beam((*a[i], y), (*b[i], z), 0.14, LEAD, MID)
        g.strips([(*p, z + 0.04) for p in (*b, b[0])], 0.14, LEAD, MID)
    g.quad(*[(*p, hc) for p in ridge], SLATE)


def rect(front, back, near, far):
    return [(-near, front), (near, front), (far, back), (-far, back)]


def wing(g, a, b, count, outer=True):
    # Positive depth always faces the street or the internal courtyard.
    u, v = b[0] - a[0], b[1] - a[1]
    length = hypot(u, v)
    u, v = u / length, v / length

    def p(i, d, y):
        return a[0] + u * i - v * d, a[1] + v * i + u * d, y

    for lo, hi, d, mat in [
        (10.5, 12.25, 0.17, BASE),
        (12.25, 12.46, 0.23, LIME),
        (16.52, 16.75, 0.2, CREAM),
        (21.22, 21.58, 0.27, STONE),
        (26.53, 26.83, 0.21, LIME),
        (27.5, 27.87, 0.42, LIME),
    ]:
        block(g, p, 0, length, -0.05, d, lo, hi, mat, MID)
    for i in range(count):
        c = (i + 0.5) * length / count
        for j, (lo, hi) in enumerate(((12.72, 16.1), (17.12, 20.87), (21.89, 25.9))):
            w = 0.79 if not i in (0, count - 1) else 0.91
            panel(
                g, p, c - w - 0.15, c + w + 0.15, 0.04, lo - 0.12, hi + 0.18, SOOT, FAR
            )
            panel(
                g,
                p,
                c - w,
                c + w,
                0.075,
                lo,
                hi,
                NIGHT if j == 0 or i % 3 == 2 else DAY,
                FAR,
            )
            block(
                g,
                p,
                c - w - 0.26,
                c + w + 0.26,
                0,
                0.32,
                lo - 0.14,
                lo + 0.09,
                LIME,
                MID,
            )
            block(g, p, c - w - 0.18, c + w + 0.18, 0, 0.19, hi, hi + 0.17, LIME, MID)
            for x in (c - w, c + w):
                g.beam(p(x, 0.12, lo), p(x, 0.12, hi), 0.13, CREAM, MID)
            g.beam(p(c, 0.13, lo), p(c, 0.13, hi), 0.065, CREAM, CLOSE)
            g.beam(
                p(c - w, 0.13, hi - 0.87), p(c + w, 0.13, hi - 0.87), 0.075, LIME, CLOSE
            )
        if outer and (i % 4 == 0 or i == count - 1):
            block(g, p, max(0, c - 1.6), c - 1.18, 0, 0.13, 12.46, 27.50, STONE, MID)
    if outer:
        for i in range(count * 3):
            u0 = length * (i + 0.5) / (3 * count)
            block(g, p, u0 - 0.17, u0 + 0.17, 0.03, 0.35, 27.1, 27.49, WARM, CLOSE)


def arched(g, cx, bottom, spring, radius, depth, pane, trim, upper=False):
    for delta, r, stone in ((0.035, radius + 0.18, SOOT), (0.065, radius, pane)):
        g.wall(
            (cx - r, depth + delta), (cx + r, depth + delta), bottom, spring, stone, FAR
        )
        ring(g, cx, depth + delta, spring, 0, r, stone, 18, True, FAR)
    for r, w, d, mat in [
        (radius, 0.09, 0.095, IRON),
        (radius + 0.11, 0.13, 0.16, trim),
        (radius + 0.24, 0.08, 0.23, LIME),
    ]:
        ring(g, cx, depth + d, spring, r, r + w, mat, 18, True)
        for side in (-1, 1):
            x = cx + side * (r + w * 0.5)
            g.box(x - w * 0.5, depth, x + w * 0.5, depth + d, bottom, spring, mat, MID)
    g.box(
        cx - 0.18,
        depth + 0.07,
        cx + 0.18,
        depth + 0.38,
        spring + radius - 0.04,
        spring + radius + 0.43,
        CREAM,
        MID,
    )
    mat = CREAM if upper else FRAME
    for f in (-0.68, 0, 0.68):
        x = cx + radius * f
        g.beam(
            (x, depth + 0.118, bottom),
            (x, depth + 0.118, spring + radius * (1 - f * f) ** 0.5),
            0.084,
            mat,
            MID,
        )
    g.beam(
        (cx - radius, depth + 0.12, spring),
        (cx + radius, depth + 0.12, spring),
        0.12,
        mat,
        MID,
    )
    if not upper:
        for i in range(-10, 11):
            x = cx + radius * i / 11
            g.beam(
                (x, depth + 0.134, bottom),
                (x, depth + 0.134, bottom + 3.1),
                0.049,
                IRON,
                CLOSE,
            )
        for h in (0.18, 1.35, 2.95):
            g.beam(
                (cx - radius, depth + 0.14, bottom + h),
                (cx + radius, depth + 0.14, bottom + h),
                0.095,
                IRON,
                CLOSE,
            )


def clock(g):
    for k in (-1, 1):
        g.tri(
            (k * 1.58, 1.213, 32.01),
            (k * 3.958, 1.213, 28.13),
            (k * 1.58, 1.213, 28.13),
            STONE,
            FAR,
        )
    g.box(-1.85, -1.7, 1.85, 1.3, 29, 35.6, CREAM, FAR)
    g.box(-2.01, -1.81, 2.01, 1.46, 35.45, 35.72, LIME, FAR)
    g.tri((-2, 1.39, 35.7), (2, 1.39, 35.7), (0, 1.39, 36.69), WARM, FAR)
    g.strips(
        [(-2.22, 1.5, 35.58), (0, 1.5, 36.74), (2.22, 1.5, 35.58)], 0.2, CREAM, MID
    )
    ring(g, 0, 1.34, 33.75, 0, 1.32, SOOT, 28, False, FAR)
    ring(g, 0, 1.4, 33.75, 0, 1.13, (0, (242, 231, 207)), 28, False, FAR)
    ring(g, 0, 1.47, 33.75, 1.12, 1.19, BRASS, 28)
    for i in range(12):
        a = tau * i / 12
        g.beam(
            (0.85 * cos(a), 1.48, 33.75 + 0.85 * sin(a)),
            (1.05 * cos(a), 1.48, 33.75 + 1.05 * sin(a)),
            0.067,
            IRON,
            MID,
        )
    g.strips(
        [(-0.61, 1.49, 34.1), (0, 1.49, 33.75), (0.8, 1.49, 34.19)], 0.095, IRON, FAR
    )
    for a, b, y, m in [
        (3.1, 3.8, 28.17, BASE),
        (2.66, 3.12, 29.03, STONE),
        (1.86, 2.7, 30.85, WARM),
    ]:
        g.box(-a, -0.7, a, 1.3, y, y + 1.15, m)
        for side in (-1, 1):
            g.beam(
                (a * side, 1.33, y + 1), (b * side, 1.33, y - 0.08), 0.25, CREAM, MID
            )
    for k in (-1, 1):
        for i in range(8):
            a = 0.21 + i * 0.301
            u = k * (1.38 * sin(a) + 0.21)
            z = 30.25 + 1.717 * cos(a)
            g.beam((u, 1.341, z), (u + 0.254 * k, 1.626, z + 0.38), 0.182, LIME, CLOSE)
        g.beam((1.18 * k, 1.375, 29.03), (0.28 * k, 1.375, 28.46), 0.173, CREAM, MID)
    ring(g, 0, 1.5, 30.1, 0, 1.18, BASE)
    ring(g, 0, 1.56, 30.1, 0.93, 1.16, LIME)
    g.box(-0.55, 1.54, 0.55, 1.66, 29.59, 30.63, CREAM, MID)
    inscription(g, frame(), "XI", 29.92, 1.685, 0.086, SOOT, CLOSE)
    # Bell lantern. The highest return of the IGN point cloud is at 45.53 m.
    lathe(
        g,
        0,
        -8.7,
        [(35.3, 1.76), (37.72, 1.76), (38.12, 1.42), (38.35, 1.53), (38.63, 1.12)],
        LEAD,
        FAR,
        8,
        True,
    )
    lathe(g, 0, -8.7, [(38.53, 0.84), (40.65, 0.84), (41.53, 1.12)], IRON, FAR, 8, True)
    for x, z in circle((0, -8.7), 1.18, 8):
        g.post((x, z), 0.11, 38.44, 41.55, COPPER, FAR, 6)
    lathe(
        g,
        0,
        -8.7,
        [
            (41.4, 1.55),
            (41.75, 1.52),
            (42.12, 1.2),
            (42.8, 0.84),
            (43.32, 0.19),
            (43.5, 0.1),
        ],
        COPPER,
        FAR,
        12,
        True,
    )
    g.post((0, -8.7), 0.063, 43.32, 45.53, IRON, FAR, 6)


def flag(g, x, y, w, z):
    g.beam((x, z, y), (x, z + 1.04 * w, y + 2.7 * w), 0.063, IRON, MID)
    colors = ((0, (29, 61, 126)), (0, (246, 243, 231)), (0, (181, 43, 41)))

    def point(t, h):
        return (
            x + w * t * 2.15,
            z + w * (0.99 + 0.22 * sin(t * 8) - 0.25 * h),
            y + w * (2.57 - h * 1.52 - 0.51 * t + 0.07 * sin(8 * t)),
        )

    for j in range(12):
        a, b = j / 12, (j + 1) / 12
        g.quad(point(a, 0), point(a, 1), point(b, 1), point(b, 0), colors[j // 4], MID)


def facade(g):
    g.box(-8.14, -0.38, 8.14, 0.6, 10.36, 27.82, CREAM)
    for lo, hi, d, m in (
        (11.27, 11.67, 0.24, BASE),
        (12.2, 12.46, 0.25, STONE),
        (18.3, 18.43, 0.18, WARM),
        (18.7, 19, 0.49, LIME),
        (26.58, 26.93, 0.36, LIME),
        (27.53, 27.98, 0.59, CREAM),
    ):
        for a, b, v in ((-14.2, -8.16, 0), (-8.16, 8.16, 0.60), (8.16, 14.2, 0)):
            if a < 0 < b and hi < 18:
                continue
            g.box(a, v - 0.05, b, v + d, lo, hi, m, FAR)
    for i in range(41):
        x = (i - 20) * 0.69
        v = 0.6 if abs(x) < 8.1 else 0
        g.box(x - 0.133, v + 0.01, x + 0.133, v + 0.38, 27.15, 27.535, WARM, CLOSE)
    for side in (-1, 1):
        cx = 11.26 * side
        for y, h in ((12.5, 4.81), (20, 4.33)):
            g.wall((cx - 1.15, 0.034), (cx + 1.15, 0.034), y, y + h, NIGHT, FAR)
            for off in (-1, 1):
                g.box(
                    cx + off * 1.12 - 0.13,
                    0.018,
                    cx + off * 1.12 + 0.13,
                    0.24,
                    y - 0.1,
                    y + h + 0.09,
                    LIME,
                    MID,
                )
            for t in (0, h - 0.84, h):
                g.beam(
                    (cx - 1.18, 0.117, y + t),
                    (cx + 1.18, 0.117, y + t),
                    0.09,
                    CREAM,
                    MID,
                )
            g.beam((cx, 0.12, y), (cx, 0.12, y + h), 0.081, CREAM, MID)
            g.box(cx - 1.44, 0.02, cx + 1.44, 0.4, y - 0.18, y + 0.067, CREAM, MID)
        g.strips(
            [
                (cx - 1.61, 0.26, 24.6),
                (cx, 0.26, 25.36),
                (cx + 1.61, 0.26, 24.6),
                (cx - 1.61, 0.26, 24.6),
            ],
            0.19,
            CREAM,
            MID,
        )
        flag(g, cx, 19.5, 0.55, 0.3)
        for h in np.arange(12.88, 18.21, 0.51):
            for x1, x2 in ((9, 10), (12.52, 14)):
                g.wall((side * x1, 0.09), (side * x2, 0.09), h, h + 0.031, SHADE, CLOSE)
    for x, word in ((-5.21, "LIBERTE"), (0, "EGALITE"), (5.21, "FRATERNITE")):
        arched(g, x, 11.38, 15.87, 2.016, 0.604, NIGHT, STONE)
        arched(g, x, 19.45, 23.18, 1.41, 0.604, DAY, LIME, True)
        g.box(x - 1.97, 0.71, x + 1.97, 0.805, 14.64, 15.17, IRON, MID)
        inscription(g, frame(center=(x, 0, 0)), word, 14.79, 0.815, 0.061, BRASS, TRIM)
        g.strips(
            [
                (x - 2.02, 0.91, 25.08),
                (x, 0.91, 26.11),
                (x + 2.02, 0.91, 25.08),
                (x - 2.02, 0.91, 25.08),
            ],
            0.24,
            LIME,
            MID,
        )
        g.box(x - 1.74, 0.61, x + 1.74, 1.06, 19.41, 19.62, LIME, MID)
        for i in range(-6, 7):
            xx = x + i * 0.255
            g.post((xx, 0.924), 0.068, 19, 19.54, STONE, CLOSE, 5)
    for x in (-7.81, -2.61, 2.61, 7.81):
        lathe(
            g,
            x,
            0.8,
            [
                (18.91, 0.54),
                (19.22, 0.54),
                (19.48, 0.393),
                (24.81, 0.32),
                (25.05, 0.48),
                (25.42, 0.545),
            ],
            STONE,
            MID,
            10,
        )
        g.box(x - 0.62, 0.53, x + 0.62, 1.34, 25.37, 25.72, LIME, MID)
        for h in np.arange(11.9, 18.3, 0.52):
            g.wall((x - 0.27, 0.66), (x + 0.27, 0.66), h, h + 0.034, SHADE, CLOSE)
    g.box(-2.9, 0.8, 2.9, 1.81, 18.66, 19.07, LIME, MID, bottom=True)
    for x in (-2.19, 2.19):
        g.beam((x, 0.68, 17.87), (x, 1.61, 18.79), 0.39, STONE, MID)
    # Balustrade on the projecting central balcony.
    for j in range(-10, 11):
        u = j * 0.251
        lathe(
            g,
            u,
            1.568,
            [
                (19.05, 0.102),
                (19.17, 0.102),
                (19.25, 0.069),
                (19.36, 0.091),
                (19.57, 0.052),
                (19.65, 0.10),
            ],
            STONE,
            CLOSE,
            5,
        )
    g.box(-2.81, 1.41, 2.81, 1.746, 19.63, 19.824, CREAM, MID)
    for k in (-1, 1):
        u = k * 2.632
        g.box(u - 0.169, 0.748, u + 0.169, 1.692, 19.02, 19.75, LIME, MID)
        g.box(u - 0.2, 0.73, u + 0.2, 1.78, 19.6, 19.873, LIME, MID)
        for t in (1.0, 1.24):
            g.post((u, t), 0.094, 19.0, 19.644, WARM, CLOSE, 5)
        for i in range(-5, 6):
            a = 11.26 * k + 0.178 * i
            g.beam((a, 0.146, 12.598), (a, 0.146, 17.28), 0.04, FRAME, CLOSE)
        for z in (12.952, 14.978, 16.76):
            g.beam(
                (11.26 * k - 1.075, 0.152, z),
                (11.26 * k + 1.075, 0.152, z),
                0.052,
                IRON,
                CLOSE,
            )
        for u in (-7.81, -2.61, 2.61, 7.81):
            v = u + k * 0.283
            g.strips(
                [
                    (v, 0.983, 24.841),
                    (v + 0.137 * k, 1.173, 25.197),
                    (v + 0.177 * k, 1.185, 25.354),
                ],
                0.147,
                CREAM,
                CLOSE,
            )
            bulb(
                g,
                frame(),
                (v + 0.148 * k, 1.189, 25.317),
                (0.11, 0.119, 0.099),
                CREAM,
                CLOSE,
                6,
                3,
            )
    for u in (-5.21, 0, 5.21):
        for k in (-1, 1):
            # Two fans of three swept spokes below each keystone.
            for j in (1, 2, 3):
                a = j * pi / 8
                g.beam(
                    (u, 0.743, 15.87),
                    (u + k * 1.984 * cos(a), 0.743, 15.87 + 1.984 * sin(a)),
                    0.04,
                    FRAME,
                    CLOSE,
                )
            g.beam(
                (u + k * 0.75, 0.836, 25.125),
                (u + k * 0.374, 0.921, 25.395),
                0.085,
                STONE,
                CLOSE,
            )
        bulb(g, frame(), (u, 0.93, 25.437), (0.228, 0.124, 0.223), CREAM, CLOSE, 8, 4)
    flag(g, -0.45, 19.18, 1.04, 1.32)
    clock(g)


def build():
    g = Mesh(world)
    # IGN footprint 0240756132. Preserve the courtyard as an actual flyable void.
    a, b, c, d = rect(0, -55.2, 14.19, 24.86)
    e, f, h, j = rect(-17.88, -42.21, 9.58, 14.27)
    for loop in ([a, b, f, e], [b, c, h, f], [c, d, j, h], [d, a, e, j]):
        g.slab(sh.Polygon(loop), 27.7, STONE)
    for p, q, n, street in (
        (a, b, 0, True),
        (b, c, 14, True),
        (c, d, 12, True),
        (d, a, 14, True),
        (f, e, 5, False),
        (h, f, 6, False),
        (j, h, 7, False),
        (e, j, 6, False),
    ):
        g.wall(p, q, 9.38, 27.7, STONE)
        if n:
            wing(g, p, q, n, street)
    g.box(-6.39, -22.82, 6.39, -17.78, 10.25, 27.92, CREAM)
    wing(g, (6.39, -22.82), (-6.39, -22.82), 4, False)
    mansard(
        g,
        rect(0.41, -18.22, 14.63, 18.1),
        rect(-3.89, -14.53, 12.1, 14.76),
        rect(-7.3, -9.6, 10.4, 11.35),
        27.75,
        35.18,
        36.85,
    )
    mansard(
        g,
        rect(-41.94, -55.53, 22.58, 25.32),
        rect(-45.94, -51.81, 20.48, 21.84),
        rect(-47.78, -50.09, 18.57, 19.29),
        27.76,
        35.05,
        36.49,
    )
    for s in (-1, 1):

        def wingrect(v, z, w, x, s=s):
            return [(s * v, -13.6), (s * z, -13.6), (s * w, -46), (s * x, -46)]

        mansard(
            g,
            wingrect(8.61, 17.22, 23.4, 14.35),
            wingrect(11.87, 14.31, 20.2, 17.35),
            wingrect(12.79, 13.43, 19.49, 18.67),
            27.68,
            32.96,
            34.25,
        )
        for x, z, y in ((9.4, -3.8, 36.91), (11.3, -15.1, 37.25), (18.26, -48, 37.17)):
            g.box(s * x - 0.49, z - 1.08, s * x + 0.49, z + 1.08, 29.3, y, STONE)
            g.box(
                s * x - 0.62, z - 1.21, s * x + 0.62, z + 1.21, y - 0.18, y + 0.16, LIME
            )
        for z in np.arange(-18.4, -41.0, -4.9):
            x = s * (14.2 - z * 0.193)
            g.box(x - 0.74, z - 0.73, x + 0.74, z + 0.73, 27.98, 30.18, LEAD)
            g.box(x - 0.55, z - 0.83, x + 0.55, z + 0.83, 28.3, 29.88, NIGHT, MID)
    mansard(
        g,
        rect(-16.12, -23.25, 6.71, 6.71),
        rect(-17.4, -21.58, 5.51, 5.51),
        rect(-18.98, -19.94, 4.3, 4.3),
        27.77,
        32.06,
        34.44,
    )
    facade(g)
    return g
