"""Rue Crémieux: coloured plaster and joinery aligned to the actual packed houses."""

import random
from math import cos, floor, sin

import numpy as np
import shapely as s
from paris_halles_mesh import Mesh, circle
from paris_montorgueil_marche import _letters
from sector import CREMIEUX, ROOT, prior, rows

STONE = (21, (223, 216, 198))
WHITE = (0, (228, 225, 209))
BRONZE = (49, (184, 143, 80))
BLUE = (0, (36, 62, 92))
ZINC = (32, (102, 113, 117))
DARK = (0, (45, 49, 48))
CUT = (21, (148, 135, 118))
GLASS = (34, (100, 126, 133), 4)
MINT = (48, (148, 182, 156))
GREEN = (48, (64, 113, 101))
# Colors read as families from the street references, not individual property records.
PIGMENTS = [
    ((210, 143, 105), MINT, (104, 63, 38)),
    ((213, 182, 87), GREEN, (44, 69, 55)),
    ((180, 201, 192), WHITE, (73, 93, 76)),
    ((210, 157, 167), WHITE, (96, 66, 85)),
    ((129, 188, 198), WHITE, (38, 86, 109)),
    ((219, 196, 156), MINT, (102, 62, 47)),
    ((167, 194, 152), WHITE, (74, 104, 75)),
    ((183, 163, 188), WHITE, (62, 70, 94)),
    ((208, 125, 94), MINT, (98, 62, 41)),
    ((209, 213, 185), GREEN, (40, 66, 56)),
    ((123, 174, 182), WHITE, (35, 73, 91)),
    ((215, 175, 89), WHITE, (103, 60, 33)),
]
NEAR = 52
MID = 95
FAR = 164
ORIGIN = np.array(CREMIEUX.coords[0])
T = np.array(CREMIEUX.coords[-1]) - ORIGIN
T /= np.linalg.norm(T)
N = np.array([-T[1], T[0]])


def fronts():
    """Both continuous ranks, including the narrower wall ends excluded by the shop search."""
    for k, q in rows(ROOT, prior(ROOT)):
        if k != 1:
            continue
        p = q["p"].astype(float)
        a, b = p[:, 0, ::2], p[:, 1, ::2]
        mid = (a + b) * 0.5 - ORIGIN
        along, across = mid @ T, mid @ N
        keep = (
            (q["id"][:, 0] == 15)
            & (p[:, 0, 1] == p[:, 1, 1])
            & (p[:, 2, 1] - p[:, 0, 1] > 2)
        )
        keep &= (
            (along > 0)
            & (along < 142)
            & (abs(across) < 4.8)
            & (abs((a - b) @ N) < 0.33)
            & (abs((a - b) @ T) > 3.2)
        )
        for i in np.flatnonzero(keep):
            yield float(along[i]), a[i], b[i], float(p[i, 2, 1])


def plant(g, rng, v, y, scale):
    """Tapered terracotta pots. Each cluster has a darker shaded underside."""
    x = 0.39
    radius = 0.185 * scale
    h = y + 0.336 * scale
    ceramic = (
        0,
        rng.choice([(161, 88, 60), (116, 86, 61), (133, 68, 42), (88, 101, 89)]),
    )
    rings = [circle((x, v), a * radius, 8) for a in (0.70, 1.0)]
    for j in range(8):
        g.quad(
            (*rings[0][j - 1], y - 0.086),
            (*rings[0][j], y - 0.086),
            (*rings[1][j], h),
            (*rings[1][j - 1], h),
            ceramic,
            MID,
        )
    g.post((x, v), radius * 1.065, h - 0.055, h + 0.015, ceramic, MID, 8)
    g.post((x, v), radius * 0.88, h + 0.012, h + 0.021, (0, (55, 39, 29)), NEAR, 8)
    shrub = rng.random() < 0.54
    height = (0.72 if shrub else 0.31) * scale
    if shrub:
        g.post((x, v), 0.025, h, h + height * 0.85, (0, (69, 57, 38)), MID, 5)
    leaves = rng.choice(
        [
            ((59, 90, 54), (82, 116, 56)),
            ((68, 97, 64), (101, 124, 71)),
            ((43, 76, 51), (67, 106, 65)),
        ]
    )
    bloom = rng.choice(
        [(196, 101, 114), (206, 165, 85), (182, 56, 66), (189, 179, 164)]
    )
    for k in range(6):
        a = k * 2.39
        z = 0.121 * scale if k else 0
        xy = np.array([x + z * cos(a), v + z * sin(a)])
        top = h + height * (0.84 + 0.24 * rng.random()) + (0.115 if not k else 0)
        size = radius * (0.54 + 0.34 * rng.random())
        ring = circle(xy, size, 5, a)
        lod = MID if k <= 2 else NEAR
        for i in range(5):
            mat = leaves[int((i + k) % 3 != 0)]
            g.tri(
                (*ring[i], top - size * 0.35),
                (*ring[i - 1], top - size * 0.35),
                (*xy, top + size),
                (0, mat),
                lod,
            )
            g.tri(
                (*ring[i - 1], top - size * 0.35),
                (*ring[i], top - size * 0.35),
                (x, v, h + (0.31 * height if shrub else -0.01)),
                (0, leaves[0]),
                lod,
            )
        if not shrub and k % 2 == 0:
            g.post(
                tuple(xy),
                0.041,
                top + size - 0.037,
                top + size + 0.046,
                (0, bloom),
                NEAR,
                4,
            )


def joinery(g, wall, hue, seed, width, height, base, m, p, u, v):
    rng = random.Random(seed)
    color, shutter, door = hue
    body = (0, color)
    shade = (0, tuple(int(c * 0.86) for c in color))
    radius = width * 0.5

    def face(mid, w, low, top, out, mat, reach=FAR, offset=0):
        a, b = mid - w * 0.5, mid + w * 0.5
        uv = ((offset, 0), (offset + 1, 0), (offset + 1, 1), (offset, 1))
        g.quad(
            (out, b, low), (out, a, low), (out, a, top), (out, b, top), mat, reach, uv
        )

    face(0, width, -0.235, height - 0.006, 0.064, body)
    face(0, width, -0.268, 0.53, 0.085, shade)
    g.box(0.045, -radius, 0.13, radius, 0.516, 0.558, STONE, MID)
    for h, d, c in (
        (height - 0.152, 0.185, STONE),
        (height - 0.073, 0.235, ZINC),
        (3.36, 0.137, STONE),
    ):
        g.box(0.017, -radius, d, radius, h, h + 0.079, c, FAR, bottom=True)
    if height > 8.6:
        g.box(0.017, -radius, 0.151, radius, 6.43, 6.525, STONE, MID, bottom=True)
    g.post((0.165, -radius + 0.082), 0.055, -0.215, height - 0.001, ZINC, MID, 6)
    for h in (0.57, 3.54, 6.74):
        g.post((0.165, -radius + 0.082), 0.067, h, h + 0.063, DARK, NEAR, 6)
    bays = (
        7
        if width > 15.5
        else 5
        if width > 11.5
        else 3
        if width > 6.15
        else 2
        if width > 4.7
        else 1
    )
    # The central door and cellar vents sit on the true sloping pavement.
    entry = (bays - 1) // 2 if bays != 7 else (4 if wall == 0 else 2)
    levels = max(2, round(height / 3.05))
    for bay in range(bays):
        mid = (bay - (bays - 1) * 0.5) * width / bays
        sill = m.ground.height(*(p + mid * v + 0.24 * u)) - base
        if bay == entry:
            timber = (48, door)
            panel = (48, tuple(int(k * 0.72) for k in door))
            face(mid, 1.227, sill - 0.067, 2.833, 0.097, STONE)
            face(mid, 1.017, sill - 0.09, 2.709, 0.115, timber)
            face(mid, 0.90, 2.285, 2.657, 0.132, GLASS, MID, seed % 5 * 3)
            for dx in (-0.162, 0.162):
                face(mid + dx, 0.033, 2.284, 2.69, 0.144, timber, MID)
            for a, b in ((sill + 0.18, 0.691), (0.804, 2.161)):
                for dx in (-0.221, 0.221):
                    face(mid + dx, 0.352, a, b, 0.124, panel, MID)
                    face(mid + dx, 0.298, a + 0.047, b - 0.047, 0.134, timber, NEAR)
            face(mid, 0.249, 0.903, 0.964, 0.144, BRONZE, NEAR)
            face(mid + 0.401, 0.053, 0.947, 1.182, 0.147, BRONZE, MID)
            face(mid - 0.745, 0.212, 1.824, 1.974, 0.121, BLUE, MID)
            _letters(
                g, str(wall + 1), 0.13, mid - 0.745, 1.89, 0.182, 0.019, NEAR, WHITE
            )
            for dx in (-0.62, 0.62):
                g.box(
                    0.067,
                    mid + dx - 0.06,
                    0.183,
                    mid + dx + 0.06,
                    sill - 0.104,
                    2.86,
                    STONE,
                    MID,
                )
            g.box(
                0.047,
                mid - 0.72,
                0.298,
                mid + 0.72,
                2.825,
                2.951,
                STONE,
                FAR,
                bottom=True,
            )
            g.box(
                0.06,
                mid - 0.576,
                0.385,
                mid + 0.576,
                sill - 0.118,
                sill + 0.098,
                CUT,
                MID,
            )
            if wall % 4 == 0:
                g.beam((0.12, mid, 3.16), (0.38, mid, 3.16), 0.037, DARK, MID)
                g.post((0.344, mid), 0.078, 3.016, 3.174, (14, (137, 117, 86)), MID, 6)
                g.post((0.344, mid), 0.105, 3.144, 3.218, DARK, MID, 6)
        elif bays > 1:
            face(mid, 0.616, 0.111, 0.451, 0.114, DARK, MID)
            for dx in np.arange(-0.246, 0.26, 0.12):
                face(mid + dx, 0.028, 0.106, 0.461, 0.125, ZINC, NEAR)
            center = mid + (0.39 if bay == 0 else -0.42)
            for i in range(1 + int(rng.random() < 0.43)):
                q = center + (i * 0.58 if bay else -i * 0.58)
                if abs(q) > radius - 0.39:
                    continue
                level = m.ground.height(*(p + q * v + 0.39 * u)) - base
                plant(g, rng, q, level, rng.uniform(0.72, 1.31))
        for storey in range(levels):
            if bay == entry and storey == 0:
                continue
            y = 0.888 if not storey else 4.218 + 3 * (storey - 1)
            hi = min(height - 0.445, y + 1.846)
            if hi < y + 0.5:
                continue
            w = min(1.043, width / bays * 0.432)
            frame = STONE if wall % 3 else WHITE
            face(mid, w + 0.222, y - 0.094, hi + 0.119, 0.094, frame)
            face(mid, w + 0.059, y - 0.026, hi + 0.035, 0.109, DARK)
            face(
                mid,
                w - 0.033,
                y + 0.024,
                hi - 0.019,
                0.121,
                GLASS,
                FAR,
                3 * ((seed + storey * 7 + bay) % 39),
            )
            g.box(
                0.068,
                mid - w * 0.5 - 0.17,
                0.266,
                mid + w * 0.5 + 0.17,
                y - 0.125,
                y - 0.027,
                STONE,
                MID,
                bottom=True,
            )
            face(mid, 0.052, y, hi, 0.148, frame, MID)
            for level in (0.37, 0.73):
                face(
                    mid,
                    w,
                    y + (hi - y) * level - 0.021,
                    y + (hi - y) * level + 0.01,
                    0.149,
                    frame,
                    MID,
                )
            if storey == 1:
                g.beam(
                    (0.275, mid - w * 0.58, y + 0.274),
                    (0.275, mid + w * 0.58, y + 0.274),
                    0.032,
                    DARK,
                    NEAR,
                )
                for k in np.linspace(-0.527, 0.527, 7):
                    face(mid + w * k, 0.019, y - 0.019, y + 0.278, 0.268, DARK, NEAR)
            if width / bays < 2.1:
                continue
            closed = storey > 0 and rng.random() < 0.085
            for sign in (-1, 1):
                sw = 0.502 * w if closed else 0.421 * w
                center = mid + sign * (
                    sw * 0.5 if closed else (w * 0.5 + 0.137 + sw * 0.5)
                )
                d = 0.189 if closed else 0.113
                face(center, sw, y - 0.002, hi, d, shutter, FAR)
                dark = (48, tuple(int(k * 0.72) for k in shutter[1]))
                face(center, sw * 0.74, y + 0.094, hi - 0.073, d + 0.012, dark, MID)
                for t in np.linspace(0.09, 0.91, 9):
                    val = y + t * (hi - y)
                    face(
                        center,
                        sw * 0.74,
                        val - 0.032,
                        val + 0.031,
                        d + 0.023,
                        shutter,
                        NEAR,
                    )
                for t in (0.15, 0.83):
                    val = y + t * (hi - y)
                    face(
                        center + sign * 0.087,
                        0.173,
                        val - 0.015,
                        val + 0.016,
                        d + 0.034,
                        ZINC,
                        NEAR,
                    )


def clipped(m, paint):
    # A long paving strip can cross a triangle with more than 16 cm of
    # relief. Check its full area, keeping the steep faces where necessary.
    x, z, a, b = paint.bounds
    polygons = []
    area = 0
    for i in range(floor(x / 128), floor(a / 128) + 1):
        for j in range(floor(z / 128), floor(b / 128) + 1):
            o, v, w, d = m.ground.by_cell[i, j]
            tri = np.stack([o, o + v, o + w], axis=1)
            use = (
                (tri[:, :, 0].min(axis=1) <= a)
                & (tri[:, :, 0].max(axis=1) >= x)
                & (tri[:, :, 2].min(axis=1) <= b)
                & (tri[:, :, 2].max(axis=1) >= z)
                & (abs(d) > 1e-8)
            )
            ids = np.flatnonzero(use)
            for k, face in zip(
                ids, s.intersection(s.polygons(tri[ids][:, :, ::2]), paint)
            ):
                if face.area < 1e-8:
                    continue
                area += face.area
                xz = s.get_coordinates(face)[:-1]
                dx, dz = (xz - o[k, ::2]).T
                t = (dx * w[k, 2] - dz * w[k, 0]) / d[k]
                u = (dz * v[k, 0] - dx * v[k, 2]) / d[k]
                y = o[k, 1] + t * v[k, 1] + u * w[k, 1] + 0.016
                polygons.append(np.column_stack((xz, y)))
    if abs(area - paint.area) > 1e-5:
        raise ValueError(f"Uncovered patches {area} {paint.area}")
    return polygons


def paving(m, c):
    """Granite setts and two strips of flagstones. Interpolate every terrain seam."""
    g = Mesh(lambda x: x)
    count = 0
    for i in range(143):
        # The slight taper follows the surveyed wall alignment rather than the
        # cartographic centreline, which runs off-centre at the east end.
        def xz(a, b):
            return ORIGIN + T * a + N * (b - 0.00357 * a)

        for left, right, lift, color in [
            (-3.82, -2.085, 0.057, (36, (160, 156, 147))),
            (-2.085, -1.906, 0.061, (36, (184, 181, 173))),
            (-1.906, 1.302, 0, (36, (128, 126, 124), 6)),
            (1.302, 1.481, 0.061, (36, (184, 181, 173))),
            (1.481, 3.252, 0.057, (36, (160, 156, 147))),
        ]:
            poly = s.Polygon(
                [
                    xz(a, b)
                    for a, b in [(i, left), (i, right), (i + 1, right), (i + 1, left)]
                ]
            )
            chunks = clipped(m, poly)
            if not chunks:
                continue
            count += 1
            for ch in chunks:
                pt = ch.copy()
                pt[:, :2] -= ORIGIN
                pt[:, 2] += lift
                for j in range(1, len(pt) - 1):
                    q = pt[[0, j, j + 1]]
                    uv = (
                        (q[:, :2] @ np.column_stack((N, T)))
                        if lift == 0
                        else (q[:, :2] @ np.column_stack((T, N)))
                    )
                    g.tri(*q, color, FAR, uv)
        for b in (-1.906, 1.302):
            p0, p1 = xz(i, b), xz(i + 1, b)
            y0, y1 = m.ground.height(*p0), m.ground.height(*p1)
            if b < 0:
                p0, p1, y0, y1 = p1, p0, y1, y0
            g.quad(
                (*(p0 - ORIGIN), y0 - 0.06),
                (*(p1 - ORIGIN), y1 - 0.06),
                (*(p1 - ORIGIN), y1 + 0.077),
                (*(p0 - ORIGIN), y0 + 0.077),
                CUT,
                FAR,
            )
    print("Crémieux surface patches", count, "of", 143 * 5)
    c.add(
        g,
        ORIGIN,
        np.array([1.0, 0.0]),
        np.array([0.0, 1.0]),
        0.0,
        "Rue Crémieux",
        12800995,
        "pavés",
    )


def houses(m, c):
    items = []
    for station, a, b, h in sorted(fronts(), key=lambda z: z[0]):
        w = np.linalg.norm(b - a)
        v = (a - b) / w
        u = v[::-1] * [1, -1]
        p = (a + b) * 0.5
        y = m.ground.height(*(p + u * 0.36))
        items.append((station, p, u, v, y, w, h))
    # OSM addresses are odd on the north-west side, starting at rue de Bercy.
    # One lot per surveyed wall, including the narrower house at number 3.
    odd = [item for item in items if (item[1] - ORIGIN) @ N < 0]
    even = [item for item in items if (item[1] - ORIGIN) @ N >= 0]
    if len(odd) != 18 or len(even) != 17:
        raise ValueError("Check Crémieux wall indexing")
    items[::2], items[1::2] = odd, even
    print("Crémieux façades", len(items))
    for k, (_, p, u, v, y, w, h) in enumerate(items):
        hue = PIGMENTS[(k * 7 + 4) % len(PIGMENTS)]
        if h - y > 10.2 or w > 10:
            hue = PIGMENTS[(5, 9, 2)[k % 3]]
        g = Mesh(lambda x: x)
        joinery(g, k, hue, 1193 * k + 8653, w, h - y, y, m, p, u, v)
        c.add(g, p, u, v, y, "Rue Crémieux", 0, "maison")
    paving(m, c)
