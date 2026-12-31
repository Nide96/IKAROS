"""Marché Beauvau and place d'Aligre. Local X parallel to the street, +Z to the square."""

import random
from math import cos, pi, sin

import numpy as np
from paris_cite_letters import inscription
from paris_halles_mesh import (
    CLOSE,
    FAR,
    GLASS,
    IRON,
    LIME,
    MID,
    SHADE,
    STONE,
    TRIM,
    WARM,
    WOOD,
    ZINC,
    Mesh,
)
from paris_statues import block, bulb, frame, panel

ORIGIN = np.array([6437.75, 920.5])
ROT = np.array([[0.470, -0.883], [0.883, 0.470]]) / np.linalg.norm([0.883, 0.470])
CREAM = (21, (238, 218, 180))
DARK = (0, (34, 43, 42))
SAGE = (0, (48, 83, 73))
CHERRY = (0, (125, 45, 43))
TILE = (10, (158, 77, 52), 129)
ROOF_ZINC = (10, (105, 114, 124), 128)
TILE_SHADE = (0, (135, 62, 47))
METAL = (43, (216, 210, 177))
GREEN = (0, (29, 91, 67))
MAROON = (0, (101, 42, 38))
PALE = (0, (238, 224, 202))
LIGHT = (0, (240, 187, 94), 230)
OPAL = (0, (235, 219, 171), 231)
DAYLIGHT = (0, (176, 195, 205), 231)
GILT = (44, (223, 170, 76), 221)
SHOP = (0, (43, 47, 45))
FRUIT = [
    (194, 52, 39),
    (235, 166, 35),
    (118, 167, 59),
    (201, 103, 34),
    (224, 202, 106),
    (105, 123, 54),
    (129, 59, 46),
]
CLOTH = [
    (0, (225, 211, 182)),
    (0, (212, 200, 163)),
    (0, (59, 123, 96)),
    (0, (151, 54, 49)),
    (0, (80, 120, 125)),
]
FLOOR = 8.57


def place(p):
    return np.asarray(p) @ ROT + ORIGIN


def roof(g, w, d, h, up, lantern):
    top = w - d
    for i in range(4):
        angle = pi * 0.5 * i
        c = frame(angle)
        a, b = (w, d) if i % 2 == 0 else (d, w)
        ridgel = top if i % 2 == 0 else 0
        ridgev = 0 if i % 2 == 0 else top
        if not lantern:
            ridgel, ridgev = a - up / 0.3244, b - up / 0.3244
        p0, p1 = c(-a, b, h), c(a, b, h)
        t0, t1 = c(-ridgel, ridgev, h + up), c(ridgel, ridgev, h + up)
        # Paris roofs read the surveyed pitch in metres, not normalised UVs.
        slope = ((b - ridgev) ** 2 + up**2) ** 0.5
        uv = [(-a, 0.0), (a, 0.0), (ridgel, slope), (-ridgel, slope)]
        if ridgel:
            g.quad(p0, p1, t1, t0, TILE, FAR, uv)
        else:
            g.tri(p0, p1, t0, TILE, FAR, uv)
        if ridgel:
            g.quad(*[(x, z, y - 0.14) for x, z, y in (t0, t1, p1, p0)], WARM, FAR)
        else:
            g.tri(*[(x, z, y - 0.14) for x, z, y in (t0, p1, p0)], WARM, FAR)
        g.beam(p0, t0, 0.21, TILE_SHADE, MID, ends=True)
        g.beam(p0, p1, 0.166, ZINC, FAR)
        block(
            g, c, -a + 0.1, a - 0.1, b - 0.24, b - 0.07, h - 0.23, h - 0.025, DARK, FAR
        )
        for x in np.linspace(-a + 0.33, a - 0.33, round(2 * a / 0.88)):
            g.beam(
                c(x, b - 0.18, h - 0.14), c(x, b - 0.92, h - 0.59), 0.095, METAL, CLOSE
            )
    if lantern:
        g.beam((-top, 0, h + up), (top, 0, h + up), 0.26, TILE_SHADE, FAR)


def facade(g, w, d, angle, n):
    c = frame(angle)
    span = (2 * w - 1.6) / n
    for k in range(n + 1):
        x = -w + 0.80 + k * span
        block(g, c, x - 0.47, x + 0.47, d - 0.57, d + 0.08, FLOOR, 13.07, LIME)
        block(g, c, x - 0.63, x + 0.63, d - 0.65, d + 0.22, 8.52, 9.12, WARM, MID)
        block(g, c, x - 0.55, x + 0.55, d - 0.64, d + 0.16, 9.09, 9.29, STONE, MID)
        block(g, c, x - 0.63, x + 0.63, d - 0.62, d + 0.21, 12.58, 12.89, CREAM, MID)
        for h in (9.73, 10.56, 11.38, 12.18):
            panel(g, c, x - 0.45, x + 0.45, d + 0.091, h, h + 0.025, SHADE, TRIM)
        if k == n:
            continue
        x += span * 0.5
        l, r = x - span * 0.5 + 0.43, x + span * 0.5 - 0.43
        if k != n // 2:
            block(g, c, l, r, d - 0.375, d - 0.215, 8.5, 9.23, WARM)
            panel(g, c, l, r, d - 0.28, 9.22, 12.92, GLASS, FAR)
            panel(g, c, r, l, d - 0.318, 9.238, 12.919, DAYLIGHT, FAR)
            for t in np.linspace(l + 0.06, r - 0.06, 6):
                block(
                    g,
                    c,
                    t - 0.04,
                    t + 0.04,
                    d - 0.38,
                    d - 0.186,
                    9.13,
                    12.93,
                    IRON,
                    MID,
                )
            for h in (9.26, 11.53, 12.66):
                block(g, c, l, r, d - 0.38, d - 0.161, h, h + 0.103, DARK, MID)
            for t in np.linspace(l + 0.1, r - 0.1, 19):
                panel(g, c, t - 0.015, t + 0.015, d - 0.155, 9.3, 11.49, IRON, TRIM)
        else:
            panel(g, c, l, r, d - 0.24, 11.94, 12.73, GLASS, FAR)
            panel(g, c, r, l, d - 0.29, 12.227, 12.721, DAYLIGHT, FAR)
            for t in np.linspace(l + 0.05, r - 0.05, 11):
                panel(g, c, t - 0.024, t + 0.024, d - 0.21, 11.96, 12.86, IRON, CLOSE)
            block(g, c, l - 0.24, r + 0.24, d - 0.59, d + 0.19, 11.79, 12.15, SAGE)
            block(g, c, l - 0.25, r + 0.25, d - 0.59, d + 0.43, 12.14, 12.24, IRON, MID)
            inscription(g, c, "MARCHE BEAUVAU", 11.87, d + 0.214, 0.052, PALE, 96)
            for side in (-1, 1):
                x = side * (r + 0.45)
                panel(
                    g,
                    c,
                    x - 0.225,
                    x + 0.225,
                    d + 0.149,
                    10.26,
                    10.52,
                    (0, (30, 62, 99)),
                    CLOSE,
                )
                g.beam(c(x, d + 0.03, 11.76), c(x, d + 0.58, 11.64), 0.052, DARK, CLOSE)
                bulb(
                    g,
                    c,
                    (x, d + 0.54, 11.46),
                    (0.125, 0.125, 0.18),
                    LIGHT,
                    CLOSE,
                    n=6,
                    m=3,
                )
            for k in range(5):
                block(
                    g,
                    c,
                    l - 0.22,
                    r + 0.22,
                    d - 0.36,
                    d + 0.26 + k * 0.28,
                    7.36,
                    8.56 - k * 0.165,
                    STONE,
                    FAR,
                )
    block(g, c, -w, w, d - 0.79, d + 0.12, 12.91, 13.19, STONE, FAR)
    block(g, c, -w, w, d - 0.16, d + 0.23, 13.04, 13.19, CREAM, MID)
    # Clerestory between the lower pent roof and the hipped top.
    a, b = w - 7.5, d - 7.5
    block(g, c, -a, a, b - 0.22, b, 15.36, 16.23, TILE_SHADE)
    # The interior opal layer sits behind the reflective exterior pane.
    panel(g, c, -a, a, b - 0.151, 16.22, 18.05, GLASS, FAR)
    panel(g, c, a, -a, b - 0.183, 16.225, 18.028, DAYLIGHT, FAR)
    for x in np.linspace(-a + 0.09, a - 0.09, round(2 * a / 1.49)):
        block(g, c, x - 0.063, x + 0.063, b - 0.23, b + 0.067, 15.46, 18.13, METAL, MID)
        panel(g, c, x + 0.05, min(a, x + 0.8), b - 0.129, 16.97, 17.021, METAL, TRIM)
    for h in [16.17, 17.07, 17.86]:
        block(g, c, -a, a, b - 0.242, b + 0.084, h, h + 0.093, METAL, CLOSE)
    block(g, c, -a - 0.04, a + 0.04, b - 0.27, b + 0.21, 15.82, 16.08, STONE, MID)


def oysters(g, c, x, zz, y, rad, tone):
    # Scalloped pale lips, slate exterior, ivory interior.
    r = rad
    pts = [
        c(x + r * u, zz + r * v, y)
        for u, v in (
            (-0.64, -0.56),
            (0.08, -1.15),
            (0.66, -0.41),
            (0.68, 0.63),
            (0.06, 1.12),
            (-0.78, 0.41),
        )
    ]
    h = c(x, zz, y + 0.057)
    for k in range(6):
        g.tri(pts[k - 1], pts[k], h, PALE if k in (0, 5) else tone, 39)
    g.tri(
        c(x - r * 0.74, zz - 0.025, y + 0.025),
        c(x + r * 0.31, zz - 0.083, y + 0.019),
        c(x + 0.027, zz + 0.069, y + 0.047),
        SAGE,
        39,
    )


def pears(g, c, x, zz, y, rad, tone):
    # Domed shoulders in two staggered rings.
    r = rad
    pts = [
        c(x + r * u, zz + r * v, y) for u, v in ((1, 0), (-0.5, 0.87), (-0.5, -0.87))
    ]
    rim = [
        c(x - r * u * 0.77, zz - r * v * 0.77, y + 0.074)
        for u, v in ((-0.5, -0.87), (1, 0), (-0.5, 0.87))
    ]
    for j in range(3):
        g.tri(pts[j - 1], pts[j], rim[j - 1], tone, 39)
        g.tri(rim[j - 1], rim[j], pts[j], tone, 39)
    g.tri(*rim, tone, 39)


def produce(g, c, rng, w, sign):
    fish = sign in ("HUITRES", "POISSON")
    meat = sign in ("ROTISSERIE", "BOUCHERIE", "VOLAILLE", "TERRINES")
    pale = sign in ("FROMAGES", "CAFE")
    gold = sign in ("VINS", "OLIVES")

    # Four timber produce trays with different fruit, price boards and wooden lips.
    for k in range(4):
        x = (k - 1.5) * w / 2
        fruit = FRUIT[rng.randrange(len(FRUIT))]
        if fish:
            fruit = [(95, 99, 104), (80, 95, 89), (80, 84, 86), (96, 110, 110)][k]
        elif meat:
            fruit = [(161, 96, 79), (198, 141, 127), (160, 86, 79), (127, 67, 54)][k]
        elif pale:
            fruit = [(222, 185, 119), (231, 198, 112), (233, 204, 137), (165, 118, 71)][
                k
            ]
        elif gold:
            fruit = [(71, 81, 44), (167, 148, 72), (92, 58, 43), (119, 121, 52)][k]
        l, r = x - w * 0.25 + 0.017, x + w * 0.25 - 0.017
        block(g, c, l, r, -0.48, 0.44, 0.845, 1.008, WOOD, CLOSE)
        panel(
            g, c, l + 0.027, r - 0.027, 0.452, 0.881, 0.944, (0, (179, 142, 87)), TRIM
        )
        for a in (l, r - 0.044):
            block(g, c, a, a + 0.044, -0.471, 0.465, 0.852, 1.108, WOOD, TRIM)
        panel(
            g, c, l + 0.011, r - 0.011, 0.458, 0.977, 1.042, (0, (189, 146, 91)), TRIM
        )
        block(
            g, c, l + 0.044, r - 0.044, -0.433, 0.409, 1.004, 1.052, (0, fruit), CLOSE
        )
        for i in range(4):
            for j in range(3):
                off = (i - 1.5) * 0.216 * w * 0.5
                hue = rng.uniform(0.85, 1.13)
                color = (0, tuple(min(255, round(value * hue)) for value in fruit))
                xx = x + off + rng.uniform(-0.026, 0.026)
                zz = -0.28 + j * 0.253 + rng.uniform(-0.034, 0.034)
                y = 1.044 + rng.uniform(0.001, 0.007)
                rad = rng.uniform(0.086, 0.112)
                if fish:
                    oysters(g, c, xx, zz, y + 0.01, rad, color)
                    continue
                if not sign or sign == "MARAICHER":
                    pears(g, c, xx, zz, y, rad, color)
                    continue
                p = c(xx, zz, y + 0.075 + rad * 0.306)
                ring = [
                    c(xx + rad * mathx, zz + rad * mathz, y)
                    for mathx, mathz in ((1, 0), (0, 1), (-1, 0), (0, -1))
                ]
                for a, b in zip(ring, ring[1:] + ring[:1]):
                    g.tri(a, b, p, color, 39)
        if k % 2 == 0:
            g.beam(c(x, -0.34, 1), c(x, -0.34, 1.44), 0.021, IRON, TRIM)
            panel(g, c, x - 0.176, x + 0.176, -0.32, 1.264, 1.468, DARK, TRIM)
            for y in [1.315, 1.385]:
                panel(g, c, x - 0.114, x + 0.095, -0.309, y, y + 0.021, PALE, 39)


def booth(g, c, rng, w, sign=""):
    inside = bool(sign)
    apron = (
        rng.choice([SAGE, CHERRY, SHOP])
        if inside
        else rng.choice([SAGE, GREEN, GREEN, MAROON])
    )
    block(g, c, -w + 0.025, w - 0.025, -0.53, 0.492, -0.28, 0.884, apron, FAR)
    block(g, c, -w - 0.04, w + 0.04, -0.56, 0.54, 0.789, 0.88, WOOD, MID)
    for t in (-1, 1):
        g.beam(
            c(t * (w - 0.065), -0.76, -0.28),
            c(t * (w - 0.065), -0.76, 2.875),
            0.076,
            METAL,
            MID,
        )
        if not inside:
            g.beam(
                c(t * (w - 0.065), 0.47, -0.28),
                c(t * (w - 0.065), 0.47, 2.56),
                0.061,
                METAL,
                CLOSE,
            )
        for v in [-0.8, 0.89]:
            g.beam(c(t * w, -0.2, 2.946), c(t * w, v, 2.568), 0.066, IRON, CLOSE)
    if inside:
        block(g, c, -w, w, -2.14, -1.69, -0.26, 3.55, DARK, FAR)
        block(g, c, -w, w, -1.94, 0.496, 2.47, 2.976, apron, FAR)
        for h in [1.0, 1.62, 2.2]:
            block(g, c, -w, w, -1.7, -1.36, h, h + 0.087, WOOD, CLOSE)
            for x in np.linspace(-w + 0.2, w - 0.2, 12):
                tint = rng.choice([CHERRY, SAGE, GILT, PALE])
                block(
                    g,
                    c,
                    x - 0.089,
                    x + 0.089,
                    -1.663,
                    -1.419,
                    h + 0.085,
                    h + rng.uniform(0.25, 0.46),
                    tint,
                    39,
                )
        inscription(g, c, sign, 2.58, 0.535, 0.064, PALE, 48)
        panel(g, c, -w, w, 0.515, 2.481, 2.529, GILT, TRIM)
        block(g, c, -w + 0.07, w - 0.07, -0.81, -0.711, 2.429, 2.475, OPAL, CLOSE)
        for x in (-w + 0.192, w - 0.192):
            block(g, c, x - 0.061, x + 0.061, -0.513, 0.487, 0.884, 2.47, WOOD, CLOSE)
            panel(g, c, x - 0.101, x + 0.101, 0.502, 1.731, 2.28, apron, TRIM)
    else:
        color = rng.choice(CLOTH)
        for side in [-1, 1]:
            z = side * 1.437 - 0.2
            g.quad(
                c(-w, -0.2, 2.97),
                c(w, -0.2, 2.97),
                c(w, z, 2.56),
                c(-w, z, 2.56),
                color,
                FAR,
            )
            panel(g, c, -w, w, z, 2.359, 2.564, color, FAR)
            for end in (-w, w):
                g.tri(
                    c(end, z, 2.56), c(end, -0.2, 2.97), c(end, -0.2, 2.535), color, MID
                )
            # Fluted valance. Each drop has a different silhouette from the
            # canvas stripes, remaining legible in a low flight over the square.
            for i in range(12):
                l = -w + i * w / 6
                r = l + w / 6
                g.quad(
                    c(l, z, 2.359),
                    c(r, z, 2.359),
                    c(r - w / 26, z, 2.304),
                    c(l + w / 26, z, 2.304),
                    color,
                    CLOSE,
                )
            for i in range(6):
                x = w * ((i + 0.2) / 3 - 1)
                g.quad(
                    c(x, -0.2, 2.988),
                    c(x + 0.272, -0.2, 2.988),
                    c(x + 0.272, z, 2.578),
                    c(x, z, 2.578),
                    PALE,
                    CLOSE,
                )
                panel(g, c, x, x + 0.272, z + side * 0.012, 2.359, 2.566, PALE, CLOSE)
    if not inside:
        # Warm lamps along the scalloped valance.
        for u in (-w * 0.748, 0.0, w * 0.748):
            g.beam(c(u, 1.076, 2.597), c(u, 1.076, 2.284), 0.019, DARK, TRIM)
            bulb(g, c, (u, 1.076, 2.214), (0.104, 0.104, 0.121), LIGHT, CLOSE, 6, 3)
    for u in (-w * 0.6, w * 0.6):
        g.beam(
            c(u, 0.22, 2.49 if inside else 2.854), c(u, 0.22, 2.247), 0.021, DARK, TRIM
        )
        bulb(
            g,
            c,
            (u, 0.22, 2.254),
            (0.081, 0.081, 0.087),
            OPAL if inside else LIGHT,
            TRIM,
            5,
            3,
        )
    produce(g, c, rng, w, sign)


def florist(g, c):
    """Buckets along the lower counter with separate folded leaves and florets."""
    rng = random.Random(652)
    for i, ink in enumerate(
        [(0, (226, 164, 50)), (0, (188, 50, 59)), PALE, (0, (146, 103, 159))]
    ):
        u = i * 0.971 - 1.42
        g.post(
            c(u, 0.845, 0)[:2],
            0.239,
            c(0, 0, -0.078)[2],
            c(0, 0, 0.537)[2],
            SAGE,
            MID,
            7,
        )
        g.post(
            c(u, 0.845, 0)[:2],
            0.258,
            c(0, 0, 0.474)[2],
            c(0, 0, 0.556)[2],
            METAL,
            CLOSE,
            7,
        )
        for k in range(10):
            t = k * 2.39
            r = 0.102 + (0.024 * k)
            a = u + r * cos(t)
            b = 0.845 + r * sin(t)
            y = rng.uniform(0.91, 1.385)
            g.tri(
                c(a - 0.14, b, y - 0.24),
                c(u, 0.845, 0.53),
                c(a + 0.112, b, y - 0.106),
                [GREEN, SAGE][k % 2],
                CLOSE,
            )
            g.quad(
                c(u - 0.016, 0.84, 0.529),
                c(u + 0.016, 0.84, 0.529),
                c(a + 0.016, b, y),
                c(a - 0.016, b, y),
                SAGE,
                TRIM,
            )
            for x, z in ((0.108, 0.06), (-0.046, 0.102)):
                g.quad(
                    c(a - x, b - z, y + 0.064),
                    c(a, b, y - 0.087),
                    c(a + x, b + z, y + 0.06),
                    c(a + 0.051, b - 0.06, y + 0.078),
                    ink,
                    CLOSE,
                )


def island_stalls(g):
    # Four covered islands framing the two central aisles.
    rng = random.Random(12463)
    signs = ["FLEURS", "ROTISSERIE", "HUITRES", "MARAICHER"]
    names = [
        "VINS",
        "OLIVES",
        "VOLAILLE",
        "TRAITEUR",
        "CONFISERIE",
        "TERRINES",
        "POISSON",
        "CAFE",
    ]
    for i in range(4):
        s, t = ((-1, -1), (1, -1), (1, 1), (-1, 1))[i]
        c = frame(s * pi / 2, (s * 3.21, t * 5.063, FLOOR))
        booth(g, c, rng, 2.369, signs[i])
        if i == 0:
            florist(g, c)
        for j in range(2):
            c = frame(pi if t > 0 else 0, (s * (7.905 + 4.639 * j), t * 3.273, FLOOR))
            booth(g, c, rng, 2.26, names[i * 2 + j])
        a, b = sorted([s * 2.531, s * 15.026])
        l, r = sorted([t * 2.592, t * 7.58])
        g.box(
            a, l, b, r, FLOOR + 3.46, FLOOR + 3.629, SHADE, MID, cap=ZINC, bottom=True
        )
        for y in (FLOOR + 3.18, FLOOR + 3.34):
            g.wall((a, t * 2.659), (b, t * 2.659), y, y + 0.073, DARK, CLOSE)
            g.wall((s * 2.593, l), (s * 2.593, r), y, y + 0.073, DARK, CLOSE)
        g.wall((a, t * 2.71), (b, t * 2.71), FLOOR + 2.931, FLOOR + 3.48, IRON, MID)
        g.wall((s * 2.69, l), (s * 2.69, r), FLOOR + 2.936, FLOOR + 3.49, IRON, MID)
        g.wall((s * 15.0, l), (s * 15.0, r), FLOOR, FLOOR + 3.47, MAROON, MID)
        g.wall((a, t * 7.47), (b, t * 7.47), FLOOR, FLOOR + 3.47, SAGE, MID)
        for u in [4.08, 6.41, 8.74, 11.07, 13.4]:
            g.wall(
                (s * (u - 0.085), t * 7.497),
                (s * (u + 0.085), t * 7.497),
                FLOOR,
                FLOOR + 3.487,
                DARK,
                CLOSE,
            )
            g.wall(
                (s * (u - 0.948), t * 7.494),
                (s * (u - 0.207), t * 7.494),
                FLOOR + 0.95,
                FLOOR + 2.435,
                GLASS,
                CLOSE,
            )
            g.wall(
                (s * (u + 0.207), t * 7.494),
                (s * (u + 0.948), t * 7.494),
                FLOOR + 0.95,
                FLOOR + 2.435,
                GLASS,
                CLOSE,
            )
    for u in (-6.77, -3.31, 3.31, 6.77):
        for x in (-2.41, 2.41):
            g.beam((x, u, 12.53), (x * 1.257, u, 11.984), 0.041, IRON, CLOSE)
        g.beam((-2.43, u, 12.526), (2.43, u, 12.526), 0.029, DARK, CLOSE)
        for j in range(13):
            x = -2.41 + j * 0.37
            g.tri(
                (x, u, 12.526),
                (x + 0.31, u, 12.526),
                (x + 0.127, u + 0.092 * cos(x), 12.069),
                [CHERRY, PALE, GREEN, CLOTH[4]][j % 4],
                MID,
            )


def hall(ground):
    g = Mesh(place)
    rng = random.Random(85192)
    g.box(-25.01, -18.04, 25.01, 18.04, 7.22, FLOOR, STONE, cap=(36, (160, 147, 124)))
    roof(g, 26.24, 19.24, 13.18, 2.92, False)
    roof(g, 18.41, 11.41, 18.003, 4.52, True)
    for i in range(4):
        facade(
            g,
            25 if i % 2 == 0 else 18,
            18 if i % 2 == 0 else 25,
            i * pi * 0.5,
            9 if i % 2 == 0 else 7,
        )
        p = frame(i * pi * 0.5)
        x, z = (25, 18) if i % 2 == 0 else (18, 25)
        block(g, p, x - 0.84, x + 0.04, z - 0.9, z + 0.06, FLOOR, 13.088, LIME)
    for x in np.arange(-15.0, 16, 5.0):
        g.beam((x, -10.51, 17.79), (x, 10.51, 17.79), 0.128, METAL, FAR)
        for s in (-1, 1):
            if x:
                g.post((x, s * 10.31), 0.109, FLOOR, 17.96, METAL, FAR, n=6)
            for y in [9.07, 14.61, 15.68]:
                if x:
                    g.post((x, s * 10.31), 0.162, y, y + 0.237, METAL, CLOSE, n=6)
            g.beam(
                (x, s * 5.25, 17.78),
                (x, s * 5.25, 19.92 - min(2.0, max(0.0, abs(x) - 7) * 0.208)),
                0.072,
                METAL,
                MID,
            )
            g.beam((x, s * 9.99, 15.61), (x, s * 7.42, 17.915), 0.126, METAL, MID)
            g.beam(
                (x, s * 10.43, 17.79),
                (x, 0, 22.07 - min(3.0, max(0.0, abs(x) - 7) * 0.4)),
                0.112,
                METAL,
                MID,
            )
            if x != 0:
                g.beam((x, s * 8.0, 17.7), (x, s * 8.0, 13.3), 0.038, DARK, CLOSE)
                bulb(
                    g,
                    frame(),
                    (x, s * 8.0, 13.24),
                    (0.222, 0.222, 0.266),
                    OPAL,
                    MID,
                    n=6,
                    m=4,
                )
    g.beam((-17.53, 0.0, 17.762), (17.53, 0.0, 17.762), 0.129, METAL, MID)
    for z in (-10.37, 10.37):
        g.beam((-17.53, z, 15.59), (17.53, z, 15.59), 0.187, METAL, FAR)
    names = [
        "EPICES",
        "BOUCHERIE",
        "FLEURS",
        "FROMAGES",
        "CAFE",
        "PRIMEUR",
        "TRAITEUR",
        "VOLAILLE",
    ]
    for i in range(4):
        theta = i * pi * 0.5
        p = frame(theta)
        for side in (-1, 1):
            for j in range(4 if i % 2 == 0 else 2):
                booth(
                    g,
                    frame(
                        theta + pi,
                        p(
                            side * ((5.0 if i % 2 == 0 else 3.9) + 4.67 * j),
                            12 if i % 2 == 0 else 19,
                            FLOOR,
                        ),
                    ),
                    rng,
                    2.26,
                    rng.choice(names),
                )
    island_stalls(g)
    for angle in (0, pi / 2):
        c = frame(angle)
        for side in (-1, 1):
            # White pendant strips and bars along each aisle.
            edge = 16.48 if angle == 0 else 10.385
            a, b = sorted([side * 1.854, side * edge])
            for u in (a + 0.28, b - 0.28):
                g.beam(c(u, 0, 13.599), c(u, 0, 17.796), 0.047, METAL, CLOSE)
            block(g, c, a, b, -0.083, 0.083, 13.568, 13.684, IRON, CLOSE)
            g.beam(c(a, 0, 13.489), c(b, 0, 13.489), 0.148, OPAL, CLOSE)
    # Ribbed cast iron fountain on a stepped plinth, clear on all sides.
    for h, r, v, m in [
        (0, 1.12, 0.16, SHADE),
        (0.16, 0.824, 0.24, WARM),
        (0.4, 0.673, 0.11, IRON),
        (0.51, 0.413, 0.18, DARK),
        (0.69, 0.276, 1.13, SAGE),
        (1.82, 0.423, 0.177, IRON),
        (1.997, 0.248, 0.251, SAGE),
        (2.248, 0.327, 0.15, IRON),
    ]:
        g.post((0, 0), r, FLOOR + h, FLOOR + h + v, m, FAR, n=12)
    for angle in (0, pi / 2, pi, pi * 1.5):
        c = frame(angle)
        panel(g, c, -0.241, 0.241, 0.247, 9.245, 10.392, IRON, MID)
        panel(g, c, -0.188, 0.188, 0.258, 9.301, 10.303, DARK, CLOSE)
        for t in (-0.217, 0.217):
            g.beam(c(t, 0.267, 9.235), c(t, 0.267, 10.39), 0.057, SAGE, CLOSE)
        bulb(g, c, (0, 0.264, 9.904), (0.133, 0.098, 0.146), SAGE, CLOSE, n=8, m=4)
        g.beam(c(0, 0.15, 9.8), c(0, 0.55, 9.8), 0.085, GILT, TRIM)
        g.beam(c(0, 0.55, 9.8), c(0, 0.55, 9.69), 0.087, GILT, TRIM)
    bulb(g, frame(), (0, 0, FLOOR + 2.49), (0.153, 0.153, 0.177), GILT, MID)
    # Keep the central sightline and the alignment of the existing plane trees.
    for row, depth in enumerate((22.11, 39.67, 49.12)):
        for k in [-19.13, -14.5, -9.87, -5.24, 5.24, 9.87, 14.5, 19.13]:
            if row == 1 and abs(k) < 6:
                continue
            y = ground.height(*place((k, depth)))
            assert 7 < y < 9
            c = frame(pi * (row == 1), (k, depth, y))
            booth(g, c, rng, 2.246)
            if (
                (row == 0 and k in (-19.13, 5.24))
                or (row == 1 and k == 14.5)
                or (row == 2 and k == -5.24)
            ):
                florist(g, c)
    for s in (-1, 1):
        for end in (-15, 15):
            g.beam((end, s * 6.37, 17.5), (end, s * 6.37, 17.79), 0.034, IRON, TRIM)
        for i in range(24):
            x0, x1 = -15 + 1.25 * i, -15 + 1.25 * (i + 1)

            def p(x, s=s):
                return x, s * 6.37, 16.83 + 0.003 * x * x

            g.beam(p(x0), p(x1), 0.027, IRON, TRIM)
            for j in range(3):
                a = x0 + 0.417 * j
                g.tri(
                    p(a),
                    p(a + 0.36),
                    (a + 0.18, s * 6.37, p(a)[-1] - 0.65),
                    [CHERRY, PALE, SAGE, CLOTH[4]][(j + i) % 4],
                    CLOSE,
                )
    town_hall(g)
    return g


def town_hall(g):
    # The little hall at the centre of the square faces the covered market.
    x, z = 0.0, 39.32
    g.box(x - 3.49, z - 3.61, x + 3.49, z + 3.61, 7.71, 11.94, LIME)
    g.box(x - 3.56, z - 3.67, x + 3.56, z + 3.67, 7.83, 8.85, WARM)
    g.box(x - 3.66, z - 3.78, x + 3.66, z + 3.78, 11.74, 11.97, CREAM, MID, bottom=True)
    for s in (-1, 1):
        p = frame(pi if s < 0 else 0, (x, z, 0))
        g.tri(p(-3.59, 3.661, 11.94), p(3.59, 3.661, 11.94), p(0, 3.661, 13.32), LIME)
        for t in (-1, 1):
            if s > 0:
                g.quad(
                    p(t * 3.86, -3.85, 11.925),
                    p(t * 3.86, 3.85, 11.925),
                    p(0, 3.85, 13.42),
                    p(0, -3.85, 13.42),
                    ROOF_ZINC,
                    FAR,
                    uv=[(-3.85, 0.0), (3.85, 0.0), (3.85, 4.14), (-3.85, 4.14)],
                )
            g.beam(p(t * 3.76, 3.744, 11.904), p(0, 3.744, 13.36), 0.223, CREAM, MID)
            g.beam(p(t * 3.76, 3.811, 11.841), p(0, 3.811, 13.291), 0.137, SHADE, MID)
            if s > 0:
                u = t * 2.08
                panel(g, p, u - 0.483, u + 0.483, 3.682, 8.136, 10.804, IRON, FAR)
                panel(g, p, u - 0.412, u + 0.412, 3.695, 8.136, 10.673, PALE, MID)
                panel(g, p, u - 0.406, u + 0.406, 3.71, 9.107, 9.186, SHADE, CLOSE)
                for k in (-1, 1):
                    panel(
                        g,
                        p,
                        u + 0.17 * k - 0.108,
                        u + 0.17 * k + 0.108,
                        3.716,
                        9.788,
                        10.423,
                        GLASS,
                        CLOSE,
                    )
                g.beam(
                    p(u + 0.226, 3.746, 9.28),
                    p(u + 0.36, 3.746, 9.28),
                    0.046,
                    IRON,
                    TRIM,
                )
                continue
            panel(g, p, t * 2.08 - 0.41, t * 2.08 + 0.41, 3.643, 9.27, 10.72, IRON, MID)
            for offset in range(5):
                u = t * 2.08 + 0.165 * offset - 0.335
                panel(g, p, u - 0.021, u + 0.021, 3.662, 9.26, 10.74, WARM, CLOSE)
        if s < 0:
            panel(g, p, -0.716, 0.716, 3.692, 8.03, 10.83, (0, (117, 111, 100)), FAR)
            for y in np.arange(8.15, 10.83, 0.113):
                panel(g, p, -0.705, 0.705, 3.71, y, y + 0.018, STONE, TRIM)
            for u in (-1.133, 1.133):
                panel(g, p, u - 0.322, u + 0.322, 3.633, 9.222, 10.263, PALE, CLOSE)
                for y in (9.365, 9.468, 9.556, 9.973):
                    panel(g, p, u - 0.266, u + 0.243, 3.649, y, y + 0.044, SHADE, TRIM)
        # One iron lamp, banded drainage pipe and corner blocks on each return.
        q = frame(s * pi / 2, (x, z, 0))
        for u in (-3.29, 3.29):
            block(g, q, u - 0.153, u + 0.153, 3.443, 3.546, 8.835, 11.796, CREAM, MID)
            for y in (9.284, 9.765, 10.246, 10.727, 11.208):
                panel(g, q, u - 0.144, u + 0.144, 3.56, y, y + 0.023, SHADE, TRIM)
        g.beam(q(2.94, 3.605, 7.823), q(2.94, 3.605, 11.938), 0.112, ZINC, MID)
        g.beam(q(0, 3.501, 11.138), q(0, 3.964, 11.32), 0.072, DARK, CLOSE)
        bulb(g, q, (0, 3.957, 11.18), (0.132, 0.129, 0.19), LIGHT, CLOSE, n=7, m=3)
        panel(g, p, -0.42, 0.42, 3.652, 11.16, 11.58, (0, (46, 67, 103)), MID)
        inscription(g, p, "ALIGRE", 11.295, 3.674, 0.024, PALE, TRIM)
        g.tri(
            p(-3.555, 3.731, 11.98),
            p(3.555, 3.731, 11.98),
            p(0, 3.731, 13.257),
            STONE,
            MID,
        )
    # Clock stage, louvred lantern, zinc pyramid and finial.
    g.box(x - 1.11, z - 1.129, x + 1.11, z + 1.129, 12.76, 15.845, CREAM, FAR)
    g.box(
        x - 1.18,
        z - 1.184,
        x + 1.18,
        z + 1.184,
        15.675,
        15.925,
        STONE,
        MID,
        bottom=True,
    )
    g.box(x - 0.911, z - 0.948, x + 0.911, z + 0.948, 15.77, 17.38, LIME, FAR)
    for k in range(4):
        p = frame(k * pi / 2, (x, z, 0))
        panel(g, p, -0.696, 0.696, 0.958, 16.046, 17.202, IRON, MID)
        for y in np.arange(16.102, 17.241, 0.137):
            panel(g, p, -0.696, 0.696, 0.979, y, y + 0.062, SHADE, CLOSE)
        g.tri(p(-1.159, 1.159, 17.347), p(1.159, 1.159, 17.347), p(0, 0, 18.212), ZINC)
        g.beam(p(-1.159, 1.159, 17.347), p(1.159, 1.159, 17.347), 0.116, DARK, MID)
        if k not in (0, 2):
            continue
        for i in range(24):
            t = i * pi / 12
            u = t + pi / 12

            def point(ang, r, d, p=p):
                return p(r * cos(ang), d, 14.556 + r * sin(ang))

            g.quad(
                point(t, 0.763, 1.153),
                point(t, 0.652, 1.153),
                point(u, 0.652, 1.153),
                point(u, 0.763, 1.153),
                IRON,
                MID,
            )
            g.tri(
                point(t, 0.66, 1.154),
                point(u, 0.66, 1.154),
                point(0, 0, 1.154),
                PALE,
                MID,
            )
            if i % 2 == 0:
                g.beam(
                    point(t, 0.526, 1.174), point(t, 0.62, 1.174), 0.048, DARK, CLOSE
                )
        for t, r in [(2.64, 0.361), (0.5236, 0.53)]:
            g.beam(point(0, 0, 1.206), point(t, r, 1.206), 0.05, DARK, CLOSE)
    g.post((x, z), 0.044, 18.133, 18.507, IRON, MID, n=6)
