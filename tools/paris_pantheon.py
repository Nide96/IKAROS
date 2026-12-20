"""Exterior of Sainte-Geneviève. Measurements, sources and limitations in docs/v20.

The local +Z axis runs from the portico to the apse. Heights are metres above
the in-game Seine, not distances from the steps. Both meshes use the same
surveyed roof ridges and openings. The sculpture is an original stylisation.
"""

import itertools
from collections import defaultdict

import numpy as np
from scipy.ndimage import gaussian_filter

STONE = (21, 0, "d9c9ad")
LIGHT = (21, 5, "efdfc3")
CARVED = (21, 5, "d8c6a9")
SHADE = (21, 5, "ac9980")
BRONZE = (8, 3, "45473f")
DARK = (8, 6, "393835")
SLATE = (22, 1, "687586")
LEAD = (22, 3, "77828d")
RIB = (22, 3, "98a1a7")
GLASS = (19, 2, "445058")
GILT = (18, 4, "c4a060")


def pediment(near):
    """Low relief, a single continuous surface, including the recess.

    Model groups along the two slopes and the central allegory in a field of
    depth samples. No stacked transparent planes or painted-on shadow.
    """
    n = 158 if near else 36
    u, v = np.meshgrid(np.linspace(-1, 1, n + 1), np.linspace(0, 1, 29 if near else 9))
    x = 19.5 * u * (1 - v)
    y = 57.87 + 5.88 * v
    depth = np.zeros_like(x)

    def form(ax, ay, bx, by, r, h):
        dx, dy = bx - ax, by - ay
        k = np.clip(
            ((x - ax) * dx + (y - ay) * dy) / max(0.0001, dx * dx + dy * dy), 0, 1
        )
        d = ((x - ax - k * dx) ** 2 + (y - ay - k * dy) ** 2) / r**2
        np.maximum(depth, h * np.sqrt(np.maximum(0, 1 - d)), out=depth)

    for side in (-1, 1):
        for j in range(12):
            px = side * (1.72 + j * 1.36)
            size = min(3.55, (19.3 - abs(px)) * 0.292) * (0.93 if j % 3 == 0 else 0.82)
            lean = side * (0.35 if j % 2 else -0.24)
            y0 = 57.96
            form(px - 0.16, y0, px + lean, y0 + 0.62 * size, 0.52, 0.33)
            form(
                px + lean,
                y0 + 0.64 * size,
                px + lean * 0.8,
                y0 + 0.46 * size,
                0.46,
                0.54,
            )
            form(
                px + lean - 0.08 * side,
                y0 + 0.84 * size,
                px + lean,
                y0 + 0.77 * size,
                0.29,
                0.57,
            )
            form(
                px + lean,
                y0 + 0.6 * size,
                px - side * 0.64,
                y0 + (0.79 if j % 2 else 0.31) * size,
                0.18,
                0.58,
            )
            form(
                px + lean,
                y0 + 0.34 * size,
                px + side * 0.74,
                y0 + 0.12 * size,
                0.28,
                0.44,
            )
        form(0, 61.41, side * 1.12, 60.98, 0.24, 0.63)
        form(side * 1.12, 60.98, side * 1.86, 61.42, 0.19, 0.61)
        form(side * 0.13, 60.42, side * 0.84, 58.19, 0.38, 0.55)
    form(0.0, 58.15, 0, 61.1, 0.7, 0.6)
    form(0, 61.24, 0.0, 60.76, 0.64, 0.79)
    form(0.0, 61.97, -0.08, 62.24, 0.44, 0.76)
    depth = gaussian_filter(depth, 0.46)
    depth[[0, -1]] = 0
    depth[:, [0, -1]] = 0
    grid = np.stack((x, y, -50.68 - depth), axis=-1)
    return np.stack(
        (
            grid[:-1, :-1],
            grid[1:, :-1],
            grid[1:, 1:],
            grid[:-1, :-1],
            grid[1:, 1:],
            grid[:-1, 1:],
        ),
        axis=2,
    )


def dedication():
    """Stroke alphabet in the plane of the frieze, read from the west."""
    strokes = {
        "A": "003860 1454",
        "U": "080110506168",
        "X": "0860 0068",
        "G": "67581807011050616333",
        "R": "00085867655404 3460",
        "N": "00086068",
        "D": "00084867615000",
        "S": "675818070514546361501001",
        "L": "080060",
        "P": "00085867655404",
        "T": "0868 3830",
        "I": "1858 3830 1050",
        "E": "68080060 0444",
        "C": "6758180701105061",
        "O": "185867615010010718",
        "M": "0008346860",
        "H": "0800 6860 0464",
    }
    # The text is small, so keep its strokes solid and omit hairline serifs.
    text = "AUX GRANDS HOMMES LA PATRIE RECONNAISSANTE"
    width = 0.814
    for i, letter in enumerate(text):
        for stroke in strokes.get(letter, "").split():
            path = np.asarray([int(c) for c in stroke]).reshape(-1, 2)
            xy = path * [-0.087, 0.105] + [(len(text) * 0.5 - i) * width - 0.13, 55.6]
            for a, b in itertools.pairwise(xy):
                d = b - a
                t = np.array([-d[1], d[0]]) * (0.040 / np.linalg.norm(d))
                yield np.c_[
                    np.array([a + t, b + t, b - t, a - t])[[0, 1, 2, 0, 2, 3]],
                    np.full(6, -50.97),
                ]


def refine(v, near, mesh, frame):
    from paris_monuments import SHIFT

    centre, axes = frame
    origin = centre + SHIFT[19]
    groups = defaultdict(list)

    def add(mat, p):
        groups[mat].append(np.asarray(p, dtype=float).reshape(-1, 3, 3))

    def patch(mat, p, q):
        add(mat, np.stack((p[:-1], q[:-1], q[1:], p[:-1], q[1:], p[1:]), axis=1))

    def quad(mat, *p):
        add(mat, np.asarray(p)[[0, 1, 2, 0, 2, 3]])

    def box(mat, x, y, z, w, h, d, angle=0):
        points = np.array(
            [
                [-1, -1, -1],
                [1, -1, -1],
                [1, -1, 1],
                [-1, -1, 1],
                [-1, 1, -1],
                [1, 1, -1],
                [1, 1, 1],
                [-1, 1, 1],
            ]
        ) * [w / 2, h / 2, d / 2]
        if angle:
            c, s = np.cos(angle), np.sin(angle)
            points[:, [0, 2]] = points[:, [0, 2]] @ np.array([[c, -s], [s, c]])
        points += [x, y, z]
        faces = np.array(
            [
                [0, 1, 2, 3],
                [7, 6, 5, 4],
                [4, 5, 1, 0],
                [5, 6, 2, 1],
                [6, 7, 3, 2],
                [7, 4, 0, 3],
            ]
        )
        add(mat, points[faces[:, [0, 1, 2, 0, 2, 3]]])

    def lathe(mat, x, z, levels, n, flute=0):
        t = np.linspace(0, np.pi * 2, n + 1)
        radii = 1 - flute * (np.arange(n + 1) % 2)
        circle = np.stack(
            (np.cos(t) * radii, np.zeros_like(t), np.sin(t) * radii), axis=1
        )
        rings = [circle * r + [x, y, z] for y, r in levels]
        for low, high in itertools.pairwise(rings):
            patch(mat, low, high)

    def column(x, z, y, h, r, front=False):
        # Shaft taper, torus, echinus, abacus and four projecting volutes.
        n = 16 if near else 8
        profile = (
            [
                (0.0, 1.21),
                (0.026, 1.21),
                (0.037, 1.05),
                (0.048, 1.08),
                (0.054, 1),
                (0.888, 0.849),
                (0.9, 0.96),
                (0.91, 0.9),
                (0.961, 1.25),
                (0.984, 1.28),
            ]
            if near
            else [(0, 1.1), (0.9, 0.86), (0.98, 1.22)]
        )
        lathe(
            CARVED,
            x,
            z,
            [(y + h * t, r * s) for t, s in profile],
            40 if near and front else n,
            0.043 if near and front else 0,
        )
        box(LIGHT, x, y + h * 0.988, z, r * 2.7, 0.028 * h, r * 2.7)
        if near:
            for a, b in ((1, 1), (-1, 1), (1, -1), (-1, -1)):
                lathe(
                    LIGHT,
                    x + a * 0.88 * r,
                    z + b * 0.88 * r,
                    [
                        (y + 0.91 * h, 0.15 * r),
                        (y + 0.958 * h, 0.38 * r),
                        (y + 0.973 * h, 0.32 * r),
                    ],
                    6,
                )

    def roof(x, z, w, d, base, top, transverse=False):
        def p(u, y, v):
            return [x + v, y, z - u] if transverse else [x + u, y, z + v]

        a, b = w / 2, d / 2
        for sign in (-1, 1):
            side = sign * a
            q = [p(0, top, -b), p(0, top, b), p(side, base, b), p(side, base, -b)]
            quad(SLATE, *(q if sign > 0 else q[::-1]))
        for side in (-b, b):
            q = [p(-a, base, side), p(0, top, side), p(a, base, side)]
            add(CARVED, q if side < 0 else q[::-1])

    # The axes and levels follow IGN MNT+MNH slices. The pediment is on
    # the west arm, not on the full-width box of the old representation.
    box(STONE, 0, 40.8, 10.6, 38.2, 23.4, 92.4)
    box(STONE, 0, 40.6, 11.0, 81.4, 23.6, 38.4)
    box(SHADE, 0, 30.88, 10.55, 39.1, 5.0, 93.1)
    box(SHADE, 0, 30.94, 11, 82.3, 4.76, 39.25)
    for s in (-1, 1):
        # The outer arms have shallow blind bays and a continuous frieze.
        for along in [-4, 3.55, 11.1, 18.65, 26.2]:
            box(CARVED, s * 40.82, 42.85, along, 0.62, 18.3, 1.59)
            if near:
                box(LIGHT, s * 40.87, 51.25, along, 0.94, 0.71, 2.38)
                box(SHADE, s * 40.84, 33.97, along, 0.92, 1.19, 2.12)
        for end in (-8.2, 30.2):
            for u in (21.5, 27.5, 33.5, 39.5):
                box(CARVED, u * s, 42.83, end, 1.16, 18.27, 0.64)
        for along in (-34.0, -27.0, -20.0, -13.0, 34.0, 41.0, 48.0, 55.0):
            box(CARVED, 19.12 * s, 42.81, along, 0.58, 18.35, 1.26)
        box(STONE, s * 21.55, 43.0, 49.75, 6.6, 27.5, 11.9)
        box(LIGHT, s * 21.55, 57.03, 49.75, 7.44, 0.71, 12.58)
        box(STONE, s * 19.45, 42.0, -25.0, 3.2, 21.5, 6.4)
        box(CARVED, s * 19.45, 53.01, -25.0, 3.8, 0.60, 7.2)
    for y, h, ex, mat in [
        (52.29, 0.49, 0.5, LIGHT),
        (53.21, 1.43, 0.17, CARVED),
        (54.14, 0.52, 0.69, LIGHT),
    ]:
        box(mat, 0, y, 10.75, 38.6 + ex, h, 92.7 + ex)
        box(mat, 0, y + 0.016, 11, 81.76 + ex, h + 0.018, 38.9 + ex)
    # Pitched roofs over all four arms, with parapets and triangular ends.
    box(SLATE, 0, 54.46, 10.92, 38.95, 0.27, 92.51)
    box(SLATE, 0, 54.49, 11, 82.12, 0.28, 38.97)
    box(CARVED, 0, 55.55, 10.88, 27.8, 4.09, 93.33)
    box(CARVED, 0, 55.38, 11.45, 81.83, 4.08, 27.9)
    roof(0, 10.91, 28.42, 93.49, 57.58, 64.14)
    roof(0, 11.45, 28.53, 81.95, 57.39, 63.9, True)
    for s in (-1, 1):
        for z in (-22.0, 43.5):
            box(LIGHT, s * 19.33, 55.68, z, 0.45, 2.47, 26.9)
        box(LIGHT, s * 40.92, 55.69, 11.12, 0.56, 2.49, 39.65)
        for z in (-8.27, 30.44):
            box(CARVED, s * 30.4, 55.55, z, 21.82, 2.44, 0.61)
        box(LIGHT, 0, 56.73, 11.45 + s * 14.14, 81.78, 0.53, 0.42)
        box(LIGHT, s * 14.1, 57.47, 10.91, 0.73, 0.47, 92.9)
    # East apse and low surrounding sanctuary.
    lathe(
        STONE,
        0,
        51.5,
        [(29, 10.1), (53.6, 10.1), (54, 10.6), (54.4, 10.6), (54.5, 0)],
        36 if near else 16,
    )

    # CMN measurements: 42 m wide portico, eleven risers, 22 columns.
    # Construct one staircase skin. Overlapping boxes leave two equal-depth
    # triangles at each nosing and a second landing under the last tread.
    w = 21.19
    for j in range(11):
        z = -57.6 + j * 0.61
        top = 31.7 + (j + 1) * 0.233
        low = top - 0.233 if j else 29
        quad(CARVED, (-w, low, z), (-w, top, z), (w, top, z), (w, low, z))
        quad(LIGHT, (-w, top, z), (-w, top, z + 0.61), (w, top, z + 0.61), (w, top, z))
        for x in (-w, w):
            points = [(x, 29, z), (x, top, z), (x, top, z + 0.61), (x, 29, z + 0.61)]
            quad(CARVED, *(points if x > 0 else points[::-1]))
    box(CARVED, 0, 31.43, -42.97, 42, 5.666, 15.84)
    for z in (-49.05, -43.32, -37.59):
        for x in (-18.35, -11.01, -3.67, 3.67, 11.01, 18.35):
            column(x, z, 34.26, 20, 1, True)
    for x in (-18.35, 18.35):
        for z in (-46.18, -40.46):
            column(x, z, 34.26, 20, 1, True)
    for x in (-11.01, 0, 11.01):
        w = 4.5 if x else 6
        box(SHADE, x, 41.9, -35.89, w + 1.6, 15.7, 0.65)
        box(BRONZE, x, 40.38, -36.29, w, 12.23, 0.25)
        box(LIGHT, x, 49.85, -36.04, w + 2.42, 0.88, 1.08)
        if near:
            for k in (-1, 1):
                for h in range(4):
                    box(
                        DARK,
                        x + k * w * 0.24,
                        35.81 + h * 3.03,
                        -36.45,
                        w * 0.413,
                        2.54,
                        0.14,
                    )
    box(CARVED, 0, 54.7, -42.8, 41.24, 0.97, 15.6)
    box(STONE, 0, 55.98, -42.75, 41.44, 1.7, 16.3)
    box(LIGHT, 0, 57.14, -42.87, 42.04, 0.74, 16.8)
    box(LIGHT, 0, 55.23, -42.91, 41.82, 0.22, 16.47)
    roof(0, -43.015, 41.47, 15.21, 57.47, 64.21)
    add(CARVED, pediment(near))
    if near:
        for glyph in dedication():
            add(DARK, glyph)
        for x in np.linspace(-20.45, 20.45, 65):
            box(LIGHT, x, 56.96, -51.28, 0.33, 0.41, 0.42)
    # Return the two projecting cornices through a single stepped profile.
    for sign in (-1, 1):
        ends = np.array([(0, 64.19, -50.44), (sign * 20.8, 57.44, -50.44)])
        if sign < 0:
            ends = ends[::-1]
        run = [
            (-0.21, 0),
            (-0.21, 0.93),
            (0.22, 0.93),
            (0.22, 1.30),
            (0.65, 1.30),
            (0.65, 0),
        ]
        for j, ((h, d), (h2, d2)) in enumerate(itertools.pairwise(run)):
            patch(CARVED if j < 2 else LIGHT, ends + [0, h, -d], ends + [0, h2, -d2])

    # The radial profiles have their centre at (0,11.45), not at the
    # origin of the cadastral footprint. The two rings remain concentric.
    Z = 11.45
    n = 96 if near else 48

    def drum(mat, *profile):
        lathe(mat, 0, Z, profile, n)

    def radial(mat, t, r, y, w, h, d):
        box(mat, r * np.sin(t), y, Z + r * np.cos(t), w, h, d, t)

    def arcade(t, r, y, w, h):
        # The jambs run radially so the dark opening sits behind its moulding.
        co, si = np.cos(t), np.sin(t)

        def local(u, h, r):
            return np.stack((co * u + si * r, h, Z - si * u + co * r), axis=-1)

        a = np.linspace(0, np.pi, 13 if near else 7)

        def contour(rad, off):
            u = np.r_[rad, rad * np.cos(a), -rad]
            b = np.r_[y, y + h + rad * np.sin(a), y]
            return local(u, b, r + off)

        opening = contour(w, 0.058)
        patch(GLASS, opening, local(np.zeros(len(opening)), opening[:, 1], r + 0.058))
        patch(LIGHT, contour(w, 0.24), contour(w + 0.18, 0.24))
        patch(SHADE, opening, contour(w, 0.24))
        patch(CARVED, contour(w + 0.18, 0.24), contour(w + 0.18, -0.21))
        if near:
            radial(CARVED, t, r + 0.15, y + h * 0.5, 0.135, h, 0.13)
            radial(LIGHT, t, r + 0.14, y + h, 2 * w, 0.16, 0.15)

    drum(
        STONE,
        (53.4, 17.92),
        (64.55, 17.92),
        (64.62, 18.3),
        (65.11, 18.3),
        (65.12, 17.4),
        (66.08, 17.4),
        (66.09, 12.84),
    )
    drum(SHADE, (65.96, 12.84), (80.33, 12.84))
    for j in range(32):
        t = np.pi * j / 16
        column(16.05 * np.sin(t), Z + 16.05 * np.cos(t), 66.07, 14.18, 0.698)
        if near:
            radial(LIGHT, t, 12.92, 73.19, 0.60, 13.88, 0.41)
            arcade(t + np.pi / 32, 12.86, 67.1, 0.78, 9.23)
    drum(
        CARVED,
        (80.14, 12.80),
        (80.16, 17.28),
        (81.09, 17.28),
        (81.15, 17.06),
        (82.12, 17.06),
        (82.35, 17.79),
        (82.77, 17.79),
        (82.84, 16.98),
        (83.42, 16.98),
        (83.43, 12.67),
    )
    drum(
        LIGHT,
        (84.25, 16.6),
        (84.25, 17.08),
        (84.57, 17.08),
        (84.57, 16.6),
        (84.25, 16.6),
    )
    for j in range(32 if not near else 160):
        t = np.pi * 2 * j / (32 if not near else 160)
        pier = not near or j % 5 == 0
        radial(
            CARVED,
            t,
            16.83,
            83.82,
            0.54 if pier else 0.16,
            0.94,
            0.46 if pier else 0.20,
        )
    # Attic with arched lights behind the open parapet.
    drum(
        STONE,
        (83.36, 12.68),
        (88.1, 12.68),
        (88.28, 13.06),
        (88.89, 13.06),
        (89.1, 12.93),
    )
    for j in range(16):
        t = (j + 0.5) * np.pi / 8
        arcade(t, 12.73, 84.07, 0.91, 2.4)
        radial(CARVED, t + np.pi / 16, 12.79, 85.79, 0.93, 4.59, 0.48)
    # Fit the lead covering with a continuous meridian. The MNS gives
    # radii 12.5, 9.5, 6.5 and 4.5 m at 91.4, 99.6, 103.3 and 105.7 m.
    meridian = [
        (89.02, 12.97),
        (90.5, 12.76),
        (92.2, 12.27),
        (94.6, 11.54),
        (96.68, 10.87),
        (98.4, 10.13),
        (99.64, 9.43),
        (101.09, 8.48),
        (102.29, 7.46),
        (103.3, 6.45),
        (104.14, 5.41),
        (105.12, 3.98),
        (105.48, 3.23),
    ]
    drum(LEAD, *meridian)
    for t in np.arange(16) * np.pi / 8:
        # Continuous extruded seams, no overlapping gilded rods.
        y, r = np.array(meridian).T
        c, s = np.cos(t), np.sin(t)

        def seam(dr, du, c=c, s=s, r=r, y=y):
            return np.stack(
                (c * (r + dr) - s * du, y, Z + s * (r + dr) + c * du), axis=1
            )

        patch(RIB, seam(-0.09, -0.16), seam(0.12, -0.06))
        patch(RIB, seam(0.12, -0.06), seam(0.12, 0.06))
        patch(RIB, seam(0.12, 0.06), seam(-0.09, 0.16))
    # Lantern with a windowed core and a small cross, not a closed spire.
    drum(
        CARVED,
        (105.17, 3.86),
        (105.73, 3.86),
        (106.04, 3.18),
        (106.85, 3.18),
        (106.86, 2.19),
    )
    drum(GLASS, (106.78, 2.2), (112.67, 2.2))
    for j in range(8):
        t = np.pi * j / 4
        lathe(
            LIGHT,
            2.77 * np.sin(t),
            Z + 2.77 * np.cos(t),
            [
                (106.83, 0.41),
                (107.18, 0.41),
                (107.22, 0.29),
                (112.05, 0.26),
                (112.32, 0.42),
                (112.57, 0.43),
            ],
            10 if near else 6,
        )
    drum(
        CARVED,
        (112.37, 2.16),
        (112.4, 3.31),
        (112.73, 3.31),
        (113.08, 3.62),
        (113.31, 3.6),
        (113.32, 2.81),
    )
    drum(
        LEAD,
        (113.23, 2.93),
        (114.0, 2.83),
        (114.9, 2.34),
        (115.51, 1.63),
        (115.99, 0.64),
        (116.17, 0),
    )
    lathe(GILT, 0, Z, [(116.04, 0.42), (116.4, 0.51), (116.84, 0.18)], 12)
    box(BRONZE, 0, 118.58, Z, 0.28, 3.98, 0.28)
    box(BRONZE, 0, 119.34, Z, 2.43, 0.27, 0.25)
    result = []
    for (kind, style, color), parts in groups.items():
        p = np.concatenate(parts).reshape(-1, 3)
        p[:, [0, 2]] = p[:, [0, 2]] @ axes.T + origin
        result.append(mesh(p, kind, list(bytes.fromhex(color)), params=style))
    return np.concatenate(result)
