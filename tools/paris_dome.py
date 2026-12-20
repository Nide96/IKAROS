"""Reconstruct the Invalides royal church in the surveyed IKAROS frame.

The 1 m IGN MNT + MNH fixes the terraces, drum footprint, radial roof trace
and lantern axis. The Musée de l'Armée's frontal photograph and notes on
the royal church guide the portico, orders and ornament. Fine carving is
suggested, not scanned. No photographic pixels are embedded here.
"""

from collections import defaultdict
from math import cos, pi, sin

import numpy as np


def refine(v, near, mesh, frame):
    centre, axes = frame
    # Keep the separate Saint-Louis nave. Its south end is tucked into the
    # new choir. The old drum, duplicated roofs and facade are not overlaid.
    local = (v["pos"][:, [0, 2]] - centre) @ axes
    nave = (local[:, 1] < -31) & (abs(local[:, 0]) < 17)
    parts = [v.reshape(-1, 3)[nave.reshape(-1, 3).all(1)].ravel()]
    if not len(parts[0]):
        raise ValueError("Saint-Louis nave missing from Invalides mesh")

    stone = 21, 0, "d7c7ac"
    moulding = 21, 5, "efdfc3"
    shade = 21, 5, "b69f81"
    roof = 22, 1, "697680"
    lead = 22, 3, "4c5860"
    glass = 19, 2, "263039"
    gold = 18, 4, "e3af41"
    bright = 18, 4, "ffda76"
    bronze = 8, 3, "54402c"
    groups = defaultdict(list)

    def put(material, points):
        groups[material].append(np.asarray(points).reshape(-1, 3, 3))

    def face(material, a, b, c, d):
        put(material, (a, b, c, a, c, d))

    def bridge(material, a, b):
        put(material, np.stack((a[:-1], a[1:], b[1:], a[:-1], b[1:], b[:-1]), axis=1))

    def point(theta, u, y, depth):
        return np.array(
            [
                u * cos(theta) + depth * sin(theta),
                y,
                depth * cos(theta) - u * sin(theta),
            ]
        )

    def box(material, x, z, width, length, low, high, angle=0):
        points = np.array(
            [
                point(angle, x + u * width, h, z + d * length)
                for h in (low, high)
                for u, d in ((-0.5, -0.5), (0.5, -0.5), (0.5, 0.5), (-0.5, 0.5))
            ]
        )
        for a, b, c, d in (
            (0, 1, 2, 3),
            (7, 6, 5, 4),
            (1, 0, 4, 5),
            (2, 1, 5, 6),
            (3, 2, 6, 7),
            (0, 3, 7, 4),
        ):
            face(material, *points[[a, b, c, d]])

    # Profiles run from foot to crown, counterclockwise in radius/height.
    def turn(origin, profile, n):
        angle = np.linspace(0, 2 * pi, n + 1)
        radius = np.column_stack((np.sin(angle), np.zeros_like(angle), np.cos(angle)))
        previous = None
        for y, r, material in profile:
            ring = origin + radius * r + [0, y, 0]
            if previous is not None:
                bridge(material, previous, ring)
            previous = ring

    def shaft(angle, x, z, low, high, r, material=moulding):
        origin = point(angle, x, 0, z)
        profile = [
            (low, r * 1.23, None),
            (low + 0.48, r * 1.23, material),
            (low + 0.72, r, material),
            (high - 0.85, r * 0.85, stone),
            (high - 0.39, r * 1.27, material),
            (high, r * 1.27, material),
        ]
        if not near:
            profile = [(low, r, None), (high, r * 0.91, material)]
        turn(origin, profile, 10 if near else 6)

    def bay(a, x, z, y, spring, r, mat=glass, arch=True):
        # A recessed dark pane under a projecting stone archivolt.
        def q(u, h, d=0):
            return point(a, x + u, h, z + d)

        def contour(rad, offset):
            if arch:
                t = np.linspace(0, pi, 11 if near else 5)
                arc = [q(rad * cos(i), spring + rad * sin(i), offset) for i in t]
            else:
                arc = [
                    q(rad, spring + rad - r, offset),
                    q(-rad, spring + rad - r, offset),
                ]
            return np.array([q(rad, y, offset), *arc, q(-rad, y, offset)])

        inner = contour(r, 0)
        origin = q(0, (y + spring) * 0.5)
        for i in range(len(inner)):
            put(mat, (origin, inner[i - 1], inner[i]))
        if near:
            outer = contour(r + 0.29, 0.17)
            bridge(moulding, inner, outer)
            bridge(shade, outer, contour(r + 0.30, -0.24))
            box(moulding, x, z, 2 * r + 0.95, 0.67, y - 0.33, y, a)
            if mat == glass:
                box(
                    bronze,
                    x,
                    z + 0.065,
                    0.10,
                    0.10,
                    y + 0.05,
                    spring + (r - 0.03 if arch else -0.03),
                    a,
                )
                box(bronze, x, z + 0.122, 2 * r, 0.074, spring - 0.28, spring - 0.17, a)

    def pediment(span, y, peak, z, back):
        def ends(k):
            return np.array([[-span, y, k], [span, y, k], [0, peak, k]])

        tri = ends(z)
        put(stone, tri)
        put(stone, ends(back)[::-1])
        bridge(roof, tri[[1, 2, 0]], ends(back)[[1, 2, 0]])
        eaves = tri[[1, 2, 0]]
        crest = eaves + [0, 0.49, 0.35]
        bridge(moulding, eaves, crest)
        bridge(roof, crest, eaves + [0, 0.10, back - z])
        if near:
            for i in range(-4, 5):
                h = 2.10 - 0.39 * abs(i)
                box(shade, i * 1.35, z + 0.065, 1.15, 0.22, y + 0.07, y + h)
            box(moulding, 0, z, span * 2 + 0.45, 1.10, y - 0.45, y + 0.025)

    # The roof is almost flat around the drum. The narrower northern
    # choir reaches the pre-existing Saint-Louis ridge without masking it.
    box(stone, 0, 0, 55.8, 53.35, 9.50, 38.84)
    box(roof, 0, 0, 55.9, 53.40, 38.79, 39.16)
    box(stone, 0, -30.45, 22.0, 12.2, 10.15, 39.11)
    for sign in (-1, 1):
        a, b, c, d = (
            (sign * 11, 39, -36.55),
            (0, 44.1, -36.55),
            (0, 44.1, -24.12),
            (sign * 11, 39, -24.12),
        )
        face(roof, *((a, b, c, d) if sign > 0 else (d, c, b, a)))
    for a in (0, pi / 2, -pi / 2, pi):
        edge = 26.675 if a in (0, pi) else 27.9
        length = 56.8 if a in (0, pi) else 53.42
        # Stagger the corner courses to avoid coplanar caps.
        lift = 0.055 if a in (0, pi) else 0
        box(moulding, 0, edge, length, 1.10, 25.36 + lift, 26.34 + lift, a)
        box(moulding, 0, edge, length, 1.33, 37.76 + lift, 38.69 + lift, a)
        box(stone, 0, edge, length - 0.23, 0.62, 38.56 + lift, 40.48 + lift, a)
        box(moulding, 0, edge, length, 0.82, 40.32 + lift, 40.78 + lift, a)
        for x in (-19.7, 19.7) if a in (0, pi) else [-21, -14, -7, 0, 7, 14, 21]:
            bay(a, x, edge + 0.09, 15.2, 21.8, 1.78)
            bay(a, x, edge + 0.09, 28.6, 33.95, 1.61)
            if near:
                for s in (-1, 1):
                    box(moulding, x + 2.84 * s, edge, 0.57, 0.53, 12.7, 37.56, a)

    # Southern frontispiece. Two orders, double columns, gilded portal,
    # side niches and triangular pediment. The approaches remain landable.
    box(stone, 0, 28.55, 27.8, 5.1, 10.5, 40.79)
    box(stone, 0, 30.71, 15.52, 4.52, 11.58, 41.36)
    for i in range(6):
        box(
            moulding,
            0,
            35.42 - i * 0.42,
            18.3 - i * 0.067,
            0.44,
            10.8 + i * 0.12,
            12.24 + 0.185 * i,
        )
    for y, h, depth in [(13.2, 0.7, 34.80), (25.2, 1.45, 34.71), (39.2, 1.9, 34.88)]:
        box(moulding, 0, 32.20, 17.4, 2 * (depth - 32.20), y, y + h)
        if near:
            for x in np.linspace(-8.1, 8.1, 31):
                box(stone, x, depth, 0.30, 0.39, y + 0.06, y + 0.40)
    for s in (-1, 1):
        for x, z in [(3.68, 33.6), (6.1, 33.61), (12.48, 31.72), (24.8, 27.33)]:
            shaft(0, s * x, z, 13.83 if x < 8 else 11.6, 25.36, 0.96)
            shaft(0, s * x, z, 26.52, 39.38 if x < 8 else 37.85, 0.89)
        bay(0, s * 9.76, 31.19, 14.4, 20.6, 1.32, shade)
        bay(0, s * 9.76, 31.19, 28.15, 34.24, 1.32, shade)
        if near:
            for low in [14.2, 28.05]:
                turn(
                    [s * 9.76, 0, 31.48],
                    [
                        (low, 0.65, None),
                        (low + 0.72, 0.73, stone),
                        (low + 3.46, 0.45, moulding),
                        (low + 4.4, 0.69, moulding),
                        (low + 4.7, 0.28, stone),
                        (low + 5, 0.42, moulding),
                        (low + 5.43, 0.30, moulding),
                        (low + 5.6, 0, moulding),
                    ],
                    8,
                )
    bay(0, 0, 33.04, 13.93, 21.47, 2.38, bronze)
    bay(0, 0, 33.04, 27.03, 34.73, 2.48)
    if near:
        for x in (-1.09, 1.09):
            for y in [14.2, 16.56, 18.92]:
                box(gold, x, 33.16, 1.94, 0.19, y, y + 2.06)
                box(bronze, x, 33.29, 1.48, 0.10, y + 0.18, y + 1.87)
                box(bright, x, 33.37, 0.56, 0.14, y + 0.72, y + 1.32)
    pediment(8.76, 41.16, 44.87, 34.73, 27.15)

    # Annular sections of the MNT + MNH put the drum at local (0.10, 2.77).
    # Eight projecting buttresses lie at 30 and 60 degrees in each quadrant.
    axis = [0, 0, 0]
    n = 72 if near else 36
    turn(
        axis,
        [
            (38.8, 15.54, None),
            (42.41, 15.54, stone),
            (42.54, 14.67, moulding),
            (57.78, 14.67, stone),
            (58.03, 16.54, shade),
            (59.87, 16.54, moulding),
            (60.13, 14.0, stone),
            (64.6, 14.0, stone),
            (64.75, 14.8, moulding),
            (65.36, 14.8, gold),
        ],
        n,
    )
    for j in range(12):
        a = j * pi / 6
        if j % 3:
            box(stone, 0, 15.7, 3.55, 4.80, 39.1, 58.4, a)
            box(moulding, 0, 16.7, 4.61, 4.33, 58, 59.63, a)
            box(moulding, 0, 16.9, 4.23, 3.62, 41.5, 43.32, a)
            for s in (-1, 1):
                shaft(a, s * 1.06, 18.04, 43.2, 58.09, 0.77)
            if near:
                # Sloping consoles on the upper drum.
                for s in (-1, 1):
                    face(
                        stone,
                        point(a, s * 1.24, 59.5, 18.1),
                        point(a, s * 1.24, 64.63, 14.42),
                        point(a, s * 1.24, 64.63, 13.84),
                        point(a, s * 1.24, 59.5, 13.84),
                    )
                face(
                    moulding,
                    point(a, -1.24, 59.5, 18.1),
                    point(a, 1.24, 59.5, 18.1),
                    point(a, 1.24, 64.63, 14.42),
                    point(a, -1.24, 64.63, 14.42),
                )
        w = a + pi / 12
        bay(w, 0, 14.74, 44.42, 54.1, 1.84)
        bay(w, 0, 14.05, 60.57, 62.88, 1.14)
        if near:
            for s in (-1, 1):
                shaft(w, s * 2.5, 14.5, 42.47, 58.14, 0.42)
                box(moulding, s * 1.94, 13.95, 0.44, 0.58, 60.22, 64.56, w)

    # Empirical roof profile in metres, interpolated between radial medians.
    profile = [
        (65.36, 14.8),
        (67.5, 13.93),
        (70.7, 13.12),
        (73.6, 12.36),
        (75.4, 11.62),
        (77.75, 10.12),
        (79.44, 8.63),
        (81.05, 7.12),
        (82.06, 5.62),
        (83.45, 4.77),
    ]
    if not near:
        profile = [profile[i] for i in [0, 2, 4, 6, 8, 9]]
    turn(axis, [(y, r, lead) for y, r in profile], n)
    for j in range(12):
        a = j * pi / 6

        def rail(delta, rise, a=a):
            return np.array([point(a + delta, 0, y, r + rise) for y, r in profile])

        for s in (-1, 1):
            bridge(gold, rail(s * 0.049, 0.055), rail(s * 0.021, 0.22))
            if near:
                bridge(bright, rail(s * 0.021, 0.22), rail(0, 0.27))
                bridge(gold, rail(s * 0.079, 0.06), rail(s * 0.10, 0.06))
                bridge(gold, rail(s * 0.116, 0.065), rail(s * 0.129, 0.065))
        if not near:
            bridge(bright, rail(-0.021, 0.22), rail(0.021, 0.22))
        # Quarter panels with raised gilt shields and radial sunbursts.
        w = a + pi / 12

        def gild(u, y, w=w):
            r = np.interp(y, *zip(*profile)) + 0.122
            return point(w + u / r, 0, y, r)

        if near:
            for low, h, size in [
                (68.8, 1.46, 1.19),
                (74.53, 1.78, 1.18),
                (79.52, 1.07, 0.77),
            ]:
                phase = np.linspace(0, 2 * pi, 25)
                outlines = []
                for scale in [0.69, 1.0]:
                    outline = np.array(
                        [
                            gild(sin(t) * size * scale, low + cos(t) * h * scale)
                            for t in phase
                        ]
                    )
                    outlines.append(outline)
                bridge(gold, *outlines)
                for a0 in range(8):
                    ang = a0 * pi / 4
                    ray = [
                        gild(sin(ang + b) * size * r, low + cos(ang + b) * h * r)
                        for b, r in [(-0.17, 0.92), (0, 1.43), (0.17, 0.92)]
                    ]
                    put(bright, ray)
    # Open octagonal lantern, baluster base and tapering fleur-de-lys spire.
    m = 32 if near else 16
    turn(
        axis,
        [
            (83.45, 4.77, None),
            (84.6, 4.94, gold),
            (85.14, 4.08, bright),
            (86.91, 4.04, lead),
            (87.02, 4.72, gold),
            (87.61, 4.72, bright),
            (87.75, 0, gold),
        ],
        m,
    )
    for j in range(8):
        a = j * pi / 4
        shaft(a, 0, 3.31, 87.57, 93.05, 0.48, gold)
        if near:
            for s in (-1, 1):
                box(gold, s * 0.43, 4.12, 0.19, 0.32, 84.82, 87.04, a)
            turn(
                point(a, 0, 0, 3.42),
                [(94.06, 0.31, None), (95.51, 0.19, gold), (96.28, 0, bright)],
                6,
            )
    turn(
        axis,
        [
            (92.83, 0, None),
            (92.83, 4.16, shade),
            (93.55, 4.16, bright),
            (94.42, 3.60, gold),
            (95.66, 1.66, lead),
            (96.97, 1.31, gold),
            (97.36, 1.68, bright),
            (98.12, 1.46, gold),
            (99.3, 0.87, gold),
            (112.72, 0.31, gold),
            (113.08, 0.64, bright),
            (113.73, 0.52, gold),
            (113.94, 0, gold),
        ],
        m,
    )
    box(bright, 0, 0, 0.32, 0.32, 113.78, 118.45)
    box(bright, 0, 0, 2.67, 0.27, 116.69, 117.02)

    for (kind, finish, color), raw in groups.items():
        p = np.concatenate(raw).reshape(-1, 3).astype(float)
        p[:, [0, 2]] = (p[:, [0, 2]] + [0.10, 2.77]) @ axes.T + centre
        parts.append(mesh(p, kind, list(bytes.fromhex(color)), params=finish))
    return np.concatenate(parts)
