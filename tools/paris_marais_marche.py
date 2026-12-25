"""Rue de Bretagne. December 2026 arrangement outside the closed market.

The gate follows the pre-fire photographs. Stall sizes, colours and the
temporary partition are an interpretation. Do not send pedestrians indoors.
"""

from itertools import pairwise
from math import cos, pi, sin

from paris_cite_letters import inscription
from paris_halles_mesh import (
    CLOSE,
    GLASS,
    IRON,
    LIME,
    MID,
    SHADE,
    STONE,
    TRIM,
    WOOD,
    ZINC,
)
from paris_marais_hotels import Face, tier

PINE = (32, (27, 74, 59))
RED = (0, (155, 44, 37))
WINE = (0, (114, 39, 38))
IVORY = (0, (239, 220, 181))
SLATS = (0, (183, 135, 85))
LEAF = (0, (72, 121, 55))
TOMATO = (0, (198, 58, 31))
CITRUS = (0, (244, 145, 44))
PINK = (0, (209, 99, 117))
CHEESE = (0, (244, 196, 88))


def lettering(g, text, x, v, y, step, colour=IVORY):
    inscription(g, lambda i, z, h: (x - i, z, h), text, y, v, step, colour, CLOSE)


def showcase(f, x, w, kind, column):
    # The window is a recessed shelf, separate from the street stalls.
    u = -x
    f.panel(u, w - 0.17, 9.43, 12.21, 0.161, (0, (60, 54, 46)))
    if column == 1:
        f.panel(u, w - 0.22, 9.28, 12.13, 0.185, GLASS)
        f.panel(u, 0.06, 9.28, 12.12, 0.213, kind)
        f.panel(u, w - 0.22, 11.67, 11.72, 0.224, kind)
        for side in (-1, 1):
            f.panel(u + 0.16 * side, 0.039, 10.03, 10.56, 0.23, IVORY, TRIM)
        return
    f.panel(u, w - 0.179, 11.73, 11.8, 0.185, (14, (235, 198, 116)), CLOSE)
    for k in range(3):
        y = 9.68 + k * 0.56
        f.band(u, w - 0.188, y, 0.081, 0.254, SLATS, CLOSE)
        if kind == RED:
            books = [
                PINE,
                IVORY,
                WINE,
                CITRUS,
                (0, (91, 127, 162)),
                (0, (142, 105, 73)),
            ]
            for i in range(15):
                cover = books[(3 * column + 5 * k + i + i // 4) % len(books)]
                x0 = u + ((i + 0.5) / 15.0 - 0.5) * (w - 0.21)
                height = 0.267 + 0.025 * ((i * 3 + k) % 7)
                f.panel(
                    x0,
                    (w - 0.21) / 15.0 - 0.012,
                    y + 0.045,
                    y + height,
                    0.23,
                    cover,
                    TRIM,
                )
                f.panel(x0, 0.068, y + 0.143, y + 0.165, 0.24, IVORY, TRIM)
        else:
            for i in range(5):
                x0 = u + ((i + 0.5) / 5.0 - 0.5) * (w - 0.22)
                mat = (
                    (LEAF, TOMATO, CITRUS)[(i + k) % 3]
                    if kind == WINE
                    else (IVORY, CHEESE)[(i + k) % 2]
                )
                f.panel(x0, (w - 0.32) / 5.0, y + 0.04, y + 0.26, 0.216, mat, CLOSE)
                f.panel(x0, 0.124, y + 0.08, y + 0.124, 0.23, WINE, TRIM)
    f.panel(u, 0.042, 9.52, 12.21, 0.274, IRON, CLOSE)
    f.panel(u, w - 0.23, 11.61, 11.71, 0.295, kind, CLOSE)


def storefront(g, h):
    # The low building in front of the old market was rendered as one blank
    # wall. Keep the adjacent apartment and the market's independent envelope.
    eaves = h["eaves"]
    g.box(1.81, -0.038, 29.52, 6.34, 7.36, eaves, LIME, cap=ZINC)
    tier(g, 1.81, 29.52, -0.038, 6.34, eaves, 0.0, h["shop"], mat=ZINC)
    f = Face(g, (0.0, -0.038), (-1.0, -0.038))
    for k in range(10):
        f.light(-3.39 - k * 2.7, 1.12, 13.43, 14.95, iron=True)
    for x, w, colour, title in [
        (7.58, 11.44, RED, "LIBRAIRIE"),
        (16.46, 6.32, WINE, "PRIMEURS"),
        (24.59, 9.89, PINE, "FROMAGERIE"),
    ]:
        g.box(x - w / 2, -0.18, x + w / 2, 0.01, 8.35, 12.96, colour)
        for i in range(4):
            u = x + (i - 1.5) * w / 4
            showcase(f, u, w / 4, colour, i)
        g.box(
            x - w / 2 - 0.04,
            -0.48,
            x + w / 2 + 0.04,
            0.03,
            12.92,
            13.09,
            colour,
            MID,
            bottom=True,
        )
        lettering(g, title, x, -0.224, 12.443, 0.075)
    # The sign's small arch and the closed leaves both face the pavement.
    for side in (-1, 1):
        u = 1.675 * side
        g.box(u - 0.192, -0.12, u + 0.192, 0.75, 8.0, 13.16, STONE)
        g.box(u - 0.24, -0.19, u + 0.24, 0.82, 13.1, 13.36, SHADE)
    g.box(-1.521, 0.39, 1.521, 0.62, 8.6, 11.04, PINE)
    for x in (-1.47, 0, 1.47):
        g.box(x - 0.04, 0.24, x + 0.04, 0.4, 9.0, 12.45, IRON)
    for i in range(19):
        u = -1.41 + i * 0.157
        g.box(u - 0.018, 0.32, u + 0.018, 0.38, 11.0, 12.28, PINE, MID)
    g.box(-1.53, 0.28, 1.53, 0.41, 12.25, 12.34, PINE)

    def crown(u):
        return 12.86 + 0.84 * (1 - (u / 1.76) ** 2)

    xs = [-1.76 + i * 0.22 for i in range(17)]
    for a, b in pairwise(xs):
        g.quad(
            (b, -0.092, crown(b)),
            (a, -0.092, crown(a)),
            (a, -0.092, crown(a) + 0.375),
            (b, -0.092, crown(b) + 0.375),
            PINE,
        )
    for z in (0.0, 0.39):
        g.strips([(x, -0.09, crown(x) + z) for x in xs], 0.048, IRON, MID)
    # Cast iron scroll and small municipal crest on the original entrance.
    g.box(-0.61, -0.14, 0.61, -0.02, 14.04, 14.57, PINE, MID)
    lettering(g, "PARIS", 0.0, -0.17, 14.21, 0.033, (0, (229, 126, 70)))
    for sign in (-1, 1):
        g.strips(
            [
                (sign * 0.5, -0.047, 14.42),
                (sign * 0.87, -0.047, 14.12),
                (sign * 1.41, -0.047, 13.63),
                (sign * 1.71, -0.047, 13.31),
            ],
            0.056,
            IRON,
            CLOSE,
        )
    inscription(
        g,
        lambda u, z, y: (-u, z, crown(-u) + y),
        "MARCHE DES ENFANTS ROUGES",
        0.138,
        -0.138,
        0.0278,
        (0, (244, 89, 37)),
        CLOSE,
    )


def stall(g, x, base, number, cloth):
    # All four tables stay behind the pedestrian strip at 2.3 m. The posts,
    # counter and awning can stop a drone, individual fruit is visual detail.
    g.box(x - 1.33, -2.0, x + 1.33, -0.74, base - 0.29, base + 0.88, WOOD, cap=SLATS)
    for side in (-1, 1):
        for v in (-0.43, -1.89):
            u = x + side * 1.445
            g.box(
                u - 0.031, v - 0.03, u + 0.031, v + 0.03, base - 0.27, base + 2.42, IRON
            )
        g.beam(
            (x + 1.49 * side, -0.23, base + 2.69),
            (x + 1.49 * side, -2.16, base + 2.36),
            0.07,
            IRON,
            MID,
        )
    for i in range(11):
        a, b = [x - 1.535 + 3.07 * j / 11 for j in (i, i + 1)]
        fabric = cloth if i % 2 == 0 else IVORY
        g.quad(
            (a, -0.24, base + 2.71),
            (b, -0.24, base + 2.71),
            (b, -2.14, base + 2.4),
            (a, -2.14, base + 2.4),
            fabric,
        )
        g.wall((b, -2.14), (a, -2.14), base + 2.21, base + 2.4, fabric, MID)
    for row in (0, 1):
        v = -1.72 + row * 0.56
        y = base + 0.895 + row * 0.133
        for i in range(4):
            c = x + (i - 1.5) * 0.636
            colours = (
                (CITRUS, TOMATO, LEAF, CITRUS),
                (LEAF, CITRUS, TOMATO, LEAF),
                (PINK, IVORY, RED, PINK),
                (CHEESE, IVORY, CHEESE, LIME),
            )[number]
            item = colours[(i + row) % 4]
            g.box(
                c - 0.293,
                v - 0.23,
                c + 0.293,
                v + 0.23,
                base + 0.846,
                y + 0.119,
                SLATS,
                CLOSE,
                cap=item,
            )
            if number == 3:
                g.post((c, v), 0.19, y + 0.12, y + 0.28, item, TRIM)
            elif number == 2:
                g.post((c, v), 0.17, y + 0.12, y + 0.34, PINE, CLOSE, 6)
                for r in range(4):
                    u, z = c + 0.105 * cos(r * pi / 2), v + 0.13 * sin(r * pi / 2)
                    g.beam((c, v, y + 0.31), (u, z, y + 0.68), 0.044, LEAF, TRIM)
                    g.post((u, z), 0.075, y + 0.63, y + 0.78, item, TRIM, 5)
            else:
                for r in range(5):
                    g.post(
                        (
                            c + 0.167 * cos(r * 2 * pi / 5),
                            v + 0.1 * sin(r * 2 * pi / 5),
                        ),
                        0.079,
                        y + 0.105,
                        y + 0.214,
                        item,
                        TRIM,
                        5,
                    )
            if row == 1 and i % 2 == 1:
                g.wall(
                    (c + 0.104, v - 0.21),
                    (c - 0.104, v - 0.21),
                    y + 0.216,
                    y + 0.36,
                    IRON,
                    TRIM,
                )
    for y in (0.16, 0.35, 0.55, 0.72):
        g.wall(
            (x + 1.285, -2.01),
            (x - 1.285, -2.01),
            base + y,
            base + y + 0.06,
            SLATS,
            CLOSE,
        )


def marche(g, h):
    storefront(g, h)
    for i, cloth in enumerate([RED, PINE, (0, (146, 72, 103)), (0, (192, 119, 51))]):
        stall(g, 4.87 + 3.48 * i, h["paving"] + i * 0.025, i, cloth)
