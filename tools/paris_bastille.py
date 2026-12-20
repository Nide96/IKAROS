"""Reconcile the July Column and the opera workshops in the shared GLB.

Metric coordinates in IKAROS's Lambert-93 frame. Profiles digitised from the
cached IGN MNT/MNH and BD ORTHO tile 7-2, not design plans. Both LODs meet the
same roof and plinth heights. Leave the entrance, rotunda and fly tower alone.
"""

from collections import defaultdict

import mapbox_earcut
import numpy as np

JULY_XZ = np.array([5808.974, 456.467])


def july_datum(ground, offset):
    # Terrain inside the shaft is unreliable. Use the apron beyond the steps.
    col, row = np.rint(JULY_XZ + offset).astype(int)
    z, x = np.mgrid[row - 15 : row + 15, col - 15 : col + 15]
    r = np.hypot(x + 0.5 - offset[0] - JULY_XZ[0], z + 0.5 - offset[1] - JULY_XZ[1])
    return np.median(ground[z, x][(r >= 11) & (r <= 14)])


def refine(v, near, mesh, frame):
    # (landing material, finish, colour), see paris_monuments.shade().
    stone = 21, 0, (200, 201, 193)
    edge = 21, 5, (194, 193, 184)
    slate = 22, 1, (127, 132, 135)
    zinc = 22, 3, (93, 107, 118)
    glazing = 19, 2, (101, 146, 156)
    dark = 22, 3, (58, 72, 81)
    groups = defaultdict(list)

    def at(pos, y):
        return [pos[0], y, pos[1]]

    def quad(key, a, b, c, d):
        groups[key].extend(((a, b, c), (a, c, d)))

    def wall(key, a, b, low, high):
        quad(key, at(a, low), at(a, high), at(b, high), at(b, low))

    def terrace(points, height, finish=slate, base=13.45):
        points = np.asarray(points, float)
        if (
            np.sum(
                points[:, 0] * np.roll(points[:, 1], -1)
                - points[:, 1] * np.roll(points[:, 0], -1)
            )
            < 0
        ):
            points = points[::-1].copy()
        indices = mapbox_earcut.triangulate_float64(
            points, np.array([len(points)], "u4")
        ).reshape(-1, 3)
        for i, j, k in indices:
            groups[finish].append(
                (at(points[i], height), at(points[k], height), at(points[j], height))
            )
        for a, b in zip(points, np.roll(points, -1, axis=0)):
            # Architectural courses replace slices of the wall itself.
            # No parallel decals or intersecting ribbon faces.
            if near and height - base > 3:
                wall(stone, a, b, base, height - 1.08)
                wall(dark, a, b, height - 1.08, height - 0.34)
                wall(edge, a, b, height - 0.34, height)
            else:
                wall(stone, a, b, base, height)

    # Paved apron under all three steps. Cover the inner DEM depression
    # without flattening the public street or painting over the first step.
    count = 72 if near else 36
    angles = np.arange(count) * 2 * np.pi / count
    terrace(
        JULY_XZ + 11.55 * np.column_stack((np.cos(angles), np.sin(angles))),
        12.24,
        edge,
        10.05,
    )

    # East terraces, from the glass rotunda towards the stage service wing.
    # Their original 4.5 m plinth stays in place under the additions.
    terrace(
        [
            (5923.6, 528.9),
            (5926.3, 527.5),
            (5934, 540.2),
            (5969.4, 590.4),
            (5972.5, 591.1),
            (5983.4, 616.7),
            (5979.3, 625.1),
            (5974.5, 622.6),
            (5955.8, 588.3),
        ],
        31.48,
    )
    terrace(
        [
            (5979.3, 625.1),
            (5944.0, 693.4),
            (5937.6, 671.0),
            (5943, 667.5),
            (5934.5, 651.5),
            (5954.6, 640.4),
            (5956.4, 643.3),
            (5967.0, 618.4),
        ],
        28.15,
    )
    terrace(
        [(5967.5, 621.3), (5971.7, 623.7), (5963.8, 639.6), (5959.2, 637.2)],
        42.26,
        slate,
        27.98,
    )
    terrace(
        [(5934.6, 651.6), (5954.4, 640.6), (5960.1, 650.2), (5940.1, 661.6)],
        35.12,
        slate,
        27.92,
    )
    terrace([(5921.4, 615.5), (5931.8, 609.8), (5945.3, 634.7), (5935.2, 640.4)], 39.62)
    terrace(
        [
            (5910.4, 709.9),
            (5930.5, 698.3),
            (5941.6, 712.7),
            (5931.8, 734.2),
            (5924.4, 709.9),
            (5910.1, 713.4),
        ],
        35.9,
    )

    # Southern hall, BD TOPO BATIMENT0000000240742020. Transverse glazed
    # roof bays and an eastern sloping metal roof visible on the orthophoto.
    nw, ne, se, sw = np.array(
        [[5903.05, 716.2], [5925.1, 710.2], [5943.82, 780.12], [5922.5, 786.12]]
    )

    def hall(u, s):
        return (1 - s) * ((1 - u) * nw + u * ne) + s * ((1 - u) * sw + u * se)

    terrace([nw, ne, se, sw], 29.4, zinc)
    terrace(
        [nw, ne, hall(1, 0.35), hall(0.72, 0.35), hall(0.72, 1), sw], 37.2, zinc, 29.4
    )
    # The north section extends across the width of the hall. Complete the
    # eastern pitch independently of the direction of the adjacent façade.
    for i in range(20):
        s, t = i / 20, (i + 1) / 20
        width = 1.0 if i < 7 else 0.72
        high = 38.82
        low = 37.42
        a, b, c, d = [hall(*p) for p in [(0, s), (0, t), (width, t), (width, s)]]
        # Subdivide the roof plane for the metal cap instead of laying a
        # second surface over glass. Adjacent bays share a single riser.
        if near:
            a2, d2 = hall(0, s + 0.003), hall(width, s + 0.003)
            lip = high - 0.06 * (high - low)
            quad(dark, at(a, high), at(a2, lip), at(d2, lip), at(d, high))
            quad(glazing, at(a2, lip), at(b, low), at(c, low), at(d2, lip))
        else:
            quad(glazing, at(a, high), at(b, low), at(c, low), at(d, high))
        wall(dark, a, d, low if i else 37.2, high)
        quad(edge, at(a, 37.2), at(b, 37.2), at(b, low), at(a, high))
        quad(edge, at(d, high), at(c, low), at(c, 37.2), at(d, 37.2))
        if i == 19:
            wall(edge, c, b, 37.2, low)
        elif i == 6:
            wall(edge, c, hall(0.72, t), 37.2, low)

    # Sheeted slope alongside the last thirteen bays.
    a, b, c, d = hall(0.72, 0.35), hall(0.72, 1), se, hall(1, 0.35)
    quad(zinc, at(a, 37.29), at(b, 37.29), at(c, 30.04), at(d, 30.04))
    wall(edge, d, c, 29.4, 30.04)
    quad(stone, at(a, 37.29), at(d, 30.04), at(d, 29.4), at(a, 29.4))
    quad(stone, at(c, 30.04), at(b, 37.29), at(b, 29.4), at(c, 29.4))

    return np.concatenate(
        [v]
        + [
            mesh(tris, kind, colour, params=finish)
            for (kind, finish, colour), tris in groups.items()
        ]
    )
