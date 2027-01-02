"""Rue de Charonne and rue de Lappe, upper storeys and Palais de la Femme.

The closures, planting and ironwork are interpretations. The local (depth,
left, up) system follows the actual packed wall UVs, not postal centroids.
"""

import itertools
import math
import random
import struct
import zlib
from collections import Counter
from pathlib import Path

import numpy as np
import shapely as sh
from fronts import prior, rows
from paris_architecture import INDEX, VERTEX
from paris_halles import nearby
from paris_halles_mesh import Mesh
from paris_montorgueil_marche import _letters
from scipy.spatial import cKDTree
from verify import load

ROOT = Path(__file__).resolve().parents[2] / "assets/paris"
STREET, LANE = "Rue de Charonne", "Rue de Lappe"
BOX = (5962, 270, 7010, 612)
ECRU = (8, (222, 209, 181))
ZINC = (0, (110, 122, 128))
IRON = (32, (46, 51, 52))
SHADE = (0, (39, 43, 42))
LIME = (21, (195, 175, 147))
STONE = (21, (211, 195, 168))
SAND = (21, (162, 137, 109))
CERAMIC = (0, (68, 109, 102))
GLASS = (34, (81, 92, 94), 4)
FINE, MID, FAR = 52, 95, 164
SHUTTERS = [
    (197, 197, 177),
    (179, 183, 166),
    (101, 125, 111),
    (136, 154, 153),
    (193, 184, 162),
    (161, 159, 144),
]
PETALS = [(195, 53, 56), (224, 159, 144), (222, 210, 178), (163, 72, 81)]


def plate(g, d, left, right, low, top, mat, lod=FINE):
    g.wall((d, right), (d, left), low, top, mat, lod)


def occupied():
    # Test the original facade trim separately from the district's balconies.
    # Only read packed vertices near the route, not the whole 365 MB file.
    trim = []
    with (ROOT / "modenatures.ikd").open("rb") as f:
        _, n = struct.unpack("<4sI", f.read(8))
        for _, _, size, x, _, z, xx, _, zz in INDEX.iter_unpack(f.read(n * INDEX.size)):
            if xx < BOX[0] or x > BOX[2] or zz < BOX[1] or z > BOX[3]:
                f.seek(size, 1)
            else:
                pts = np.frombuffer(zlib.decompress(f.read(size)), VERTEX)["p"]
                trim.append(pts[:, ::2].copy())
    rails = [q["p"][q["id"][:, 0] == 32].mean(1) for q in load(ROOT / "voltaire.ikh")]
    for _, k, _, _, _, q in nearby(ROOT, BOX, include_relief=False):
        if k == 2:
            rails.append(q["p"][q["id"][:, 0] == 24].mean(1))
    return cKDTree(np.concatenate(trim)), cKDTree(np.concatenate(rails))


def survey(site):
    # Some pavement widths are well under the main shop survey's 2.91 m
    # cutoff in rue de Lappe. Recover these directly from the assembled IKS3.
    road = {
        name: sh.line_merge(
            sh.MultiLineString([r for r, n, *_ in site.ways if n == name])
        )
        for name in (STREET, LANE)
    }
    for k, q in rows(ROOT, prior(ROOT)):
        if k != 1:
            continue
        p = q["p"]
        keep = (
            (q["id"][:, 0] == 15)
            & (p[:, 0, 1] == p[:, 1, 1])
            & (p[:, 0, 0] > BOX[0])
            & (p[:, 0, 0] < BOX[2])
            & (p[:, 0, 2] > BOX[1])
            & (p[:, 0, 2] < BOX[3])
        )
        for record in q[keep]:
            p, uv = record["p"].astype(float), record["uv"].astype(float)
            a, b = p[:2, ::2]
            width = np.linalg.norm(b - a)
            levels, bays = round(uv[2, 1]), round(uv[1, 0])
            if not (
                3.5 < width < 70
                and 2 <= levels <= 9
                and bays >= 1
                and 1.8 < width / bays < 5.2
                and abs(uv[2, 1] - levels) < 0.02
            ):
                continue
            t = (b - a) / width
            n = t[::-1] * [-1, 1]
            middle = (b + a) * 0.5
            if middle[0] >= 6998:
                continue
            # 100 rue de Charonne has a dedicated reconstruction. The long
            # blind plinth and the south-facing returns use the arcade below.
            if n[1] < -0.75 and (
                6800 < middle[0] < 6865 or np.linalg.norm(a - [6911.1, 332.3]) < 0.2
            ):
                continue
            pt = sh.Point(middle)
            name = min(road, key=lambda key: road[key].distance(pt))
            line = road[name]
            to_axis = np.array(line.interpolate(line.project(pt)).coords[0]) - middle
            d = np.linalg.norm(to_axis)
            if d > (7 if name == LANE else 14.5) or to_axis @ n < d * 0.91:
                continue
            level = (p[2, 1] - p[0, 1]) / (uv[2, 1] - uv[0, 1])
            base = p[2, 1] - uv[2, 1] * level
            if not 2.34 < level < 4.7:
                continue
            ground = site.ground.height(*(middle + n * 0.42))
            if abs(ground - base) > 1.6:
                continue
            yield (
                a,
                t,
                n,
                width,
                int(record["tag"][0]) & 15,
                base,
                level,
                levels,
                bays,
                name,
            )


def persiennes(g, c, half, pitch, low, high, tint, rng):
    # Hinged edges stand proud of the shader's painted shutters. Do not
    # overdraw the pane. Slat highlights switch off at the near-detail LOD.
    hinge = half + 0.043 * pitch
    span = min(0.47 * pitch - hinge, 0.485)
    for sign in (-1, 1):
        a, b = c + sign * hinge, c + sign * (hinge + span)
        z = rng.uniform(0.066, 0.155)
        rim = (0, tuple(int(v * 0.72) for v in tint))
        front = (0, tint)
        x, y = (0.046, a), (z, b)
        if sign > 0:
            x, y = y, x
        g.wall(x, y, low, high, front, MID)
        side = ((z, b), (-0.012, b))
        g.wall(*(side if sign < 0 else side[::-1]), low, high, rim, MID)
        g.wall(
            *(((-0.009, a), (0.046, a)) if sign < 0 else ((0.046, a), (-0.009, a))),
            low,
            high,
            rim,
            MID,
        )
        g.quad(
            (*x, high), (*y, high), (0.012, y[1], high), (0.012, x[1], high), front, MID
        )
        for h in (low + 0.115, (low + high) * 0.5, high - 0.138):
            g.wall((x[0] + 0.012, x[1]), (y[0] + 0.012, y[1]), h, h + 0.042, rim, FINE)
        for h in np.linspace(low + 0.282, high - 0.249, 12):
            if abs(h - 0.5 * (low + high)) < 0.063:
                continue
            g.wall(
                (x[0] + 0.009, x[1]),
                (y[0] + 0.009, y[1]),
                h,
                h + 0.023,
                (0, tuple(int(v * 0.855) for v in tint)),
                FINE,
            )


def guard(g, c, half, low, straight):
    left, right = c - half - 0.036, c + half + 0.036
    d = 0.263
    h = low + 0.587
    g.box(
        d - 0.038,
        left - 0.021,
        d + 0.023,
        right + 0.021,
        h,
        h + 0.042,
        IRON,
        MID,
        bottom=True,
    )
    for v in (left, right):
        g.wall((-0.015, v), (d + 0.008, v), h - 0.004, h + 0.041, IRON, MID)
        g.wall((0.052, v), (d, v), low + 0.063, low + 0.1, IRON, FINE)
    plate(g, d, left, right, low + 0.063, low + 0.099, IRON, FINE)
    for i, v in enumerate(np.linspace(left, right, 9 if straight else 7)):
        k = 0.017 if i % 2 else 0.022
        plate(g, d + 0.008, v - k, v + k, low + 0.062, h + 0.008, IRON, FINE)
    if not straight:
        plate(g, d + 0.012, left, right, h - 0.116, h - 0.089, IRON, FINE)
        for v in np.linspace(left, right, 7)[1:-1:2]:
            g.quad(
                (d + 0.019, v + 0.076, low + 0.28),
                (d + 0.019, v, low + 0.196),
                (d + 0.019, v - 0.076, low + 0.28),
                (d + 0.019, v, low + 0.364),
                IRON,
                FINE,
            )


def flowers(g, c, half, low, rng, leaf, red=False):
    w = min(0.45, half * 0.81)
    clay = rng.choice(((8, (154, 90, 64)), ZINC, (0, (97, 105, 87))))
    g.box(0.016, c - w, 0.284, c + w, low + 0.015, low + 0.253, clay, MID, bottom=True)
    plate(
        g,
        0.293,
        c - w - 0.009,
        c + w + 0.009,
        low + 0.201,
        low + 0.252,
        (0, (116, 88, 69)),
        FINE,
    )
    bloom = PETALS[0] if red else rng.choice(PETALS)
    for i, v in enumerate(np.linspace(c - w + 0.1, c + w - 0.1, 5)):
        h = low + rng.uniform(0.31, 0.44)
        d = rng.uniform(0.125, 0.24)
        for j in range(5):
            phi = math.tau * (j + 0.11 * i) / 5
            x, y = math.cos(phi) * 0.137, math.sin(phi) * 0.146
            e = h + rng.uniform(-0.135, 0.076)
            tone = (0, leaf[(j + i) % len(leaf)])
            g.quad(
                (d, v, low + 0.243),
                (d + x * 0.6 - y * 0.38, v + y * 0.6 + x * 0.38, h),
                (d + x, v + y, e),
                (d + x * 0.6 + y * 0.38, v + y * 0.6 - x * 0.38, h),
                tone,
                FINE,
            )
        if i % 2 or rng.random() > 0.43:
            g.quad(
                (d + 0.089, v + 0.054, h + 0.045),
                (d + 0.101, v, h - 0.02),
                (d + 0.093, v - 0.055, h + 0.049),
                (d + 0.04, v, h + 0.117),
                (0, bloom),
                FINE,
            )


def upper(site, catalog, stats):
    old, rail = occupied()
    for a, t, n, width, style, base, step, levels, bays, street in survey(site):
        lane = street == LANE
        rng = random.Random(round(a[0] * 10) * 100000 + round(a[1] * 10))
        modern = style in (4, 5, 6)
        pitch = width / bays
        half = pitch * (
            {2: 0.197, 3: 0.221, 8: 0.221, 4: 0.315, 5: 0.315, 6: 0.385}.get(
                style, 0.231
            )
        )
        rise = step * (
            {2: 0.308, 3: 0.302, 8: 0.302, 4: 0.272, 5: 0.272, 6: 0.353}.get(
                style, 0.339
            )
        )
        g = Mesh(lambda p: p)
        tone = rng.choice(SHUTTERS[:2] if lane else SHUTTERS)
        green = rng.choice(
            [
                [(58, 86, 48), (72, 108, 52), (109, 131, 69)],
                [(56, 87, 66), (88, 101, 57), (113, 129, 71)],
            ]
        )
        straight = lane or modern or rng.random() < 0.54
        if not (5.2 < width < 44 and levels >= 3 and step > 2.45):
            g.box(
                -0.021,
                -width + 0.043,
                0.168,
                -0.043,
                base + levels * step - 0.178,
                base + levels * step - 0.038,
                ZINC,
                FAR,
                bottom=True,
            )
        # No. 13 has red blossoms directly above the striped shade.
        paul = np.linalg.norm(a - [6189.0, 508.595]) < 0.08
        for j in range(bays):
            c = -(j + 0.5) * pitch
            point = a - t * c + n * 0.152
            if old.query(point)[0] < 0.95:
                stats["prior"] += 1
                continue
            for f in range(1, levels):
                centre = base + step * (f + 0.5)
                low, high = centre - rise, centre + rise
                if low < max(
                    site.ground.height(*(point + n * 0.26)) + 3.55, base + 3.46
                ):
                    continue
                x, z = point + n * 0.466
                if rail.query([x, base + f * step + 0.912, z])[0] < 1.13:
                    stats["existing rails"] += 1
                    continue
                if style in (1, 2, 7) and rng.random() < (0.36 if lane else 0.295):
                    persiennes(g, c, half, pitch, low + 0.025, high - 0.025, tone, rng)
                    stats["shutters"] += 1
                chance = rng.random()
                plant = (paul and f == 1 and j in (2, 3, 4)) or chance < (
                    0.076 if lane else 0.081
                )
                bars = not plant and chance < (0.60 if lane else 0.364)
                if bars or plant:
                    g.box(
                        -0.018,
                        c - half - 0.074,
                        0.291 if plant else 0.253,
                        c + half + 0.074,
                        low - 0.102,
                        low + 0.022,
                        ECRU if not modern else ZINC,
                        MID,
                        bottom=True,
                    )
                if bars:
                    guard(g, c, half, low, straight)
                    stats["guards"] += 1
                elif plant:
                    flowers(g, c, half, low, rng, green, red=paul)
                    stats["planters"] += 1
            if modern and pitch > 2 and rng.random() < 0.76:
                g.box(
                    -0.021,
                    c - half - 0.048,
                    0.12,
                    c - half + 0.006,
                    base + 3.84,
                    base + levels * step - 0.233,
                    ZINC,
                    MID,
                    bottom=True,
                )
        if g.batches:
            catalog.add(g, a, n, -t, 0, street, round(10 * a[0]), "étages")
            stats[street] += 1


# Viewed from the place looking at the diagonal entrance between Charonne
# and Faidherbe. The two flanking arcades use different pitches. Their
# independent rectangular wall UVs would otherwise show a line of shops.
def vault(g, c, y, r, rise, thick, depth, mat, count, edge, reach=FAR):
    def point(a, pad, back=0):
        return depth - back, c + (r + pad) * math.cos(a), y + (rise + pad) * math.sin(a)

    for i in range(count):
        a, b = math.pi * i / count, math.pi * (i + 1) / count
        face = mat[i % len(mat)]
        g.quad(point(a, 0), point(b, 0), point(b, thick), point(a, thick), face, reach)
        g.quad(
            point(b, 0), point(a, 0), point(a, 0, edge), point(b, 0, edge), SAND, reach
        )
        g.quad(
            point(a, thick),
            point(b, thick),
            point(b, thick, edge),
            point(a, thick, edge),
            face,
            reach,
        )


def bay(g, c, sill, spring, r, rise, portal, front):
    # The extrados is projected over a continuous masonry face, so no
    # slit can reveal a lit procedural shop in the intrados at dusk.
    glass = SHADE if front else GLASS
    back = 0.126
    plate(g, back, c - r, c + r, sill, spring, glass, FAR)
    for i in range(16):
        a, b = math.pi * i / 16, math.pi * (i + 1) / 16
        g.tri(
            (back, c, spring),
            (back, c + r * math.cos(b), spring + rise * math.sin(b)),
            (back, c + r * math.cos(a), spring + rise * math.sin(a)),
            glass,
            FAR,
        )
    width = 0.41 if portal else 0.263
    depth = 0.387 if portal else 0.265
    if portal:
        vault(
            g,
            c,
            spring,
            r + 0.192,
            rise + 0.192,
            0.969,
            0.23,
            [LIME, STONE, STONE],
            21,
            0.141,
        )
        # Beaded moulding and a carved leaf motif under the arch keystone.
        for i in range(-12, 13):
            phi = math.pi / 2 + i * 0.096
            x = c + (r + 0.457) * math.cos(phi)
            y = spring + (rise + 0.457) * math.sin(phi)
            g.box(
                0.213,
                x - 0.037,
                0.291,
                x + 0.037,
                y - 0.038,
                y + 0.038,
                ECRU,
                MID,
                bottom=True,
            )
        for side in (-1, 1):
            for i in range(7):
                phi = math.pi / 2 + side * (0.14 + i * 0.119)
                x = c + (r + 0.746) * math.cos(phi)
                y = spring + (rise + 0.746) * math.sin(phi)
                g.quad(
                    (0.241, x + 0.116, y - 0.03),
                    (0.343, x, y - 0.151),
                    (0.242, x - 0.119, y + 0.034),
                    (0.321, x, y + 0.158),
                    ECRU,
                    MID,
                )
                g.box(
                    0.221, x - 0.024, 0.296, x + 0.024, y - 0.116, y + 0.076, STONE, MID
                )
        vault(g, c, spring, r + 0.99, rise + 0.99, 0.193, 0.401, [SAND], 21, 0.211)
        vault(g, c, spring, r + 1.174, rise + 1.174, 0.093, 0.438, [ECRU], 21, 0.255)
        g.box(
            0.178,
            c - 0.178,
            0.396,
            c + 0.178,
            spring + rise + 0.152,
            spring + rise + 1.18,
            STONE,
            MID,
            bottom=True,
        )
    colors = [ECRU, STONE, STONE] if portal else [CERAMIC, (0, (60, 86, 83))]
    vault(g, c, spring, r, rise, width, depth, colors, 19, depth - back + 0.018)
    vault(g, c, spring, r - 0.08, rise - 0.08, 0.067, 0.153, [IRON], 17, 0.028, MID)
    if not portal:
        g.box(
            0.121,
            c - 0.143,
            0.334,
            c + 0.143,
            spring + rise - 0.041,
            spring + rise + 0.403,
            STONE,
            MID,
            bottom=True,
        )
        for k in (-1, 1):
            t = c + r * k
            g.box(0.111, t - 0.047, 0.24, t + 0.047, sill, spring, IRON, MID)
        g.box(
            0.123,
            c - r - 0.15,
            0.283,
            c + r + 0.15,
            sill - 0.127,
            sill,
            LIME,
            FAR,
            bottom=True,
        )
    for k in range(-2, 3):
        v = k * r / 3
        h = spring + rise * math.sqrt(1 - (v / r) ** 2)
        plate(g, 0.158, c + v - 0.036, c + v + 0.036, sill, h - 0.062, IRON, MID)
    plate(g, 0.165, c - r, c + r, spring - 0.082, spring + 0.008, IRON, MID)
    if portal:
        for i in range(3):
            off = 0.416 - i * 0.084
            g.box(
                -0.008,
                c - r,
                off,
                c + r,
                sill - 0.672 + i * 0.135,
                sill - 0.531 + i * 0.135,
                LIME if i % 2 else STONE,
                FAR,
            )
        for k in (-1, 1):
            v = c + k * 0.512
            plate(
                g,
                0.169,
                v - 0.451,
                v + 0.451,
                sill + 0.582,
                spring - 0.561,
                (14, (97, 77, 50)),
                MID,
            )
            for x in (-0.171, 0.171):
                plate(
                    g,
                    0.191,
                    v + x - 0.022,
                    v + x + 0.022,
                    sill + 0.58,
                    spring - 0.551,
                    IRON,
                    MID,
                )
            g.box(
                0.187,
                v - k * 0.321 - 0.024,
                0.237,
                v - k * 0.321 + 0.024,
                sill + 0.599,
                sill + 1.018,
                (49, (173, 139, 92)),
                FINE,
            )
            for x in range(3):
                z = c + k * (r - 0.113 - 0.101 * x)
                plate(
                    g,
                    0.211,
                    z - 0.024,
                    z + 0.024,
                    sill - 0.365,
                    spring - 0.037,
                    IRON,
                    MID,
                )
        g.box(
            0.093,
            c - r - 0.183,
            0.214,
            c + r + 0.183,
            spring - 0.514,
            spring - 0.388,
            LIME,
            MID,
            bottom=True,
        )
    elif front:
        for i in range(-9, 10):
            v = c + i * r * 0.101
            plate(g, 0.22, v - 0.019, v + 0.019, sill, spring - 0.115, IRON, MID)
        for y in (sill + 0.301, spring - 0.65, spring - 0.343):
            plate(g, 0.233, c - r, c + r, y, y + 0.041, IRON, MID)
        for i in range(-4, 5):
            z = c + i * r * 0.199
            y = spring - 0.478
            for j in range(8):
                a, b = j * math.tau / 8, (j + 1) * math.tau / 8

                def rim(phi, size, z=z, y=y):
                    return 0.236, z + size * math.cos(phi), y + size * math.sin(phi)

                g.quad(
                    rim(a, 0.112),
                    rim(b, 0.112),
                    rim(b, 0.137),
                    rim(a, 0.137),
                    IRON,
                    FINE,
                )
    else:
        plate(g, 0.172, c - r, c + r, spring - 1.071, spring - 0.986, IRON, MID)
        for i in range(-4, 5):
            v = c + i * r * 0.198
            plate(g, 0.176, v - 0.014, v + 0.014, sill, spring - 0.067, IRON, FINE)


def entrance(g, width):
    # V faces left in front view. No opening in the collision wall.
    c = -width * 0.5
    bay(g, c, 11.304, 14.536, 1.57, 1.58, True, True)
    for sign in (-1, 1):
        v = c + 5.545 * sign
        bay(g, v, 11.807, 14.892, 2.025, 0.989, False, True)
        # Trailing foliage on the two grille ledges.
        green = [(54, 85, 51), (73, 103, 64), (92, 119, 63)]
        for pot in range(-1, 2):
            flowers(
                g,
                v + 1.12 * pot,
                0.545,
                11.80,
                random.Random(9846 + sign * 7 + pot),
                green,
            )
        x = c + sign * 2.554
        g.box(0.09, x - 0.652, 0.347, x + 0.652, 10.288, 15.945, STONE, FAR)
        for i in range(8):
            low = 10.384 + i * 0.653
            plate(g, 0.356, x - 0.651, x + 0.651, low, low + 0.014, SAND, MID)
        for i, (y, label) in enumerate(
            ((13.092, "PALAIS DE LA FEMME"), (12.803, "ARMÉE DU SALUT"))
        ):
            if sign > 0:
                _letters(g, label, 0.367, x, y, 1.241, 0.021, FINE, IRON)
            else:
                plate(g, 0.369, x - 0.348, x + 0.348, y - 0.131, y + 0.141, IRON, MID)
                plate(g, 0.381, x - 0.278, x + 0.278, y - 0.085, y + 0.094, LIME, FINE)
        g.box(0.21, x - 0.148, 0.452, x + 0.148, 13.858, 13.903, IRON, MID)
        g.box(
            0.368,
            x - 0.089,
            0.474,
            x + 0.089,
            13.641,
            13.858,
            (14, (152, 118, 69)),
            MID,
            bottom=True,
        )
        g.box(
            0.335, x - 0.081, 0.461, x + 0.081, 13.599, 13.649, IRON, MID, bottom=True
        )
        foot = c + 5.796 * sign
        plate(
            g,
            0.171,
            foot - 2.599,
            foot + 2.599,
            16.414,
            16.823,
            (0, (131, 84, 66)),
            FAR,
        )
        for x in (c + sign * 3.144, c + sign * 8.478):
            g.box(0.056, x - 0.164, 0.263, x + 0.164, 16.235, 16.881, LIME, FAR)
            plate(g, 0.273, x - 0.086, x + 0.086, 16.526, 16.737, CERAMIC, MID)


def palace(site, catalog, stats):
    corners = [
        (6855.10, 352.70),
        (6802.80, 370.70),
        (6795.40, 386.80),
        (6809.60, 423.30),
    ]
    for j, (A, B) in enumerate(itertools.pairwise(corners)):
        a, b = map(np.asarray, (A, B))
        width = np.linalg.norm(b - a)
        n = ((b - a) / width)[::-1] * [-1, 1]
        g = Mesh(lambda p: p)
        top = [16.85, 17.01, 16.95][j]
        endcap = 0.038
        # The base is continuous under the sloping kerb. It conceals the
        # two original shop floors, including the emissive procedural windows.
        g.box(
            -0.027,
            -width + endcap,
            0.082,
            -endcap,
            10.197,
            top - 0.12,
            STONE if j == 1 else SAND,
            FAR,
        )
        g.box(-0.027, -width + endcap, 0.105, -endcap, 10.194, 11.393, LIME, FAR)
        # Interrupt the string courses either side of the entrance
        # and carry the cap around the arch instead of cutting across it.
        runs = (
            [(-width + endcap, -endcap)]
            if j != 1
            else [(-width + endcap, -width / 2 - 2.161), (-width / 2 + 2.161, -endcap)]
        )
        for begin, end in runs:
            g.box(
                -0.023,
                begin,
                0.239,
                end,
                top - 0.759,
                top - 0.641,
                ECRU,
                FAR,
                bottom=True,
            )
            g.box(
                -0.029,
                begin,
                0.321,
                end,
                top - 0.149,
                top + 0.018,
                STONE,
                FAR,
                bottom=True,
            )
            for x in np.linspace(
                begin + 0.116, end - 0.116, max(2, round((end - begin) / 0.634))
            ):
                g.box(
                    0.093,
                    x - 0.077,
                    0.229,
                    x + 0.077,
                    top - 0.823,
                    top - 0.743,
                    LIME,
                    MID,
                    bottom=True,
                )
        if j == 1:
            entrance(g, width)
            count = 3
        else:
            count = 12 if j == 0 else 8
            pitch = width / count
            for i in range(count):
                c = -pitch * (i + 0.5)
                r = (pitch - 1.093) / 2
                bay(g, c, 12.437, 14.933, r, 0.882, False, False)
                for k in (-1, 1):
                    v = c + k * (r + 0.181)
                    g.box(
                        -0.019,
                        v - 0.142,
                        0.199,
                        v + 0.142,
                        11.386,
                        14.99,
                        STONE if i % 3 == 0 else LIME,
                        FAR,
                    )
                    g.box(
                        0.074,
                        v - 0.19,
                        0.256,
                        v + 0.19,
                        14.742,
                        14.932,
                        ECRU,
                        MID,
                        bottom=True,
                    )
                plate(g, 0.134, c - r, c + r, 11.494, 12.242, (0, (158, 116, 85)), MID)
                for k in range(8):
                    v = c + r * (k - 3.5) / 4
                    plate(g, 0.151, v - 0.016, v + 0.016, 11.494, 12.238, SAND, FINE)
                if i % 3 == 0:
                    g.box(
                        0.085, c - 0.174, 0.205, c + 0.174, 16.266, 16.643, STONE, FAR
                    )
                    plate(g, 0.212, c - 0.101, c + 0.101, 16.373, 16.584, CERAMIC, MID)
        stats["palais arcades"] += count
        catalog.add(g, a, n, n[::-1] * [-1, 1], 0, STREET, "94", "Palais de la Femme")
    stats["planters"] += 6
    # The main upper inscription sits on the receding upper wall, not the
    # footprint of the projecting ashlar entrance below. The four UV bays
    # and three risalits are sampled on the original packed LIDAR geometry.
    wings = [
        ((6803.17, 374.10), (6798.61, 386.27), 4),
        ((6855.10, 352.70), (6846.77, 355.56), 3),
        ((6832.92, 360.33), (6825.04, 363.04), 3),
        ((6810.81, 367.94), (6805.27, 369.84), 2),
    ]
    for j, (A, B, count) in enumerate(wings):
        a, b = map(np.asarray, (A, B))
        width = np.linalg.norm(b - a)
        n = ((b - a) / width)[::-1] * [-1, 1]
        g = Mesh(lambda p: p)
        pitch = width / count
        datum = 17.093 if j == 0 else 16.851
        step = (29.935 - datum) / 4
        for i in range(count):
            v = -pitch * (i + 0.5)
            vault(
                g,
                v,
                datum + 3.683 * step,
                0.268 * pitch,
                0.639,
                0.198,
                0.136,
                [LIME, (0, (151, 108, 87)), SAND],
                15,
                0.154,
            )
            for level in range(4):
                y = datum + (level + 0.137) * step
                g.box(
                    -0.017,
                    v - 0.286 * pitch,
                    0.229,
                    v + 0.286 * pitch,
                    y - 0.101,
                    y + 0.022,
                    ECRU,
                    MID,
                    bottom=True,
                )
                if j and i == 1 and level != 3:
                    stats["guards"] += 1
                    guard(g, v, 0.239 * pitch, y, False)
        if not j:
            for level, label, color in [
                (2, "LE PALAIS DE LA FEMME", (0, (68, 91, 100))),
                (3, "ARMÉE DU SALUT", (0, (140, 61, 51))),
            ]:
                y = datum + level * step
                half = min(width * 0.46, len(label) * 0.224 + 0.644)
                g.box(
                    -0.022,
                    -width * 0.5 - half,
                    0.127,
                    -width * 0.5 + half,
                    y - 0.341,
                    y + 0.351,
                    ECRU,
                    FAR,
                    bottom=True,
                )
                _letters(
                    g, label, 0.146, -width * 0.5, y, half * 1.83, 0.087, MID, color
                )
                for k in (-1, 1):
                    x = -width * 0.5 + k * (half - 0.164)
                    plate(
                        g,
                        0.149,
                        x - 0.088,
                        x + 0.088,
                        y - 0.107,
                        y + 0.107,
                        CERAMIC,
                        MID,
                    )
        g.box(
            -0.037,
            -width + 0.086,
            0.429,
            -0.086,
            29.807,
            29.959,
            LIME,
            FAR,
            bottom=True,
        )
        for i in range(round(2.2 * width)):
            v = -(i + 0.5) * width / round(2.2 * width)
            g.box(
                -0.01,
                v - 0.072,
                0.332,
                v + 0.072,
                29.635,
                29.824,
                SAND,
                MID,
                bottom=True,
            )
        catalog.add(g, a, n, n[::-1] * [-1, 1], 0, STREET, "94", "Palais de la Femme")


def build(site, catalog, folder):
    stats = Counter()
    upper(site, catalog, stats)
    palace(site, catalog, stats)
    print("Charonne • Lappe", dict(stats))
