"""Porch, inner court, fountain and gates of rue Éginhard."""

from itertools import pairwise
from math import cos, pi, sin

import numpy as np
from paris_halles_mesh import CLOSE, FAR, IRON, LIME, MID, SHADE, STONE, TRIM, WARM
from paris_marais_hotels import Face
from paris_miron_bois import letters

PLASTER = (0, (220, 211, 194))
SOFFIT = (0, (232, 225, 211))
MORTAR = (0, (147, 130, 110))
PATINA = (0, (101, 84, 66))
DARK = (0, (42, 40, 36))
PANE = (19, (46, 52, 52))
ENAMEL = (0, (32, 62, 97))
JADE = (0, (80, 121, 96))
PALE = (0, (245, 236, 213))
CENTRE = -0.47
SPAN = 1.48


def plaque(f, x, y):
    f.panel(x, 0.58, y - 0.15, y + 0.15, 0.065, JADE, CLOSE)
    f.panel(x, 0.55, y - 0.132, y + 0.132, 0.079, ENAMEL, CLOSE)
    letters(f, "RUE", x, y + 0.042, 0.092, 0.012, PALE, TRIM)
    letters(f, "EGINHARD", x, y - 0.067, 0.092, 0.012, PALE, TRIM)


def lantern(f, x, y):
    """Dark iron and unlit frosted panes. Adds no light to the city."""
    p, g = f.p, f.g
    g.beam(p(x, y + 0.28), p(x, y + 0.28, 0.24), 0.036, IRON, CLOSE)
    g.beam(p(x, y + 0.14, 0.21), p(x, y + 0.3, 0.21), 0.029, IRON, CLOSE)
    lower = [
        p(x + i * 0.078, y - 0.19, 0.18 + j * 0.073)
        for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))
    ]
    upper = [
        p(x + i * 0.143, y + 0.12, 0.18 + j * 0.115)
        for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))
    ]
    for j in range(4):
        g.quad(
            lower[j - 1], lower[j], upper[j], upper[j - 1], (0, (164, 152, 125)), CLOSE
        )
        g.beam(lower[j], upper[j], 0.021, IRON, CLOSE)
        g.beam(upper[j - 1], upper[j], 0.027, IRON, CLOSE)
        g.beam(lower[j - 1], lower[j], 0.022, IRON, CLOSE)
        g.tri(upper[j - 1], upper[j], p(x, y + 0.23, 0.18), IRON, CLOSE)
    g.quad(*lower, DARK, CLOSE)


def portal(f, top, front):
    # A shallow arch with rounded shoulders. The sill stays fully open.
    p, g = f.p, f.g
    x = f.width * 0.5
    spring = top - (0.80 if front else 0.47)
    depth = 0.31 if front else 0.21
    for side in (-1, 1):
        a, b = x + side * SPAN, x + side * (x + 0.035)
        f.panel((a + b) / 2, abs(b - a), 7.37, spring, 0.009, STONE, FAR)
        g.quad(
            p(a, 7.37, 0.009),
            p(a, 7.37, -depth),
            p(a, spring, -depth),
            p(a, spring, 0.009),
            LIME,
            FAR,
        )
        for k, y in enumerate(np.linspace(7.43, spring, 9)[1:]):
            f.panel((a + b) / 2, abs(b - a), y - 0.014, y, 0.019, MORTAR, CLOSE)
        f.panel((a + b) / 2, abs(b - a), 7.55, 8.35, 0.028, WARM, CLOSE)

    def curve(t, offset=0):
        # Elliptical segment selected from the street-facing photograph.
        return x + (SPAN + offset) * cos(t), spring + (
            top - spring - 0.065 + offset
        ) * sin(t)

    for k, (a, b) in enumerate(pairwise(np.linspace(0, pi, 19))):
        x1, y1 = curve(a)
        x2, y2 = curve(b)
        g.quad(
            p(x2, y2, 0.01),
            p(x1, y1, 0.01),
            p(x1, top + 0.015, 0.01),
            p(x2, top + 0.015, 0.01),
            STONE,
            FAR,
        )
        g.quad(
            p(x2, y2, 0.01),
            p(x2, y2, -depth),
            p(x1, y1, -depth),
            p(x1, y1, 0.01),
            LIME,
            FAR,
        )
        d = 0.19 if front else 0.12
        g.quad(
            p(x2, y2, 0.035),
            p(x1, y1, 0.035),
            p(*curve(a, d), 0.035),
            p(*curve(b, d), 0.035),
            STONE if k % 3 else LIME,
            MID,
        )
        g.beam(p(x1, y1, 0.04), p(*curve(a, d), 0.04), 0.011, MORTAR, TRIM)
    for s in (-1, 1):
        f.panel(
            x + s * (x + SPAN) / 2, x - SPAN, spring, top + 0.031, 0.009, STONE, FAR
        )
    f.band(x, f.width + 0.19, top + 0.16, 0.088, 0.11, LIME, MID)
    if front:
        f.band(x, f.width + 0.26, top + 0.23, 0.07, 0.17, STONE, MID)
        # Keystone and a short iron guard under the retained upstairs room.
        f.panel(x, 0.237, top - 0.042, top + 0.15, 0.053, LIME, CLOSE)
        f.band(x, 1.94, top + 0.58, 0.18, 0.43, WARM, MID)
        for delta in np.linspace(-0.82, 0.82, 15):
            g.beam(
                p(x + delta, top + 0.63, 0.365),
                p(x + delta, top + 1.38, 0.365),
                0.025,
                IRON,
                CLOSE,
            )
        for y in (top + 0.72, top + 1.34):
            g.beam(p(x - 0.89, y, 0.365), p(x + 0.89, y, 0.365), 0.049, IRON, MID)


def passage(g, ends, h, top):
    east, west = ends
    portal(Face(g, *east), top, True)
    portal(Face(g, *west), top, False)
    # Flat painted soffit and the plaster returns between the two arches.
    v0, v1 = CENTRE - SPAN, CENTRE + SPAN
    a, b = 0.98, 9.0
    g.quad((a, v0, top), (b, v0, top), (b, v1, top), (a, v1, top), SOFFIT, FAR)
    for v in (v0, v1):
        g.wall((a, v), (b, v), 7.47, top, PLASTER, FAR)
    north = Face(g, (b, v1), (a, v1))
    south = Face(g, (a, v0), (b, v0))
    for f in (north, south):
        f.panel(4.0, 8.0, 7.72, 8.83, 0.012, (0, (182, 169, 149)), MID)
        f.band(4.0, 8.0, 8.86, 0.045, 0.045, LIME, CLOSE)
    for y in (9.95, 10.06):
        north.band(4.0, 8.0, y, 0.061, 0.041, LIME, CLOSE)
    for x in (1.22, 3.98, 6.74):
        for y, height in ((9.38, 0.89), (10.74, 1.11)):
            north.panel(
                x,
                2.29,
                y - height / 2,
                y + height / 2,
                0.016,
                (0, (208, 194, 174)),
                MID,
            )
            for s in (-1, 1):
                north.band(x, 2.33, y + s * height / 2, 0.043, 0.039, LIME, CLOSE)
                north.panel(
                    x + s * 1.14,
                    0.043,
                    y - height / 2,
                    y + height / 2,
                    0.041,
                    LIME,
                    CLOSE,
                )
    plaque(north, 7.59, 10.22)
    lantern(north, 3.75, 10.96)
    # White transverse joists just inside each mouth.
    for u in (1.39, 8.74):
        g.box(
            u - 0.065,
            v0,
            u + 0.065,
            v1,
            top - 0.109,
            top + 0.01,
            SOFFIT,
            FAR,
            bottom=True,
        )
    for v in (-1.68, 0.74):
        g.post(
            (0.47, v), 0.048, h["saint_paul"] - 0.11, h["saint_paul"] + 0.84, IRON, MID
        )
        g.post(
            (0.47, v), 0.077, h["saint_paul"] + 0.84, h["saint_paul"] + 0.955, PALE, MID
        )


def fountain(g, h):
    # The fountain faces Saint-Paul, on the blind wall past the right of
    # way. Its scrolls and broken cornice follow the close-up at the bend.
    y = h["fountain"]
    f = Face(g, (34.20, -2.07), (33.98, 1.11))
    p = f.p
    m = f.width * 0.5
    f.panel(m, f.width, 8.15, y + 6.32, 0.036, STONE, FAR)
    f.panel(m, f.width, 8.34, y + 0.94, 0.039, (21, (158, 145, 128)), MID)
    f.panel(m, f.width, y + 0.97, y + 1.85, 0.039, (21, (179, 161, 142)), MID)
    f.band(m, 3.14, y + 6.32, 0.194, 0.204, STONE, MID)
    f.band(m, 3.17, y + 6.44, 0.084, 0.257, LIME, MID)
    for j in range(1, 16):
        f.panel(
            m,
            f.width,
            y + 0.38 * j - 0.013,
            y + 0.38 * j,
            0.043,
            (0, (169, 156, 132)),
            CLOSE,
        )
        for x in [m - 0.79, m + 0.79] if j % 2 else [m]:
            f.panel(
                x,
                0.017,
                y + 0.38 * (j - 1),
                y + 0.38 * j,
                0.046,
                (0, (169, 156, 132)),
                TRIM,
            )
    f.band(m, 3.13, y + 0.94, 0.093, 0.122, WARM, MID)
    f.band(m, 3.13, y + 1.88, 0.113, 0.142, LIME, MID)
    # Broad stone niche beneath the curved pediment.
    f.panel(m, 0.815, y + 1.98, y + 3.45, 0.086, (21, (171, 154, 133)), MID)
    for a, b in pairwise(np.linspace(0, pi, 15)):
        g.tri(
            p(m, y + 3.45, 0.086),
            p(m + 0.407 * cos(a), y + 3.45 + 0.254 * sin(a), 0.086),
            p(m + 0.407 * cos(b), y + 3.45 + 0.254 * sin(b), 0.086),
            (21, (171, 154, 133)),
            MID,
        )
    for side in (-1, 1):
        f.panel(m + 0.45 * side, 0.091, y + 1.91, y + 3.47, 0.117, LIME, CLOSE)
    for r, depth, thick, mat in (
        (0.91, 0.176, 0.11, STONE),
        (1.02, 0.224, 0.103, LIME),
        (0.43, 0.11, 0.08, WARM),
    ):
        pts = [
            p(m + r * cos(t), y + 3.45 + r * 0.65 * sin(t), depth)
            for t in np.linspace(0.09, pi - 0.09, 17)
        ]
        g.strips(pts, thick, mat, MID)
    for side in (-1.0, 1.0):
        x = m + side * 1.08
        points = [
            p(
                x + side * (0.04 + 0.027 * t) * cos(t),
                y + 2.35 + (0.04 + 0.027 * t) * sin(t),
                0.13,
            )
            for t in np.linspace(0, 3.75 * pi, 26)
        ]
        points.extend(
            [p(m + side * 0.84, y + 2.98, 0.143), p(m + side * 0.76, y + 3.51, 0.145)]
        )
        g.strips(points, 0.071, LIME, CLOSE)
        f.band(m + side * 0.96, 0.39, y + 3.51, 0.135, 0.235, STONE, MID)
        g.box(
            33.55,
            CENTRE + side * 1.10 - 0.132,
            33.96,
            CENTRE + side * 1.10 + 0.132,
            8.51,
            y + 0.42,
            WARM,
            MID,
            cap=LIME,
        )
        f.band(m + side * 1.23, 0.66, y + 3.61, 0.111, 0.154, LIME, CLOSE)
        for t in (0.0, 0.11, 0.22, 0.33, 0.44, 0.55):
            g.beam(
                p(m + side * 1.04 + t * 0.022, y + 2.30, 0.117),
                p(m + side * (1.04 - 0.29 * t), y + 2.67 + t, 0.132),
                0.02,
                WARM,
                TRIM,
            )
        # Ribbed planters flanking the basin.
        x, z = 33.695, CENTRE + side * 1.10
        for n in range(-2, 3):
            g.beam(
                (33.535, z + 0.047 * n, y - 0.01),
                (33.535, z + 0.047 * n, y + 0.415),
                0.013,
                SHADE,
                TRIM,
            )
        for n in range(7):
            a = n * 2 * pi / 7
            g.beam(
                (x, z, y + 0.406),
                (x + 0.143 * sin(a), z + 0.143 * cos(a), y + 0.51 + 0.047 * cos(a * 3)),
                0.049,
                (0, (60, 83, 56)),
                CLOSE,
            )
    f.panel(m, 0.58, y + 1.81, y + 2.28, 0.162, WARM, MID)
    g.beam(p(m, y + 2.11, 0.17), p(m, y + 2.11, 0.45), 0.072, PATINA, CLOSE)
    g.beam(p(m, y + 2.15, 0.42), p(m, y + 2.01, 0.42), 0.071, PATINA, CLOSE, ends=True)
    # Dry basin with a projecting half-round lip.
    for radius, lo, hi, mat in (
        (0.645, y - 0.18, y + 0.51, WARM),
        (0.592, y + 0.51, y + 0.52, SHADE),
    ):
        loop = [
            p(m + radius * cos(t), y, 0.101 + radius * 0.81 * sin(t))[:2]
            for t in np.linspace(0, pi, 15)
        ]
        g.solid(loop, lo, hi, mat, FAR)

    def lip(radius, t, h):
        return p(m + radius * cos(t), h, 0.103 + radius * 0.81 * sin(t))

    for a, b in pairwise(np.linspace(0, pi, 15)):
        for r in (0.545, 0.706):
            g.quad(
                lip(r, a, y + 0.49),
                lip(r, b, y + 0.49),
                lip(r, b, y + 0.68),
                lip(r, a, y + 0.68),
                STONE,
                FAR,
            )
        g.quad(
            lip(0.545, a, y + 0.68),
            lip(0.545, b, y + 0.68),
            lip(0.706, b, y + 0.68),
            lip(0.706, a, y + 0.68),
            LIME,
            FAR,
        )
    f.panel(m, 0.83, y + 4.79, y + 5.73, 0.067, DARK, MID)
    f.band(m, 1.02, y + 4.745, 0.106, 0.166, LIME, MID)
    for i in range(-2, 3):
        f.panel(m + i * 0.14, 0.028, y + 4.79, y + 5.73, 0.086, IRON, CLOSE)
        f.panel(m, 0.83, y + 5.25 + i * 0.16, y + 5.27 + i * 0.16, 0.094, IRON, CLOSE)


def bay(f, x, y, width, mat, gate=False):
    """Round-headed shop or wrought-iron gate seen beyond the passage."""
    p, g = f.p, f.g
    r = width / 2
    spring = y + 2.32
    f.panel(x, width, y + 0.18, spring, 0.064, mat, MID)
    for s in (-1, 1):
        f.panel(x + s * (r + 0.062), 0.144, y + 0.13, spring, 0.09, STONE, MID)
    f.band(x, width + 0.21, y + 0.14, 0.129, 0.15, LIME, MID)
    angles = np.linspace(0, pi, 15)
    for a, b in pairwise(angles):

        def rim(t, rad, d):
            return p(x + rad * cos(t), spring + 0.82 * rad * sin(t), d)

        g.tri(p(x, spring, 0.064), rim(a, r, 0.064), rim(b, r, 0.064), mat, MID)
        g.quad(
            rim(a, r, 0.092),
            rim(a, r + 0.168, 0.092),
            rim(b, r + 0.168, 0.092),
            rim(b, r, 0.092),
            WARM,
            CLOSE,
        )
        if gate:
            g.beam(p(x, spring, 0.125), rim(a, r, 0.125), 0.026, IRON, CLOSE)
    if gate:
        for xx in np.linspace(x - r, x + r, 15):
            f.panel(xx, 0.039, y + 0.215, spring, 0.117, IRON, CLOSE)
        for h in (y + 0.39, y + 1.23, spring - 0.08):
            f.panel(x, width, h, h + 0.044, 0.131, IRON, CLOSE)
    else:
        f.panel(x, 0.04, y + 0.21, spring + 0.81 * r, 0.091, IRON, CLOSE)
        f.panel(x, width, spring - 0.046, spring, 0.091, IRON, CLOSE)


def lane(g, h):
    # Side facing the low garden wall. Respect the existing frontage lines.
    front = Face(g, (12.93, -2.083), (25.71, -2.163))
    y = h["garden"]
    front.panel(6.39, 12.78, 7.96, y + 4.18, 0.023, STONE, MID)
    front.band(6.39, 12.78, y + 4.16, 0.093, 0.149, LIME, MID)
    for x, width, mat in ((1.85, 2.85, PANE), (5.85, 1.98, JADE), (10.12, 3.04, PANE)):
        bay(front, x, y + (x - 5.8) * 0.026, width, mat)
    for s in (-1, 1):
        front.panel(
            5.85 + 0.43 * s,
            0.66,
            y + 0.56,
            y + 1.96,
            0.102,
            (0, (103, 144, 117)),
            CLOSE,
        )
        front.panel(5.85 + 0.43 * s, 0.57, y + 0.637, y + 1.86, 0.119, JADE, CLOSE)
    front.band(5.85, 2.32, y + 2.34, 0.087, 0.168, JADE, CLOSE)
    for x in (3.91, 8.05):
        lantern(front, x, y + 3.46)
    first = Face(g, (9.19, -2.069), (12.925, -2.071))
    first.panel(1.86, 3.72, 7.91, y + 4.16, 0.031, STONE, MID)
    bay(first, 1.94, h["passage"], 2.92, PANE)
    first.band(1.86, 3.72, y + 4.16, 0.093, 0.149, LIME, MID)
    garden = Face(g, (23.87, 1.011), (12.9, 1.011))
    g.box(12.88, 1.011, 23.91, 1.31, 7.97, y + 0.68, STONE, FAR)
    g.box(12.82, 0.979, 23.95, 1.36, y + 0.68, y + 0.795, LIME, MID)
    for i in np.linspace(0.09, 10.88, 61):
        g.beam(
            garden.p(i, y + 0.75, -0.126),
            garden.p(i, y + 2.01, -0.126),
            0.031,
            IRON,
            CLOSE,
        )
    for q in (0.87, 1.98):
        g.beam((12.87, 1.134, y + q), (23.89, 1.134, y + q), 0.058, IRON, MID)
    # Back of the house immediately north of the fountain.
    end = Face(g, (33.88, 1.119), (23.92, 1.051))
    end.panel(4.98, 9.96, 8.24, y + 3.77, 0.029, PLASTER, MID)
    for x in (1.32, 4.84, 8.37):
        end.light(x, 1.18, y + 1.19, y + 3.04, depth=0.061)
    end.panel(1.32, 1.21, y + 1.16, y + 3.09, 0.218, PALE, MID)
    for s in (-1, 1):
        end.panel(1.32 + s * 0.307, 0.507, y + 1.25, y + 3.0, 0.243, IRON, CLOSE)
        for k in range(22):
            y1 = y + 1.25 + k * 0.079
            end.panel(1.32 + s * 0.307, 0.526, y1, y1 + 0.037, 0.252, LIME, CLOSE)
    # Opposite the church garden, past the corner. No change to Charlemagne.
    gate = Face(g, (30.095, -13.36), (29.696, -2.117))
    gate.panel(5.59, 11.18, 8.14, y + 4.86, 0.057, STONE, MID)
    gate.band(5.59, 11.18, y + 4.81, 0.124, 0.163, WARM, MID)
    for x in (2.12, 8.68):
        bay(gate, x, h["return"], 3.19, DARK, gate=True)
    gate.oculus(5.45, y + 3.53, 0.39)
    gate.panel(5.45, 1.03, y + 0.09, y + 2.46, 0.092, (0, (88, 58, 43)), MID)
    plaque(gate, 0.51, y + 2.80)
    reverse = Face(g, (26.21, -2.61), (26.712, -13.31))
    reverse.panel(5.35, 10.70, 8.07, y + 4.70, 0.037, STONE, MID)
    reverse.band(5.35, 10.70, y + 4.69, 0.105, 0.151, WARM, MID)
    for x in (2.03, 5.39, 8.79):
        bay(reverse, x, h["return"], 2.78, (19, (115, 130, 130)))
    lantern(reverse, 7.06, y + 3.99)
    # Downpipe between the last shutter and the back wall.
    g.post((33.47, 0.914), 0.082, y - 0.2, y + 5.23, IRON, MID)
    for u in (27.07, 29.24):
        g.box(u - 0.154, -13.09, u + 0.154, -12.78, 8.15, 9.06, WARM, FAR, cap=LIME)
