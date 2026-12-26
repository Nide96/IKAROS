"""Street faces and open gates, square du Temple and square du Général Morin.

Local coordinates, reduced from © OpenStreetMap contributors (ODbL).
"""

from math import atan2
import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_champs_sol import planes
from paris_guichets_sol import recut
from paris_halles import ROOT
from paris_halles_mesh import Mesh, STONE, IRON, LIME, FAR, CLOSE
from paris_montorgueil_marche import _letters

PAVEMENTS = {
    946486128: [
        (4829.87, -946.57),
        (4828.73, -945.98),
        (4827.56, -945.51),
        (4825.53, -944.81),
        (4823.43, -944.39),
        (4821.59, -944.16),
        (4820.44, -944.15),
        (4819.37, -944.22),
        (4817.76, -944.47),
        (4814.83, -944.93),
        (4790.2, -953.21),
        (4783.18, -955.57),
        (4770.26, -959.91),
        (4737.46, -970.96),
        (4730.1, -973.43),
        (4712.45, -979.37),
        (4709.99, -980.76),
        (4708.5, -982.66),
        (4707.8, -984.47),
        (4707.67, -986.68),
        (4708.24, -988.58),
        (4710.77, -994.51),
        (4714.78, -1003.81),
        (4712.72, -1004.56),
        (4711.17, -1005.13),
        (4704.19, -988.42),
        (4702.33, -983.48),
        (4701.57, -982.2),
        (4702.45, -980.44),
        (4703.58, -979.01),
        (4705.59, -977.77),
        (4707.84, -976.81),
        (4824.79, -937.37),
        (4826.81, -936.7),
        (4828.68, -936.49),
        (4830.54, -936.67),
        (4832.08, -937.93),
        (4833.07, -939.34),
        (4834.93, -943.6),
        (4834.14, -944.05),
    ],
    946486131: [
        (4754.68, -1084.96),
        (4750.09, -1087.08),
        (4747.42, -1087.12),
        (4746.17, -1086.89),
        (4736.97, -1065.3),
        (4712.4, -1007.7),
        (4713.96, -1007.11),
        (4715.89, -1006.37),
        (4719.66, -1015.14),
        (4736.86, -1055.1),
        (4746.35, -1077.27),
        (4747.7, -1078.33),
        (4749.06, -1078.28),
        (4750.5, -1077.82),
        (4751.09, -1077.72),
        (4752.73, -1078.48),
        (4753.11, -1078.93),
        (4753.23, -1079.25),
        (4752.86, -1079.42),
        (4753.54, -1080.92),
        (4754.39, -1083.14),
        (4753.97, -1083.36),
    ],
    1097131617: [
        (5168.27, -870.41),
        (5168.71, -872.78),
        (5165.77, -875.12),
        (5164.15, -873.29),
        (5138.66, -836.59),
        (5135.51, -832.04),
        (5135.01, -831.1),
        (5134.84, -830.56),
        (5134.76, -829.89),
        (5137.69, -829.14),
        (5139.61, -828.65),
        (5153.54, -848.8),
        (5154.78, -850.6),
        (5155.77, -852.04),
    ],
    1175583772: [
        (5224.64, -737.52),
        (5225.25, -734.38),
        (5223.8, -732.73),
        (5137.54, -825.71),
        (5135.82, -827.56),
        (5135.11, -828.49),
        (5134.76, -829.89),
        (5137.69, -829.14),
        (5139.61, -828.65),
        (5175.93, -789.74),
        (5177.5, -788.04),
        (5178.46, -787.01),
        (5183.42, -781.7),
        (5211.17, -751.95),
        (5214.56, -748.32),
    ],
    1185416829: [
        (5168.27, -870.41),
        (5180.62, -860.71),
        (5216.2, -832.66),
        (5219.01, -830.44),
        (5267.01, -792.8),
        (5267.09, -792.05),
        (5267.32, -790.49),
        (5270.66, -791.43),
        (5272.88, -794.6),
        (5262.59, -802.82),
        (5261.31, -801.2),
        (5194.74, -853.39),
        (5191.58, -855.88),
        (5187.37, -859.2),
        (5181.7, -863.67),
        (5181.37, -866.85),
        (5174.39, -872.16),
        (5175.55, -873.85),
        (5173.63, -875.2),
        (5171.4, -876.61),
        (5170.11, -876.76),
        (5168.95, -876.56),
        (5167.35, -876.0),
        (5165.77, -875.12),
        (5168.71, -872.78),
    ],
    1352192018: [
        (5223.8, -732.73),
        (5227.69, -728.52),
        (5276.01, -792.27),
        (5272.88, -794.6),
        (5270.66, -791.43),
        (5267.32, -790.49),
        (5267.76, -787.83),
        (5248.54, -762.54),
        (5247.76, -761.5),
        (5246.67, -760.08),
        (5229.72, -737.74),
        (5228.7, -737.69),
        (5227.5, -737.64),
        (5225.44, -737.56),
        (5224.64, -737.52),
        (5225.25, -734.38),
    ],
}

SQUARE = (1097131617, 1175583772, 1185416829, 1352192018)
MUSEUM = (946486128, 946486131)
# Only open park and museum entrances. The CNAM service gate on rue
# Saint-Martin belongs to the existing priory overlay and remains closed.
GATES = (
    ((5154.78, -850.60), (-4.14, -3.47), 1.0),
    ((5177.50, -788.04), (-1.07, 1.00), 1.0),
    ((5227.50, -737.64), (-0.05, 2.59), 1.0),
    ((5247.76, -761.50), (1.51, 1.16), 1.0),
    ((5267.32, -790.49), (3.34, -0.94), 3.2),
    ((4826.65, -945.48), (2.18, 6.44), 6.43),
)


class Sidewalk:
    def __init__(self, ways):
        polys = [sh.Polygon(PAVEMENTS[i]) for i in ways]
        self.walk = sh.union_all(polys)
        self.stone = polys[-1]
        if ways == MUSEUM:
            # From the museum gate to the signalised crossing, then Saint-Martin.
            edges = [PAVEMENTS[946486128][24:39], PAVEMENTS[946486131][3:6]]
            drops = [
                (4701.57, -982.20),
                (4707.84, -976.81),
                (4824.79, -937.37),
                (4712.4, -1007.7),
            ]
        else:
            edges = [
                PAVEMENTS[1097131617][2:9],
                PAVEMENTS[1175583772][2:7],
                PAVEMENTS[1185416829][8:24],
                PAVEMENTS[1352192018][:4],
            ]
            drops = [
                (5165.77, -875.12),
                (5171.4, -876.61),
                (5223.8, -732.73),
                (5272.88, -794.6),
            ]
        self.rim = sh.MultiLineString(edges)
        self.drops = sh.MultiPoint(drops)
        self.extent = self.walk.buffer(0.85, quad_segs=3)
        self.edges = sh.union_all(
            [
                self.extent.boundary,
                *[p.boundary for p in polys],
                *[
                    self.rim.buffer(r, quad_segs=3, cap_style="flat").boundary
                    for r in (0.105, 0.156, 0.32, 0.71)
                ],
                *[
                    self.drops.buffer(r, quad_segs=4).boundary.intersection(self.extent)
                    for r in (1.66, 2.7)
                ],
            ]
        )

    def profile(self, coords, y):
        pts = sh.points(coords.astype(np.float32).astype(float))
        d = sh.distance(self.rim, pts)
        outer = sh.distance(self.walk, pts)
        factor = np.clip((0.156 - d) / 0.051, 0, 1)
        # Recess the shallow gutter on the street side, returning to the
        # existing level at each crosswalk and at the edge of the work.
        apron = np.clip((0.32 - outer) / 0.164, 0, 1)
        opening = np.clip((sh.distance(self.drops, pts) - 1.66) / 1.04, 0, 1)
        y -= (
            0.062
            * np.clip((0.55 - d) / 0.23, 0, 1)
            * opening
            * (1 - factor)
            * apron
            * np.clip((outer - 0.105) / 0.051, 0, 1)
        )
        return y

    def label(self, coords, m):
        c = coords.mean(1)
        pts = sh.points(c)
        d = sh.distance(self.rim, pts)
        inside = sh.contains(self.walk, pts)
        stone = sh.contains(self.stone, pts)
        # Preserve the existing Marais granite, foliage and crossing paint.
        sel = (m["id"][:, 0] == 5) & (inside | (d < 0.32))
        m["uv"][sel] = coords[sel] - np.array(self.walk.bounds[:2])
        m["id"][sel] = 36
        m["tag"][sel] = 0
        m["rgb"][sel] = (155, 150, 141)
        m["rgb"][stone & sel] = (189, 179, 161)
        m["rgb"][sel & (d < 0.156)] = (205, 196, 179)
        m["rgb"][sel & ~inside & (d > 0.156)] = (105, 106, 103)


def gateway(floor, center, normal, width):
    frame = Frame(*center, atan2(normal[1], normal[0]))
    museum = width > 5
    g = Mesh(frame.world)
    green = (32, (33, 75, 59)) if not museum else IRON
    cream = (0, (228, 225, 199))
    h = 2.65 if museum else 2.15
    half = width / 2 + 0.088
    for side in (-1, 1):
        a, b = side * half, side * (half + (5 if museum else 2.4))
        ya, yb = [floor(*frame.world((0, z))) for z in (a, b)]
        for t in (a, b):
            y = ya if t == a else yb
            g.post((0, t), 0.088, y - 0.09, y + h + 0.26, green, FAR)
            for k in (0.24, h + 0.17):
                g.post((0, t), 0.123, y + k - 0.044, y + k + 0.04, green, CLOSE)
        # Raking granite sill and two matching rails, not a floating gate.
        for r, t, mat in (
            (0.068, 0.15, STONE),
            (0.43, 0.045, green),
            (h - 0.25, 0.048, green),
        ):
            g.beam(
                (0, a, ya + r),
                (0, b, yb + r),
                0.31 if mat == STONE else 0.052,
                mat,
                FAR,
                depth=t,
            )
        for t in np.linspace(0, 1, 1 + round(abs(a - b) / 0.143))[1:-1]:
            v, y = a + t * (b - a), ya + t * (yb - ya)
            g.beam((0, v, y + 0.11), (0, v, y + h), 0.033, green, FAR, ends=True)
            g.beam(
                (0, v, y + h - 0.07),
                (0, v, y + h + 0.052),
                0.056,
                green,
                CLOSE,
                ends=True,
            )
        if side > 0:
            label = "MUSÉE DES ARTS ET MÉTIERS" if museum else "SQUARE DU TEMPLE"
            span = 1.79 if museum else 1.045
            v = a + 0.23 + span
            g.box(
                0.024,
                v - span,
                0.211,
                v + span,
                ya + 1.01,
                ya + 1.77,
                LIME if museum else green,
                bottom=True,
            )
            _letters(
                g,
                label,
                0.229,
                v,
                ya + 1.39,
                2 * span - 0.16,
                0.045,
                CLOSE,
                IRON if museum else cream,
            )
            for r in (1.10, 1.69):
                g.beam(
                    (0.236, v - span + 0.07, ya + r),
                    (0.236, v + span - 0.07, ya + r),
                    0.017,
                    IRON if museum else cream,
                    CLOSE,
                )
    return g


def pavements(patch):
    for ways, title, gates in [
        (SQUARE, "Square du Temple", GATES[:-1]),
        (MUSEUM, "Arts et Métiers", GATES[-1:]),
    ]:
        blocks = recut(
            ROOT,
            patch,
            Sidewalk(ways),
            np.asarray,
            np.asarray,
            title,
            materials=(5, 31, 36, 41),
        )
        p = np.concatenate(blocks)["p"].astype(float)
        triangles = sh.polygons(p[:, :, ::2])
        tree = sh.STRtree(triangles)
        abc = planes(p[:, :, ::2], p[:, :, 1])

        def floor(x, z):
            (i,) = tree.query(sh.Point(x, z), predicate="intersects")
            return abc[i] @ [x, z, 1]

        for gate in gates:
            patch.add(gateway(floor, *gate))
