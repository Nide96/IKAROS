"""Urban lakes, surveyed bank profiles, park paths and footbridges.

Water sits over a separate bathymetry. Surface kind 29 gives the flight
solver a pool contact, distinct from a safe landing on the shore or deck.
"""

from itertools import pairwise
from math import cos, sin, pi, ceil
import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_canal import BASIN, BANK, DARK
from paris_halles import nearby
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, LIME, LAWN, plane, circle
from paris_industrial import lathe
from paris_ordres import column, vault, SLATE, COPPER
from paris_plantes import Parterre, SAND
from paris_rives import Square

RUSH = (0, (131, 143, 69))
LEAF = (0, (86, 124, 69))
REED = (0, (158, 137, 87))
TARN = (29, (50, 94, 90), 3)
WOOD = (4, (150, 121, 90))
MOSS = (31, (98, 126, 69), 22)
RED = (21, (169, 106, 82))
MIST = (34, (169, 197, 196), 4)
ROCK = [(4, c) for c in ((122, 118, 103), (101, 112, 96), (122, 124, 109), (137, 132, 117))]


def stream():
    # The small outflow is too narrow for the surface polygon. Follow
    # the meander below the surveyed raised footpath towards the grotto.
    return sh.LineString(
        [
            (-22.8, 29.4),
            (-26.63, 32.58),
            (-32, 34.26),
            (-38.55, 35.9),
            (-46.16, 37.83),
            (-51.18, 37.87),
        ]
    ).buffer(2.84, quad_segs=5)


def basins(key, site):
    levels = site["controls"]
    for number, outline in sorted(site["pools"].items()):
        shape = sh.from_wkt(outline)
        if key == "monceau":
            shape = shape.union(stream()).simplify(0.09)
            y = levels["water_naumachie"][1]
        elif key == "batignolles":
            y = levels[
                "water_"
                + {"2207290775": "main", "0356563931": "upper", "0356563930": "lower"}[number]
            ][1]
        elif key == "champ":
            # The scanner seldom returned from the water near the Eiffel
            # Tower. Fit a low surface below the adjacent dry ground.
            y = levels["court_sw" if number == "0000144784" else "court_ne"][1] - 0.33
        else:
            y = levels["court_island"][1] - 0.24
        yield shape, y


class Pond(Square):
    ground_ids = (5, 20)

    def __init__(self, site, key, edges):
        self.frame = Frame(*site["frame"])
        self.local, self.world = self.frame.local, self.frame.world
        self.rim = {}
        self.edges = edges
        self.key = key
        self.cup = sh.union_all([shape for shape, y in edges])
        # Fill holes only in the soil cut. Raised islands and their retaining
        # walls are triangulated independently of the adjacent water.
        area = self.cup.buffer(0.84, quad_segs=3)
        if key == "batignolles" and len(edges) > 1:
            area = sh.union_all([area, sh.LineString([(12, 24.38), (83, -3.53)]).buffer(3.2)])
        self.inside = sh.Polygon(area.exterior).simplify(0.15)
        self.cutout = sh.transform(
            self.inside.buffer(
                1.09 if key == "batignolles" else 0.81 if key == "champ" else 3.78, quad_segs=3
            ),
            self.world,
        )
        self.y = min(y for q, y in edges)

    def height(self, u, v):
        return self.y + (0.16 if self.key == "batignolles" else 0.23)

    def floors(self, g):
        # Keep the transition at bank height. Sloping it all the way to
        # the bottom creates a steep, visible moat around the water.
        tone = SAND if self.key == "batignolles" else MOSS
        self.transition(g, tone)

        def slope(u, v):
            if self.cup.boundary.distance(sh.Point(u, v)) < 0.003:
                return self.y - 0.31
            return self.height(u, v)

        g.slab(self.inside.difference(self.cup), slope, tone)
        g.slab(self.cup, self.y - 0.31, BANK)

    def model(self, g):
        for shape, y in self.edges:
            g.slab(shape, y, BASIN if self.key != "temple" else TARN)
            if self.key == "batignolles":
                top = self.y + 0.16
                for a, b in pairwise(shape.exterior.coords):
                    g.wall(a, b, y - 0.41, top, WOOD)
                    g.beam((*a, top + 0.035), (*b, top + 0.035), 0.118, DARK, MID)
            else:
                n = ceil(shape.length / 2.5)
                for i in range(n):
                    if i % 4 == 0:
                        continue
                    p = shape.exterior.interpolate(i / n, normalized=True)
                    if self.key == "monceau" and p.x < -30:
                        continue
                    reeds(g, p.x, p.y, y, 8)
                    if i % 3 == 0:
                        stone(g, p.x, p.y, y, 0.55 + 0.23 * cos(i * 7), 0.38 + 0.17 * sin(i * 7), i)

    def plant(self, source, patch):
        for i, layer, detail, size, box, mesh in nearby(source, self.cutout.bounds):
            if layer != 3:
                continue
            u, v = self.local(mesh[:, ::2][:, :2]).T
            inn = sh.contains_xy(self.inside.buffer(0.66), u, v)
            lost = sh.contains_xy(self.cup.buffer(-0.11), u, v)
            if self.key == "monceau":
                lost |= (u + 38.55) ** 2 + (v - 35.9) ** 2 < 32
                # Retain the willow by the water on a small planted island.
                willow = (u - 6.9) ** 2 + (v + 4.7) ** 2 < 0.42**2
                lost &= ~willow
            if not (inn | lost).any():
                continue
            new = mesh.copy()
            new[inn, 1] = self.y + (0.09 if self.key == "batignolles" else 0.18)
            patch.replace(i, len(mesh), size, layer, detail, new[~lost])


class Lawn(Parterre):
    """Three separate lawns. Gaps retain the existing roundabout and roads."""

    ground_ids = (5, 20)

    def __init__(self, site, xs):
        self.setup(site, xs, (-11.5, -8.32, -7.81, 5.82, 9.24, 22.64, 23.14, 26.21))
        self.base = [self.levels["court_" + s][1] for s in "abcdefgh"]

    def height(self, u, v):
        return float(np.interp(u, (107, 183, 237, 313, 434, 570, 627, 728), self.base))

    def floors(self, g):
        self.transition(g, SAND)
        for i, (l, r) in enumerate(pairwise(self.xx)):
            for j, (a, b) in enumerate(pairwise(self.zz)):
                mat = (
                    (LAWN if i % 4 == 0 else MOSS)
                    if not i % 2 and j in (2, 4)
                    else BANK
                    if j in (1, 5)
                    else SAND
                )
                g.slab(sh.box(l, a, r, b), self.height, mat)


def landscape(source, patch, g, key, site):
    edges = list(basins(key, site))
    if key == "batignolles":
        parts = [Pond(site, key, edges[:2]), Pond(site, key, edges[2:])]
    else:
        parts = [Pond(site, key, [edge]) for edge in edges]
    if key == "champ":
        for xs in (
            (102, 161, 165, 232, 237, 290),
            (424, 479, 483, 527, 531, 565),
            (610, 654, 660, 717),
        ):
            parts.append(Lawn(site, xs))
    parts[0].pack(source, patch, *parts[1:])
    for part in parts:
        part.plant(source, patch)
        if isinstance(part, Pond):
            part.model(g)


def stone(g, x, z, b, r, t, k):
    n = 7
    tiers = []
    for j, (size, y) in enumerate(((1.04, -0.2), (0.94, 0.38), (0.62, 0.85), (0.21, 1))):
        tiers.append(
            [
                (
                    x + r * size * cos(2 * pi * i / n + k) * (0.94 + 0.09 * sin(i + j)),
                    z + r * 0.78 * size * sin(2 * pi * i / n + k),
                    b + t * (y + 0.092 * cos(k + 3 * i + j)),
                )
                for i in range(n)
            ]
        )
    for p, q in pairwise(tiers):
        for i in range(n):
            g.quad(p[i - 1], p[i], q[i], q[i - 1], ROCK[(i + k) % 4])
    for i in range(2, n):
        g.tri(tiers[-1][0], tiers[-1][i - 1], tiers[-1][i], ROCK[k % 4])


def reeds(g, x, z, y, count=18):
    for j in range(count):
        v = x + 0.64 * cos(j * 2.39) * (j / count) ** 0.5
        w = z + 0.57 * sin(j * 2.39) * (j / count) ** 0.5
        t = 0.47 + 0.35 * abs(cos(3.7 * j))
        for s in (-1, 1):
            o = sin(10 * j + s) * 0.21
            g.tri(
                (v - 0.05, w - 0.04, y - 0.12),
                (v + 0.05, w + 0.04, y - 0.12),
                (v + o, w + s * 0.2, y + t),
                RUSH if j % 5 else REED,
                MID,
            )
        if j % 4 == 0:
            g.beam((v, w, y), (v + 0.05, w, y + t + 0.19), 0.04, REED, CLOSE)


def island(g, x, z, b, r):
    lathe(
        g,
        x,
        z,
        [(b - 0.3, r), (b + 0.14, r * 0.93), (b + 0.26, r * 0.75), (b + 0.38, r * 0.41)],
        MOSS,
        FAR,
        16,
        True,
    )
    for i in range(7):
        a = i * pi * 2 / 7
        reeds(g, x + r * 0.93 * cos(a), z + r * 0.93 * sin(a), b)


def arched_path(g, y, level, approach):
    # Centre of the raised north-south sentier. Local depth follows the
    # channel. The opening, arch ring, handrail and stairs are independent.
    def f(u, h, d=0):
        return -38.55 + 0.2425 * u + 0.97015 * d, 35.9 + 0.97015 * u - 0.2425 * d, h

    span = 3.12
    spring = y + 0.11

    def top(u):
        return (
            level
            - 0.042 * min(abs(u), 3.12)
            - max(abs(u) - 3.12, 0) * (level - 0.131 - approach) / 3.76
        )

    vault(
        g,
        lambda u, h, d=0: f(u, h, d + 1.67),
        0,
        spring,
        span,
        level - spring - 0.61,
        level - 0.361,
        3.34,
        RED,
        16,
    )
    for s in (-1, 1):
        for i in range(10):
            u, v = s * 0.688 * i, s * 0.688 * (i + 1)
            g.quad(
                f(u, top(u), -1.67),
                f(v, top(v), -1.67),
                f(v, top(v), 1.67),
                f(u, top(u), 1.67),
                SAND,
            )
            if i >= 4:
                g.quad(
                    f(u, y - 0.31, -1.67),
                    f(v, y - 0.31, -1.67),
                    f(v, y - 0.31, 1.67),
                    f(u, y - 0.31, 1.67),
                    STONE,
                )
            for d in (-1.67, 1.67):
                floor = level - 0.36
                start = max(min(abs(u), span), 0)
                end = min(abs(v), span)
                if start < end:
                    a, c = s * start, s * end
                    g.quad(f(a, floor, d), f(c, floor, d), f(c, top(c), d), f(a, top(a), d), RED)
                if abs(v) > span:
                    a = s * max(span, abs(u))
                    g.quad(
                        f(a, y - 0.81, d), f(v, y - 0.81, d), f(v, top(v), d), f(a, top(a), d), RED
                    )
                for lift, width in ((0.035, 0.33), (1.04, 0.26)):
                    g.beam(f(u, top(u) + lift, d), f(v, top(v) + lift, d), width, LIME, FAR, 0.16)
                a = (u + v) / 2
                x, z, _ = f(a, 0, d)
                h = top(a)
                lathe(
                    g,
                    x,
                    z,
                    [
                        (h + 0.07, 0.142),
                        (h + 0.26, 0.12),
                        (h + 0.42, 0.074),
                        (h + 0.73, 0.135),
                        (h + 0.98, 0.087),
                    ],
                    LIME,
                    MID,
                    7,
                )
        u = s * span
        g.quad(
            f(u, y - 0.71, 1.67),
            f(u, y - 0.71, -1.67),
            f(u, spring, -1.67),
            f(u, spring, 1.67),
            STONE,
        )
        for u in (-6.77, -3.3, 0, 3.3, 6.77):
            x, z, _ = f(u, 0, s * 1.67)
            g.box(x - 0.28, z - 0.28, x + 0.28, z + 0.28, top(u) - 0.06, top(u) + 1.27, LIME)
    from paris_eustache import arc

    arc(
        g,
        lambda u, h, d=0: f(u, h, -1.67 - d),
        0,
        spring,
        span,
        0.22,
        0.11,
        LIME,
        MID,
        16,
        rise=level - spring - 0.61,
    )


def monceau(g, h, site):
    c = site["controls"]
    y = c["water_naumachie"][1]
    island(g, 6.9, -4.7, y, 3.61)
    arched_path(g, y, c["court_bridge"][1], c["court_slope"][1])

    # Colonnade on the eastern segment of the pond. Keep the centre
    # open below the entablature, including the spaces between columns.
    def point(a, r=12.92):
        return 16.83 + r * cos(a), -12.31 + r * sin(a)

    n = 21
    arc = [-2.021 + 3.031 * j / (n - 1) for j in range(n)]
    base = y + 0.26
    t = h["bank"]
    for a in arc:
        x, z = point(a)
        column(g, x, z, base, t - 0.43, 0.237, FAR, n=10)
        g.post((x, z), 0.51, y - 0.63, base + 0.14, LIME, FAR, 10)
    for a, b in pairwise(arc):
        for lift, w, d, mat in (
            (-0.41, 0.76, 0.37, STONE),
            (-0.132, 1.04, 0.19, LIME),
            (0.046, 1.12, 0.15, WARM),
        ):
            g.beam((*point(a), t + lift), (*point(b), t + lift), w, mat, FAR, d)
        g.beam((*point(a), base - 0.17), (*point(b), base - 0.17), 1.21, STONE, FAR, 0.41)
    for j in range(11):
        stone(g, -50.36 + 1.01 * cos(j), 35.4 + j * 0.48, y, 1.97, 1.61 + 0.82 * sin(j * 0.31), j)
    for a, b in (
        (-6, -9),
        (-15, 13),
        (-22, 30),
        (-31, 32),
        (-42, 34),
        (-26, 22),
        (1, 11),
        (20, -1),
    ):
        reeds(g, a, b, y)


def boardwalk(g, a, b, r, y, rail):
    f, w = plane(a, b)
    frame = [f(u, 0, d)[:2] for u, d in ((0, -r), (w, -r), (w, r), (0, r))]
    g.solid(frame, y - 0.34, y, WOOD, bottom=True)
    for s in (-1, 1):
        g.beam(f(0, y - 0.06, s * r), f(w, y - 0.06, s * r), 0.117, DARK, FAR, 0.18)
        for i in range(ceil(w / 4.18)):
            x, z, _ = f((i + 0.5) * w / ceil(w / 4.18), 0, s * (r - 0.22))
            g.post((x, z), 0.13, y - 1.32, y - 0.25, DARK, FAR, 6)
        if rail:
            for j in range(ceil(w / 1.76) + 1):
                u = j * w / ceil(w / 1.76)
                g.beam(f(u, y, s * r), f(u, y + 1.14, s * r), 0.057, DARK, MID)
            for y0 in (0.24, 0.57, 0.88, 1.14):
                g.beam(f(0, y + y0, s * r), f(w, y + y0, s * r), 0.062, DARK, MID)
    for i in range(1, ceil(w / 0.32)):
        u = i * w / ceil(w / 0.32)
        g.quad(
            f(u - 0.012, y + 0.013, -r),
            f(u + 0.012, y + 0.013, -r),
            f(u + 0.012, y + 0.013, r),
            f(u - 0.012, y + 0.013, r),
            DARK,
            CLOSE,
        )


def batignolles(g, h, site):
    c = site["controls"]
    y = c["water_upper"][1]
    # The raised timber crossing sits just above the oblique walkway.
    # Leave unobstructed gaps in the rails on each approach.
    level = c["court_path"][1] + 0.117
    boardwalk(g, (8.48, 25.89), (89.11, -5.95), 1.65, level, False)
    boardwalk(g, (42.17, -5.41), (42.17, 48.8), 2.27, level + 0.039, False)
    boardwalk(g, (-62.9, -68.07), (34.04, -66.81), 1.42, c["court_left"][1] + 0.22, True)
    boardwalk(g, (37.35, -65.94), (38.67, -30.99), 1.02, c["court_side"][1] + 0.13, True)
    for a, b in (((8.48, 25.89), (89.11, -5.95)), ((42.17, -5.41), (42.17, 48.8))):
        f, w = plane(a, b)
        oblique = a[0] != b[0]
        r = 1.61 if oblique else 2.24
        for sign in (-1, 1):
            for l, p in (
                ((0.34, 32.19), (40.26, w - 0.29)) if oblique else ((0.19, 14.7), (21.64, w - 0.18))
            ):
                for lift, color in ((0.33, DARK), (0.72, DARK), (1.017, WOOD)):
                    g.beam(
                        f(l, level + lift, sign * r),
                        f(p, level + lift, sign * r),
                        0.066 if lift < 1 else 0.126,
                        color,
                        MID,
                    )
                k = ceil((p - l) / 2.07)
                for j in range(k + 1):
                    u = l + (p - l) * j / k
                    g.beam(f(u, level, sign * r), f(u, level + 1.079, sign * r), 0.078, DARK, MID)
    # Keep vegetation off the planks and out of the landing lanes.
    paths = sh.union_all(
        [
            sh.LineString([(8.48, 25.89), (89.11, -5.95)]).buffer(2.51),
            sh.LineString([(42.17, -5.41), (42.17, 48.8)]).buffer(3.14),
        ]
    )
    for j in range(8):
        x, z = 22.3 + j * 5.7, 30.4 - j * 1.52
        for i in range(8):
            u, v = x + 0.5 * i, z + 0.61 * sin(i + j)
            if not sh.contains_xy(paths, u, v):
                reeds(g, u, v, y)
    for j, (a, b) in enumerate(
        (
            (15, 14),
            (27, 9),
            (28, 31),
            (49, 5),
            (75, 5),
            (52, 21),
            (56, 21),
            (70, 13),
            (72, 16),
            (-41, -36),
            (-31, -39),
            (3, -37),
            (18, -39),
        )
    ):
        for i in range(5):
            u, v = a + i * 0.53, b + 0.88 * sin(j + i * 0.52)
            if not sh.contains_xy(paths, u, v):
                reeds(g, u, v, y)
        if j % 2 == 0:
            for i in range(8):
                x, z = a + 2.42 * cos(i * 1.427), b + 1.93 * sin(i * 1.437)
                g.slab(
                    sh.Polygon(circle((x, z), 0.22 + 0.04 * (i % 3), 8)),
                    y + 0.033 + i * 0.003,
                    LEAF,
                    CLOSE,
                )


def champ(g, h, site):
    # Rocks and aquatic planting leave the middle of both ponds free.
    for shape, y in basins("champ", site):
        for j in range(36):
            a = shape.exterior.interpolate(j / 36, normalized=True)
            if j % 4 == 0:
                stone(g, a.x, a.y, y, 0.71 + 0.23 * sin(j), 0.46 + 0.14 * cos(j), j)
            elif j % 3:
                reeds(g, a.x, a.y, y)
    # The paved strips stop at the existing cross streets. Low stone
    # edges and intermittent bollards retain a clear central FPV route.
    for xx in (
        (102, 161, 165, 232, 237, 290),
        (424, 479, 483, 527, 531, 565),
        (610, 654, 660, 717),
    ):
        field = Lawn(site, xx)
        for l, r in list(pairwise(xx))[::2]:
            for z in (-8.13, 22.94):
                n = ceil((r - l) / 7.61)
                for i in range(n):
                    u = l + (r - l) * (i + 0.5) / n
                    b = field.height(u, z) - 0.064
                    g.post((u, z), 0.12, b, b + 0.63, DARK, MID, 6)
                    g.post((u, z), 0.137, b + 0.57, b + 0.68, COPPER, CLOSE, 6)
                g.beam(
                    (l, z, field.height(l, z) + 0.045),
                    (r, z, field.height(r, z) + 0.045),
                    0.23,
                    STONE,
                    FAR,
                    0.16,
                )


def temple(g, h, site):
    y = site["controls"]["court_island"][1] - 0.24
    for j in range(12):
        stone(
            g, -9.6 + 0.54 * j, -8.19 - 0.49 * j + cos(j), y, 1.52, 1.23 + 1.01 * sin(j * 0.26), j
        )
    for k in range(12):
        a, b = -7.65 + 0.15 * k, -8.94 - 0.073 * k

        def fall(i, offset):
            t = i / 8
            return (
                a + 1.09 * t + offset + 0.033 * sin(i + k),
                b + 2.55 * t - 0.43 * offset + 0.11 * cos(k * 0.73),
                y + 1.77 - 1.91 * t * t + 0.06 * cos(i + k * 0.34),
            )

        shade = (0, (172, 197, 196)) if k % 4 else MIST
        for i in range(8):
            w = 0.098 + 0.028 * cos(i + k)
            g.quad(fall(i, -w), fall(i, w), fall(i + 1, w), fall(i + 1, -w), shade, MID)
        x, z, _ = fall(8, 0)
        g.slab(
            sh.Polygon(circle((x, z), 0.25 + 0.08 * cos(k), 8)),
            y + 0.018 + k * 0.004,
            (0, (175, 197, 183)),
            MID,
        )
        for j in range(3):
            u, v = x + 0.34 * sin(j + k), z + 0.29 * cos(j * 1.37 + k)
            g.tri(
                (u - 0.053, v, y + 0.05),
                (u + 0.06, v, y + 0.05),
                (u + 0.09, v + 0.13, y + 0.22 + 0.14 * cos(j - k)),
                shade,
                CLOSE,
            )
    for a, b in ((-10, -2), (-2, -8), (8, 9), (10, 6), (8, 1), (3, 9), (1, -7)):
        reeds(g, a, b, y)
    # Octagonal music pavilion with a real shaded underside, a stone
    # plinth and wrought iron uprights. Keep the aisle through the centre.
    x, z = -33.52, 8.62
    b = site["controls"]["court_music"][1] + 0.68
    t = h["roof_music"]
    g.post((x, z), 5.14, b - 1.42, b, STONE, FAR, 8)
    g.post((x, z), 5.23, b - 0.17, b + 0.04, LIME, FAR, 8)
    g.post((x, z), 5.54, t - 1.94, t - 1.73, LIME, FAR, 8)
    g.slab(sh.Polygon(circle((x, z), 5.54, 8, pi / 8)), t - 1.94, LIME, FAR, True)
    p = circle((x, z), 4.63, 8, pi / 8)
    for i, (a, c) in enumerate(pairwise([*p, p[0]])):
        g.post(a, 0.144, b, t - 1.89, DARK, FAR, 8)
        g.post(a, 0.231, b + 0.03, b + 0.73, DARK, MID, 8)
        f, w = plane(a, c)
        if i not in (3, 7):
            for j in range(1, 13):
                u = j * w / 13
                g.beam(f(u, b), f(u, b + 0.91), 0.046, DARK, CLOSE)
            g.beam(f(0, b + 0.93), f(w, b + 0.93), 0.081, DARK, MID)
        for sign in (-1, 1):
            u, v = (0, 0.98) if sign > 0 else (w, w - 0.98)
            g.beam(f(u, t - 2.82), f(v, t - 1.95), 0.11, DARK, MID)
    g.solid(circle((x, z), 5.57, 8, pi / 8), t - 1.73, t - 1.53, DARK)
    roof = circle((x, z), 5.5, 8, pi / 8)
    for a, c in pairwise([*roof, roof[0]]):
        g.tri((*a, t - 1.54), (*c, t - 1.54), (x, z, t), SLATE)
        g.beam((*a, t - 1.51), (x, z, t + 0.04), 0.084, COPPER, MID)
    g.post((x, z), 0.113, t - 0.27, t + 0.56, DARK, MID)
