"""Curved glass shells and the open, multilevel Forum des Halles patio.

The control lines follow the IGN orthophoto and the ground-floor plan. The
height net and ventelle profiles use classified roof returns. The lower
galleries, stairs and structural depths are interpretations of photographs,
not airborne measurements of the interior.
"""

import itertools
import math

import numpy as np
import shapely as sh
from paris_halles_mesh import (
    BALUSTRADE,
    BRONZE,
    CLOSE,
    FAR,
    GOLD,
    IRON,
    IVORY,
    LIME,
    MID,
    PANE,
    PAVING,
    SHADE,
    STONE,
    circle,
    plane,
    sides,
)
from paris_mandela import PATIO, PATIO_FLOOR

CHAMPAGNE = (0, (189, 170, 127))
STAINLESS = (0, (144, 151, 145))
SOFFIT = (0, (145, 137, 113))
STEPS = (0, (89, 92, 85))
SHOPS = (37, (77, 89, 89))
UPPER = (37, (92, 106, 105), 1)
WALL_LIGHT = (14, (209, 195, 164))


class Roof:
    def __init__(self, roof):
        self.x, self.z = roof["origin"]
        self.field = np.array(roof["cm"]) * 0.01

    def sample(self, u, v, default, lo=13.8, hi=23.85, radius=1, net=1, quantile=0.5):
        x, z = round(u - self.x), round(v - self.z)
        a = self.field[net, max(z - radius, 0) : z + radius + 1, max(x - radius, 0) : x + radius + 1]
        a = a[(a >= lo) & (a <= hi)]
        return float(np.quantile(a, quantile)) if len(a) else default

    @staticmethod
    def plan(i, t):
        # The west lip flares either side of the garden axis. The other
        # fifteen ventelles bow in plan and shorten towards rue Lescot.
        if i == 0:
            return 0.6 - 4.65 * t * t, 5.0 + 47.8 * t
        x = 7.72 + (i - 1) * 5.715
        u = x + (5.5 - 2.6 * (i / 16) ** 2) * t * t
        r = min(47.8, 47.8 - max(0.0, u - 42.6) * 0.699)
        return u, 5.0 + t * r + max(0.0, (u - 42.6) / 48.0)

    def central(self, g):
        # Each sheet starts just below the preceding one. The gaps are
        # real openings between separate meshes, with no glass wall below.
        ts = np.linspace(-1.0, 1.0, 25)
        crest, trough = [], []
        for i in range(17):
            top, bottom = [], []
            for t in ts:
                u, v = self.plan(i, t)
                span = 1.0 - t * t
                if i == 0:
                    nominal = 23.45 - 7.15 * span
                    h = self.sample(u, v, nominal, nominal - 1.3, nominal + 1.3, 2, 0, 0.35)
                    y = 0.4 * h + 0.6 * nominal
                    high, low = y, y
                else:
                    high = self.sample(u, v, 23.42, 22.65, 24.0, 2, 1, 0.84)
                    sag = max(0.5, 3.63 - 0.0087 * i * i) * span
                    h = self.sample(
                        u + 1.7, v, high - sag, high - sag - 0.8, min(high - sag + 0.85, high), 1, 0, 0.18
                    )
                    low = (high - sag) * 0.58 + h * 0.42
                    if abs(t) > 0.999:
                        low = high
                top.append((u, v, high))
                bottom.append((u - 0.24 * span if i else u, v, low))
            crest.append(np.array(top))
            trough.append(np.array(bottom))

        for i, (start, end) in enumerate(zip(trough, crest[1:])):
            # Four chords reproduce the changing pitch across a louvre.
            # Metric UVs follow the ribs on both faces of the glass.
            def cross(f, start=start, end=end, i=i):
                line = start + f * (end - start)
                line[:, 2] += (0.22 if i else 0.45) * math.sin(f * math.pi) * (1 - ts * ts)
                return line

            profile = [cross(f) for f in (0.0, 0.26, 0.53, 0.78, 1.0)]
            length = np.r_[0.0, np.linalg.norm(np.diff(start, axis=0), axis=1).cumsum()]
            for k, (a, b) in enumerate(itertools.pairwise(profile)):
                for j in range(len(ts) - 1):
                    uv = [(k, length[j]), (k + 1, length[j]), (k + 1, length[j + 1]), (k, length[j + 1])]
                    g.quad(a[j], b[j], b[j + 1], a[j + 1], PANE, uv=uv)
                    # Secondary ribs support each bank of glass scales.
                    if j % 2 == 0:
                        g.beam(a[j] - [0, 0, 0.13], b[j] - [0, 0, 0.13], 0.097, IVORY, CLOSE, 0.17)
            g.strips(start - [0, 0, 0.14], 0.26 if i else 0.53, GOLD, FAR, 0.32 if i else 0.54)
            g.strips(end - [0, 0, 0.11], 0.16, IVORY, MID, 0.28)
            if i:
                for j in range(1, len(ts) - 1, 2):
                    g.beam(start[j], crest[i][j], 0.13, CHAMPAGNE, MID, 0.19)
                    if j + 1 < len(ts) - 1:
                        g.beam(start[j], crest[i][j + 1], 0.105, IVORY, CLOSE, 0.135)
        return crest

    def wings(self, g, crest):
        # Main pavilion roof strips end at the eaves visible in the scan.
        # The narrow east fan closes the two strips above the Lescot exit.
        n = len(crest) - 1
        east = []
        for side in (-1, 1):
            inner = np.array([a[0 if side < 0 else -1] for a in crest])
            outer = (
                [
                    (-4.3, -77),
                    (102, -77.4),
                    (115, -76.7),
                    (123.5, -72.6),
                    (126.6, -65),
                    (127.9, -49),
                    (125.9, -30),
                    (120, -18),
                    (114.9, -6.1),
                ]
                if side < 0
                else [
                    (-4.5, 72.5),
                    (102, 72.6),
                    (115, 72.3),
                    (122, 70.7),
                    (126.5, 65),
                    (127.7, 51),
                    (124.6, 34),
                    (120, 25),
                    (114.9, 18.1),
                ]
            )
            path = sh.LineString(outer)
            out = np.array(
                [path.interpolate((i / n) ** 0.965, normalized=True).coords[0] for i in range(n + 1)]
            )
            grid = []
            for j in range(13):
                t = j / 12
                row = []
                for i in range(n * 2 + 1):
                    k = i // 2
                    f = (i % 2) * 0.5
                    a = inner[k] * (1 - f) + inner[min(k + 1, n)] * f
                    b = out[k] * (1 - f) + out[min(k + 1, n)] * f
                    u, v = (1 - t) * a[:2] + t * b
                    if j == 0:
                        h = a[2]
                    elif j == 12 and i == n * 2:
                        h = self.sample(u, v, 18.98, 18.25, 20.25, 2, 0)
                    elif j == 12:
                        h = self.sample(u, v, 14.27, 13.15, 15.18, 2, 0, 0.21)
                    elif i <= 2:
                        # At the two thin projecting corners some rays hit
                        # the next storey down. Trace the upper envelope.
                        h = self.sample(u, v, 23.45 - 9.16 * t**3.8, 13.42, 24.0, 2, 1, 0.7)
                    else:
                        h = self.sample(u, v, 23.45 - 9.16 * t**3.8, 13.42, 24.0)
                    row.append([u, v, h])
                grid.append(np.array(row))
            # Suppress isolated machinery hits without flattening the eaves.
            grid = np.array(grid)
            z = grid[:, :, 2].copy()
            grid[1:-1, 1:-1, 2] = 0.54 * z[1:-1, 1:-1] + 0.115 * (
                z[:-2, 1:-1] + z[2:, 1:-1] + z[1:-1, :-2] + z[1:-1, 2:]
            )
            # The wing overhang rolls down to its lip without folding back
            # up. Smooth only where the slant is steep or returns are sparse.
            h = grid[:, :, 2]
            for _ in range(3):
                neighbours = 0.5 * (h[:-2] + h[2:])
                regular = np.where(np.abs(h[1:-1] - neighbours) > 0.43, 0.76, 0.23)
                h[1:-1] += regular * (neighbours - h[1:-1])
            h[1:] = np.minimum.accumulate(h, axis=0)[1:]
            for j, (a, b) in enumerate(itertools.pairwise(grid)):
                for i in range(len(a) - 1):
                    face = (a[i], a[i + 1], b[i + 1], b[i])
                    uv = [(p[0] * 0.78, p[1]) for p in face]
                    g.quad(*face, (34, (199, 183, 142), 1), uv=uv)
                if j in (0, 8):
                    g.strips(a - [0, 0, 0.38], 0.48, IVORY, FAR, 0.89)
            g.strips(grid[-1] - [0, 0, 0.14], 0.34, GOLD, FAR, 0.45)
            g.strips(grid[:, 0] - [0, 0, 0.14], 0.39, GOLD, FAR, 0.5)
            for i in range(0, n * 2 + 1, 2):
                g.strips(grid[:, i] - [0, 0, 0.21], 0.155, IVORY, MID, 0.32)
            east.append(grid[:, -1])
        edge = crest[-1]
        for j in range(12):

            def row(k):
                t = k / 12
                p = (1 - t) * edge + t * np.array(
                    [
                        (110.0 + 4.9 * s * s, 6.0 + 12.1 * s, 20.96 - 1.91 * s * s)
                        for s in np.linspace(-1.0, 1.0, len(edge))
                    ]
                )
                for i, pt in enumerate(p):
                    if 0 < k < 12:
                        pt[2] = self.sample(*pt[:2], pt[2], 18.15, 23.86, 2)
                p[0], p[-1] = east[0][k], east[1][k]
                if 0 < k < 12:
                    p[1:-1, 2] = 0.25 * p[:-2, 2] + 0.5 * p[1:-1, 2] + 0.25 * p[2:, 2]
                return p

            a, b = row(j), row(j + 1)
            for i in range(len(a) - 1):
                face = (a[i], a[i + 1], b[i + 1], b[i])
                g.quad(*face, PANE, uv=[(p[0] * 0.78, p[1]) for p in face])
                if i % 3 == 0:
                    g.beam(a[i] - [0, 0, 0.19], b[i] - [0, 0, 0.19], 0.17, IVORY, MID, 0.33)
            if j == 11:
                g.strips(b - [0, 0, 0.21], 0.32, GOLD, FAR, 0.34)


def window(g, a, b, low, top, mat, reach=FAR):
    span = math.dist(a, b)
    g.quad(
        (*a, low),
        (*b, low),
        (*b, top),
        (*a, top),
        mat,
        reach,
        ((0, 0), (span, 0), (span, top - low), (0, top - low)),
    )


def railing(g, a, b, h, reach=MID):
    g.wall(a, b, h + 0.085, h + 1.0, BALUSTRADE, reach)
    g.beam((*a, h + 1.062), (*b, h + 1.062), 0.084, BRONZE, reach, 0.078)
    g.beam((*a, h + 0.07), (*b, h + 0.07), 0.127, STAINLESS, reach, 0.13)
    point, length = plane(a, b)
    n = max(1, round(length / 2.1))
    for k in range(n):
        g.beam(point(k * length / n, h + 0.03), point(k * length / n, h + 1.05), 0.063, IRON, CLOSE)


def wings(g, roof):
    # The upper glazed volume projects beyond the shopfronts. The alignment
    # follows the axis break and diagonal end walls of the two pavilions.
    for sign in (-1, 1):
        inside = [
            (1.0, 44),
            (1.2, 41),
            (2.6, 39.1),
            (6.2, 38.3),
            (29, 38.3),
            (38, 37.7),
            (44, 36.0),
            (51, 32.7),
            (83, 12.6),
            (89, 11.6),
            (98, 11.6),
            (103.1, 12.7),
            (106.0, 16.0),
        ]
        depth = 63.5 if sign < 0 else 52.4
        outside = [
            (109.0, 23.0),
            (112.0, 32.0),
            (113.0, depth - 9.2),
            (112.5, depth - 5),
            (110, depth - 1.6),
            (105, depth),
            (7.5, depth),
            (4.1, depth - 1.2),
            (1.85, depth - 3.1),
            (1.1, depth - 5.8),
        ]
        footprint = [(x, 6.0 + sign * v) for x, v in inside + outside]
        shape = sh.Polygon(footprint)
        if not shape.is_valid:
            raise ValueError("Invalid pavilion outline")
        ground = shape.buffer(-1.6, join_style="mitre")
        shop = list(ground.exterior.coords)[:-1]
        g.slab(shape, 13.87, SOFFIT, underside=True)
        g.slab(shape, 14.09, GOLD)
        for a, b in sides(shop):
            window(g, a, b, 8.22, 13.89, SHOPS)
            g.beam((*a, 13.11), (*b, 13.11), 0.19, BRONZE, MID, 0.36)
            g.beam((*a, 13.63), (*b, 13.63), 0.14, WALL_LIGHT, CLOSE, 0.064)
        building, terrace = [], []
        for j, (a, b) in enumerate(sides(footprint)):
            point, length = plane(a, b)
            count = max(1, round(length / 5.45))
            for k in range(count):
                u, v, _ = point(k * length / count, 0)
                height = roof.sample(u, v, 21.3, 15.1, 23.62, 2, 1, 0.34)
                h = min(22.78, height - 0.06)
                building.append((u, v, h))
                terrace.append(3 <= j <= 7)
                if j < 11 or length > 6.0:
                    g.post((u, v), 0.236, 8.35, 14.13, IVORY, FAR, 6)
                    g.post((u, v), 0.32, 13.32, 13.95, CHAMPAGNE, MID, 6)
        for i, (a, b) in enumerate(sides(building)):
            pa, pb = a[:2], b[:2]
            length = math.dist(pa, pb)
            low = 14.09
            if terrace[i]:
                # Recess the intermediate gallery behind the structural
                # piers. Keep the two pavilions open towards the patio.
                low = 18.21
                qa, qb = (a[0], a[1] + sign * 3.1), (b[0], b[1] + sign * 3.1)
                window(g, qa, qb, 14.09, low, SHOPS, MID)
                if not terrace[i - 1]:
                    g.wall(pa, qa, 14.09, low, STONE)
                if not terrace[i + 1]:
                    g.wall(pb, qb, 14.09, low, STONE)
                g.quad((*pa, low), (*pb, low), (*qb, low), (*qa, low), SOFFIT)
                g.beam((*pa, 16.1), (*pb, 16.1), 0.097, BRONZE, CLOSE, 0.102)
                g.beam((*pa, 16.1), (*pa, 18.2), 0.41, IVORY, MID)
                g.beam((*pa, 14.0), (*pa, 16.15), 0.42, IVORY, MID)
                g.beam((*qa, 17.91), (*qb, 17.91), 0.17, WALL_LIGHT, CLOSE, 0.11)
                railing(g, pa, pb, 14.09)
            g.quad(
                (*pa, low),
                (*pb, low),
                b,
                a,
                UPPER,
                uv=((0, 0), (length, 0), (length, b[2] - low), (0, a[2] - low)),
            )
            g.beam((*pa, 13.92), (*pb, 13.92), 0.39, GOLD, FAR, 0.49)
            g.beam(a, b, 0.34, CHAMPAGNE, FAR, 0.43)
            if min(a[2], b[2]) > 18.39:
                g.beam((*pa, 18.18), (*pb, 18.18), 0.42, GOLD, MID, 0.17)
            g.beam((*pa, low), a, 0.194, BRONZE, MID, 0.19)
            g.beam((*pa, 13.34), (*pb, 13.34), 0.18, STAINLESS, CLOSE, 0.095)
            g.beam(a, (*pa, a[2] + 0.42), 0.24, CHAMPAGNE, MID)
        for i in range(1, 16, 2):
            u, v = roof.plan(i, sign)
            x, z = inside[min(round(i * 0.63), 10)]
            g.beam((x, 6 + sign * z, 18.28), (u, v, 22.76), 0.29, IVORY, MID, 0.43)


def lifts(g, a, b, low, top):
    # Paired escalators. They are sloping contact surfaces under the treads,
    # leaving a real underpass and a landing at the level of the galleries.
    point, length = plane(a, b)
    for k in (0.0, -1.42, 1.42):
        g.quad(
            point(0, low, k),
            point(length, top, k),
            point(length, top + 0.87, k),
            point(0, low + 0.87, k),
            BALUSTRADE,
        )
        g.beam(point(0, low + 0.88, k), point(length, top + 0.88, k), 0.128, IRON, MID)
        g.beam(point(0, low, k), point(length, top, k), 0.14, STAINLESS, MID)
    g.beam(point(0, low - 0.22), point(length, top - 0.22), 2.98, STEPS, FAR, 0.43, True)
    count = round((top - low) / 0.196)
    for i in range(count):
        u, y = length * i / count, low + (top - low) * i / count
        g.quad(
            point(u, y, -1.39),
            point(u, y, 1.39),
            point(u, y + (top - low) / count, 1.39),
            point(u, y + (top - low) / count, -1.39),
            IRON,
            CLOSE,
        )
        g.quad(
            point(u, y + (top - low) / count, -1.39),
            point(u, y + (top - low) / count, 1.39),
            point(u + length / count, y + (top - low) / count, 1.39),
            point(u + length / count, y + (top - low) / count, -1.39),
            STAINLESS,
            CLOSE,
        )


def patio(g, garden):
    level, middle, base = garden.deck, 5.18, PATIO_FLOOR
    # Gallery rims and railings stop at the two moving-stair landings and
    # the bridges. The west end has wide terraces leading down from the park.
    for a, b in sides(PATIO):
        if a[0] == b[0] == -2:
            continue
        point, length = plane(a, b)
        window(g, a, b, base, middle, SHOPS)
        window(g, a, b, middle, level - 0.08, UPPER)
        g.beam((*a, middle), (*b, middle), 1.56, STONE, FAR, 0.41)
        g.beam((*a, level - 0.11), (*b, level - 0.11), 0.96, LIME, FAR, 0.42)
        g.beam(point(0.0, middle - 0.29, 0.72), point(length, middle - 0.29, 0.72), 0.086, WALL_LIGHT, MID)
        g.beam(point(0.0, level - 0.39, 0.44), point(length, level - 0.39, 0.44), 0.072, WALL_LIGHT, MID)
        n = max(1, round(length / 5.5))
        for j in range(n):
            x = j * length / n
            g.beam(point(x, base, 0.27), point(x, level - 0.23, 0.27), 0.32, IVORY, MID)
        for f, t in zip(np.linspace(0, length, n + 1), np.linspace(0, length, n + 1)[1:]):
            middle_point = point((f + t) * 0.5, level)
            u, v, _ = middle_point
            if (u < 22.0 and 12.0 < u < 19.0) or (u > 58.8 and abs(v - 2.0) < 3.0):
                continue
            railing(g, point(f, level)[:2], point(t, level)[:2], level)
            railing(g, point(f, middle, 0.75)[:2], point(t, middle, 0.75)[:2], middle)
    # The bridge is flush with the 9.2 m measured deck. Leave the passage
    # under the span clear and do not fill the entire old patio opening.
    g.box(12.0, -25.0, 17.6, 37.0, level - 0.63, level, LIME, cap=PAVING, bottom=True)
    g.box(17.6, -0.25, 59.0, 3.86, level - 0.54, level, STONE, cap=PAVING, bottom=True)
    for x in (12.0, 17.6):
        for z in (-16.0, 28.0):
            g.post((x, z), 0.39, base - 0.01, level - 0.53, LIME, FAR, 8)
    for x in (29.0, 48.0):
        g.post((x, 1.81), 0.46, base - 0.02, level - 0.51, LIME, FAR, 8)
    for z in (-0.25, 3.86):
        railing(g, (17.63, z), (58.94, z), level)
    for z0, z1 in ((-24.8, -20.56), (-17.44, -0.23), (3.86, 29.44), (32.56, 36.87)):
        railing(g, (17.58, z0), (17.58, z1), level)
    railing(g, (12.02, -24.9), (12.02, 36.9), level)

    for i in range(32):
        u = -2.0 + i * 0.413
        h = level - (level - base) * i / 32
        g.box(u, -25.0, u + 0.413, 37.0, h - 0.41, h, STONE, cap=PAVING)
    g.wall((-2.0, -25.0), (-2.0, 37.0), base, level, SHADE)
    for z in (-21.0, -11.0, 6.0, 23.0, 33.0):
        g.beam((-1.92, z, level + 0.87), (11.17, z, base + 1.06), 0.098, BRONZE, MID, 0.083)
        for i in range(0, 33, 4):
            u, h = -1.92 + i * 0.406, level - (level - base) * i / 32
            g.beam((u, z, h - 0.04), (u, z, h + 1.0), 0.068, BRONZE, CLOSE)

    for z in (-19.0, 31.0):
        lifts(g, (32.7, z), (17.55, z), base, level)
    # Original paving motif, inspired by the colourful floor seen inside the
    # patio. A few inlaid concentric loops, no billboard or captured people.
    for x, z, r, color in [
        (26.0, 11.0, 4.2, (147, 120, 71)),
        (32.0, 13.0, 3.1, (75, 120, 131)),
        (34.0, 7.0, 2.2, (142, 113, 90)),
        (26.0, 18.0, 2.5, (107, 145, 123)),
    ]:
        for a, b in sides(circle((x, z), r, 24)):
            g.beam((*a, base + 0.012), (*b, base + 0.012), 0.32, (0, color), CLOSE, 0.027)


def canopee(g, data, garden):
    roof = Roof(data)
    crest = roof.central(g)
    roof.wings(g, crest)
    wings(g, roof)
    patio(g, garden)
