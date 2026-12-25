"""Surveyed silhouettes in the second half of the 200-place Paris catalogue.

All positions use IKAROS metres, X east, Z south, Y above 26.9 m NGF.
Use the height profiles in docs/v73/sommets.md. No network or photo textures.
"""

import argparse
import re
from math import cos, pi, sin, tau
from pathlib import Path

import numpy as np
from paris_architecture import ROOT
from paris_beaubourg_frame import Frame
from paris_cafes import consulat, plaster, rose
from paris_figures import Carvings, curved, garment, line, portrait, swell
from paris_halles import Overlay, nearby
from paris_halles_mesh import CLOSE, FAR, LIME, MID, SHADE, SLATE, STONE, WARM, circle
from paris_industrial import Industrial
from paris_portails import CREAM, saint_pierre, sainte_clotilde, trinite
from paris_statues import block, frame, panel

GILT = (44, (199, 157, 69), 221)
GRILLE = (43, (57, 57, 52))
COPPER = (44, (97, 138, 119), 222)
DRAPE = (44, (77, 117, 101), 222)
EMERALD = (43, (36, 104, 85))


def taper(g, x, z, profile, mat, sides=8, reach=FAR, angle=0):
    """Faceted or round frustum with a closed crown. Height, radius and optional lateral drift."""
    lower = None
    for y, r, *offset in profile:
        u, v = offset or (0, 0)
        ring = [(*p, y) for p in circle((x + u, z + v), r, sides, angle)]
        if lower is not None:
            for i in range(sides):
                g.quad(lower[i - 1], ring[i - 1], ring[i], lower[i], mat, reach)
        lower = ring
    for i in range(1, sides - 1):
        g.tri(ring[0], ring[i + 1], ring[i], mat, reach)


def cross(g, x, z, peak, size, orthodox=False):
    a = frame(center=(x, z, peak - size), scale=(size, size, size))
    mat = GILT if orthodox else GRILLE
    g.beam(a(0, 0, -0.05), a(0, 0, 1), size * 0.066, mat, FAR, ends=True)
    g.beam(a(-0.30, 0, 0.66), a(0.30, 0, 0.66), size * 0.06, mat, FAR, ends=True)
    if orthodox:
        for x0, y0, x1, y1 in [(-0.16, 0.86, 0.16, 0.86), (-0.18, 0.41, 0.18, 0.30)]:
            g.beam(a(x0, 0, y0), a(x1, 0, y1), size * 0.046, mat, MID, ends=True)


def clotilde(g):
    # Keep the existing nave and the air gap between the two spires.
    sainte_clotilde(g)
    for x in (-8.73, 8.73):
        g.box(x - 3.82, -3.82, x + 3.82, 3.82, 42.0, 51.8, STONE)
        for h, extent in [(44.88, 4.12), (51.43, 4.01), (51.84, 4.17)]:
            g.box(x - extent, -extent, x + extent, extent, h, h + 0.34, LIME)
        for i in range(4):
            face = frame(i * pi / 2, (x, 0, 0))
            for u in (-1.20, 1.20):
                panel(g, face, u - 0.81, u + 0.81, 3.85, 45.47, 49.65, GRILLE)
                g.tri(
                    face(u - 0.81, 3.85, 49.65),
                    face(u + 0.81, 3.85, 49.65),
                    face(u, 3.85, 51.12),
                    GRILLE,
                    MID,
                )
                for side in (-1, 1):
                    edge = u + side * 0.86
                    g.strips(
                        [
                            face(edge, 3.94, 45.46),
                            face(edge, 3.94, 49.64),
                            face(u, 3.94, 51.19),
                        ],
                        0.17,
                        LIME,
                        MID,
                    )
                for h in np.arange(46.0, 49.7, 0.54):
                    block(
                        g,
                        face,
                        u - 0.78,
                        u + 0.78,
                        3.86,
                        3.96,
                        h,
                        h + 0.08,
                        SHADE,
                        CLOSE,
                    )
            a, b, _ = face(3.19, 3.19, 0)
            g.box(a - 0.62, b - 0.62, a + 0.62, b + 0.62, 44.1, 52.4, LIME)
            taper(
                g,
                a,
                b,
                [(52.3, 0.96), (53.0, 0.91), (57.1, 0.10)],
                STONE,
                4,
                angle=pi / 4,
            )
        taper(
            g,
            x,
            0,
            [(52.0, 3.02), (53.6, 2.95), (69.44, 0.67), (71.15, 0.22)],
            STONE,
            8,
            angle=pi / 8,
        )
        for i in range(8):
            a = tau * i / 8 + pi / 8
            g.beam(
                (x + 3 * cos(a), 3 * sin(a), 52.3),
                (x + 0.27 * cos(a), 0.27 * sin(a), 71.17),
                0.20,
                LIME,
                MID,
            )
            a += pi / 8
            for y, r, h in [
                (53.0, 2.74, 2.9),
                (57.0, 2.25, 2.2),
                (61.0, 1.72, 1.73),
                (65.0, 1.19, 1.15),
            ]:
                p = frame(a - pi / 2, (x, 0, 0))
                g.tri(
                    p(-0.14 * h, r, y),
                    p(0.14 * h, r, y),
                    p(0, r - 0.11 * h, y + h),
                    SHADE,
                    MID,
                )
        cross(g, x, 0, 73.12, 2.06)


def chaillot(g):
    saint_pierre(g)
    # Setbacks and the change from square to octagonal section are visible
    # in both the LiDAR cross-sections and the view up avenue Marceau.
    for lo, hi, r in [(36.0, 56.4, 4.90), (56.4, 63.9, 4.38), (63.9, 66.4, 4.05)]:
        g.box(-r, -r, r, r, lo, hi, STONE)
        g.box(-r - 0.19, -r - 0.19, r + 0.19, r + 0.19, hi - 0.41, hi + 0.09, LIME)
        for sign in (-1, 1):
            for side in (-1, 1):
                u = sign * (r - 0.46)
                v = side * (r - 0.46)
                g.box(u - 0.56, v - 0.56, u + 0.56, v + 0.56, lo, hi + 0.18, LIME)
        for i in range(4):
            f = frame(i * pi / 2)
            for u in (-2.05, 0.0, 2.05):
                panel(
                    g,
                    f,
                    u - 0.64,
                    u + 0.64,
                    r + 0.03,
                    max(44.2, lo + 0.52),
                    hi - 0.74,
                    GRILLE,
                )
                for off in (-0.72, 0.72):
                    block(
                        g,
                        f,
                        u + off - 0.12,
                        u + off + 0.12,
                        r - 0.02,
                        r + 0.19,
                        max(43.2, lo + 0.17),
                        hi - 0.44,
                        CREAM,
                        MID,
                    )
                if hi < 66:
                    for y in np.arange(max(44.4, lo + 0.74), hi - 1.0, 0.51):
                        block(
                            g,
                            f,
                            u - 0.62,
                            u + 0.62,
                            r + 0.04,
                            r + 0.13,
                            y,
                            y + 0.12,
                            SHADE,
                            CLOSE,
                        )
    taper(g, 0, 0, [(66.34, 4.32), (73.6, 4.10), (74.2, 4.29)], LIME, 8, angle=pi / 8)
    for i in range(8):
        f = frame(i * pi / 4)
        g.quad(
            f(-0.91, 4.03, 66.96),
            f(0.91, 4.03, 66.96),
            f(0.91, 3.85, 73.21),
            f(-0.91, 3.85, 73.21),
            GRILLE,
            MID,
        )
        for u in (-0.93, 0, 0.93):
            g.beam(f(u, 4.05, 66.96), f(u, 3.87, 73.21), 0.18, CREAM, MID)
    taper(
        g,
        0,
        0,
        [(74.2, 4.34), (75.2, 3.05), (80.1, 0.68), (81.19, 0.13)],
        SLATE,
        8,
        angle=pi / 8,
    )


def minaret(g):
    # Two pieces of a housing tile used to cross the minaret. Both are
    # removed before installing the decorated shaft and its lantern.
    g.box(-3.13, -3.13, 3.13, 3.13, 12.02, 41.08, CREAM)
    for y, r, h, mat in [
        (24.0, 3.23, 0.3, LIME),
        (38.11, 3.22, 0.28, EMERALD),
        (40.33, 3.32, 0.42, LIME),
        (40.75, 3.4, 0.22, EMERALD),
        (41.0, 3.32, 1.11, CREAM),
    ]:
        g.box(-r, -r, r, r, y, y + h, mat)
    g.box(-1.41, -1.41, 1.41, 1.41, 42.09, 47.78, LIME)
    taper(g, 0, 0, [(47.65, 2.33), (49.18, 0.24)], EMERALD, 4, angle=pi / 4)
    for i in range(4):
        f = frame(i * pi / 2)
        for u in (-2.88, -1.92, -0.96, 0.0, 0.96, 1.92, 2.88):
            block(g, f, u - 0.23, u + 0.23, 2.98, 3.29, 42.10, 42.94, CREAM)
        for u in (-1.70, 0.0, 1.70):
            panel(g, f, u - 0.39, u + 0.39, 3.17, 38.62, 39.82, EMERALD)
        panel(g, f, -2.61, 2.61, 3.156, 24.67, 37.88, EMERALD)
        for j in range(6):
            for k in range(4):
                center = -1.92 + 1.28 * k
                y = 24.86 + 2.14 * j
                for sign in (-1, 1):
                    g.strips(
                        [
                            f(center, 3.22, y),
                            f(center + 0.63 * sign, 3.22, y + 1.06),
                            f(center, 3.22, y + 2.12),
                        ],
                        0.118,
                        CREAM,
                        MID,
                    )
        panel(g, f, -0.44, 0.44, 1.44, 43.23, 46.23, EMERALD)
        block(g, f, -1.49, 1.49, 1.35, 1.48, 46.88, 47.4, EMERALD, MID)
    g.post((0, 0), 0.052, 49.0, 51.73, GILT, FAR)
    for y, r in [(49.55, 0.29), (50.21, 0.23), (50.72, 0.16)]:
        swell(g, frame(), (0, 0, y), (r, r, r), GILT, FAR)


def bulb(g, x, z, y, radius, crown, peak):
    """Bulb and finial from the measured drum and highest returns."""
    profile = [
        (y + (crown - y) * v, radius * r)
        for v, r in [
            (0, 0.75),
            (0.11, 0.96),
            (0.22, 1.0),
            (0.38, 0.93),
            (0.51, 0.76),
            (0.74, 0.37),
            (0.91, 0.17),
            (1, 0.07),
        ]
    ]
    taper(g, x, z, profile, GILT, 24)
    cross(g, x, z, peak, peak - crown + 0.10, True)


def branly(g):
    trinite(g)
    # The four satellite drums were lost when points classified as
    # non-buildings were excluded from the general purpose roof fitter.
    for u, v in [
        (-7.65, -7.65),
        (-7.65, 7.65),
        (7.65, -7.65),
        (7.65, 7.65),
        (0.0, 0.0),
    ]:
        large = u == 0.0
        radius = 5.28 if large else 2.45
        top = 30.91 if large else 27.1
        if large:
            g.box(-6.19, -6.19, 6.19, 6.19, 23.20, 23.62, CREAM)
        r = radius * 0.77
        taper(
            g,
            u,
            v,
            [
                (23.39, r * 1.08),
                (23.81, r),
                (top - 0.41, r),
                (top - 0.22, r * 1.06),
                (top + 0.03, r * 1.06),
            ],
            CREAM,
            24,
        )
        for i in range(16 if large else 12):
            p = frame(i * tau / (16 if large else 12), (u, v, 0))
            lo = 24.51 if large else 24.0
            block(
                g,
                p,
                -r * 0.076,
                r * 0.076,
                r * 0.973,
                r * 1.022,
                lo,
                top - 0.64,
                GRILLE,
                MID,
            )
        bulb(g, u, v, top, radius, 37.05 if large else 30.75, 39.17 if large else 32.10)


def daru(g):
    # Retain the inspected pyramidal roofs in the existing building.
    for u, v in [(0, 0), (-9.85, 0), (9.85, 0), (0, 9.85), (0, -9.85)]:
        main = u == v == 0
        y = 57.66 if main else 45.74 if u > 0 else 44.02
        r = 1.44 if main else 0.72
        taper(
            g,
            u,
            v,
            [
                (y - 3.1, r * 1.09),
                (y - 0.38, r * 0.74),
                (y - 0.21, r * 0.81),
                (y + 0.04, r * 0.81),
            ],
            LIME,
            12,
        )
        bulb(g, u, v, y, r, y + (3.87 if main else 1.94), y + (5.62 if main else 3.28))


def flame(g, x, z, y, scale):
    def spire(profile):
        taper(
            g,
            x,
            z,
            [
                (y + dy * scale, r * scale, u * scale, v * scale)
                for dy, r, u, v in profile
            ],
            GILT,
            16,
        )

    spire(
        [
            (0, 0.17, 0, 0),
            (0.15, 0.43, 0, 0),
            (0.45, 0.48, 0.06, 0),
            (0.69, 0.41, 0.13, 0),
            (0.96, 0.27, 0.15, 0),
            (1.21, 0.17, 0.23, 0),
            (1.44, 0.093, 0.35, -0.05),
            (1.7, 0.01, 0.46, -0.08),
        ]
    )
    spire(
        [
            (0.11, 0.085, 0.0, 0.0),
            (0.41, 0.25, -0.28, 0.05),
            (0.58, 0.17, -0.41, 0.03),
            (0.88, 0.02, -0.48, -0.04),
        ]
    )
    spire(
        [
            (0.10, 0.10, 0.03, 0.0),
            (0.29, 0.26, 0.29, 0.04),
            (0.51, 0.18, 0.47, 0.12),
            (0.75, 0.11, 0.63, 0.1),
            (0.98, 0.01, 0.69, 0.07),
        ]
    )


def alma(g):
    # The small base sits on the traffic island. Do not span the cut below.
    granite = (43, (51, 53, 54))
    g.box(-0.79, -0.79, 0.79, 0.79, 6.63, 7.26, granite)
    taper(
        g,
        0,
        0,
        [
            (7.21, 0.60),
            (7.62, 0.45),
            (7.78, 0.53),
            (8.05, 0.48),
            (8.30, 0.92),
            (8.48, 1.02),
        ],
        granite,
        24,
    )
    panel(g, frame(), -0.40, 0.40, 0.81, 7.03, 7.21, GILT)
    taper(g, 0, 0, [(8.44, 1.08), (8.66, 1.03), (8.72, 0.71)], GILT, 24)
    flame(g, 0, 0, 8.65, 1.31)


def liberty(g):
    # Seen from downriver. The torch is in her right hand, the tablet
    # braced by the left forearm. Keep the opening underneath the elbow.
    p = frame()
    for lo, hi, r, mat in [
        (1.48, 2.01, 2.67, WARM),
        (2.0, 2.34, 2.49, LIME),
        (2.34, 3.98, 2.22, STONE),
        (3.98, 4.27, 2.32, LIME),
        (4.27, 4.64, 2.01, STONE),
        (11.88, 12.12, 1.82, LIME),
        (12.12, 12.47, 1.96, STONE),
        (12.47, 12.72, 1.86, WARM),
        (12.72, 13.07, 1.63, COPPER),
    ]:
        g.box(-r, -r, r, r, lo, hi, mat)
    taper(g, 0, 0, [(4.63, 2.71), (11.94, 2.23)], STONE, 4, angle=pi / 4)
    for i in range(4):
        f = frame(i * pi / 2)
        panel(g, f, -0.61, 0.61, 1.88, 5.63, 6.42, DRAPE)
        for y in (5.0, 6.57, 8.2, 9.8, 11.31):
            radius = 1.918 - 0.046 * (y - 4.63)
            block(
                g,
                f,
                -radius,
                radius,
                radius - 0.035,
                radius + 0.025,
                y,
                y + 0.036,
                SHADE,
                CLOSE,
            )
    garment(
        g,
        p,
        [
            (12.94, 0.08, 0.04, 1.21, 1.02, 0.087, 0.4),
            (13.19, 0.10, 0.02, 1.39, 1.27, 0.146, 0.5),
            (13.85, 0.09, 0.04, 1.28, 1.02, 0.113, 0.1),
            (15.22, 0.15, 0.16, 1.12, 0.98, 0.104, 0.9),
            (16.71, 0.10, 0.05, 0.93, 0.76, 0.081, 2.0),
            (17.24, -0.01, 0.01, 0.81, 0.61, 0.095, 1.0),
            (18.28, -0.05, 0.02, 1.02, 0.76, 0.088, 0.4),
            (18.71, -0.09, 0.05, 1.10, 0.60, 0.084, 0.1),
            (18.96, -0.13, 0.08, 0.41, 0.43, 0.052, 0.7),
        ],
        COPPER,
        FAR,
        n=36,
        count=12,
    )
    # A heavier diagonal fold sits on the shifted hip.
    for i in range(5):
        d = i * 0.174
        curved(
            g,
            p,
            [
                (0.88, -0.1, 18.86 - d),
                (0.67, 0.62, 18.68 - d),
                (0.12, 0.79, 18.28 - d),
                (-0.59, 0.60, 17.92 - d),
                (-0.86, 0.11, 17.82 - d),
            ],
            [0.083, 0.095, 0.086, 0.084, 0.093],
            DRAPE,
            MID,
        )
    for i in range(7):
        a = (i - 3) * 0.39
        curved(
            g,
            p,
            [
                (1.32 * sin(a), 1.16 * cos(a), 13.11),
                (1.04 * sin(a + 0.11) + 0.16, 1.01 * cos(a + 0.11) + 0.13, 15.2),
                (0.83 * sin(a + 0.2) + 0.10, 0.7 * cos(a + 0.2), 16.9),
            ],
            [0.088, 0.065, 0.044],
            DRAPE,
            MID,
        )
    curved(
        g,
        p,
        [
            (-0.74, 0, 18.49),
            (-1.06, 0.15, 18.78),
            (-1.24, 0.39, 19.37),
            (-1.38, 0.66, 20.05),
            (-1.35, 0.84, 20.75),
        ],
        [0.39, 0.45, 0.28, 0.24, 0.20],
        COPPER,
        FAR,
        12,
    )
    swell(g, p, (-1.36, 0.90, 20.86), (0.26, 0.26, 0.36), COPPER, FAR)
    for i in range(4):
        y = 20.73 + i * 0.084
        curved(
            g,
            p,
            [(-1.54, 0.99, y), (-1.39, 1.15, y), (-1.22, 1.04, y)],
            0.055,
            DRAPE,
            CLOSE,
            6,
        )
    taper(
        g,
        -1.34,
        0.92,
        [(20.43, 0.13), (21.22, 0.15), (21.41, 0.34), (21.58, 0.40), (21.76, 0.29)],
        DRAPE,
        16,
    )
    flame(g, -1.34, 0.92, 21.70, 0.55)
    curved(
        g,
        p,
        [
            (0.77, 0.03, 18.49),
            (1.18, 0.24, 17.76),
            (1.28, 0.73, 17.28),
            (1.08, 1.20, 17.91),
        ],
        [0.33, 0.38, 0.31, 0.23],
        COPPER,
        FAR,
        10,
    )
    swell(g, p, (1.08, 1.17, 17.95), (0.27, 0.20, 0.27), COPPER, FAR)
    tablet = frame(-0.34, (1.02, 1.00, 18.28))
    block(g, tablet, -0.55, 0.55, -0.15, 0.15, -0.91, 0.91, DRAPE)
    # A small neck and a complete head persist outside the detail layer.
    swell(g, p, (-0.08, 0.12, 19.11), (0.34, 0.32, 0.54), COPPER, FAR)
    swell(g, p, (-0.09, 0.12, 19.75), (0.395, 0.394, 0.51), DRAPE, FAR)
    portrait(
        g,
        p,
        (-0.09, 0.17, 19.74),
        0.459,
        COPPER,
        DRAPE,
        turn=-0.08,
        reach=CLOSE,
        small=True,
    )
    taper(
        g,
        -0.09,
        0.12,
        [(19.98, 0.49), (20.12, 0.55), (20.26, 0.51), (20.31, 0.24)],
        DRAPE,
        20,
    )
    for i in range(7):
        a = (i - 3) * pi / 6
        start = (-0.09 + 0.40 * sin(a), 0.12 - 0.33 * cos(a), 20.03)
        tip = (-0.09 + 1.01 * sin(a), 0.12 - 0.61 * cos(a), 20.27 + 0.54 * cos(a))
        line(g, p, [start, tip], [0.143, 0.013], COPPER, FAR, 6, True)
    for i in range(-4, 5):
        a = i * pi / 10
        panel(
            g,
            frame(-a, (-0.09, 0.12, 0)),
            -0.061,
            0.061,
            0.55,
            20.038,
            20.168,
            GRILLE,
            CLOSE,
        )


# Centre and rotation of the fitted frame. A new overlay is applied last
# so the earlier districts and the survey-based roof series stay bit-identical.
MODELS = [
    (liberty, -756.70, 749.58, 0.746),
    (alma, 811.08, -810.61, 1.39),
    (clotilde, 2165.22, -180.49, 0.466),
    (chaillot, 666.98, -1190.4, -0.182),
    (minaret, 4736.10, 1660.70, -0.194),
    (branly, 819.21, -554.43, -0.197),
    (daru, 906.21, -2302.12, 0.117),
]


def trim(patch, source, name, x, z):
    """Match and remove the superseded primitives, never whole neighbouring parcels."""
    slots = {
        liberty: {12650},
        minaret: {15590, 15632},
        branly: {13024},
        daru: {16639, 16640},
    }.get(name, set())
    if not slots:
        return
    for i, _, _, packed, _, data in nearby(
        source, (x - 8, z - 8, x + 8, z + 8), include_relief=False
    ):
        if i not in slots:
            continue
        slots.remove(i)
        old = patch.building(i) if i in patch.structures else data
        p = old["p"]
        d = np.linalg.norm(p[:, :, [0, 2]] - [x, z], axis=2)
        top = p[:, :, 1].max(axis=1)
        if name is liberty:
            # An isolated ten-face residential block occupied the plinth.
            if len(old) != 10 or d.max() > 4 or abs(top.max() - 20.07) > 0.01:
                raise ValueError("Unexpected island footprint")
            new = old[:0]
        elif name is minaret:
            remove = (d.max(axis=1) < 5) & (abs(top - 40.69) < 0.02)
            if remove.sum() != 5:
                raise ValueError("Incomplete minaret half")
            new = old[~remove]
        elif name is branly:
            remove = (d.max(axis=1) < 7) & (top > 24.1)
            if remove.sum() != 103 or p[remove, :, 1].min() < 23.45:
                raise ValueError("Unexpected drum or adjoining building")
            new = old[~remove]
            # The square church previously inherited multi-storey residential
            # windows. Keep the two adjoining wings outside its footprint.
            local = Frame(x, z, -0.197).local(new["p"][:, :, [0, 2]])
            walls = (np.abs(local).max(axis=(1, 2)) < 11.82) & np.isin(
                new["id"][:, 0], [15, 16]
            )
            if not np.any(walls):
                raise ValueError("Missing church walls")
            new["id"][walls] = CREAM[0]
            new["rgb"][walls] = CREAM[1]
            new["tag"][walls] = 0
        else:
            # Keep the welded tent roof. Lower only its old zinc finial
            # inside the new gilded bulb without collapsing any triangle.
            choose = (d < 3) & (p[:, :, 1] > 56.0)
            if not choose.any():
                raise ValueError("Missing summit at rue Daru")
            new = old.copy()
            y = new["p"][:, :, 1]
            y[choose] = 56.0 + 0.10 * (y[choose] - 56.0)
            a, b, c = new["p"].astype(float).transpose(1, 0, 2)
            normals = np.cross(b - a, c - a)
            norm = np.linalg.norm(normals, axis=1)
            changed = choose.any(axis=1)
            if np.any(norm[changed] < 1.0e-7):
                raise ValueError("Collapsed section")
            sign = np.where((normals * old["n"][:, 0]).sum(axis=1) < 0, -1.0, 1.0)
            new["n"][changed] = np.rint(
                normals[changed] * (127 * sign[changed] / norm[changed])[:, None]
            )[:, None, :]
        if i in patch.structures:
            patch.rebuild_structure(i, new)
        else:
            patch.replace(i, len(data), packed, 1, 0, new)
    if slots:
        raise ValueError(f"Unmatched blocks {slots}")


def build(source, output):
    spec = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([\w-]+\.ikh)"', spec.split("districtFiles", 1)[1].split("};", 1)[0]
    )
    patch = Overlay(source, after=order[: order.index("toits.ikh") + 1])
    if patch.base != 52364:
        raise ValueError("Unexpected Paris tile generation")
    for model, x, z, rotation in MODELS:
        print(model.__name__)
        trim(patch, source, model, x, z)
        geometry = (Carvings if model is liberty else Industrial)(
            Frame(x, z, rotation).world
        )
        model(geometry)
        patch.add(geometry)
        if patch.empty:
            raise ValueError("Unfilled slot")
    plaster(patch, source)
    for front in (rose, consulat):
        print(front.__name__)
        geometry = Industrial(Frame(0, 0, 0).world)
        front(geometry)
        patch.add(geometry)
    patch.save(output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=ROOT)
    parser.add_argument("output", type=Path)
    opts = parser.parse_args()
    if opts.output.exists():
        parser.error("Choose a new destination")
    build(opts.source, opts.output)
