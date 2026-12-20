"""Sacré-Cœur exterior in the registered Lambert frame, metres above the Seine.

Profiles sampled on the IGN 1 m MNT + MNH in the local axes of the church.
The roof plan and radii come from radial height sections and the IGN ortho.
Openings, stone courses and statuary are stylised reconstructions informed by
the basilica's exterior tour. Both LODs share all structural control points.
"""

from collections import defaultdict
from itertools import pairwise

import numpy as np


def refine(v, near, mesh, frame):
    # The old mesh has all of the corner domes sheared in Z. Replace the
    # exterior as a unit rather than stacking a second shell over the first.
    centre, axes = frame
    groups = defaultdict(list)
    stone = 21, 0, (226, 221, 206)
    trim = 21, 5, (245, 239, 222)
    inset = 21, 5, (172, 164, 147)
    pale = 21, 0, (217, 215, 205)
    roof = 22, 1, (177, 175, 167)
    glass = 19, 2, (79, 91, 94)
    dark = 8, 6, (54, 53, 48)
    bronze = 8, 3, (62, 117, 101)
    gold = 18, 4, (193, 159, 87)
    door = 8, 3, (49, 69, 66)
    patina = 8, 3, (76, 97, 90)
    shadow = 21, 6, (116, 105, 88)
    up = np.array([0.0, 1.0, 0.0])
    pi = np.pi

    def face(m, a, b, c, d=None):
        groups[m].append([a, b, c])
        if d is not None:
            groups[m].append([a, c, d])

    def strip(m, p, q):
        for a, b, c, d in zip(p, p[1:], q[1:], q):
            face(m, a, b, c, d)

    def axis(t):
        return np.array([np.sin(t), 0.0, np.cos(t)])

    def box(m, x, z, w, depth, low, high, angle=0, bottom=False, top=True):
        a, b = axis(angle + pi / 2) * w / 2, axis(angle) * depth / 2
        q = np.array([x, low, z]) + np.array([-a + b, a + b, a - b, -a - b, -a + b])
        p = q + up * (high - low)
        strip(m, q, p)
        if top:
            face(m, *p[:4])
        if bottom:
            face(m, *q[:4][::-1])

    def lathe(m, x, z, rings, sides):
        # Ordered (height, radius) sections include projecting cornices.
        t = np.linspace(0, 2 * pi, sides + 1)
        circle = np.stack((np.sin(t), t * 0, np.cos(t)), 1)
        previous = None
        for y, r in rings:
            ring = np.array([x, y, z]) + circle * r
            if previous is not None:
                strip(m, previous, ring)
            previous = ring

    def cross(x, z, y, h):
        box(bronze, x, z, 0.13 * h, 0.14 * h, y, y + h)
        # Single upright, two arms. No overlapping side planes at the joint.
        for s in (-1, 1):
            box(
                bronze,
                x + s * 0.204 * h,
                z,
                0.282 * h,
                0.118 * h,
                y + 0.52 * h,
                y + 0.65 * h,
                bottom=True,
            )

    def arch(x, z, t, low, spring, r, thick, material=glass, reveal=0.22, steps=6):
        """A recessed semicircular light, architrave and two jambs."""
        c = np.array([x, spring, z])
        side, out = axis(t + pi / 2), axis(t)
        angles = np.linspace(pi, 0, steps + 1) if near else np.linspace(pi, 0, 4)

        def contour(rad, shift):
            arc = np.cos(angles)[:, None] * side + np.sin(angles)[:, None] * up
            return (
                c
                + out * shift
                + np.vstack(
                    (
                        -side * rad + up * (low - spring),
                        arc * rad,
                        side * rad + up * (low - spring),
                    )
                )
            )

        a, b = contour(r, 0.0), contour(r, reveal)
        edge = contour(r + thick, reveal)
        face(material, a[0], a[-1], a[-2], a[1])
        for p, q in pairwise(a[1:-1]):
            face(material, c, q, p)
        strip(trim, b, edge)
        if near:
            strip(inset, a, b)
            strip(stone, edge, contour(r + thick, -0.29))

    def arcades(x, z, radius, count, lo, hi, width, thick):
        for n in range(count):
            angle = 2 * pi * n / count
            a, _, b = axis(angle) * (radius + 0.06)
            arch(x + a, z + b, angle, lo, hi, width, thick, steps=5)

    def colonnette(x, z, y, top, r, sides=8):
        # The bases and capitals return into the wall. The shaft has
        # deliberately fewer facets than the full-size drums.
        lathe(
            trim,
            x,
            z,
            [
                (y, 1.48 * r),
                (y + 0.20, 1.48 * r),
                (y + 0.31, r),
                (top - 0.37, r),
                (top - 0.20, 1.45 * r),
                (top, 1.45 * r),
                (top, 0),
            ],
            sides,
        )

    def parapet(x, z, angle, width, lo, height, count):
        # Solid fascia with corbels underneath it, visible from below.
        box(pale, x, z, width, 0.41, lo, lo + height, angle, bottom=True, top=False)
        box(
            trim,
            x,
            z,
            width + 0.09,
            0.54,
            lo + height,
            lo + height + 0.19,
            angle,
            bottom=True,
        )
        if near:
            for n in range(count):
                dx, _, dz = axis(angle + pi / 2) * width * ((n + 0.5) / count - 0.5)
                box(
                    inset,
                    x + dx,
                    z + dz,
                    0.23,
                    0.44,
                    lo - 0.34,
                    lo,
                    angle,
                    bottom=True,
                    top=False,
                )

    # A stone lantern with narrow bays, an ogee cap and an openwork cross.
    def lantern(x, z, y, h, r):
        n = 16 if near else 8
        lathe(
            trim,
            x,
            z,
            [
                (y, r * 1.2),
                (y + 0.08 * h, r * 1.2),
                (y + 0.12 * h, r),
                (y + 0.49 * h, r),
                (y + 0.51 * h, r * 1.16),
                (y + 0.57 * h, r * 1.16),
                (y + 0.62 * h, r),
                (y + 0.71 * h, r * 0.82),
                (y + 0.80 * h, 0.06),
                (y + 0.81 * h, 0),
            ],
            n,
        )
        if near:
            arcades(x, z, r, 8, y + h * 0.17, y + h * 0.39, 0.215 * r, 0.086 * r)
        cross(x, z, y + h * 0.76, h * 0.24)

    # Central drum + double wall of the cupola. At 3, 6, 9 and 11 m
    # from the measured centre the MNH gives 165, 161, 155 and 146 m.
    def dome(x, z, large):
        sides = (48 if near else 24) if large else (24 if near else 12)
        lo, base, radius = (121, 143, 11.39) if large else (112.6, 130, 5.63)
        collar = 1.0 if large else 0.58
        lathe(
            stone,
            x,
            z,
            [
                (lo, radius),
                (base - 1.6 * collar, radius),
                (base - 1.4 * collar, radius + 0.39 * collar),
                (base - 0.85 * collar, radius + 0.39 * collar),
                (base - 0.62 * collar, radius),
                (base, radius),
            ],
            sides,
        )
        if large or near:
            arcades(
                x,
                z,
                radius,
                24 if large else 16,
                131 if large else 124.3,
                138.9 if large else 127.6,
                0.89 if large else 0.51,
                0.24 if large else 0.14,
            )
        course = (
            [
                (143, 11.39),
                (146, 11.08),
                (150, 10.03),
                (155, 8.94),
                (158, 8.04),
                (161.5, 5.98),
                (163.6, 4.1),
                (165.1, 3.04),
                (166.4, 1.92),
                (166.95, 0),
            ]
            if large
            else [
                (130, 5.63),
                (132.1, 5.05),
                (135.5, 4.02),
                (137.6, 3.06),
                (139.5, 2.1),
                (141.0, 1.25),
                (141.6, 0),
            ]
        )
        lathe(pale, x, z, course, sides)
        if near:
            # Paired stone shafts between the upper lights and a second
            # string course around the lower, formerly featureless drum.
            count = 24 if large else 16
            sill = 130.95 if large else 124.24
            lathe(
                trim,
                x,
                z,
                [
                    (sill - 0.62, radius),
                    (sill - 0.42, radius + 0.33 * collar),
                    (sill - 0.13, radius + 0.33 * collar),
                    (sill, radius),
                ],
                sides,
            )
            for k in range(count):
                t = 2 * pi * (k + 0.5) / count
                dx, _, dz = axis(t) * (radius + 0.115)
                colonnette(
                    x + dx,
                    z + dz,
                    sill,
                    138.92 if large else 127.65,
                    0.18 if large else 0.12,
                    6,
                )
            if not large:
                # The flanking turrets have a high, paired lower register.
                for k in range(8):
                    t = 2 * pi * k / 8
                    dx, _, dz = axis(t) * (radius + 0.07)
                    arch(x + dx, z + dz, t, 116.8, 121.26, 0.57, 0.19, inset, 0.16)

            # Raised stone ribs. Span one sector boundary, not the dome face.
            for k in range(16 if large else 8):
                t = 2 * pi * k / (16 if large else 8)
                side, normal = axis(t + pi / 2), axis(t)
                ridge = np.array(
                    [[x, y, z] + normal * (r + 0.10 * collar) for y, r in course[:-1]]
                )
                for sign in (-1, 1):
                    edge = (
                        ridge - normal * 0.17 * collar + side * (sign * 0.18 * collar)
                    )
                    strip(
                        trim, ridge if sign < 0 else edge, edge if sign < 0 else ridge
                    )
        if large:
            lantern(x, z, 164.94, 15.2, 1.92)
        else:
            lantern(x, z, 140.6, 6.6, 1.17)

    # Nave and crossing have curved barrel roofs. The front gable is
    # at +45.5 m, the porch extends to +52.7 m in the IGN roof outline.
    def barrel(width, z0, z1, edge, peak, angle):
        u, d = axis(angle + pi / 2), axis(angle)
        centre_z = 13.95
        c = np.array([0.0, 0.0, centre_z])
        box(
            stone,
            0 if angle == 0 else (z1 + z0) / 2,
            centre_z + (z0 + z1) / 2 if angle == 0 else centre_z,
            width,
            z1 - z0,
            91.8 if angle == 0 else 91.7,
            edge,
            angle,
        )
        p = np.linspace(-1, 1, 19 if near else 9)
        profile = (
            c
            + p[:, None] * u * width / 2
            + (edge + (peak - edge) * np.sqrt(1 - p * p))[:, None] * up
        )
        a, b = profile + d * z1, profile + d * z0
        strip(roof, a, b)
        for end, s in ((a, 1), (b, -1)):
            for x1, x2 in pairwise(end):
                face(
                    stone,
                    (end[0] + end[-1]) / 2,
                    x2 if s > 0 else x1,
                    x1 if s > 0 else x2,
                )
            if near or angle == 0:
                # Return the moulding into the masonry behind it.
                cap = end + up * 0.16 + d * s * 0.24
                sill = end - up * 0.54 + d * s * 0.24
                strip(trim, sill if s > 0 else cap, cap if s > 0 else sill)
                strip(pale, cap, cap - d * s * 0.51)
                strip(inset, sill - d * s * 0.51, sill)

    barrel(21.3, -24.4, 31.55, 119.45, 128.89, 0.0)
    barrel(20.7, -26.0, 26.0, 119.8, 127.58, pi / 2)
    # Flanking chapels and side aisles.
    for s in (-1, 1):
        box(stone, s * 15.3, 16.9, 11.4, 44.1, 92.4, 113.8)
        box(trim, s * 15.3, 16.9, 12.1, 44.6, 113.8, 114.45)
        for z in (-1.0, 28.4):
            dome(14.55 * s + 0.27, z, False)
        # Buttresses and the paired lancets below the two south turrets.
        box(trim, s * 15.65, 38.96, 10.36, 0.53, 105.66, 106.12, bottom=True)
        for x in (11.52, 15.52, 19.52):
            box(stone, x * s, 39.05, 0.68, 0.82, 95.0, 114.2)
            box(trim, x * s, 39.08, 0.88, 0.94, 111.65, 112.24, bottom=True)
        for x in (12.74, 14.28, 16.76, 18.30):
            arch(x * s, 39.07, 0, 100.25, 104.46, 0.56, 0.18)
            if near:
                arch(x * s, 39.07, 0, 107.48, 110.58, 0.48, 0.15)
        if near:
            for z in (-3.0, 0.5, 27.4, 30.9, 34.4, 37.9):
                arch(21.05 * s, z, s * pi / 2, 102.2, 110.3, 0.96, 0.29)
        # Transept triplets and projecting pilasters.
        for k in range(-2, 3):
            arch(
                s * 26.07,
                13.95 + 3.45 * k,
                s * pi / 2,
                106.7,
                123.4 - abs(k) * 1.44,
                1.13,
                0.37,
            )
        for z in (4.38, 23.52):
            box(trim, 26.06 * s, z, 1.06, 1.36, 94.8, 121.15)
    dome(0.34, 13.82, True)

    # Rounded ambulatory north of the crossing and its five apsidal chapels.
    lathe(
        stone,
        0,
        -12.6,
        [
            (91.5, 22.64),
            (113.8, 22.64),
            (114.38, 23.03),
            (114.85, 23.03),
            (117.1, 14.4),
            (117.2, 0),
        ],
        48 if near else 24,
    )
    lathe(
        pale,
        0,
        -12.6,
        [
            (115.35, 12.6),
            (119.7, 12.6),
            (120.16, 12.9),
            (121.12, 12.2),
            (122.24, 9.3),
            (124.82, 4.1),
            (127.08, 0),
        ],
        32 if near else 16,
    )
    for k in (-2, -1, 0, 1, 2):
        t = pi + 0.58 * k
        dx, _, dz = axis(t) * 20.3
        z = -12.6 + dz
        lathe(
            stone,
            dx,
            z,
            [
                (92, 5.6),
                (112, 5.6),
                (112.6, 5.88),
                (113.12, 5.88),
                (116.6, 1.14),
                (116.95, 0),
            ],
            16 if near else 10,
        )
        if near:
            for j in (-1, 0, 1):
                a = t + 0.56 * j
                x1, _, z1 = axis(a) * 5.67
                arch(dx + x1, z + z1, a, 99.2, 108.1, 0.94, 0.33)

    # Separate campanile. Paired belfry openings beneath a stone spire.
    cz = -40.53
    box(stone, 0, cz, 10.36, 10.32, 91.38, 160.2)
    for y, h in ((119.7, 0.64), (132.4, 0.78), (145.45, 0.75), (158.3, 1.06)):
        box(trim, 0, cz, 11.06, 11.08, y, y + h, bottom=True)
    for i in range(4):
        t = i * pi / 2
        a, b = axis(t), axis(t + pi / 2)
        for y, top, r in ((134.13, 142.8, 1.34), (147.53, 155.61, 1.47)):
            for s in (-1, 1):
                x, _, z = a * 5.25 + b * 2.08 * s
                arch(x, z + cz, t, y, top, r, 0.36, dark, 0.31, 8)
                if near:
                    for high in np.arange(y + 0.64, top, 0.84):
                        dx, _, dz = a * 0.115
                        box(
                            inset,
                            x + dx,
                            z + cz + dz,
                            r * 1.97,
                            0.13,
                            high,
                            high + 0.19,
                            t,
                        )
        if near:
            arch(a[0] * 5.23, cz + a[2] * 5.23, t, 122.4, 129.3, 0.76, 0.29)
    # The 84 m campanile ends in a chemin de ronde, a conical roof
    # and a distinct lantern. Keep its silhouette even in the far mesh.
    for i in range(4):
        t = i * pi / 2
        a, _, b = axis(t) * 5.43
        parapet(a, cz + b, t, 9.38, 159.58, 1.03, 12)
    for x in (-4.65, 4.65):
        for z in (-4.65, 4.65):
            box(trim, x, cz + z, 1.44, 1.44, 119.8, 161.1)
            lathe(trim, x, cz + z, [(160.8, 0.82), (162.5, 0.82), (164.05, 0)], 8)
    lathe(
        stone,
        0,
        cz,
        [
            (159.4, 5.03),
            (162.42, 5.03),
            (162.72, 5.42),
            (163.42, 5.42),
            (164.86, 4.97),
            (167.3, 4.12),
            (170.41, 3.03),
            (174.12, 2.19),
            (175.13, 1.8),
            (175.4, 0),
        ],
        24 if near else 12,
    )
    if near:
        arcades(0, cz, 5.03, 24, 160.73, 161.9, 0.38, 0.11)
    lantern(0, cz, 174.68, 6.59, 1.18)

    # The central bay and two lateral recesses are divided by shafts.
    # Slim octagonal turrets crown both corners of the south gable.
    for x in (-9.56, 9.56):
        lathe(
            stone,
            x,
            45.37,
            [
                (96.6, 1.06),
                (116.2, 1.06),
                (116.4, 1.25),
                (116.8, 1.25),
                (117.1, 1.05),
                (123.9, 1.05),
                (124.3, 1.28),
                (124.76, 1.28),
                (125.9, 1.11),
                (126.9, 0.73),
                (127.74, 0.18),
                (127.8, 0),
            ],
            8,
        )
        cross(x, 45.37, 127.59, 1.59)
        if near:
            for n in (0, 1, -1, 2, -2):
                t = n * pi / 4
                dx, _, dz = axis(t) * 1.09
                arch(x + dx, 45.37 + dz, t, 119.35, 122.41, 0.18, 0.10, dark, 0.11)
    for sign in (-1, 1):
        x = sign * 5.64
        arch(x, 45.62, 0, 111.86, 119.61, 1.94, 0.44, inset, 0.43, 12)
        arch(x, 45.74, 0, 112.34, 117.88, 0.78, 0.19, glass, 0.23, 8)
        if near:
            # Sculpted tympana and deeply set jambs.
            for k in (-1, 1):
                colonnette(x + k * 2.15, 46.13, 111.9, 119.75, 0.23)
            box(trim, x, 45.93, 2.79, 0.44, 118.84, 119.31, bottom=True)
            for k in (-1, 0, 1):
                y = 121.23 - abs(k) * 0.41
                lathe(
                    pale,
                    x + 0.72 * k,
                    45.92,
                    [
                        (119.31, 0.33),
                        (y - 0.65, 0.31),
                        (y - 0.49, 0.16),
                        (y - 0.25, 0.23),
                        (y, 0),
                    ],
                    8,
                )
    arch(0, 45.61, 0, 111.82, 120.93, 2.54, 0.62, shadow, 0.52, 14)
    arch(0, 45.79, 0, 112.25, 120.86, 2.05, 0.26, glass, 0.27, 12)
    if near:
        for i in range(-2, 3):
            box(patina, i * 0.77, 45.89, 0.087, 0.13, 112.25, 122.82 - 0.34 * abs(i))
        for y in (113.6, 115.5, 117.4, 119.3, 121.2):
            box(patina, 0, 45.93, 4.02, 0.106, y, y + 0.10)
        for s in (-1, 1):
            colonnette(2.84 * s, 46.18, 111.91, 120.95, 0.26)
    box(trim, 0, 45.81, 17.42, 0.88, 111.54, 111.97, bottom=True)
    # Raised niche above the roof ridge. Its curved stone back encloses
    # the upper part of the window, otherwise it would float over the gable.
    t = np.linspace(pi, 0, 17 if near else 9)
    front = (
        np.array([0, 130.3, 45.88]) + np.stack((np.cos(t), np.sin(t), 0 * t), 1) * 2.65
    )
    back = front - [0, 0, 2.62]
    strip(pale, front, back)
    for section, sign in ((front, 1), (back, -1)):
        foot = section.copy()
        foot[:, 1] = 127.0
        strip(stone, foot if sign > 0 else section, section if sign > 0 else foot)
    box(stone, 0, 44.57, 5.3, 2.62, 125, 127)
    for i in (0, -1):
        a, b = front[i], back[i]
        face(stone, a, b, b - up * 3.3, a - up * 3.3)
    arch(0, 45.97, 0, 123.7, 130.3, 2.06, 0.53, inset, 0.43, 12)
    box(trim, 0, 45.86, 4.4, 1.7, 123.15, 124.21, bottom=True)
    lathe(
        trim,
        0,
        46.6,
        [
            (124.2, 0.95),
            (125, 0.94),
            (128.5, 0.59),
            (128.97, 1.12),
            (129.5, 0.39),
            (130.1, 0.47),
            (130.58, 0.35),
            (130.75, 0),
        ],
        10,
    )
    if near:
        box(trim, -0.97, 46.78, 1.18, 0.44, 128.6, 129.11, bottom=True)
        box(trim, -1.45, 46.78, 0.38, 0.42, 128.98, 130.2, bottom=True)
    # Gable over the blessing figure and stone finial. The two
    # sloping copings cover the lunette without obscuring it.
    for sign in (-1, 1):
        a = np.array([0.0, 133.86, 46.21])
        b = np.array([sign * 2.85, 131.62, 46.21])
        low = np.array([0.0, 0.43, 0.0])
        inward = np.array([0.0, 0.0, 1.35])
        if sign < 0:
            a, b = b, a
        face(trim, a - low, b - low, b, a)
        face(trim, a, b, b - inward, a - inward)
        face(inset, a - low - inward, b - low - inward, b - low, a - low)
        face(pale, a - inward, b - inward, b - low - inward, a - low - inward)
        outer = a if sign < 0 else b
        q = [outer, outer - inward, outer - low - inward, outer - low]
        face(trim, *(q if sign < 0 else q[::-1]))
    for z, facing in ((46.04, 1), (44.99, -1)):
        tri = [(-2.66, 131.35, z), (2.66, 131.35, z), (0.0, 133.53, z)]
        face(stone, *(tri if facing > 0 else tri[::-1]))
    box(trim, 0, 45.68, 0.83, 0.87, 132.54, 134.26, bottom=True)
    # Strong carved string course immediately below the central niche.
    box(pale, 0, 45.96, 6.83, 0.93, 123.51, 124.15, bottom=True)
    for sign in (-1, 1):
        box(trim, 2.77 * sign, 45.86, 0.48, 0.87, 124.06, 131.65, bottom=True)
        if near:
            colonnette(sign * 2.35, 46.47, 124.2, 130.23, 0.17)
            box(pale, sign * 5.73, 45.69, 5.63, 0.54, 122.46, 122.98, bottom=True)
            for x in (3.68, 4.52, 5.36, 6.20, 7.04, 7.88):
                box(
                    inset,
                    sign * x,
                    45.71,
                    0.27,
                    0.42,
                    122.07,
                    122.46,
                    bottom=True,
                    top=False,
                )
    # Vaulted side openings return into the front piers. Keep the
    # longitudinal flight passage under the porch open on both sides.
    for sign in (-1, 1):
        t = np.linspace(pi, 0, 13 if near else 7)
        arc = np.stack(
            (0 * t + sign * 11.11, 105.6 + np.sin(t) * 2.84, 48.55 + np.cos(t) * 2.86),
            1,
        )
        # Outward front face, downward soffit on either side.
        if sign > 0:
            arc = arc[::-1]
        cap = arc.copy()
        cap[:, 1] = 109.41
        rear = arc - [sign * 0.68, 0, 0]
        strip(stone, arc, cap)
        strip(inset, rear, arc)
        if near:
            outer = arc.copy()
            outer[:, 0] += sign * 0.18
            outer[:, 1] = 105.6 + 1.12 * (arc[:, 1] - 105.6)
            outer[:, 2] = 48.55 + 1.11 * (arc[:, 2] - 48.55)
            strip(trim, arc, outer)
    box(trim, 0, 48.87, 22.32, 8.1, 109.41, 110.23, bottom=True)
    parapet(0, 52.8, 0, 15.48, 110.22, 1.17, 25)
    for x in (-7.0, 0.0, 7.0):
        arch(x, 45.62, 0, 98.0, 103.36, 2.61, 0.36, dark, 0.39, 10)
        # Recessed paired bronze doors, lintel and sculpted tympanum.
        for sign in (-1, 1):
            cx = x + sign * 0.998
            box(door, cx, 45.79, 1.91, 0.23, 98.45, 103.3)
            if near:
                for lo, hi in ((98.79, 100.91), (101.09, 101.69), (101.87, 102.99)):
                    box(patina, cx, 45.958, 1.53, 0.128, lo, hi, bottom=True)
                    box(
                        door,
                        cx,
                        46.04,
                        1.28,
                        0.091,
                        lo + 0.106,
                        hi - 0.106,
                        bottom=True,
                    )
                box(
                    patina,
                    cx - sign * 0.61,
                    46.12,
                    0.137,
                    0.18,
                    99.81,
                    100.37,
                    bottom=True,
                )
                colonnette(x + sign * 2.34, 46.07, 98.61, 103.38, 0.22)
        box(inset, x, 45.94, 4.24, 0.45, 103.29, 103.79, bottom=True)
        if near:
            for k in range(-2, 3):
                y = 105.77 - abs(k) * 0.39
                lathe(
                    inset,
                    x + k * 0.75,
                    45.94,
                    [
                        (103.79, 0.33),
                        (y - 0.55, 0.25),
                        (y - 0.38, 0.15),
                        (y - 0.22, 0.22),
                        (y, 0),
                    ],
                    8,
                )
        # Horizontal soffit closes the arch between the intrados and terrace.
        t = np.linspace(pi, 0, 17 if near else 9)
        a = (
            np.array([x, 105.6, 52.4])
            + np.stack((np.cos(t), np.sin(t), 0 * t), 1) * 2.87
        )
        b = a - [0, 0, 6.95]
        cap = a.copy()
        cap[:, 1] = 109.41
        strip(stone, a, cap)
        strip(inset, b, a)
        for k in (0, -1):
            # Each jamb returns to the rear wall above the spring line.
            # Stop exactly at the back edge of the freestanding pier.
            front = a[k] - [0, 0, 0.99]
            p, q = (front, b[k]) if k == 0 else (b[k], front)
            face(inset, p, q, q + up * 3.81, p + up * 3.81)
        if near:
            outer = (
                np.array([x, 105.6, 52.54])
                + np.stack((np.cos(t), np.sin(t), 0 * t), 1) * 3.29
            )
            strip(trim, a, outer)
    for x in (-10.5, -3.5, 3.5, 10.5):
        box(stone, x, 52.0, 1.26, 1.18, 98.0, 109.41, top=False)
        box(stone, x, 52.07, 1.42, 1.52, 98.61, 100.42)
        box(trim, x, 52.11, 1.62, 1.71, 100.4, 100.74, bottom=True)
        box(trim, x, 52.13, 1.58, 1.66, 105.38, 105.71, bottom=True)
        if near:
            for sign in (-1, 1):
                lathe(
                    trim,
                    x + 0.36 * sign,
                    52.64,
                    [
                        (100.72, 0.36),
                        (100.95, 0.36),
                        (101.21, 0.25),
                        (104.97, 0.25),
                        (105.39, 0.36),
                        (105.74, 0.36),
                        (105.75, 0),
                    ],
                    10,
                )
    # The game terrain reaches 97.00 m at the foot of the stairs.
    # Keep every tread above it and bury the bottom riser in the plaza.
    landing = 98.62
    box(stone, 0, 48.885, 22.86, 7.69, 95.4, landing)
    # Share tread vertices between risers rather than stack closed boxes.
    for i in range(12):
        y = landing - i * 0.139
        back = 52.73 + i * 0.42
        a = np.array([[-11.43, y, back], [11.43, y, back]])
        b = a + [0, 0, 0.42]
        strip(stone, b, a)
        strip(pale, b - up * (0.139 if i < 11 else 0.55), b)
        for k in (0, 1):
            c, d = (a[k], b[k]) if k else (b[k], a[k])
            face(stone, c, d, [d[0], 95.4, d[2]], [c[0], 95.4, c[2]])

    # Bronze silhouettes. Lofts allow both horses' necks to lean forward
    # with a continuous silhouette in side view.
    def figure(x, z, sections):
        phi = np.linspace(0, 2 * pi, 13 if near else 7)
        last = None
        for y, dz, w, length in sections:
            line = np.stack(
                (x + w * np.sin(phi), y + 0 * phi, z + dz + length * np.cos(phi)), 1
            )
            if last is not None:
                strip(bronze, last, line)
            last = line

    for sign in (-1, 1):
        x, z = sign * 9.39, 51.61
        box(stone, x, z, 3.4, 3.37, 110.23, 111.48, top=False)
        box(trim, x, z, 3.62, 3.56, 111.48, 111.88, bottom=True)
        figure(
            x,
            z,
            [
                (113.19, 0, 0, 0),
                (113.41, 0, 0.53, 1.52),
                (114.12, 0, 0.73, 1.85),
                (114.85, 0, 0.45, 1.61),
                (114.92, 0, 0, 0),
            ],
        )
        for s in (-1, 1):
            for d in (-1, 1):
                figure(
                    x + s * 0.36,
                    z + d * 1.14,
                    [
                        (111.86, 0.13, 0.2, 0.22),
                        (112.22, 0.04, 0.14, 0.15),
                        (112.89, -d * 0.13, 0.14, 0.19),
                        (113.71, -d * 0.01, 0.28, 0.46),
                        (114.18, 0, 0.32, 0.45),
                        (114.60, 0, 0, 0),
                    ],
                )
        figure(
            x,
            z,
            [
                (114.0, 1, 0.52, 0.62),
                (114.4, 1.29, 0.56, 0.63),
                (115.56, 1.54, 0.34, 0.49),
                (115.95, 1.5, 0.29, 0.45),
                (116.19, 1.5, 0, 0),
            ],
        )
        figure(
            x,
            z,
            [
                (114.92, 2.38, 0, 0),
                (115.10, 2.24, 0.22, 0.33),
                (115.53, 1.98, 0.33, 0.41),
                (116.0, 1.72, 0.38, 0.37),
                (116.18, 1.72, 0, 0),
            ],
        )
        if near:
            for k in (-1, 1):
                figure(
                    x + k * 0.19,
                    z,
                    [(115.99, 1.68, 0.115, 0.145), (116.51, 1.62, 0, 0)],
                )
        lathe(
            bronze,
            x,
            z - 0.36,
            [
                (114.0, 0.65),
                (115.77, 0.57),
                (116.12, 0.33),
                (116.48, 0.46),
                (117.0, 0.34),
                (117.18, 0),
            ],
            8,
        )
        if near:
            # Raised swords to the inner side of each rider, tails and saddle.
            figure(
                x,
                z,
                [
                    (112.29, -1.59, 0, 0),
                    (112.7, -1.78, 0.24, 0.2),
                    (113.71, -1.72, 0.23, 0.22),
                    (114.53, -1.21, 0.26, 0.24),
                ],
            )
            for side in (-1, 1):
                figure(
                    x + side * 0.61,
                    z,
                    [
                        (113.19, 0.40, 0, 0),
                        (113.38, 0.36, 0.16, 0.34),
                        (114.67, 0.19, 0.22, 0.36),
                        (115.1, -0.23, 0.14, 0.36),
                        (115.22, -0.25, 0, 0),
                    ],
                )
            box(
                bronze,
                x - sign * 0.48,
                z - 0.04,
                0.34,
                0.7,
                115.34,
                115.65,
                bottom=True,
            )
            box(bronze, x - sign * 0.62, z + 0.21, 0.14, 0.14, 114.97, 118.21)
            box(
                gold, x - sign * 0.62, z + 0.21, 0.78, 0.22, 115.75, 115.86, bottom=True
            )

    parts = []
    for (kind, finish, colour), triangles in groups.items():
        p = np.asarray(triangles).reshape(-1, 3)
        p[:, [0, 2]] = p[:, [0, 2]] @ axes.T + centre
        parts.append(mesh(p, kind, colour, params=finish))
    return np.concatenate(parts)
