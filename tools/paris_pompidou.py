"""Centre Georges Pompidou. Resident structure, rooftop plant and west circulation.

U increases towards rue Beaubourg. V runs from Rambuteau to Saint-Merri.
Landings, ties and plant heights are measured by paris_beaubourg_survey.
Hidden members and the partial Forum interior are inferred from photographs.
"""

import itertools
import math

import numpy as np
from paris_beaubourg_frame import centre
from paris_halles_mesh import CLOSE, FAR, MID
from paris_industrial import (
    BLACK,
    BLUE,
    CLEAR,
    DARK,
    GREEN,
    MESH,
    METAL,
    NAVY,
    RED,
    ROOF,
    SILVER,
    SKIN,
    STEEL,
    WHITE,
    WINDOW,
    YELLOW,
    Industrial,
    cowl,
    disc,
    lathe,
    loft,
    pipe,
)

BAY = 12.8
DOOR = 5.65
XW, XE = -22.68, 22.95


def gerberette(g, axis, v, y, sign):
    """Tapered cantilever with pin, saddle and fork at the tension rod."""
    stations = [(-1.5, 0.20), (-0.28, 0.51), (0.50, 0.48), (4.5, 0.19), (5.9, 0.12)]
    rings = []
    for offset, dy in stations:
        u = axis + sign * offset
        cy = y - 0.62 + offset * 0.05
        rings.append(
            [
                (u, v + d, cy + h)
                for d, h in ((-0.23, -dy), (0.23, -dy), (0.23, dy), (-0.23, dy))
            ]
        )
    loft(g, rings, WHITE, FAR, cap=True)
    pipe(
        g,
        [(axis, v - 0.62, y - 0.63), (axis, v + 0.62, y - 0.63)],
        0.215,
        STEEL,
        FAR,
        8,
        True,
    )


def structure(g, survey, near):
    # The west face is set back from the trusses. The centre of the base
    # is intentionally open. The glazed facade and doors have their own BVH.
    start = survey["first"]
    bays = [start + i * BAY for i in range(14)]
    end = bays[-1]
    levels = [p["floor"] for p in survey["landings"]] + [survey["ridge"]]
    eave = levels[-1]
    g.box(-7.12, start + 0.25, XE, end - 0.25, 5.25, 37.28, WINDOW, FAR, ROOF)
    for a, b in [(start + 0.25, bays[4]), (bays[8], end - 0.25)]:
        g.box(XW, a, -7.12, b, 5.32, 16.09, WINDOW, FAR, ROOF)
    g.box(XW, start + 0.25, -7.12, end - 0.25, 16.09, 37.28, WINDOW, FAR, ROOF, True)
    # Group contiguous bays at the same terrace height. The east galleries
    # rise above the three recessed sculpture courts.
    for i, j in [(0, 1), (1, 6), (6, 9), (9, 10), (10, 12), (12, 13)]:
        top = float(np.median(survey["terraces"][i:j]))
        a, b = bays[i] + (0.25 if not i else 0), bays[j] - (0.25 if j == 13 else 0)
        g.box(XW, a, -3.36, b, 37.28, top, WINDOW, FAR, ROOF)
        if top < 50 and near:
            g.box(XW + 0.05, a, XW + 0.31, b, top, top + 0.38, WHITE)
            for x in (-19.7, -8.2):
                g.box(x, a + 0.45, x + 0.15, b - 0.5, top, top + 0.1, STEEL)
    g.box(-3.36, start + 0.27, XE, end - 0.27, 37.28, eave, WINDOW, FAR, ROOF)
    for side, axis in [(-1, -23.48), (1, 24.52)]:
        rod = axis + side * 6.10
        inner = axis + side * 0.51
        for i, v in enumerate(bays):
            bottom = 5.4 if side < 0 and 1 <= i <= 10 else 8.67
            g.post(
                (axis, v), 0.435, bottom, eave + 0.33, SILVER, FAR, 10 if near else 6
            )
            g.post(
                (rod, v),
                0.112 if near else 0.166,
                bottom,
                eave + 0.67,
                SILVER,
                FAR,
                6 if near else 4,
            )
            if near:
                g.post((rod, v), 0.26, bottom, bottom + 0.86, STEEL, FAR)
                g.post((axis, v), 0.665, bottom, bottom + 0.53, WHITE, FAR)
            for y in levels[1:]:
                if near:
                    gerberette(g, axis, v, y, side)
                else:
                    g.beam(
                        (axis - side, v, y - 0.55),
                        (rod, v, y - 0.33),
                        0.52,
                        WHITE,
                        FAR,
                        0.43,
                    )
            if near:
                g.beam((inner, v, eave), (rod, v, eave), 0.26, WHITE, FAR, 0.33)
        for k, y in enumerate(levels):
            if k == 0 and side < 0:
                for a, b in [(start, bays[3]), (bays[9], end)]:
                    g.box(-28.9, a, -22.82, b, y - 0.32, y, STEEL, FAR, ROOF, True)
                continue
            g.beam((rod, start, y - 0.25), (rod, end, y - 0.25), 0.25, WHITE, FAR, 0.29)
            if k < 6 or side > 0:
                g.beam(
                    (axis, start, y - 0.12),
                    (axis, end, y - 0.12),
                    0.76,
                    STEEL,
                    FAR,
                    0.39,
                )
            if near and k in (1, 3, 5) and side < 0:
                g.box(
                    -28.89,
                    start + 0.42,
                    -23.83,
                    end - 0.42,
                    y - 0.27,
                    y,
                    STEEL,
                    FAR,
                    ROOF,
                    True,
                )
            if near and k in (2, 4, 6):
                g.beam((rod, start, y - 0.9), (rod, end, y - 0.9), 0.139, STEEL, FAR)
        for a, b in itertools.pairwise(bays):
            # Crosses span two levels. No continuous wall across the public entrance.
            for k in (0, 2, 4):
                if k == 0 and side < 0 and a >= bays[4] and b <= bays[8]:
                    continue
                for direction in (1, -1):
                    x = rod + 0.075 * direction
                    y0, y1 = levels[k] - 0.46, levels[k + 2] - 0.46
                    g.beam(
                        (x, a, y0 if direction > 0 else y1),
                        (x, b, y1 if direction > 0 else y0),
                        0.117 if near else 0.185,
                        WHITE,
                        FAR,
                    )
            if near and side < 0:
                for k in (1, 3, 5):
                    y = levels[k]
                    for s in range(4):
                        p = a + s * 3.2
                        g.beam(
                            (rod, p, y - 0.3),
                            (rod, p + 1.6, y - 1.11),
                            0.089,
                            WHITE,
                            FAR,
                        )
                        g.beam(
                            (rod, p + 1.6, y - 1.11),
                            (rod, p + 3.2, y - 0.3),
                            0.089,
                            WHITE,
                            FAR,
                        )
    # The short facades expose the full end truss and a row of verticals.
    for v, sgn in ((start, -1), (end, 1)):
        for y in levels[1:]:
            g.beam((-23.5, v, y - 0.25), (24.5, v, y - 0.25), 0.28, WHITE, FAR, 0.32)
            if near:
                g.beam((-23.5, v, y - 2.36), (24.5, v, y - 2.36), 0.245, WHITE, FAR)
                for j in range(20):
                    a = -23.5 + 2.4 * j
                    cy = y - 0.38 if j % 2 else y - 2.35
                    g.beam(
                        (a, v, cy), (a + 2.4, v, 2 * y - 2.73 - cy), 0.188, WHITE, FAR
                    )
        for j in range(11):
            a = -23.5 + j * 4.8
            g.beam(
                (a, v + 0.12 * sgn, 8.92), (a, v + 0.12 * sgn, eave), 0.119, STEEL, FAR
            )
    # Exposed strip of white steel which projects beyond the west terrace.
    for x in (-28.73, -25.72):
        g.beam((x, start, eave - 0.15), (x, end, eave - 0.15), 0.19, WHITE, FAR, 0.33)
    if near:
        for i in range(52):
            v = start + (i + 0.5) * 3.2
            g.beam(
                (-29.31, v, eave - 0.11),
                (-23.3, v, eave - 0.11),
                0.18,
                STEEL,
                FAR,
                0.15,
            )
    return bays, levels


def rooftop(g, bays, levels, survey, near):
    y = levels[-1]
    plant = survey["plant"]
    # Pairs of air handling banks connected by transverse trunks.
    for i in range(13):
        v = bays[i] + 6.4
        g.box(-2.87, v - 6.02, 13.43, v + 6.01, y - 0.11, plant, BLUE, FAR, BLUE)
        g.box(17.37, v - 5.92, 29.52, v + 5.9, y - 0.13, plant - 0.59, NAVY, FAR, BLUE)
        if near:
            for j in range(4):
                z = v + (j - 1.5) * 2.65
                g.box(
                    5.81,
                    z - 1.18,
                    12.15,
                    z + 1.18,
                    plant,
                    plant + 0.27,
                    NAVY,
                    FAR,
                    MESH,
                )
            for k in (-1, 1):
                g.box(
                    18,
                    v + k * 4.75 - 0.19,
                    29.84,
                    v + k * 4.75 + 0.19,
                    plant - 0.58,
                    plant + 0.64,
                    SILVER,
                )
                g.box(
                    -2.78,
                    v + k * 5.45 - 0.17,
                    12.97,
                    v + k * 5.45 + 0.17,
                    plant - 0.02,
                    plant + 0.28,
                    WHITE,
                )
        if i not in (0, 6, 9, 12):
            g.box(
                -2.6,
                v - 1.68,
                5.5,
                v + 1.67,
                plant - 0.03,
                plant + 1.81,
                NAVY,
                FAR,
                BLUE,
            )
    for u in (14.25, 16.24):
        g.box(
            u - 0.74,
            bays[0] + 1.27,
            u + 0.74,
            bays[-1] - 1.27,
            y - 0.05,
            plant + 1.93,
            BLUE,
            FAR,
            BLUE,
        )
    for j in range(1, 13):
        v = bays[j]
        if j % 2:
            g.box(
                0.3, v - 1.1, 16.3, v + 1.1, plant + 1.78, plant + 2.34, NAVY, FAR, BLUE
            )
            g.box(-3.46, v - 1.1, 0.35, v + 1.1, plant - 0.3, plant + 2.35, BLUE)
            if near:
                for x in (2.4, 6.15, 10.3, 14.4):
                    g.box(
                        x - 0.078,
                        v - 1.16,
                        x + 0.078,
                        v + 1.16,
                        plant + 1.68,
                        plant + 2.42,
                        STEEL,
                    )
        if j in (2, 3, 4, 5):
            g.box(-8.47, v - 1.8, -5.27, v + 3.82, y - 0.1, y + 3.63, STEEL, FAR, WHITE)
            if near:
                for u in (-21.42, -18.54, -15.66, -12.78):
                    g.box(
                        u,
                        v - 1.25,
                        u + 2.48,
                        v + 1.25,
                        y + 0.02,
                        y + 0.32,
                        STEEL,
                        MID,
                        WINDOW,
                    )
    # Cooling stacks have a base, a flared skirt and an open radial grille.
    for u, v, top, _ in survey["stacks"]:
        n = 22 if near else 10
        lathe(
            g,
            u,
            v,
            [
                (plant - 0.96, 5.42),
                (top - 4.53, 5.42),
                (top - 4.13, 4.46),
                (top - 3.1, 4.16),
            ],
            WHITE,
            FAR,
            n,
        )
        lathe(
            g,
            u,
            v,
            [
                (top - 3.11, 4.11),
                (top - 1.38, 2.95),
                (top - 0.23, 3.98),
                (top, 4.13),
                (top, 3.64),
                (top - 1.24, 2.77),
            ],
            SILVER,
            FAR,
            n,
        )
        disc(g, (u, v, top - 1.23), (0, 0, 1), 2.88, DARK, FAR, n)
        if near:
            lathe(g, u, v, [(top - 4.38, 5.45), (top - 4.18, 5.44)], NAVY, FAR, n)
            for a in range(12):
                angle = math.tau * a / 12
                c, s = math.cos(angle), math.sin(angle)
                g.beam(
                    (u + 0.42 * c, v + 0.42 * s, top - 1.13),
                    (u + 3.13 * c, v + 3.13 * s, top - 0.91),
                    0.26,
                    STEEL,
                    FAR,
                    0.07,
                )
            g.post((u, v), 0.65, top - 1.27, top - 0.72, STEEL, FAR, 10)
    # The sides do not end at the top gallery. Open courts have a
    # raised inner landing, and the outer steel carries a recessed gutter.
    h = survey["court_gallery"]
    g.box(-9.46, bays[6], -3.397, bays[9], 37.44, h, WINDOW, FAR, ROOF)
    g.box(-22.48, bays[9] - 2.78, -9.41, bays[9] - 0.08, 37.41, h, WINDOW, FAR, ROOF)
    for i in [0, 6, 7, 8, 9, 10, 11, 12, 13]:
        v = bays[i]
        g.beam((-23.06, v, y - 0.38), (-3.04, v, y - 0.38), 0.53, WHITE, FAR, 0.39)
        if i in (0, 6, 7, 8, 9, 12, 13):
            g.beam((-22.97, v, h - 0.43), (-3.19, v, h - 0.43), 0.69, WHITE, FAR, 0.44)
            g.beam((-22.97, v, h - 2.27), (-3.19, v, h - 2.27), 0.29, STEEL, FAR, 0.25)
            if near:
                for j in range(10):
                    u = -22.87 + 1.97 * j
                    a = h - (0.46 if j % 2 else 2.26)
                    g.beam(
                        (u, v, a), (u + 1.97, v, 2 * h - 2.72 - a), 0.167, WHITE, FAR
                    )
    for x, w in [(-29.79, 0.92), (-23.66, 0.92), (30.36, 1.66)]:
        top = survey["gutter"] - (0.43 if x == -23.66 else 0)
        g.beam(
            (x, bays[0], top - 0.16),
            (x, bays[-1], top - 0.16),
            w,
            STEEL,
            FAR,
            0.32,
            True,
        )
        g.beam(
            (x - 0.5 * w, bays[0], top),
            (x - 0.5 * w, bays[-1], top),
            0.118,
            WHITE,
            FAR,
            0.21,
        )
    # Pair of transverse air mains high over the central maintenance aisle.
    for j in (1, 3, 5, 6, 8, 10, 12):
        v = bays[j]
        for offset in (-1.68, 1.68):
            k = v + offset
            g.box(
                -5.09,
                k - 1.11,
                4.32,
                k + 1.11,
                plant + 0.64,
                plant + 3.06,
                BLUE,
                FAR,
                BLUE,
                True,
            )
            g.box(-5.12, k - 1.17, -2.36, k + 1.17, y - 0.04, plant + 2.86, NAVY, FAR)
            if near:
                for x in (-2.47, 0.38, 3.54):
                    g.box(
                        x - 0.078,
                        k - 1.16,
                        x + 0.078,
                        k + 1.16,
                        plant + 0.59,
                        plant + 3.15,
                        STEEL,
                    )
    # Seven measured heads above the two banks of lifts and pipework.
    for k, (x, z, u, v, top, _) in enumerate(survey["lift_heads"]):
        mat = YELLOW if k in (0, 5) else BLUE
        g.box(x, z, u, v, 50.34, top, mat, FAR, ROOF, True)
        if near:
            for a in (z + 0.18, v - 0.18):
                g.beam((u + 0.05, a, 50.24), (u + 0.05, a, top + 0.07), 0.134, STEEL)
            g.box(u + 0.01, z + 0.37, u + 0.07, v - 0.37, top - 2.09, top - 0.33, MESH)
            for h0 in np.arange(top - 2, top - 0.28, 0.203):
                g.beam(
                    (u + 0.12, z + 0.31, h0),
                    (u + 0.12, v - 0.31, h0),
                    0.057,
                    STEEL,
                    MID,
                    0.052,
                )
    # Piazza lift head.
    for x, z, w, d, h, mat in [
        (-25.65, -50.3, 5.92, 9.87, 57.96, RED),
    ]:
        g.box(x - w / 2, z - d / 2, x + w / 2, z + d / 2, 50.4, h, mat, FAR, ROOF)
        if near:
            for k in (-1, 1):
                g.box(
                    x - w / 2 - 0.06,
                    z + k * d * 0.46 - 0.09,
                    x + w / 2 + 0.06,
                    z + k * d * 0.46 + 0.09,
                    50.4,
                    h + 0.09,
                    STEEL,
                )


def services(g, bays, levels, near):
    # Beaubourg side. Six large blue air risers on alternate axes, smaller
    # feeds bend back towards the plant at staggered storeys. Hold the
    # sanitary manifolds and the lift towers clear of the staircases.
    n = 10 if near else 6
    for i, (l, r) in enumerate(itertools.pairwise(bays)):
        center = (l + r) / 2
        if i in (2, 9):
            u = 33.56
            for z in (center - 2.78, center - 0.98, center + 1.91):
                g.box(
                    u - 2.83, z - 0.79, u + 1.36, z + 0.77, 8.52, 51.25, RED, FAR, STEEL
                )
            for x in (31.22, 35.27):
                for v in (l + 1.6, r - 1.6):
                    g.beam((x, v, 8.56), (x, v, 53.42), 0.34, STEEL, FAR)
                for y in levels:
                    g.beam((x, l + 1.6, y), (x, r - 1.6, y), 0.25, WHITE, FAR)
                    if near and y < 49:
                        g.beam((x, l + 1.6, y), (x, r - 1.6, y + 7.0), 0.16, STEEL, FAR)
            continue
        if i in (1, 10):
            for k, mat in enumerate((YELLOW, GREEN, GREEN, NAVY, GREEN, GREEN, YELLOW)):
                v = l + 1.56 + k * 1.52
                pipe(
                    g,
                    [
                        (31.96, v, 8.55),
                        (31.96, v, 51.58),
                        (31.68, v, 52.4),
                        (30.75, v, 52.85),
                        (28.9, v, 52.85),
                    ],
                    0.53 if k in (0, 6) else 0.43,
                    mat,
                    FAR,
                    n,
                )
            for v in (l + 1.6, r - 1.55):
                g.beam((33.33, v, 8.42), (33.33, v, 54.3), 0.205, WHITE, FAR)
            for y in levels:
                g.beam((33.33, l + 0.78, y), (33.33, r - 0.78, y), 0.215, WHITE, FAR)
            continue
        # The pipes turn back into the building. A U profile with different
        # delivery heights leaves visible gaps behind the mechanical floor.
        for j in range(4 if near else 3):
            v = l + (j + 0.53) * BAY / (4 if near else 3)
            bottom = 9.85 + 7.0 * ((i * 3 + j) % 4)
            x = 28.74 if j % 2 else 29.26
            radius = 0.875 if j % 2 else 0.67
            if near:
                points = [(23.03, v, bottom), (x - 1.41, v, bottom)]
                for angle in np.linspace(0.27, math.pi / 2, 4):
                    points.append(
                        (
                            x - 1.41 + 1.41 * math.sin(angle),
                            v,
                            bottom + 1.41 - 1.41 * math.cos(angle),
                        )
                    )
                points.extend(
                    [
                        (x, v, 52.65),
                        (x - 0.26, v, 53.39),
                        (x - 1.06, v, 53.85),
                        (24.83, v, 53.85),
                    ]
                )
                pipe(g, points, radius, BLUE if j != 2 else NAVY, FAR, n)
                for y in (bottom + 2.35, 37.88, 51.49):
                    lathe(
                        g,
                        x,
                        v,
                        [(y - 0.10, radius + 0.071), (y + 0.10, radius + 0.071)],
                        STEEL,
                        FAR,
                        n,
                    )
            else:
                g.box(
                    x - radius,
                    v - radius,
                    x + radius,
                    v + radius,
                    bottom,
                    53.58,
                    BLUE,
                    FAR,
                    BLUE,
                    True,
                )
        if i % 2 == 0 and near:
            for j in (0, 1):
                u = 26.42 + j * 1.10
                g.post((u, r - 1.93), 0.32, 9.0, 52.0, GREEN if j else YELLOW, FAR)
    for v in (-78.78, -75.5, -72.22, 73.64, 76.94, 80.24):
        cowl(g, 30.89, v, 8.8, 1.35, 9.47, 0, FAR)
    # Continuous fire escape to the street, alternating directions.
    for j in (3, 6, 11):
        z = bays[j] + 6.4
        for k in range(6):
            h = levels[k]
            sign = 1 if k % 2 else -1
            g.box(24.61, z - 5.8, 27.23, z + 5.8, h - 0.23, h, STEEL, FAR, ROOF, True)
            g.beam(
                (26, z - 4.9 * sign, h),
                (26, z + 4.9 * sign, h + 7),
                1.93,
                STEEL,
                FAR,
                0.19,
            )
            if near:
                g.beam(
                    (27.03, z - 4.9 * sign, h + 1.1),
                    (27.03, z + 4.9 * sign, h + 8.1),
                    0.115,
                    WHITE,
                    FAR,
                )
    for i in [1, 10]:
        v = bays[i] + 3.22
        for j in range(2):
            cowl(g, 33.15, v + 4.0 * j, 8.8, 1.01, 5.25 + 3 * j, 0.11, FAR)


def tube_profile(a, b, w, y, top, n):
    # Shared vertical profile at each change of pitch.
    return [
        (a + w * math.cos(t), b, y + 0.44 + (top - y - 0.44) * math.sin(t))
        for t in np.linspace(0, math.pi, n + 1)
    ]


def caterpillar(g, detail, bays, survey, near):
    land = survey["landings"]
    x = float(np.mean([f["edges"] for f in land]))
    radius = float(np.mean([r["edges"][1] - r["edges"][0] for r in land]) * 0.5)
    half = radius - 0.08
    for j in range(11):
        i = j // 2
        rising = j % 2 == 1
        left, right = land[i], land[i + int(rising)]
        a, b = bays[j + 1 : j + 3]
        y, z = left["floor"], right["floor"]
        va, vb = left["crown"], right["crown"]

        def walk(v, a=a, b=b, y=y, z=z):
            return y + (v - a) * (z - y) / (b - a)

        def curve(v, a=a, b=b, walk=walk, va=va, vb=vb):
            return tube_profile(
                x, v, half, walk(v), va + (v - a) * (vb - va) / (b - a), 12
            )

        # Red sheet wraps the moving flights, landings are silver underneath.
        for p, q in [(-half, -0.05), (0.05, half)]:
            center = x + (p + q) * 0.5
            g.beam(
                (center, a, y - 0.28),
                (center, b, z - 0.28),
                q - p,
                RED if rising else STEEL,
                FAR,
                0.54,
            )
        for t in (-1, 1):
            u = x + t * half
            g.beam((u, a, y + 0.06), (u, b, z + 0.06), 0.157, WHITE, FAR, 0.34)
            g.beam((u, a, y + 0.37), (u, b, z + 0.37), 0.114, STEEL, FAR, 0.295)
            if near:
                for off in (0.29, 2.38):
                    u = x + t * off
                    g.beam((u, a, y + 0.67), (u, b, z + 0.67), 0.081, DARK, FAR, 0.113)
                # Hanging truss back to the main lattice.
                g.beam(
                    (x + t * half, a, y - 0.33),
                    (-29.62, a, y + 3.89),
                    0.141,
                    WHITE,
                    FAR,
                )
        if not near:
            g.beam(
                (x, a, y + 1.38),
                (x, b, z + 1.38),
                5.08,
                (39, (135, 160, 169)),
                FAR,
                2.44,
            )
            continue
        # Independent clear enclosure. Glass blocks the drone, the view
        # passes through to the treads, half-landings and handrails.
        loft(detail, [curve(a), curve(b)], SKIN, FAR, False)
        for m in (-1, 1):
            u = x + m * half
            detail.quad(
                (u, a, y + 0.1),
                (u, b, z + 0.1),
                (u, b, z + 0.44),
                (u, a, y + 0.44),
                SKIN,
            )
            u = x + m * 2.35
            detail.quad((u, a, y), (u, b, z), (u, b, z + 0.67), (u, a, y + 0.67), CLEAR)
        for v in np.linspace(a, b, 9)[:-1]:
            pts = curve(v)
            detail.strips(pts, 0.063, WHITE, CLOSE, 0.054)
        for v in (a,) + ((b,) if j == 10 else ()):
            g.strips(curve(v), 0.132, WHITE, FAR, 0.113)
        for k in (2, 6, 10):
            g.beam(curve(a)[k], curve(b)[k], 0.075, STEEL, FAR)
        if rising:
            divisions = 38
            for m in range(divisions):
                p = a + (b - a) * m / divisions
                q = p + (b - a) / divisions
                h = walk(q) + 0.025
                for off in (-1.31, 1.31):
                    u = x + off
                    detail.quad(
                        (u - 0.97, p, h),
                        (u - 0.97, q, h),
                        (u + 0.97, q, h),
                        (u + 0.97, p, h),
                        DARK,
                        CLOSE,
                    )
                    detail.wall(
                        (u - 0.97, p), (u + 0.97, p), walk(p) + 0.025, h, STEEL, CLOSE
                    )
            detail.beam((x, a, y + 0.43), (x, b, z + 0.43), 0.48, STEEL, MID, 0.84)
        else:
            g.box(
                x + half - 0.04,
                a + 0.37,
                -23.14,
                b - 0.37,
                y - 0.235,
                y,
                STEEL,
                FAR,
                ROOF,
                True,
            )
            for v in (a + 0.33, b - 0.33):
                detail.wall((x + half, v), (-23.19, v), y, y + 1.16, CLEAR)
                g.beam(
                    (x + half, v, y + 1.17), (-23.19, v, y + 1.17), 0.095, STEEL, FAR
                )
    # A short run of exterior steps ties the lowest landing to street level.
    h = land[0]["floor"]
    g.box(
        x - half, bays[1] - 1.9, x + half, bays[1], h - 0.3, h, STEEL, FAR, ROOF, True
    )
    if near:
        for i in range(21):
            v = bays[1] + 1.92 - i * 0.36
            step = DOOR + (h - DOOR) * (i + 1) / 21
            detail.box(
                x - 5.73,
                v - 0.36,
                x - 2.79,
                v,
                DOOR - 0.04,
                step,
                (0, (177, 178, 171)),
                MID,
            )
        detail.beam(
            (x - 5.72, bays[1] + 1.92, DOOR + 1.0),
            (x - 5.72, bays[1] - 5.5, h + 1.0),
            0.09,
            WHITE,
        )
        detail.box(
            x - 5.73,
            bays[1] - 5.6,
            x - 2.75,
            bays[1] - 1.1,
            h - 0.31,
            h,
            STEEL,
            MID,
            ROOF,
            True,
        )


def forum(g, detail, bays, near):
    a, b = bays[4], bays[8]
    # A recessed public foyer in the centre of the glazed base. Keep the
    # undersides out of the landing test by using a real ceiling and walls.
    g.box(-22.78, a - 0.05, -7.2, b + 0.05, 15.57, 16.08, STEEL, FAR, ROOF, True)
    g.box(-22.67, a, -7.14, b, 5.19, DOOR - 0.07, DARK, FAR, ROOF)
    if not near:
        g.wall((XW, a), (XW, b), DOOR, 15.56, WINDOW)
        return
    # Two unobstructed doorways. Glass above the openings is collidable.
    for i in range(16):
        lo = a + 3.2 * i
        hi = lo + 3.2
        if i not in (7, 8):
            detail.wall((XW, lo), (XW, hi), DOOR, 9.14, CLEAR, FAR)
            detail.beam((XW, lo, DOOR), (XW, lo, 9.2), 0.102, DARK)
            detail.beam((XW - 0.035, lo, 6.83), (XW - 0.035, hi, 6.83), 0.06, STEEL)
        detail.wall((XW, lo), (XW, hi), 9.16, 15.57, CLEAR, FAR)
        g.beam((XW, lo, 9.14), (XW, lo, 15.57), 0.114, STEEL, FAR)
        detail.beam((-21.96, lo, 14.95), (-7.3, lo, 14.95), 0.156, WHITE, MID)
        if i % 2 == 0:
            pipe(
                detail,
                [(-22.1, lo + 1.4, 14.52), (-7.3, lo + 1.4, 14.52)],
                0.37,
                BLUE,
                MID,
                8,
            )
            detail.beam(
                (-21.54, lo + 2.6, 14.34),
                (-7.56, lo + 2.6, 14.34),
                0.091,
                (14, (203, 191, 143)),
                MID,
            )
    for y in (9.17, 12.35, 15.53):
        g.beam((XW, a, y), (XW, b, y), 0.16, STEEL, FAR, 0.173)
    for v in (bays[5], bays[7]):
        g.post((-12.7, v), 0.52, 5.42, 15.61, WHITE, FAR, 10)
        g.box(-16.12, v - 3, -14.86, v + 3, 5.38, 6.87, RED, FAR, METAL)
        detail.box(-14.76, v - 2.95, -14.5, v + 2.95, 6.81, 7.23, BLACK)
        for k in (-1, 0, 1):
            detail.box(
                -15.53, v + 1.6 * k - 0.41, -15.31, v + 1.6 * k + 0.41, 6.86, 7.48, DARK
            )
    for k in range(12):
        v = a + 2.45 + k * 4.2
        detail.box(
            -7.64,
            v - 1.42,
            -7.26,
            v + 1.42,
            7.27,
            11.86,
            (RED, BLUE, WHITE, YELLOW)[k % 4],
            MID,
        )
    g.box(
        -24.68,
        bays[6] - 4.94,
        -21.96,
        bays[6] + 4.94,
        9.24,
        9.55,
        DARK,
        FAR,
        STEEL,
        True,
    )
    signs(detail, bays[6])


def signs(d, v):
    # A legible location cue over the entrance. These are plain, original
    # metal strokes, not an image of the museum logo or an exhibition poster.
    glyphs = {
        "C": "4334140301103041",
        "D": "00043443413000",
        "E": "44040040 0232",
        "I": "2024",
        "M": "0004224440",
        "N": "00044044",
        "O": "103041433414030110",
        "P": "00043443423202",
        "R": "00043443423202 2240",
        "T": "0444 2420",
        "U": "040110304144",
    }
    words = "CENTRE POMPIDOU"
    d.box(-24.765, v - 5.06, -24.39, v + 5.06, 9.52, 10.79, BLACK, MID, BLACK, True)
    for i, letter in enumerate(words):
        x = v + (i - 7) * 0.627
        if letter == " ":
            continue
        for line in glyphs[letter].split():
            path = [
                (-24.81, x + (int(a) - 2) * 0.108, 9.827 + int(b) * 0.163)
                for a, b in zip(line[::2], line[1::2], strict=True)
            ]
            d.strips(path, 0.081, WHITE, MID, 0.081)
    for x in (-1.84, 1.84):
        w = x + v
        d.beam(
            (-24.6, w - 0.72, 9.21),
            (-24.6, w + 0.72, 9.21),
            0.085,
            (14, (180, 178, 132)),
            CLOSE,
        )
    for i in range(12):
        # The back wall is seen for a few seconds through the entry.
        z = v - 23.15 + i * 4.2
        palette = (WHITE, BLACK, RED, YELLOW, BLUE, GREEN)
        mat = palette[(i + 3) % 6]
        d.box(-7.74, z - 1.11, -7.7, z + 1.11, 7.53, 7.64, mat, MID)
        radius = 0.65 + 0.11 * (i % 4)
        disc(d, (-7.69, z, 9.61), (1, 0, 0), radius, mat, MID, 28)
        disc(
            d,
            (-7.712, z + 0.26, 9.48),
            (1, 0, 0),
            radius * 0.59,
            palette[(i + 1) % 6],
            MID,
            24,
        )
        for k in range(4):
            w = z - 0.94 + k * 0.34
            d.beam((-7.756, w, 10.96), (-7.756, w + 0.42, 11.56), 0.083, BLACK, CLOSE)
    # Thin cantilevered banners occupy blind panels above the low wings.
    for j, w in enumerate((v - 52.1, v + 57.7)):
        x = -29.98
        d.box(x, w - 3.1, x + 0.19, w + 3.1, 17.22, 29.89, BLACK, MID)
        d.box(
            x - 0.04,
            w - 2.95,
            x - 0.01,
            w + 2.95,
            17.44,
            29.71,
            RED if j else BLUE,
            MID,
        )
        disc(d, (x - 0.081, w, 26.01), (1, 0, 0), 2.37, WHITE, MID, 32)
        disc(d, (x - 0.111, w - 0.56, 25.65), (1, 0, 0), 1.66, BLACK, MID, 32)
        for k in range(7):
            z = w - 2.74 + k * 0.74
            d.beam(
                (x - 0.12, z, 18.11),
                (x - 0.12, z + 1.07, 21.98),
                0.261,
                YELLOW if k % 2 else WHITE,
                MID,
            )
        for y in (17.18, 30.01):
            d.beam((x, w - 3.33, y), (x, w + 3.33, y), 0.16, STEEL)
            for s in (-1, 1):
                d.beam((x, w + s * 2.9, y), (-28.26, w + s * 2.9, y), 0.132, STEEL)


def rear_detail(d, bays, levels):
    # Ladder cages, stair treads, landing rails and steel sleeves at the
    # service side. A separate detail budget keeps the truss visible at range.
    for j in (3, 6, 11):
        z = bays[j] + 6.4
        for k, (lo, hi) in enumerate(itertools.pairwise(levels)):
            sign = 1 if k % 2 else -1
            for i in range(32):
                a = z + (i / 32 - 0.5) * 9.8 * sign
                b = a + sign * 9.8 / 32
                h = lo + (hi - lo) * (i + 1) / 32
                d.quad(
                    (25.05, b, h),
                    (26.92, b, h),
                    (26.92, a, h),
                    (25.05, a, h),
                    STEEL,
                    CLOSE,
                )
                d.wall((26.98, a), (26.98, b), h - 0.27, h, DARK, CLOSE)
                if i % 4 == 0:
                    d.beam(
                        (27.03, a, h - 0.24), (27.03, a, h + 0.91), 0.067, STEEL, CLOSE
                    )
            d.beam(
                (27.03, z - 4.9 * sign, lo + 0.61),
                (27.03, z + 4.9 * sign, hi + 0.61),
                0.065,
                STEEL,
                MID,
            )
            for r in (-1, 1):
                a = z + 5.8 * r
                d.beam((24.68, a, lo + 1.04), (27.26, a, lo + 1.04), 0.084, WHITE, MID)
                d.beam((27.23, a, lo), (27.23, a, lo + 1.04), 0.089, STEEL, MID)
    for i in (2, 9):
        z = bays[i] + 6.4
        for h in levels[1:-1]:
            for w in (z - 2.78, z - 0.98, z + 1.91):
                d.box(34.918, w - 0.712, 34.98, w + 0.71, h - 2.09, h - 0.35, MESH, MID)
                for k in (-1, 1):
                    d.beam(
                        (35.03, w + 0.721 * k, h - 6.85),
                        (35.03, w + 0.721 * k, h - 0.04),
                        0.085,
                        STEEL,
                        MID,
                    )
                for y in np.arange(h - 1.92, h - 0.35, 0.31):
                    d.beam(
                        (35.054, w - 0.698, y),
                        (35.054, w + 0.691, y),
                        0.049,
                        WHITE,
                        CLOSE,
                    )
    for i in (1, 10):
        for v in (bays[i] + 5.31, bays[i] + 8.82):
            cowl(d, 34.65, v, 9.04, 0.897, 13.8 if i == 1 else 11.46, 0, MID)
    for i in range(13):
        z = bays[i]
        # Continuous rail facing the pavement except at the access bays.
        if i not in (2, 9):
            u = 37.06 if i in (1, 10) else 35.1
            for h in (9.94, 10.19):
                d.beam((u, z + 0.15, h), (u, z + 12.65, h), 0.062, DARK, MID)
            for v in np.arange(z + 0.15, z + 12.8, 1.76):
                d.beam((u, v, 8.48), (u, v, 10.23), 0.061, STEEL, MID)


def galleries(d, bays, levels):
    # Rear horizontal glazed galleries and handrails stay legible through
    # the main escalator as the camera moves parallel to the facade.
    for i in (1, 3, 5):
        y = levels[i]
        for j in range(13):
            a, b = bays[j : j + 2]
            if j in (1, 3, 5, 7, 9, 11) and (j - 1) // 2 == i:
                continue

            def arc(v, y=y):
                return tube_profile(-26.39, v, 1.98, y, y + 2.68, 9)

            loft(d, [arc(a), arc(b)], SKIN, MID, False)
            d.strips(arc(a), 0.103, WHITE, MID)
            for k in range(1, 6):
                d.strips(arc(a + k * BAY / 6), 0.057, STEEL, CLOSE)
            d.beam((-28.46, a, y + 1.1), (-28.46, b, y + 1.1), 0.093, WHITE, MID)
    for i in (0, 1, 3, 5):
        for v in (bays[0] + 0.47, bays[-1] - 0.47):
            d.wall((-29.16, v), (-23.3, v), levels[i], levels[i] + 1.12, CLEAR)
    for i in (1, 3, 5, 6):
        y = levels[i]
        for v in bays:
            d.beam((-29.62, v, y - 0.46), (-29.62, v, y + 1.2), 0.29, STEEL, CLOSE)
    for i in range(52):
        v = bays[0] + 1.5 + 3.2 * i
        d.beam((XW - 0.17, v, 16.25), (XW - 0.17, v, 37.28), 0.095, DARK, CLOSE)
        d.beam((22.98, v, 9.08), (22.98, v, 51.25), 0.095, STEEL, CLOSE)
    # Trusses at the three open terrace courts.
    for k in (0, 6, 7, 8, 10, 11, 12):
        h = 37.42 if k not in (10, 11) else 44.41
        a, b = bays[k], bays[k + 1]
        d.wall((-22.51, a), (-22.51, b), h, h + 1.16, CLEAR)
        d.beam((-22.51, a, h + 1.2), (-22.51, b, h + 1.2), 0.097, STEEL)
        for j in range(5):
            z = a + 0.41 + j * 2.35
            d.box(-21.86, z, -20.56, z + 1.59, h - 0.12, h + 0.44, STEEL, MID, WHITE)
        for z in (a,):
            d.beam((-23.45, z, 51.0), (-3.39, z, 51.0), 0.22, WHITE, MID)
            for t in range(10):
                u = -23.45 + t * 2.0
                d.beam(
                    (u, z, 50.9 if t % 2 else 49.2),
                    (u + 2.0, z, 49.2 if t % 2 else 50.9),
                    0.145,
                    STEEL,
                )
    # A pair of pale high-level delivery galleries on the two ends.
    for s in (-1, 1):
        v = bays[0] if s < 0 else bays[-1]
        for k in (2, 4, 5):
            d.beam(
                (-22.0, v + 0.45 * s, levels[k]),
                (22.0, v + 0.45 * s, levels[k]),
                0.48,
                STEEL,
            )
            d.beam(
                (-22.0, v + 0.56 * s, levels[k] + 0.72),
                (22.0, v + 0.56 * s, levels[k] + 0.72),
                0.095,
                WHITE,
            )


def pack(g):
    # Preserve IKP2 site zero and its parent material groups. The roof
    # projection must use the bounds in monuments.json, including the margin.
    m = np.concatenate([v for _, _, v in g.emit()])
    if np.isin(m["id"], [24, 30]).any():
        raise ValueError("Blended glass must use the streaming pass")
    kind = m["id"][:, 0]
    p = m["p"].astype(float)
    uv = centre.local(p[:, :, ::2])
    n = m["n"][:, 0].astype(float) / 127.0
    axis = np.abs(n[:, ::2] @ centre.rotation.T).argmax(axis=1)
    m["uv"][:, :, 0] = np.where(axis[:, None] == 0, uv[:, :, 1], uv[:, :, 0])
    m["uv"][:, :, 1] = p[:, :, 1]
    flat = np.abs(n[:, 1]) > 0.75
    m["uv"][flat] = uv[flat]
    m["tag"][:] = np.where(kind == 39, 67, 100)[:, None]
    elevated = flat & (n[:, 1] > 0.8) & (kind == 4)
    m["tag"][elevated] = 34
    m["uv"][elevated] = (p[elevated][:, :, ::2] - [4532, -463]) / [117, 181]
    return m.reshape(-1)


def model(survey):
    detail = Industrial(centre.world)
    lods = []
    for near in (True, False):
        g = Industrial(centre.world)
        bays, levels = structure(g, survey, near)
        forum(g, detail, bays, near)
        rooftop(g, bays, levels, survey, near)
        services(g, bays, levels, near)
        caterpillar(g, detail, bays, survey, near)
        if near:
            galleries(detail, bays, levels)
            rear_detail(detail, bays, levels)
        lods.append(pack(g))
    return lods, detail
