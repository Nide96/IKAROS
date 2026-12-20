"""Palais de la Cité, river front, in metres above the Seine.

Footprints traced in the landmark frame from IGN BD TOPO (buildings 28901130,
28924910-12, river 320715). Ridges use the MNT + MNH and orthophotography.
The conical roofs, belfry and decorative reliefs are interpretations of the
elevation. The gridded survey smooths away the tips of the towers.

https://www.paris-conciergerie.fr/var/cmn_inter/storage/original/application/95c3320bf406ea057d5c8174ae7c7a29.pdf
https://www.paris-pantheon.fr/enseignants/college/parcours-croise-le-parcours-laicite
https://www.larousse.fr/encyclopedie/divers/palais_de_Justice_de_Paris/183482
"""

from collections import defaultdict
from math import cos, pi, sin

import mapbox_earcut
import numpy as np


def refine(v, near, mesh, frame):
    """Replace the entire rectangular proxy, including its river-facing dial."""
    from paris_monuments import CARVED, DETAIL, GLASS, GOLD, MASONRY, SHIFT

    centre, axes = frame
    centre = centre + SHIFT[9]
    stone = 21, MASONRY, "d2c3a9"
    pale = 21, CARVED, "e6dbc4"
    trim = 21, CARVED, "c1b19b"
    base = 21, MASONRY, "948573"
    slate = 22, DETAIL, "4c5664"
    zinc = 22, MASONRY, "747f89"
    glass = 19, GLASS, "38434d"
    dark = 8, DETAIL, "433d37"
    gold = 18, GOLD, "e6b153"
    blue = 8, DETAIL, "203b64"
    groups = defaultdict(list)
    origin = rotation = None

    def at(x, z, angle=0):
        """Local X follows a facade, local -Z points out towards the street."""
        nonlocal origin, rotation
        c, s = cos(angle), sin(angle)
        rotation = np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
        origin = np.array([x, 0, z])

    def add(mat, points):
        groups[mat].append(np.asarray(points).reshape(-1, 3) @ rotation + origin)

    def quad(mat, a, b, c, d):
        add(mat, [a, b, c, a, c, d])

    def band(mat, a, b):
        add(mat, np.stack((a[:-1], a[1:], b[1:], a[:-1], b[1:], b[:-1]), axis=1))

    def rect(x, z, w, d, y):
        return np.array([[-1, -1], [-1, 1], [1, 1], [1, -1], [-1, -1]]) @ np.array(
            [[w / 2, 0, 0], [0, 0, d / 2]]
        ) + [x, y, z]

    def block(mat, x, z, w, d, lo, hi, top=True, bottom=False):
        a, b = rect(x, z, w, d, lo), rect(x, z, w, d, hi)
        band(mat, a, b)
        if top:
            quad(mat, *b[:4])
        if bottom:
            quad(mat, *a[3::-1])

    def hipped(mat, x, z, w, d, lo, hi, ridge):
        a = rect(x, z, w, d, lo)
        b = rect(x, z, ridge, 0, hi)
        quad(mat, a[3], a[0], b[0], b[3])
        quad(mat, a[1], a[2], b[2], b[1])
        add(mat, [a[0], a[1], b[1], a[2], a[3], b[3]])

    def turned(x, z, profile, sides):
        t = np.linspace(0, -2 * pi, sides + 1)
        circle = np.stack((np.cos(t), np.zeros_like(t), np.sin(t)), axis=1)
        prev = None
        for mat, y, r in profile:
            ring = circle * r + [x, y, z]
            if prev is not None:
                band(mat, prev, ring)
            prev = ring

    def panel(mat, x, z, w, lo, hi):
        quad(
            mat,
            (x + w / 2, lo, z),
            (x - w / 2, lo, z),
            (x - w / 2, hi, z),
            (x + w / 2, hi, z),
        )

    def opening(x, z, w, lo, hi, mullions=False, mat=glass):
        # The reveal slopes back from the projecting stone rim into the glass.
        panel(mat, x, z - 0.085, w, lo, hi)
        if not near:
            return
        a = np.array([[1, 0], [-1, 0], [-1, 1], [1, 1], [1, 0]])
        edge = a @ np.array([[w * 0.5, 0, 0], [0, hi - lo, 0]]) + [x, lo, z - 0.085]
        outer = edge + np.column_stack(
            (a[:, 0] * 0.15, (a[:, 1] - 0.5) * 0.30, np.full(5, -0.177))
        )
        band(trim, outer, edge)
        band(pale, outer + [0, 0, 0.255], outer)
        if mullions:
            panel(pale, x, z - 0.149, 0.137, lo, hi)
            y = lo + (hi - lo) * 0.62
            panel(pale, x, z - 0.19, w, y - 0.072, y + 0.072)

    def wing(x, z, angle, length, depth, eave, peak, roof=zinc, inset=0):
        at(x, z, angle)
        block(stone, length / 2, depth / 2, length, depth, 3.8, eave, False)
        # Continuous broken pitch along the quay. The steep lower slope
        # hides the streamed attic and shares a ring with the upper hip.
        spring = 30.87 if inset else eave
        if inset:
            band(
                roof,
                rect(length / 2, depth / 2, length, depth, eave),
                rect(length / 2, depth / 2, length - inset, depth - 2 * inset, spring),
            )
        hipped(
            roof,
            length / 2,
            depth / 2,
            length - inset,
            depth - 2 * inset,
            spring,
            peak,
            max(1, length - min(depth * 0.72, length * 0.59)),
        )
        block(
            pale,
            length / 2,
            depth / 2,
            length + 0.49,
            depth + 0.53,
            eave - 0.66,
            eave - 0.05,
            True,
            True,
        )

    def courses(w, eave):
        block(base, w * 0.5, -0.09, w + 0.24, 0.53, 4.7, 8.48)
        for y in (13.55, 19.04, eave - 1.11):
            block(pale, w * 0.5, -0.076, w + 0.18, 0.42, y, y + 0.225, True, True)

    # The long neoclassical elevation is skew to the medieval east wing.
    # Return wings leave the three inner courts open for the overhead camera.
    for x, z, w, d, h, k in [
        (-90, 14.7, 26, 13.8, 27.1, 32.1),
        (-60, 14.2, 24, 11.8, 27.7, 34.0),
        (-21.7, 14.4, 26.6, 15.2, 27.4, 33.6),
        (11.3, 14.2, 24.5, 13.2, 19.8, 23.5),
        (24.3, 14.3, 29, 12.7, 24.7, 31.0),
        (54.6, 14.8, 26, 12.9, 27.5, 34.1),
        (83.9, 15.1, 24.8, 10.8, 27.9, 35.0),
    ]:
        wing(x, z, -pi / 2 + 0.088, w, d, h, k)
        if near:
            for u in np.arange(2, w - 1, 3.6):
                for y in np.arange(10, h - 2, 5):
                    opening(u, 0, 1.32, y, y + 2.35)
                    panel(glass, u, d + 0.09, 1.19, y, y + 2.35)
    wing(65, 1.5, 0.092, 20, 11.2, 27.3, 30.6)
    # The streamed Palais de Justice remains behind this frontage. Place
    # the outer face clear of its balconies and carry the hips above its
    # 27.5 m eaves. Clipping that city block would remove the south wings.
    wing(-89.25, -16.99, -0.071, 72.3, 14, 27.56, 31.77, inset=1.54)
    courses(72.3, 27.56)
    for k in range(20):
        x = 1.84 + 3.59 * k
        for y in (9.17, 14.61, 20.05):
            opening(x, 0, 1.64, y, y + 3.29, True)
        if near:
            block(pale, x, -0.18, 2.1, 0.48, 23.51, 23.78, True, True)
        if k % 2:
            block(trim, x, 1.01, 2.1, 2.38, 27.51, 30.18, False)
            hipped(slate, x, 1.01, 2.47, 2.8, 30.18, 30.84, 1.2)
            opening(x, -0.18, 1.09, 28.27, 29.94)
    for x in (4.7, 25.9, 58.56):
        block(trim, x, 6.2, 2.04, 1.51, 30.62, 33.41)
        block(pale, x, 6.2, 2.41, 1.83, 33.36, 33.78, True, True)
    # Pavilion interrupting the regular zinc roof.
    at(-53.13, -11.63, -0.073)
    block(stone, 0, 0, 13.12, 13.34, 25.89, 31.42, False)
    block(pale, 0, 0, 13.65, 13.78, 31, 31.43, True, True)
    hipped(slate, 0, 0, 13.44, 13.58, 31.44, 37.48, 5.3)
    for x in (-4.2, 0, 4.2):
        opening(x, -6.67, 1.72, 27.38, 30.21, True)

    wing(-10.2, -22.64, 0.021, 32.6, 13.21, 27.58, 31.65, slate, inset=0.87)
    courses(32.6, 27.58)
    for x in np.linspace(3.55, 28, 8):
        for y in (10.13, 15.04, 20.18, 24.04):
            opening(x, 0, 1.38, y, y + 2.11, True)
    wing(25.8, -18.68, 0.083, 14.6, 8.2, 27.7, 31.13, slate, inset=0.96)
    for x in (5.5, 7.3, 9.1):
        opening(x, 0, 0.95, 14.8, 17.1)
    opening(7.3, 0, 3.25, 7.16, 12.72, mat=dark)
    # Steep, gabled lucarnes and stone cross-windows towards the clock tower.
    wing(42.4, -18.98, 0.105, 47.91, 12.52, 26.32, 34.72, slate, inset=1.45)
    courses(47.91, 26.32)
    for k in range(8):
        x = 4.94 + k * 5.45
        for y in (9.13, 14.45, 19.92):
            for s in (-1, 1):
                opening(x + s * 0.87, 0, 1.27, y, y + 3.32, True)
        block(stone, x, 1.46, 3.41, 3.91, 24.07, 27.19, False, True)
        add(
            pale,
            [
                (x + 1.705, 27.19, -0.495),
                (x - 1.705, 27.19, -0.495),
                (x, 30.59, -0.495),
            ],
        )
        for s in (-1, 1):
            u = x + s * 1.89
            roof = [
                (u, 27.15, -0.76),
                (x, 30.86, -0.76),
                (x, 30.86, 4.05),
                (u, 27.15, 4.05),
            ]
            quad(slate, *roof[::s])
            if near:
                block(trim, u - s * 0.09, -0.43, 0.34, 0.57, 24.01, 27.49)
                turned(
                    u - s * 0.09, -0.43, [(None, 27.48, 0.24), (pale, 28.39, 0.024)], 6
                )
                a = np.array([(u, 27.15, -0.76), (x, 30.86, -0.76)])
                band(pale, a[::s], a[::s] - [0, 0.34, 0])
        opening(x, -0.495, 1.75, 24.83, 27.13, True)
        if near:
            opening(x, -0.495, 0.54, 27.71, 28.47, mat=dark)
            block(trim, x - 2.67, -0.23, 0.7, 0.62, 5.95, 23.99)

    # Bonbec, Argent and César each stand on their own surveyed footprint.
    # A battered plinth, projecting dripstones and a continuous splayed eave
    # are rings on the *same* shell. No inset cylinders below the detail.
    for i, (x, z, r, h, tip) in enumerate(
        (
            (-13.88, -17.42, 5.62, 31.88, 43.72),
            (25.64, -19.58, 4.59, 29.89, 41.21),
            (39.51, -18.04, 4.97, 30.52, 42.66),
        )
    ):
        at(x, z)
        profile = [(None, 3.54, r + 0.43), (base, 8.48, r + 0.33), (trim, 9.23, r)]
        if near:
            for y in (13.47, 19.18, 24.32):
                profile.extend(
                    [
                        (stone, y, r),
                        (trim, y + 0.08, r + 0.158),
                        (pale, y + 0.32, r + 0.158),
                        (trim, y + 0.45, r),
                    ]
                )
        profile.extend(
            [
                (stone, h - 1.6, r),
                (trim, h - 0.86, r + 0.37),
                (pale, h - 0.34, r + 0.37),
                (trim, h - 0.20, r + 0.54),
                (pale, h, r + 0.54),
            ]
        )
        if i == 0:
            profile.extend([(trim, h, r - 0.35), (slate, h + 0.47, r - 0.72)])
        else:
            profile.extend([(dark, h, r + 0.68), (slate, h + 0.46, r + 0.10)])
        profile.extend(
            [(slate, tip - 0.5, 0.19), (gold, tip, 0.24), (gold, tip + 0.83, 0.02)]
        )
        turned(0, 0, profile, 32 if near else 16)
        n = 16 if i == 0 else 14
        for j in range(n):
            angle = 2 * pi * j / n
            at(x, z, angle)
            if i == 0:
                block(pale, 0, -r, 0.99, 0.87, h, h + 1.23)
            if near:
                block(trim, 0, -r - 0.055, 0.44, 0.49, h - 1.83, h - 0.88, False, True)
            if j % 2 == 0:
                for y in (10.01, 15.46, 21.79, 26.67):
                    if cos(angle) < -0.25 and y < 24:
                        continue
                    w = 0.47 if y < 20 else 0.75
                    opening(0, -r + 0.008, w, y, y + 1.73, mat=dark)
        if near:
            # Small gabled openings in the slate facing the river.
            for angle in (-0.96, 0, 0.96):
                at(x, z, angle)
                a = -r * 0.77
                block(trim, 0, a + 0.81, 1.31, 1.67, h + 2.17, h + 3.32, False, True)
                opening(0, a - 0.025, 0.74, h + 2.38, h + 3.22, mat=dark)
                hipped(slate, 0, a + 0.81, 1.66, 1.92, h + 3.32, h + 4.12, 0.34)

    # Square Tour de l'Horloge. At the intersection the richly coloured
    # dial faces the boulevard (+X), perpendicular to the Seine.
    x, z, a = 92.50, -10.45, 0.084
    at(x, z, a)
    block(stone, 0, 0, 9.82, 10.12, 3.47, 37.66, False)
    block(base, 0, 0, 10.38, 10.57, 4.02, 9.04)
    for y in (17.43, 23.09, 33.47):
        block(pale, 0, 0, 10.19, 10.49, y, y + 0.28, True, True)
    block(trim, 0, 0, 10.58, 10.85, 36.98, 38.04, True, True)
    block(pale, 0, 0, 10.82, 11.06, 37.88, 38.29, True, True)
    hipped(slate, 0, 0, 10.74, 11.01, 38.29, 45.55, 3.02)
    turned(
        0,
        0,
        [
            (None, 43.49, 1.66),
            (slate, 45.53, 1.66),
            (gold, 45.72, 1.85),
            (dark, 45.94, 1.47),
            (dark, 48.69, 1.47),
            (pale, 48.81, 1.81),
            (slate, 49.29, 1.41),
            (slate, 52.95, 0.18),
            (gold, 53.42, 0.25),
            (gold, 54.32, 0.027),
        ],
        8,
    )
    for j in range(8):
        at(x, z, a + j * pi / 4)
        block(pale, 0, -1.47, 0.28, 0.24, 45.77, 48.76, False)
    for j in range(4):
        at(x, z, a + j * pi / 2)
        d = 5.06 if j % 2 == 0 else 4.91
        for y in (11.24, 19.05, 25.39, 29.61, 34.4):
            w = 0.49 if y < 24 else 1.15
            opening(0, -d, w, y, y + 1.92, y > 24, mat=dark)
        for side in (-1, 1):
            block(trim, side * 3.94, -d - 0.13, 0.57, 0.58, 8.82, 36.78)
            if near:
                for y in (13.89, 26.12, 32.78):
                    block(
                        pale,
                        side * 3.94,
                        -d - 0.20,
                        0.79,
                        0.64,
                        y,
                        y + 0.37,
                        True,
                        True,
                    )
        if near:
            for u in np.linspace(-4.33, 4.33, 10):
                block(trim, u, -d - 0.088, 0.37, 0.45, 35.88, 37.12, False, True)
    at(x, z, a + pi / 2)
    block(blue, 0, -5.17, 4.23, 0.57, 12.95, 17.29, True, True)
    for y in (12.86, 16.98):
        block(gold, 0, -5.4, 4.51, 0.61, y, y + 0.26, True, True)
    for s in (-1, 1):
        block(gold, s * 2.02, -5.46, 0.17, 0.26, 13.07, 17.09)
    dial_y = 15.23
    t = np.linspace(0, 2 * pi, 41 if near else 17)
    disk = np.stack((np.sin(t), np.cos(t), np.zeros_like(t)), axis=1)
    for outer, inner, mat in (
        (1.24, 1.055, gold),
        (1.055, 0.79, pale),
        (0.79, 0, dark),
    ):
        band(mat, disk * outer + [0, dial_y, -5.54], disk * inner + [0, dial_y, -5.54])
    for angle, length, width, depth in (
        (-0.96, 0.65, 0.063, -5.63),
        (1.12, 0.85, 0.042, -5.68),
    ):
        shaft = np.array([sin(angle), cos(angle), 0])
        side = np.array([cos(angle), -sin(angle), 0]) * width
        pt = np.array([0, dial_y, depth])
        quad(
            gold,
            pt + side,
            pt - side,
            pt - side + shaft * length,
            pt + side + shaft * length,
        )
    if near:
        for j in range(12):
            angle = j * pi / 6
            radius = np.array([sin(angle), cos(angle), 0])
            half = 0.036 * np.array([cos(angle), -sin(angle), 0])
            pt = np.array([0, dial_y, -5.597])
            quad(
                dark,
                pt + 0.83 * radius + half,
                pt + 0.83 * radius - half,
                pt + 1.02 * radius - half,
                pt + 1.02 * radius + half,
            )
        for s in (-1, 1):
            # Paired pale allegories flanking the gilded dial.
            turned(
                s * 1.6,
                -5.64,
                [
                    (None, 13.39, 0.31),
                    (gold, 13.61, 0.39),
                    (pale, 13.78, 0.26),
                    (pale, 14.88, 0.16),
                    (pale, 15.32, 0.27),
                    (pale, 15.47, 0.095),
                    (pale, 15.71, 0.19),
                    (pale, 15.95, 0.05),
                ],
                8,
            )
        block(slate, 0, -5.4, 4.91, 1.49, 17.31, 17.56, True, True)
        hipped(slate, 0, -5.4, 4.95, 1.54, 17.56, 18.43, 3.24)

    # A continuous quay along the BD TOPO shoreline. Use the measured
    # dry-bank grades either side of the gap in the DTM below the road.
    at(0, 0)
    shore = np.array(
        [
            [-90, -30.1, 7.23],
            [-85.9, -30.7, 7.62],
            [-39, -33.93, 7.53],
            [-17.3, -35.4, 7.46],
            [23.3, -36.6, 7.49],
            [52, -33.64, 7.65],
            [76, -31.18, 7.96],
            [90, -29.73, 8.18],
            [95, -29.22, 7.71],
        ]
    )

    def rim(dz, dy):
        return np.column_stack((shore[:, 0], shore[:, 2] + dy, shore[:, 1] + dz))

    foot = rim(-0.56, 0)
    foot[:, 1] = -0.43
    # Sequential strips share only their edges. Carry both sidewalks and the
    # street over the low interpolated strip where ground returns stop. The
    # edges taper back under the ground at the adjoining streets.
    walk = 23, DETAIL, "aba59c"
    tar = 23, DETAIL, "46474b"
    paint = 23, DETAIL, "bfbdb3"
    profile = [foot]
    for mat, dz, dy in [
        (base, -0.39, -1.34),
        (trim, -0.63, -1.21),
        (pale, -0.63, -0.93),
        (stone, -0.37, -0.81),
        (stone, -0.37, 0.64),
        (trim, -0.52, 0.71),
        (pale, -0.52, 0.96),
        (pale, 0.28, 0.96),
        (pale, 0.28, 0.71),
        (trim, 0.16, 0.64),
        (stone, 0.16, 0),
        (walk, 2.44, 0),
        (trim, 2.44, -0.128),
        (tar, 2.81, -0.128),
        (paint, 2.94, -0.128),
        (tar, 9.42, -0.128),
        (paint, 9.55, -0.128),
        (tar, 9.88, -0.128),
        (trim, 9.88, 0.015),
        (walk, 17.1, 0.015),
        (base, 17.1, -1.46),
    ]:
        edge = rim(dz, dy)
        band(mat, edge, profile[-1])
        profile.append(edge)
    # Close both ends of the projecting sill, including the waterline.
    for i in (0, -1):
        x, _, z = profile[-1][i]
        cap = np.array([p[i] for p in profile] + [[x, -0.43, z]])
        ids = mapbox_earcut.triangulate_float64(cap[:, 1:], np.array([len(cap)], "u4"))
        add(trim, cap[ids[::-1] if i == 0 else ids])
    chunks = []
    for (kind, finish, color), parts in groups.items():
        vertices = np.concatenate(parts)
        vertices[:, [0, 2]] = vertices[:, [0, 2]] @ axes.T + centre
        chunks.append(mesh(vertices, kind, list(bytes.fromhex(color)), params=finish))
    return np.concatenate(chunks)
