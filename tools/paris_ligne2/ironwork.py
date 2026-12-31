"""Line 2 paired cast-iron supports, structural spans, rails and cross-braces."""

from itertools import pairwise
from math import atan, cos, pi, sin

import numpy as np
from paris_beaubourg_frame import Frame
from paris_halles_mesh import CLOSE, FAR, LIME, MID, SHADE, STONE, WARM, Mesh
from paris_industrial import lathe
from paris_vincent93 import IRON, STEEL, ZINC

from paris_ligne2.axis import GAUGE, SIDE, STOPS, E, N, X, point, tangent

RUST = (32, (119, 86, 67))
BEARING = (32, (77, 92, 95))
TRACK = (32, (171, 164, 151))
BLACK = (0, (46, 43, 41))
DARK = (32, (59, 68, 71))
SOFFIT = (32, (93, 86, 78))
PATH = (36, (141, 138, 130))

# Outer faces of the two stations and surveyed limits of the existing bridges.
WEST, EAST = [
    (x - L * 0.5 / np.hypot(1, d), x + L * 0.5 / np.hypot(1, d))
    for x, y, z, d, L in STOPS
]
PILASTERS = (
    4379.5,
    4415.7,
    4541.3,
    4633.4,
    4725.5,
    4817.6,
    4891.3,
    5046.0,
    5349.0,
    5428.7,
    5487.3,
    5532.8,
)
PITCHES = (
    [X[0], 4310.0, 4339.0, 4367.6, *PILASTERS[:2], WEST[0]],
    [
        WEST[1],
        4541.3,
        4572.0,
        4602.7,
        4633.4,
        4664.1,
        4694.8,
        4725.5,
        4756.2,
        4786.9,
        4817.6,
        4842.2,
        4866.8,
        4891.3,
        N[0][0],
    ],
    [N[-1][0], 5046.0, 5074.0, 5102.0, 5130.0, EAST[0]],
    [EAST[1], 5264.7, 5292.8, 5320.9, 5349.0, E[0][0]],
    [E[-1][0], 5428.7, 5458.0, 5487.3, 5510.0, 5532.8, X[-1]],
)


def footing(g, x, z, y, h, stone=False):
    """Foot, tapered shaft, pronounced astragal and flared neck."""
    if stone:
        g.box(x - 1.11, z - 0.91, x + 1.11, z + 0.91, y - 0.42, h - 0.21, WARM)
        for t in np.arange(h - 1.05, y + 0.1, -0.504):
            g.box(x - 1.152, z - 0.96, x + 1.152, z + 0.96, t, t + 0.451, STONE, MID)
        for t, w, m in [
            (y + 0.34, 1.23, SHADE),
            (h - 0.92, 1.21, STONE),
            (h - 0.68, 1.28, LIME),
            (h - 0.43, 1.36, WARM),
        ]:
            g.box(x - w, z - w * 0.84, x + w, z + w * 0.84, t - 0.136, t + 0.086, m)
        return
    g.box(x - 0.781, z - 0.76, x + 0.781, z + 0.76, y - 0.41, y + 0.52, SHADE)
    g.box(x - 0.84, z - 0.82, x + 0.84, z + 0.82, y + 0.39, y + 0.638, STONE)
    g.post((x, z), 0.621, y + 0.61, y + 0.871, DARK, FAR, 12)
    lathe(
        g,
        x,
        z,
        [
            (y + 0.841, 0.546),
            (y + 1.06, 0.448),
            (h - 1.21, 0.391),
            (h - 0.89, 0.41),
            (h - 0.59, 0.58),
            (h - 0.43, 0.672),
        ],
        STEEL,
        FAR,
        n=12,
    )
    for t, r in [
        (y + 0.873, 0.588),
        (y + 1.091, 0.52),
        (h - 1.21, 0.469),
        (h - 1.01, 0.471),
        (h - 0.56, 0.671),
    ]:
        g.post((x, z), r, t - 0.039, t + 0.066, BEARING, MID, 12)
    for a in np.linspace(0, 2 * pi, 12, endpoint=False):
        g.beam(
            (x + 0.438 * cos(a), z + 0.438 * sin(a), y + 1.096),
            (x + 0.391 * cos(a), z + 0.391 * sin(a), h - 1.18),
            0.052,
            ZINC,
            CLOSE,
        )
    g.box(
        x - 0.773,
        z - 0.712,
        x + 0.773,
        z + 0.712,
        h - 0.48,
        h - 0.17,
        STEEL,
        FAR,
        bottom=True,
    )


def supports(x, H, stone):
    a, d, h = point(x)
    f = Frame(a, d, atan(tangent(x)))
    g = Mesh(f.world)
    for s in (-1, 1):
        z = s * 3.764
        y = H.height(*f.world((0, z)))
        assert y > 0
        footing(g, 0, z, y, h - 1.177, stone)
        for t in (-1, 1):
            g.beam((0, z, h - 1.91), (t * 1.35, z, h - 0.954), 0.193, DARK, MID)
    g.box(-0.61, -4.422, 0.61, 4.422, h - 1.51, h - 1.10, BEARING, bottom=True)
    return g


def crossing(a, b):
    g = Mesh(lambda p: p)
    # Closely spaced longitudinal stations at the breakpoints of the path.
    steps = max(3, round((b - a) / 2.69))
    shape = np.linspace(a, b, steps + 1)
    cuts = sorted({*shape, *X[(X > a + 0.005) & (X < b - 0.005)]})
    ramp = b <= 4367.6
    width = 3.62 if ramp else 4.12
    for i, j in pairwise(cuts):
        g.quad(
            point(i, -width, -0.161),
            point(i, width, -0.161),
            point(j, width, -0.161),
            point(j, -width, -0.161),
            SOFFIT,
        )
        g.quad(
            point(i, width, -1.06),
            point(i, -width, -1.06),
            point(j, -width, -1.06),
            point(j, width, -1.06),
            DARK,
        )
        for s in (-1, 1):
            z = s * width
            g.quad(
                point(i, z, -1.065),
                point(j, z, -1.065),
                point(j, z, -0.157),
                point(i, z, -0.157),
                BEARING,
            )
            for off in (-0.5, 0.5):
                d = s * SIDE + off * GAUGE
                g.beam(
                    point(i, d, -0.068), point(j, d, -0.068), 0.087, TRACK, FAR, 0.136
                )
                g.beam(
                    point(i, d, -0.129), point(j, d, -0.129), 0.161, RUST, MID, 0.052
                )
            g.beam(
                point(i, s * 0.936, -0.029),
                point(j, s * 0.936, -0.029),
                0.128,
                BEARING,
                MID,
                0.109,
            )
            g.beam(point(i, z, -0.04), point(j, z, -0.04), 0.334, STEEL, FAR, 0.221)
            g.beam(point(i, z, -1.03), point(j, z, -1.03), 0.412, STEEL, FAR, 0.203)
            g.beam(point(i, z, 0.978), point(j, z, 0.978), 0.247, STEEL, FAR, 0.168)
            for dy in (0.28, 0.631):
                g.beam(point(i, z, dy), point(j, z, dy), 0.052, BEARING, MID, 0.073)
            for dy in (0.404, 0.661):
                g.beam(
                    point(i, z + s * 0.082, -dy),
                    point(j, z + s * 0.082, -dy),
                    0.055,
                    IRON,
                    MID,
                )
            g.beam(
                point(i, z * 0.22, -1.072),
                point(j, z * 0.22, -1.072),
                0.232,
                STEEL,
                MID,
                0.121,
            )
            if ramp:
                g.quad(
                    point(i, z, -1.05),
                    point(j, z, -1.05),
                    point(j, z, -3.96),
                    point(i, z, -3.96),
                    SHADE,
                )
                g.beam(
                    point(i, z, -1.205), point(j, z, -1.205), 0.51, STONE, MID, 0.275
                )
    for i, j in pairwise(shape):
        for s in (-1, 1):
            z = s * width
            g.beam(point(i, z, -0.943), point(i, z, 0.935), 0.157, STEEL, FAR)
            g.beam(point(i, z, -0.912), point(j, z, 0.924), 0.184, STEEL, FAR, 0.209)
            g.beam(point(j, z, -0.89), point(i, z, 0.929), 0.086, ZINC, MID)
            for h in (0.101, -0.916, 0.914):
                d = s * (width + 0.132)
                g.beam(
                    point(i, d, h),
                    point(i, d + s * 0.026, h),
                    0.121,
                    BEARING,
                    CLOSE,
                    ends=True,
                )
            if not ramp:
                g.beam(
                    point(i, z * 0.88, -1.096),
                    point(j, -z * 0.88, -1.096),
                    0.086,
                    STEEL,
                    MID,
                    0.084,
                )
        g.beam(
            point(i, -width, -1.121), point(i, width, -1.121), 0.201, STEEL, MID, 0.151
        )
    for x in np.linspace(a, b, max(2, round((b - a) / 0.76)), endpoint=False):
        g.beam(
            point(x, -3.064, -0.151),
            point(x, 3.064, -0.151),
            0.201,
            BLACK,
            CLOSE,
            0.098,
        )
    return g


def spans(H):
    yield west_portal()
    yield bridge_finish(N)
    yield bridge_finish(E)
    for series in PITCHES:
        for i, j in pairwise(series):
            yield crossing(i, j)
        for x in series[1:-1]:
            if x > 4361:
                yield supports(x, H, x in PILASTERS)


def bridge_finish(deck):
    """The surveyed trusses already supply the running rails, but lack sleepers."""
    g = Mesh(lambda p: p)
    for (x, *_), (k, *_) in pairwise(deck):
        for s in (-1, 1):
            g.beam(
                point(x, s * 0.936, -0.029),
                point(k, s * 0.936, -0.029),
                0.128,
                BEARING,
                MID,
                0.109,
            )
    a, b = deck[0][0], deck[-1][0]
    for x in np.linspace(a, b, round((b - a) / 0.76), endpoint=False):
        g.beam(
            point(x, -3.064, -0.139),
            point(x, 3.064, -0.139),
            0.202,
            BLACK,
            CLOSE,
            0.098,
        )
    return g


def west_portal():
    """Short transition from the old open cutting to the raised railway."""
    g = Mesh(lambda p: p)
    for s in (-1, 1):
        for (a, y, w), (b, v, r) in pairwise(
            [
                (4263.664, 38.69, 3.76),
                (4265.07, 38.69, 3.68),
                (4275.0, 38.42, 3.68),
                (4290.0, 37.81, 3.68),
                (4305.0, 37.31, 3.68),
            ]
        ):
            i, j = point(a, s * w), point(b, s * r)
            for d, m in [(0.0, SHADE), (-0.178, STONE)]:
                g.quad(
                    (i[0], i[1] + d * s, y),
                    (j[0], j[1] + d * s, v),
                    (j[0], j[1] + d * s, 34.863),
                    (i[0], i[1] + d * s, 34.861),
                    m,
                )
            g.beam(
                (i[0], i[1], y - 0.131),
                (j[0], j[1], v - 0.131),
                0.422,
                STONE,
                FAR,
                0.33,
            )
            g.beam((i[0], i[1], y + 0.59), (j[0], j[1], v + 0.59), 0.078, IRON, FAR)
            for t in np.arange(0, 1, 1 / max(1, round((b - a) / 1.754))):
                x, z, _h = np.array(i) * (1 - t) + np.array(j) * t
                u = y * (1 - t) + v * t
                g.post((x, z), 0.038, u - 0.124, u + 0.59, IRON, MID, 6)
    return g
