"""Columns and bowed court of the Hôtel de Beauvais."""

from itertools import pairwise
from math import cos, pi, sin

import numpy as np
from paris_halles_mesh import CLOSE, FAR, GLASS, IRON, LIME, MID, SLATE, TRIM, ZINC
from paris_industrial import lathe, loft
from paris_marais_hotels import Face
from paris_miron_beauvais import (
    BACK,
    BOW,
    CUT,
    PAINT,
    PALE,
    SAND,
    arch_light,
    ellipse,
    head,
    rustication,
)

LEVEL = 15.72


def column(g, x, z, low, top, r):
    g.box(
        x - r * 1.72,
        z - r * 1.72,
        x + r * 1.72,
        z + r * 1.72,
        low - 0.34,
        low + 0.52,
        SAND,
    )
    g.box(
        x - r * 1.47,
        z - r * 1.47,
        x + r * 1.47,
        z + r * 1.47,
        low + 0.51,
        low + 0.88,
        CUT,
    )
    lathe(
        g,
        x,
        z,
        [
            (low + 0.87, 1.41 * r),
            (low + 0.99, 1.38 * r),
            (low + 1.18, r),
            (top - 0.27, 0.87 * r),
            (top - 0.23, r),
            (top - 0.09, 1.36 * r),
        ],
        PALE,
        FAR,
        10,
    )
    g.box(
        x - r * 1.47,
        z - r * 1.47,
        x + r * 1.47,
        z + r * 1.47,
        top - 0.11,
        top + 0.085,
        LIME,
    )
    for h in (top - 0.39, low + 1.071):
        g.post((x, z), 1.16 * r, h, h + 0.079, CUT, CLOSE, n=10)


def gallery(f):
    """Continuous iron gallery running round the upper court."""
    p, g, w = f.p, f.g, f.width
    for y, h, d, mat in [
        (LEVEL - 0.614, 0.119, 0.306, CUT),
        (LEVEL - 0.232, 0.137, 0.622, SAND),
        (LEVEL - 0.04, 0.227, 0.768, LIME),
    ]:
        f.band(w * 0.5, w + 0.08, y, h, d, mat, FAR)
    for x in np.linspace(0.139, w - 0.139, max(2, round(w / 0.569))):
        g.beam(
            p(x, LEVEL - 0.548, 0.189), p(x, LEVEL - 0.288, 0.629), 0.146, CUT, CLOSE
        )
    for dy in (0.111, 0.886):
        g.beam(
            p(-0.062, LEVEL + dy, 0.655),
            p(w + 0.062, LEVEL + dy, 0.655),
            0.042,
            IRON,
            MID,
        )
    for j, x in enumerate(np.linspace(0.041, w - 0.041, max(3, round(w / 0.183)))):
        g.beam(
            p(x, LEVEL + 0.063, 0.655), p(x, LEVEL + 0.907, 0.655), 0.031, IRON, CLOSE
        )
        if j % 2 == 0:
            s = min(x, 0.072)
            g.strips(
                [
                    p(x, LEVEL + 0.11, 0.659),
                    p(x - s, LEVEL + 0.47, 0.659),
                    p(x, LEVEL + 0.831, 0.659),
                ],
                0.024,
                IRON,
                TRIM,
            )


def oval(f, u, w, h):
    ellipse(f, u, h, 0.078, w, 0.412, GLASS, MID, 18)
    ring = [
        f.p(u + w * cos(t), h + 0.432 * sin(t), 0.133)
        for t in np.linspace(0, 2 * pi, 18)
    ]
    f.g.strips(ring, 0.109, LIME, CLOSE)
    f.panel(u, 2 * w, h - 0.03, h + 0.03, 0.131, PAINT, CLOSE)
    for sign in (-1, 1):
        f.panel(u + sign * 0.195, 0.051, h - 0.417, h + 0.417, 0.124, PAINT, CLOSE)


def apse(g, h):
    # The existing roofs behind the bowed termination have a much lower
    # centre. Set the three oval windows against the actual polygon edges.
    curve = [
        (17.292, 33.054),
        (14.937, 35.249),
        (11.549, 35.554),
        (9.719, 34.565),
        (8.647, 33.183),
    ]
    for j, (a, b) in enumerate(pairwise(curve)):
        f = Face(g, a, b)
        w = f.width
        f.panel(w * 0.5, w, 8.97, LEVEL - 0.154, 0.031, CUT)
        if j < 3:
            arch_light(f, w * 0.5, w - 0.428, 9.43, 12.41, 0.335, bars=6)
            oval(f, w * 0.5, min(0.754, w * 0.25), 14.116)
            head(f, w * 0.5, 13.07, 0.197, 0.67)
        f.band(0.068, 0.27, 12.32, 5.932, 0.209, PALE)
        gallery(f)
    # The stone terrace above the central windows steps back to the chapel.
    # This leaves its upper columns freestanding instead of burying them
    # in the facades behind the ironwork.
    x = 13.05
    level = h["terrace"]
    g.solid(
        [
            (8.58, 33.12),
            (9.73, 34.62),
            (11.56, 35.573),
            (14.96, 35.278),
            (17.32, 33.087),
            (17.10, 37.05),
            (14.71, 38.94),
            (11.21, 39.17),
            (8.74, 36.16),
        ],
        level - 0.284,
        level + 0.097,
        CUT,
        cap=ZINC,
    )
    g.box(10.437, 36.077, 15.863, 39.72, level - 0.24, h["gallery"] - 0.21, CUT)
    chapel = Face(g, (15.863, 36.077), (10.437, 36.077))
    w = chapel.width
    arch_light(chapel, w * 0.5, 2.067, 16.33, 19.423, 1.12)
    for x1 in (x - 1.837, x + 1.837):
        column(g, x1, 35.43, level, 21.173, 0.243)
    for y, width, mat in (
        (21.26, 5.32, CUT),
        (21.61, 5.78, LIME),
        (22.152, 5.378, SAND),
    ):
        g.box(x - width / 2, 34.83, x + width / 2, 36.44, y - 0.159, y + 0.177, mat)
    for u in np.linspace(x - 2.27, x + 2.27, 14):
        g.post((u, 35.07), 0.076, 21.781, 22.083, CUT, CLOSE, n=6)
    rings = []
    for y, width in (
        (22.29, 2.859),
        (22.45, 2.641),
        (23.60, 2.105),
        (23.87, 1.646),
        (24.021, 0.18),
    ):
        rings.append(
            [
                (x + a * width, 37.16 + b * 0.748 * width, y)
                for a, b in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
            ]
        )
    loft(g, rings, SLATE, FAR)
    g.post((x, 37.16), 0.14, 23.98, 24.51, ZINC, FAR)
    for a, b in [
        ((8.617, 33.208), (10.459, 36.182)),
        ((15.826, 36.14), (17.391, 32.78)),
    ]:
        f = Face(g, a, b)
        f.panel(f.width / 2, f.width, level + 0.011, 21.894, 0.04, CUT, FAR)
        f.light(f.width / 2, 1.26, 16.412, 20.72, 0.068)
        f.band(f.width / 2, f.width, 21.92, 0.261, 0.271, LIME)


def side(g, a, b, n, height, *, low=False):
    f = Face(g, a, b)
    w = f.width
    f.panel(w / 2, w, 8.92, height, 0.027, CUT, FAR)
    gallery(f)
    for y in [height - 0.32, height - 0.095]:
        f.band(w / 2, w + 0.072, y, 0.143, 0.312, PALE)
    if not low:
        f.band(w / 2, w, 21.839, 0.223, 0.275, CUT)
    for x in np.linspace(0, w, n + 1):
        rustication(f, x, 0.312, 9.21, LEVEL - 0.236, 0.136)
        f.band(x, 0.18, (LEVEL + height) / 2, height - LEVEL, 0.156, PALE)
        f.band(x, 0.267, height - 0.505, 0.188, 0.225, CUT, CLOSE)
    for i in range(n):
        x = (i + 0.5) * w / n
        width = min(1.758, w / n - 0.715)
        f.light(x, width, 16.20, 20.82, 0.065)
        if low:
            arch_light(f, x, width + 0.09, 9.58, 12.286, 0.649)
            oval(f, x, width * 0.383, 14.064)
        else:
            f.light(x, width, 22.745, height - 0.965, 0.059)
            f.light(x, width * 0.747, 10.48, 12.58, 0.062)
            f.light(x, width * 0.747, 13.39, 14.56, 0.062)


def rotunda(g, h):
    f = Face(g, (0, BACK), (1, BACK))
    for x in (7.06, 17.705):
        arch_light(f, x, 2.321, 9.12, 12.871, 1.486, bars=7)
        f.light(x, 1.944, 16.604, 20.718)
        f.light(x, 2.106, 22.762, 27.15)
    for x in (5.036, 8.68, 16.27, 19.25):
        rustication(f, x, 0.452, 8.993, 15.146, 0.146)
        for y in (16.091, 22.072):
            f.band(x, 0.204, y + 2.722, 5.49, 0.192, CUT)
            f.band(x, 0.324, y + 5.41, 0.228, 0.273, LIME, CLOSE)
    for x in (BOW - 1.94, BOW + 1.94):
        column(g, x, 18.022, h["portico"], 14.835, 0.298)
    for a, b in [(4.804, 9.603), (16.757, 19.68)]:
        gallery(Face(g, (a, BACK), (b, BACK)))
    for y, d in ((21.716, 0.278), (22.044, 0.412), (27.756, 0.333), (27.969, 0.501)):
        f.band(12.19, 14.757, y, 0.221, d, LIME)
    # Facet the bow at the reveal of each bay, with a continuous projecting slab.
    arc = [
        (BOW + x, BACK + z)
        for x, z in [
            (-3.635, -0.101),
            (-3.32, 0.803),
            (-2.04, 1.824),
            (-1.133, 2.098),
            (1.133, 2.098),
            (2.04, 1.824),
            (3.32, 0.803),
            (3.635, -0.101),
        ]
    ]
    g.solid(arc, 14.844, h["bow"] - 0.994, PALE, cap=SLATE, bottom=True)
    for i, (a, b) in enumerate(pairwise(arc)):
        face = Face(g, a, b)
        w = face.width
        gallery(face)
        for y in (21.723, 22.049, 27.87, 28.021):
            face.band(w * 0.5, w + 0.066, y, 0.181, 0.254, CUT)
        if i in (1, 3, 5):
            if i == 3:
                arch_light(face, w * 0.5, 1.835, 16.681, 19.964, 1.136)
                head(face, w * 0.5, 21.188, 0.192, 0.653)
            else:
                face.light(w * 0.5, w - 0.38, 16.742, 19.494)
                face.light(w * 0.5, w - 0.38, 20.12, 21.136)
            face.light(w * 0.5, w - 0.286, 22.79, 27.243)
        else:
            for x in (0.12, w - 0.12):
                face.band(x, 0.16, 18.64, 5.423, 0.219, LIME)
                face.band(x, 0.16, 24.99, 5.485, 0.215, LIME)
                for y in (21.341, 27.663):
                    face.band(x, 0.277, y, 0.229, 0.264, CUT, CLOSE)
    rings = []
    for t, high in [
        (1, h["bow"] - 0.995),
        (0.94, h["bow"] - 0.38),
        (0.775, h["bow"] + 0.91),
        (0.482, h["bow"] + 1.487),
        (0.052, h["bow"] + 1.761),
    ]:
        rings.append(
            [(BOW + (x - BOW) * t, BACK + (z - BACK) * t, high) for x, z in arc]
        )
    loft(g, rings, SLATE, FAR)
    for u in (6.81, 12.967, 17.813):
        v = 18.22 if u == 12.967 else 16.204
        y = h["bow"] - 0.322 if u == 12.967 else h["back"] - 0.061
        g.box(u - 0.669, v - 3.201, u + 0.669, v, y - 0.34, y + 1.897, ZINC)
        face = Face(g, (u, v), (u + 1, v))
        arch_light(face, 0, 0.976, y - 0.011, y + 1.22, 0.359)


def courtyard(g, h):
    rotunda(g, h)
    side(g, (4.872, 24.369), (4.774, BACK), 2, 27.025)
    side(g, (19.449, 16.581), (19.94, 24.881), 2, 28.098)
    side(g, (8.091, 30.228), (4.872, 24.369), 2, h["gallery"] - 0.213, low=True)
    side(g, (8.647, 33.183), (8.091, 30.228), 1, h["gallery"] - 0.273, low=True)
    # The east side is a thin screen wall. Both neighbouring buildings
    # already exist, but the original building polygons leave a gap.
    g.solid(
        [
            (19.94, 24.881),
            (18.573, 27.764),
            (19.192, 27.891),
            (19.69, 27.682),
            (20.957, 24.756),
        ],
        8.96,
        h["screen"],
        CUT,
        cap=ZINC,
    )
    side(g, (19.94, 24.881), (18.573, 27.764), 1, h["screen"] - 0.217, low=True)
    side(g, (18.573, 27.764), (17.292, 33.054), 2, h["gallery"] - 0.237, low=True)
    apse(g, h)
