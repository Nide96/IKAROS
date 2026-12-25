"""Hand-built Montmartre shopfronts. See docs/v73/butte.md for the survey.

Local coordinates are metres along the wall, altitude, projection towards
the street. Keep the existing slopes, corner footprints and pitched roofs.
"""

from itertools import pairwise
from math import cos, hypot, sin, tau

import numpy as np
from paris_cite_letters import GLYPHS
from paris_halles import nearby
from paris_halles_mesh import CLOSE, FAR, MID, TRIM, plane
from paris_montmartre import GLASS, GRILLE, wall_panel
from paris_paroisses import course

PINK = (0, (231, 154, 145))
MILK = (0, (241, 233, 211))
CREAM = (0, (224, 214, 189))
BRASS = (0, (226, 179, 91))
PINE = (0, (36, 90, 72))
SAGE = (0, (74, 124, 91))
TEAL = (0, (26, 69, 66))
WINE = (0, (113, 32, 38))
RED = (0, (180, 39, 43))
SLATE = (0, (36, 41, 39))
STEMS = (0, (53, 101, 48))
PINK_FLOWER = (0, (226, 96, 123))

# Exact outer endpoints of the IKAROS parcel mesh, including the small
# bevel at the entrance. The two streets at the Consulat use distinct tiles.
ROSE = (
    (3672.5, -3437.805),
    (3670.9, -3435.505),
    (3677.7, -3429.705),
    (3680.1, -3428.905),
    (3679.9, -3435.305),
)
CONSULAT = (
    (3700.6, -3330.605),
    (3687.3, -3332.305),
    (3686.1, -3327.305),
    (3713.2, -3320.305),
)


def plaster(patch, source):
    """Retint the original twelve triangles instead of stacking opaque walls."""
    for idx, layer, detail, size, _, mesh in nearby(
        source, (3676, -3435, 3691, -3329), include_relief=False
    ):
        if idx != 15200:
            continue
        if idx in patch.structures or idx in patch.records or layer != 1 or detail:
            raise ValueError("Unexpected Montmartre parcel")
        data = mesh.copy()
        p = data["p"][:, :, [0, 2]]
        for outline, mat in ((ROSE, PINK), (CONSULAT[:3], CREAM)):
            for a, b in pairwise(outline):
                # Require the endpoints on both triangles and no third parcel.
                da, db = (np.linalg.norm(p - v, axis=2) < 0.003 for v in (a, b))
                # Exclude the gable infill above the eaves on the same line.
                match = da.any(axis=1) & db.any(axis=1) & (da | db).all(axis=1)
                match &= (data["id"] == 15).all(axis=1)
                if match.sum() != 2:
                    raise ValueError(f"Street frontage has changed at {a}")
                data["id"][match] = mat[0]
                data["rgb"][match] = mat[1]
                data["tag"][match] = 0
        patch.replace(idx, len(mesh), size, layer, detail, data)
        return
    raise ValueError("Missing Montmartre parcel")


def sign(g, f, title, u, h, width, cap, d, paint, italic=0.0):
    """Flat strokes on the wall. Adjacent runs share the same paint."""
    glyphs = dict(GLYPHS, É=(*GLYPHS["E"], "36 25"), È=(*GLYPHS["E"], "06 15"))
    scale = min(cap / 4, width / (len(title) * 5 - 1))
    for j, ch in enumerate(title):
        if ch == " ":
            continue
        left = (j - len(title) / 2) * 5 + 1
        for line in glyphs[ch]:
            for a, b in pairwise(line.split()):
                x, y = left + int(a[0]), int(a[1]) - 2
                r, t = left + int(b[0]), int(b[1]) - 2
                w = 0.305 / hypot(r - x, t - y)
                dx, dy = (t - y) * w, (x - r) * w

                def at(xx, yy):
                    return f(u + (xx + italic * yy) * scale, h + yy * scale, d)

                g.quad(
                    at(x + dx, y + dy),
                    at(r + dx, t + dy),
                    at(r - dx, t - dy),
                    at(x - dx, y - dy),
                    paint,
                    TRIM,
                )


def garden(g, f, u, h, width, d=0.24):
    """Window boxes and small flower clusters, only on the close approach."""
    a, b = u - width / 2, u + width / 2
    g.beam(f(a, h, d), f(b, h, d), 0.19, SLATE, CLOSE, 0.135, True)
    n = max(4, round(width / 0.125))
    for i in range(n):
        x = a + (b - a) * (i + 0.5) / n
        t = h + 0.125 + 0.085 * sin(2.38 * i + 0.6)
        g.tri(
            f(x - 0.12, h + 0.06, d + 0.04),
            f(x + 0.092, h + 0.06, d + 0.04),
            f(x - 0.02, t + 0.11, d + 0.094),
            STEMS if i % 2 else SAGE,
            TRIM,
        )
        g.tri(
            f(x - 0.049, t, d + 0.117),
            f(x, t - 0.057, d + 0.13),
            f(x + 0.052, t + 0.058, d + 0.13),
            (RED, PINK_FLOWER, MILK, RED)[i % 4],
            TRIM,
        )


def sash(g, f, x, a, b, w, shutter=False, rail=False, flowers=False):
    """A recessed double sash, with separate open shutters or a low rail."""
    l, r = x - w / 2, x + w / 2
    wall_panel(g, f, l - 0.08, r + 0.08, a - 0.04, b + 0.045, SLATE, 0.081, MID)
    wall_panel(g, f, l, r, a, b, GLASS, 0.11, MID)
    for u in (l, x, r):
        wall_panel(g, f, u - 0.029, u + 0.029, a, b, MILK, 0.133, CLOSE)
    for h in (a, a + (b - a) * 0.36, a + (b - a) * 0.69, b):
        wall_panel(g, f, l, r, h - 0.023, h + 0.023, MILK, 0.148, CLOSE)
    course(g, f, l - 0.12, r + 0.12, a - 0.06, 0.118, 0.218, MILK, MID)
    if shutter:
        wood, trim = (PINE, SAGE) if shutter is True else shutter
        for edge, s in ((l, -1), (r, 1)):
            u, v = sorted((edge + s * 0.082, edge + s * (0.07 + 0.45 * w)))
            wall_panel(g, f, u, v, a, b, wood, 0.117, MID)
            for y in (a + 0.155, b - 0.16):
                wall_panel(g, f, u, v, y - 0.044, y + 0.044, trim, 0.146, CLOSE)
            g.beam(
                f(u + 0.035, a + 0.18, 0.155),
                f(v - 0.035, b - 0.19, 0.155),
                0.038,
                trim,
                TRIM,
            )
    if rail:
        for y in (a + 0.11, a + 0.52):
            g.beam(f(l - 0.1, y, 0.279), f(r + 0.1, y, 0.279), 0.047, GRILLE, CLOSE)
        for i in range(9):
            u = l + w * i / 8
            wall_panel(
                g, f, u - 0.015, u + 0.015, a + 0.1, a + 0.52, SLATE, 0.265, TRIM
            )
    if flowers:
        garden(g, f, x, a + 0.127, w + 0.1, 0.293)


def lamp(g, f, u, y):
    g.beam(f(u, y, 0.02), f(u, y, 0.49), 0.046, GRILLE, CLOSE)
    g.beam(f(u, y - 0.31, 0.02), f(u, y, 0.42), 0.037, GRILLE, TRIM)
    x, z, _ = f(u, y, 0.445)
    g.post((x, z), 0.11, y - 0.285, y - 0.07, (14, (246, 200, 132)), CLOSE, 5)
    g.post((x, z), 0.151, y - 0.072, y + 0.014, SLATE, CLOSE, 5)
    g.post((x, z), 0.128, y - 0.317, y - 0.284, GRILLE, CLOSE, 5)


def slate(g, f, u, base, d):
    wall_panel(g, f, u - 0.265, u + 0.265, base, base + 0.934, BRASS, d, CLOSE)
    wall_panel(
        g, f, u - 0.233, u + 0.233, base + 0.035, base + 0.9, SLATE, d + 0.013, CLOSE
    )
    for i in range(8):
        y = base + 0.81 - i * 0.092
        wall_panel(
            g,
            f,
            u - 0.171,
            u + 0.17 - (i % 3) * 0.035,
            y,
            y + 0.021,
            MILK if i else BRASS,
            d + 0.025,
            TRIM,
        )


def display(g, f, u, w, b, t, n, door, wood, depth=0.12):
    """A continuous room from the game's interior atlas behind the mullions."""
    a = u - w / 2
    for j in range(n):
        l = a + w * j / n
        r = a + w * (j + 1) / n
        bottom = b + (0.15 if j == door else 0.57)
        v = (t - bottom) / (t - b)
        start = (j % 3) / 3
        g.quad(
            f(l + 0.06, bottom, depth),
            f(r - 0.06, bottom, depth),
            f(r - 0.06, t, depth),
            f(l + 0.06, t, depth),
            (45, (61, 73, 78), 8 + j // 3),
            MID,
            ((start, v), (start + 1 / 3, v), (start + 1 / 3, 0), (start, 0)),
        )
        for h in (bottom, t - 0.47, t):
            wall_panel(g, f, l, r, h - 0.027, h + 0.026, wood, depth + 0.029, CLOSE)
        wall_panel(g, f, l - 0.044, l + 0.044, bottom, t, wood, depth + 0.042, CLOSE)
        if j == door:
            g.beam(
                f(r - 0.19, b + 0.85, depth + 0.081),
                f(r - 0.19, b + 1.23, depth + 0.081),
                0.044,
                BRASS,
                TRIM,
            )
        else:
            wall_panel(
                g,
                f,
                l + 0.105,
                r - 0.105,
                b + 0.13,
                b + 0.431,
                wood,
                depth + 0.016,
                CLOSE,
            )


def rose(g):
    frames = [plane(a, b) for a, b in pairwise(ROSE)]
    for (f, w), y in zip(frames, (90.84, 90.59, 90.53, 90.46), strict=True):
        course(g, f, -0.03, w + 0.02, y - 0.154, 0.152, 0.206, MILK, MID)
        course(g, f, -0.04, w + 0.03, y - 0.036, 0.087, 0.24, GRILLE, MID)
        course(g, f, 0, w, 88.415, 0.082, 0.102, CREAM, CLOSE)
    (end, _), (main, _), (corner, cw), (side, _) = frames
    sash(g, end, 1.43, 88.77, 90.16, 0.84)
    sash(g, main, 0.63, 88.92, 90.14, 0.6)
    sash(g, main, 2.77, 88.86, 90.15, 1.15, True)
    sash(g, main, 5.04, 89.07, 90.12, 0.748)
    sash(g, main, 7.63, 88.71, 90.13, 1.12, True, flowers=True)
    sash(g, side, 3.55, 88.84, 90.02, 1.095, True, flowers=True)
    sash(g, side, 3.55, 86.49, 87.57, 1.12, True)
    for u in (3.53, 5.72):
        sash(g, main, u, 86.4, 87.58, 1.02, True, flowers=True)
    # Small round opening beside the service door.
    for i in range(14):

        def rim(j):
            a = tau * j / 14
            return main(0.55 + 0.232 * cos(a), 86.88 + 0.232 * sin(a), 0.081)

        g.tri(main(0.55, 86.88, 0.081), rim(i), rim(i + 1), GLASS, MID)
        g.beam(rim(i), rim(i + 1), 0.061, MILK, TRIM)
    wall_panel(g, main, 1.17, 2.26, 84.86, 87.56, PINE, 0.065, MID)
    display(g, main, 1.715, 0.86, 85.32, 87.39, 1, 0, SAGE, 0.127)
    # The street gains a metre here. Only the two door thresholds are level.
    course(g, main, 1.1, 2.34, 85.119, 0.174, 0.307, CREAM, MID)
    wall_panel(g, corner, 0.133, cw - 0.187, 85.54, 87.762, TEAL, 0.067, MID)
    display(g, corner, cw * 0.495, cw - 0.412, 85.806, 87.64, 2, 1, PINE, 0.141)
    course(g, corner, 0.091, cw - 0.112, 85.848, 0.129, 0.288, CREAM, MID)
    g.beam(
        corner(cw - 0.04, 85.69, 0.105),
        corner(cw - 0.04, 90.439, 0.105),
        0.094,
        PINE,
        CLOSE,
    )
    g.beam(main(0.083, 84.83, 0.106), main(0.083, 90.413, 0.106), 0.079, GRILLE, CLOSE)
    sign(g, main, "LA MAISON ROSE", 4.72, 88.064, 5.9, 0.355, 0.055, SLATE, 0.25)
    sign(g, side, "LA MAISON ROSE", 3.42, 88.016, 4.35, 0.248, 0.055, SLATE, 0.25)
    sign(g, corner, "CAFÉ", cw * 0.5, 88.113, 1.56, 0.227, 0.061, SLATE)
    # Enamel street plaque, two blackboards and wall lanterns.
    wall_panel(g, side, 0.21, 0.97, 88.713, 89.099, MILK, 0.071, CLOSE)
    wall_panel(g, side, 0.239, 0.941, 88.738, 89.073, (0, (36, 67, 113)), 0.095, CLOSE)
    sign(g, side, "SAULES", 0.58, 88.89, 0.59, 0.092, 0.127, MILK)
    slate(g, main, 8.243, 86.284, 0.155)
    slate(g, side, 1.09, 86.467, 0.236)
    for f, u, y in [
        (main, 2.395, 87.635),
        (main, 7.747, 87.691),
        (side, 1.068, 87.947),
        (side, 5.77, 87.943),
    ]:
        lamp(g, f, u, y)
    # Two short protective posts flank the entrance, clear of the chairs.
    for u, y in ((0.04, 85.79), (cw - 0.041, 85.96)):
        x, z, _ = corner(u, y, 1.41)
        g.post((x, z), 0.054, y - 0.123, y + 0.824, GRILLE, FAR, 7)
        g.post((x, z), 0.083, y + 0.815, y + 0.921, GRILLE, CLOSE, 8)


def consulat(g):
    (north, nw), (front, w), (south, _) = [plane(a, b) for a, b in pairwise(CONSULAT)]
    # Only the first part of the southern return belongs to the café. Its
    # plaster is proud of the continuous 28 m stone wall of the next parcel.
    sw = 8.92
    wall_panel(g, south, 0, sw, 95.885, 105.55, CREAM, 0.048, MID)
    for f, length in ((front, w), (south, sw), (north, nw)):
        for y, gauge, depth in (
            (99.523, 0.13, 0.191),
            (102.09, 0.139, 0.174),
            (105.294, 0.213, 0.23),
            (105.498, 0.097, 0.285),
        ):
            course(
                g,
                f,
                -0.024,
                length + 0.03,
                y,
                gauge,
                depth,
                MILK if y < 105.46 else GRILLE,
                MID,
            )
    for f, n, step, b in ((south, 3, 2.88, 96.22), (north, 5, 2.67, 96.39)):
        for j in range(n):
            x = (j + 0.52) * step
            sash(g, f, x, 99.93, 101.747, 1.131, rail=True)
            sash(g, f, x, 102.91, 104.716, 1.124)
            if f == north and j < 3:
                sash(g, f, x, b + 0.73, b + 2.67, 1.229, True)
    for f, a, t, b, n, door in (
        (front, 0.02, w - 0.02, 96.142, 3, 1),
        (south, 0, sw, 96.192, 6, 2),
        (north, nw - 5.22, nw, 96.328, 3, 1),
    ):
        wall_panel(g, f, a, t, b - 0.37, b + 3.12, WINE, 0.109, MID)
        wall_panel(g, f, a, t, b - 0.17, b + 0.497, TEAL, 0.139, MID)
        display(g, f, (a + t) / 2, t - a - 0.291, b, b + 2.596, n, door, RED, 0.173)
        course(g, f, a, t, b + 2.769, 0.132, 0.289, BRASS, MID)
        if f != front:
            sign(
                g,
                f,
                "LE CONSULAT",
                (a + t) / 2,
                b + 2.969,
                t - a - 0.39,
                0.178,
                0.168,
                MILK,
            )
        else:
            slate(g, f, 0.436, b + 0.623, 0.291)
            slate(g, f, w - 0.439, b + 0.623, 0.291)
    for s in (-1, 1):
        u = (0.5 + s * 0.22) * w
        sash(g, front, u, 102.926, 104.725, 1.169, rail=True, flowers=True)
        sash(g, front, u, 99.929, 101.831, 1.276, rail=True)
        g.quad(
            front(u - 0.75, 101.859, 0.06),
            front(u + 0.75, 101.859, 0.06),
            front(u + 0.75, 101.527, 0.48),
            front(u - 0.75, 101.527, 0.48),
            WINE,
            CLOSE,
        )
        wall_panel(g, front, u - 0.761, u + 0.761, 101.379, 101.542, RED, 0.484, CLOSE)
        wall_panel(g, front, u - 0.761, u + 0.761, 101.398, 101.425, MILK, 0.501, TRIM)
        lamp(g, front, 0.5 * w + s * (0.5 * w - 0.219), 98.51)
    # The shield sits below the name, between the first-floor windows.
    wall_panel(g, front, 0, w, 102.179, 102.844, MILK, 0.08, MID)
    sign(g, front, "LE CONSULAT", w * 0.5, 102.525, w - 0.408, 0.412, 0.135, WINE)
    mid = w * 0.5
    wall_panel(g, front, mid - 0.252, mid + 0.252, 100.95, 101.491, RED, 0.181, CLOSE)
    g.tri(
        front(mid - 0.252, 100.95, 0.181),
        front(mid, 100.737, 0.181),
        front(mid + 0.252, 100.95, 0.181),
        RED,
        CLOSE,
    )
    wall_panel(g, front, mid - 0.174, mid + 0.174, 101.119, 101.21, MILK, 0.217, CLOSE)
    wall_panel(g, front, mid - 0.039, mid + 0.039, 100.931, 101.36, MILK, 0.227, CLOSE)
    # The main awning is part of the solid street mesh. Keep its three
    # outer edges joined and flyable below the scalloped border.
    for i in range(11):
        a, b = i * w / 11, (i + 1) * w / 11
        g.quad(
            front(a, 99.242, 0.171),
            front(b, 99.242, 0.171),
            front(b, 98.754, 1.808),
            front(a, 98.754, 1.808),
            RED if i % 2 == 0 else TEAL,
            FAR,
        )
        wall_panel(g, front, a, b, 98.463, 98.754, WINE, 1.808, FAR)
        g.tri(
            front(a, 98.463, 1.808),
            front((a + b) * 0.5, 98.393, 1.808),
            front(b, 98.463, 1.808),
            WINE,
            CLOSE,
        )
    for u in (0.03, w - 0.03):
        g.beam(front(u, 98.138, 0.19), front(u, 98.684, 1.801), 0.052, GRILLE, CLOSE)
    sign(
        g,
        front,
        "RESTAURANT LE CONSULAT",
        w * 0.5,
        98.61,
        w - 0.308,
        0.175,
        1.841,
        MILK,
    )
    for y in (98.485, 98.725):
        wall_panel(
            g, front, 0.017, w - 0.017, y - 0.014, y + 0.014, BRASS, 1.829, CLOSE
        )
