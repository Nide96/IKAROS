"""Townhouses of the Marais. Original geometric studies from LiDAR and photographs.

The structures, sloping roofs and passages are permanent. Mullions, carving,
dormer casings and ironwork are progressively disclosed by the city renderer.
"""

from itertools import pairwise
from math import cos, pi, sin, tau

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
    SLATE,
    STONE,
    TRIM,
    WARM,
    ZINC,
    plane,
    rectangle,
)
from paris_industrial import disc, loft, pipe
from paris_maraisnord_survey import BEDS, WALLACE
from paris_statues import bulb, frame, robed

CUT = (21, (217, 202, 177))
PALE = (21, (232, 217, 192))
DARK = (19, (50, 67, 73))
FRAME = (0, (178, 174, 151))
LEAD = (43, (91, 101, 109))
ROOF = (10, (66, 75, 91), 128)


class Face:
    """An outward facing facade with a horizontal abscissa in metres."""

    def __init__(self, g, start, end):
        self.g = g
        self.p, self.width = plane(start, end)

    def panel(self, u, width, lo, hi, depth, material, reach=MID):
        p, w = self.p, width / 2
        self.g.quad(
            p(u - w, lo, depth),
            p(u + w, lo, depth),
            p(u + w, hi, depth),
            p(u - w, hi, depth),
            material,
            reach,
        )

    def band(self, u, width, h, height, depth, material=CUT, reach=MID):
        a, b = u - width / 2, u + width / 2
        self.g.beam(
            self.p(a, h, depth / 2),
            self.p(b, h, depth / 2),
            depth,
            material,
            reach,
            height,
            True,
        )

    def light(self, u, w, low, high, depth=0.0, *, iron=False, door=False):
        a, b = u - w / 2, u + w / 2
        p = self.p
        self.panel(u, w + 0.16, low - 0.06, high + 0.09, depth + 0.026, SHADE)
        self.panel(u, w, low, high, depth + 0.061, DARK if door else GLASS)
        self.band(u, w + 0.36, low - 0.066, 0.135, 0.245 + depth, LIME)
        self.band(u, w + 0.32, high + 0.111, 0.14, 0.195 + depth, CUT, CLOSE)
        for k in (a - 0.06, b + 0.06):
            self.g.beam(
                p(k, low, depth + 0.092),
                p(k, high + 0.075, depth + 0.092),
                0.115,
                CUT,
                CLOSE,
            )
        self.panel(u, 0.06, low, high, depth + 0.108, FRAME, CLOSE)
        for k in (u - w * 0.255, u + w * 0.255):
            self.panel(k, 0.033, low, high, depth + 0.102, FRAME, TRIM)
        for y in np.linspace(low, high, max(4, round((high - low) / 0.55) + 1))[1:-1]:
            self.panel(u, w, y - 0.019, y + 0.019, depth + 0.12, FRAME, TRIM)
        if iron:
            for y in (low + 0.08, low + 0.73):
                self.band(u, w + 0.21, y, 0.048, depth + 0.252, IRON, CLOSE)
            for x in np.linspace(a, b, 11):
                self.panel(x, 0.038, low + 0.07, low + 0.74, depth + 0.205, IRON, TRIM)

    def oculus(self, u, h, radius, depth=0.1):
        p = self.p
        outline = [
            p(u + radius * cos(a), h + radius * sin(a), depth)
            for a in np.linspace(0, tau, 13)
        ]
        for a, b in pairwise(outline):
            self.g.tri(p(u, h, depth), a, b, DARK, MID)
        self.g.strips(outline, 0.13, PALE, CLOSE)
        self.panel(u, 0.042, h - radius, h + radius, depth + 0.025, FRAME, TRIM)
        self.panel(u, 2 * radius, h - 0.025, h + 0.025, depth + 0.026, FRAME, TRIM)

    def crest(self, u, w, h, rise, curved=False, base=0.14):
        # A projecting tympanum, including the sloped cornice return.
        p = self.p
        positions = np.linspace(-1.0, 1.0, 17 if curved else 3)
        cap = []
        for x in positions:
            z = rise * (1.0 - (x * x if curved else abs(x)))
            cap.append(p(u + w * x / 2, h + z, base))
        for a, b in pairwise(cap):
            self.g.tri(a, b, p(u, h - 0.05, base), WARM, FAR)
        self.band(u, w + 0.18, h, 0.26, base + 0.14, LIME, FAR)
        self.g.strips(cap, 0.28, PALE, FAR)
        self.g.strips([(x, z, y - 0.19) for x, z, y in cap], 0.12, SHADE, MID)
        self.oculus(u, h + 0.405 * rise, min(0.47, rise * 0.23), base + 0.16)


def tier(g, a, b, lo, hi, eave, bend, ridge, *, slope=1.38, inset=2.1, mat=ROOF):
    """A four-sided pitched or broken roof. No rectangle spanning a courtyard."""
    m = (lo + hi) * 0.5
    k = min(slope, (hi - lo) * 0.36, (b - a) * 0.30)
    r = min(inset, (b - a) * 0.45)

    def ring(x, z, X, Z, h):
        return [(u, v, h) for u, v in rectangle(x, z, X, Z)]

    surfaces = [ring(a - 0.17, lo - 0.17, b + 0.17, hi + 0.17, eave)]
    if bend > eave:
        surfaces.append(ring(a + k, lo + k, b - k, hi - k, bend))
    surfaces.append(ring(a + r, m - 0.075, b - r, m + 0.075, ridge))
    loft(g, surfaces, mat, FAR)
    g.beam((a + r, m, ridge), (b - r, m, ridge), 0.22, LEAD, FAR, 0.16, True)
    for i in range(4):
        g.strips([s[i] for s in surfaces], 0.112, ZINC, MID)


def chimney(g, x, z, base, top):
    g.box(x - 0.52, z - 0.95, x + 0.52, z + 0.95, base, top - 0.23, WARM)
    g.box(x - 0.63, z - 1.08, x + 0.63, z + 1.08, top - 0.23, top, LIME)
    for v in (-0.6, 0, 0.6):
        g.post((x, z + v), 0.154, top, top + 0.35, (0, (150, 87, 52)), CLOSE, 6)


def dormers(g, centres, v, side, base, size=1.0):
    for x in centres:
        a, b = sorted((v - 0.43 * side, v - 1.65 * size * side))
        h = base + 1.92 * size
        g.box(x - 0.71 * size, a, x + 0.71 * size, b, base + 0.1, h, LEAD, MID)
        face = Face(g, (x, v - 0.43 * side), (x + side, v - 0.43 * side))
        face.panel(0, 1.08 * size, base + 0.22, h - 0.13, 0.041, DARK)
        face.panel(0, 0.067, base + 0.22, h - 0.13, 0.09, FRAME, CLOSE)
        face.panel(
            0, 1.08 * size, base + 0.81 * size, base + 0.875 * size, 0.093, FRAME, CLOSE
        )
        face.band(0, 1.54 * size, h + 0.05, 0.19, 0.32, ZINC)
        face.g.strips(
            [
                face.p(0.73 * size * cos(t), h + 0.34 * size * sin(t), 0.09)
                for t in np.linspace(0.0, pi, 7)
            ],
            0.14,
            ZINC,
            CLOSE,
        )


def gate(g, u, front, back, w, spring, arch, top, stone=CUT):
    """Return both faces and the soffit of a genuine open carriage entrance."""
    cap = [
        (u - w / 2 * cos(t), spring + arch * sin(t))
        for t in np.linspace(0.0, pi, 15 if arch else 2)
    ]
    for (x, y), (X, Y) in pairwise(cap):
        g.quad((x, front, y), (X, front, Y), (X, front, top), (x, front, top), stone)
        g.quad((X, back, Y), (x, back, y), (x, back, top), (X, back, top), stone)
        g.quad((x, front, y), (x, back, y), (X, back, Y), (X, front, Y), SHADE)
    g.quad(
        (u - w / 2, back, top),
        (u - w / 2, front, top),
        (u + w / 2, front, top),
        (u + w / 2, back, top),
        stone,
    )
    for v, sg in ((front, 1), (back, -1)):
        g.strips([(x, v + sg * 0.08, y) for x, y in cap], 0.24, LIME, MID)


def relief(f, width, base, depth):
    """Two low limestone scrolls around a central cartouche."""
    for side in (-1, 1):
        for k in range(3):
            x = side * width * (0.23 + 0.085 * k)
            a = base + 0.51 - 0.113 * k
            r = 0.42 - 0.083 * k
            f.g.strips(
                [
                    f.p(x + side * r * cos(t), a + 0.73 * r * sin(t), depth)
                    for t in np.linspace(-pi * 0.43, pi * 1.28, 12)
                ],
                0.106,
                LIME,
                CLOSE,
            )
        f.g.strips(
            [
                f.p(side * (0.21 + 0.53 * t), base + 1.49 + 0.53 * sin(t * pi), depth)
                for t in np.linspace(0, 1.8, 12)
            ],
            0.137,
            PALE,
            CLOSE,
        )


def garden_seats(g):
    # Green garden chairs by the fence. The centre of the lawn stays free.
    paint = (32, (53, 102, 90))
    for side in (-1, 1):
        x = 8.68 + side * 16.76
        for z in (-27.0, -28.68, -33.5, -35.96, -38.1):
            g.box(x - 0.28, z - 0.31, x + 0.28, z + 0.31, 9.91, 9.99, paint, MID)
            for k in (-1, 1):
                for i in (-1, 1):
                    g.beam(
                        (x + k * 0.275, z + i * 0.235, 9.37),
                        (x + k * 0.214, z + i * 0.235, 10.43 if k == side else 9.91),
                        0.036,
                        paint,
                        CLOSE,
                    )
            g.wall(
                (x + side * 0.22, z - 0.31),
                (x + side * 0.22, z + 0.31),
                10.18,
                10.44,
                paint,
                MID,
            )


def sale(g, h):
    # Nine bays between the two garden pavilions, five tall courtyard windows.
    eave = h["brisis"] - 2.64
    rear = -17.91
    g.box(-11.8, rear, 29.3, 0.12, 7.2, eave, CUT, cap=SLATE)
    tier(g, -11.8, 29.3, rear, 0.12, eave, h["brisis"], h["ridge"], inset=2.95)
    for x in (-7.92, 25.39):
        g.box(x - 3.88, -21.38, x + 3.88, rear + 0.19, 7.2, eave + 0.09, CUT)
        tier(
            g,
            x - 3.9,
            x + 3.9,
            -21.38,
            -13.21,
            eave + 0.09,
            h["hip"] + 0.15,
            h["pavilion"],
        )
        dormers(g, [x - 1.7, x + 1.7], -21.38, -1, eave)
        wing = Face(g, (x, -21.38), (x - 1, -21.38))
        for j in (-1.68, 1.68):
            for l, r in [(10.42, 14.68), (16.21, 21.14), (23.1, 25.66)]:
                wing.light(j, 1.72, l, r, iron=l < 22)
        for y in (10.02, 15.57, 22.17, eave):
            wing.band(0, 8.06, y, 0.267, 0.34, PALE, FAR)
    for x in (-5.85, 1.94, 15.06, 22.85):
        chimney(g, x, -10.51, 30.77, 35.04)
    dormers(g, [-8.26, -4.43, 4.43, 8.26, 12.58, 16.86, 21.1, 25.42], 0.12, 1, eave)
    dormers(g, [-2.0, 1.0, 4.0, 6.98, 10.45, 13.43, 16.4, 19.4], rear, -1, eave)

    for court in (True, False):
        f = (
            Face(g, (0.0, 0.12), (1.0, 0.12))
            if court
            else Face(g, (8.69, rear), (7.69, rear))
        )
        width = 23.54 if court else 25.56
        centres = (
            [-8.28, -4.24, 0.0, 4.24, 8.28]
            if court
            else [i * 2.83 for i in range(-4, 5)]
        )
        for y in (10.03, 15.42, 22.21, eave):
            f.band(0, width, y, 0.3, 0.43, PALE, FAR)
            f.band(0, width - 0.13, y - 0.25, 0.17, 0.24, SHADE, MID)
        for x in centres:
            w = 1.98 if court else 1.53
            depth = 0.32 if x == 0.0 else 0.03
            if x == 0.0:
                f.panel(0.0, w + 2.01, 10.17, eave, 0.31, STONE, FAR)
                for k in (-1, 1):
                    for y in np.arange(10.47, 22.0, 0.62):
                        f.band(k * (w / 2 + 0.63), 0.65, y, 0.55, 0.49, LIME, CLOSE)
            f.light(
                x,
                w,
                10.54 if x or not court else 10.02,
                14.53,
                depth,
                door=not x,
                iron=not court,
            )
            f.light(x, w, 16.36, 21.03, depth, iron=not court)
            f.light(x, w, 23.12, 25.93, depth, iron=True)
        if court:
            for side in (-1, 1):
                f.oculus(side * 10.56, 24.32, 0.645)
                f.light(side * 10.6, 1.1, 16.46, 19.39)
                f.light(side * 10.6, 0.95, 10.17, 11.44)
            f.crest(0, 7.62, 22.32, 1.66, base=0.6)
            f.crest(0, 12.63, eave + 0.17, 2.4, True, 0.61)
            for side in (-1, 1):
                robed(
                    g,
                    (side * 2.26, 0.94, eave + 0.34),
                    1.58,
                    style="saint",
                    depth=0.46,
                    reach=CLOSE,
                )
            disc(g, (0.0, 1.02, eave + 1.66), (0, 1, 0), 0.78, LIME, MID)
            for k in range(5):
                step = 10.079 - k * 0.06
                g.box(
                    -1.85 - 0.18 * k,
                    0.7 + k * 0.34,
                    1.85 + 0.18 * k,
                    1.04 + k * 0.34,
                    9.32,
                    step,
                    WARM,
                )
        else:
            f.crest(0.0, 8.66, eave + 0.1, 1.94, base=0.65)
            for x in (-12.37, -7.08, 7.08, 12.37):
                f.band(x, 0.47, 18.0, 16.8, 0.26, PALE)

    # The upper return belongs to the same townhouse above the east salon.
    # It continues the lines of the main entablature, without a second door.
    ret = Face(g, (20.47, 0.12), (21.47, 0.12))
    for y in (15.42, 22.21, eave):
        ret.band(0, 17.4, y, 0.3, 0.43, PALE, FAR)
        ret.band(0, 17.4, y - 0.25, 0.17, 0.24, SHADE, MID)
    for u in (-7.81, -3.69, 0.55, 4.79, 7.44):
        ret.light(u, 1.67, 16.33, 21.13)
        ret.light(u, 1.67, 23.12, 25.86, iron=True)
    for x, side in ((29.30, -1), (-11.80, 1)):
        f = Face(g, (x, -8.84), (x, -8.84 + side))
        for y in (15.42, 22.21, eave):
            f.band(0, 17.82, y, 0.27, 0.39, LIME, MID)
        for u in (-6.5, -2.16, 2.16, 6.5):
            f.light(u, 1.7, 16.33, 21.1)
            f.light(u, 1.7, 23.16, 25.87, iron=True)
    garden_seats(g)
    relief(Face(g, (0.0, 0.12), (1.0, 0.12)), 12.63, eave + 0.18, 0.99)
    # Low galleries are a full storey below the apartment windows of the old
    # shell. A curved return closes the east end of the forecourt.
    for sign in (-1, 1):
        width = 11.76 if sign < 0 else 12.02
        inner = sign * width
        gallery = h["gallery"]
        if sign > 0:
            g.box(inner, 0.1, 28.8, 21.3, 7.2, gallery, STONE, cap=ZINC)
            g.box(19.2, 15.9, 28.8, 25.0, 7.14, 17.92, STONE)
            tier(g, 19.2, 28.8, 15.9, 25.0, 17.92, 0.0, h["corner"])
            side_face = Face(g, (28.8, 0), (28.8, -1))
            for z in range(2, 20, 3):
                side_face.light(-z, 1.56, 10.15, 13.85)
        else:
            g.box(-12.52, 0.1, inner, 21.3, 7.2, gallery, STONE)
        wall = Face(g, (inner, 0.18), (inner, 0.18 + sign))
        for z in (2.38, 6.45, 10.54, 14.63, 18.75):
            wall.light(sign * z, 2.33, 10.37, 14.42, iron=True)
        wall.band(sign * 10.54, 21.12, 15.41, 0.4, 0.32, PALE, FAR)
        for t in np.linspace(0.4, 21.0, 34):
            g.box(inner - 0.096, t, inner + 0.096, t + 0.14, 15.64, 16.23, LIME, MID)
        g.box(inner - 0.2, 0.13, inner + 0.2, 21.32, 16.22, 16.35, PALE, MID)
    east = [
        (12.02, 21.3),
        (11.4, 23.01),
        (9.05, 25.03),
        (5.4, 26.67),
        (2.42, 27.28),
        (2.42, 28.67),
        (28.8, 25.14),
        (28.8, 21.3),
    ]
    west = [
        (-12.47, 21.3),
        (-11.76, 21.3),
        (-10.68, 23.74),
        (-8.04, 25.62),
        (-4.2, 26.78),
        (-1.64, 27.32),
        (-1.64, 29.15),
        (-11.79, 30.61),
    ]
    for loop in (east, west):
        g.solid(loop, 7.7, h["west_gate"], STONE, cap=ZINC)
        g.strips(
            [(*p, h["west_gate"] + 0.1) for p in loop + [loop[0]]], 0.27, LIME, FAR
        )
    # Centre of the portal is slightly offset relative to the main pediment.
    gate(g, 0.39, 28.53, 27.23, 4.06, 12.17, 1.83, 15.69)
    for x in (-2.23, 3.01):
        g.box(x - 0.64, 26.85, x + 0.64, 29.28, 7.8, 15.68, CUT)
        for i in range(11):
            g.box(
                x - 0.69,
                29.26,
                x + 0.69,
                29.41,
                9.09 + i * 0.54,
                9.56 + i * 0.54,
                LIME,
                CLOSE,
            )
    front = Face(g, (0.39, 29.28), (1.39, 29.28))
    front.crest(0, 7.54, 15.67, 1.41)
    for a, b, offset, count in (
        ((-11.79, 30.61), (-1.64, 29.15), 1.63, 3),
        ((2.42, 28.67), (28.8, 25.14), 3.29, 8),
    ):
        wall = Face(g, a, b)
        wall.band(wall.width / 2, wall.width, 9.63, 0.37, 0.135, WARM)
        for x in np.linspace(offset, wall.width - 1.6, count):
            wall.light(x, 1.83, 10.0, 14.0, iron=True)
    # Curved inside of the street screen seen on the return to rue de Thorigny.
    for a, b in list(pairwise(east[:5])) + list(pairwise(west[1:6])):
        face = Face(g, a, b) if a[0] > 0 else Face(g, b, a)
        face.band(face.width / 2, face.width, 9.78, 0.44, 0.17, WARM)
        face.band(face.width / 2, face.width, 14.73, 0.27, 0.21, LIME)
        if face.width > 1.8:
            face.light(
                face.width / 2, min(1.45, face.width - 0.5), 10.44, 13.69, iron=True
            )
    g.box(-1.64, 28.53, 2.42, 29.28, 14.56, 15.68, STONE, bottom=True)
    front.band(0.0, 5.46, 14.53, 0.19, 0.38, PALE)
    front.panel(0, 3.98, 14.66, 15.42, 0.09, SHADE)
    inscription(
        g,
        lambda u, z, y: (0.39 + u, z, y),
        "MUSEE PICASSO",
        14.918,
        29.398,
        0.052,
        PALE,
        CLOSE,
    )
    plaque = Face(g, (-2.23, 29.42), (-1.23, 29.42))
    plaque.band(0.0, 1.02, 10.84, 0.66, 0.07, PALE)
    inscription(
        g,
        lambda u, z, y: (-2.23 + u, z, y),
        "HOTEL SALE",
        10.79,
        29.513,
        0.017,
        SHADE,
        TRIM,
    )
    for u in (-1.543, 2.322):
        g.box(u - 0.036, 27.28, u + 0.036, 28.36, 8.96, 12.2, (0, (92, 60, 37)), MID)


def wallace(g, y):
    """Grand modèle à cariatides. Four independent folds and a slender water jet."""
    u, v = WALLACE
    paint = (32, (30, 94, 72))
    shadow = (32, (19, 62, 52))
    edge = (32, (54, 118, 93))

    def turn(profile, colour, reach=FAR, n=12, cap=False):
        loft(
            g,
            [
                [
                    (u + r * cos(i * tau / n), v + r * sin(i * tau / n), y + h)
                    for i in range(n)
                ]
                for h, r in profile
            ],
            colour,
            reach,
            cap=cap,
        )

    turn([(-0.15, 0.62), (0.057, 0.62), (0.105, 0.49), (0.162, 0.49)], shadow, n=8)
    turn(
        [(0.162, 0.48), (0.27, 0.38), (0.91, 0.31), (1.05, 0.48), (1.14, 0.48)],
        paint,
        n=8,
        cap=True,
    )
    turn([(1.14, 0.3), (1.16, 0.25), (1.16, 0.19), (1.143, 0.14)], edge, CLOSE)
    turn(
        [
            (2.17, 0.445),
            (2.24, 0.51),
            (2.31, 0.51),
            (2.37, 0.423),
            (2.5, 0.31),
            (2.55, 0.13),
            (2.7, 0.045),
        ],
        paint,
        cap=True,
    )
    for z, r in [(0.16, 0.48), (0.83, 0.35), (1.1, 0.482), (2.26, 0.523), (2.55, 0.15)]:
        turn([(z - 0.023, r), (z + 0.023, r)], edge, CLOSE, 16)
    for j in range(4):
        a = (2 * j + 0.5) * pi / 4
        p = frame(a, (u - 0.318 * sin(a), v + 0.318 * cos(a), y))
        # A continuous rib follows each figure from the basin to the crown.
        for low, high, radius in [(1.14, 1.99, 0.088), (1.99, 2.17, 0.086)]:
            g.post(p(0, 0, 0)[:2], radius, y + low, y + high, paint, FAR, 6)
        tilt = (-0.043, 0.025, -0.021, 0.04)[j]
        loft(
            g,
            [
                [
                    p(dx + width * cos(t), 0.78 * width * sin(t), h)
                    for t in (tau * k / 10 for k in range(10))
                ]
                for dx, width, h in [
                    (0, 0.151, 1.14),
                    (tilt, 0.12, 1.39),
                    (tilt / 2, 0.103, 1.58),
                    (0, 0.142, 1.74),
                    (-tilt, 0.094, 1.83),
                    (0, 0.157, 1.94),
                    (0, 0.059, 1.985),
                ]
            ],
            paint,
            CLOSE,
        )
        bulb(g, p, (0, 0.023, 2.049), (0.081, 0.091, 0.105), edge, CLOSE, 8)
        for sign in (-1, 1):
            pipe(
                g,
                [
                    p(0.127 * sign, 0, 1.91),
                    p(0.172 * sign, 0.04, 2.02 + sign * tilt),
                    p(0.105 * sign, 0.071, 2.163),
                ],
                [0.048, 0.035, 0.026],
                paint,
                CLOSE,
                6,
            )
        for k in (-1, 0, 1):
            pipe(
                g,
                [
                    p(0.101 * k, 0.093, 1.155),
                    p(0.077 * k + tilt, 0.082, 1.4),
                    p(0.068 * k, 0.066, 1.69),
                ],
                [0.018, 0.013, 0.008],
                edge,
                TRIM,
                4,
            )
        bulb(g, p, (0, 0.003, 2.179), (0.154, 0.128, 0.043), edge, CLOSE, 8)
    g.post((u, v), 0.007, y + 1.156, y + 2.17, (0, (178, 210, 221)), TRIM, 4)


def border_flowers(g, u, v, y, phase):
    """Flower heads and broad leaves inside a boxwood curl, clear of the aisles."""
    foliage = ((55, 96, 46), (69, 118, 49), (82, 126, 62), (113, 142, 68))
    petals = ((181, 149, 216), (147, 112, 193), (211, 207, 238), (108, 158, 194))
    for j in range(13):
        a = phase + 2.4 * j
        x, z = cos(a), sin(a)
        height = y + 0.39 + 0.11 * sin(1.7 * j)
        p = u + 0.24 * x, v + 0.24 * z, height
        g.quad(
            (u, v, y - 0.09),
            (p[0] - 0.14 * z, p[1] + 0.14 * x, height - 0.11),
            (u + 0.49 * x, v + 0.49 * z, height + 0.025),
            (p[0] + 0.14 * z, p[1] - 0.14 * x, height - 0.11),
            (0, foliage[j % 4]),
            TRIM,
        )
    for j in range(9):
        a = phase + 2.4 * j
        x, z = u + 0.11 * j**0.5 * cos(a), v + 0.11 * j**0.5 * sin(a)
        height = y + 0.53 + 0.09 * cos(3 * a)
        petal = (0, petals[(j // 3 + int(phase)) % 4])
        g.tri(
            (x - 0.035, z, height),
            (x + 0.035, z, height),
            (u, v, y + 0.09),
            (0, foliage[j % 4]),
            TRIM,
        )
        for i in range(5):
            t = a - i * tau / 5
            g.tri(
                (x, z, height),
                (x + 0.107 * cos(t), z + 0.107 * sin(t), height + 0.064),
                (x + 0.11 * cos(t - 1.0), z + 0.11 * sin(t - 1.0), height + 0.052),
                petal,
                TRIM,
            )


def parterre(g, u, v, w, d, y):
    # Curled shears in the double parterre. A low continuous border carries
    # contact while the cut scrolls disappear outside the close-detail zone.
    # 23 projects leaf detail along the sides too. Tag 22 is the flat lawn.
    hedge = (31, (83, 116, 47), 23)
    tip = (31, (124, 151, 60), 23)
    for k in (-1, 1):
        a = u + k * (w - 0.47)
        b = v + k * (d - 0.47)
        g.box(
            a - 0.19,
            v - d + 0.26,
            a + 0.19,
            v + d - 0.26,
            y - 0.32,
            y + 0.48,
            hedge,
            cap=tip,
        )
        g.box(
            u - w + 0.65,
            b - 0.19,
            u + w - 0.65,
            b + 0.19,
            y - 0.32,
            y + 0.48,
            hedge,
            cap=tip,
        )
        for side in (-1, 1):
            border_flowers(g, u + side * w * 0.41, v + k * 1.81, y, u + k - side * v)
            path = []
            for theta in np.linspace(0, 2.4 * pi, 19):
                r = 1.0 - 0.084 * theta
                path.append(
                    (
                        u + side * w * (0.41 + 0.36 * r * cos(theta)),
                        v + k * (1.81 + 1.57 * r * sin(theta)),
                        y + 0.255,
                    )
                )
            path.insert(0, (u + side * 0.36, v + k * 0.32, y + 0.255))
            g.strips(path, 0.32, hedge, CLOSE, 0.61)
            g.post(
                (u + side * (w - 1.09), b - k * 0.75),
                0.335,
                y + 0.02,
                y + 0.78,
                tip,
                MID,
            )
        g.beam(
            (u, v + k * 0.51, y + 0.22),
            (u, v + k * (d - 0.53), y + 0.22),
            0.28,
            hedge,
            MID,
            0.51,
        )


def arcade(g, a, b, offset, top, radius, spring):
    # Vault along the local u axis with stone reveals at both ends.
    curve = [
        (offset - radius * cos(t), spring + radius * sin(t))
        for t in np.linspace(0, pi, 11)
    ]
    for (v, y), (V, Y) in pairwise(curve):
        g.quad((a, v, y), (b, v, y), (b, V, Y), (a, V, Y), SHADE)
        for u in (a, b):
            g.quad((u, v, y), (u, V, Y), (u, V, top), (u, v, top), CUT)
    for u in (a - 0.04, b + 0.04):
        g.strips([(u, v, y) for v, y in curve], 0.18, LIME, MID)


def carnavalet(g, h):
    # Rue de Sévigné. The portico is aligned with the Coysevox statue,
    # south of the party wall. The other street entrance leads to the gardens.
    axis = -21.05
    eave = h["gate"] - 3.17
    g.box(-33.37, 7.88, axis - 1.62, 14.61, 5.0, eave, STONE)
    g.box(axis + 1.62, 7.88, 22.07, 14.61, 5.0, eave, STONE)
    gate(g, axis, 14.61, 7.88, 3.24, 11.99, 0.0, eave)
    tier(g, -33.37, 22.07, 7.88, 14.61, eave, 0.0, h["gate"])
    for u in (-29.94, 17.92):
        tier(
            g,
            u - 3.72,
            u + 3.72,
            7.62,
            14.78,
            eave + 0.04,
            h["gate"] - 0.7,
            h["corner"],
        )
    for u in [-26.5, -13.6, -7.4, 1.3, 11.8]:
        chimney(g, u, 11.2, h["gate"] - 1.6, h["gate"] + 1.76)
    facade = Face(g, (axis, 14.61), (axis + 1, 14.61))
    facade.crest(0, 11.34, 14.14, 2.15, base=0.81)
    for side in (-1, 1):
        for x in (2.19, 5.51):
            for i in range(10):
                facade.band(
                    x * side,
                    1.06,
                    7.94 + i * 0.635,
                    0.571,
                    0.62 if x == 2.19 else 0.46,
                    CUT,
                )
        facade.light(side * 3.79, 1.59, 8.52, 11.82, depth=0.24)
        for x in np.linspace(3.12, 4.49, 8):
            facade.panel(side * x, 0.05, 8.48, 11.87, 0.418, IRON, CLOSE)
        facade.band(3.79 * side, 2.39, 12.92, 1.48, 0.315, LIME, MID)
        robed(
            g,
            (axis + side * 5.26, 14.93, 14.94),
            2.13,
            style="saint",
            depth=0.45,
            reach=CLOSE,
        )
    facade.band(0.0, 3.66, 12.09, 0.29, 0.85, PALE, FAR)
    facade.oculus(0.0, 13.14, 0.72, 0.926)
    relief(facade, 6.84, 12.29, 1.03)
    # Voussoirs either side of the crest and a local shield above the gate.
    for i in range(11):
        t = i * pi / 11.0 + 0.016
        T = (i + 1) * pi / 11.0 - 0.016
        g.quad(
            *[
                facade.p(r * cos(a), 12.28 + r * sin(a), 0.77)
                for a, r in [(t, 1.67), (T, 1.67), (T, 2.48), (t, 2.48)]
            ],
            LIME if i % 2 else CUT,
            CLOSE,
        )
    g.strips(
        [
            (axis - 0.34, 15.647, 13.47),
            (axis + 0.34, 15.647, 13.47),
            (axis + 0.28, 15.647, 13.02),
            (axis, 15.647, 12.82),
            (axis - 0.28, 15.647, 13.02),
            (axis - 0.34, 15.647, 13.47),
        ],
        0.089,
        WARM,
        CLOSE,
    )
    disc(g, (axis, 15.61, 13.13), (0, 1, 0), 0.55, LIME, MID)
    for x in (
        -30.3,
        -28.01,
        -13.86,
        -10.65,
        -7.39,
        -3.92,
        -0.53,
        2.97,
        6.35,
        9.89,
        13.1,
        16.59,
        19.83,
    ):
        facade.light(x - axis, 1.54, 8.83, 12.3, iron=True)
        facade.light(x - axis, 1.58, 14.36, 17.51)
    for x in (-3.46, 0.0, 3.46):
        facade.light(x, 1.33, 16.19 if x == 0 else 15.18, 17.96)
    facade.band(15.39, 55.78, eave, 0.31, 0.52, LIME, FAR)
    for u in (-32.3, -15.24, -5.7, 12.0, 21.81):
        facade.band(u - axis, 0.54, 12.99, 10.36, 0.26, CUT)
    for u in (-22.52, -19.58):
        g.box(u - 0.08, 7.93, u + 0.08, 14.58, 7.52, 11.91, (0, (119, 73, 42)), MID)
    g.post((axis, 11.56), 0.042, 11.31, 11.99, IRON, MID)
    g.post((axis, 11.56), 0.212, 10.94, 11.46, (14, (235, 209, 144)), MID, 6)

    for v in (8.65, 10.61, 12.57, 14.07):
        for u in (-22.42, -19.68):
            g.box(
                u - 0.031,
                v - 0.071,
                u + 0.031,
                v + 0.071,
                7.47,
                11.88,
                (0, (82, 56, 35)),
                MID,
            )
    for hdoor in (8.1, 9.51, 11.22):
        for u in (-22.42, -19.68):
            g.box(
                u - 0.036,
                7.93,
                u + 0.036,
                14.5,
                hdoor,
                hdoor + 0.092,
                (0, (84, 53, 35)),
                MID,
            )
    for y in (10.91, 11.46):
        g.post((axis, 11.56), 0.281, y, y + 0.067, IRON, MID, 6)
    # The wings along the street differ in depth. Keep the two open courts,
    # the tall main range, and two independent rear gardens.
    for a, b in [(-33.36, -29.65), (-11.98, -1.62), (13.7, 22.1)]:
        g.box(a, -12.56, b, 7.88, 5.37, 17.15, CUT)
        tier(g, a, b, -12.56, 7.88, 17.15, 0.0, h["side"], inset=1.5)
        for x, side in ((a, 1), (b, -1)):
            f = Face(g, (x, -2), (x, -2 + side))
            for z in (-8.74, -5.36, -1.94, 1.53, 4.95):
                f.light((z + 2) * side, 1.72, 8.84, 12.11)
                f.light((z + 2) * side, 1.72, 13.57, 16.14)
            f.band(0.0, 20.18, 12.83, 0.24, 0.31, LIME)
    centre_y = h["central"] - 4.18
    g.box(-33.38, -20.88, 22.08, -12.52, 5.6, centre_y, STONE)
    tier(g, -33.38, 22.08, -20.88, -12.52, centre_y, 0.0, h["central"])
    for side in (-1, 1):
        z = -12.52 if side == 1 else -20.88
        f = Face(g, (0.0, z), (side, z))
        f.band(5.58 * -side, 55.53, 13.41, 0.4, 0.32, LIME)
        f.band(5.58 * -side, 55.53, centre_y, 0.32, 0.5, LIME, FAR)
        for u in (
            -27.81,
            -24.39,
            -21.02,
            -17.63,
            -14.16,
            -2.14,
            0.95,
            4.16,
            7.34,
            10.42,
        ):
            f.light(u * side, 1.87, 8.73, 12.77)
            f.light(u * side, 1.9, 14.25, 18.43)
    dormers(g, [-26.0, -21.1, -16.2, -4.76, 0.49, 5.75, 11.0], -12.52, 1, centre_y)
    # Stone pilasters, bands and the four sculpted niches facing the bronze.
    f = Face(g, (axis, -12.52), (axis + 1.0, -12.52))
    for x in (-5.08, -1.69, 1.69, 5.08):
        f.band(x, 1.19, 14.42, 9.83, 0.24, CUT)
        f.band(x, 1.34, 13.97, 0.28, 0.59, LIME)
        f.band(x, 1.25, 18.48, 0.21, 0.56, LIME)
        robed(g, (axis + x, -12.06, 14.11), 2.42, depth=0.68, reach=CLOSE)
    for u in (-29.64, -11.99):
        for v in (-10.49, -7.12, -3.74, -0.32, 3.09, 6.59):
            g.box(u - 0.14, v - 0.18, u + 0.14, v + 0.18, 7.59, 17.08, CUT, MID)
    # Bronze figure on square base, and the original Victory to the north.
    for x, z, y, style in (
        (-21.21, -3.37, h["south_court"], "saint"),
        (11.67, -36.76, h["north_garden"], "victory"),
    ):
        for half, lo, hi in [
            (1.26, -0.32, 0.19),
            (0.99, 0.19, 0.47),
            (0.82, 0.47, 1.62),
            (0.96, 1.62, 1.85),
        ]:
            g.box(x - half, z - half, x + half, z + half, y + lo, y + hi, CUT)
        g.wall(
            (x - 0.46, z + 0.838), (x + 0.46, z + 0.838), y + 0.77, y + 1.36, IRON, MID
        )
        robed(
            g,
            (x, z, y + 1.85),
            2.6,
            style=style,
            bronze=style != "victory",
            gilded=style == "victory",
        )
    # Garden courtyard arcades, low roofs and two pairs of boxwood scrolls.
    # Keep the municipal lantern at (-30.22, -62.40) clear of the masonry.
    rear = -61.90
    g.box(-33.37, rear, 22.46, -53.37, 5.1, 20.44, STONE)
    tier(g, -33.37, 22.46, rear, -53.37, 20.44, h["rear"] - 1.48, h["rear"])
    g.box(14.55, -53.37, 22.16, -20.88, 5.1, 21.35, CUT)
    tier(g, 14.55, 22.16, -53.37, -20.88, 21.35, 23.0, h["north"])
    for a, b in [(-33.37, -29.67), (-7.76, -3.75)]:
        roof = h["garden_gallery"]
        g.box(a, -53.37, b, -20.88, roof - 0.34, roof, CUT, cap=ZINC, bottom=True)
        for z in np.linspace(-53.37, -20.88, 10):
            g.box(a, z - 0.235, b, z + 0.235, 6.25, roof - 0.34, CUT)
            for x in (a, b):
                g.box(x - 0.23, z - 0.33, x + 0.23, z + 0.33, 7.8, 8.62, LIME, MID)
                g.box(x - 0.19, z - 0.36, x + 0.19, z + 0.36, 11.82, 12.11, LIME, MID)
        for z in np.linspace(-51.565, -22.685, 9):
            arcade(g, a, b, z, roof - 0.34, 1.593, 11.91)
            for u, side in ((a, 1), (b, -1)):
                f = Face(g, (u, z), (u, z + side))
                f.light(0, 1.69, 14.24, 16.86)
        for u in (a, b):
            g.beam((u, -53.0, 13.92), (u, -21.0, 13.92), 0.5, LIME, MID, 0.25)
    for f, us in [
        (
            Face(g, (0.0, -53.37), (1.0, -53.37)),
            [-27.91, -24.3, -20.68, -17.07, -13.49, -9.91, -1.9, 1.6, 5.1, 8.6, 12.1],
        ),
        (Face(g, (14.55, -37.0), (14.55, -36.0)), np.linspace(-14.0, 14.0, 9)),
    ]:
        for u in us:
            f.light(u, 1.98, 9.23, 13.48)
            f.light(u, 1.97, 15.27, 19.32, iron=True)
    wallace(g, h["fountain"])
    for u, w, name in BEDS:
        for v in (-46.0, -28.15):
            parterre(g, u, v, w, 5.4, h[name])
