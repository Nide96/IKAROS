"""Porches, ateliers et portique de la rue de la Lune. Repères du relevé de Sainte-Foy."""

from itertools import pairwise
from math import cos, sin, pi
import numpy as np
from paris_boulevards_detail import place, BULB, IVORY
from paris_halles_mesh import (
    Mesh,
    STONE,
    LIME,
    SHADE,
    IRON,
    GLASS,
    FAR,
    CLOSE,
    TRIM,
    ZINC,
)
from paris_industrial import lathe
from paris_montorgueil_marche import _letters

BLUE = (0, (25, 52, 94))
SAGE = (0, (100, 121, 106))
DOOR = (48, (101, 33, 37))
WARM = (0, (215, 187, 142))


def portal(g, end, y):
    # The cut planes are perpendicular to the passage. The fronts follow
    # the oblique walls of 15537/90 and 14212/580 respectively.
    p = Mesh(np.asarray)
    for s in (-1, 1):
        m = s * 0.82
        p.box(-0.25, m - 0.12, 0.13, m + 0.12, -0.2, 3.04, STONE)
        p.box(-0.21, m - 0.16, 0.16, m + 0.16, -0.19, 0.47, SHADE)
        p.box(-0.18, m - 0.165, 0.175, m + 0.165, 2.52, 2.67, LIME)
        if end:
            # OSM node 12944267846. Clear width between the two inner posts.
            p.box(-0.092, s * 0.425 - 0.025, 0.05, s * 0.425 + 0.025, -0.10, 2.45, IRON)
            for h in (0.18, 1.07, 2.26):
                p.beam((0, s * 0.44, h), (0, s * 0.74, h), 0.045, IRON, FAR)
            for v in (0.50, 0.58, 0.66):
                p.beam((0, s * v, 0.05), (0, s * v, 2.46), 0.023, IRON, CLOSE)
    p.box(-0.21, -0.74, 0.07, 0.74, 2.43, 2.96, IRON, bottom=True)
    p.box(-0.27, -1, 0.19, 1, 2.94, 3.24, LIME, bottom=True)
    p.box(0.065, -0.698, 0.091, 0.698, 2.53, 2.87, BLUE, CLOSE)
    _letters(p, "PASSAGE SAINTE-FOY", 0.095, 0, 2.70, 1.30, 0.022, TRIM, IVORY)

    def align(pts):
        pts[:, :, :2] *= 1 if end else -1
        pts[:, :, 0] += (
            10.876 - 0.213 * pts[:, :, 1] if end else 0.655 + 0.097 * pts[:, :, 1]
        )
        pts[:, :, 2] += y

    place(g, p, align)


def court(g, a, b, y):
    # Recessed atelier glazing, grille, rainwater pipe and a planted pot.
    for s in (-1, 1):
        v = s * 1.12
        g.wall((a, v), (b, v), y - 0.5, 11.44, LIME)
        g.box(a + 0.03, v - 0.054, b - 0.03, v + 0.054, 11.39, 11.53, ZINC, CLOSE)
        g.post((a + 0.15, s * 1.005), 0.052, y - 0.19, 11.51, IRON, CLOSE)
        for u in np.linspace(a + 0.89, b - 0.9, int((b - a) / 2)):
            g.wall(
                (u - 0.61, s * 1.092), (u + 0.61, s * 1.092), y + 0.69, y + 2.35, GLASS
            )
            for h in (0.66, 1.85, 2.37):
                g.beam(
                    (u - 0.69, s * 1.04, h + y),
                    (u + 0.69, s * 1.04, h + y),
                    0.065,
                    SAGE,
                    CLOSE,
                )
            for x in (u - 0.653, u, u + 0.653):
                g.beam(
                    (x, s * 1.04, y + 0.65), (x, s * 1.04, y + 2.38), 0.058, SAGE, CLOSE
                )
        for u in (a, b):
            g.wall((u, s * 0.725), (u, v), y - 0.4, 11.33, STONE)
        x = a + 0.56 if s > 0 else b - 0.46
        lathe(
            g,
            x,
            0.87 * s,
            [(y - 0.18, 0.135), (y + 0.26, 0.19), (y + 0.30, 0.20)],
            DOOR,
            CLOSE,
            10,
            cap=True,
        )
        for t in np.arange(10) * 2.4:
            g.beam(
                (x, s * 0.87, y + 0.26),
                (
                    x + 0.16 * sin(t),
                    s * 0.87 + 0.14 * cos(t),
                    y + 0.61 + 0.19 * sin(3 * t),
                ),
                0.078,
                SAGE,
                CLOSE,
            )
    for u in (a, b):
        g.wall((u, -1.12), (u, 1.12), 11.33, 11.65, STONE)


def passage(main, bend, length, joint, w, wells):
    g = Mesh(main.world)
    portal(g, False, 8.09)
    # Each straight section ends at the bisector of the turn. No divider
    # across the elbow, even on the inside of the bend.
    a = 0.63
    for b, c in [*wells, (length, None)]:
        last = c is None
        top = 14.05 if last else 11.65
        for s in (-1, 1):
            v = s * w
            end = b - joint * v if last else b
            g.wall((a, v), (end, v), 7.8, top, IVORY)
            for u in np.arange(a + 1.05, b - 0.8, 2.76):
                y = main.floor(u)
                if 57 < u < 63:
                    continue
                g.wall(
                    (u - 0.37, s * 0.70),
                    (u + 0.37, s * 0.70),
                    y - 0.08,
                    y + 2.17,
                    SAGE,
                    CLOSE,
                )
                for x in (u - 0.39, u + 0.39):
                    g.beam(
                        (x, s * 0.68, y - 0.08),
                        (x, s * 0.68, y + 2.21),
                        0.056,
                        IRON,
                        CLOSE,
                    )
                g.beam(
                    (u - 0.42, s * 0.68, y + 2.18),
                    (u + 0.42, s * 0.68, y + 2.18),
                    0.067,
                    IRON,
                    CLOSE,
                )
                g.beam(
                    (u - 0.21, s * 0.645, y + 0.91),
                    (u - 0.21, s * 0.645, y + 1.11),
                    0.034,
                    IVORY,
                    TRIM,
                )
        # The sloping ceiling clears the stair noses and meets the upper landing.
        stations = (
            [(a, 11.65), (b, top)]
            if not last
            else [(a, 11.65), (57, 11.65), (61.2, 14.05), (b, top)]
        )
        for (u, y), (r, h) in pairwise(stations):
            shift = joint * w if last and r == b else 0
            g.quad((u, -w, y), (r + shift, -w, h), (r - shift, w, h), (u, w, y), LIME)
        for u in np.arange(a + 0.65, b - 0.29, 2.8):
            h = np.interp(u, *zip(*stations))
            g.box(u - 0.08, -w, u + 0.08, w, h - 0.14, h + 0.02, WARM, bottom=True)
            g.box(
                u - 0.14,
                -0.16,
                u + 0.14,
                0.16,
                h - 0.21,
                h - 0.13,
                BULB,
                CLOSE,
                bottom=True,
            )
        if not last:
            court(g, b, c, main.floor((b + c) / 2))
            a = c
    rail(g, main, -0.635, 58.08, 62.28)
    yield g
    g = Mesh(bend.world)
    portal(g, True, 10.99)
    for s in (-1, 1):
        g.wall(
            (s * w * joint, s * w), (10.90 - 0.213 * s * w, s * w), 10.72, 14.05, LIME
        )
    g.quad(
        (-w * joint, -w, 14.05),
        (10.90 + 0.213 * w, -w, 14.05),
        (10.90 - 0.213 * w, w, 14.05),
        (w * joint, w, 14.05),
        IVORY,
    )
    for u in (1, 3.5, 6, 8.5, 10):
        g.box(u - 0.07, -w, u + 0.07, w, 13.91, 14.08, STONE, bottom=True)
        g.box(u - 0.09, -0.13, u + 0.09, 0.13, 13.83, 13.92, BULB, CLOSE, bottom=True)
    yield g


def rail(g, s, v, a, b):
    low, high = s.floor(a) + 0.98, s.floor(b) + 0.98
    for u in np.linspace(a, b, 5):
        h = np.interp(u, (a, b), (low, high))
        g.post((u, v), 0.036, s.floor(u) - 0.1, h, IRON, FAR)
    g.beam((a, v, low), (b, v, high), 0.078, IRON, FAR, ends=True)
    g.beam((a, v, low - 0.39), (b, v, high - 0.39), 0.035, IRON, CLOSE)


def railings(s):
    g = Mesh(s.world)
    # Retaining curb, with a planar coping that rises alongside each rail.
    for sign, edge in ((-1, s.bounds[1]), (1, s.bounds[3])):
        end = s.risers[-1] + 0.2
        y, z = s.floor(0) + 0.16, s.floor(end) + 0.16
        far = edge + 0.16 * sign
        g.quad((0, edge, y), (0, far, y), (end, far, z), (end, edge, z), STONE)
        for v in (edge, far):
            g.quad((0, v, y - 1), (0, v, y), (end, v, z), (end, v, y - 0.45), SHADE)
        for u, h in ((0, y), (end, z)):
            g.wall((u, edge), (u, far), y - 1, h, STONE)
    for v in (s.bounds[1] + 0.105, s.bounds[3] - 0.105):
        rail(g, s, v, -0.03, s.risers[-1] + 0.2)
    return g


def church(s):
    g = Mesh(s.world)
    # The two freestanding shafts frame the open interval between the iron screens.
    g.wall((4.43, -6.09), (4.43, 6.09), 18.6, 29.61, STONE)
    g.quad(
        (0, -6.06, 29.61),
        (4.44, -6.06, 29.61),
        (4.44, 6.06, 29.61),
        (0, 6.06, 29.61),
        SHADE,
    )
    for side in (-1, 1):
        g.wall((0, side * 6.05), (4.46, side * 6.05), 18.15, 29.61, STONE)
        v = 2.14 * side
        g.box(0.21, v - 0.79, 1.79, v + 0.79, 18.43, 19.74, SHADE)
        lathe(
            g,
            1,
            v,
            [
                (19.74, 0.765),
                (19.94, 0.76),
                (20.12, 0.693),
                (28.89, 0.587),
                (29.03, 0.638),
                (29.11, 0.63),
                (29.35, 0.778),
            ],
            LIME,
            FAR,
            22,
        )
        g.box(0.19, v - 0.81, 1.81, v + 0.81, 29.35, 29.63, STONE, bottom=True)
        for y in np.arange(20.64, 28.8, 0.64):
            r = 0.70 - (y - 20) * 0.012
            lathe(g, 1, v, [(y, r), (y + 0.022, r)], STONE, CLOSE, 22)
        for z in np.arange(2.87, 6.02, 0.16):
            g.post(
                (0.69, z * side),
                0.023,
                19.16,
                22.17 + 0.12 * cos(z * 19.64),
                IRON,
                FAR,
                4,
            )
        for y in (19.57, 21.64, 21.91):
            g.beam((0.69, 2.82 * side, y), (0.69, 6.07 * side, y), 0.072, IRON, FAR)
        g.box(4.05, side * 1.62 - 0.16, 4.4, side * 1.62 + 0.16, 19.25, 25.39, LIME)
        for y in np.arange(19.5, 24.56, 0.99):
            for z in (0.395, 1.087):
                g.box(
                    4.25,
                    z * side - 0.284,
                    4.34,
                    z * side + 0.284,
                    y,
                    y + 0.82,
                    DOOR,
                    CLOSE,
                )
        g.box(-0.23, side * 6.29 - 0.25, 0.23, side * 6.29 + 0.25, 18.42, 29.8, STONE)
        for y in (29.78, 30.18):
            g.beam(
                (-0.56, 0, y + 3.33),
                (-0.56, side * 7.31, y + 1.24),
                0.225,
                LIME,
                FAR,
                ends=True,
            )
    g.box(4.33, -1.51, 4.45, 1.51, 19.24, 25.19, (0, (66, 20, 24)))
    g.box(4, -1.93, 4.47, 1.93, 25.18, 25.55, LIME, bottom=True)
    g.box(-0.48, -7.12, 0.22, 7.12, 29.51, 30.91, STONE, bottom=True)
    g.tri((-0.46, -7.31, 30.90), (-0.46, 7.31, 30.90), (-0.46, 0, 33.23), LIME)
    g.box(-0.72, -7.36, 0.2, 7.36, 30.74, 31.05, LIME, bottom=True)
    for v in np.arange(-6.64, 6.9, 0.61):
        g.box(-0.54, v - 0.09, -0.45, v + 0.09, 29.91, 30.59, LIME, CLOSE)

    # The west flank follows the original long wall (block 14185, triangle 971).
    def edge(u):
        return 12.701 - 0.0136 * u

    for y in (21.95, 28.30):
        g.beam(
            (0.02, edge(0.02) + 0.08, y), (37.4, edge(37.4) + 0.08, y), 0.25, LIME, FAR
        )
    for x in np.linspace(3.1, 34.56, 7):

        def window(a, y):
            return (a, edge(a) + 0.105, y)

        ring = [
            window(x + 1.43 * cos(t), 26.57 + 1.43 * sin(t))
            for t in np.linspace(0, pi, 15)
        ]
        g.quad(window(x - 1.43, 22.1), window(x + 1.43, 22.1), ring[0], ring[-1], GLASS)
        for a, b in pairwise(ring):
            g.tri(window(x, 26.57), a, b, GLASS)
        g.strips(
            [window(x + 1.43, 22.1), *ring, window(x - 1.43, 22.1)], 0.164, STONE, FAR
        )
        for a in (x - 0.75, x, x + 0.75):
            g.beam(window(a, 22.1), window(a, 27.75), 0.057, IRON, CLOSE)
        for y in (23.3, 24.51, 25.72, 26.57):
            g.beam(window(x - 1.43, y), window(x + 1.43, y), 0.052, IRON, CLOSE)
    return g


def tower(porch):
    # The roof returns narrow around this point at 40, 42 and 45 local metres.
    x, z = 40.55, 10.66
    g = Mesh(lambda a: porch.world(a + [x, z]))
    for r, a, b, material in [
        (2.92, 18.05, 30.23, STONE),
        (3.10, 30.23, 30.54, LIME),
        (2.74, 30.54, 38.52, STONE),
        (2.93, 38.52, 38.85, LIME),
        (3.12, 38.85, 39.12, SHADE),
    ]:
        g.box(-r, -r, r, r, a - 0.023, b, material, bottom=a > 19)
    for i in range(4):
        face = Mesh(np.asarray)
        for sign in (-1, 1):
            v = 2.27 * sign
            face.box(2.61, v - 0.245, 2.88, v + 0.245, 30.5, 38.57, LIME)
            face.box(2.62, v - 0.331, 2.94, v + 0.331, 37.97, 38.38, SHADE)
        ring = [
            (2.765, 1.45 * cos(t), 36.52 + 1.45 * sin(t))
            for t in np.linspace(0, pi, 17)
        ]
        face.wall((2.765, -1.45), (2.765, 1.45), 31.14, 36.52, IRON)
        for a, b in pairwise(ring):
            face.tri((2.765, 0, 36.52), a, b, IRON)
        face.strips(
            [(2.765, 1.45, 31.14), *ring, (2.765, -1.45, 31.14)], 0.235, LIME, FAR
        )
        for h in np.arange(31.48, 37.74, 0.51):
            w = (1.45**2 - max(h - 36.52, 0) ** 2) ** 0.5
            face.quad(
                (2.962, -w, h - 0.13),
                (2.962, w, h - 0.13),
                (2.776, w, h + 0.14),
                (2.776, -w, h + 0.14),
                ZINC,
            )

        def orient(pts):
            pts[:, :, :2] = pts[:, :, :2] @ np.linalg.matrix_power([[0, 1], [-1, 0]], i)

        place(g, face, orient)
    lathe(
        g,
        0,
        0,
        [(39.04, 2.86), (39.55, 2.39), (40.47, 1.98), (41.53, 1.71), (42.14, 0.86)],
        ZINC,
        FAR,
        16,
    )
    lathe(
        g,
        0,
        0,
        [(42.1, 0.94), (42.36, 0.98), (42.51, 0.71), (44.03, 0.71), (44.18, 0.92)],
        SHADE,
        FAR,
        12,
    )
    lathe(
        g,
        0,
        0,
        [(44.13, 1.05), (44.64, 0.95), (45.11, 0.62), (45.39, 0.14), (46.64, 0.05)],
        ZINC,
        FAR,
        16,
        cap=True,
    )
    g.beam((0, -0.365, 46.14), (0, 0.365, 46.14), 0.095, IRON, FAR)
    return g
