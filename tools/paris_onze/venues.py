"""Rue Amelot and bd Voltaire. Metric sections fitted to IGN and the game ground."""

from math import cos, sin, pi, hypot, tau
from pathlib import Path
import numpy as np
import shapely as sh
import re
from paris_architecture import ROOT
from paris_halles import nearby, Overlay
from paris_halles_mesh import (
    Mesh,
    FAR,
    MID,
    CLOSE,
    STONE,
    IRON,
    WARM,
    LIME,
    SHADE,
    SLATE,
)
from paris_statues import panel, block, frame, bulb, head
from paris_industrial import pipe
from paris_quadrige import horse
from paris_cite_letters import inscription, GLYPHS
from paris_onze_eglises.build import components

CREAM = (21, (242, 218, 162))
BUFF = (21, (210, 164, 101))
GILT = (44, (217, 177, 79), 221)
BRASS = (44, (180, 135, 52), 221)
PATINA = (44, (64, 103, 91))
BLACK = (43, (32, 35, 38))
INK = (0, (34, 38, 47))
GLAZE = (19, (65, 84, 99))
RED = (0, (156, 48, 42))
DARK = (0, (94, 34, 41))
GREEN = (0, (96, 158, 138))
PEARL = (21, (233, 219, 196))
YELLOW = (21, (238, 214, 124))
PANEL = (0, (50, 65, 68))
ZINC_BLUE = (10, (94, 109, 119), 128)
HERE = Path(__file__).parent
GLYPHS["V"] = ("04 10 20 34",)


def world(origin, n):
    nx, nz = np.array(n) / hypot(*n)
    return lambda v: np.asarray(v) @ np.array([[nz, -nx], [nx, nz]]) + origin


def face(x, v, y):
    return x, v, y


def ring(g, p, x, z, y, r, width, m, lod=CLOSE, ratio=1.0):
    for i in range(24):

        def a(j, sz):
            t = tau * j / 24
            return p(x + sz * cos(t), z, y + ratio * sz * sin(t))

        g.quad(a(i, r), a(i + 1, r), a(i + 1, r - width), a(i, r - width), m, lod)


def pane(g, p, x, w, y, h, d, m=GLAZE):
    panel(g, p, x - w / 2, x + w / 2, d, y, y + h, m, FAR)
    for t in (-0.48, 0, 0.48):
        panel(g, p, x + w * t - 0.042, x + w * t + 0.042, d + 0.038, y, y + h, INK, 146)
    for v in (0.04, 0.56, 0.96):
        panel(
            g,
            p,
            x - w / 2,
            x + w / 2,
            d + 0.043,
            y + h * v - 0.04,
            y + h * v + 0.04,
            INK,
            146,
        )


def theatre():
    # The original auditorium behind the listed facade stays intact.
    g = Mesh(world((5948.40, -646.80), (18.0, -19.8)))
    B = g.box
    B(-13.39, -0.25, 13.39, 0.18, 8.75, 21.02, PEARL)
    B(-13.31, 0.155, 13.31, 0.246, 14.61, 20.72, YELLOW)
    for y, d, h, m in [
        (9.5, 0.27, 0.12, SHADE),
        (14.26, 0.74, 0.28, LIME),
        (14.54, 0.86, 0.12, WARM),
        (20.39, 0.32, 0.13, RED),
        (20.70, 0.47, 0.23, RED),
        (21.02, 0.58, 0.17, DARK),
    ]:
        B(-13.39, -0.03, 13.39, d, y, y + h, m, FAR, bottom=True)
    for i in range(7):
        x = (i - 3) * 3.76
        outer = i in (0, 6)
        for k, r, d, m in (
            (0, 1.52, 0.27, RED),
            (1, 1.42, 0.30, CREAM),
            (2, 1.31, 0.33, DARK),
            (3, 1.15, 0.355, GLAZE),
        ):
            pts = [(x - r, d, 14.74), (x + r, d, 14.74), (x + r, d, 18.19)]
            if outer:
                pts.extend(
                    [
                        (x + r * cos(a), d, 18.19 + r * sin(a))
                        for a in np.linspace(0.1, pi, 15)
                    ]
                )
            else:
                pts.extend(
                    [
                        (x + 0.62 * r, d, 18.19 + r * 0.82),
                        (x - 0.62 * r, d, 18.19 + r * 0.82),
                        (x - r, d, 18.19),
                    ]
                )
            for j in range(1, len(pts) - 1):
                g.tri(pts[0], pts[j], pts[j + 1], m, FAR if k in (0, 3) else 162)
        for t in [-0.63, 0, 0.63]:
            g.wall(
                (x + t - 0.052, 0.384), (x + t + 0.052, 0.384), 14.7, 19.09, DARK, 130
            )
        for h in (15.08, 17.92, 18.19):
            g.wall((x - 1.19, 0.39), (x + 1.19, 0.39), h, h + 0.094, DARK, 130)
        for s in (-1, 1):
            for m, r, H in ((GREEN, 1.73, 20.41), (RED, 1.59, 20.24)):
                g.strips(
                    [
                        (x + s * r, 0.285, 18.15),
                        (x + s * r, 0.285, H - 1.16),
                        (x, 0.285, H),
                    ],
                    0.09,
                    m,
                    118,
                )
        for j in range(9):
            c = x + (j - 4) * 0.36
            g.wall((c - 0.023, 0.345), (c + 0.023, 0.345), 20.50, 20.67, CREAM, 95)
        B(x - 0.119, 0.06, x + 0.119, 0.72, 13.84, 14.26, STONE, 105, bottom=True)
    for j in range(8):
        x = (j - 3.5) * 3.76
        B(x - 0.155, 0.18, x + 0.155, 0.41, 14.65, 20.56, RED, 188)
        B(x - 0.09, 0.35, x + 0.09, 0.44, 15.78, 19.78, GREEN, 126)
        for h, r in ((19.73, 0.26), (15.26, 0.16)):
            ring(g, face, x, 0.465, h, r, 0.12, RED, 102)
            ring(g, face, x, 0.468, h, r - 0.10, r - 0.10, CREAM, 102)
    # Continuous slender balcony on the string course. Keep the pickets local.
    for h in (14.69, 15.49):
        B(-13.33, 0.725, 13.33, 0.782, h, h + 0.055, IRON, 135)
    for x in np.linspace(-13.3, 13.3, 149):
        g.wall((x - 0.017, 0.747), (x + 0.017, 0.747), 14.68, 15.5, BLACK, 68)
    for s in (-1, 1):
        x = s * 10.91
        B(x - 1.42, 0.17, x + 1.42, 0.257, 9.1, 12.55, BLACK)
        B(x - 1.61, 0.21, x + 1.61, 0.63, 12.37, 12.82, INK, MID, bottom=True)
        for t in (-1, 0, 1):
            pane(g, face, x + t * 0.866, 0.80, 9.55, 2.52, 0.29)
        if s == 1:
            inscription(
                g,
                lambda u, v, h: (x + u, v, h),
                "BATACLAN",
                13.06,
                0.273,
                0.095,
                BLACK,
                100,
            )
        else:
            ring(g, face, x, 0.284, 12.18, 1.23, 0.12, DARK, 132)
    for j in range(8):
        pane(
            g,
            face,
            (j - 3.5) * 2.12,
            2.082,
            9.32,
            4.32,
            0.248,
            PANEL if j in (0, 7) else GLAZE,
        )
    g.quad(
        (-8.8, 0.18, 13.92),
        (8.8, 0.18, 13.92),
        (8.8, 3.83, 13.03),
        (-8.8, 3.83, 13.03),
        BLACK,
    )
    B(-8.8, 3.79, 8.8, 3.86, 12.55, 13.05, BLACK, bottom=True)
    for h in (12.59, 12.99):
        g.wall((-8.8, 3.875), (8.8, 3.875), h, h + 0.046, GILT, 112)
    inscription(g, face, "BATACLAN   CAFE", 12.68, 3.89, 0.062, GILT, 76)
    for x in (-8.6, -4.32, 0, 4.32, 8.6):
        g.post((x, 3.69), 0.056, 8.97, 13.11, IRON, 124, 6)
    # Stepped tiled pavilion, zinc return and pierced central dormer.
    B(-7.41, -9.6, 7.41, -0.017, 20.66, 25.39, YELLOW)
    B(-7.8, -9.89, 7.8, 0.41, 25.38, 25.61, DARK, bottom=True)
    for x in (-6.77, -2.16, 2.16, 6.77):
        B(x - 0.095, -0.17, x + 0.095, 0.07, 21.05, 25.33, PEARL, 188)
    for x in (-4.65, 4.65):
        pane(g, face, x, 2.03, 21.99, 2.07, 0.038)
    ring(g, face, 0, 0.032, 23.12, 1.54, 1.54, GLAZE, 218)
    ring(g, face, 0, 0.055, 23.12, 1.57, 0.196, RED, 218)
    pane(g, face, 0, 1.86, 22.17, 1.91, 0.083)
    for y, x, z, w, d, h in [
        (25.60, 7.94, 0.44, 5.04, -2.99, 27.68),
        (30.58, 5.39, -2.52, 3.46, -4.39, 31.12),
    ]:
        g.solid([(-w, d), (w, d), (w, -8.19), (-w, -8.19)], y - 0.11, h + 0.03, SLATE)
        a = [(-x, z), (x, z), (x, -10.07), (-x, -10.07)]
        b = [(-w, d), (w, d), (w, -8.19), (-w, -8.19)]
        for j in range(4):
            g.quad((*a[j - 1], y), (*a[j], y), (*b[j], h), (*b[j - 1], h), ZINC_BLUE)
            g.beam((*a[j], y), (*b[j], h), 0.146, SLATE, MID)
        for c in np.linspace(-1, 1, 25):
            g.beam((c * x, z, y + 0.04), (c * w, d, h + 0.04), 0.048, SLATE, 120)
    B(-4.89, -8.32, 4.89, -2.96, 27.61, 30.60, PEARL)
    for x in (-3.81, -1.34, 1.34, 3.81):
        pane(g, face, x, 1.0, 28.17, 1.94, -2.92)
    for x in (-2.62, 2.62):
        B(x - 0.128, -3.20, x + 0.128, -2.81, 27.66, 30.63, RED, 195)
    B(-2.78, -3.09, 2.78, -2.72, 30.42, 30.65, RED)
    for x in (-4.64, -2.74, 2.74, 4.64):
        B(x - 0.55, -3.45, x + 0.55, -0.84, 25.93, 27.13, PEARL, 159)
        B(x - 0.71, -3.57, x + 0.71, -0.64, 27.1, 27.24, SLATE, 159)
        pane(g, face, x, 0.83, 26.06, 0.91, -0.8)
    g.tri((-2.18, 0.40, 25.61), (2.18, 0.40, 25.61), (0, 0.40, 28.11), LIME)
    g.strips(
        [(-2.25, 0.44, 25.61), (0, 0.44, 28.18), (2.25, 0.44, 25.61)], 0.15, SLATE, 192
    )
    ring(g, face, 0, 0.467, 26.55, 0.427, 0.427, INK, 180)
    ring(g, face, 0, 0.472, 26.55, 0.316, 0.316, PEARL, 124)
    # Brass suspended fittings and bistro furniture under the canopy.
    marble = (21, (214, 195, 174))
    cane = (0, (131, 84, 47))
    for x in (-7.15, -5.57, -3.04, -1.27, 1.27, 3.04, 5.57, 7.15):
        g.post((x, 1.76), 0.287, 9.43, 9.496, marble, 79, 12)
        g.post((x, 1.76), 0.041, 8.52, 9.445, BLACK, 79, 6)
        g.post((x, 1.76), 0.176, 8.65, 8.773, BLACK, 79, 8)
        for side in (-1, 1):
            u = x + side * 0.462
            g.post((u, 1.76), 0.204, 9.119, 9.166, cane, 79, 8)
            for t in (-0.123, 0.123):
                for v in (1.63, 1.89):
                    g.post((u + t, v), 0.018, 8.53, 9.16, BLACK, 79, 4)
            g.beam(
                (u + 0.189 * side, 1.56, 9.156),
                (u + 0.208 * side, 1.56, 9.57),
                0.031,
                cane,
                79,
            )
            g.beam(
                (u + 0.189 * side, 1.96, 9.156),
                (u + 0.208 * side, 1.96, 9.57),
                0.031,
                cane,
                79,
            )
            g.beam(
                (u + 0.208 * side, 1.56, 9.57),
                (u + 0.208 * side, 1.96, 9.57),
                0.042,
                cane,
                79,
            )
        g.post((x, 2.4), 0.021, 12.41, 13.43, IRON, 90, 6)
        bulb(
            g,
            face,
            (x, 2.4, 12.39),
            (0.118, 0.136, 0.143),
            (14, (198, 155, 96)),
            132,
            8,
            4,
        )
    for x in (-6.36, -2.16, 2.16, 6.36):
        for i in range(-4, 5):
            ring(
                g,
                face,
                x + i * 0.39,
                3.902,
                12.8,
                0.047,
                0.047,
                (14, (174, 129, 67)),
                96,
            )
    return g


def rider(g, x, side):
    """Reuse the articulated horse family at street statuary scale."""
    tmp = Mesh(lambda p: p)
    horse(tmp, 0.0, 0.0, 0.0, side, -side * pi / 2)
    for lod, batch in tmp.batches.items():
        dest = g.batches[158 if lod == FAR else 95]
        for pts, *meta in batch:
            dest.append(
                (
                    [
                        (x + u * 0.738, 22.37 + v * 0.738, 13.63 + h * 0.738)
                        for u, v, h in pts
                    ],
                    *meta,
                )
            )
    p = frame(-side * pi / 2, (x, 22.37, 13.63), (0.738,) * 3)
    bulb(g, p, (0.0, -0.13, 2.4), (0.274, 0.215, 0.593), PATINA, 118)
    head(g, p, 0.0, -0.1, 3.124, 0.202, PATINA, PANEL, 118)
    for j in (-1, 1):
        for chain, thickness in [
            (
                [
                    (j * 0.196, -0.124, 2.1),
                    (j * 0.48, 0.18, 1.66),
                    (j * 0.477, 0.043, 1.09),
                ],
                (0.143, 0.126, 0.075),
            ),
            (
                [
                    (j * 0.084, -0.127, 2.72),
                    (j * 0.317, 0.11, 2.4),
                    (j * 0.32, 0.75, 2.44),
                ]
                if j != side
                else [
                    (j * 0.084, -0.127, 2.72),
                    (j * 0.23, -0.24, 3.24),
                    (j * 0.31, -0.23, 3.84),
                ],
                (0.124, 0.087, 0.07),
            ),
        ]:
            pipe(g, [p(*a) for a in chain], thickness, PATINA, 118, 7, True)


def circus():
    C = np.array((5697.379, -674.797))
    g = Mesh(world(C, (-0.968, 0.251)))
    # The scene also needs the irregular service wing of the OSM parcel.
    parcel = sh.from_wkt((HERE / "amelot.wkt").read_text())
    plan = sh.Polygon(
        (np.asarray(parcel.exterior.coords) - C)
        @ world((0, 0), (-0.968, 0.251))(np.eye(2)).T
    )
    wing = plan.difference(sh.Point(0, 0).buffer(20.24))
    for i, zone in enumerate(
        [
            sh.box(-60, -65, 60, -16.6),
            sh.box(6.7, -16.6, 60, 8),
            sh.box(-60, -16.6, 6.7, 8),
        ]
    ):
        for wingpart in sh.get_parts(wing.intersection(zone)):
            if wingpart.area < 6:
                continue
            y = [18.58, 12.55, 12.16][i]
            g.solid(list(wingpart.exterior.coords)[:-1], 4.6, y, WARM, FAR, ZINC_BLUE)
    # Twenty individual planes. Radius and lantern heights fitted on classified returns.
    A = pi / 20

    def point(j, r, h):
        return r * sin(j * A), r * cos(j * A), h

    for j in range(20):
        theta = 2 * j * A
        p = frame(-theta)
        w = 21.12 * sin(A)
        d = 21.12 * cos(A)
        g.wall(p(-w, d, 0)[:2], p(w, d, 0)[:2], 6.42, 24.01, BUFF)
        a, b = 2 * j - 1, 2 * j + 1
        g.quad(
            point(a, 21.65, 23.98),
            point(b, 21.65, 23.98),
            point(b, 3.69, 31.54),
            point(a, 3.69, 31.54),
            ZINC_BLUE,
        )
        g.quad(
            point(a, 3.77, 31.38),
            point(b, 3.77, 31.38),
            point(b, 3.77, 34.21),
            point(a, 3.77, 34.21),
            GLAZE,
        )
        g.tri(point(a, 4.04, 34.24), point(b, 4.04, 34.24), (0, 0, 35.65), SLATE)
        g.beam(point(a, 21.65, 24.04), point(a, 3.74, 31.61), 0.106, SLATE, FAR)
        g.beam(point(a, 3.8, 31.22), point(a, 3.8, 34.31), 0.167, IRON, FAR)
        g.beam(point(a, 3.87, 34.23), point(b, 3.87, 34.23), 0.19, PATINA, FAR)
        g.beam(point(a, 3.81, 31.64), point(b, 3.81, 31.64), 0.134, PATINA, MID)
        for t in (0, -0.52, 0.52):
            g.beam(
                p(t * w, 21.65 * cos(A), 24.045),
                p(t * 0.59, 3.74 * cos(A), 31.615),
                0.047,
                SLATE,
                124,
            )
        # Attic, garland strip, rusticated pedestal, capitals.
        for h, hh, d1, m in [
            (23.63, 0.37, 0.45, PATINA),
            (23.42, 0.22, 0.38, PEARL),
            (22.68, 0.74, 0.07, RED),
            (22.52, 0.16, 0.22, CREAM),
            (19.91, 0.28, 0.16, PEARL),
            (17.92, 0.17, 0.26, CREAM),
            (13.58, 0.22, 0.215, LIME),
            (9.23, 0.25, 0.24, WARM),
        ]:
            block(g, p, -w, w, d - 0.12, d + d1, h, h + hh, m, FAR)
        if j in range(4, 17):
            continue
        for h in (
            9.94,
            10.41,
            10.88,
            11.35,
            11.82,
            12.29,
            12.76,
            13.23,
            14.18,
            14.98,
            15.78,
            16.58,
            17.38,
        ):
            panel(g, p, -w, w, d + 0.018, h, h + 0.038, SHADE, 79)
        for k in (-1, 1):
            x = k * 1.35
            pane(g, p, x, 2.07, 20.23, 2.14, d + 0.042)
            for dx in (-0.68, 0, 0.68):
                xx = x + dx
                g.strips(
                    [
                        p(xx, d + 0.121, 20.25),
                        p(xx - 0.3, d + 0.121, 21.32),
                        p(xx, d + 0.121, 22.3),
                        p(xx + 0.3, d + 0.121, 21.32),
                        p(xx, d + 0.121, 20.25),
                    ],
                    0.042,
                    CREAM,
                    90,
                )
        panel(g, p, -w, w, d + 0.07, 18.1, 19.86, STONE, 180)
        for k in range(-4, 5):
            x = k * 0.646
            # Alternating relief figures with raised arms and draped skirts.
            g.tri(
                p(x - 0.30, d + 0.093, 18.26),
                p(x + 0.31, d + 0.093, 18.26),
                p(x, d + 0.169, 19.45),
                PEARL,
                121,
            )
            g.strips(
                [
                    p(x - 0.34, d + 0.14, 19.28 + (-1) ** k * 0.31),
                    p(x, d + 0.18, 19.12),
                    p(x + 0.34, d + 0.14, 19.28 - (-1) ** k * 0.31),
                ],
                0.124,
                LIME,
                96,
            )
            bulb(g, p, (x, d + 0.16, 19.483), (0.132, 0.12, 0.161), PEARL, 82, 6, 3)
        for k in (-1, 1):
            x = k * 1.37
            g.strips(
                [
                    p(x + i * 1.32, d + 0.124, 22.88 + 0.41 * i * i)
                    for i in np.linspace(-1, 1, 7)
                ],
                0.129,
                PEARL,
                145,
            )
        for k in (-1, 1):
            x = k * w
            block(
                g,
                p,
                x - 0.317,
                x + 0.12,
                d - 0.074,
                d + 0.301,
                13.72,
                22.71,
                CREAM,
                FAR,
            )
            for h in (13.74, 14.04, 21.99, 22.36, 22.68):
                block(g, p, x - 0.377, x + 0.17, d, d + 0.44, h, h + 0.159, LIME, 138)
            for u in (-0.216, -0.096, 0.024):
                panel(g, p, x + u, x + u + 0.049, d + 0.313, 14.21, 21.98, WARM, 83)
    B = g.box
    g.post((0, 0), 0.146, 35.42, 37.09, PATINA, FAR, 10)
    bulb(g, face, (0, 0, 36.57), (0.283, 0.283, 0.303), BRASS, MID)
    B(-2.87, 20.75, 2.87, 21.25, 8.69, 13.56, RED)
    for x in (-1.88, 0, 1.88):
        pane(g, face, x, 1.61, 8.92, 3.05, 21.29, PANEL)
        pane(g, face, x, 1.61, 12.23, 0.96, 21.29, GLAZE)
        B(x - 0.043, 21.29, x + 0.043, 21.41, 8.9, 12.04, RED, 126)
    B(-2.73, 20.8, 2.73, 21.63, 13.38, 15.82, DARK, FAR, bottom=True)
    panel(g, face, -2.61, 2.61, 21.66, 13.51, 15.71, (0, (30, 65, 112)), MID)
    for k in range(16):
        t = tau * k / 16
        g.tri(
            (0, 21.686, 14.61),
            (2.57 * cos(t), 21.686, 14.61 + 1.08 * sin(t)),
            (2.57 * cos(t + 0.13), 21.686, 14.61 + 1.08 * sin(t + 0.13)),
            GILT,
            117,
        )
    ring(g, face, 0, 21.707, 14.61, 0.87, 0.87, RED, 134)
    ring(g, face, 0, 21.726, 14.61, 0.66, 0.119, GILT, 134)
    B(-2.48, 20.87, 2.48, 21.15, 16.06, 17.81, PANEL)
    for name, y in [("CIRQUE", 16.99), ("D’HIVER", 16.28)]:
        inscription(g, face, name, y, 21.21, 0.131, GILT, 157)
    for s in (-1, 1):
        x = s * 3.86
        B(x - 0.92, 20.09, x + 0.92, 23.2, 8.17, 13.43, STONE)
        B(x - 1.23, 20.08, x + 1.23, 23.29, 13.29, 13.63, CREAM, bottom=True)
        for j in range(5):
            B(
                x - 0.95,
                20.88,
                x + 0.95,
                23.24,
                9.21 + 0.786 * j,
                9.27 + 0.786 * j,
                WARM,
                98,
            )
        rider(g, x, -s)
        for i in range(3):
            ring(
                g,
                face,
                s * 2.71,
                21.31,
                16.24 + i * 0.563,
                0.373,
                0.108,
                PATINA,
                128,
                0.87,
            )
        for q in range(45):
            xx = s * (4.87 + q * 0.206)
            g.wall((xx - 0.025, 23.26), (xx + 0.025, 23.26), 8.71, 10.69, IRON, 90)
        for h in (9.02, 10.37):
            g.beam((s * 4.77, 23.26, h), (s * 14.19, 23.26, h), 0.066, IRON, 102)
        for xx in (5.0, 9.54, 14.0):
            g.post((s * xx, 23.26), 0.086, 8.2, 10.88, IRON, 111, 6)
    return g


def volumes(patch):
    # The lidar mesh crosses the lower pavilion in two adjacent tile records.
    # Compress only the obsolete roof envelope above the old cornice. Preserve
    # every shared vertex, the adjoining houses and the rear auditorium.
    rotation = world((0, 0), (18.0, -19.8))(np.eye(2))
    for i, k, d, size, b, q in nearby(
        ROOT, (5935, -660, 5963, -634), include_relief=False
    ):
        if i not in (14489, 14490):
            continue
        region = components(q) == (10 if i == 14489 else 7)
        assert region.sum() == (294 if i == 14489 else 247)
        out = q.copy()
        p = out["p"][region].astype(float)
        x, z = np.moveaxis(
            (p[:, :, (0, 2)] - np.array((5948.40, -646.80))) @ rotation.T, -1, 0
        )
        blend = np.clip((z + 13.0) / 3.0, 0, 1) * np.clip(
            (13.5 - np.abs(x)) / 2.6, 0, 1
        )
        p[:, :, 1] -= blend * 0.998 * np.maximum(p[:, :, 1] - 20.79, 0.0)
        out["p"][region] = p
        a, b, c = out["p"][region].astype(float).transpose(1, 0, 2)
        n = np.cross(b - a, c - a)
        flip = np.where(
            q["id"][region, 0] == 10,
            n[:, 1] < 0,
            np.sum(n * q["n"][region, 0], axis=1) < 0,
        )
        n[flip] *= -1.0
        length = np.linalg.norm(n, axis=1)
        assert length.min() > 1e-7
        out["n"][region] = np.rint(n * (127 / length[:, None]))[:, None]
        patch.replace(i, len(q), size, k, d, out)


def add_venue(patch, g):
    # Neighbouring trim of the same reach belongs in a single draw group.
    for d in list(g.batches):
        if d not in (FAR, MID, 58, 132, 180):
            g.batches[58 if d < 97 else 132 if d <= 150 else 180].extend(
                g.batches.pop(d)
            )
    patch.add(g)


def prior():
    txt = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        txt[
            txt.index("districtFiles") : txt.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    return Overlay(ROOT, names[: names.index("lointain.ikh") + 1])


if __name__ == "__main__":
    patch = prior()
    for i, k, d, size, b, q in nearby(
        ROOT, (5688, -678, 5699, -665), include_relief=False
    ):
        if i != 14437:
            continue
        mask = components(q) == 10
        assert mask.sum() == 867 and abs(q["p"][mask, :, 0].min() - 5675.4) < 0.02
        patch.replace(i, len(q), size, k, d, q[~mask])
    assert len(patch.records) == 1
    volumes(patch)
    assert len(patch.records) == 3
    add_venue(patch, circus())
    add_venue(patch, theatre())
    patch.save(ROOT / "spectacles.ikh")
