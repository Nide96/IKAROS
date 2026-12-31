"""Public furniture on the sloping Place Louis-Armand forecourt."""

from math import cos, sin, tau

import numpy as np
import shapely as sh
from paris_douze_lyon.carving import IRON, MID, NEAR
from paris_halles import ROOT, nearby
from paris_halles_mesh import FAR, Mesh, pieces
from paris_statues import bulb, frame

SEAT = (0, (161, 106, 65))
HONEY = (0, (190, 133, 77))
WOOD = (0, (132, 85, 44))
STONE = (36, (183, 174, 158))
PAPER = (0, (224, 219, 206))
SHRUB = (0, (71, 96, 52))
RAIL = (0, (85, 88, 85))
PAVE = (36, (164, 159, 146), 5)
GRIT = (36, (124, 122, 114), 5)


class Slope:
    """Follow every edge of the source terrain triangles, including page boundaries."""

    def __init__(self, patch, origin, rotation):
        data = []
        for i, k, _, s, b, q in nearby(ROOT, (6021, 1292, 6124, 1394)):
            if k != 0:
                continue
            _, _, q = patch.terrain(i, s, b, q)
            data.append(q["p"])
        p = np.vstack(data).astype(float)
        uv = (p[:, :, ::2] - origin) @ rotation.T
        a = np.concatenate((uv, np.ones((*uv.shape[:2], 1))), axis=2)
        self.coeffs = (np.linalg.inv(a) @ p[:, :, 1, None])[:, :, 0]
        self.faces = sh.polygons(uv)
        self.index = sh.STRtree(self.faces)

    def at(self, x, z):
        indices = self.index.query(sh.Point(x, z), predicate="intersects")
        if not len(indices):
            raise ValueError(f"No ground for furniture at {x},{z}")
        return self.coeffs[indices[0]] @ [x, z, 1.0]

    def pave(self, g, shape, mat=PAVE, lift=0.038, reach=MID):
        for i in sorted(self.index.query(shape, predicate="intersects")):
            cut = self.faces[i].intersection(shape)
            if cut.area < 0.0005:
                continue
            for tri in pieces(cut):
                if sh.Polygon(tri).area < 0.00018:
                    continue
                if sh.is_ccw(sh.LinearRing(tri)):
                    tri.reverse()
                heights = np.c_[tri, np.ones(3)] @ self.coeffs[i] + lift
                g.tri(*[(*p, h) for p, h in zip(tri, heights)], mat, reach, uv=tri)


def seat(g, ground, x, v, side):
    h = ground.at(x, v) + 0.032
    p = frame(0 if side > 0 else tau * 0.5, (x, v, h))
    for k in (-1, 1):
        u = k * 0.918
        g.beam(p(u, -0.19, -0.138), p(u, -0.216, 0.83), 0.071, IRON, MID)
        g.beam(p(u, 0.193, -0.127), p(u, 0.193, 0.385), 0.092, IRON, MID)
        g.beam(p(u, -0.24, 0.381), p(u, 0.245, 0.381), 0.088, IRON, MID)
        g.beam(p(u, -0.205, 0.639), p(u, 0.214, 0.639), 0.057, IRON, NEAR)
        g.beam(p(u, 0.2, 0.44), p(u, 0.214, 0.636), 0.049, IRON, NEAR)
    for i in range(5):
        d = (i - 2) * 0.108
        g.beam(
            p(-1.112, d, 0.443),
            p(1.112, d, 0.443),
            0.095,
            SEAT if i != 2 else WOOD,
            MID,
            0.052,
            True,
        )
    for i in range(3):
        y = 0.619 + 0.099 * i
        g.beam(p(-1.12, -0.171, y), p(1.12, -0.171, y), 0.053, SEAT, MID, 0.081, True)


def planter(g, ground, x, v, number):
    h = ground.at(x, v)
    xmin, xmax = x - 0.855, x + 0.855
    g.box(xmin, v - 0.39, xmax, v + 0.39, h - 0.089, h + 0.537, STONE, MID)
    g.box(
        xmin - 0.033, v - 0.424, xmax + 0.033, v + 0.424, h + 0.475, h + 0.57, RAIL, MID
    )
    g.box(
        xmin + 0.044, v - 0.331, xmax - 0.044, v + 0.331, h + 0.56, h + 0.59, WOOD, MID
    )
    for j in range(5):
        a, b = x - 0.597 + j * 0.302, v + 0.124 * sin(1.71 * j + number)
        size = 0.242 + 0.055 * cos(number + j * 0.86)
        bulb(
            g,
            frame(),
            (a, b, h + 0.626),
            (0.251, 0.257, size),
            SHRUB if j % 2 else (0, (91, 117, 51)),
            MID,
            n=6,
            m=3,
        )
        for k in (0, 1):
            t = number + j * 2.36 + k * 2.59
            bulb(
                g,
                frame(),
                (a + 0.135 * cos(t), b + 0.141 * sin(t), h + 0.693 + size * 0.51),
                (0.065, 0.057, 0.063),
                (0, (191, 97, 77) if number % 2 else (220, 196, 131)),
                NEAR,
                n=5,
                m=2,
            )


def canopy(g, ground, x, v):
    # Slatted timber canopy over a cooled bench, inspired by the 2018 installation.
    h = ground.at(x, v)
    for s in (-1, 1):
        t = x + 2.347 * s
        g.post((t, v), 0.114, h - 0.19, h + 3.379, PAPER, FAR, n=10)
        g.box(
            t - 1.687, v - 0.883, t + 1.687, v + 0.883, h - 0.158, h + 0.39, PAPER, FAR
        )
        g.box(
            t - 1.723, v - 0.936, t + 1.723, v + 0.936, h + 0.382, h + 0.491, SEAT, FAR
        )
        for side in (-1, 1):
            u = t + side * 1.704
            for k in (-1, 1):
                g.beam(
                    (t, v, h + 1.913), (u, v + 1.559 * k, h + 3.256), 0.074, PAPER, FAR
                )
                g.beam(
                    (t, v, h + 2.316),
                    (t + 0.552 * side, v + 1.559 * k, h + 3.256),
                    0.047,
                    PAPER,
                    MID,
                )
            g.beam(
                (u, v - 1.571, h + 3.252), (u, v + 1.571, h + 3.252), 0.095, PAPER, MID
            )
        for k in range(10):
            d = v + (k - 4.5) * 0.177
            g.beam(
                (t - 1.658, d, h + 0.498),
                (t + 1.658, d, h + 0.498),
                0.015,
                WOOD,
                NEAR,
                0.017,
            )
    for d in (-1.634, 0, 1.634):
        g.beam(
            (x - 4.617, v + d, h + 3.318),
            (x + 4.617, v + d, h + 3.318),
            0.122,
            HONEY,
            FAR,
            0.157,
            True,
        )
    for k in range(38):
        t = x + (k - 18.5) * 0.245
        g.beam(
            (t, v - 1.981, h + 3.419),
            (t, v + 1.981, h + 3.419),
            0.173,
            SEAT if k % 4 == 0 else HONEY,
            MID,
            0.091,
            True,
        )
    for s in (-1, 1):
        d = v + 1.942 * s
        g.beam(
            (x - 4.63, d, h + 3.408),
            (x + 4.63, d, h + 3.408),
            0.074,
            WOOD,
            FAR,
            0.151,
            True,
        )
    for j in (-1, 1):
        planter(g, ground, x + 5.23 * j, v, j + 3)


def square(patch, world, origin, rotation):
    ground = Slope(patch, origin, rotation)
    g = Mesh(world)
    # Paving of the planted strip on the Rue de Chalon side and its diagonal access.
    left = sh.Polygon(
        [
            (-82.55, 18.83),
            (-60.68, 18.83),
            (-60.68, 42.514),
            (-49.52, 54.1),
            (-56.58, 57.64),
            (-80.41, 35.04),
        ]
    )
    ground.pave(g, left)
    ground.pave(g, left.difference(left.buffer(-0.323)), GRIT, 0.058)
    for apron in (
        sh.box(-60.18, 26.257, -46.61, 33.584),
        sh.Polygon(
            [(-32.108, 23.356), (-17.071, 23.356), (-18.733, 34.822), (-32.108, 34.822)]
        ),
    ):
        ground.pave(g, apron)
        ground.pave(g, apron.difference(apron.buffer(-0.196)), GRIT, 0.057)
    for x in (-75.432, -69.86, -64.62):
        ground.pave(g, sh.box(x - 0.088, 19.174, x + 0.088, 39.154), GRIT, 0.057)
    # Clear paths from all three portals. Pedestrians walk at v=19.5.
    groups = [
        (-78.06, 20.36, 5.18, 4),
        (-73.46, 21.86, 5.11, 4),
        (-66.19, 21.88, 5.04, 3),
    ]
    locations = [
        (x, v + j * step) for x, v, step, count in groups for j in range(count)
    ]
    locations.extend(
        [(-63.13, 47.87), (-58.83, 51.45), (-29.2, 29.83), (-19.869, 29.54)]
    )
    trees = []
    for i, (x, v) in enumerate(locations):
        y = ground.at(x, v)
        X, Z = world(np.array([x, v]))
        size = 0.462 + 0.027 * (i % 4)
        g.box(x - 0.67, v - 0.67, x + 0.67, v + 0.67, y - 0.095, y + 0.167, STONE, MID)
        g.box(
            x - 0.552, v - 0.552, x + 0.552, v + 0.552, y + 0.161, y + 0.188, WOOD, MID
        )
        for j in (-1, 1):
            a = x + 0.617 * j
            g.beam((a, v - 0.56, y + 0.185), (a, v + 0.56, y + 0.185), 0.05, IRON, NEAR)
        trees.append([X, y + 0.053, Z, size, i * 2.399, 0.978, 0.96, 0.93, 5 + (i % 3)])
    for i, (x, v) in enumerate(
        [
            (-75.48, 28.943),
            (-65.21, 34.121),
            (-63.18, 40.324),
            (-57.558, 46.122),
            (-27.143, 33.15),
            (-23.06, 33.15),
        ]
    ):
        seat(g, ground, x, v, 1 if i % 2 else -1)
    for j, (x, v) in enumerate(
        [
            (-75.592, 25.223),
            (-65.611, 37.76),
            (-60.141, 43.53),
            (-54.18, 50.928),
            (-57.815, 22.17),
            (-18.38, 27.02),
            (-13.123, 23.91),
            (-26.58, 24.78),
            (-30.863, 24.78),
        ]
    ):
        planter(g, ground, x, v, j)
    canopy(g, ground, -53.68, 29.965)
    return g, np.asarray(trees, "<f4")
