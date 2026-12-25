"""Arènes de Lutèce, in their current partial state, open to the public.

The two surviving blocks of stepped seating are deliberately discontinuous.
The site uses a separate dry ground mesh in the original Paris tile grid.
"""

from math import cos, sin, pi, atan2, hypot
from itertools import pairwise
import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, LIME, plane
from paris_rives import Square, SAND
from paris_eustache import arch
from paris_ordres import SHUTTER

RUBBLE = (21, (154, 142, 118))
SUN = (21, (200, 184, 158))
SILL = (21, (181, 167, 139))
SEAT = (21, (188, 178, 158))
LANDING = (36, (195, 180, 158), 4)
DIRT = (36, (222, 175, 128), 5)
BENCH = (43, (49, 91, 72))
IRON = (43, (77, 83, 78))


class Arena(Square):
    def __init__(self, site):
        self.frame = Frame(*site["frame"])
        self.local, self.world = self.frame.local, self.frame.world
        self.rim = {}
        self.base = site["controls"]["street"][1]
        self.levels = site["controls"]
        self.canopy = site["canopy"]
        # Median intact crest. Exclude the adjoining buildings and the
        # two opposite ramps. Interpolate the sand edge around the gates.
        samples = [p for p in site["edge"] if p[3] is not None and 20.25 < p[3] < 20.91]
        self.crest = round(float(np.median([p[3] for p in samples])), 2)
        keys = [p for p in site["edge"] if p[2] < 29.35 and p[0] != 190 and p[0] != 320]
        self.angles = [p[0] for p in keys]
        self.radii = [p[2] for p in keys]
        # The backs of the houses along rue Monge form a chord of the
        # ellipse. Keep the public plaza on its own side of that line.
        # Trim the apron along the two park paths. Use concentric
        # sections with a consistent vertex count. Boolean cuts against
        # the same chord can otherwise collapse a triangle after packing.
        self.rings = []
        a = np.deg2rad(np.arange(0, 360, 5))
        direction = np.column_stack([np.cos(a), np.sin(a)])
        centre = np.array([4.0, -9.0])
        sand = np.array([self.radius(i) + 0.04 for i in range(0, 360, 5)])
        rim = sand + 10.32
        for normal, limit in [((-1, -1), 41.72), ((1, 1), 46.67), ((-1, 39 / 87), 17.48)]:
            distance = (limit - np.dot(centre, normal)) / np.maximum(0.001, direction @ normal)
            rim = np.minimum(rim, distance)
        inner = np.minimum(sand, rim - 1.24)
        for t in (0, 0.162, 0.42, 0.75, 1):
            ring = sh.Polygon(centre + direction * ((1 - t) * inner + t * rim)[:, None])
            if not ring.is_valid or (self.rings and not ring.contains(self.rings[-1])):
                raise ValueError("Invalid arena boundary")
            self.rings.append(ring)
        self.inside = self.rings[-1]
        self.sand = self.rings[0]
        self.cutout = sh.transform(self.inside.buffer(2.87, join_style="mitre"), self.world)
        self.slope = np.linalg.lstsq(
            np.array([[-9, -7, 1], [10, 6, 1], [-1.6, -14, 1], [4.4, 11.77, 1], [0, 0, 1]]),
            [
                self.levels[k][1]
                for k in ("floor_west", "floor_east", "floor_north", "floor_south", "street")
            ],
            rcond=None,
        )[0]

    def radius(self, t):
        return float(np.interp(t, self.angles, self.radii, period=360))

    def p(self, t, d):
        a = t * pi / 180
        r = self.radius(t) + d
        return 4.0 + r * cos(a), -9.0 + r * sin(a)

    def height(self, u, v):
        t = atan2(v + 9, u - 4) * 180 / pi % 360
        delta = hypot(u - 4, v + 9) - self.radius(t)
        a, b, h = self.slope
        floor = a * u + b * v + h
        if delta < 0.41:
            return floor
        # The access paths retain the gentle ramp of the survey. Under
        # stonework, the inclined bed remains below the step nosings.
        if 38 < t < 58 or 230 < t < 250 or 315 < t < 325:
            return floor + min(1.42, 0.118 * delta)
        grade = 4.06 if 57 <= t <= 231 else 2.26
        return floor + grade * min(1, (delta - 0.4) / 10)

    def floors(self, g):
        self.transition(g, LANDING)
        g.slab(self.sand, self.height, DIRT)
        # Split the sloped apron into strips for the landing and ramps.
        for i, (inner, outer) in enumerate(pairwise(self.rings)):
            g.slab(outer.difference(inner), self.height, SAND if i < 2 else LANDING)

    def segment(self, g, t, u, d0, d1, low, top, mat, *, cap=None, ends=True):
        a, b, c, d = self.p(t, d0), self.p(u, d0), self.p(u, d1), self.p(t, d1)
        g.wall(a, b, low, top, mat)
        g.quad((*a, top), (*b, top), (*c, top), (*d, top), cap or mat)
        g.wall(c, d, low, top, mat)
        if ends:
            g.wall(a, d, low, top, mat)
            g.wall(c, b, low, top, mat)

    def masonry(self, g):
        # The current perimeter has two pedestrian gates. The arena
        # also has a narrow notch at the stage and an old passage
        # between the stepped stands.
        levels = [(0, 37), (59, 125), (130, 180), (184, 230), (251, 315), (324, 360)]
        b = self.base
        h = self.crest
        for a, z in levels:
            edges = np.linspace(a, z, round((z - a) * 0.62) + 1)
            for i, (p, q) in enumerate(pairwise(edges)):
                self.segment(
                    g,
                    p,
                    q,
                    0.03,
                    1.98,
                    b - 0.62,
                    h - 0.21,
                    RUBBLE if i % 4 == 1 else SILL,
                    ends=False,
                )
                # Independent coping stones with closed end faces.
                self.segment(
                    g,
                    p + 0.016,
                    q - 0.016,
                    -0.11,
                    2.04,
                    h - 0.24,
                    h + 0.031 * sin(4 * p),
                    STONE if i % 5 else WARM,
                )
                if i in (0, len(edges) - 2):
                    theta = p if i == 0 else q
                    if 0 < theta < 360:
                        g.wall(self.p(theta, 0.03), self.p(theta, 1.98), b - 0.6, h - 0.17, RUBBLE)
            if a in (0, 251, 324):
                # Broad surviving stage platform.
                for p, q in pairwise(edges):
                    self.segment(
                        g, p, q, 1.96, 7.81, b - 0.03, h - 0.09, SILL, cap=LANDING, ends=False
                    )
        # Low broken foundations along the orchestra side.
        for j, t in enumerate((259, 269, 279, 288, 298, 308, 332, 342, 352, 2, 12, 22, 32)):
            high = h + 0.46 + 0.16 * sin(j * 3.13)
            self.segment(g, t, t + 3.07, 5.57, 6.91, h - 0.19, high, STONE)
            if j in (1, 4, 8, 11):
                self.segment(g, t + 0.32, t + 2.68, 5.73, 6.69, high - 0.09, high + 0.49, WARM)
        for t in (264, 284, 303, 337, 358, 16):
            p = self.p(t, 1.09)
            g.post(p, 0.33, h - 0.29, h + 0.41, STONE, FAR, 10)
            g.post(p, 0.38, h + 0.39, h + 0.53, SUN, MID, 10)
        # Small dark openings below the terrace, spaced between the
        # lower courts. These shallow recesses remain closed at the back.
        for t in (72, 92, 111, 193, 217):
            p, q = self.p(t - 1.42, -0.19), self.p(t + 1.42, -0.19)
            f, w = plane(p, q)
            arch(g, f, w * 0.5, b + 0.27, h - 1.03, w * 0.386, SHUTTER, divisions=1, tracery=False)
            for x in np.linspace(0.21, w - 0.21, 6):
                g.beam(f(x, b + 0.24, 0.14), f(x, h - 0.84, 0.14), 0.053, IRON, CLOSE)

    def bleachers(self, g):
        # South and north-west seating survive in two separate fans.
        for start, end, rows, rise, pitch in [
            (61, 118, 9, 0.354, 0.931),
            (190, 229, 10, 0.407, 0.859),
        ]:
            breaks = [start, (start + end) * 0.5 - 1.44, (start + end) * 0.5 + 1.44, end]
            for j, (a, b) in enumerate(pairwise(breaks)):
                stair = j == 1
                n = rows * (2 if stair else 1)
                for k in range(n):
                    d0 = 2.06 + pitch * k * (0.5 if stair else 1)
                    d1 = d0 + pitch * (0.5 if stair else 1)
                    top = self.crest + (k + 1) * rise * (0.5 if stair else 1)
                    edges = np.linspace(a, b, 1 + max(1, round((b - a) * 0.49)))
                    for i, (t, u) in enumerate(pairwise(edges)):
                        base = (
                            self.crest - 0.84
                            if k == 0
                            else top - (rise * 0.5 if stair else rise) - 0.26
                        )
                        col = SUN if stair else (SEAT, SILL, SEAT, STONE)[(k + 3 * i + j) % 4]
                        self.segment(
                            g,
                            t + 0.003,
                            u - 0.003,
                            d0,
                            d1,
                            base,
                            top,
                            col,
                            ends=i == 0 or i == len(edges) - 2,
                        )
                        g.beam(
                            (*self.p(t, d0), top - 0.052),
                            (*self.p(u, d0), top - 0.052),
                            0.089,
                            LIME,
                            MID,
                            0.098,
                        )
            for t in (start, end):
                p, q = self.p(t, 1.97), self.p(t, 2.03 + pitch * rows)
                top = self.crest + rise * rows
                g.quad(
                    (*p, self.base - 0.27),
                    (*q, self.base - 0.27),
                    (*q, top),
                    (*p, self.crest),
                    RUBBLE,
                )
                g.beam((*p, self.crest + 0.18), (*q, top + 0.18), 0.45, SILL, FAR)
            for a, b in pairwise(np.linspace(start, end, 18)):
                d = 2.06 + pitch * rows
                top = self.crest + rows * rise
                self.segment(g, a, b, d, d + 0.59, self.crest - 1.56, top + 0.44, STONE, ends=False)
                g.beam((*self.p(a, d), top + 0.44), (*self.p(b, d), top + 0.44), 0.31, SUN, FAR)
        # Discrete flights on either side of the ramp towards the square.
        for t in (231.5, 54.1):
            for i in range(11):
                self.segment(
                    g,
                    t,
                    t + 3.26,
                    i * 0.38,
                    (i + 1) * 0.38,
                    self.base - 0.2,
                    self.base + (i + 1) * 0.221,
                    SILL,
                )

    def furniture(self, g):
        # Bidirectional green timber benches. Work in a tangent frame so
        # that the back follows the wall even at the ends of the ellipse.
        for theta in (
            6,
            20,
            33,
            65,
            84,
            104,
            121,
            140,
            159,
            175,
            185,
            203,
            225,
            255,
            274,
            293,
            311,
            331,
            349,
        ):
            a, c = self.p(theta - 2.95, -0.96), self.p(theta + 2.95, -0.96)
            f, w = plane(a, c)
            y = self.height(*self.p(theta, -0.96))
            for u in (0.16, w - 0.16):
                for v in (-0.17, 0.17):
                    g.beam(f(u, y - 0.12, v), f(u, y + 0.445, v), 0.086, IRON, MID)
                g.beam(f(u, y + 0.42, -0.22), f(u, y + 0.42, 0.22), 0.091, IRON, MID)
            for v in (-0.18, 0, 0.18):
                g.beam(f(0, y + 0.49, v), f(w, y + 0.49, v), 0.15, BENCH, FAR, 0.073, True)
            for u in (0.19, w - 0.19):
                g.beam(f(u, y + 0.4, -0.17), f(u, y + 0.94, -0.265), 0.075, IRON, MID)
            for offset in (0.72, 0.875):
                g.beam(
                    f(0, y + offset, -0.23), f(w, y + offset, -0.23), 0.071, BENCH, MID, 0.13, True
                )
        # A continuous handrail flanks the two half-depth staircases.
        for a, b, n, rise, pitch in [(61, 118, 9, 0.354, 0.931), (190, 229, 10, 0.407, 0.859)]:
            for t in ((a + b) * 0.5 - 1.42, (a + b) * 0.5 + 1.42):
                points = []
                for k in np.linspace(0, n, 7):
                    y = self.crest + k * rise
                    p = self.p(t, 2.1 + pitch * k)
                    g.post(p, 0.043, y - 0.13, y + 0.99, IRON, MID, 6)
                    points.append((*p, y + 0.99))
                g.strips(points, 0.092, IRON, MID)
            for d in (0, 0.67):
                points = []
                for t in np.linspace(a, b, 20):
                    p = self.p(t, 2.27 + n * pitch)
                    y = self.crest + n * rise + 0.72
                    if not d:
                        g.post(p, 0.042, y - 0.46, y + 0.7, IRON, MID, 6)
                    points.append((*p, y + d))
                g.strips(points, 0.087, IRON, MID)

    def model(self, g):
        self.masonry(g)
        self.bleachers(g)
        self.furniture(g)

    def plant(self, source, patch):
        """Refit the existing instances. Probe the actual packed surface."""
        import gzip, json, zlib
        from pathlib import Path
        from paris_halles import nearby
        from paris_architecture import VERTEX

        models = json.loads(
            gzip.decompress(Path(__file__).with_name("paris_halles.json.gz").read_bytes())
        )["crowns"]["models"]
        blocks = {}
        terrain = []
        for i, layer, detail, size, box, mesh in nearby(source, self.cutout.buffer(18).bounds):
            if layer == 3:
                blocks[i] = (size, mesh.copy(), [])
            if layer == 0:
                if i in patch.records:
                    raw = zlib.decompress(patch.records[i][-1])
                    mesh = np.frombuffer(raw, VERTEX).reshape(-1, 3)
                terrain.append(mesh["p"].astype(float))
        tiles = np.concatenate(terrain)
        low = tiles[:, :, ::2].min(axis=1) - 0.0001
        high = tiles[:, :, ::2].max(axis=1) + 0.0001

        def ground(pos):
            hit = (low <= pos).all(axis=1) & (high >= pos).all(axis=1)
            for tri in tiles[hit]:
                local = tri[:, ::2]
                u, v = np.linalg.solve((local[1:] - local[0]).T, pos - local[0])
                if min(u, v, 1 - u - v) > -0.00001:
                    return np.dot((1 - u - v, u, v), tri[:, 1])
            raise ValueError(f"No ground for tree near {pos}")

        tuned = set()
        for k, (u, v, n, top) in enumerate(self.canopy):
            if n < 15:
                raise ValueError("Unconfirmed canopy")
            pos = self.world(np.array([[u, v]]))[0]
            options = []
            for idx, (_, trees, _) in blocks.items():
                dist = np.linalg.norm(trees[:, [0, 2]] - pos, axis=1)
                j = int(dist.argmin())
                options.append((dist[j], idx, j))
            d, i, j = min(options)
            _, trees, new = blocks[i]
            if d < 3:
                if (i, j) in tuned:
                    raise ValueError("Ambiguous crown")
                tuned.add((i, j))
                tree = trees[j]
            else:
                tree = np.array(
                    [pos[0], 0, pos[1], 1, (k * 2.39) % 6.28, 1.03, 1.01, 0.92, 5 + k % 3],
                    dtype="<f4",
                )
                new.append(tree)
            base = ground(tree[[0, 2]])
            if k == 4:
                # The fifth crown sits on the stone stage.
                base = max(base, self.crest - 0.09)
            tree[1] = base - 0.19
            tree[3] = (top - tree[1]) / models[int(tree[8]) - 5]
            if not 0.25 < tree[3] < 2.7:
                raise ValueError("Implausible crown size")
        for idx, (size, trees, extra) in blocks.items():
            if extra or any(i == idx for i, _ in tuned):
                out = np.vstack([trees, *extra]) if extra else trees
                patch.replace(idx, len(trees), size, 3, 0, out)
