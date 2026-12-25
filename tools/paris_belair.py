"""Saint-Pierre de Montmartre and the Bel Air house. Inputs in docs/v73/butte.md."""

from itertools import pairwise
from math import cos, pi, sin, sqrt

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_cafes import lamp, sash
from paris_halles import nearby
from paris_halles_mesh import (
    CLOSE,
    FAR,
    LIME,
    MID,
    SHADE,
    SLATE,
    STONE,
    TRIM,
    VITRAIL,
    WARM,
    ZINC,
)
from paris_montmartre import wall_panel
from paris_paroisses import course
from paris_plantes import LEAF, PETALS, TURF, Parterre
from paris_portails import arch
from paris_sommets import cross, taper
from paris_statues import block, frame, panel

PARISH = Frame(3826.94, -3288.28, 0.0881)
HOUSE = (3749.27, -3439.21, 0.1744)
BEL_AIR = Frame(*HOUSE)
ROOF = (10, (117, 80, 68), 128)
SAND = (21, (208, 192, 162))
OAK = (43, (57, 55, 45))
BRONZE = (43, (109, 105, 78))
CHALK = (0, (235, 228, 209))
MINT = (0, (136, 158, 155))
BARS = (0, (89, 114, 110))
HEDGE = (0, (73, 101, 48))


def parcel(patch, source):
    """Use the two *local* footprints, never a radius around the two markers.
    The wing of the museum to the south and the churchyard stay untouched.
    """
    plan = {
        14026: (PARISH, 113, 1),
        14057: (PARISH, 637, 1),
        15251: (BEL_AIR, 39, 1),
        # Two floating roof vents are in a different decoration layer.
        6891: (PARISH, 12, 2),
        6827: (BEL_AIR, 12, 2),
    }
    for i, layer, detail, size, _, mesh in nearby(
        source, (3733, -3448, 3885, -3271), include_relief=False
    ):
        if i not in plan:
            continue
        site, count, bucket = plan.pop(i)
        if i in patch.structures or layer != bucket or detail:
            raise ValueError(f"Different source for parcel {i}")
        x, z = site.local(mesh["p"][:, :, [0, 2]]).transpose(2, 0, 1)
        if site == PARISH:
            church = (x > -1) & (x < 55.2) & (z > -13.6) & (z < 11.0)
            sacristy = (x > 22.85) & (x < 33.65) & (z > -21.2) & (z < -9.0)
            selected = church | sacristy
        else:
            selected = (abs(x) < 10.75) & (abs(z) < 3.58)
        cut = selected.all(axis=1)
        if cut.sum() != count or np.any(selected.any(axis=1) != cut):
            raise ValueError(f"Ambiguous parcel {i} ({cut.sum()}/{count})")
        patch.replace(i, len(mesh), size, layer, detail, mesh[~cut])
    if plan:
        raise ValueError("Missing original Montmartre parcels")


def crest(g, left, right, center, half, base, tip, tile, stone):
    """A closed gable along the nave. The two sides have a single ridge."""
    for x in (left, right):
        g.tri(
            (x, center - half, base), (x, center, tip), (x, center + half, base), stone
        )
    for s in (-1, 1):
        a, b = (left, right) if s == 1 else (right, left)
        z = center + s * half
        g.quad(
            (a, z, base),
            (b, z, base),
            (b, center, tip),
            (a, center, tip),
            tile,
            FAR,
            ((0, 0), (right - left, 0), (right - left, 6.6), (0, 6.6)),
        )
        g.beam(
            (left - 0.09, z, base), (right + 0.09, z, base), 0.19, SHADE, MID, ends=True
        )
    g.beam(
        (left - 0.12, center, tip),
        (right + 0.12, center, tip),
        0.218,
        ZINC,
        MID,
        ends=True,
    )


def campanile(g):
    # The roof peak in the survey is offset well north of the nave.
    x, z = 42.14, -7.61
    g.box(x - 3.15, z - 3.15, x + 3.15, z + 3.15, 99.64, 125.40, SAND)
    for y, r, t in [
        (114.71, 3.33, 0.27),
        (117.25, 3.29, 0.17),
        (121.13, 3.36, 0.25),
        (124.96, 3.41, 0.18),
        (125.31, 3.57, 0.29),
    ]:
        g.box(x - r, z - r, x + r, z + r, y, y + t, LIME, FAR if y > 125 else MID)
    for i in range(4):
        f = frame(i * pi / 2, (x, z, 0))
        for side in (-1, 1):
            u = side * 2.85
            block(g, f, u - 0.26, u + 0.26, 3.06, 3.285, 114.81, 125.38, LIME, MID)
        for floor in (117.55, 121.52):
            for u in (-1.133, 1.133):
                arch(g, f, u, floor, floor + 1.975, 0.846, 3.20, 0.214)
                # Recessed dark sound louvres and a chamfered central pier.
                panel(g, f, u - 0.801, u + 0.801, 3.277, floor, floor + 1.98, OAK)
                for j in range(6):
                    a = floor + 0.17 + j * 0.305
                    panel(g, f, u - 0.757, u + 0.757, 3.311, a, a + 0.069, SHADE, CLOSE)
            block(
                g, f, -0.158, 0.158, 3.11, 3.438, floor - 0.05, floor + 2.106, LIME, MID
            )
            for y in (floor, floor + 1.898):
                block(g, f, -0.271, 0.271, 3.11, 3.495, y, y + 0.18, STONE, CLOSE)
        for u in np.linspace(-2.87, 2.87, 8):
            block(
                g, f, u - 0.105, u + 0.105, 3.12, 3.443, 125.107, 125.351, STONE, CLOSE
            )
    taper(
        g,
        x,
        z,
        [(125.55, 3.58 * sqrt(2)), (125.91, 2.93 * sqrt(2)), (130.18, 0.116)],
        SLATE,
        4,
        angle=pi / 4,
    )
    cross(g, x, z, 131.91, 1.86)


def chevet(g):
    x, z, r = 46.72, -0.34, 5.63
    # Nine chords. Three radial windows and four projecting buttresses
    # coincide with the tips visible on the east edge of the survey.
    angles = np.linspace(-pi / 2, pi / 2, 10)

    def ring(a, rad):
        return x + rad * cos(a), z + rad * sin(a)

    for i, (a, b) in enumerate(pairwise(angles)):
        p, q = ring(a, r), ring(b, r)
        g.wall(p, q, 99.68, 112.81, SAND)
        for h, rad, t in [
            (102.58, 5.74, 0.22),
            (112.37, 5.81, 0.16),
            (112.71, 5.91, 0.197),
        ]:
            p0, p1 = ring(a, rad), ring(b, rad)
            g.wall(p0, p1, h, h + t, LIME, MID)
            g.quad((*p0, h + t), (*p1, h + t), (*q, h + t), (*p, h + t), STONE, MID)
        g.tri(
            (*ring(a, 5.96), 112.873),
            (*ring(b, 5.96), 112.873),
            (x, z, 116.94),
            SLATE,
            FAR,
        )
        f = frame((a + b) * 0.5 - pi / 2, (x, z, 0))
        for u in (-0.68, 0, 0.68):
            block(
                g, f, u - 0.095, u + 0.095, 5.48, 5.799, 112.084, 112.399, STONE, CLOSE
            )
        if i in (1, 4, 7):
            arch(g, f, 0, 104.1, 110.32, 0.619, 5.60, 0.36)
            panel(g, f, -0.034, 0.034, 5.67, 104.18, 110.87, LIME, CLOSE)
            for j in range(6):
                h = 104.71 + j * 0.953
                panel(g, f, -0.59, 0.59, 5.695, h, h + 0.047, SHADE, CLOSE)
            block(g, f, -1.01, 1.01, 5.43, 5.91, 103.893, 104.135, LIME, MID)
    for a in (-1.11, -0.445, 0.445, 1.11):
        f = frame(a - pi / 2, (x, z, 0))
        for h, t, d, radius in [
            (99.76, 104.83, 7.77, 0.58),
            (104.83, 108.7, 7.172, 0.51),
            (108.7, 111.31, 6.44, 0.446),
        ]:
            block(g, f, -radius, radius, 5.22, d, h, t, STONE)
            block(
                g,
                f,
                -radius - 0.063,
                radius + 0.063,
                5.29,
                d + 0.075,
                t - 0.15,
                t + 0.04,
                LIME,
                MID,
            )
        for edge in (-1, 1):
            g.beam(
                f(edge * 0.457, 6.495, 111.29),
                f(edge * 0.457, 5.53, 112.15),
                0.13,
                LIME,
                CLOSE,
            )
        g.quad(
            f(-0.465, 6.465, 111.31),
            f(0.465, 6.465, 111.31),
            f(0.465, 5.484, 112.14),
            f(-0.465, 5.484, 112.14),
            WARM,
            MID,
        )
    # Half-cone meets the two straight roof valleys at x=46.72.
    for s in (-1, 1):
        edge = z + s * r
        g.wall((40.61, edge), (x, edge), 99.63, 112.81, SAND)
        g.quad(
            (40.61, edge + s * 0.33, 112.873),
            (*ring(s * pi / 2, 5.96), 112.873),
            (x, z, 116.94),
            (40.61, z, 116.94),
            SLATE,
        )
        g.wall((40.61, edge), (x, edge), 112.761, 113.164, SAND)
    # Low apsidiole on the southern flank.
    taper(g, 44.38, 7.31, [(99.95, 2.98), (109.21, 2.98), (109.44, 3.12)], STONE, 14)
    taper(g, 44.38, 7.31, [(109.4, 3.13), (112.27, 0.089)], SLATE, 14)
    for a in (-pi * 0.43, 0):
        arch(g, frame(a, (44.38, 7.31, 0)), 0, 103.81, 107.27, 0.49, 3.03, 0.22)


def west(g):
    f = frame(pi / 2, (0, 0, 0))
    block(g, f, -5.195, 5.195, -0.352, 0.415, 100.146, 115.76, SAND)
    g.tri(
        f(-5.195, 0.415, 115.76),
        f(5.195, 0.415, 115.76),
        f(0, 0.415, 120.13),
        SAND,
        FAR,
    )
    for s in (-1, 1):
        for u in (s * 4.54, s * 9.39):
            block(
                g,
                f,
                u - 0.319,
                u + 0.319,
                -0.32,
                0.68,
                100.04,
                115.82 if abs(u) < 5 else 110.012,
                LIME,
            )
        g.beam(
            f(0, 0.522, 120.18), f(5.39 * s, 0.522, 115.7), 0.337, LIME, FAR, ends=True
        )
        g.beam(f(0, 0.545, 119.55), f(4.65 * s, 0.545, 115.7), 0.205, STONE, MID)
        g.beam(
            f(s * 5.09, 0.252, 114.09),
            f(s * 9.921, 0.252, 109.88),
            0.48,
            LIME,
            FAR,
            ends=True,
        )
        g.tri(
            f(s * 5.12, 0.149, 109.3),
            f(s * 9.94, 0.149, 109.3),
            f(s * 5.12, 0.149, 114.13),
            SAND,
            FAR,
        )
        arch(g, f, s * 6.92, 106.98, 108.18, 0.54, 0.116, 0.22)
    block(g, f, -5.51, 5.51, 0.157, 0.803, 115.309, 115.71, LIME)
    for u, r, h, d in (
        (0, 1.874, 106.5, 0.552),
        (-6.92, 1.07, 105.15, 0.079),
        (6.92, 1.07, 105.15, 0.079),
    ):
        block(g, f, u - r - 0.31, u + r + 0.31, -0.27, d + 0.21, h, h + 0.28, LIME, MID)
        for s in (-1, 1):
            v = u + (r + 0.16) * s
            block(g, f, v - 0.143, v + 0.143, -0.283, d + 0.18, 101.69, h, LIME, MID)
        panel(g, f, u - r, u + r, d, 101.7, h, OAK)
        for j in range(4):
            for i in range(4):
                x = u - r + i * r * 0.5
                t = (h - 101.87) / 4
                y = 101.82 + j * t
                panel(
                    g,
                    f,
                    x + 0.066,
                    x + 0.5 * r - 0.066,
                    d + 0.038,
                    y,
                    y + t - 0.116,
                    BRONZE,
                    CLOSE,
                )
                panel(
                    g,
                    f,
                    x + 0.103,
                    x + 0.5 * r - 0.102,
                    d + 0.064,
                    y + 0.046,
                    y + t - 0.165,
                    OAK,
                    TRIM,
                )
    panel(g, f, -1.47, 1.47, 0.537, 109.07, 114.247, VITRAIL)
    for u in np.linspace(-1.42, 1.42, 7):
        panel(g, f, u - 0.041, u + 0.041, 0.63, 109.11, 114.226, LIME, CLOSE)
    for y in (108.96, 110.82, 112.63, 114.36):
        block(g, f, -1.68, 1.68, 0.37, 0.721, y - 0.082, y + 0.082, LIME, MID)
    cross(g, -0.321, 0, 121.978, 1.968)


def parish(g):
    g.box(0.042, -5.47, 40.86, 5.19, 99.54, 115.87, STONE)
    crest(g, 0.031, 40.86, -0.14, 5.33, 115.87, 120.17, ROOF, STONE)
    # Collaterals with distinct roof slopes and clerestory set back.
    for s in (-1, 1):
        outer = 10.05 * s
        inner = -0.14 + 5.33 * s
        a, b = sorted((inner - 0.09 * s, outer))
        g.box(0.051, a, 33.01, b, 99.59, 109.44, SAND)
        g.quad(
            (0.051, outer, 109.44),
            (33.01, outer, 109.44),
            (33.01, inner, 112.41),
            (0.051, inner, 112.41),
            ROOF,
        )
        for x in (0.051, 33.01):
            g.tri((x, outer, 109.44), (x, inner, 109.44), (x, inner, 112.41), STONE)
        g.beam((0.016, outer, 109.413), (33.18, outer, 109.413), 0.292, LIME, FAR)
        f = frame(0 if s == 1 else pi)
        for i in range(4):
            u = (4.53 + 7.86 * i) * s
            if i < 3 or s == 1:
                arch(g, f, u, 104.16, 107.498, 1.046, 10.132, 0.255)
            arch(g, f, u, 112.832, 114.679, 0.692, abs(inner) + 0.065, 0.205)
            center = (0.64 + 7.86 * i) * s
            block(
                g,
                f,
                center - 0.441,
                center + 0.441,
                9.94,
                10.835,
                99.728,
                108.23,
                STONE,
            )
            block(
                g,
                f,
                center - 0.477,
                center + 0.477,
                9.884,
                10.925,
                105.74,
                105.958,
                LIME,
                MID,
            )
            block(
                g,
                f,
                center - 0.477,
                center + 0.477,
                9.885,
                10.935,
                108.142,
                108.385,
                LIME,
                MID,
            )
    # Transept, sacristy and short projecting choir.
    g.box(32.891, -12.39, 39.455, 10.54, 99.5, 113.22, STONE)
    for x in (32.891, 39.455):
        g.quad(
            (x, -12.39, 113.22),
            (x, 10.54, 113.22),
            (36.173, 10.54, 115.993),
            (36.173, -12.39, 115.993),
            ROOF,
        )
    for z in (-12.39, 10.54):
        g.tri((32.891, z, 113.22), (39.455, z, 113.22), (36.173, z, 115.993), SAND)
        f = frame(0 if z > 0 else pi, (36.173, z, 0))
        for u in (-1.285, 1.285):
            arch(g, f, u, 104.49, 111.48, 0.832, 0.083, 0.32)
        block(g, f, -3.34, 3.34, -0.065, 0.29, 112.992, 113.371, LIME, MID)
    g.box(23.86, -20.71, 33.08, -9.98, 99.82, 106.833, STONE)
    crest(g, 23.86, 33.08, -15.345, 5.365, 106.833, 109.97, SLATE, STONE)
    g.box(39.3, 4.07, 44.55, 9.71, 99.8, 109.38, STONE, cap=SLATE)
    g.box(39.27, -10.50, 45.22, -5.58, 99.74, 111.39, STONE, cap=SLATE)
    west(g)
    campanile(g)
    chevet(g)


def dormer(g, f, u):
    y = 101.935
    block(g, f, u - 0.614, u + 0.614, 1.078, 3.314, y, y + 1.54, CHALK, FAR)
    panel(g, f, u - 0.403, u + 0.403, 3.368, y + 0.171, y + 1.327, VITRAIL)
    panel(g, f, u - 0.031, u + 0.031, 3.392, y + 0.17, y + 1.35, CHALK, CLOSE)
    panel(g, f, u - 0.441, u + 0.441, 3.407, y + 0.73, y + 0.77, CHALK, CLOSE)
    g.tri(
        f(u - 0.664, 3.32, y + 1.54),
        f(u + 0.664, 3.32, y + 1.54),
        f(u, 3.32, y + 2.036),
        CHALK,
    )
    for s in (-1, 1):
        g.quad(
            f(u + s * 0.731, 3.421, y + 1.486),
            f(u, 3.421, y + 2.037),
            f(u, 0.284, y + 2.037),
            f(u + s * 0.731, 0.284, y + 1.486),
            ZINC,
            FAR,
        )
        g.beam(
            f(u + s * 0.719, 3.377, y + 1.501),
            f(u, 3.377, y + 2.049),
            0.091,
            CHALK,
            MID,
        )


def home(g):
    # The frontage down the slope has an extra storey.
    courtyard(g)
    g.box(-10.34, -3.276, 10.34, 3.276, 87.32, 101.30, CHALK)
    a, b = (-7.722, 0, 103.993), (7.722, 0, 103.993)
    for s in (-1, 1):
        g.quad((-10.54, s * 3.48, 101.379), (10.54, s * 3.48, 101.379), b, a, SLATE)
        g.tri(
            (s * 10.54, -3.48, 101.379),
            (s * 10.54, 3.48, 101.379),
            a if s < 0 else b,
            SLATE,
        )
        g.box(
            -10.497,
            s * 3.206 - 0.201,
            10.497,
            s * 3.206 + 0.201,
            101.068,
            101.487,
            CHALK,
        )
        g.box(
            s * 10.28 - 0.18, -3.375, s * 10.28 + 0.18, 3.375, 101.069, 101.447, CHALK
        )
    g.beam(a, b, 0.148, ZINC, MID)
    for x, y in ((-6.02, 104.95), (-2.532, 105.216), (5.562, 104.965)):
        g.box(x - 0.357, -0.499, x + 0.357, 0.483, 103.376, y, CHALK)
        g.box(x - 0.436, -0.581, x + 0.436, 0.565, y - 0.158, y + 0.011, WARM, MID)
        for v in (-0.204, 0.204):
            g.post((x, v), 0.152, y - 0.02, y + 0.254, ROOF, CLOSE, 6)
    for s in (-1, 1):
        # Five bays. Open louvres and divided lights on both elevations.
        f0 = frame(0 if s == 1 else pi, (0, s * 3.276, 0))

        def f(u, h, d=0.0, face=f0):
            return face(u, d, h)

        for u in (-7.67, -3.913, 0.0, 3.913, 7.67):
            for story in range(0 if s == -1 else 1, 3):
                lo = 91.32 + 3.474 * story
                if u == 0 and story == (0 if s == -1 else 1):
                    wall_panel(g, f, -1.046, 1.046, lo - 0.982, lo + 2.44, BARS, 0.09)
                    for x in (-0.456, 0.456):
                        wall_panel(
                            g,
                            f,
                            x - 0.394,
                            x + 0.394,
                            lo - 0.83,
                            lo + 2.363,
                            MINT,
                            0.125,
                        )
                        wall_panel(
                            g,
                            f,
                            x - 0.328,
                            x + 0.328,
                            lo + 0.364,
                            lo + 2.205,
                            VITRAIL,
                            0.169,
                        )
                        for y in (0.987, 1.632):
                            wall_panel(
                                g,
                                f,
                                x - 0.337,
                                x + 0.337,
                                lo + y,
                                lo + y + 0.048,
                                CHALK,
                                0.189,
                                CLOSE,
                            )
                    course(g, f, -1.215, 1.215, lo + 2.46, 0.158, 0.268, CHALK, MID)
                    lamp(g, f, -1.362, lo + 1.92)
                else:
                    sash(
                        g,
                        f,
                        u,
                        lo,
                        lo + 2.18,
                        1.422,
                        shutter=(MINT, BARS),
                        flowers=story == 1 and u != 0,
                    )
        for h in (94.182, 97.72, 100.991):
            course(g, f, -10.323, 10.323, h, 0.081, 0.161, CHALK, MID)
        if s < 0:
            for u in (-6.23, -2.047, 2.047, 6.23):
                dormer(g, frame(pi), u)
        else:
            for u in (-6.41, 6.41):
                dormer(g, frame(), u)
            g.tri(
                (-3.266, 3.519, 101.06),
                (3.266, 3.519, 101.06),
                (0, 3.519, 103.59),
                CHALK,
            )
            for x in (-3.266, 3.266):
                g.beam((x, 3.56, 101.06), (0, 3.56, 103.59), 0.221, LIME, MID)
                g.quad(
                    (x, 3.51, 101.1),
                    (0, 3.51, 103.59),
                    (0, 0.414, 103.59),
                    (x, 3.287, 101.1),
                    ZINC,
                    FAR,
                )
        # Steps are fitted to the terrace on either side of the house.
        for j in range(6):
            z = s * (3.46 + 0.315 * j)
            y = (90.985 if s < 0 else 94.773) - j * (0.129 if s < 0 else 0.105)
            g.box(-1.383, z - 0.161, 1.383, z + 0.161, y - 0.653, y, STONE)
        for x in (-1, 1):
            lo, hi = sorted([x * 1.72, x * 8.784])
            z = 4.21 * s
            # A clipped bed with a separate coping, not a row of tree stems.
            h = 90.821 if s < 0 else 94.39
            g.box(lo, z - 0.432, hi, z + 0.432, h - 1.355, h, STONE)
            g.box(
                lo + 0.062,
                z - 0.414,
                hi - 0.062,
                z + 0.414,
                h - 0.016,
                h + 0.573,
                HEDGE,
            )


class Gardens(Parterre):
    """Two surveyed levels on either side of the house. The grade change
    remains inside the walls, with the original vineyard untouched outside.
    """

    ground_ids = (5, 20)

    def __init__(self):
        self.setup(
            {"frame": HOUSE, "controls": {}},
            [-9.74, -8.4, -5.15, -3.52, -0.928, 1.323, 3.53, 5.15, 8.4, 9.74],
            [
                -16.59,
                -13.68,
                -10.26,
                -7.10,
                -5.49,
                -3.22,
                -2.36,
                2.38,
                3.19,
                5.86,
                9.93,
                12.96,
                15.46,
                18.75,
                21.0,
                22.43,
            ],
        )

    def height(self, u, v):
        return float(
            np.interp(
                v,
                [-16.59, -13.0, -10.0, -7.0, -4.9, -2.36, 2.38, 4.7, 11.0, 17.0, 22.43],
                [
                    89.36,
                    89.71,
                    89.89,
                    90.13,
                    90.28,
                    90.29,
                    94.248,
                    94.308,
                    94.443,
                    94.685,
                    94.764,
                ],
            )
        )

    def floors(self, g):
        self.transition(g, TURF)
        # Intersections match the three beds and two doorways in the survey.
        for a, b in pairwise(self.xx):
            for l, r in pairwise(self.zz):
                path = (
                    (-0.93 <= a and b <= 1.33)
                    or (-7.11 <= l and r <= 5.86)
                    or (a < -0.93 and 9.91 < l < 12.97 and r <= 12.97)
                    or l >= 21.0
                )
                g.slab(
                    sh.box(a, l, b, r),
                    self.height,
                    (36, (193, 177, 142)) if path else TURF,
                )


def courtyard(g):
    h = Gardens().height
    dark = (0, (46, 79, 56))
    # Layered foliage at unequal intervals. Leave the walks through the centre open.
    for s in (-1, 1):
        for i, z in enumerate((-13.29, -9.41, 7.36, 15.68, 19.146)):
            x = s * (7.66 if i % 2 else 4.77)
            y = h(x, z)
            r = (0.89 if i % 2 else 0.633) * (1.07 if s == 1 else 1)
            g.post((x, z), 0.083, y - 0.065, y + 0.867, WARM, MID, 6)
            taper(
                g,
                x,
                z,
                [
                    (y + 0.443, r * 0.394),
                    (y + 0.66, r * 0.939),
                    (y + 1.178, r),
                    (y + 1.681, r * 0.775),
                    (y + 1.942, r * 0.345),
                ],
                dark if i % 2 else LEAF,
                8,
                MID,
            )
        # Low stone edging and flower pairs, individually tilted around the stems.
        for j, (z, t) in enumerate([(-15.27, -7.31), (6.16, 9.71), (13.36, 20.87)]):
            x = s * 1.795 + 0.21
            a, b = h(x, z), h(x, t)
            g.beam(
                (x - 0.32, z, a + 0.109),
                (x - 0.32, t, b + 0.109),
                0.134,
                LIME,
                MID,
                0.203,
                True,
            )
            g.beam((x, z, a + 0.271), (x, t, b + 0.271), 0.54, HEDGE, MID, 0.556, True)
            for k, v in enumerate(
                np.linspace(z + 0.213, t - 0.217, int((t - z) * 3.2))
            ):
                cx = x + sin(k * 4.86) * 0.139
                y = h(cx, v) + 0.549
                leaf = PETALS[(k // 3 + j) % len(PETALS)]
                for angle in (0.78, 2.25):
                    dx, dz = 0.091 * cos(angle), 0.091 * sin(angle)
                    g.tri(
                        (cx - dx, v - dz, y + 0.06),
                        (cx + dx, v + dz, y + 0.113),
                        (cx, v, y - 0.033),
                        leaf,
                        CLOSE,
                    )
    # A short painted iron arch over the cross path.
    for z in (9.82, 10.45):
        for x in (-1.28, 1.69):
            y = h(x, z)
            g.post((x, z), 0.061, y - 0.03, y + 1.958, dark, CLOSE, 5)
        prev = None
        for i in range(13):
            a = pi * i / 12
            x = 0.205 - 1.485 * cos(a)
            y = h(x, z) + 1.922 + 1.204 * sin(a)
            if prev is not None:
                g.beam(prev, (x, z, y), 0.094, dark, MID)
            prev = (x, z, y)
            if z < 10:
                g.beam(prev, (x, 10.46, y + 0.036), 0.084, dark, CLOSE)
                taper(
                    g,
                    x,
                    z + 0.363,
                    [(y - 0.024, 0.169), (y + 0.119, 0.294), (y + 0.342, 0.137)],
                    LEAF,
                    5,
                    CLOSE,
                )
