"""Rue de Charonne and rue de Lappe, timberwork, signs and period shop fronts.
Local axes point out of the building, to the viewer's left and up, in metres.
"""

import math
from itertools import pairwise

import numpy as np
from paris_halles_mesh import IRON, Mesh
from shops import GOLD, HI, LO, MED, _letters, facade, livery

C, L = "Rue de Charonne", "Rue de Lappe"
INK = (0, (25, 30, 34))
BRASS = (48, (167, 127, 69))
ENAMEL = (48, (20, 52, 94))
IVORY = (0, (224, 211, 178))
WARM = (14, (209, 146, 78))
MINT = (14, (105, 226, 198))
RUBY = (14, (186, 47, 31))
# The names here select objects on their surveyed walls. No photographic
# texture or sign bitmap is projected onto the façade.
FINISH = {
    "Chez Paul": ("CHEZ PAUL", (98, 36, 34), (149, 54, 45)),
    "Le Café du Passage": ("CAFÉ DU PASSAGE", (41, 63, 53), (55, 81, 65)),
    "Le Charonne": ("LE CHARONNE", (62, 47, 37), (134, 54, 46)),
    "Lily of Charonne": ("LILY", (32, 63, 69), (38, 70, 72)),
    "Le Chalet savoyard": ("CHALET SAVOYARD", (97, 60, 39), (110, 56, 38)),
    "Louloute": ("LOULOUTE", (103, 53, 47), (150, 72, 47)),
    "Les Cuves de Fauve": ("LES CUVES DE FAUVE", (28, 48, 86), (32, 57, 110)),
    "Patate Records": ("PATATE RECORDS", (167, 47, 32), (211, 168, 53)),
    "Tapisserie": ("TAPISSERIE", (94, 107, 92), (206, 194, 162)),
    "La Flèche Théâtre": ("LA FLÈCHE", (52, 46, 44), (129, 34, 29)),
    "La Belle Équipe": ("LA BELLE ÉQUIPE", (48, 83, 81), (62, 98, 95)),
    "La Baraque": ("LA BARAQUE", (47, 61, 58), (140, 50, 37)),
    "Bistrot Beyrouth": ("BISTROT BEYROUTH", (123, 61, 47), (166, 78, 40)),
    "Le Balajo": (" ", (26, 33, 37), (30, 44, 44)),
    "Le Gamin": ("LE GAMIN", (60, 46, 40), (127, 49, 39)),
    "Chez Pierrot": ("CHEZ PIERROT", (98, 37, 37), (164, 40, 35)),
    "Niki Club": ("NIKI CLUB", (40, 43, 58), (164, 53, 51)),
    "Red Factory": ("RED FACTORY", (90, 37, 31), (135, 47, 35)),
    "Folie Bastille": ("FOLIE BASTILLE", (42, 49, 56), (81, 47, 40)),
    "Havanita": ("BAR    HAVANITA    RESTO", (56, 34, 27), (79, 45, 37)),
    "Les Sans-Culottes": ("LES SANS-CULOTTES", (61, 45, 33), (75, 58, 44)),
    "Ferrailleurs": ("BAR DES FERRAILLEURS", (54, 36, 29), (63, 42, 37)),
    "Pause Café": ("PAUSE CAFÉ", (120, 45, 37), (150, 55, 43)),
    "Clamato": ("CLAMATO", (32, 75, 49), (42, 82, 61)),
    "Septime": ("SEPTIME", (35, 57, 68), (30, 60, 68)),
    "Ateliers": ("ATELIERS", (97, 53, 43), (121, 57, 40)),
}


def applies(street, p):
    return street == L or (street == C and 6140 < p[0] < 7000)


def plate(g, x, v, b, t, w, m, d=MED):
    g.quad(
        (x, v + w / 2, b), (x, v - w / 2, b), (x, v - w / 2, t), (x, v + w / 2, t), m, d
    )


def roundel(g, x, v, y, r, m, d=HI):
    for i in range(12):

        def at(j):
            a = math.pi * j / 6
            return (x, v + r * math.cos(a), y + r * math.sin(a))

        g.tri((x, v, y), at(i + 1), at(i), m, d)


def stripe(g, w, h, depth):
    top = h - 0.501
    lip = max(2.24, h - 0.884)
    if not depth:
        return
    v = w * 0.5 - 0.09
    n = int(w / 0.138) | 1
    for i in range(1, n, 2):
        a, b = v * (2 * i / n - 1), v * (2 * (i + 1) / n - 1)
        g.quad(
            (0.164, a, top + 0.011),
            (0.164, b, top + 0.011),
            (depth, b, lip + 0.011),
            (depth, a, lip + 0.011),
            IVORY,
            LO,
        )
        plate(
            g, depth + 0.006, (a + b) * 0.5, lip - 0.156, lip + 0.01, b - a, IVORY, LO
        )
    plate(g, depth + 0.016, 0, lip - 0.195, lip - 0.149, w - 0.18, (0, (116, 34, 32)))


def balajo(g, w, h):
    # Black enamel marquee, incandescent side blade and bent opaline tubes.
    r = w / 2
    g.box(0.17, -r + 0.04, 0.263, r - 0.04, h - 0.75, h + 0.38, INK, LO, bottom=True)
    for i in range(10):
        y = h - 0.69 + i * 0.107
        plate(g, 0.271, 0, y, y + 0.013, w - 0.16, (48, (56, 59, 57)))
    for y in [h - 0.746, h + 0.355]:
        plate(g, 0.279, 0, y, y + 0.021, w - 0.1, MINT)
    # Continuous hand-drawn strokes, rising slightly to the right.
    paths = [
        [
            (0, 1.9),
            (0.33, 2.4),
            (0.85, 2.62),
            (1.24, 2.56),
            (1.41, 2.29),
            (1.34, 1.86),
            (0.77, 1.34),
            (1.26, 1.35),
            (1.54, 1.03),
            (1.45, 0.59),
            (0.95, 0.11),
            (0.48, 0.01),
            (0.40, 0.16),
            (0.89, 2.22),
        ],
        [
            (1.48, 0.5),
            (1.8, 1.18),
            (2.09, 1.35),
            (2.27, 1.16),
            (2.15, 0.62),
            (1.82, 0.31),
            (1.62, 0.35),
            (1.65, 0.71),
        ],
        [
            (2.3, 1.38),
            (2.13, 0.42),
            (2.31, 0.27),
            (2.65, 0.54),
            (3.36, 2.21),
            (3.37, 2.57),
            (3.19, 2.62),
            (2.89, 2.13),
            (2.58, 0.65),
            (2.66, 0.3),
            (2.91, 0.37),
            (3.33, 1.2),
            (3.64, 1.36),
            (3.83, 1.12),
            (3.59, 0.48),
            (3.27, 0.3),
            (3.12, 0.51),
            (3.19, 0.89),
        ],
        [
            (3.88, 1.35),
            (3.69, 0.41),
            (3.9, 0.26),
            (4.36, 0.77),
            (4.52, 1.25),
            (4.27, -0.26),
            (3.93, -0.61),
            (3.81, -0.44),
            (4.12, -0.06),
            (4.86, 0.94),
            (5.16, 1.35),
            (5.46, 1.31),
            (5.6, 1),
            (5.48, 0.57),
            (5.17, 0.29),
            (4.94, 0.37),
            (4.96, 0.97),
            (5.24, 1.29),
            (5.46, 0.96),
            (5.88, 1.05),
        ],
    ]
    for path in paths:
        # Rounded bends keep the outline continuous when the player gets close.
        for _ in range(2):
            path = (
                [path[0]]
                + [
                    (x * k + u * (1 - k), y * k + v * (1 - k))
                    for (x, y), (u, v) in pairwise(path)
                    for k in (0.8, 0.2)
                ]
                + [path[-1]]
            )
        prev_v = prev_h = 0.0
        for (u, y), (a, b) in pairwise(path):
            p = (2.94 - u) * 0.76
            q = (2.94 - a) * 0.76
            j = h - 0.66 + y * 0.286 + u * 0.046
            k = h - 0.66 + b * 0.286 + a * 0.046
            l = 0.032 / max(0.001, math.hypot(p - q, j - k))
            dv = (k - j) * l
            dh = (p - q) * l
            g.quad(
                (0.312, p + dv, j + dh),
                (0.312, q + dv, k + dh),
                (0.312, q - dv, k - dh),
                (0.312, p - dv, j - dh),
                MINT,
                MED,
            )
            # Fill the external edge of the bend without overlapping the strips.
            if (u, y) != path[0]:
                for sign in (-1, 1):
                    g.tri(
                        (0.312, p, j),
                        (0.312, p + sign * prev_v, j + sign * prev_h),
                        (0.312, p + sign * dv, j + sign * dh),
                        MINT,
                        MED,
                    )
            prev_v, prev_h = dv, dh
    roundel(g, 0.32, -1.23, h + 0.064, 0.061, MINT, MED)
    v = r - 0.24
    g.box(
        0.08,
        v - 0.081,
        0.86,
        v + 0.081,
        h + 0.35,
        h + 3.46,
        (48, (100, 35, 28)),
        LO,
        bottom=True,
    )
    # Draw both faces in their own reading direction.
    from paris_montorgueil_marche import TYPE

    for side in (-1, 1):
        for i, ch in enumerate("BALAJO"):
            y = h + 3.17 - i * 0.493
            g.box(
                0.14,
                v + side * 0.088 - 0.004,
                0.801,
                v + side * 0.088 + 0.004,
                y - 0.223,
                y + 0.223,
                RUBY,
                MED,
            )
            for stroke in TYPE[ch]:
                pts = [
                    (
                        0.475 + side * (int(node[0]) - 1.5) * 0.084,
                        v + side * 0.114,
                        y + (int(node[1]) - 2) * 0.079,
                    )
                    for node in stroke.split()
                ]
                g.strips(pts, 0.043, WARM, MED)
    # Bronze double grille on the recessed dance hall entrance.
    plate(g, 0.136, 0, 0.06, h - 0.69, w - 0.265, INK, MED)
    for k in (-1, 1):
        for i in range(9):
            c = k * (0.087 + 0.28 * i)
            plate(g, 0.152, c, 0.08, h - 0.721, 0.03, BRASS, MED)
            for j in range(3):
                y = 0.49 + j * 0.67
                for sign in (-1, 1):
                    g.beam(
                        (0.166, c - 0.122, y + 0.14 * sign),
                        (0.166, c + 0.122, y + 0.37 * sign),
                        0.017,
                        BRASS,
                        HI,
                    )
        plate(g, 0.16, k * 0.071, 0.04, h - 0.713, 0.082, IRON, MED)
        g.post((0.201, k * 0.152), 0.026, 0.81, 1.31, BRASS, MED, 7)
    for y in [h + 0.5, h + 3.38]:
        g.box(0.12, v - 0.108, 0.88, v + 0.108, y, y + 0.045, GOLD, MED)


def fit(g, w, h, foot, kind, name, seed, canopy, street):
    style = FINISH.get(name, livery(kind, name, seed))
    label, paint = facade(g, w, h, foot, kind, name, seed, canopy, style)
    r = w / 2
    # Tapered ashlar bases and framed lower panels instead of a blank plinth.
    for sign in (-1, 1):
        width = r - 0.74
        v = sign * (r + 0.38) / 2
        plate(g, 0.100, v, 0.047, 0.259, width, INK, HI)
        plate(g, 0.109, v, 0.067, 0.24, width - 0.056, paint, HI)
        c = sign * (r - 0.075)
        for y in [0.31, h - 0.61]:
            g.box(
                0.12,
                c - 0.091,
                0.185,
                c + 0.091,
                y - 0.049,
                y + 0.048,
                paint,
                MED,
                bottom=True,
            )
            plate(g, 0.19, c, y - 0.011, y + 0.013, 0.175, BRASS, HI)
    if name == "Le Balajo":
        balajo(g, w, h)
        return "BALAJO", paint
    if name == "Chez Paul":
        stripe(g, w, h, canopy)
        # Recessed red side panel to the right of the awning. The plaster
        # behind it carries a procedural window that would otherwise be cut.
        g.box(
            -0.012,
            -r - 0.903,
            0.093,
            -r + 0.008,
            foot,
            h - 0.032,
            paint,
            LO,
            bottom=True,
        )
        plate(g, 0.106, -r - 0.458, 0.426, h - 0.429, 0.706, INK)
        _letters(g, "MENU", 0.114, -r - 0.458, h - 0.713, 0.548, 0.027, HI, IVORY)
        for j in range(10):
            base = h - 1.026 - j * 0.131
            plate(
                g,
                0.118,
                -r - 0.457,
                base,
                base + 0.014,
                0.44 - 0.069 * (j % 3),
                IVORY,
                HI,
            )
        g.box(
            0.093, -r - 0.92, 0.147, -r, h - 0.106, h + 0.006, BRASS, MED, bottom=True
        )
        lip = max(2.24, h - 0.884)
        plate(g, canopy + 0.025, 0, lip - 0.18, lip + 0.007, w - 0.18, IVORY)
        for k in (-1, 1):
            _letters(
                g,
                "CHEZ PAUL",
                canopy + 0.033,
                k * r * 0.52,
                lip - 0.083,
                w * 0.32,
                0.027,
                HI,
                (0, (116, 34, 32)),
            )
        # Painted slate menus on the pilasters beside the door.
        for k in (-1, 1):
            v = k * 0.708
            plate(g, 0.146, v, 0.903, 1.498, 0.32, BRASS)
            plate(g, 0.155, v, 0.924, 1.479, 0.285, INK)
            for j in range(8):
                y = 1.387 - 0.054 * j
                plate(g, 0.161, v, y, y + 0.009, 0.199 - 0.042 * (j % 3), IVORY, HI)
    if name == "Patate Records":
        for k, tint in [(-1, (201, 161, 39)), (1, (46, 112, 54))]:
            plate(g, 0.146, 0.49 * k, 0.052, h - 0.55, 0.09, (48, tint))
            for j in range(4):
                v = (0.93 + 0.47 * j) * k
                y = 1.09 + 0.18 * (j % 3)
                roundel(g, 0.137, v, y, 0.207, INK)
                roundel(g, 0.146, v, y, 0.081, (14, tint))
        plate(g, 0.145, 0, 0.07, 0.45, 0.91, (48, (221, 177, 49)))
    if name == "La Belle Équipe":
        for v in np.linspace(-r + 0.16, r - 0.16, 94):
            plate(g, 0.166, v, h - 0.5, h - 0.062, 0.016, (48, (57, 95, 90)), HI)
        g.box(0.146, -r, 0.84, r, h - 0.61, h - 0.552, paint, MED, bottom=True)
        g.beam(
            (0.852, -r, h - 0.583), (0.852, r, h - 0.583), 0.084, IVORY, MED, ends=True
        )
        for v in [-r * 0.69, 0, r * 0.69]:
            g.post((0.647, v), 0.018, h - 0.899, h - 0.575, IRON, HI, 6)
            g.post((0.647, v), 0.084, h - 0.957, h - 0.868, BRASS, MED, 9)
            g.post((0.647, v), 0.166, h - 1.026, h - 0.942, BRASS, MED, 10)
            g.post((0.647, v), 0.127, h - 1.068, h - 1.022, WARM, MED, 10)
    if street == L or name in (
        "Pause Café",
        "Septime",
        "Le Café du Passage",
        "Clamato",
    ):
        for k in (-1, 1):
            v = k * (r - 0.242)
            roundel(g, 0.188, v, h - 0.27, 0.164, BRASS, MED)
            roundel(g, 0.197, v, h - 0.27, 0.123, WARM, MED)
            if kind in ("bar", "pub", "restaurant", "cafe") and (seed // 3) % 3:
                for j in range(4):
                    c = k * (0.57 + (j + 0.5) * (r - 0.82) / 4)
                    plate(
                        g,
                        0.115,
                        c,
                        h - 1.106,
                        h - 0.849,
                        (r - 0.82) / 4 - 0.034,
                        (
                            14,
                            (
                                68 + 15 * ((seed + j) % 3),
                                51 + 10 * ((seed // 2) % 3),
                                31 + 17 * ((seed // 3) % 3),
                            ),
                        ),
                        HI,
                    )
        plate(g, 0.118, 0, h - 0.853, h - 0.827, w - 0.286, BRASS, MED)
    if (
        street == L
        and name not in ("Le Balajo",)
        and kind in ("bar", "pub", "nightclub", "restaurant")
        and seed % 3
    ):
        # Framed, two-sided illuminated blade. Leave the narrow lane clear.
        v = -r + 0.182
        g.box(0.02, v - 0.035, 0.897, v + 0.035, h + 0.258, h + 0.309, IRON, MED)
        g.beam((0.12, v, h + 0.484), (0.529, v, h + 0.29), 0.032, IRON, HI)
        icon = (seed // 3) % 4
        tint = (WARM, RUBY, MINT)[(seed // 17) % 3]
        y = h - 0.059
        if icon == 0:
            # Curved pub medallion. One small rim and a lit centre on each side.
            g.post((0.586, v), 0.018, y + 0.235, h + 0.258, IRON, MED, 6)
            for k in [-1, 1]:
                for rad, dist, mat in [
                    (0.256, 0.032, INK),
                    (0.231, 0.039, tint),
                    (0.203, 0.047, INK),
                    (0.091, 0.054, tint),
                ]:
                    for j in range(16):

                        def at(i, rad=rad, k=k, dist=dist):
                            return (
                                0.586 + rad * math.cos(i * math.pi / 8),
                                v + k * dist,
                                y + rad * math.sin(i * math.pi / 8),
                            )

                        g.tri((0.586, v + k * dist, y), at(j), at(j + 1), mat, MED)
        else:
            g.box(
                0.37,
                v - 0.066,
                0.841,
                v + 0.066,
                h - 0.292,
                h + 0.224,
                INK,
                MED,
                bottom=True,
            )
            for k in [-1, 1]:

                def tube(path, k=k):
                    g.strips(
                        [(0.604 + i, v + k * 0.09, y + j) for i, j in path],
                        0.025,
                        tint,
                        MED,
                    )

                if icon == 1:
                    tube(
                        [(-0.146, 0.167), (0, -0.013), (0.146, 0.167), (-0.146, 0.167)]
                    )
                    tube([(0, -0.013), (0, -0.107)])
                    tube([(-0.075, -0.107), (0.075, -0.107)])
                elif icon == 2:
                    tube(
                        [
                            (-0.14, -0.095),
                            (-0.05, 0.166),
                            (0.03, 0.011),
                            (0.126, 0.176),
                            (0.165, -0.095),
                            (-0.14, -0.095),
                        ]
                    )
                else:
                    tube(
                        [
                            (-0.091, -0.071),
                            (-0.091, 0.139),
                            (0.126, 0.179),
                            (0.126, -0.029),
                        ]
                    )
                    for x, z in [(-0.123, -0.092), (0.094, -0.046)]:
                        g.box(
                            0.604 + x - 0.045,
                            v + k * 0.09 - 0.01,
                            0.604 + x + 0.046,
                            v + k * 0.09 + 0.01,
                            y + z - 0.038,
                            y + z + 0.038,
                            tint,
                            MED,
                        )
    return label, paint


# Start and end are survey anchors, rounded to 10 cm here only. The actual
# wall endpoints below are read back from the packed mesh before fitting.
# Last fields give the centre station and clear width measured along the wall.
EXTRA = [
    (L, 5985, 330.8, 6010.6, 350.1, 5.1, 8.4, "fast_food", "CRÊPERIE"),
    (L, 5985, 330.8, 6010.6, 350.1, 18.1, 7.6, "bar", "BLUE BAY"),
    (L, 5985, 330.8, 6010.6, 350.1, 27.7, 7.4, "bar", "LE CHANTIER"),
    (L, 6002.9, 351.6, 5979, 333.7, 4.7, 7.8, "restaurant", "TI DODO"),
    (L, 6010.6, 350.1, 6017.2, 355.1, 4, 6.6, "restaurant", "PIZZA"),
    (L, 6015.6, 361.3, 6002.9, 351.6, 8.5, 11.8, "restaurant", "OPPA"),
    (L, 6029.7, 371.9, 6023.5, 367.2, 3.8, 6.7, "fast_food", "POULET"),
    (L, 6032.8, 366.9, 6036.9, 369.9, 2.52, 4.7, "bar", "Havanita"),
    (L, 6036.9, 369.9, 6050.7, 380.3, 4, 7.3, "pub", "SPORTS BAR"),
    (L, 6039.1, 378.9, 6029.7, 371.9, 5.73, 9.45, "bar", "L’IMPORTANT"),
    (L, 6049.1, 386.5, 6039.1, 378.9, 8.6, 7.42, "bar", "Ferrailleurs"),
    (L, 6050.7, 380.3, 6063.3, 389.8, 5.9, 8.5, "wine", "LA CAVE"),
    (L, 6063.3, 389.8, 6069.6, 394.6, 3.75, 6.5, "bar", "ZIGGY"),
    (L, 6068.6, 401.2, 6049.1, 386.5, 13, 9.4, "nightclub", "LE CLUB"),
    (L, 6087.9, 416.7, 6068.1, 402, 8.5, 9.7, "restaurant", "BISTROT"),
    (L, 6087.9, 416.7, 6068.1, 402, 18.6, 6.4, "wine", "VINS"),
    (L, 6092.8, 409.4, 6097.5, 412.9, 2.95, 5.45, "bar", "Les Sans-Culottes"),
    (L, 6099.9, 424.6, 6088.4, 416, 6.1, 10.3, "bar", "LE ZINC"),
    (L, 6123.8, 442.4, 6099.9, 424.6, 8, 7.9, "bar", "BAR À NENETTE"),
    (L, 6123.8, 442.4, 6099.9, 424.6, 19.5, 10.8, "pub", "LE FROGGY"),
    (L, 6119.7, 432, 6127.8, 438.1, 5, 8.5, "bar", "BAR DE NUIT"),
    (L, 6138.3, 453.3, 6123.8, 442.4, 5.4, 8.6, "bar", "L’OR EN BAR"),
    (L, 6144.9, 451, 6152.8, 457, 4.7, 8.3, "bar", "SOME GIRLS"),
    (L, 6152.8, 457, 6160.8, 462.9, 5.1, 7.3, "restaurant", "AMAZONAS"),
    (L, 6160.8, 462.9, 6168.5, 468.7, 5.2, 7.6, "clothes", "FRIPERIE"),
    (L, 6168.5, 468.7, 6181, 478.1, 5.6, 8.4, "restaurant", "RACHINY"),
    (L, 6181, 478.1, 6197.3, 490.3, 6, 9.8, "restaurant", "TSINGTAO"),
    (L, 6181, 478.1, 6197.3, 490.3, 15.4, 7.7, "fast_food", "PATATI PATATA"),
    (C, 6172, 574, 6165, 589, 8.9, 9.3, "clothes", "VESTIAIRE"),
    (C, 6182, 554, 6172, 574, 14.2, 9.36, "art", "GALERIE"),
    (C, 6189, 509, 6195, 496, 2.2, 3.72, "wine", "CAVE"),
    (C, 6274, 451, 6250, 458, 5.8, 7.7, "record", "DISQUES"),
    (C, 6315, 451, 6282, 449, 7, 9.5, "clothes", "COUTURE"),
    (C, 6340, 454, 6315, 453, 12, 8.7, "clothes", "MAISON"),
    (C, 6330, 444, 6344, 445, 7, 8.6, "clothes", "ATELIER"),
    (C, 6359.3, 439.1, 6372.8, 439, 8.6, 8.78, "cafe", "Pause Café"),
    (C, 6430, 438, 6446, 438, 6.3, 9.45, "clothes", "BOUTIQUE"),
    (C, 6446, 438, 6464, 439, 9.6, 8.8, "furniture", "MOBILIER"),
    (C, 6464, 439, 6492, 437, 14.3, 6.7, "tailor", "RETOUCHES"),
    (C, 6516, 453, 6504, 454, 5.12, 8.8, "gallery", "GALERIE"),
    (C, 6547, 435, 6567, 431, 2.69, 4.37, "bar", "LE BAR"),
    (C, 6597, 436, 6572, 442, 17, 8.5, "clothes", "LE COMPTOIR"),
    (C, 6612, 430, 6597, 435, 4.27, 7.45, "restaurant", "PARIS-HANOÏ"),
    (C, 6645, 406, 6654, 403, 4.61, 7.9, "hotel", "HÔTEL EXQUIS"),
    (C, 6678, 410.5, 6646, 420.2, 6.98, 12.97, "restaurant", "Septime"),
    (C, 6678, 410.5, 6646, 420.2, 17.42, 6.9, "restaurant", "Clamato"),
    (C, 6670, 398, 6692, 391, 14.8, 8.9, "art", "Ateliers"),
    (C, 6745, 393, 6732, 397, 9.8, 5.53, "bicycle", "CYCLES"),
    (C, 6774, 367, 6785, 363, 6.2, 8.37, "fast_food", "TRAITEUR"),
    (C, 6817, 352, 6835, 346, 10.1, 10.66, "bicycle", "LOCATION"),
    (C, 6835, 345, 6873, 332, 11, 11.3, "furniture", "MAISON"),
    (C, 6889, 341, 6861, 351, 19.74, 9.4, "gallery", "GALERIE"),
    (C, 6946, 321, 6912, 333, 7.3, 9.4, "cafe", "CAFÉ CRÈME"),
    (C, 6957, 304, 6965, 302, 4, 7, "bar", "LE BAR"),
    (C, 6970, 311, 6962, 314, 4.37, 7.45, "restaurant", "L’ARMAGNAC"),
    (C, 6964, 300, 6972, 297, 3.8, 7, "bakery", "BOULANGERIE"),
    (C, 6987.4, 305.2, 6970.3, 311.3, 9.5, 13.18, "restaurant", "CAFÉ DE CHARONNE"),
]


def passage(g, w, foot):
    # Recessed, closed gate. The source wall is solid at this location.
    r = w * 0.5
    g.box(-0.03, -r, 0.067, r, foot, 3.33, (21, (183, 165, 134)), LO, bottom=True)
    plate(g, 0.076, 0, foot, 2.86, w - 0.32, INK, LO)
    for k in (-1, 1):
        v = k * (w - 0.38) * 0.25
        plate(g, 0.082, v, foot, 2.85, w * 0.5 - 0.215, (48, (31, 60, 55)), MED)
        for t in [0.14, 1.44]:
            plate(g, 0.091, v, t, t + 1.132, w * 0.5 - 0.482, (48, (21, 46, 43)), MED)
            plate(
                g,
                0.10,
                v,
                t + 0.061,
                t + 1.068,
                w * 0.5 - 0.565,
                (48, (34, 66, 59)),
                MED,
            )
        roundel(g, 0.122, k * 0.126, 1.136, 0.055, BRASS)
    plate(g, 0.091, 0, 2.88, 3.32, w - 0.18, (48, (228, 216, 185)))
    _letters(g, "PASSAGE LHOMME", 0.106, 0, 3.137, w * 0.837, 0.042, MED, INK)
    plate(g, 0.118, 0, 2.91, 2.989, w - 0.36, ENAMEL, HI)


def extra(site, catalog, folder, chosen):
    walls = np.load(folder / "walls.npy")
    from scipy.spatial import cKDTree

    index = cKDTree(walls.reshape(-1, 4))
    data = EXTRA + [(C, 6274, 451, 6250, 458, 12.2, 3.6, "gate", "PASSAGE LHOMME")]
    from paris_montorgueil_marche import TYPE

    TYPE["À"] = (*TYPE["A"], "15 06")
    TYPE["Ï"] = (*TYPE["I"], "05 06", "35 36")
    for j, (street, x0, z0, x1, z1, s, w, kind, name) in enumerate(data):
        dist, i = index.query([x0, z0, x1, z1])
        if dist > 1.3:
            raise ValueError((dist, name))
        a, b = walls[i]
        t = b - a
        length = np.linalg.norm(t)
        t /= length
        u = t[::-1] * [-1, 1]
        assert s - w / 2 >= 0.07 and s + w / 2 <= length - 0.07, (name, length, s, w)
        p = a + t * s
        # Reject intrusions by a different frontage, including a corner shop.
        for _, _, _, title, x, z, _, width, *_ in chosen:
            delta = np.array([x, z]) - p
            if abs(delta @ u) < 0.36 and abs(delta @ t) < 0.5 * (w + width) + 0.08:
                raise ValueError((name, title, p, delta))
        h0 = np.array(
            [site.ground.height(*(p + t * d + u * 0.16)) for d in (-w / 2, 0, w / 2)]
        )
        y = h0.max()
        foot = h0.min() - y - 0.136
        h = 2.92 if x0 in (5985, 6678) else 3.2 if street == C else 3.07
        if x0 == 6678:
            h = 2.715
        depth = {
            "Pause Café": 1.09,
            "Les Sans-Culottes": 0.67,
            "CAFÉ DE CHARONNE": 1.19,
            "BOULANGERIE": 0.92,
        }.get(name, 0.0)
        seed = -(27001 + j)
        g = Mesh(lambda x: x)
        if kind == "gate":
            passage(g, w, foot)
            title = name
        else:
            title, wood, cloth = livery(kind, name, abs(seed))
            if name not in FINISH:
                FINISH[name] = (name, wood, cloth)
            title, _ = fit(g, w, h, foot, kind, name, abs(seed), depth, street)
        catalog.add(g, p, u, -t, y, street, seed, title)
        chosen.append([street, seed, kind, title, *p, y, w, depth, 0])


def sidewalk(site, catalog, chosen):
    """Three sizes of terraces. Test the clearance swept by each entire loop."""
    import shapely as sh
    from walks import routes

    tracks = [
        (sh.LineString([a, a + u * l]), r)
        for name, a, u, l, r, k in routes()
        if name in ("Charonne", "Lappe")
    ]
    seats = 0
    tables = {
        "CHEZ PAUL",
        "LA BELLE ÉQUIPE",
        "LOULOUTE",
        "PAUSE CAFÉ",
        "LE CHARONNE",
        "CAFÉ DU PASSAGE",
        "LES CUVES DE FAUVE",
        "CAFÉ DE CHARONNE",
        "L’ARMAGNAC",
        "BAR DES FERRAILLEURS",
        "LES SANS-CULOTTES",
        "LE GAMIN",
    }
    cane = (48, (148, 90, 48))
    for street, seed, kind, title, x, z, _, width, _, old in chosen:
        if title not in tables or not applies(street, (x, z)) or old:
            continue
        p = np.array([x, z])
        a, b = site.walls.geometries[site.walls.nearest(sh.Point(p))].coords
        t = np.array(b) - a
        t /= np.linalg.norm(t)
        u = t[::-1] * [-1, 1]
        cushion = (
            0,
            (123, 48, 41) if title in ("CHEZ PAUL", "PAUSE CAFÉ") else (33, 77, 69),
        )
        places = [-width / 2 + 0.92, width / 2 - 0.92]
        if width > 8:
            places.extend([-1.45, 1.45])
        for v in places:
            pt = p - t * v
            for depth in [0.755, 0.593, 0.478]:
                radius = 0.265 if depth > 0.625 else 0.203
                offsets = np.array(
                    [
                        pt + t * j + u * i
                        for i, j in [
                            (depth - radius, -0.75),
                            (depth - radius, 0.75),
                            (depth + radius, 0.75),
                            (depth + radius, -0.75),
                        ]
                    ]
                )
                shape = sh.Polygon(offsets)
                if site.occupied(shape, True) or site.distance(offsets).max() > -0.27:
                    continue
                if min(s.distance(shape) - r for s, r in tracks) < 0.536:
                    continue
                ground = [site.ground.height(*q) for q in offsets]
                if max(ground) - min(ground) > 0.089:
                    continue
                break
            else:
                continue
            base = site.ground.height(*(pt + u * depth))
            g = Mesh(lambda x: x)
            g.post((depth, 0), 0.156, -0.087, 0.047, IRON, MED, 7)
            g.post((depth, 0), 0.033, 0.044, 0.712, IRON, MED, 6)
            g.post((depth, 0), radius, 0.703, 0.744, BRASS, MED, 12)
            g.post((depth, 0), radius - 0.012, 0.741, 0.753, IVORY, MED, 12)
            # Espresso and saucer, no gravity-defying cups at the kerb.
            g.post((depth, 0.087), 0.078, 0.753, 0.764, IVORY, HI, 9)
            g.post((depth, 0.087), 0.042, 0.763, 0.83, IVORY, HI, 9)
            g.post((depth, 0.087), 0.035, 0.83, 0.836, (0, (60, 35, 19)), HI, 9)
            for s in (-1, 1):
                g.box(
                    depth - 0.171,
                    0.47 * s - 0.165,
                    depth + 0.171,
                    0.47 * s + 0.165,
                    0.402,
                    0.446,
                    cushion,
                    MED,
                    bottom=True,
                )
                for k in (-1, 1):
                    q = depth + 0.151 * k
                    g.box(
                        q - 0.014,
                        0.319 * s - 0.014,
                        q + 0.014,
                        0.319 * s + 0.014,
                        -0.079,
                        0.405,
                        cane,
                        MED,
                    )
                    g.beam(
                        (q, s * 0.599, -0.082), (q, s * 0.653, 0.817), 0.033, cane, MED
                    )
                # Round shoulders of bentwood café chairs.
                g.strips(
                    [
                        (depth + dx, s * z, h)
                        for dx, z, h in [
                            (-0.15, 0.653, 0.806),
                            (-0.116, 0.658, 0.867),
                            (0, 0.669, 0.887),
                            (0.116, 0.658, 0.867),
                            (0.15, 0.653, 0.806),
                        ]
                    ],
                    0.033,
                    cane,
                    MED,
                )
                for y in (0.644, 0.743):
                    g.box(
                        depth - 0.159,
                        0.65 * s - 0.018,
                        depth + 0.159,
                        0.65 * s + 0.018,
                        y,
                        y + 0.073,
                        cushion,
                        MED,
                    )
                    for k in range(7):
                        q = depth + 0.041 * (k - 3)
                        g.beam(
                            (q - 0.012, 0.672 * s, y + 0.01),
                            (q + 0.011, 0.672 * s, y + 0.056),
                            0.013,
                            IVORY,
                            HI,
                        )
            catalog.add(g, pt, u, -t, base, street, seed, "guéridon")
            seats += 2
    print("terrace seats", seats)
