"""Joined terrain, courtyard paving, ornamental beds and the garden enclosure."""

import hashlib
from itertools import pairwise
from math import hypot

import numpy as np
import shapely as sh
from paris_halles import nearby, retile
from paris_halles_mesh import (
    CLOSE,
    FAR,
    IRON,
    LIME,
    MID,
    SHADE,
    STONE,
    WARM,
    Mesh,
    plane,
)
from paris_mandela import TerrainCut
from paris_maraissud_ground import connect, strip
from paris_plantes import LEAF, PETALS, SAND
from paris_sens_survey import FRAME
from paris_statues import bulb

TILES = {
    2231: "844ae3526ab4ba9249034764fc15b7744cea23302271b667ea92e8a6dc895cbc",
    2295: "c9840ddde2eff792ee2d4c8e05334240bc25ea9f4cf8a7b7c1cac4ff7849ce7d",
}
PAVERS = (36, (141, 134, 124))
BORDER = (36, (188, 178, 159))
SOIL = (36, (105, 86, 60))
BOX = (0, (98, 119, 51))
TIP = (0, (126, 147, 58))
BARK = (0, (107, 84, 67))
SLAT = (0, (49, 91, 67))


class Grounds(TerrainCut):
    def __init__(self, data):
        self.local, self.world = FRAME.local, FRAME.world
        self.rim = {}
        self.data = data
        self.top = {k: p[2] for k, p in data["peaks"].items()}
        self.level = {k: p[1] for k, p in data["ground"].items()}
        self.ways = data["osm"]["ways"]
        self.outline = self.ways["w55541122"]
        self.boundary = self.ways["w1076267490"]
        self.beds = [
            sh.Polygon(v)
            for k, v in self.ways.items()
            if k.startswith("w555411") and k not in ("w55541122", "w55541117")
        ]
        if len(self.beds) != 12:
            raise ValueError("Check garden beds")
        # The outer weld stays inside the enclosure and under the perimeter
        # walls. The adjacent park, streets and alignments are not resurfaced.
        area = sh.Polygon(
            [
                (-53.62, -4.53),
                (-35.92, -37.22),
                (1.54, -17.29),
                (11.74, -21.05),
                (23.10, 7.06),
                (22.91, 20.98),
                (6, 21.32),
                (-14.65, 17.92),
                (-22.8, 14.55),
            ]
        )
        self.cutout = sh.transform(area, self.world)
        self.inside = area.buffer(-1.06, join_style="mitre")
        self.green = (
            sh.Polygon(self.boundary)
            .buffer(1.37, join_style="mitre")
            .intersection(self.inside)
        )
        self.court = self.inside.difference(self.green)

    def height(self, u, v):
        h = self.level
        # The two turns of the pavement meet below the main residence,
        # out of sight of either the courtyard or the garden.
        if (u + 4.02) * 0.858 + (v + 17.09) * 0.513 < 3.7:
            radius = hypot(u + 28.1, v + 12.2)
            centre = max(0, 1 - radius / 11)
            south = max(0, min(1, (v - 7) / 5))
            return (
                h["gravel"]
                + (h["centre"] - h["gravel"]) * centre
                + (h["exit"] - h["gravel"]) * south
            )
        # Smooth valley at the entrance. North end rises toward the gallery.
        y = (h["gate"] - h["court"]) / 12.3 if v > 0 else (h["court"] - h["north"]) / 9
        return h["court"] + v * y

    def floor(self):
        g = Mesh(self.world)
        marks = sh.union_all(
            [strip((22.94, 12.85 + s), (16, 10.81 + s), 0.17) for s in (-1.05, 1.05)]
            + [strip((16, 10.81 + s), (3.1, 7 + s), 0.17) for s in (-1.05, 1.05)]
            + [
                strip((-5.38, 10.47), (16.71, 12.97), 0.20),
                strip((3.22, -11.63), (-7.74, 4.14), 0.20),
            ]
        )
        # Subdivide curved gravel grades using actual bed boundaries. Each
        # split and the transition rim must reuse identical edge vertices.
        beds = sh.union_all(self.beds)
        if not self.green.contains(beds):
            raise ValueError("Planting crosses the garden limit")
        for a, b in pairwise([-42, -28, -22, -17, -12.2, -7, -2, 3, 7, 12, 25]):
            area = self.green.intersection(sh.box(-60, a, 15, b))
            for x0, x1 in pairwise([-60, -39, -33, -28.1, -23, -17, 15]):
                part = area.intersection(sh.box(x0, a, x1, b))
                if not part.is_empty:
                    g.slab(part.intersection(beds), self.height, SOIL)
                    g.slab(part.difference(beds), self.height, SAND)
        for a, b in pairwise([-24, 0, 24]):
            area = self.court.intersection(sh.box(-30, a, 30, b))
            g.slab(area.intersection(marks), self.height, BORDER)
            g.slab(area.difference(marks), self.height, PAVERS)
        return connect(self, g)

    def retile(self, root, patch):
        tiles = []
        banks = {}
        for i, layer, _, size, bounds, mesh in nearby(root, self.cutout.bounds):
            if layer != 0:
                continue
            if (
                i not in TILES
                or i in patch.claimed
                or hashlib.sha256(mesh).hexdigest() != TILES[i]
            ):
                raise ValueError(f"Check original terrain {i}")
            intersects = sh.intersects(
                sh.polygons(mesh["p"][:, :, ::2].astype(float)), self.cutout
            )
            if np.any(mesh["id"][intersects] != 5):
                raise ValueError("Cut would meet a previous surface")
            if i == 2295:
                # This square reaches the Seine. Compare its original wet
                # triangles and exact shoreline in addition to dry coverage.
                banks[i] = mesh
            kept = self.cut(mesh)
            if kept is not None:
                print(
                    f"Tile {i}, {int(intersects.sum())} original ground faces clipped"
                )
                tiles.append((i, len(mesh), size, bounds, kept))
        if {i for i, *_ in tiles} != TILES.keys():
            raise ValueError("Incomplete Sens ground")
        retile(self.floor(), tiles, patch, riverbanks=banks)


def bench(g, h, x, z, material):
    # Radial normals snap to the four sides of the gravel square.
    axis = np.array([0.88, 0.475])
    axis /= np.linalg.norm(axis)
    normal = np.array([-axis[1], axis[0]])
    towards = np.array([-28.1 - x, -12.2 - z])
    if abs(towards @ axis) > abs(towards @ normal):
        normal, axis = axis, -normal
    normal *= np.sign(towards @ normal)

    def p(i, j, y):
        return (*(np.array([x, z]) + i * axis + j * normal), base + y)

    base = h.height(x, z)
    wood = material == "wood"
    for s in [-0.71, 0.71]:
        g.beam(
            p(s, 0, -0.18),
            p(s, 0, 0.385),
            0.102 if wood else 0.24,
            IRON if wood else STONE,
            FAR,
            0.39,
            True,
        )
        if wood:
            g.beam(p(s, -0.2, 0.30), p(s, -0.34, 0.9), 0.056, IRON, MID, 0.063, True)
            g.beam(p(s, -0.21, 0.354), p(s, 0.24, 0.354), 0.082, IRON, MID, 0.09, True)
    if wood:
        for i in range(-1, 2):
            g.beam(
                p(-1, i * 0.164, 0.43),
                p(1, i * 0.164, 0.43),
                0.151,
                SLAT,
                FAR,
                0.079,
                True,
            )
            g.beam(
                p(-1, -0.28 - i * 0.029, 0.734 + i * 0.122),
                p(1, -0.28 - i * 0.029, 0.734 + i * 0.122),
                0.065,
                SLAT,
                MID,
                0.106,
                True,
            )
    else:
        g.beam(p(-1.1, 0, 0.417), p(1.1, 0, 0.417), 0.51, LIME, FAR, 0.16, True)


def plots(g, h):
    rng = np.random.default_rng(128)
    for i, area in enumerate(h.beds):
        # Outer boxwood and the secondary ribbon of the same clipped hedge.
        # The little square beds have a single edge and a clipped standard.
        small = area.area < 6
        for offset in (0,) if small else (0, 0.94):
            shape = area.buffer(-offset, join_style="mitre")
            ring = shape.difference(shape.buffer(-0.26, join_style="mitre"))

            def high(u, v):
                return h.height(u, v) + 0.245

            g.slab(ring, high, TIP, MID)
            for loop in [ring.exterior, *ring.interiors]:
                for a, b in pairwise(loop.coords):
                    g.quad(
                        (*a, h.height(*a) - 0.10),
                        (*b, h.height(*b) - 0.10),
                        (*b, high(*b)),
                        (*a, high(*a)),
                        BOX,
                        MID,
                    )
        # A low continuous green groundcover gives the slender flower
        # clusters a base in high and low views alike.
        sample = area.buffer(-0.42, join_style="mitre")
        g.slab(sample, lambda u, v: h.height(u, v) + 0.073, (0, (79, 105, 47)), MID)
        first_x, first_z, last_x, last_z = sample.bounds
        spots = rng.uniform(
            [first_x, first_z], [last_x, last_z], (int(area.area * 4.5), 2)
        )
        for j, (x, z) in enumerate(spots[sh.contains_xy(sample, *spots.T)]):
            y = h.height(x, z)
            r = rng.uniform(0.107, 0.246)
            top = y + rng.uniform(0.276, 0.585)
            for s in (-1, 1):
                g.tri(
                    (x - r, z, y + 0.09),
                    (x + r, z, y + 0.10),
                    (x + s * r * 0.47, z + s * r, top - 0.10),
                    LEAF,
                    MID,
                )
                color = PETALS[(i + j // 4) % len(PETALS)] if j % 3 else PETALS[1]
                g.tri(
                    (x - r * 0.56, z, top - 0.08),
                    (x + r * 0.52, z, top - 0.065),
                    (x, z + s * 0.107, top),
                    color,
                    CLOSE,
                )
                g.tri(
                    (x, z - 0.089, top - 0.096),
                    (x, z + 0.091, top - 0.109),
                    (x + s * r * 0.69, z, top + 0.018),
                    color,
                    CLOSE,
                )
                g.tri(
                    (x, z, y + 0.09),
                    (x + s * 0.083, z - r, top - 0.163),
                    (x + s * 0.13, z + r, top - 0.145),
                    BOX,
                    CLOSE,
                )
            if j % 10 == 0:
                g.beam((x, z, y + 0.06), (x + 0.07, z, top + 0.34), 0.028, LEAF, CLOSE)
                g.tri(
                    (x - 0.045, z, top + 0.31),
                    (x + 0.175, z, top + 0.32),
                    (x + 0.039, z + 0.08, top + 0.44),
                    PETALS[3],
                    CLOSE,
                )
        if small:
            x, z = area.centroid.coords[0]
            y = h.height(x, z)
            g.post((x, z), 0.048, y + 0.02, y + 1.24, BARK, MID, 6)
            for q in range(7):
                a, b = rng.uniform(-0.29, 0.29, 2)
                g.beam((x, z, y + 0.73), (x + a, z + b, y + 1.27), 0.027, BARK, CLOSE)
                bulb(
                    g,
                    lambda u, v, y: (u, v, y),
                    (x + a, z + b, y + 1.31 + 0.092 * (q % 3)),
                    (0.228, 0.209, 0.266),
                    LEAF if q % 2 else BOX,
                    MID,
                    6,
                    3,
                )
    for x, z, kind in h.data["osm"]["benches"].values():
        bench(g, h, x, z, kind)


def fence(g, a, b, y0, y1, iron=True):
    f, length = plane(a, b)

    # Continuous retaining wall with a pitched coping. Match rising street
    # levels without flattening the west precinct or the small park above.
    def p(i, t, d=0):
        return f(i, y0 + (y1 - y0) * i / length + t, d)

    for side in (-0.14, 0.14):
        g.quad(
            f(0, 7.27, side),
            f(length, 7.27, side),
            p(length, 0, side),
            p(0, 0, side),
            SHADE,
        )
    g.beam(p(0, 0), p(length, 0), 0.38, WARM, FAR, 0.14, True)
    for x in (0, length):
        g.quad(
            f(x, 7.27, -0.14), f(x, 7.27, 0.14), p(x, 0, 0.14), p(x, 0, -0.14), STONE
        )
    if iron:
        for t in (0.23, 1.52):
            g.beam(p(0, t), p(length, t), 0.079, IRON, FAR, 0.079, True)
        for x in np.linspace(0.035, length - 0.035, max(2, int(length / 0.148))):
            g.beam(p(x, 0.06), p(x, 1.64), 0.034, IRON, CLOSE, 0.034)
        for x in np.linspace(0.07, length - 0.07, max(2, int(length / 2.1) + 1)):
            g.beam(p(x, 0.01), p(x, 1.72), 0.106, IRON, FAR, 0.106, True)


def stair(g, h):
    a, b = h.ways["w680895430"]
    f, length = plane(a, b)
    gravel = h.level["gravel"]
    rise = (h.level["stairs"] - gravel) / 7
    # The upper step sits above the surrounding legacy terrain. This
    # short sloping landing stays inside the garden and meets all seven
    # actual treads without regrading the neighbouring park.
    lip = h.level["stairs"] - 0.143
    for side in (-0.95, 0.95):
        g.quad(
            f(-0.36, 9.24, side),
            f(0, 9.24, side),
            f(0, lip, side),
            f(-0.36, lip - 0.053, side),
            WARM,
        )
    g.quad(
        f(-0.36, lip - 0.053, -0.95),
        f(-0.36, lip - 0.053, 0.95),
        f(0, lip, 0.95),
        f(0, lip, -0.95),
        LIME,
    )
    g.quad(
        f(-0.36, 9.24, -0.95),
        f(-0.36, 9.24, 0.95),
        f(-0.36, lip - 0.053, 0.95),
        f(-0.36, lip - 0.053, -0.95),
        STONE,
    )
    for i in range(7):
        left, right = i * length / 7, (i + 1) * length / 7
        top = gravel + (7 - i) * rise
        points = [
            f(x, 0, d)[:2]
            for x, d in [(left, -0.95), (right, -0.95), (right, 0.95), (left, 0.95)]
        ]
        g.solid(points, gravel - 0.12, top, WARM, FAR, LIME)
        g.quad(
            f(right + 0.012, top - 0.037, -0.92),
            f(right + 0.012, top - 0.037, 0.92),
            f(right + 0.012, top - 0.004, 0.92),
            f(right + 0.012, top - 0.004, -0.92),
            SHADE,
            MID,
        )
    for sign in (-1, 1):
        for i in (0, length * 0.5, length):
            y = h.level["stairs"] - i / length * 7 * rise
            g.beam(
                f(i, y - 0.22, 0.92 * sign),
                f(i, y + 1.04, 0.92 * sign),
                0.061,
                IRON,
                MID,
            )
        g.beam(
            f(-0.09, h.level["stairs"] + 1.08, 0.92 * sign),
            f(length + 0.3, gravel + 0.92, 0.92 * sign),
            0.072,
            IRON,
            FAR,
            0.07,
            True,
        )


def garden(g, h):
    plots(g, h)
    outer = h.boundary
    fence(g, outer[0], outer[3], 10.03, 9.93)
    f, _ = plane(outer[3], outer[4])
    a, b = f(32.0, 0)[:2], f(34.56, 0)[:2]
    fence(g, outer[3], a, 9.93, 8.92)
    fence(g, b, outer[6], 8.92, 8.97)
    for u in (31.90, 34.65):
        g.post(f(u, 0)[:2], 0.176, 8.1, 10.94, STONE, FAR, 8)
        g.post(f(u, 0)[:2], 0.222, 10.83, 11.02, LIME, MID, 8)
    for a, b in [(outer[0], outer[16]), (outer[15], outer[14])]:
        fence(g, a, b, 9.71, 9.71, False)
        f, length = plane(a, b)
        g.beam(
            f(0.18, 9.16, 0.5), f(length - 0.18, 9.16, 0.5), 0.85, LEAF, MID, 1.23, True
        )
    stair(g, h)
