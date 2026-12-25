"""Place de la Nation, Triomphe de la République and barrière du Trône.

Metric coordinates and levels from the IGN east survey. The low reliefs,
poses and ironwork are original, hand-modelled interpretations of the photos.
"""

import argparse
from itertools import pairwise
from math import cos, hypot, pi, sin, tau
from pathlib import Path

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_faubourg import LAYERS, NATION, ROOT
from paris_halles import Overlay, nearby, retile
from paris_halles_mesh import (
    CLOSE,
    FAR,
    GLASS,
    IRON,
    LAWN,
    LIME,
    MID,
    SHADE,
    STONE,
    TRIM,
    WARM,
    WOOD,
    Mesh,
    circle,
)
from paris_industrial import disc, lathe, loft, pipe
from paris_mandela import TerrainCut
from paris_statues import block, bulb, frame, head, robed

COPPER = (44, (66, 75, 71))
GREEN = (44, (78, 99, 91))
OXIDE = (44, (108, 126, 111))
SHADOW = (43, (42, 55, 55))
ZINC = (10, (101, 109, 119), 2)
SAND = (36, (201, 188, 162))
PATH = (36, (184, 176, 163))
PAINT = (0, (223, 219, 204))
TAR = (0, (75, 76, 80))
KERB = (21, (163, 159, 148))
# The five gates are not equidistant. Angles in the horizontal X/Z plane.
GATES = (-2.67, -1.32, -0.48, 0.997, 2.40)
AXIS = 0.139


class Castings(Mesh):
    """Angle-weighted normals on the metal only. Keep the corner and silhouette
    edges of stones, wings and sword blades distinct. Never move a vertex."""

    def emit(self):
        for layer, detail, faces in super().emit():
            kind = faces["id"][:, 0]
            metal = kind == 44
            if not np.any(metal):
                yield layer, detail, faces
                continue
            bronze = metal & (faces["tag"][:, 0] != 221)
            faces["tag"][bronze] = 228
            xyz = faces["p"][metal].astype(float)
            unrolled = xyz.reshape(-1, 3)
            # Each incidence carries the corner angle, not its triangle area.
            # A different subdivision of a long crease cannot affect the result.
            u = np.roll(xyz, 1, 1) - xyz
            v = np.roll(xyz, -1, 1) - xyz
            angle = np.arctan2(
                np.linalg.norm(np.cross(u, v), axis=2), np.sum(u * v, axis=2)
            ).ravel()
            normals = faces["n"][metal].reshape(-1, 3).astype(float) / 127.0
            _, group, count = np.unique(
                unrolled, axis=0, return_inverse=True, return_counts=True
            )
            group = group.ravel()
            order = np.argsort(group, kind="stable")
            starts = np.cumsum(count) - count
            combined = normals.copy()
            for degree in np.unique(count):
                if degree < 2:
                    continue
                chosen = order[starts[count == degree, None] + np.arange(degree)]
                n = normals[chosen]
                w = angle[chosen][:, None, :] * ((n @ n.swapaxes(1, 2)) > 0.381)
                smoothed = w @ n
                combined[chosen] = smoothed / np.linalg.norm(
                    smoothed, axis=2, keepdims=True
                )
            faces["n"][metal] = np.rint(combined.reshape(-1, 3, 3) * 127)
            yield layer, detail, faces


def weld(patch, site, added=False, extra=()):
    """Reuse the actual most recent triangles, including at the edge of a previous district."""
    tiles = []
    areas = (site, *extra)
    opening = sh.union_all([a.cutout for a in areas])
    if len(sh.get_parts(opening)) != len(areas):
        raise ValueError("Overlapping square and stair cuts")
    if added:
        candidates = (
            (i, 0, 0, size, b, None)
            for i, (_, _, _, size, b) in patch.ground.items()
            if sh.intersects(opening, sh.box(b[0], b[2], b[3], b[5]))
        )
    else:
        candidates = nearby(ROOT, opening.bounds)
    for i, layer, _, size, box, q in candidates:
        if layer:
            continue
        size, box, q = patch.terrain(i, size, box, q)
        kept = q
        for a in areas:
            part = a.cut(kept)
            if part is not None:
                kept = part
        if kept is not q:
            tiles.append((i, len(q), size, box, kept))
    floors = []
    for a in areas:
        g = Mesh(a.world)
        a.floors(g)
        floors.append(g)
    retile(floors[0], tiles, patch, *floors[1:])


def ring(radius, n=160):
    return sh.Polygon(circle((0, 0), radius, n))


def radial(t, r, shift=0.0):
    return r * cos(t) - shift * sin(t), r * sin(t) + shift * cos(t)


def height(x, z):
    r = hypot(x, z)
    y = np.interp(
        r,
        [0, 7.7, 9.5, 14, 30, 47, 51, 55, 59, 61, 69, 74, 80],
        [
            24.77,
            24.74,
            24.565,
            24.48,
            24.30,
            23.97,
            24.0,
            24.09,
            24.33,
            24.03,
            23.86,
            23.82,
            23.81,
        ],
    )
    return float(y) + 0.00555 * x * min(1.0, r / 46.0) + 0.0007 * z


def stripes(g, pose, width, length, y, mark=PAINT):
    for u in np.arange(0.38, length, 1.06):
        xy = [
            pose(i, j)
            for i, j in [
                (-width, u - 0.22),
                (-width, u + 0.22),
                (width, u + 0.22),
                (width, u - 0.22),
            ]
        ]
        g.quad(*[(*p, y(*p) + 0.025) for p in xy], mark, MID)


class Nation(TerrainCut):
    def __init__(self):
        placement = Frame(*NATION, 0)
        self.world, self.local = placement.world, placement.local
        self.rim = {}
        self.inside = ring(72.82)
        self.cutout = sh.transform(ring(73.77), self.world)

    height = staticmethod(height)

    def floors(self, g):
        self.transition(g, (5, (134, 132, 121)))
        # Walks surveyed on the ortho. The deliberately asymmetric central
        # pentagon and the diagonal paths are recognisable from above.
        lines = [
            [(-45, -23), (-27, -18), (1, -12.7), (17.7, -13.1)],
            [(-39, 31.5), (-28, 12.6), (-15, -12), (-3.8, -31), (11.4, -48)],
            [(-34, 33.6), (-9.8, 21.4), (19.9, 6), (30, -0.3), (42.3, -17.9)],
            [(14.4, -26.4), (19.9, 6), (26.4, 33.7), (26.6, 43.1)],
            [(-22, 2.6), (-1.6, 18), (18.7, 37), (26.6, 42)],
        ]
        walk = sh.union_all([sh.LineString(q).buffer(1.09, quad_segs=5) for q in lines])
        walk = sh.union_all(
            [
                walk,
                sh.Polygon(
                    [(-22, 3), (-15, -12), (1, -12.7), (15.8, -13), (20, 6), (-1.6, 18)]
                ).buffer(0.64),
            ]
        )
        walk = walk.difference(ring(8.83))
        crossings = sh.union_all(
            [
                sh.Polygon(
                    [
                        radial(t, r, u)
                        for r, u in [(54, -4.9), (61, -4.9), (61, 4.9), (54, 4.9)]
                    ]
                )
                for t in GATES
            ]
        )
        last = ring(7.43, 80)
        g.slab(last, height, LAWN)
        # Separate annuli retain the slight camber of the path, planted berm
        # and carriageway. All paving replaces the original ground faces.
        for r, mat in [
            (8.83, LAWN),
            (11.85, SAND),
            (28, LAWN),
            (46.65, LAWN),
            (46.94, KERB),
            (54.8, SAND),
            (56.1, PATH),
            (58.86, LAWN),
            (60.11, LAWN),
            (60.52, KERB),
            (61.62, TAR),
            (66.6, TAR),
            (69.96, TAR),
            (72.33, TAR),
            (72.82, KERB),
        ]:
            nxt = ring(r)
            part = nxt.difference(last)
            if 9 < r < 46.9:
                g.slab(part.intersection(walk), height, SAND)
                g.slab(part.difference(walk), height, mat)
            elif 56.11 < r < 60.6:
                g.slab(part.intersection(crossings), height, PATH)
                g.slab(part.difference(crossings), height, mat)
            else:
                g.slab(part, height, mat)
            last = nxt

    def furniture(self, g):
        for t in GATES:
            stripes(g, lambda i, j, t=t: radial(t, 60.57 + j, i), 3.75, 11.47, height)
            for s in (-1, 1):
                x, z = radial(t, 59.68, s * 4.22)
                signal(g, x, z, height(x, z), t + s * 0.89)
                for k in (0, 1, 2):
                    a, b = radial(t, 55.25, s * (1.15 + 1.6 * k))
                    y = height(a, b)
                    g.post((a, b), 0.073, y - 0.15, y + 0.82, IRON, CLOSE)
                    g.post((a, b), 0.077, y + 0.82, y + 0.93, PAINT, CLOSE)
        for t in np.arange(60) * tau / 60:
            if min(abs((t - k + pi) % tau - pi) for k in GATES) < 0.108:
                continue
            for r in (64.52, 68.18):
                p, q = radial(t, r, -1.47), radial(t, r, 1.47)
                g.beam(
                    (*p, height(*p) + 0.027),
                    (*q, height(*q) + 0.027),
                    0.132,
                    PAINT,
                    MID,
                    0.006,
                )
        for k in range(32):
            t = k * tau / 32
            if min(abs((t - d + pi) % tau - pi) for d in GATES) < 0.135:
                continue
            x, z = radial(t, 53.79)
            seat(g, x, z, height(x, z), t + pi / 2)
            if k % 2 == 0:
                x, z = radial(t, 55.3, 2.0)
                globe(g, x, z, height(x, z))
        for t in (0.85, 1.38, 1.94, 2.52, 2.98, 3.54, 4.01, 4.82, 5.55, 5.98):
            x, z = radial(t, 12.88)
            seat(g, x, z, height(x, z), t + pi / 2)
        for t in np.arange(24) * tau / 24 + 0.063:
            if min(abs((t - d + pi) % tau - pi) for d in GATES) < 0.1:
                continue
            x, z = radial(t, 59.12)
            y = height(x, z)
            lathe(
                g,
                x,
                z,
                [
                    (y - 0.5, 0.185),
                    (y + 1.27, 0.175),
                    (y + 1.34, 0.101),
                    (y + 8.28, 0.071),
                ],
                IRON,
                MID,
                8,
            )
            a, b = radial(t, 61.64)
            g.beam((x, z, y + 8.22), (a, b, y + 8.63), 0.102, IRON, MID)
            bulb(g, frame(), (a, b, y + 8.50), (0.37, 0.26, 0.119), IRON, MID, 7, 3)
            disc(
                g, (a, b, y + 8.403), (0, 0, -1), 0.185, (17, (231, 215, 178)), MID, 10
            )


def signal(g, x, z, y, angle):
    p = frame(angle, (x, z, y))
    g.post((x, z), 0.079, y - 0.18, y + 3.46, IRON, MID)
    block(g, p, -0.18, 0.18, -0.147, 0.147, 2.33, 3.36, SHADOW, MID)
    for j, c in enumerate([(55, 86, 72), (111, 75, 43), (238, 74, 45)]):
        disc(
            g,
            p(0, 0.153, 2.53 + j * 0.328),
            (-sin(angle), cos(angle), 0),
            0.111,
            (0, c),
            CLOSE,
            9,
        )
        block(
            g,
            p,
            -0.132,
            0.132,
            0.147,
            0.268,
            2.66 + j * 0.328,
            2.683 + j * 0.328,
            IRON,
            CLOSE,
        )


def seat(g, x, z, y, angle):
    p = frame(angle, (x, z, y))
    for k in (-0.79, 0.79):
        block(g, p, k - 0.045, k + 0.045, -0.145, 0.16, -0.18, 0.43, IRON, CLOSE)
        g.beam(p(k, -0.156, 0.3), p(k, -0.326, 0.899), 0.048, IRON, CLOSE)
    for j in range(3):
        block(
            g,
            p,
            -1.031,
            1.031,
            -0.23 + 0.164 * j,
            -0.08 + 0.164 * j,
            0.417,
            0.481,
            WOOD,
            MID,
        )
    for j in range(2):
        block(
            g,
            p,
            -1.031,
            1.031,
            -0.252 - 0.037 * j,
            -0.198 - 0.037 * j,
            0.569 + 0.16 * j,
            0.705 + 0.16 * j,
            WOOD,
            MID,
        )


def globe(g, x, z, y):
    lathe(
        g,
        x,
        z,
        [
            (y - 0.18, 0.112),
            (y + 0.4, 0.118),
            (y + 0.57, 0.074),
            (y + 3.57, 0.052),
            (y + 3.71, 0.19),
        ],
        IRON,
        MID,
        9,
        True,
    )
    bulb(
        g,
        frame(),
        (x, z, y + 3.91),
        (0.213, 0.213, 0.249),
        (17, (216, 210, 188)),
        MID,
        9,
        5,
    )


def crest(g, p, x, z, y, w, h, body, edge, reach=CLOSE):
    """Single acanthus palmette, raised middle vein and split outer leaves."""
    for s in (-1, 1):
        a, b, c = (
            p(x, z, y),
            p(x + s * w * 0.7, z + 0.079, y + h * 0.54),
            p(x + s * w * 0.33, z + 0.081, y + h),
        )
        d, e = p(x, z + 0.14, y + h * 0.42), p(x, z + 0.095, y + h * 0.84)
        g.tri(a, b, d, body, reach)
        g.quad(d, b, c, e, edge, reach)
        g.tri(a, p(x + s * w, z + 0.04, y + h * 0.37), b, body, reach)
    g.beam(p(x, z + 0.03, y), p(x, z + 0.149, y + h * 0.76), 0.027, edge, reach)


def figure(g, p, upper, arms, feet, cloth, skin, lod=MID, folds=False, width=1.0):
    """A turning life-size pose. Shoulder, elbow and wrist are independent."""

    def limb(points, r, mat, reach=lod):
        pipe(g, [p(*v) for v in points], np.asarray(r) * width, mat, reach, 9, True)

    x, z, y = upper
    # Draw profiles up from the hips, rotating the shoulder line against them.
    rings = []
    for h, u, v, a, b, turn in (
        (-0.36, 0.14, 0.12, 0.43, 0.315, 0.12),
        (-0.17, 0.23, 0.17, 0.48, 0.326, -0.13),
        (0.08, 0.31, 0.23, 0.401, 0.297, -0.21),
        (0.39, 0.55, 0.49, 0.515, 0.328, -0.13),
        (0.68, 0.83, 0.76, 0.635, 0.413, 0.18),
        (0.913, 1, 1, 0.661, 0.341, 0.23),
        (1.061, 1, 1, 0.308, 0.21, 0.21),
    ):
        rings.append(
            [
                p(
                    x * u + a * width * cos(t),
                    z * v + b * width * sin(t) + turn * cos(t),
                    y + h + 0.063 * u * cos(t),
                )
                for t in np.arange(16) * tau / 16
            ]
        )
    loft(g, rings, skin, lod, cap=True)
    limb([(x, z, y + 0.921), (x - 0.041, z + 0.117, y + 1.27)], [0.211, 0.159], skin)
    head(g, p, x - 0.055, z + 0.183, y + 1.45, 0.242 * width, skin, cloth, lod)
    for i in range(-6, 7):
        a = i * 0.302 + pi
        curl = 0.05 * cos(i * 1.748)
        # Loose curls, visible on both sides of the Liberty and the allegories.
        limb(
            [
                (x - 0.055 + 0.161 * sin(a), z + 0.143 + 0.153 * cos(a), y + 1.712),
                (x - 0.047 + 0.234 * sin(a), z + 0.146 + 0.226 * cos(a), y + 1.621),
                (
                    x - 0.103 + 0.261 * sin(a),
                    z + 0.126 + 0.241 * cos(a),
                    y + 1.497 + curl,
                ),
                (x - 0.055 + 0.271 * sin(a), z + 0.065 + 0.232 * cos(a), y + 1.362),
                (
                    x - 0.093 + 0.317 * sin(a),
                    z + 0.072 + 0.28 * cos(a),
                    y + 1.334 + curl,
                ),
            ],
            [0.027, 0.05, 0.058, 0.052, 0.006],
            cloth,
            CLOSE,
        )
    for s, arm, foot in zip((-1, 1), arms, feet):
        start = (x + s * 0.52 * width, z + 0.17 * s, y + 0.873 + 0.055 * s)
        a, b = arm
        limb(
            [
                start,
                tuple(0.68 * np.array(start) + 0.32 * np.array(a)),
                a,
                tuple(0.64 * np.array(a) + 0.36 * np.array(b)),
                b,
            ],
            [0.233, 0.223, 0.142, 0.159, 0.098],
            skin,
        )
        bulb(g, p, b, (0.125, 0.144, 0.139), skin, lod, 7, 5)
        for k in range(4):
            q = np.add(b, [0.021 * (k - 2), 0.061 * k - 0.08, -0.06])
            limb(
                [q, q + [0.05, 0.01, -0.087], q + [0.013, 0.019, -0.129]],
                0.025,
                skin,
                TRIM,
            )
        hip = (s * 0.279, -s * 0.051, y - 0.214)
        knee = (
            s * 0.253 + foot[0] * 0.37,
            0.32 + 0.43 * foot[1],
            0.455 * y + 0.5 * foot[2],
        )
        limb(
            [hip, knee, tuple(0.67 * np.array(knee) + 0.33 * np.array(foot)), foot],
            [0.25, 0.171, 0.189, 0.107],
            skin,
        )
        bulb(
            g,
            p,
            (foot[0], foot[1] + 0.118, foot[2] - 0.069),
            (0.151, 0.321, 0.129),
            skin,
            lod,
            8,
            4,
        )
    if folds:
        # A long skirt swept backwards, pleated and open over one ankle.
        skirt = []
        for h, a, b, u, v in [
            (0.15, 0.55, 0.47, 0.03, -0.39),
            (0.28, 0.616, 0.522, 0.08, -0.31),
            (0.51, 0.481, 0.434, 0.102, -0.16),
            (0.72, 0.514, 0.369, 0.073, -0.044),
            (0.91, 0.527, 0.378, 0.015, 0),
            (1.04, 0.459, 0.339, x * 0.32, z * 0.23),
        ]:
            row = []
            for t in np.arange(28) * tau / 28:
                r = 1 + 0.088 * sin(12 * t - 3.1 * h)
                row.append(
                    p(
                        u + a * cos(t) * r,
                        v + b * sin(t) * r,
                        h * y
                        + 0.118 * cos(t * 3)
                        + max(0, 0.51 - h) * max(0, sin(t + 0.12)) ** 3,
                    )
                )
            skirt.append(row)
        loft(g, skirt, cloth, lod, cap=True)
        for j in range(5):
            k = 0.072 * j
            limb(
                [
                    (x + 0.507, z + 0.011, y + 0.943 + k * 0.47),
                    (x + 0.306, z + 0.391, y + 0.846 - k * 0.46),
                    (x * 0.47, z * 0.5 + 0.366, y + 0.53 - k),
                    (x * 0.12 - 0.372, z * 0.2 + 0.18, y + 0.231 - k),
                ],
                [0.059, 0.071, 0.061, 0.041],
                cloth,
                CLOSE,
            )
        # The fabric billows away from the back and returns to the ankle.
        folds = []
        for j in range(20):
            t = j / 19
            w = 0.056 + 0.345 * sin(t * pi)
            folds.append(
                [
                    p(
                        0.19 - 0.22 * t + w * k,
                        -0.301
                        - 0.357 * t
                        - 0.271 * sin(2.24 * t)
                        + 0.07 * sin(8 * k + 11 * t),
                        (1.01 - 0.854 * t) * y
                        + 0.122 * cos(9 * k + 3 * t)
                        + 0.16 * k * t,
                    )
                    for k in np.linspace(-1.0, 1.0, 16)
                ]
            )
        loft(g, folds, cloth, MID, closed=False)
        for j in range(8):
            t = 0.022 + j * pi / 7
            limb(
                [
                    (a * cos(t) + u, b * sin(t) + v, h * y)
                    for h, a, b, u, v in [
                        (0.21, 0.596, 0.514, 0.061, -0.344),
                        (0.5, 0.501, 0.458, 0.101, -0.162),
                        (0.71, 0.51, 0.388, 0.072, -0.046),
                        (0.978, 0.482, 0.389, 0.044, 0),
                    ]
                ],
                [0.046, 0.031, 0.023, 0.042],
                cloth,
                CLOSE,
            )


def lion(g, p, side):
    """Two walking lions. Stagger the legs, paws and manes in opposite phases."""

    def form(c, r, m=COPPER, n=10, lod=MID):
        bulb(g, p, c, r, m, lod, n, 6 if lod == MID else 4)

    def strand(points, r, m=COPPER, lod=MID):
        pipe(g, [p(*a) for a in points], r, m, lod, 7, True)

    form((0, -0.021, 1.323), (0.654, 1.642, 0.687))
    form((0, 0.99, 1.55), (0.78, 0.771, 0.815), SHADOW)
    form((0, -1.03, 1.281), (0.641, 0.742, 0.715), GREEN)
    for s in (-1, 1):
        for f in (-1, 1):
            z = f * (1.105 + 0.116 * s) - 0.325 * s * side
            low = 0.218 + (0.198 if s == side and f == 1 else 0)
            form((s * 0.399, f * 0.965, 1.08), (0.364, 0.513, 0.612))
            strand(
                [
                    (s * 0.413, f * 0.953, 1.28),
                    (s * 0.47, z - f * 0.32, 0.799),
                    (s * 0.473, z - 0.166, low + 0.204),
                    (s * 0.489, z, low),
                ],
                [0.308, 0.227, 0.162, 0.169],
            )
            form((s * 0.489, z + 0.141, low - 0.078), (0.23, 0.341, 0.164), GREEN, 8)
            for i in (-1, 0, 1):
                form(
                    (s * 0.489 + 0.106 * i, z + 0.365, low - 0.111),
                    (0.078, 0.127, 0.089),
                    OXIDE,
                    6,
                    CLOSE,
                )

    # The pair are not twins. The right-hand animal is looking up, the
    # other bows its head and turns its muzzle away from the pole.
    def face(x, z, y):
        a, b = 0.213 * side - 0.061, -0.14 * side
        z, y = z * cos(a) - y * sin(a), z * sin(a) + y * cos(a)
        return p(
            x * cos(b) - z * sin(b),
            1.416 + x * sin(b) + z * cos(b),
            1.988 + 0.125 * side + y,
        )

    # Continuous jaw line, jowls, eye sockets, temples, forehead and crown.
    profiles = [
        (-0.461, 0.171, 0.16, 0.489),
        (-0.39, 0.269, 0.259, 0.441),
        (-0.283, 0.318, 0.347, 0.403),
        (-0.145, 0.393, 0.383, 0.333),
        (-0.052, 0.413, 0.382, 0.218),
        (0.097, 0.458, 0.444, 0.087),
        (0.165, 0.456, 0.407, 0.049),
        (0.257, 0.453, 0.418, 0.061),
        (0.387, 0.409, 0.386, 0.017),
        (0.501, 0.292, 0.343, -0.06),
        (0.546, 0.143, 0.198, -0.059),
    ]
    loft(
        g,
        [
            [
                face(a * cos(t), m + b * sin(t), h + 0.032 * cos(2 * t))
                for t in np.arange(20) * tau / 20
            ]
            for h, a, b, m in profiles
        ],
        COPPER,
        MID,
        cap=True,
    )

    def line(points, r, m=GREEN, lod=CLOSE, n=7):
        pipe(g, [face(*q) for q in points], r, m, lod, n, True)

    # Nose bridge. Its triangular tip and split lip are deliberately darker.
    loft(
        g,
        [
            [face(a * cos(t), z + b * sin(t), h) for t in np.arange(12) * tau / 12]
            for z, h, a, b in [
                (0.769, -0.155, 0.076, 0.098),
                (0.744, -0.049, 0.169, 0.145),
                (0.647, 0.067, 0.154, 0.168),
                (0.439, 0.237, 0.117, 0.125),
                (0.374, 0.309, 0.085, 0.136),
            ]
        ],
        COPPER,
        MID,
        cap=True,
    )
    for s in (-1, 1):
        bulb(
            g,
            face,
            (s * 0.409, -0.101, 0.383),
            (0.139, 0.086, 0.165),
            GREEN,
            MID,
            10,
            5,
        )
        bulb(
            g,
            face,
            (s * 0.426, -0.037, 0.388),
            (0.099, 0.041, 0.088),
            SHADOW,
            CLOSE,
            9,
            4,
        )
        line(
            [
                (0, 0.847, -0.132),
                (s * 0.108, 0.847, -0.063),
                (s * 0.155, 0.788, -0.041),
            ],
            [0.027, 0.05, 0.024],
            SHADOW,
            MID,
        )
        bulb(
            g,
            face,
            (s * 0.147, 0.661, -0.187),
            (0.172, 0.171, 0.124),
            GREEN,
            MID,
            12,
            6,
        )
        line(
            [
                (0, 0.788, -0.25),
                (s * 0.074, 0.794, -0.296),
                (s * 0.201, 0.744, -0.309),
                (s * 0.276, 0.631, -0.287),
                (s * 0.317, 0.445, -0.236),
            ],
            [0.016, 0.031, 0.023, 0.024, 0.016],
            SHADOW,
        )
        # Recessed eyes with separate brow and lower lid.
        bulb(
            g,
            face,
            (s * 0.203, 0.445, 0.152),
            (0.114, 0.038, 0.049),
            SHADOW,
            MID,
            10,
            4,
        )
        bulb(
            g,
            face,
            (s * 0.183, 0.479, 0.143),
            (0.039, 0.032, 0.031),
            OXIDE,
            CLOSE,
            8,
            4,
        )
        line(
            [
                (s * 0.037, 0.497, 0.217),
                (s * 0.133, 0.485, 0.248),
                (s * 0.244, 0.437, 0.283),
                (s * 0.37, 0.32, 0.256),
            ],
            [0.054, 0.069, 0.061, 0.041],
            GREEN,
            MID,
        )
        line(
            [
                (s * 0.115, 0.487, 0.126),
                (s * 0.177, 0.477, 0.094),
                (s * 0.248, 0.432, 0.084),
                (s * 0.347, 0.331, 0.117),
            ],
            [0.016, 0.026, 0.033, 0.011],
            COPPER,
        )
        # Tapered layered tufts curving from the temples to the chest.
        for j in range(18):
            t = (j + 0.37) * pi / 18
            u, v = sin(t), cos(t)
            q = 0.049 * sin(j * 2.7 + side * 0.8)
            h = 0.558 * v
            x = s * (0.038 + 0.436 * u)
            points = [
                (x * 0.84, 0.144, h - 0.081),
                (x * 1.196, 0.141 + q, h * 1.136 + 0.041),
                (x * 1.479, 0.003 + 2 * q, h * 1.263 - 0.092),
                (x * 1.573, -0.031 - q, h * 1.27 - 0.267),
                (x * 1.504 + 0.047 * s, 0.084 + 2 * q, h * 1.294 - 0.417 + q),
            ]
            line(
                points,
                [0.074, 0.136, 0.111, 0.066, 0.005],
                (GREEN, COPPER, COPPER)[j % 3],
                MID,
            )
            for k in (-1, 1):
                line(
                    [
                        (xx + s * k * 0.04, zz + 0.081 * scale, yy + 0.04 * k * v)
                        for (xx, zz, yy), scale in zip(
                            points, (0.47, 1.49, 1.39, 0.79, 0.07)
                        )
                    ],
                    [0.021, 0.038, 0.023, 0.014, 0.002],
                    GREEN if k == 1 else COPPER,
                    TRIM,
                    5,
                )
        for j in range(6):
            h = 0.237 - 0.091 * j
            line(
                [
                    (s * 0.293, 0.326, h),
                    (s * 0.374, 0.38, h - 0.084),
                    (s * (0.475 + 0.026 * sin(j)), 0.329, h - 0.247),
                    (s * 0.432, 0.408, h - 0.379 + 0.013 * j),
                ],
                [0.061, 0.086, 0.057, 0.003],
                GREEN,
            )
        for k in range(3):
            line(
                [
                    (s * 0.031, 0.438, 0.28),
                    (s * (0.062 + k * 0.058), 0.384, 0.409),
                    (s * (0.185 + 0.049 * k), 0.269, 0.468),
                    (s * 0.322, 0.244, 0.403),
                ],
                [0.009, 0.036, 0.027, 0.006],
                GREEN,
                CLOSE,
                6,
            )
    for j in range(-4, 5):
        h = 0.016 * cos(j * 2.0)
        line(
            [
                (0.036 * j, 0.548, -0.367),
                (0.048 * j, 0.588 + h, -0.467),
                (0.064 * j, 0.471, -0.597 + h),
                (0.051 * j + 0.032, 0.497, -0.691 + h),
            ],
            [0.04, 0.061, 0.047, 0.003],
            COPPER,
            CLOSE,
        )

    strand(
        [
            (0, -1.36, 1.487),
            (0.46 * side, -1.86, 1.176),
            (0.688 * side, -2.116, 0.71),
            (0.76 * side, -2.643, 0.52),
            (0.685 * side, -2.895, 0.856),
        ],
        [0.101, 0.085, 0.064, 0.045, 0.089],
        COPPER,
        CLOSE,
    )


def triumph(g):
    # The long axis of the oval points down the rue du Faubourg Saint-Antoine.
    angle = pi / 2 + AXIS
    p = frame(angle)
    foot = 25.96
    for profiles, c in [
        ([(24.4, 1), (24.825, 1), (24.919, 0.972), (25.03, 0.96)], WARM),
        ([(25.03, 0.958), (25.15, 0.948), (25.68, 0.939), (25.702, 0.961)], STONE),
        ([(25.702, 0.961), (25.826, 0.969), (foot, 0.932)], LIME),
        ([(foot, 0.924), (foot + 0.078, 0.898)], SHADOW),
    ]:
        loft(
            g,
            [
                [
                    p(4.79 * r * cos(t), 6.42 * r * sin(t), a)
                    for t in np.arange(80) * tau / 80
                ]
                for a, r in profiles
            ],
            c,
            FAR,
            cap=c in (LIME, SHADOW),
        )
    # Chariot, pierced wheels and ornate hubcaps.
    p = frame(angle, (0, 0, foot + 0.07))
    block(g, p, -1.44, 1.44, -2.273, 1.81, 0.754, 1.46, COPPER, FAR)
    for s in (-1, 1):
        centre = p(s * 1.51, -0.61, 1.14)
        w = frame(angle, centre)
        pipe(
            g,
            [w(0, 1.08 * sin(t), 1.08 * cos(t)) for t in np.linspace(0, tau, 31)],
            0.128,
            GREEN,
            FAR,
            10,
        )
        bulb(g, w, (0, 0, 0), (0.302, 0.318, 0.316), OXIDE, MID, 12, 6)
        for t in np.arange(12) * tau / 12:
            g.beam(centre, w(0, 1.11 * sin(t), 1.11 * cos(t)), 0.118, COPPER, MID)
        for z in (-2.07, 1.42):
            bulb(g, p, (s * 1.437, z, 1.279), (0.39, 0.409, 0.379), GREEN, MID, 9, 5)
    lathe(
        g,
        0,
        0,
        [
            (foot + 1.47, 1.618),
            (foot + 1.72, 1.703),
            (foot + 2.42, 1.112),
            (foot + 2.97, 1.275),
            (foot + 3.37, 1.56),
            (foot + 3.58, 1.527),
        ],
        COPPER,
        FAR,
        30,
        True,
    )
    for i in range(12):
        t = i * tau / 12
        q = frame(t, (0, 0, foot))
        crest(g, q, 0, 1.383, 2.98, 0.385, 0.753, GREEN, OXIDE, MID)
        bulb(g, q, (0, 1.036, 3.719), (0.314, 0.417, 0.33), GREEN, MID)
        pipe(
            g,
            [
                q(0.46 * cos(u), 1.368, 3.431 + 0.119 * sin(u * 3))
                for u in np.linspace(0, pi, 9)
            ],
            0.052,
            OXIDE,
            CLOSE,
            6,
        )
    bulb(g, p, (0, 0, 4.474), (1.26, 1.26, 1.255), GREEN, FAR, 32, 17)
    # The carved garland wraps the globe in individual laurel branches.
    for i in range(12):
        t = tau * (i + 0.33) / 12
        q = frame(t, (0, 0, foot + 0.07))
        stem = []
        for j in range(8):
            f = j / 7
            a = 0.253 * sin(f * 2.9)
            h = 3.31 + 0.93 * f + 0.17 * sin(5 * t)
            b = min(1.22, (max(0.0, 1.26**2 - (h - 4.47) ** 2)) ** 0.5)
            b = max(0.964, b) + 0.044
            stem.append(q(a, b, h))
            if j:
                for s in (-1, 1):
                    leaf = [
                        q(a, b, h),
                        q(a + 0.091 * s, b + 0.092, h + 0.085),
                        q(a + 0.222 * s, b + 0.062, h + 0.209),
                        q(a + 0.136 * s, b + 0.036, h + 0.047),
                    ]
                    g.tri(leaf[0], leaf[1], leaf[2], GREEN, CLOSE)
                    g.tri(leaf[0], leaf[3], leaf[2], COPPER, CLOSE)
        pipe(
            g,
            stem,
            [0.063, 0.073, 0.052, 0.05, 0.032, 0.029, 0.017, 0.007],
            GREEN,
            CLOSE,
            6,
        )
        for s in (-1, 1):
            curl = []
            for theta in np.linspace(-pi / 2, 1.63 * pi, 17):
                radius = 0.235 - 0.027 * theta
                curl.append(
                    q(
                        s * (0.261 + radius * cos(theta)),
                        1.44 + 0.081 * cos(theta),
                        3.657 + radius * sin(theta),
                    )
                )
            pipe(g, curl, 0.057, GREEN, CLOSE, 6)
    # The Republic, outstretched hand, sash and Phrygian cap.
    a = frame(angle, p(0, 0, 5.641))
    figure(
        g,
        a,
        (0.009, 0.12, 2.657),
        [
            ((-1.11, 0.314, 3.34), (-1.947, 0.58, 3.448)),
            ((0.924, 0.094, 3.059), (1.31, 0.203, 2.568)),
        ],
        [(-0.189, 0.081, 0.217), (0.293, -0.227, 0.202)],
        GREEN,
        COPPER,
        FAR,
        True,
    )
    bulb(g, a, (-0.063, 0.184, 4.329), (0.286, 0.263, 0.165), COPPER, MID, 12, 6)
    pipe(
        g,
        [
            a(-0.069, 0.14, 4.333),
            a(-0.101, 0.206, 4.519),
            a(-0.14, 0.383, 4.481),
            a(-0.107, 0.517, 4.402),
        ],
        [0.22, 0.174, 0.149, 0.053],
        COPPER,
        MID,
        11,
        True,
    )
    # Tunic trim, the fingers of the open hand and a broad belt.
    for k in (-1, 0, 1, 2):
        pipe(
            g,
            [
                a(-1.942, 0.565 + k * 0.041, 3.456),
                a(-2.083, 0.591 + k * 0.055, 3.444 + 0.021 * k),
                a(-2.191, 0.619 + k * 0.061, 3.398 + 0.026 * k),
            ],
            [0.033, 0.032, 0.022],
            COPPER,
            CLOSE,
            7,
            True,
        )
    for h in (2.591, 2.677, 2.762):
        pipe(
            g,
            [
                a(0.051 + 0.476 * cos(t), 0.039 + 0.355 * sin(t), h + 0.107 * cos(t))
                for t in np.linspace(0, tau, 26)
            ],
            0.046,
            GREEN,
            CLOSE,
            6,
        )
    for t in np.arange(7) * tau / 7:
        g.beam(
            a(0.431 + 0.09 * cos(t), 0.086 + 0.09 * sin(t), 0.084),
            a(1.307 + 0.09 * cos(t), 0.209 + 0.09 * sin(t), 2.541),
            0.063,
            GREEN,
            MID,
        )
    for f in (0.22, 0.79):
        bulb(
            g,
            a,
            (0.431 + 0.876 * f, 0.086 + 0.121 * f, 0.084 + 2.46 * f),
            (0.169, 0.171, 0.084),
            COPPER,
            MID,
            10,
            4,
        )
    for side in (-1, 1):
        q = frame(angle + side * 0.107, p(side * 0.925, 3.09, 0))
        lion(g, q, side)
        # Floral swags between the yoke and the rim.
        pipe(
            g,
            [
                p(
                    side * (0.23 + 1.283 * t),
                    4.124 - 0.106 * t,
                    1.292 - 0.39 * sin(t * pi),
                )
                for t in np.linspace(0, 1, 14)
            ],
            0.058,
            GREEN,
            MID,
            7,
        )
        for i in range(9):
            k = i / 8
            bulb(
                g,
                p,
                (
                    side * (0.23 + 1.283 * k),
                    4.124 - 0.11 * k,
                    1.27 - 0.39 * sin(k * pi),
                ),
                (0.119, 0.121, 0.133),
                OXIDE,
                CLOSE,
                6,
                3,
            )
    # Drawbar, yoke and cascading foliage between the lions.
    pipe(g, [p(0, 1.63, 1.12), p(0, 4.89, 1.28)], [0.105, 0.161], COPPER, MID, 10, True)
    pipe(
        g,
        [
            p(x, 4.28 - 0.11 * cos(x * 3.1), 1.16 + 0.143 * sin(x * 2) ** 2)
            for x in np.linspace(-1.6, 1.6, 22)
        ],
        0.132,
        COPPER,
        MID,
        10,
        True,
    )
    for k in range(16):
        t = k / 15
        crest(
            g,
            p,
            0.091 * sin(9 * t),
            4.915 - 0.24 * t,
            1.332 - 1.305 * t,
            0.165 + 0.048 * sin(13 * t),
            0.226,
            GREEN,
            COPPER,
            CLOSE,
        )
    # Genius of Liberty, leaning over the lions and raising his torch.
    a = frame(angle - 0.29, p(0.098, 2.04, 0.8), (1.01, 1.01, 1.045))
    figure(
        g,
        a,
        (-0.284, 0.733, 1.713),
        [
            ((-0.921, 0.77, 2.713), (-1.04, 0.986, 3.297)),
            ((0.976, 0.77, 1.841), (0.807, 1.321, 1.27)),
        ],
        [(-0.809, 1.073, 0.85), (0.683, -0.571, 0.343)],
        GREEN,
        COPPER,
        MID,
    )
    pipe(
        g,
        [a(-0.975, 0.954, 3.055), a(-1.134, 1.095, 3.584), a(-1.21, 1.116, 3.74)],
        [0.067, 0.119, 0.225],
        OXIDE,
        MID,
        9,
        True,
    )
    for k in (-1, 0, 1):
        pipe(
            g,
            [
                a(-1.21, 1.116, 3.721),
                a(-1.245 + 0.095 * k, 1.105, 3.989),
                a(-1.166 + 0.16 * k, 1.118, 4.136 - 0.09 * abs(k)),
            ],
            [0.106, 0.102, 0.008],
            GREEN,
            CLOSE,
            6,
        )
    # Le Travail, la Justice and their two children, deliberately different in stance.
    for side in (-1, 1):
        q = frame(
            angle - side * 0.489, p(3.05 * side, -0.431, 0.047), (0.94, 0.94, 0.94)
        )
        figure(
            g,
            q,
            (-0.43 * side, 0.428, 2.027),
            [
                ((-0.963, 0.347, 2.411), (-1.103, 0.387, 1.86)),
                ((0.701, 0.684, 2.64), (0.872, 0.861, 2.99)),
            ],
            [(-0.49, 0.674, 0.207), (0.57, -0.61, 0.226)],
            GREEN,
            COPPER,
            MID,
            side > 0,
        )
        if side < 0:
            g.beam(q(-1.103, 0.387, 1.86), q(-0.847, 0.234, 0.412), 0.106, COPPER, MID)
            block(g, q, -1.266, -0.442, 0.096, 0.568, 0.277, 0.598, SHADOW, MID)
        else:
            g.beam(q(0.11, 1.091, 1.524), q(1.055, 0.851, 3.28), 0.112, OXIDE, MID)
            block(g, q, 0.715, 1.153, 0.647, 1.053, 3.111, 3.337, GREEN, MID)
        robed(g, q(0.239, 1.149, 0.049), 1.56, angle + 0.51 * side, bronze=True)
    a = frame(angle + pi, p(0, -3.284, 0.093), (0.967, 0.967, 0.967))
    figure(
        g,
        a,
        (0.24, -0.41, 1.89),
        [
            ((-0.876, 0.576, 2.44), (-1.226, 0.93, 2.311)),
            ((1.135, 0.49, 2.628), (1.598, 0.34, 2.871)),
        ],
        [(-0.364, 0.652, 0.239), (0.273, -0.429, 0.228)],
        GREEN,
        COPPER,
        MID,
        True,
    )
    for i in range(23):
        t = i / 22
        bulb(
            g,
            p,
            (
                -1.773 + 3.452 * t,
                -4.315 + 0.591 * sin(t * 9),
                0.18 + 0.16 * sin(17 * t) ** 2,
            ),
            (0.223, 0.218, 0.173),
            [GREEN, OXIDE, COPPER][i % 3],
            CLOSE,
            7,
            4,
        )


def pediment(g, p, w, z, base, rise):
    block(
        g,
        p,
        -w - 0.22,
        w + 0.22,
        z - 0.45,
        z + 0.3,
        base - 0.29,
        base - 0.132,
        WARM,
        FAR,
    )
    block(
        g,
        p,
        -w - 0.36,
        w + 0.36,
        z - 0.49,
        z + 0.43,
        base - 0.132,
        base + 0.062,
        LIME,
        FAR,
    )
    for s in (-1, 1):
        g.tri(
            p(0, z + 0.061, base),
            p(w * s, z + 0.061, base),
            p(0, z + 0.061, base + rise),
            STONE,
        )
        a, b = p(0, z + 0.159, base + rise), p((w + 0.25) * s, z + 0.159, base)
        g.beam(a, b, 0.505, LIME, FAR, 0.19, True)
        g.beam(
            p(0, z + 0.181, base + rise - 0.19),
            p((w - 0.03) * s, z + 0.181, base - 0.047),
            0.238,
            WARM,
            MID,
            0.103,
        )
        for k in range(1, 12):
            t = k / 13
            h = base + rise * (1 - t) - 0.33
            if h <= base + 0.11:
                break
            block(
                g,
                p,
                s * w * t - 0.067,
                s * w * t + 0.067,
                z + 0.056,
                z + 0.206,
                h - 0.08,
                h + 0.041,
                LIME,
                CLOSE,
            )
    crest(
        g, p, 0, z + 0.126, base + 0.071, 0.67, min(0.86, rise * 0.52), WARM, LIME, MID
    )


def opening(g, p, u, v, b, t, r, arched=False, door=False):
    from paris_eustache import arc

    pane = SHADOW if door else GLASS
    block(
        g,
        p,
        u - r - 0.169,
        u + r + 0.169,
        v - 0.04,
        v + 0.117,
        b - 0.116,
        t + 0.128,
        STONE,
        MID,
    )
    block(g, p, u - r, u + r, v + 0.115, v + 0.151, b, t, pane, FAR)
    for s in (-1, 1):
        block(
            g,
            p,
            u + s * r - 0.083,
            u + s * r + 0.083,
            v + 0.116,
            v + 0.292,
            b,
            t + 0.052,
            LIME,
            MID,
        )
    if arched:
        center = p(u, v + 0.154, t)
        for a, beta in pairwise(np.linspace(0, pi, 17)):
            g.tri(
                center,
                p(u + r * cos(a), v + 0.154, t + r * sin(a)),
                p(u + r * cos(beta), v + 0.154, t + r * sin(beta)),
                pane,
            )
        arc(g, lambda x, y, d: p(x, v + d, y), u, t, r, 0.243, 0.337, LIME, MID, 18)
        for angle in np.linspace(0.18, pi - 0.18, 9):
            pt = p(u + r * cos(angle), v + 0.247, t + r * sin(angle))
            g.beam(p(u, v + 0.219, t), pt, 0.041, IRON, CLOSE)
            g.beam(
                pt,
                p(
                    u + (r + 0.242) * cos(angle),
                    v + 0.336,
                    t + (r + 0.242) * sin(angle),
                ),
                0.049,
                WARM,
                CLOSE,
            )
        block(
            g,
            p,
            u - 0.129,
            u + 0.129,
            v + 0.17,
            v + 0.38,
            t + r - 0.04,
            t + r + 0.36,
            LIME,
            MID,
        )
    else:
        block(
            g,
            p,
            u - r - 0.206,
            u + r + 0.206,
            v + 0.063,
            v + 0.35,
            t,
            t + 0.163,
            LIME,
            MID,
        )
    for y in (b, t):
        block(
            g,
            p,
            u - r - 0.201,
            u + r + 0.201,
            v + 0.165,
            v + 0.323,
            y - 0.099,
            y + 0.05,
            WARM,
            MID,
        )
    for i in np.linspace(u - r, u + r, 7 if door else 5)[1:-1]:
        g.beam(p(i, v + 0.196, b), p(i, v + 0.196, t), 0.048, IRON, CLOSE)
    for j in np.linspace(b, t, 6 if door else 4)[1:-1]:
        g.beam(p(u - r, v + 0.188, j), p(u + r, v + 0.188, j), 0.047, IRON, CLOSE)


def pavilion(g, origin):
    # Ledoux's stepped central volume above four shallow gables.
    p = frame(AXIS, origin)
    for a, b, lo, hi, mat in [
        (8.64, 6.826, -1.7, 0.67, WARM),
        (8.766, 6.964, 0.67, 1.0, LIME),
        (8.59, 6.805, 1.0, 15.799, STONE),
        (8.728, 6.973, 15.77, 15.99, WARM),
        (8.99, 7.23, 15.99, 16.241, LIME),
        (9.344, 7.49, 16.24, 16.48, ZINC),
    ]:
        block(g, p, -a, a, -b, b, lo, hi, mat)
    for i in range(4):
        q = frame(AXIS + pi / 2 * i, origin)
        span, d = (8.59, 6.806) if i % 2 == 0 else (6.806, 8.59)
        for level in (1.66, 6.754, 11.412, 14.06, 15.52):
            block(
                g,
                q,
                -span - 0.054,
                span + 0.054,
                d,
                d + 0.152,
                level,
                level + 0.115,
                WARM,
                MID,
            )
        for j in (-1, 1):
            u = (span - 0.61) * j
            block(
                g, q, u - 0.47, u + 0.47, d - 0.025, d + 0.263, 1.02, 15.487, LIME, FAR
            )
            for k in range(19):
                a = 1.02 + k * 0.749
                block(
                    g,
                    q,
                    u - 0.46,
                    u + 0.46,
                    d + 0.245,
                    d + 0.295,
                    a,
                    a + 0.06,
                    WARM,
                    CLOSE,
                )
        for j in range(-2, 3) if not i % 2 else range(-1, 2):
            u = j * (2.797 if not i % 2 else 3.232)
            opening(g, q, u, d, 0.13 if not j else 1.74, 4.876, 1.016, True, not j)
            opening(g, q, u, d, 7.528, 10.477, 0.72)
            opening(g, q, u, d, 12.363, 13.673, 0.654)
        if i % 2 == 1:
            pediment(g, q, span + 0.31, d + 0.29, 16.414, 1.915)
        else:
            pediment(g, q, 4.816, d + 0.284, 16.414, 1.919)
    loft(
        g,
        [
            [p(a * x, b * z, h) for x, z in [(-1, -1), (1, -1), (1, 1), (-1, 1)]]
            for a, b, h in [(9.3, 7.51, 16.42), (4.1, 4.18, 18.742)]
        ],
        ZINC,
        FAR,
        cap=True,
    )
    for d, h, t, mat in [
        (4.041, 18.32, 19.614, STONE),
        (4.19, 19.61, 19.77, LIME),
        (4.412, 19.76, 19.926, ZINC),
    ]:
        block(g, p, -d, d, -d, d, h, t, mat)
    for k in range(4):
        q = frame(AXIS + k * pi / 2, origin)
        for u in (-2.506, 0, 2.506):
            block(g, q, u - 0.521, u + 0.521, 4.027, 4.058, 18.807, 19.385, SHADOW, MID)


def king(g, x, z, southern):
    # Philippe Auguste south, Saint Louis north. Swords point in opposite directions.
    angle = AXIS + pi / 2
    p = robed(
        g,
        (x, z, 59.301),
        3.774,
        angle,
        "allegory" if southern else "saint",
        bronze=True,
        reach=FAR,
    )
    lathe(
        g,
        x,
        z,
        [(62.846, 0.245), (62.962, 0.288), (63.021, 0.285)],
        GREEN,
        MID,
        15,
        True,
    )
    for t in np.arange(9) * tau / 9:
        i, j = radial(t, 0.262)
        g.beam(
            (x + i, z + j, 62.964),
            (x + 1.106 * i, z + 1.106 * j, 63.159),
            0.081,
            GREEN,
            MID,
        )
        bulb(
            g,
            frame(),
            (x + 1.106 * i, z + 1.106 * j, 63.172),
            (0.05, 0.05, 0.058),
            OXIDE,
            CLOSE,
            5,
            3,
        )
    i, j, h = (-0.269, -0.073, 0.716) if southern else (-0.028, 0.156, 0.592)
    d = 1 if southern else -1
    g.beam(p(i, j, h - 0.087 * d), p(i, j, h + 0.08 * d), 0.079, COPPER, MID)
    g.beam(
        p(i - 0.07, j, h + 0.06 * d), p(i + 0.07, j, h + 0.06 * d), 0.076, OXIDE, MID
    )
    a = p(i, j, h + 0.064 * d)
    b = p(i - 0.017, j + 0.026, h + 0.446 * d)
    g.beam(a, b, 0.118, OXIDE, FAR, 0.052)
    g.tri(
        p(i - 0.041, j + 0.026, h + 0.446 * d),
        p(i + 0.007, j + 0.026, h + 0.446 * d),
        p(i - 0.016, j + 0.031, h + 0.487 * d),
        GREEN,
    )
    for sign in (-1, 1):
        g.beam(
            p(sign * 0.069, -0.041, 0.762),
            p(sign * 0.125, -0.119, 0.174),
            0.148,
            COPPER,
            MID,
        )
    if not southern:
        g.beam(p(0.068, 0.137, 0.727), p(0.178, 0.23, 0.743), 0.093, OXIDE, MID)
        g.beam(p(0.117, 0.187, 0.666), p(0.117, 0.187, 0.819), 0.092, OXIDE, MID)


def column(g, x, z, southern):
    base = 24.919 if southern else 24.988
    p = frame(AXIS, (x, z, base))
    block(g, p, -6.61, 6.61, -6.61, 6.61, -1.13, 1.208, WARM)
    block(g, p, -6.67, 6.67, -6.67, 6.67, 1.185, 1.369, LIME)
    block(g, p, -6.499, 6.499, -6.499, 6.499, 1.364, 5.301, STONE)
    block(g, p, -6.803, 6.803, -6.803, 6.803, 5.295, 5.457, ZINC)
    for k in range(4):
        q = frame(AXIS + pi / 2 * k, (x, z, base))
        block(g, q, -2.974, 2.974, 6.421, 6.881, -0.67, 5.347, STONE)
        for sign in (-1, 1):
            block(
                g,
                q,
                2.854 * sign - 0.18,
                2.854 * sign + 0.18,
                6.826,
                7.019,
                0.05,
                5.124,
                LIME,
                MID,
            )
            opening(g, q, 4.891 * sign, 6.505, 1.53, 2.661, 0.486)
        opening(g, q, 0, 6.889, 0.034, 3.376, 0.98, False, True)
        block(g, q, -1.683, 1.683, 6.881, 7.373, 3.538, 3.758, LIME)
        for row in range(6):
            y = 1.525 + 0.624 * row
            for sign in (-1, 1):
                g.beam(
                    q(3.116 * sign, 6.51, y),
                    q(6.496 * sign, 6.51, y),
                    0.021,
                    WARM,
                    CLOSE,
                )
        pediment(g, q, 3.16, 6.914, 5.211, 1.08)
        crest(g, q, 0, 3.635, 5.553, 1.097, 1.106, WARM, LIME)
    lathe(
        g,
        x,
        z,
        [
            (30.23, 3.521),
            (30.61, 3.521),
            (30.732, 3.179),
            (31.058, 2.96),
            (31.639, 2.817),
            (31.807, 2.384),
            (32.167, 2.384),
            (32.342, 2.532),
            (32.537, 2.52),
            (32.784, 2.062),
            (33.012, 2.165),
            (33.287, 2.165),
            (33.451, 1.904),
            (34.397, 1.901),
        ],
        STONE,
        FAR,
        40,
        True,
    )
    # Acanthus bands, imbricated scales and garlands at the foot.
    for j in range(24):
        t = j * tau / 24
        q = frame(t, (x, z, 0))
        crest(g, q, 0, 2.347, 31.858, 0.326, 0.537, WARM, LIME, MID)
        for l in range(4):
            q = frame(t + (l % 2) * pi / 24, (x, z, 0))
            c = 33.588 + l * 0.247
            pipe(
                g,
                [
                    q(0.241 * cos(a), 1.909, c + 0.121 * sin(a))
                    for a in np.linspace(pi, tau, 6)
                ],
                0.041,
                LIME,
                CLOSE,
                5,
            )
    for j in range(4):
        q = frame(AXIS + j * pi / 2, (x, z, 0))
        pipe(
            g,
            [
                q(1.947 * sin(t), 1.947 * cos(t), 34.11 + 0.749 * abs(sin(t * 2)))
                for t in np.linspace(-pi / 4, pi / 4, 23)
            ],
            0.122,
            WARM,
            MID,
            8,
        )
        crest(g, q, 0, 1.92, 33.443, 0.627, 0.841, STONE, LIME, MID)
    # The taper and concave flutes are actual geometry in the shaft.
    rings = []
    for y, r in [
        (34.316, 1.888),
        (38.42, 1.803),
        (46.82, 1.621),
        (53.891, 1.486),
        (54.497, 1.459),
    ]:
        rings.append(
            [
                (x + a * cos(t), z + a * sin(t), y)
                for j in range(24)
                for w, k in [
                    (0, 0),
                    (0.116, 0),
                    (0.317, 0.063),
                    (0.58, 0.078),
                    (0.834, 0.047),
                ]
                for t, a in [((j + w) * tau / 24, r - k)]
            ]
        )
    loft(g, rings, LIME, FAR)
    lathe(
        g,
        x,
        z,
        [
            (54.375, 1.514),
            (54.634, 1.61),
            (54.785, 1.861),
            (55.124, 2.023),
            (55.236, 2.223),
            (55.437, 2.277),
        ],
        STONE,
        FAR,
        48,
        True,
    )
    block(g, p, -2.206, 2.206, -2.206, 2.206, 55.409 - base, 55.782 - base, LIME)
    block(g, p, -2.227, 2.227, -2.227, 2.227, 55.782 - base, 55.889 - base, ZINC)
    for t in np.arange(32) * tau / 32:
        q = frame(t, (x, z, 0))
        crest(g, q, 0, 1.835, 54.743, 0.175, 0.427, WARM, LIME, MID)
    lathe(
        g,
        x,
        z,
        [
            (55.82, 1.96),
            (56.184, 1.914),
            (56.481, 1.72),
            (56.682, 1.707),
            (56.745, 1.792),
            (56.889, 1.799),
        ],
        STONE,
        FAR,
        40,
        True,
    )
    lathe(
        g,
        x,
        z,
        [
            (56.861, 1.815),
            (56.999, 1.827),
            (57.161, 1.496),
            (57.554, 1.478),
            (58.261, 1.269),
            (58.784, 0.951),
            (58.993, 0.686),
            (59.115, 0.773),
            (59.326, 0.778),
        ],
        GREEN,
        FAR,
        40,
        True,
    )
    for t in np.arange(18) * tau / 18:
        q = frame(t, (x, z, 0))
        pipe(
            g,
            [
                q(0, r, y)
                for y, r in [
                    (57.157, 1.513),
                    (57.555, 1.5),
                    (58.268, 1.298),
                    (58.811, 0.964),
                    (58.959, 0.751),
                ]
            ],
            0.045,
            OXIDE,
            MID,
            6,
        )
    king(g, x, z, southern)


class Guimard(TerrainCut):
    """Two independent stairwells. The large Dorian surround has no overhead arch."""

    def __init__(self, x, z, angle, r, h):
        pose = Frame(x, z, angle)
        self.rim = {}
        self.local, self.world = pose.local, pose.world
        self.r, self.h = r, h
        self.steps = sh.box(-r, -2.36, r, 3.456)
        self.inside = sh.box(-r - 0.39, -2.861, r + 0.39, 3.843)
        self.cutout = sh.transform(
            self.inside.buffer(0.44, join_style="mitre"), self.world
        )

    def height(self, u, v):
        return self.h

    def floors(self, g):
        self.transition(g, PATH)
        g.slab(self.inside.difference(self.steps), self.h, PATH)
        g.slab(self.steps, self.h - 3.1, SHADOW)

    def draw(self, g):
        from paris_montmartre import lettering

        r, h = self.r, self.h
        enamel = (0, (228, 202, 128))
        ceramic = (21, (205, 202, 185))
        z0, z1 = -2.36, 3.456
        for i in range(19):
            a = z0 + (z1 - z0) * i / 19
            b = z0 + (z1 - z0) * (i + 1) / 19
            y = h - (19 - i) * 0.152
            g.quad((-r, a, y), (-r, b, y), (r, b, y), (r, a, y), PATH)
            g.wall((-r, b), (r, b), y, y + 0.152, SHADE)
            g.beam(
                (-r, b - 0.026, y + 0.009),
                (r, b - 0.026, y + 0.009),
                0.045,
                LIME,
                CLOSE,
                0.011,
            )
        g.wall((-r, z0), (r, z0), h - 3.107, h - 0.686, SHADOW)
        g.box(-r, z0 - 0.23, r, z0 + 0.127, h - 0.695, h + 0.096, ceramic)
        g.box(
            -1.04,
            z0 + 0.129,
            1.04,
            z0 + 0.161,
            h - 0.622,
            h - 0.189,
            (0, (28, 48, 70)),
            MID,
        )
        lettering(
            g,
            lambda u, y, d: (u, z0 + 0.162 + d, y),
            "NATION",
            h - 0.523,
            0.053,
            0.019,
            PAINT,
            CLOSE,
        )
        for x in (-r + 0.153, 0.029, r - 0.15):
            g.beam((x, z0, h - 2.071), (x, z1, h + 0.881), 0.057, IRON, MID)
            for i in range(5):
                a = z0 + (z1 - z0) * i * 0.25
                g.beam(
                    (x, a, h - 2.989 + i * 0.721),
                    (x, a, h - 2.071 + i * 0.738),
                    0.048,
                    IRON,
                    CLOSE,
                )
        corners = [
            (-r - 0.138, z1),
            (-r - 0.138, z0 - 0.148),
            (r + 0.138, z0 - 0.148),
            (r + 0.138, z1),
        ]
        for a, b in pairwise(corners):
            g.wall(a, b, h - 3.113, h + 0.268, ceramic)
            g.beam((*a, h + 0.094), (*b, h + 0.094), 0.362, WARM, FAR, 0.33)
            g.beam((*a, h + 0.334), (*b, h + 0.334), 0.078, COPPER, MID)
            g.beam((*a, h + 1.166), (*b, h + 1.166), 0.072, GREEN, MID)
            n = round(hypot(a[0] - b[0], a[1] - b[1]) / 1.028)

            def point(u, y, a=a, b=b, n=n):
                return (*((1 - u / n) * np.array(a) + u / n * np.array(b)), h + y)

            for k in range(n):
                g.beam(point(k, 0.29), point(k, 1.202), 0.061, GREEN, MID)
                for side in (-1, 1):
                    pipe(
                        g,
                        [
                            point(k + 0.5 + side * s, d)
                            for s, d in [
                                (0.048, 0.293),
                                (0.067, 0.611),
                                (0.294, 0.934),
                                (0.402, 1.07),
                                (0.36, 1.141),
                                (0.251, 1.092),
                                (0.235, 1.012),
                            ]
                        ],
                        [0.041, 0.036, 0.041, 0.046, 0.039, 0.037, 0.021],
                        GREEN,
                        CLOSE,
                        5,
                    )
                pipe(
                    g,
                    [
                        point(k + 0.5 + 0.184 * cos(t), 0.814 + 0.212 * sin(t))
                        for t in np.linspace(0, tau, 13)
                    ],
                    0.024,
                    COPPER,
                    CLOSE,
                    5,
                )
                g.beam(
                    point(k + 0.5, 0.418), point(k + 0.5, 1.036), 0.067, GREEN, CLOSE
                )
        for s in (-1, 1):
            x = s * (r + 0.138)
            lathe(
                g,
                x,
                z1,
                [
                    (h + 0.173, 0.138),
                    (h + 0.326, 0.151),
                    (h + 0.877, 0.089),
                    (h + 1.082, 0.141),
                    (h + 1.19, 0.079),
                ],
                GREEN,
                MID,
                11,
                True,
            )
            if r > 2.6:
                bulb(g, frame(), (x, z1, h + 1.221), (0.135, 0.119, 0.14), COPPER, MID)
                continue
            # A double-curved stem carries each enamelled red lantern.
            for j in (0, 1):
                pipe(
                    g,
                    [
                        (x + s * b, z1 - 0.053 * j, h + y)
                        for b, y in [
                            (0.0, 1.074),
                            (0.062, 1.83),
                            (0.114 + 0.21 * j, 2.489),
                            (0.096 + 0.21 * j, 3.172),
                            (-0.087 + 0.161 * j, 3.613),
                            (-0.323, 3.668),
                            (-0.459, 3.529),
                        ]
                    ],
                    [0.094, 0.059, 0.046, 0.043, 0.056, 0.075, 0.069],
                    COPPER,
                    MID,
                    7,
                )
            a = x - s * 0.444
            bulb(
                g,
                frame(),
                (a, z1, h + 3.411),
                (0.129, 0.124, 0.184),
                (17, (212, 59, 39)),
                MID,
                9,
                6,
            )
            bulb(
                g, frame(), (a, z1, h + 3.536), (0.213, 0.184, 0.117), GREEN, MID, 10, 5
            )
            pipe(
                g,
                [
                    (x, z1, h + 1.622),
                    (x - s * 0.19, z1, h + 2.057),
                    (x - s * 0.431, z1, h + 2.539),
                    (x - s * 0.718, z1, h + 2.749),
                    (x - s * 0.961, z1, h + 2.773),
                    (x - s * 1.087, z1, h + 2.584),
                ],
                0.039,
                GREEN,
                MID,
                7,
            )
        if r < 2.6:
            for t in (2.327, 2.768):
                g.beam((-1.482, z1, h + t), (1.482, z1, h + t), 0.061, COPPER, MID)
            g.box(
                -1.282, z1 - 0.086, 1.282, z1 + 0.088, h + 2.33, h + 2.762, enamel, MID
            )
            lettering(
                g,
                lambda u, y, d: (u, z1 + d, y),
                "METROPOLITAIN",
                h + 2.429,
                0.043,
                0.103,
                SHADOW,
                MID,
            )
        else:
            x, z = r + 0.418, z1 + 0.219
            g.post((x, z), 0.059, h - 0.139, h + 3.372, IRON, MID)
            t = np.linspace(0, tau, 35)
            pipe(
                g,
                [(x + 0.477 * cos(a), z, h + 3.362 + 0.477 * sin(a)) for a in t],
                0.032,
                (17, (248, 193, 63)),
                MID,
                7,
            )
            g.strips(
                [
                    (x + i, z, h + 3.342 + y)
                    for i, y in [
                        (-0.262, -0.293),
                        (-0.262, 0.273),
                        (0, -0.076),
                        (0.262, 0.273),
                        (0.262, -0.293),
                    ]
                ],
                0.065,
                (17, (242, 178, 50)),
                MID,
            )
        for x in np.arange(-r + 0.104, r, 0.123):
            g.beam(
                (x, z1 + 0.051, h + 0.017),
                (x, z1 + 0.334, h + 0.017),
                0.078,
                LIME,
                TRIM,
                0.019,
            )


def crescent(g, x, z, y, angle):
    p = frame(angle, (x, z, y))
    for j in range(5):
        row = [
            p((2.686 + j * 0.107) * sin(t), (2.686 + j * 0.107) * cos(t) - 2.87, 0.481)
            for t in np.linspace(-0.71, 0.71, 16)
        ]
        g.strips(row, 0.086, WOOD, CLOSE, 0.131)
    for t in (-0.58, 0, 0.58):
        a, b = (
            p(2.6 * sin(t), 2.6 * cos(t) - 2.87, 0.42),
            p(3.177 * sin(t), 3.177 * cos(t) - 2.87, 0.42),
        )
        g.beam(a, b, 0.092, IRON, CLOSE)
        g.beam((*a[:2], y - 0.179), a, 0.116, IRON, CLOSE)


def main(out):
    patch = Overlay(ROOT, (*LAYERS, "faubourg.ikh"))
    place = Nation()
    entrances = (
        Guimard(7702.44, 1042.68, 1.26, 2.079, 23.645),
        Guimard(7713.3, 1069.8, 0.889, 3.126, 23.866),
    )
    weld(patch, place, True, extra=entrances)
    for access in entrances:
        entrance = Castings(access.world)
        access.draw(entrance)
        patch.add(entrance)
    g = Castings(place.world)
    triumph(g)
    place.furniture(g)
    for t in (1.828, 2.273, 3.24, 4.528, 5.542, 6.147):
        x, z = radial(t, 43.743)
        crescent(g, x, z, height(x, z), t - pi / 2)
    patch.add(g)
    gates = Castings(lambda p: p)
    for x, z, south in ((7959.47, 1010.28, False), (7953.86, 1050.79, True)):
        column(gates, x, z, south)
    for centre in [(7982.41, 982.01, 25.09), (7967.8, 1084.145, 24.96)]:
        pavilion(gates, centre)
    patch.add(gates)
    patch.save(out / "nation.ikh")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=ROOT)
    main(parser.parse_args().out)
