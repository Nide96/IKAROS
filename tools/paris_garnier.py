"""Palais Garnier, in metres above the Paris map's Seine.

The MNT + MNH roof sections and the orthophoto determine the stage house,
rotundas and auditorium. The south elevation uses the permanent facade,
not the scaffolding visible in front of it in the aerial survey. Ornament
and allegorical figures are original stylisations, not photogrammetry.
"""

import itertools
from collections import defaultdict
from math import cos, pi, sin

import mapbox_earcut
import numpy as np
import shapely as sh

LIMESTONE = 21, 0, "d7c6a9"
TRIM = 21, 5, "efdfc3"
SAND = 21, 5, "b69f81"
MARBLE = 21, 6, "a66753"
ROOF = 22, 1, "697787"
COPPER = 22, 3, "79a395"
RIB = 22, 3, "557e78"
PATINA = 8, 3, "49776f"
BRONZE = 8, 3, "66513a"
IRON = 8, 6, "353537"
DARK = 8, 6, "231e1e"
WINDOW = 19, 2, "37434d"
GILT = 18, 4, "d9aa48"
SHINE = 18, 4, "ffe499"
STEP = 23, 5, "d8ccba"


def refine(v, near, mesh, frame):
    # The old source has its stage over the northern service block. Keep
    # the surveyed local frame but rebuild both LODs, rather than layering
    # the new loggia on top of intersecting walls and freestanding trim.
    centre, axes = frame
    groups = defaultdict(list)

    def put(mat, points):
        groups[mat].append(np.asarray(points, dtype=float).reshape(-1, 3, 3))

    def quad(mat, a, b, c, d):
        put(mat, [a, b, c, a, c, d])

    def bridge(mat, a, b):
        put(mat, np.stack((a[:-1], a[1:], b[1:], a[:-1], b[1:], b[:-1]), axis=1))

    def box(mat, x, z, w, d, y0, y1):
        a, b = x - w * 0.5, x + w * 0.5
        l, h = z - d * 0.5, z + d * 0.5
        corners = np.array(
            [
                [a, y0, l],
                [b, y0, l],
                [b, y0, h],
                [a, y0, h],
                [a, y1, l],
                [b, y1, l],
                [b, y1, h],
                [a, y1, h],
            ]
        )
        faces = [
            [0, 1, 2, 3],
            [7, 6, 5, 4],
            [1, 0, 4, 5],
            [2, 1, 5, 6],
            [3, 2, 6, 7],
            [0, 3, 7, 4],
        ]
        put(mat, corners[np.asarray(faces)[:, [0, 1, 2, 0, 2, 3]]])

    def lathe(x, z, sections, sides):
        t = np.linspace(0, 2 * pi, sides + 1)
        ring = np.column_stack((np.sin(t), np.zeros_like(t), np.cos(t)))
        previous = None
        for y, r, mat in sections:
            line = [x, y, z] + r * ring
            if previous is not None:
                bridge(mat, previous, line)
            previous = line

    def link(mat, a, b, r, top=None, n=6):
        a, b = np.array(a, dtype=float), np.array(b, dtype=float)
        axis = (b - a) / np.linalg.norm(b - a)
        ex = np.cross(axis, [1, 0, 0] if abs(axis[0]) < 0.9 else [0, 1, 0])
        ex /= np.linalg.norm(ex)
        ey = np.cross(axis, ex)
        t = np.linspace(0, 2 * pi, n + 1)[:, None]
        radial = np.cos(t) * ex + np.sin(t) * ey
        bridge(mat, a + r * radial, b + (top if top is not None else r) * radial)

    def panel(mat, x, y, z, width, height):
        a, b = x - width * 0.5, x + width * 0.5
        quad(mat, [a, y, z], [b, y, z], [b, y + height, z], [a, y + height, z])

    def roundel(mat, x, y, z, r, inner=0, steps=18):
        theta = np.linspace(0, 2 * pi, steps + 1)
        arc = np.column_stack([np.cos(theta), np.sin(theta), np.zeros_like(theta)])
        bridge(mat, [x, y, z] + arc * r, [x, y, z] + arc * inner)

    def facade_openings(side, positions, edge, runs):
        # Repeated windows and projecting sills on the wings and north wall.
        for u in positions:
            for y, h, w in runs:

                def pt(b, c, d, u=u):
                    return (
                        [u + b, c, edge - d]
                        if side == 0
                        else [side * (edge + d), c, u + side * b]
                    )

                a, b = -w / 2, w / 2
                quad(
                    WINDOW,
                    pt(a, y, 0.075),
                    pt(a, y + h, 0.075),
                    pt(b, y + h, 0.075),
                    pt(b, y, 0.075),
                )
                if near:
                    for m, lo, hi in [(TRIM, y - 0.22, y), (SAND, y + h, y + h + 0.28)]:
                        if side == 0:
                            box(m, u, edge - 0.16, w + 0.62, 0.54, lo, hi)
                        else:
                            box(m, side * (edge + 0.16), u, 0.54, w + 0.62, lo, hi)
                    quad(
                        BRONZE,
                        pt(-0.06, y, 0.14),
                        pt(-0.06, y + h, 0.14),
                        pt(0.06, y + h, 0.14),
                        pt(0.06, y, 0.14),
                    )

    def figures(x, z, y, h, metal, sign=1, arms=False):
        # Drapery, bust and head. Keep the same outline on the skyline LOD.
        sides = 7 if near else 5
        silhouette = [
            (0, 0.17),
            (0.40, 0.125),
            (0.54, 0.075),
            (0.74, 0.132),
            (0.80, 0.048),
            (0.87, 0.074),
            (0.935, 0.064),
            (0.96, 0),
        ]
        if not near:
            silhouette = [
                (0, 0.17),
                (0.48, 0.092),
                (0.75, 0.125),
                (0.92, 0.064),
                (0.96, 0),
            ]
        lathe(x, z, [(y + u * h, r * h, metal) for u, r in silhouette], sides)
        if arms:
            for s in (-1, 1):
                wrist = 1.04 if sign == s else 0.61
                link(
                    metal,
                    [x + s * h * 0.09, y + 0.74 * h, z],
                    [x + s * h * 0.23, y + wrist * h, z + h * 0.075],
                    0.052 * h,
                    0.031 * h,
                    sides,
                )

    def wings(x, z, y, h, metal):
        for s in (-1, 1):
            # Sweep a folded wing from each shoulder to an upturned tip.
            outline = np.array(
                [
                    [x + s * h * u, y + h * t, z - h * v]
                    for u, t, v in [
                        (0, 0.62, 0.06),
                        (0.29, 0.83, 0.03),
                        (0.51, 1.33, 0.16),
                        (0.18, 1.02, 0.16),
                        (0.035, 0.83, 0.07),
                    ]
                ]
            )
            keel = np.array([x + s * h * 0.24, y + 0.93 * h, z + 0.03 * h])
            for i in range(len(outline)):
                put(metal, [keel, outline[i - 1], outline[i]][::s])
            if near:
                for u, d in [(0, 0.01), (0.052, 0.09), (0.092, 0.18)]:
                    link(
                        metal,
                        [x + s * h * 0.21, y + 0.88 * h, z + 0.018 * h],
                        [
                            x + s * h * (0.51 - u),
                            y + h * (1.33 - d),
                            z - h * (0.16 - d * 0.45),
                        ],
                        h * 0.029,
                        h * 0.008,
                        5,
                    )

    # The seven approach arches and the columns share a single bay grid.
    # A vault is cut through each bay, not painted on a solid wall.
    pitch = 7.49
    face = 71.75
    front = 65.56
    radius = 2.32
    spring = 15.53
    deck = 10.63
    shoulder = 18.62
    box(LIMESTONE, 0, 31.43, 55.8, 68.26, 6.52, 37.28)
    box(STEP, 0, 68.83, 56.15, 7.44, 8.29, deck)
    for k in range(7):
        box(
            STEP,
            0,
            72.51 + 0.50 * k,
            56.34 + 0.22 * k,
            0.515,
            8.49 + 0.04 * k,
            10.43 - 0.205 * k,
        )

    for i in range(-3, 4):
        x = i * pitch
        theta = np.linspace(0, pi, 17 if near else 7)

        def arc(r, z, x=x, theta=theta):
            return np.column_stack(
                (
                    x + r * np.cos(theta),
                    spring + r * np.sin(theta),
                    np.full_like(theta, z),
                )
            )

        curve = arc(radius, face)
        back = arc(radius, front - 0.04)
        bridge(SAND, curve, back)
        level = curve.copy()
        level[:, 1] = shoulder
        bridge(LIMESTONE, level, curve)
        # Recessed gate at the far end of each passage.
        panel(DARK, x, deck, front + 0.045, radius * 2 + 0.10, spring - deck + 0.04)
        roundel(DARK, x, spring, front + 0.067, radius + 0.03, steps=20 if near else 10)
        if near:
            for u in np.linspace(-1.95, 1.95, 9):
                top = spring + np.sqrt(radius**2 - u**2)
                box(BRONZE, x + u, front + 0.14, 0.105, 0.115, deck + 0.01, top)
            for y in [12.13, 15.46]:
                box(BRONZE, x, front + 0.216, 4.62, 0.12, y, y + 0.12)
            bridge(TRIM, arc(radius + 0.43, face + 0.23), curve)
            bridge(
                SAND, arc(radius + 0.43, face - 0.04), arc(radius + 0.43, face + 0.23)
            )
            for phi in np.linspace(0.21, pi - 0.21, 13):
                link(
                    SAND,
                    [x + radius * cos(phi), spring + radius * sin(phi), face + 0.025],
                    [x + 2.75 * cos(phi), spring + 2.75 * sin(phi), face + 0.25],
                    0.032,
                    n=4,
                )
            box(TRIM, x, face + 0.15, 0.48, 0.58, 17.78, 18.55)
    for i in range(8):
        x = (i - 3.5) * pitch
        box(
            LIMESTONE,
            x,
            (face + front) / 2 - 0.062,
            pitch - 2 * radius,
            face - front + 0.124,
            deck - 0.10,
            shoulder,
        )
        if near:
            box(TRIM, x, face - 0.07, 2.95, 0.81, deck - 0.04, 11.44)
            box(SAND, x, face, 2.84, 0.76, 15.27, 15.75)
            if i in (0, 1, 6, 7):
                box(TRIM, x, face + 0.35, 2.9, 1.46, 10.61, 11.71)
                figures(x, face + 0.73, 11.69, 5.51, TRIM, arms=True)
                wings(x, face + 0.73, 11.69, 4.68, TRIM)
            else:
                roundel(SAND, x, 17.24, face + 0.10, 0.94)
                roundel(TRIM, x, 17.24, face + 0.17, 1.02, 0.74)
                roundel(BRONZE, x, 17.24, face + 0.21, 0.58)

    # Central loggia, with a walkable balcony behind the balustrade.
    box(SAND, 0, 68.71, 56.11, 7.52, 18.58, 18.92)
    box(TRIM, 0, 68.78, 56.39, 7.72, 18.91, 19.41)
    box(LIMESTONE, 0, 68.62, 55.84, 7.63, 30.99, 32.87)
    box(TRIM, 0, 68.58, 56.44, 7.86, 30.68, 31.29)
    box(SAND, 0, 68.07, 55.61, 7.88, 32.78, 37.03)
    box(TRIM, 0, 68.72, 56.32, 7.95, 36.98, 37.70)
    for i in range(-3, 4):
        x = i * pitch
        panel(WINDOW, x, 19.47, front + 0.11, 4.14, 7.17)
        panel(SAND, x, 26.75, front + 0.074, 5.38, 4.08)
        roundel(DARK, x, 28.59, front + 0.17, 1.33, steps=24 if near else 10)
        roundel(TRIM, x, 28.59, front + 0.23, 1.44, 1.27, 24 if near else 10)
        if near:
            box(IRON, x, front + 0.18, 4.22, 0.19, 25.61, 25.83)
            box(IRON, x, front + 0.191, 0.13, 0.20, 19.37, 26.62)
            box(TRIM, x, front + 0.42, 5.63, 0.93, 26.65, 26.96)
            # Niches carry a small bronze bust against a dark background.
            box(SAND, x, front + 0.35, 1.35, 0.61, 27.23, 27.50)
            lathe(
                x,
                front + 0.51,
                [
                    (27.47, 0.36, BRONZE),
                    (27.83, 0.56, GILT),
                    (28.11, 0.61, BRONZE),
                    (28.44, 0.28, GILT),
                    (28.82, 0.385, GILT),
                    (29.08, 0.29, GILT),
                    (29.19, 0, GILT),
                ],
                9,
            )
            for side in (-1, 1):
                lathe(
                    x + side * 2.39,
                    front + 0.50,
                    [
                        (19.40, 0.34, TRIM),
                        (20.07, 0.33, TRIM),
                        (20.26, 0.26, GILT),
                        (26.11, 0.22, MARBLE),
                        (26.42, 0.37, GILT),
                        (26.68, 0.37, SHINE),
                    ],
                    8,
                )
            for offset in np.linspace(-1.80, 1.80, 9):
                lathe(
                    x + offset,
                    72.06,
                    [
                        (19.38, 0.14, TRIM),
                        (19.83, 0.127, TRIM),
                        (20.20, 0.076, TRIM),
                        (20.38, 0.12, TRIM),
                    ],
                    5,
                )
        box(TRIM, x, 72.035, 4.65, 0.43, 20.32, 20.56)
        for side in (-1, 1):
            box(LIMESTONE, x + side * 2.26, 72.018, 0.46, 0.58, 19.38, 20.62)
    for i in range(8):
        for side in (-1, 1):
            x = (i - 3.5) * pitch + side * 0.813
            z = 71.16 if 2 <= i <= 5 else 71.48
            if near:
                box(TRIM, x, z, 1.54, 1.62, 19.37, 20.14)
                lathe(
                    x,
                    z,
                    [
                        (20.10, 0.77, SAND),
                        (20.43, 0.77, TRIM),
                        (20.74, 0.637, TRIM),
                        (20.88, 0.678, GILT),
                        (20.99, 0.60, TRIM),
                        (29.50, 0.52, LIMESTONE),
                        (29.66, 0.61, TRIM),
                        (29.78, 0.57, GILT),
                        (30.36, 0.74, TRIM),
                        (30.48, 0.77, TRIM),
                    ],
                    12,
                )
                for a in np.arange(6) * pi / 3:
                    link(
                        SAND,
                        [x + 0.546 * sin(a), 29.73, z + 0.546 * cos(a)],
                        [x + 0.737 * sin(a), 30.33, z + 0.737 * cos(a)],
                        0.096,
                        0.158,
                        n=5,
                    )
                box(TRIM, x, z, 1.56, 1.56, 30.45, 30.76)
            else:
                link(TRIM, [x, 19.35, z], [x, 30.82, z], 0.64, 0.52, 7)

    # Dark stone inscriptions set into the entablature, gilt swags above.
    panel(BRONZE, 0, 31.38, 72.43, 33.20, 1.33)
    if near:
        inscription(put, "ACADEMIE NATIONALE DE MUSIQUE", 0, 32.03, 72.506, 19.4)
    for i in range(-2, 3):
        x = i * pitch
        roundel(SAND, x, 34.87, 72.065, 0.97)
        roundel(GILT, x, 34.87, 72.11, 0.81, 0.62)
        if near:
            for s in (-1, 1):
                nodes = [
                    (x + s * u, y, 72.24)
                    for u, y in [
                        (0.10, 33.69),
                        (0.94, 33.85),
                        (1.6, 34.31),
                        (2.14, 35.42),
                        (2.85, 35.77),
                    ]
                ]
                for a, b in itertools.pairwise(nodes):
                    link(GILT, a, b, 0.149)
    for s in (-1, 1):
        for j in [3.745, 11.235]:
            box(TRIM, j * s, 72.23, 1.98, 0.77, 32.94, 33.5)
            figures(j * s, 72.42, 33.42, 3.28, TRIM, s, near)
        x = s * 22.48
        box(LIMESTONE, x, 72.17, 11.76, 0.66, 32.67, 37.19)
        panel(BRONZE, x, 31.32, 72.51, 9.5, 1.48)
        if near:
            inscription(
                put,
                "CHOREGRAPHIE" if s < 0 else "POESIE LYRIQUE",
                x,
                32.01,
                72.57,
                6.82,
            )
        a = np.linspace(0.56, pi - 0.56, 31 if near else 9)

        def vault(rad, z, x=x, a=a):
            return np.column_stack(
                (x + rad * np.cos(a), 29.17 + rad * np.sin(a), np.full_like(a, z))
            )

        rim = vault(6.88, 73.43)
        base = vault(6.88, 72.60)
        field = base.copy()
        field[:, 1] = 32.64
        bridge(SAND, base, field)
        bridge(ROOF, base, rim)
        bridge(TRIM, vault(7.28, 73.48), rim)
        bridge(TRIM, vault(7.28, 72.36), vault(7.28, 73.48))
        box(TRIM, x, 72.44, 12.41, 2.01, 32.46, 32.94)
        if near:
            for u in range(-2, 3):
                figures(x + 1.23 * u, 72.96, 32.78, 2.59 - abs(u) * 0.61, TRIM, s, True)
            roundel(TRIM, x, 34.37, 73.35, 0.88, 0.67)
            box(BRONZE, x, 72.66, 0.89, 1.21, 36.06, 36.87)

    # Parcels on the east and west. The paired circular pavilions flank
    # the auditorium, not the opera's southern entrance.
    for sign in (-1, 1):
        box(LIMESTONE, sign * 27.84, 68.32, 0.54, 6.43, deck - 0.12, 18.86)
        x = sign * 30.7
        box(LIMESTONE, x, 32.7, 6.2, 68.5, 6.62, 32.4)
        box(ROOF, x, 32.8, 6.34, 69.10, 32.38, 32.98)
        box(LIMESTONE, x, 68.55, 5.37, 6.18, 7.01, 32.53)
        box(TRIM, x, 68.44, 5.69, 7.16, 31.22, 32.57)
        box(TRIM, x, 68.46, 6.14, 7.43, 19.05, 19.54)
        panel(WINDOW, x, 11.14, 71.79, 3.17, 6.75)
        panel(WINDOW, x, 20.24, 71.81, 3.18, 7.94)
        if near:
            roundel(BRONZE, x, 29.24, 71.84, 1.03)
            roundel(GILT, x, 29.24, 71.92, 0.94, 0.71)
            for s in (-1, 1):
                box(TRIM, x + s * 1.98, 71.82, 0.43, 0.63, 19.55, 31.34)
        for y in (18.94, 30.36):
            box(TRIM, sign * 33.74, 32.3, 0.73, 68.96, y, y + 0.49)
        facade_openings(
            sign, range(26, 66, 5), 33.8, [(11.78, 5.87, 2.6), (20.58, 7.1, 2.58)]
        )
        # Long eaves above the side galleries.
        for y in (34.25, 36.34):
            box(TRIM, sign * 27.86, 31.52, 0.68, 69.25, y, y + 0.38)
        facade_openings(sign, range(25, 65, 4), 27.9, [(33.52, 2.56, 1.49)])
        box(LIMESTONE, sign * 36.76, 5.68, 14.18, 31.72, 6.86, 32.12)
        box(ROOF, sign * 36.86, 5.68, 14.22, 31.86, 32.04, 32.61)
        facade_openings(
            sign,
            [-7.4, -3.3, 15.7, 19.23],
            43.85,
            [(12.38, 5.67, 2.29), (20.1, 6.98, 2.39)],
        )
        round_pavilion(sign, lathe, link, quad, near)
    # The large stage gable is immediately behind the auditorium. Its
    # former displacement by ~30 m left a false valley in the skyline.
    stage(box, quad, put, link, facade_openings, figures, wings, near)
    auditorium(box, lathe, bridge, link, quad, near)
    flambeaux(box, lathe, figures, wings, bridge, near)

    # Casting positions to float32 before computing normals keeps the
    # contact faces and display faces on precisely the same planes.
    parts = []
    for (kind, style, tint), raw in groups.items():
        p = np.concatenate(raw).reshape(-1, 3)
        p[:, [0, 2]] = p[:, [0, 2]] @ axes.T + centre
        parts.append(mesh(p, kind, list(bytes.fromhex(tint)), params=style))
    return np.concatenate(parts)


def round_pavilion(sign, lathe, link, quad, near):
    x, z = sign * 41.51, 5.75
    n = 48 if near else 24
    lathe(
        x,
        z,
        [
            (6.88, 8.35, LIMESTONE),
            (18.12, 8.35, LIMESTONE),
            (18.31, 8.76, TRIM),
            (18.94, 8.76, TRIM),
            (19.11, 8.27, SAND),
            (30.64, 8.27, LIMESTONE),
            (31.08, 8.74, TRIM),
            (32.11, 8.74, TRIM),
            (32.43, 8.11, TRIM),
            (35.17, 8.06, SAND),
            (35.45, 8.72, TRIM),
            (36.08, 8.72, COPPER),
            (38.33, 7.23, COPPER),
            (40.73, 5.05, COPPER),
            (42.42, 2.77, COPPER),
            (42.54, 1.82, RIB),
            (44.46, 1.67, COPPER),
            (45.31, 0, RIB),
        ],
        n,
    )
    for i in range(-4, 5):
        a = sign * pi / 2 + i * pi / 8

        def p(u, y, r, a=a):
            return [x + u * cos(a) + r * sin(a), y, z + r * cos(a) - u * sin(a)]

        for low, top in [(10.58, 16.98), (20.58, 28.82)]:
            quad(
                WINDOW,
                p(-1, low, 8.44),
                p(1, low, 8.44),
                p(1, top, 8.44),
                p(-1, top, 8.44),
            )
        if near:
            a += pi / 16
            u, v = x + sin(a) * 8.34, z + cos(a) * 8.34
            link(TRIM, [u, 19.02, v], [u, 30.97, v], 0.38, 0.29, 7)
            link(TRIM, [u, 30.33, v], [u, 30.93, v], 0.36, 0.51, 7)
            trace = [
                p(0, y, r + 0.045)
                for y, r in [(36.08, 8.72), (38.33, 7.23), (40.73, 5.05), (42.42, 2.77)]
            ]
            for a0, b in itertools.pairwise(trace):
                link(RIB, a0, b, 0.119, n=5)


def stage(box, quad, put, link, openings, figures, wings, near):
    # North service block, paired rear projections and theatre workshops.
    box(LIMESTONE, 0, -55.03, 56.99, 20.86, 5.98, 32.11)
    box(ROOF, 0, -55.19, 57.22, 21.10, 32.07, 33.78)
    openings(
        0,
        [-5, 0, 5],
        -65.46,
        [(10.96, 4.92, 2.21), (18.28, 5.75, 2.29), (25.41, 4.15, 2.11)],
    )
    for s in (-1, 1):
        x = s * 16.31
        box(LIMESTONE, x, -70.25, 14.82, 10.26, 5.62, 31.72)
        box(ROOF, x, -70.34, 15.10, 10.39, 31.62, 33.65)
        openings(
            0,
            [x + i for i in (-4.65, 0, 4.65)],
            -75.38,
            [(10.51, 5.3, 2.42), (18.08, 5.8, 2.42), (25.77, 3.54, 2.38)],
        )
        box(LIMESTONE, s * 27.68, -47.47, 11.02, 19.42, 6.45, 32.85)
        box(ROOF, s * 27.82, -47.56, 11.23, 19.58, 32.77, 34.60)
        box(LIMESTONE, s * 19.89, -50.41, 16.46, 10.36, 33.72, 38.39)
        box(ROOF, s * 19.82, -50.36, 16.76, 10.88, 38.29, 39.70)
        box(LIMESTONE, s * 28.77, -24.03, 14.38, 27.54, 6.46, 37.97)
        box(ROOF, s * 29.12, -24.49, 14.12, 28.53, 37.95, 39.45)
        openings(
            s,
            range(-34, -11, 5),
            35.96,
            [(12.14, 5.6, 2.38), (22.46, 7.61, 2.49), (32.45, 3.61, 1.87)],
        )
        openings(
            s,
            range(-54, -40, 5),
            33.19,
            [(10.37, 5.7, 2.51), (18.62, 6.1, 2.55), (26.42, 3.48, 1.87)],
        )

    # Ridge sections measured perpendicular to the long axis.
    box(LIMESTONE, 0, -25.99, 56.28, 39.36, 6.28, 57.93)
    box(SAND, 0, -26.07, 57.56, 40.13, 55.98, 56.91)
    box(TRIM, 0, -26.06, 58.81, 40.31, 57.45, 58.56)
    box(LIMESTONE, 0, -4.43, 54.32, 4.70, 6.76, 39.51)
    for s in (-1, 1):
        x = s * 28.91
        a, b, c, d = (
            (x, 58.31, -46.05),
            (x, 58.31, -6.12),
            (0, 71.18, -6.12),
            (0, 71.18, -46.05),
        )
        quad(ROOF, *((b, a, d, c) if s == 1 else (a, b, c, d)))
        for z, side in [(-46.05, -1), (-6.12, 1)]:
            t = np.array([[0, 58.37, z], [x, 58.37, z], [0, 71.18, z]])
            put(LIMESTONE, t[:: s * side])
            link(TRIM, [x, 58.55, z], [0, 71.46, z], 0.55, n=8)
            link(SAND, [x * 0.94, 58.43, z], [0, 70.47, z], 0.25, n=7)
        openings(s, [-42, -36, -30, -24, -18, -12], 28.14, [(42.36, 9.42, 2.05)])
        for u in (26, 19.5, 13, 6.5):
            box(TRIM, s * u, -6.28, 0.97, 0.72, 39.63, 56.12)
        if near:
            for t in (4.0, 12.8, 21.6):
                xx = s * t
                y = 71.18 - t * 0.4452
                for z in np.arange(-43.8, -9.6, 4):
                    quad(
                        WINDOW,
                        [xx - s * 0.66, y + 0.391, z - s * 1.42],
                        [xx - s * 0.66, y + 0.391, z + s * 1.42],
                        [xx + s * 0.66, y - 0.196, z + s * 1.42],
                        [xx + s * 0.66, y - 0.196, z - s * 1.42],
                    )
            for t in (2, 7, 10, 16, 19, 24):
                y = 71.18 - t * 0.4452
                link(
                    RIB, [s * t, y + 0.06, -45.62], [s * t, y + 0.06, -6.45], 0.081, n=5
                )
        box(SAND, s * 25.90, -6.92, 3.69, 3.71, 58.30, 60.73)
        figures(s * 25.91, -6.69, 60.61, 3.9, PATINA, s, True)
        wings(s * 25.91, -6.69, 60.61, 3.2, PATINA)
    link(IRON, [0, 71.19, -46.11], [0, 71.19, -6.05], 0.41, n=8)
    # Apollo raises his lyre above the crest. Flanking muses sit lower.
    box(BRONZE, 0, -7.11, 5.8, 3.06, 70.01, 72.25)
    figures(0, -7.04, 72.22, 6.07, PATINA, 1, True)
    for s in (-1, 1):
        figures(s * 1.95, -7.25, 72.19, 3.59, PATINA, s, True)
        link(GILT, [s * 0.34, 78.01, -6.62], [s * 0.86, 80.14, -6.62], 0.113, 0.161, 6)
    link(GILT, [-0.76, 79.67, -6.62], [0.76, 79.67, -6.62], 0.111, n=6)
    link(GILT, [-0.36, 78.08, -6.62], [0.36, 78.08, -6.62], 0.156, n=6)


def auditorium(box, lathe, bridge, link, quad, near):
    # Main hipped roofs and the glazed roof of the staircase.
    box(ROOF, 0, 31.39, 55.94, 68.73, 37.26, 38.41)
    box(ROOF, 0, 60.66, 47.91, 7.34, 38.3, 39.67)
    for s in (-1, 1):
        box(ROOF, s * 24.04, 30.25, 6.71, 63.26, 38.25, 39.84)
        if near:
            for z in np.arange(2, 59, 5.6):
                box(WINDOW, s * 24.01, z, 2.72, 1.92, 39.81, 40.11)
        a, b, c, d = (
            [0, 43.48, 22],
            [0, 43.48, 42],
            [s * 11.54, 38.34, 42],
            [s * 11.54, 38.34, 22],
        )
        quad(WINDOW, *((a, b, c, d) if s > 0 else (b, a, d, c)))
        for z in range(23, 43, 2):
            link(IRON, [0, 43.56, z], [s * 11.43, 38.42, z], 0.094, n=5)
        for z in (22, 42):
            link(ROOF, [0, 43.50, z], [s * 11.43, 38.42, z], 0.17, n=5)
    quad(
        WINDOW,
        [-11.47, 38.36, 42],
        [11.47, 38.36, 42],
        [0.07, 43.48, 42],
        [-0.07, 43.48, 42],
    )
    n = 72 if near else 36
    z = 6.67
    shell = [
        (48.27, 17.74),
        (51.37, 16.26),
        (53.54, 14.81),
        (55.38, 12.12),
        (56.48, 8.73),
        (57.48, 5.45),
        (58.38, 3.41),
    ]
    lathe(
        0,
        z,
        [
            (37.41, 17.59, LIMESTONE),
            (45.84, 17.59, LIMESTONE),
            (46.13, 18.05, TRIM),
            (46.91, 18.05, TRIM),
            (47.21, 17.40, SAND),
            (47.92, 17.38, SAND),
            (48.27, 17.74, TRIM),
        ],
        n,
    )
    lathe(0, z, [(y, r, COPPER) for y, r in shell], n)
    for j in range(24):
        a = j * pi / 12

        def ridge(u, offset, a=a, z=z):
            return np.array(
                [[sin(a + u) * r, y + offset, z + cos(a + u) * r] for y, r in shell]
            )

        bridge(RIB, ridge(0.009, 0.095), ridge(-0.009, 0.095))
        if near:
            base = 17.64
            x, d = base * sin(a), z + base * cos(a)
            lathe(
                x,
                d,
                [
                    (46.81, 0.61, SAND),
                    (48.19, 0.47, TRIM),
                    (48.27, 0.68, TRIM),
                    (48.93, 0.53, TRIM),
                    (49.55, 0.0, TRIM),
                ],
                6,
            )
            # Low-hanging sculpted swags at the foot of the copper dome.
            trace = [
                [
                    18.16 * sin(a + p * pi / 12),
                    48.18 - 1.02 * sin(p * pi),
                    z + 18.16 * cos(a + p * pi / 12),
                ]
                for p in np.linspace(0, 1, 6)
            ]
            for first, last in itertools.pairwise(trace):
                link(SAND, first, last, 0.164, n=5)
    lathe(
        0,
        z,
        [
            (57.99, 3.73, BRONZE),
            (58.72, 4.17, BRONZE),
            (59.02, 3.72, GILT),
            (61.12, 3.51, IRON),
            (61.49, 4.02, GILT),
            (61.98, 3.52, PATINA),
            (62.74, 1.05, COPPER),
            (62.88, 0, COPPER),
        ],
        24,
    )
    if near:
        for j in range(16):
            p = j * pi / 8
            x, d = 3.69 * sin(p), z + 3.69 * cos(p)
            link(GILT, [x, 59.02, d], [x, 61.42, d], 0.153, n=6)


def flambeaux(box, lathe, figures, wings, bridge, near):
    # The two gilded groups on the corner pavilions frame the loggia.
    for sign in (-1, 1):
        x = sign * 22.48
        box(TRIM, x, 69.64, 4.46, 4.93, 37.58, 38.38)
        lathe(
            x,
            69.61,
            [
                (38.17, 1.77, GILT),
                (38.91, 2.23, GILT),
                (39.49, 1.45, SHINE),
                (39.69, 0, GILT),
            ],
            14 if near else 8,
        )
        figures(x, 69.59, 39.48, 5.76, GILT, sign, True)
        wings(x, 69.59, 39.48, 5.58, GILT)
        for s in (-1, 1):
            figures(x + 1.48 * s, 69.63, 38.51, 2.29, GILT, s)
    if near:
        for x in np.linspace(-27.83, 27.83, 35):
            t = np.linspace(0, pi, 7)
            points = np.array(
                [[x + 0.57 * cos(u), 37.79 - 0.38 * sin(u), 72.81] for u in t]
            )
            bridge(GILT, points + [0, 0.09, 0], points - [0, 0.09, 0])
            lathe(
                x + 0.74,
                72.67,
                [(37.31, 0.178, GILT), (37.91, 0.236, GILT), (38.21, 0.0, SHINE)],
                6,
            )


def inscription(put, text, x, y, z, width):
    """Monoline capitals drawn in the stone frame, independent of OS fonts."""
    alphabet = {
        "A": "062046 1434",
        "C": "401001051646",
        "D": "00063645413000",
        "E": "40000646 0323",
        "F": "400006 0333",
        "G": "401001051636454323",
        "H": "0006 4046 0343",
        "I": "0040 2026 0646",
        "L": "000646",
        "M": "0600234046",
        "N": "06004640",
        "O": "100105163645413010",
        "P": "06003041423303",
        "Q": "100105163645413010 2446",
        "R": "06003041423303 2346",
        "S": "40100102133344453606",
        "T": "0040 2026",
        "U": "000516364540",
        "Y": "002340 2326",
    }
    scale = width / len(text)
    for index, letter in enumerate(text):
        strokes = []
        if letter == " ":
            continue
        for line in alphabet[letter].split():
            path = np.array(
                [list(map(int, line[j : j + 2])) for j in range(0, len(line), 2)]
            )
            path = path * [0.154, -0.148] + [index - len(text) / 2 + 0.192, 0.444]
            strokes.append(sh.LineString(path).buffer(0.059, cap_style=2, join_style=2))
        # Each inscription is on a single plane. Union strokes first so that
        # crossbars do not fight the stems at glancing camera angles.
        for letter_shape in sh.get_parts(sh.union_all(strokes)):
            rings = [np.asarray(r.coords)[:-1] for r in sh.get_rings(letter_shape)]
            indices = np.cumsum([len(r) for r in rings], dtype=np.uint32)
            points = np.concatenate(rings) * scale + [x, y]
            triangles = mapbox_earcut.triangulate_float64(points, indices)
            put(SHINE, np.column_stack((points, np.full(len(points), z)))[triangles])
