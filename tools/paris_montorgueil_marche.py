"""Street stalls for Montorgueil and Les Petits Carreaux, in local metres.

The supplied mesh owns the slope and the world transform. +u points from the
wall toward the street. +v is the viewer's LEFT from the street. The frontages,
names, produce and arrangements are interpretations, not a census of traders.
"""

from itertools import pairwise
from math import cos, hypot, pi, sin, tau

from paris_cite_letters import GLYPHS
from paris_halles_mesh import CLOSE, FAR, GLASS, IRON, TRIM, WOOD, circle, sides
from paris_industrial import CLEAR, lathe

MILK = (0, (237, 222, 188))
SLAT = (48, (198, 155, 99))
BRASS = (49, (215, 166, 83))
ICE = (0, (189, 217, 226))
INK = (0, (34, 41, 42))
GREEN = (0, (64, 117, 52))
CRUST = (0, (193, 111, 41))
BUTTER = (0, (246, 202, 102))
BERRY = (0, (178, 39, 58))
LIGHT = (14, (191, 157, 105))
FRUIT = ((214, 55, 33), (246, 139, 38), (138, 178, 65), (85, 57, 98), (249, 202, 45))
BLOOM = ((221, 80, 107), (253, 198, 47), (241, 220, 207), (163, 99, 174), (189, 48, 62))

# Two liveries per trade. Keep the two matching sides of a roll-out blind.
FRONTS = {
    "primeur": (("PRIMEURS", "LE VERGER"), (40, 89, 64), (85, 106, 52)),
    "fleurs": (("FLEURISTE", "LES PIVOINES"), (96, 46, 78), (40, 84, 79)),
    "poisson": (("MARÉE FRAÎCHE", "POISSONNERIE"), (25, 71, 109), (26, 93, 110)),
    "fromage": (("FROMAGERIE", "LA CRÉMERIE"), (138, 74, 38), (71, 83, 104)),
    "boulangerie": (("BOULANGERIE", "AU LEVAIN"), (108, 46, 38), (59, 75, 96)),
    "patisserie": (("PÂTISSERIE", "LES DÉLICES"), (99, 56, 76), (94, 65, 50)),
    "bistrot": (("LE COMPTOIR", "BISTROT"), (144, 39, 42), (28, 70, 63)),
}
TYPE = {
    **GLYPHS,
    "Ç": (*GLYPHS["C"], "10 00"),
    "K": ("04 00", "34 02 30"),
    "È": (*GLYPHS["E"], "16 25"),
    "Û": (*GLYPHS["U"], "05 16 26 35"),
    "-": ("02 32",),
    "J": ("04 34", "24 21 10 01"),
    "Ô": (*GLYPHS["O"], "05 16 26 35"),
    "É": (*GLYPHS["E"], "15 26"),
    "Ê": (*GLYPHS["E"], "05 16 26 35"),
    "Î": (*GLYPHS["I"], "05 16 25"),
    "Â": (*GLYPHS["A"], "05 16 26 35"),
    "W": ("04 10 22 30 44",),
}


def _letters(g, word, u, v, y, width, scale, reach, color):
    # Flush gilded or chalk strokes. Increasing letter index must decrease v.
    k = min(scale, width / (5 * len(word)))
    for i, char in enumerate(word):
        if char == " ":
            continue
        at = v - ((i - len(word) / 2) * 5 + 1) * k
        for line in TYPE[char]:
            nodes = [
                (at - int(p[0]) * k, y + (int(p[1]) - 2) * k) for p in line.split()
            ]
            for (a, b), (c, d) in pairwise(nodes):
                r = 0.26 * k / hypot(c - a, d - b)
                x, z = (d - b) * r, (a - c) * r
                g.quad(
                    (u, a - x, b - z),
                    (u, c - x, d - z),
                    (u, c + x, d + z),
                    (u, a + x, b + z),
                    color,
                    reach,
                )


def _showcase(g, kind, half, side, paint):
    # Stained transom, a hand-lettered slate and suspended brass light shades.
    middle = -side * 0.425
    span = 2 * half - 1.024
    panels = max(1, round(span / 1.26))
    for j in range(panels):
        x = middle + ((j + 0.5) / panels - 0.5) * span
        h = 2.011 + 0.061 * ((j + panels) % 3)
        if j:
            p = x - span / (2 * panels)
            g.box(0.074, p - 0.026, 0.117, p + 0.026, 0.445, 2.911, paint, CLOSE)
        g.wall((0.116, x + 0.008), (0.116, x - 0.008), h, 2.247, INK, TRIM)
        g.quad(
            (0.118, x - 0.047, h + 0.016),
            (0.118, x + 0.047, h + 0.016),
            (0.118, x + 0.154, h - 0.107),
            (0.118, x - 0.154, h - 0.107),
            BRASS,
            CLOSE,
        )
        g.wall(
            (0.119, x + 0.148), (0.119, x - 0.148), h - 0.128, h - 0.106, LIGHT, CLOSE
        )
        a = span / (2 * panels) - 0.044
        g.wall((0.103, x + a), (0.103, x - a), 2.368, 2.801, paint, CLOSE)
        for n in range(3):
            c = x + (n - 1) * a * 0.65
            g.quad(
                (0.108, c, 2.391),
                (0.108, c + a * 0.281, 2.586),
                (0.108, c, 2.778),
                (0.108, c - a * 0.281, 2.586),
                GLASS,
                CLOSE,
            )
    title = {
        "primeur": "DE SAISON",
        "fleurs": "BOUQUETS",
        "poisson": "PÊCHE",
        "fromage": "AFFINAGE",
        "boulangerie": "PAIN",
        "patisserie": "TARTES",
        "bistrot": "MENU",
    }[kind]
    center = middle + side * (span * 0.5 - 0.38)
    g.box(0.094, center - 0.314, 0.146, center + 0.314, 1.203, 1.874, SLAT, CLOSE)
    g.wall((0.15, center + 0.287), (0.15, center - 0.287), 1.236, 1.843, INK, CLOSE)
    _letters(g, title, 0.155, center, 1.743, 0.54, 0.021, TRIM, MILK)
    for j in range(4):
        h = 1.317 + j * 0.088
        g.wall(
            (0.156, center + 0.217),
            (0.156, center - 0.072 + 0.038 * (j % 3)),
            h,
            h + 0.014,
            MILK,
            TRIM,
        )
        g.wall(
            (0.156, center - 0.151), (0.156, center - 0.219), h, h + 0.017, BUTTER, TRIM
        )


def _front(g, kind, name, half, depth, side, paint, cloth):
    # Recessed transom, sill and closing door. The door occupies the last
    # 85 cm on one side, with the pavement in front of it kept clear.
    g.box(0.013, -half, 0.071, half, 0, 3.534, paint)
    g.box(0.059, -half, 0.158, half, 3.512, 3.59, SLAT, bottom=True)
    left, right = sorted((side * (half - 0.85), -side * (half - 0.078)))
    g.wall((0.08, right), (0.08, left), 0.45, 2.92, GLASS)
    door = side * (half - 0.425)
    g.wall((0.084, door + 0.352), (0.084, door - 0.352), 0.09, 2.25, GLASS)
    g.wall((0.08, door + 0.352), (0.08, door - 0.352), 2.26, 2.921, GLASS)
    _showcase(g, kind, half, side, paint)
    for z in (-half + 0.055, side * (half - 0.85), half - 0.055):
        g.box(0.061, z - 0.049, 0.129, z + 0.049, 0, 2.973, paint)
        g.wall((0.134, z + 0.009), (0.134, z - 0.009), 0.105, 2.895, BRASS, TRIM)
    g.box(0.083, -half + 0.031, 0.147, half - 0.031, 2.241, 2.323, paint, bottom=True)
    g.box(
        0.079, -half + 0.03, 0.143, half - 0.03, 2.877, 2.915, LIGHT, CLOSE, bottom=True
    )
    z = door - side * 0.262
    g.box(0.089, z - 0.013, 0.147, z + 0.013, 0.924, 1.276, BRASS, TRIM)
    _letters(
        g,
        name,
        0.082,
        0,
        3.221 if any(c in "ÉÎÂ" for c in name) else 3.257,
        half * 2 - 0.25,
        0.056 if any(c in "ÉÎÂ" for c in name) else 0.083,
        CLOSE,
        MILK,
    )
    for y in (3.023, 3.468):
        g.wall(
            (0.079, half - 0.085), (0.079, -half + 0.085), y, y + 0.018, BRASS, CLOSE
        )

    # Each stripe includes a shallow scallop and folds over the front rail.
    n = 2 * round(half / (0.295 if side > 0 else 0.22)) + 1
    end = depth - 0.038
    for i in range(n):
        a, b = (half * (2 * j / n - 1) for j in (i, i + 1))
        stripe = i in (1, n - 2) if kind in ("bistrot", "boulangerie") else i % 2 == 1
        fabric = MILK if stripe else cloth
        g.quad(
            (0.09, a, 2.958), (0.09, b, 2.958), (end, b, 2.515), (end, a, 2.515), fabric
        )
        g.wall((end, b), (end, a), 2.377, 2.515, fabric)
        g.quad(
            (end, b, 2.377),
            (end, b - 0.053, 2.334),
            (end, a + 0.053, 2.334),
            (end, a, 2.377),
            fabric,
        )
    for z in (-half + 0.08, half - 0.08):
        g.beam((0.104, z, 2.28), (end - 0.014, z, 2.496), 0.035, IRON, FAR)
    g.beam((end - 0.022, -half, 2.48), (end - 0.022, half, 2.48), 0.039, IRON, CLOSE)


def _fruit(g, x, v, y, r, mat):
    # Low polygon fruit with a full silhouette from above and street level.
    for p, q in sides(circle((x, v), r, 5)):
        g.tri((*p, y + 0.48 * r), (*q, y + 0.48 * r), (x, v, y), mat, TRIM)
        g.quad(
            (*p, y + 0.48 * r),
            (*q, y + 0.48 * r),
            (*q, y + 1.15 * r),
            (*p, y + 1.15 * r),
            mat,
            TRIM,
        )
        g.tri((*q, y + 1.15 * r), (*p, y + 1.15 * r), (x, v, y + 1.67 * r), mat, TRIM)


def _produce(g, x, v, y, d, w, k):
    r = min(d * 0.214, w * 0.143, 0.092)
    for i in range(6):
        u = x + (i // 3 - 0.5) * d * 0.46
        z = v + (i % 3 - 1) * w * 0.305 + 0.007 * sin(k + i)
        tint = FRUIT[k % 5]
        mat = (0, tuple(c - (i % 3) * 7 for c in tint))
        _fruit(g, u, z, y, r, mat)
        if i % 2:
            g.tri(
                (u, z, y + 1.5 * r),
                (u + r, z - 0.027, y + 1.9 * r),
                (u + 0.05, z + 0.031, y + 1.68 * r),
                GREEN,
                TRIM,
            )


def _flowers(g, x, v, y, d, w, k):
    r = min(0.169, d * 0.374, w * 0.422)
    top = y + 0.34 + 0.054 * (k % 3)
    lathe(g, x, v, [(y, r * 0.72), (top, r)], (32, (128, 147, 145)), FAR, 7)
    g.post((x, v), r * 0.986, top - 0.034, top - 0.019, GREEN, CLOSE, 7)
    for i in range(6):
        angle = k + i * tau / 5
        a, b = r * cos(angle), r * sin(angle)
        u, z = (x + a, v + b) if i < 5 else (x, v)
        h = top + 0.297 + 0.063 * ((i + k) % 3)
        g.quad(
            (x - 0.011, v, top - 0.032),
            (x + 0.011, v, top - 0.032),
            (u + 0.012, z, h),
            (u - 0.012, z, h),
            GREEN,
            CLOSE,
        )
        g.tri(
            (u, z, h - 0.031),
            (x + a * 1.17, v + b * 1.17, h + 0.063),
            (x, v, top),
            GREEN,
            CLOSE,
        )
        mat = (0, BLOOM[(k + i // 4) % 5])
        for p, q in sides(circle((u, z), 0.068, 6, angle)):
            g.tri((*p, h + 0.04), (*q, h + 0.04), (u, z, h - 0.041), mat, CLOSE)
        g.post((u, z), 0.022, h - 0.01, h + 0.023, BUTTER, TRIM, 4)


def _seafood(g, x, v, y, d, w, k):
    # Silver flanks on ice, dark dorsal stripe, forked tails and lemon.
    for i in (-1, 1):
        a = x + i * d * 0.22
        b = w * (0.45 if (k + i // 2) % 2 else -0.45)
        eye = (a, v + 0.58 * b, y + 0.069)
        belly = (a + 0.051, v + 0.17 * b, y + 0.034)
        back = (a - 0.058, v + 0.17 * b, y + 0.032)
        snout, tail = (a, v + b, y + 0.029), (a, v - 0.56 * b, y + 0.036)
        spine = (a - 0.018, v + 0.075 * b, y + 0.094)
        for p, q, colour in (
            (snout, belly, MILK),
            (belly, tail, ICE),
            (tail, back, IRON),
            (back, snout, IRON),
        ):
            g.tri(p, q, spine, colour, CLOSE)
            g.tri(q, p, (a, v, y), ICE, CLOSE)
        for s in (-1, 1):
            g.tri(
                tail,
                (a + s * 0.067, v - b, y + 0.029),
                (a, v - 0.78 * b, y + 0.044),
                IRON,
                CLOSE,
            )
        g.post(eye[:2], 0.013, eye[2] - 0.009, eye[2] + 0.012, INK, TRIM, 5)
    _fruit(g, x, v + w * 0.31, y, 0.04, BUTTER)


def _cheese(g, x, v, y, d, w, k):
    # Leave a wedge out of alternating wheels, exposing the pale cut faces.
    r = min(w * 0.438, d * 0.453, 0.236)
    mat = (CRUST, MILK, BERRY, BUTTER)[k % 4]
    ring = circle((x, v), r, 12, pi * 0.22)
    if k % 2:
        ring = ring[:10] + [(x, v)]
    g.solid(ring, y, y + 0.14, mat, CLOSE, cap=BUTTER if k % 2 else MILK)
    if k % 2:
        for i in (0, 9):
            u, z = ring[i]
            offset = -0.002 if i == 0 else 0.002
            g.wall(
                (x, v + offset),
                (u, z + offset * 2),
                y + 0.009,
                y + 0.13,
                MILK,
                TRIM,
            )
    else:
        g.post((x, v), r * 0.49, y + 0.14, y + 0.145, mat, TRIM, 7)


def _bread(g, x, v, y, d, w, k):
    for i in (-1, 1):
        u = x + i * d * 0.209
        r = min(0.074, d * 0.18)
        low, high = v - 0.382 * w, v + 0.382 * w
        # The scoring stands proud of the crust. Taper both baguette ends.
        ring = circle((u, y + r), r, 6)
        for a, b in sides(ring):
            g.quad(
                (a[0], low, a[1]),
                (a[0], high, a[1]),
                (b[0], high, b[1]),
                (b[0], low, b[1]),
                CRUST,
                CLOSE,
            )
            for z, t in ((low, v - 0.476 * w), (high, v + 0.476 * w)):
                g.tri((a[0], z, a[1]), (b[0], z, b[1]), (u, t, y + r), CRUST, CLOSE)
        for j in (-1, 0, 1):
            z = v + j * 0.202 * w
            g.quad(
                (u - r * 0.46, z - 0.031, y + 1.881 * r),
                (u + r * 0.46, z + 0.012, y + 1.881 * r),
                (u + r * 0.46, z + 0.035, y + 1.881 * r),
                (u - r * 0.46, z - 0.008, y + 1.881 * r),
                MILK,
                TRIM,
            )


def _pastry(g, x, v, y, d, w, k):
    r = min(0.155, d * 0.44, w * 0.39)
    for h, c in enumerate((CRUST, MILK, BERRY if k % 2 else INK)):
        g.post((x, v), r, y + h * 0.041, y + (h + 1) * 0.041, c, CLOSE, 9)
    for i in (-1, 0, 1):
        _fruit(g, x, v + i * r * 0.57, y + 0.123, 0.035, BERRY if k % 2 else BUTTER)


def _stalls(g, kind, seed, left, right, depth, paint):
    stock = {
        "primeur": _produce,
        "fleurs": _flowers,
        "poisson": _seafood,
        "fromage": _cheese,
        "boulangerie": _bread,
        "patisserie": _pastry,
    }[kind]
    cells = max(2, min(6, int((right - left) / 0.58)))
    step = (right - left) / cells
    reach = min(0.6, (depth - 0.242) * 0.5)
    for row in (0, 1):
        front = depth - 0.044 - row * reach
        top = (0.19 if kind == "fleurs" else 0.737) + row * 0.217
        g.box(front - reach + 0.002, left, front, right, 0, top, paint, cap=SLAT)
        if row == 0:
            for j in range(3):
                h = top * (0.21 + j * 0.28)
                g.wall(
                    (front + 0.009, right - 0.036),
                    (front + 0.009, left + 0.036),
                    h,
                    h + 0.037,
                    SLAT,
                    CLOSE,
                )
        for i in range(cells):
            k = seed + i + row * 3
            v = left + (i + 0.5) * step
            x = front - reach * 0.5
            w, d = step - 0.044, reach - 0.038
            h = top if kind == "fleurs" else top + 0.088
            if kind != "fleurs":
                lining = ICE if kind == "poisson" else WOOD
                g.box(
                    x - d / 2,
                    v - w / 2,
                    x + d / 2,
                    v + w / 2,
                    top,
                    h,
                    SLAT,
                    CLOSE,
                    cap=lining,
                )
                for z in (v - w / 2, v + w / 2):
                    g.wall((x - d / 2, z), (x + d / 2, z), h, h + 0.056, SLAT, CLOSE)
                g.wall(
                    (x + d / 2, v + w / 2),
                    (x + d / 2, v - w / 2),
                    h,
                    h + 0.042,
                    SLAT,
                    CLOSE,
                )
            stock(g, x, v, h, d, w, k)
            if row == 0 and i % 2 == seed % 2:
                # The black slate sits against the front board of the stall.
                g.wall(
                    (front + 0.018, v + 0.112),
                    (front + 0.018, v - 0.112),
                    top - 0.141,
                    top - 0.015,
                    INK,
                    CLOSE,
                )
                _letters(
                    g,
                    ("3,2", "4,9", "7,1")[k % 3],
                    front + 0.023,
                    v,
                    top - 0.075,
                    0.205,
                    0.013,
                    TRIM,
                    MILK,
                )
    if kind in ("patisserie", "fromage", "poisson"):
        g.wall((depth - 0.027, right), (depth - 0.027, left), 0.746, 1.279, CLEAR)
        g.box(
            depth - 0.044, left, depth - 0.012, right, 1.266, 1.297, BRASS, bottom=True
        )
        for z in (left + 0.022, right - 0.022):
            g.box(depth - 0.059, z - 0.019, depth - 0.01, z + 0.019, 0.718, 1.29, IRON)


def _bistrot(g, seed, left, right, depth, paint):
    count = max(1, int((right - left) / 1.53))
    for j in range(count):
        v = left + (j + 0.5) * (right - left) / count
        u = depth - 0.405 - 0.064 * ((seed + j) % 3)
        g.post((u, v), 0.19, 0, 0.044, IRON, FAR, 7)
        g.post((u, v), 0.045, 0.04, 0.701, IRON, FAR, 6)
        g.solid(circle((u, v), 0.29, 12), 0.69, 0.738, BRASS, FAR, bottom=True)
        g.post((u, v), 0.278, 0.736, 0.753, MILK, FAR, 12)
        for s in (-1, 1):
            # Two bentwood chairs facing one another, woven backs and seats.
            z = v + s * 0.501
            back = v + s * 0.708
            g.box(
                u - 0.203,
                z - 0.189,
                u + 0.203,
                z + 0.189,
                0.416,
                0.456,
                SLAT,
                bottom=True,
            )
            for a in (-1, 1):
                x = u + 0.174 * a
                g.box(
                    x - 0.015,
                    z - s * 0.169 - 0.015,
                    x + 0.015,
                    z - s * 0.169 + 0.015,
                    0,
                    0.428,
                    WOOD,
                )
                g.box(x - 0.016, back - 0.016, x + 0.016, back + 0.016, 0, 0.862, WOOD)
            g.box(
                u - 0.183,
                back - 0.022,
                u + 0.183,
                back + 0.022,
                0.634,
                0.857,
                paint,
                bottom=True,
            )
            for i in range(-2, 3):
                x = u + i * 0.062
                g.wall(
                    (x - 0.023, back + 0.025 * s),
                    (x + 0.023, back + 0.025 * s),
                    0.644,
                    0.845,
                    MILK,
                    TRIM,
                )
                g.quad(
                    (x - 0.018, z - 0.176, 0.459),
                    (x + 0.018, z - 0.176, 0.459),
                    (x + 0.018, z + 0.176, 0.459),
                    (x - 0.018, z + 0.176, 0.459),
                    paint,
                    TRIM,
                )
            x, a = u + s * 0.033, v + s * 0.139
            g.post((x, a), 0.091, 0.753, 0.769, MILK, TRIM, 8)
            g.solid(circle((x, a), 0.054, 8), 0.769, 0.844, MILK, TRIM, cap=INK)
            g.beam((x + 0.047, a, 0.823), (x + 0.082, a, 0.823), 0.019, MILK, TRIM)
        g.box(u - 0.197, v - 0.096, u - 0.093, v + 0.076, 0.753, 0.762, paint, TRIM)


def stand(g, kind, seed, width, depth, *, full=True, title=None, tint=None):
    """Add one stall to g in 0..depth, ±width/2, 0..3.60 m.

    With full=False, only the stall or café furniture is placed. The complete
    version reserves a closed door at +v for even seeds, -v for odd seeds.
    """
    if (
        kind not in FRONTS
        or not (2.4 <= width <= 5.4)
        or not (1.25 <= depth <= 1.90 if kind == "bistrot" else 0.95 <= depth <= 1.65)
    ):
        raise ValueError(f"Check the market stall: {kind}, {width=} {depth=}")
    names, a, b = FRONTS[kind]
    tint = tint or (a, b)[(seed // 2) % 2]
    paint, cloth = (48, tint), (0, tuple(c + 19 for c in tint))
    half = width / 2
    side = 1 if seed % 2 == 0 else -1
    left, right = -half + 0.029, half - 0.029
    if full:
        _front(g, kind, title or names[seed % 2], half, depth, side, paint, cloth)
        if side > 0:
            right -= 0.85
        else:
            left += 0.85
        bays = [(left, right)]
    else:
        # Existing IKAROS fronts have two display windows and a central
        # entrance. Leave a clear path between the furniture all the way
        # to the pair of door handles, including at the florist.
        if half < 1.96:
            raise ValueError("Two bays need a 3.92 m storefront")
        bays = [(left, -0.465), (0.465, right)]
    for i, (start, end) in enumerate(bays):
        if kind == "bistrot":
            _bistrot(g, seed + i, start, end, depth, paint)
        else:
            _stalls(g, kind, seed + i, start, end, depth, paint)
