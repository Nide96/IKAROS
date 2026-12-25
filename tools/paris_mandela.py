"""Jardin Nelson-Mandela, parvis René-Cassin and shared ground of the Canopée.

The paths and lighting wells are traced in the local orthophoto frame. Clip
actual IKS3 triangles instead of putting a second, almost coplanar lawn over
the old road texture. Keep the 128 m sector edges bit-identical.
"""

import itertools
import math

import numpy as np
import shapely as sh
from paris_cassin import seating
from paris_halles_mesh import (
    BALUSTRADE,
    BRONZE,
    CLOSE,
    FAR,
    GLASS,
    IRON,
    LAWN,
    LIME,
    MID,
    PAVING,
    SHADE,
    STONE,
    WOOD,
    circle,
    pieces,
    sides,
)

PATIO = [
    (-2.0, -25.0),
    (22.0, -25.0),
    (30.0, -24.4),
    (38.0, -22.9),
    (46.0, -20.2),
    (53.0, -16.7),
    (59.0, -12.7),
    (59.0, 24.7),
    (53.0, 28.7),
    (46.0, 32.2),
    (38.0, 34.9),
    (30.0, 36.4),
    (22.0, 37.0),
    (-2.0, 37.0),
]
PATIO_FLOOR = 1.12
WELL_FLOORS = (1.38, 4.1)
# Retain the ramp under the west edge and the peripheral streets.
OUTLINE = [
    (-231.0, -68.0),
    (-196.0, -70.0),
    (-178.0, -82.0),
    (-102.0, -86.0),
    (-67.0, -86.0),
    (-59.0, -79.0),
    (111.0, -79.0),
    (121.0, -76.0),
    (129.0, -65.0),
    (130.0, -40.0),
    (126.0, -16.0),
    (117.0, 6.0),
    (126.0, 22.0),
    (130.0, 45.0),
    (129.0, 63.0),
    (122.0, 73.0),
    (111.0, 76.0),
    (-11.0, 75.0),
    (-13.0, 69.5),
    (-202.0, 70.0),
    (-205.0, 55.0),
    (-205.0, 30.0),
    (-230.0, 23.0),
]


def oval(x, z, a, b, angle):
    co, si = math.cos(angle), math.sin(angle)
    return [
        (x + co * a * dx - si * b * dz, z + si * a * dx + co * b * dz) for dx, dz in circle((0, 0), 1, 24)
    ]


def path(points, width):
    return sh.LineString(points).buffer(width * 0.5, quad_segs=3, join_style="bevel")


def edgekey(p):
    return round(p[0], 6), round(p[1], 6)


class TerrainCut:
    """Clip the original terrain and join it to a surveyed polygon."""

    ground_ids = (5,)

    def cut(self, mesh):
        p = mesh["p"].astype(float)
        low, high = p[:, :, ::2].min(axis=1), p[:, :, ::2].max(axis=1)
        x0, z0, x1, z1 = self.cutout.bounds
        possible = (low[:, 0] <= x1) & (low[:, 1] <= z1) & (high[:, 0] >= x0) & (high[:, 1] >= z0)
        if not possible.any():
            return None
        keep = np.ones(len(mesh), bool)
        new = []
        for i in np.flatnonzero(possible):
            xz = p[i, :, ::2]
            tri = sh.Polygon(xz)
            if self.cutout.covers(tri):
                keep[i] = False
                continue
            if not tri.is_valid or not tri.intersects(self.cutout):
                continue
            if mesh["id"][i, 0] not in self.ground_ids:
                raise ValueError(f"Cut meets an old opening at {self.local(xz)}")
            keep[i] = False
            # Interpolate in the original plane. Share each new boundary
            # coordinate across triangles and across sector files.
            fn = np.linalg.solve(np.column_stack((xz, np.ones(3))), p[i, :, 1])
            outside = tri.difference(self.cutout)
            for loop in pieces(outside):
                face = mesh[i].copy()
                for j, (x, z) in enumerate(loop):
                    y = fn[0] * x + fn[1] * z + fn[2]
                    if self.cutout.boundary.distance(sh.Point(x, z)) < 1.0e-6:
                        x, z, y = self.rim.setdefault(edgekey((x, z)), (x, z, y))
                    face["p"][j] = x, y, z
                a, b, c = face["p"].astype(float)
                normal = np.cross(b - a, c - a)
                if abs(normal[1]) < 1.0e-7:
                    continue
                if normal[1] < 0:
                    face = face[::-1].copy()
                    normal *= -1
                face["n"] = np.rint(normal * (127 / np.linalg.norm(normal)))
                new.append(face)
        if keep.all():
            return None
        return np.concatenate([mesh[keep], np.array(new, dtype=mesh.dtype).reshape(-1, 3)])

    def transition(self, g, material=PAVING):
        if len(self.rim) < len(self.cutout.exterior.coords) - 1:
            raise ValueError("Incomplete terrain perimeter")
        ring = sorted(self.rim.values(), key=lambda p: self.cutout.boundary.project(sh.Point(*p[:2])))
        coords = self.local(np.array(ring)[:, :2])
        original = {edgekey(p): q[2] for p, q in zip(coords, ring)}
        surround = sh.Polygon(coords)
        if not surround.is_valid or abs(surround.area - self.cutout.area) > 0.005:
            raise ValueError("Terrain does not meet the survey boundary")

        def elevation(u, v):
            key = edgekey((u, v))
            return original[key] if key in original else self.height(u, v)

        g.slab(surround.difference(self.inside), elevation, material)


class Garden(TerrainCut):
    def __init__(self, ground, world, local, crowns, forecourt):
        self.world, self.local = world, local
        self.forecourt = forecourt
        self.cutout = sh.Polygon(world(OUTLINE))
        self.inside = sh.Polygon(OUTLINE).buffer(-2.6, join_style="mitre")
        self.rim = {}
        self.wells = (oval(-79, -65, 10.1, 6.25, 0.75), oval(-65.5, 60, 6.6, 4.1, 1.7))
        self.controls = [v[2] for v in ground]
        self.square = ground[3][2]
        self.deck = ground[5][2]
        self.trees = []
        self.canopy = {(x, z): h * 0.01 for x, z, h in crowns["tips"]}
        self.models = crowns["models"]
        self.fitted = 0
        self.levels = [-232.0, -200.0, -100.0, 2.0, 62.0, 117.0, 132.0]

    def height(self, u, v):
        h = self.controls
        y = np.interp(u, self.levels, [h[0], h[0], h[1], h[5], h[6], h[7], h[7]])
        # Gentle ramp down to the forecourt of the church. The covered
        # patio is interpolated between ground returns at its entrances.
        return y - np.clip((-v - 54.0) / 21.0, 0.0, 1.0) * np.clip((-u - 50.0) / 40.0, 0.0, 1.0) * (
            y - self.square
        )

    def replant(self, mesh):
        p = self.local(mesh[:, [0, 2]])
        ix = sh.contains_xy(self.inside, *p.T)
        if not ix.any():
            return None
        trees = mesh.copy()
        # Preserve XZ exactly, the municipal inventory uses these keys.
        trees[ix, 1] = self.height(*p[ix].T) - 0.08
        for j in np.flatnonzero(ix):
            key = tuple(round(float(trees[j, k]) * 100) for k in (0, 2))
            if key in self.canopy:
                height = self.canopy[key] - trees[j, 1]
                if 2.7 <= height <= 18.0:
                    trees[j, 3] = height / self.models[int(trees[j, 8]) - 5]
                    self.fitted += 1
        self.trees.extend(p[ix])
        return trees

    def ground(self, g):
        dry = self.inside.difference(sh.Polygon(PATIO))
        for loop in self.wells:
            dry = dry.difference(sh.Polygon(loop))
        lawn = sh.Polygon(
            [
                (-226, -46),
                (-198, -43),
                (-158, -45),
                (-133, -43),
                (-105, -44),
                (-70.5, -42),
                (-72, -22),
                (-72, 1),
                (-98, -0.7),
                (-128, 0.6),
                (-174, -0.6),
                (-225, 0.5),
            ]
        )
        walks = [
            (5.0, [(-135, -49), (-136.5, -26), (-135, -11), (-136.5, -1), (-133, 10)]),
            (
                1.45,
                [
                    (-231, -24),
                    (-209, -21),
                    (-193, -22),
                    (-181, -20),
                    (-167, -22),
                    (-150, -20.2),
                    (-137, -21.8),
                    (-118, -19.8),
                    (-105, -21.6),
                    (-90, -20.7),
                    (-77, -19.7),
                    (-68, -22),
                ],
            ),
            (1.26, [(-184, 3), (-181, -12), (-186, -18), (-200, -27), (-197, -50)]),
            (1.12, [(-172, -49), (-174, -29), (-171, -22), (-174, -10), (-172, 2)]),
            (1.35, [(-153, -47), (-155, -33), (-151, -27), (-151, -18), (-147, -5), (-137, -4)]),
            (1.36, [(-118, -48), (-115, -35), (-117, -22), (-114, -14), (-113, 1)]),
            (1.1, [(-96, 3), (-94, -12), (-83, -11), (-79, -16), (-76, -21)]),
            (1.25, [(-210, -51), (-211, -39), (-221, -31), (-223, -17), (-211, 2)]),
        ]
        for width, line in walks:
            lawn = lawn.difference(path(line, width))
        plots = [(lawn, LAWN)]
        # Separate wooded margins, sand under the games and a broad
        # uninterrupted east-west walk. Keep narrow paths truly open.
        beds = [
            (-222, -62, -187, -46),
            (-181, -62, -142, -46),
            (-129, -61, -91, -46),
            (-62, -58, -13, -43),
            (-63, -78, -14, -62),
            (-61, -40, -36, -21),
            (-30, -40, -12, -9),
            (-217, 11, -142, 20),
            (-130, 12, -72, 22),
            (-199, 31, -141, 45),
            (-131, 33, -92, 48),
            (-60, 11, -12, 24),
            (-52, 33, -13, 61),
            (-60, -7, -47, 1),
            (-42, -9, -32, 0),
        ]
        for x0, z0, x1, z1 in beds:
            plot = sh.box(x0, z0, x1, z1).buffer(-2).buffer(2, quad_segs=3)
            plots.append((plot, (31, (82, 115, 59), 22)))
        plots.extend(
            [
                (sh.box(-202, 48, -140, 62), (36, (177, 152, 114))),
                (sh.box(-132, 22, -72, 50), (36, (124, 151, 145))),
                (sh.box(-35, -20, -14, -2), (36, (197, 149, 103))),
            ]
        )

        def tile(area, mat):
            if area.is_empty:
                return
            x0, z0, x1, z1 = area.bounds
            # Give the Delaunay triangulation terrain break lines along
            # each gradient change and keep the tangents of the pits.
            xs = [x0] + [x for x in (*self.levels, -90.0, -50.0) if x0 < x < x1] + [x1]
            zs = [z0] + [z for z in (-75.0, -54.0) if z0 < z < z1] + [z1]
            for a, b in zip(sorted(xs), sorted(xs)[1:]):
                for c, d in itertools.pairwise(zs):
                    g.slab(area.intersection(sh.box(a, c, b, d)), self.height, mat)

        for plot, mat in plots:
            if plot.is_empty:
                continue
            tile(plot.intersection(dry), mat)
            dry = dry.difference(plot)
        tile(dry, PAVING)

    def floors(self, g):
        print(f"  {len(self.rim)} boundary vertices, {self.fitted}/{len(self.trees)} crown heights")
        self.transition(g)
        self.ground(g)
        # All three lower floors are dry ground. They replace only the
        # openings, never a coplanar plate across the plaza or the bridges.
        g.slab(sh.Polygon(PATIO), PATIO_FLOOR, (36, (192, 180, 161)))
        for loop, base in zip(self.wells, WELL_FLOORS):
            g.slab(sh.Polygon(loop), base, (36, (148, 143, 133)))

    def borders(self, g):
        # Understorey along the wooded margins only. Retain the open
        # sightlines of the two lawns and the five-metre transverse alley.
        rng = np.random.default_rng(20230303)
        leaves = [(68, 109, 57), (106, 129, 55), (73, 100, 58), (87, 116, 58)]
        for u, v, length in [
            (-216.0, 13.0, 28.0),
            (-183.0, 13.0, 38.0),
            (-128.0, 13.6, 51.0),
            (-216.0, -48.6, 26.0),
            (-178.0, -48.4, 33.0),
            (-129.0, -48.6, 33.0),
            (-61.0, 12.6, 26.0),
            (-30.0, 12.6, 15.0),
            (-58.0, -26.6, 19.0),
            (-59.0, -44.7, 42.0),
            (-59.0, -64.0, 37.0),
            (-48.0, 44.0, 29.0),
            (-175.0, -58.3, 21.0),
            (-128.0, -57.7, 20.0),
        ]:
            for dx in np.arange(0.0, length, 1.4):
                if rng.random() < 0.12:
                    continue
                x, z = u + dx, v + rng.uniform(-0.42, 0.42)
                y = self.height(x, z)
                radius, height = rng.uniform(0.72, 1.35), rng.uniform(0.45, 0.97)
                tone = leaves[rng.integers(len(leaves))]
                edge = circle((x, z), radius, 6, rng.random())
                ring = [
                    (x + (a - x) * 0.76, z + (b - z) * 0.73, y + height * rng.uniform(0.52, 0.87))
                    for a, b in edge
                ]
                for (a, b), (c, d) in zip(sides(edge), sides(ring)):
                    g.quad((*b, y - 0.16), (*a, y - 0.16), c, d, (6, tone), CLOSE)
                    g.tri(d, c, (x, z, y + height), (6, tone), CLOSE)
                # Occasional flowering spikes, mostly foliage at a distance.
                if rng.random() < 0.31:
                    hue = (0, [(202, 180, 122), (175, 146, 177), (230, 219, 188)][rng.integers(3)])
                    for a, b, h in ring[::2]:
                        g.tri((a - 0.08, b, h), (a + 0.07, b, h), (a - 0.03, b + 0.05, h + 0.24), hue, CLOSE)
                        g.tri((a, b - 0.08, h), (a, b + 0.09, h), (a - 0.03, b + 0.05, h + 0.24), hue, CLOSE)

    def access(self, g, loop, base, index):
        center = np.mean(loop, axis=0)
        wall = (21, (163, 147, 128))
        for i, (a, b) in enumerate(sides(loop)):
            ya, yb = self.height(*a), self.height(*b)
            g.quad((*a, base), (*b, base), (*b, yb), (*a, ya), wall)
            if i not in (0, 23):
                g.beam((*a, ya + 0.08), (*b, yb + 0.08), 0.26, LIME, MID, 0.23)
                g.quad((*a, ya + 0.15), (*b, yb + 0.15), (*b, yb + 1.02), (*a, ya + 1.02), BALUSTRADE, MID)
                g.beam((*a, ya + 1.06), (*b, yb + 1.06), 0.075, IRON, CLOSE)
                g.beam((*a, ya + 0.06), (*a, ya + 1.04), 0.066, BRONZE, CLOSE)
            if i in (0, 1, 2, 21, 22, 23):
                continue
            c, d = center + (a - center) * 0.9, center + (b - center) * 0.9
            h = base + min(3.2, ya - base - 0.4)
            g.wall(c, d, base, h, (19, (68, 87, 94)), MID)
            g.beam((*c, h), (*d, h), 0.58, SHADE, MID, 0.18)
            g.beam((*c, h - 0.14), (*d, h - 0.14), 0.09, (14, (240, 212, 154)), CLOSE)
        # Pair of sloping flights with an open, accessible landing.
        a = np.array(loop[0])
        b = center + (center - a) * 0.49
        direction = a - b
        normal = np.array([-direction[1], direction[0]]) / np.linalg.norm(direction)
        crest = self.height(*a)

        def pt(t, width, offset=0):
            return (*(b + t * direction + normal * width), base + (crest - base) * t + offset)

        for k in (-1, 1):
            g.quad(pt(0, 0), pt(1, 0), pt(1, k * 1.38), pt(0, k * 1.38), IRON)
            for i in range(1, 27):
                g.beam(
                    pt(i / 27, 0.08 * k, 0.02), pt(i / 27, 1.26 * k, 0.02), 0.048, (0, (155, 151, 135)), CLOSE
                )
        for w in (-1.36, 0.0, 1.36):
            g.quad(pt(0, w), pt(1, w), pt(1, w, 0.81), pt(0, w, 0.81), BALUSTRADE, MID)
            g.beam(pt(0, w, 0.84), pt(1, w, 0.84), 0.13, IRON, MID)
        if not index:
            g.beam((*loop[12], base + 0.47), (*loop[12], self.height(*loop[12]) + 0.6), 0.4, STONE, MID)

    def bench(self, g, x, z, angle):
        ux, uz = math.cos(angle), math.sin(angle)

        def p(l, w, h):
            u, v = x + l * ux - w * uz, z + l * uz + w * ux
            return u, v, self.height(u, v) + h

        for l in (-1.15, 1.15):
            g.beam(p(l, 0, -0.05), p(l, 0, 0.4), 0.16, IRON, CLOSE, 0.45)
            g.beam(p(l, 0.19, 0.37), p(l, 0.28, 0.83), 0.062, IRON, CLOSE)
        for i in range(3):
            w = (i - 1) * 0.172
            g.beam(p(-1.48, w, 0.43), p(1.48, w, 0.43), 0.155, WOOD, CLOSE, 0.096, True)
        g.beam(p(-1.45, 0.26, 0.71), p(1.45, 0.26, 0.71), 0.082, WOOD, CLOSE, 0.233, True)

    def furniture(self, g):
        self.borders(g)
        for i, loop in enumerate(self.wells):
            self.access(g, loop, WELL_FLOORS[i], i)
        # Diagonal roof lights in the western meadow. Low diamond frames,
        # not occupied houses. Visible at walking and at drone height.
        for x, z, radius in [
            (-214.2, -33.4, 5.57),
            (-204.8, -24.7, 5.84),
            (-195.5, -15.2, 5.78),
            (-187.2, -6.7, 5.89),
        ]:
            loop = circle((x, z), radius, 4)
            h = self.height(x, z)
            g.solid(loop, h - 0.08, h + 0.16, (21, (164, 156, 142)), cap=(19, (78, 111, 121)))
            for a, b in sides(loop):
                g.beam((*a, h + 0.17), (*b, h + 0.17), 0.155, LIME, MID, 0.14)
                for k in range(1, 5):
                    s = k / 5
                    c, d = 2 * x - b[0], 2 * z - b[1]
                    m = (a[0] * (1 - s) + b[0] * s, a[1] * (1 - s) + b[1] * s, h + 0.19)
                    n = (c * (1 - s) + (2 * x - a[0]) * s, d * (1 - s) + (2 * z - a[1]) * s, h + 0.19)
                    if a[1] >= z and b[1] >= z:
                        g.beam(m, n, 0.064, IRON, CLOSE, 0.04)
        for loop, height in [
            ([(-82.6, 45), (-72, 45), (-73, 41), (-82, 37)], 3.33),
            ([(-59, 34), (-49, 35), (-48, 26), (-49, 22), (-54, 23)], 5.0),
        ]:
            y = self.height(*loop[0])
            g.solid(loop, y - 0.18, y + height, GLASS, FAR, (0, (118, 124, 114)))
            for a, b in sides(loop):
                g.beam((*a, y + height), (*b, y + height), 0.44, STONE, MID, 0.31)
                g.beam((*a, y - 0.01), (*a, y + height), 0.26, WOOD, MID)
                for k in range(1, 5):
                    pt = np.array(a) + (np.array(b) - a) * (k / 5)
                    g.beam((*pt, y), (*pt, y + height), 0.09, BRONZE, CLOSE)
        # Circular seating and grille at the pedestrian crossing.
        for x, z, radius in [(-133, 11.0, 4.3), (-95, -58.0, 3.5)]:
            y = self.height(x, z)
            g.post((x, z), radius, y - 0.11, y + 0.22, STONE, FAR, 24)
            g.post((x, z), radius - 0.44, y + 0.2, y + 0.28, (0, (88, 98, 102)), MID, 24)
            loop = circle((x, z), radius - 0.14, 24)
            for a, b in sides(loop):
                g.beam((*a, y + 0.27), (*b, y + 0.27), 0.38, LIME, MID, 0.15)
                g.beam((x, z, y + 0.31), (*a, y + 0.32), 0.09, BRONZE, CLOSE, 0.047)
        seating(g, self.forecourt)
        for u in (-217, -207, -181, -165, -152, -125, -115, -101, -86, -77, -54, -32, -19):
            self.bench(g, u, 10.02, 0.014)
        for u in (-192, -169, -148, -115, -106, -90, -74):
            self.bench(g, u, -45.4, math.pi)
        for u in (-151, -142, -107, -83):
            self.bench(g, u, 58.0, 0.0)
        # Sand courts, play tables and two play areas with low balance
        # poles, suspended climbing ropes and slides.
        for v in (49.0, 54.7, 60.5):
            g.beam((-201.0, v, 9.16), (-141.0, v, 9.25), 0.17, WOOD, MID, 0.16)
        for x in (-183.0, -169.0, -150.0, -121.0, -111.0, -99.0):
            y = self.height(x, 65)
            g.box(x - 0.76, 64.5, x + 0.76, 65.5, y + 0.69, y + 0.79, LIME, CLOSE, bottom=True)
            g.post((x, 65), 0.17, y - 0.09, y + 0.72, SHADE, CLOSE, 6)
            for u in (-1.1, 1.1):
                g.post((x + u, 65), 0.26, y - 0.07, y + 0.46, STONE, CLOSE, 8)
        for x, z, size in [(-93.0, 31.0, 1.0), (-112.0, 25.0, 0.72), (-21.0, -8.0, 0.65)]:
            y = self.height(x, z)
            for dx, dz in circle((x, z), size * 2.35, 7):
                g.beam((dx, dz, y - 0.1), (x, z, y + 4.43 * size), 0.089, BRONZE, CLOSE)
            g.post((x, z), 0.14, y - 0.09, y + 4.57 * size, (0, (155, 106, 60)), MID, 6)
            for h in (1.0, 2.3, 3.5):
                ring = circle((x, z), size * 2.35 * (1.0 - h / 4.43), 7)
                for a, b in sides(ring):
                    g.beam((*a, y + h * size), (*b, y + h * size), 0.064, (0, (178, 83, 55)), CLOSE)
            for k in range(8):
                pt = (x + 3.1 * size + 0.55 * k, z + 0.51 * math.sin(1.13 * k))
                g.post(pt, 0.19, y - 0.12, y + 0.3 + 0.16 * (k % 3), WOOD, CLOSE, 6)
            g.beam(
                (x - 2.2, z, y + 2.7 * size),
                (x - 5.8, z, y + 0.2),
                0.83,
                (0, (149, 178, 187)),
                MID,
                0.12,
                True,
            )
            g.post((x - 2.2, z), 0.16, y - 0.09, y + 2.76 * size, IRON, MID, 6)
