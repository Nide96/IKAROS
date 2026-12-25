"""One continuous dry surface across the courts, logis and orangery."""

from itertools import pairwise

import numpy as np
import shapely as sh
from paris_halles import nearby, retile
from paris_halles_mesh import LAWN, PAVING, Mesh
from paris_maraissud_survey import CHURCH, COURT, GARDEN
from paris_plantes import SAND, Parterre

PAVES = (36, (151, 145, 133))
DARK = (36, (127, 123, 117))
STRIP = (36, (192, 184, 171))

# OSM w124067227, w124067228, w124067229, w124067231, in the orangery
# frame. Keep the four bevels facing the centre of the garden.
BEDS = [
    [
        (-4.1, 6.5),
        (-10.9, 6.2),
        (-12.6, 16.1),
        (-7.5, 16.9),
        (-6.7, 14.9),
        (-4.8, 14.6),
    ],
    [(7, 22.3), (6.8, 33.8), (-2.1, 32.8), (-1.5, 24), (-0.3, 23.1), (1.7, 21.5)],
    [(0.2, 6.4), (7.5, 6.3), (6.9, 17.5), (1.8, 17.5), (1.2, 15.5), (-0.7, 14.4)],
    [
        (-13.8, 20.2),
        (-8.3, 20.4),
        (-7.5, 22.3),
        (-5.5, 23.5),
        (-6.5, 32),
        (-15.6, 30.5),
    ],
]


def strip(a, b, w):
    return sh.LineString([a, b]).buffer(w * 0.5, cap_style="flat")


def connect(area, g):
    # Reuse every path endpoint in the transition skirt. Otherwise the
    # edge at a grade change is straight on only one side of the join.
    xy = np.array([corners for corners, *_ in g.batches[0]])[:, :, :2]
    g.batches[0] = [
        (np.round(pts, 7), *style)
        for (pts, *style), area in zip(g.batches[0], sh.area(sh.polygons(xy)))
        if area > 1e-8
    ]
    region = sh.union_all(sh.polygons(xy), grid_size=1.0e-7)
    if region.geom_type != "Polygon" or abs(region.area - area.inside.area) > 1.0e-4:
        raise ValueError("Discontinuous paving plan")
    area.inside = region
    area.transition(g, PAVES)
    return g


class Street(Parterre):
    def __init__(self, data):
        self.local, self.world = CHURCH.local, CHURCH.world
        self.rim = {}
        self.base = data["church"]["forecourt"][1]
        self.inside = sh.Polygon(
            [(-13.8, -10.9), (12.6, -11.8), (12.6, 5.38), (-13.8, 5.38)]
        )
        self.cutout = sh.transform(
            self.inside.buffer(0.94, join_style="mitre"), self.world
        )

    def height(self, u, v):
        return self.base - u * 0.002 + (v + 7) * 0.006

    def floor(self):
        g = Mesh(self.world)
        walk = self.inside
        for line in [
            *[
                strip((x, -11.9), (x, 2.8), 0.22)
                for x in (-11.6, -7.2, -2.8, 2.8, 7.2, 11.6)
            ],
            strip((-14, -4.2), (13, -5.1), 0.23),
            strip((-14, -9.6), (13, -10.5), 0.23),
        ]:
            g.slab(walk.intersection(line), self.height, STRIP)
            walk = walk.difference(line)
        g.slab(walk, self.height, DARK)
        return connect(self, g)


class Floors(Parterre):
    # The drop sits beneath the coping of the retaining wall and the
    # steps. Keep the gravel level under the garden bench (n11112968984).
    terrace_end = -53.70
    gravel_start = -53.84

    def __init__(self, data):
        self.data = data
        self.street = Street(data)
        self.local, self.world = COURT.local, COURT.world
        self.rim = {}
        # Tuck the transition into the backing walls. Retain the old floor
        # of the west gallery and the mouths of all connecting arcades.
        self.inside = sh.Polygon(
            [
                (-9.3, 1.3),
                (10.1, 1.3),
                (10.1, -40.3),
                (15.1, -40.3),
                (15.1, -54.4),
                *COURT.from_frame(
                    GARDEN,
                    [
                        (14.34, 39.35),
                        (15.6, 1.7),
                        (15.6, -1.7),
                        (-14.6, -1.7),
                        (-15.3, 2),
                        (-21.8, 33.64),
                    ],
                ),
                (-17.1, -54.2),
                (-17.2, -40.3),
                (-9.3, -40.3),
            ]
        )
        if not self.inside.is_valid:
            raise ValueError(sh.is_valid_reason(self.inside))
        self.cutout = sh.transform(
            self.inside.buffer(0.72, join_style="mitre"), self.world
        )
        self.beds = [sh.Polygon(COURT.from_frame(GARDEN, b)) for b in BEDS]
        self.paved = np.array([(z, y) for z, _, y in data["court"]["axis"]][::-1])
        self.gravel = np.array([(z, y) for z, _, y in data["garden"]["axis"]])

    def height(self, u, v):
        if v >= self.terrace_end:
            return float(np.interp(v, self.paved[:, 0], self.paved[:, 1]))
        x, z = GARDEN.from_frame(COURT, [u, v])
        h = float(np.interp(z, self.gravel[:, 0], self.gravel[:, 1]))
        if v > self.gravel_start:
            fraction = (v - self.gravel_start) / (self.terrace_end - self.gravel_start)
            return h + (self.paved[0, 1] - h) * fraction
        if x > 10.1 and z < 3.8:
            return float(
                np.interp(z, [1.95, 3.8], [self.data["garden"]["gallery"][1], h])
            )
        return h

    def garden_height(self, x, z):
        return self.height(*COURT.from_frame(GARDEN, [x, z]))

    def floor(self):
        g = Mesh(self.world)
        # Two pale wheel tracks across the stone court. The vestibule
        # rises between the levels of the uncovered court and terrace.
        for a, b in pairwise(
            [
                self.terrace_end,
                -52,
                -45,
                -42.43,
                -33.16,
                -28,
                -25,
                -20,
                -15,
                -10,
                -8.13,
                2,
            ]
        ):
            piece = self.inside.intersection(sh.box(-36, a, 24, b))
            mat = STRIP if b <= -42.43 else PAVING if b <= -33.16 else PAVES
            if -33.16 < b <= 2:
                for x in (-1.09, 1.09):
                    mark = sh.box(x - 0.126, a, x + 0.126, b)
                    g.slab(piece.intersection(mark), self.height, STRIP)
                    piece = piece.difference(mark)
            g.slab(piece, self.height, mat)
        for a, b in pairwise([-54.75, self.gravel_start, self.terrace_end]):
            g.slab(
                self.inside.intersection(sh.box(-36, a, 24, b)),
                self.height,
                PAVING if b == self.terrace_end else SAND,
            )
        walks = self.inside.intersection(sh.box(-36, -105, 24, -54.75))
        beds = sh.union_all(self.beds)
        for a, b in pairwise([-8, 1.95, 3.8, 4.5, 12, 19.5, 26, 34, 50]):
            part = walks.intersection(
                sh.Polygon(
                    COURT.from_frame(GARDEN, [(-35, a), (30, a), (30, b), (-35, b)])
                )
            )
            g.slab(part.intersection(beds), self.height, LAWN)
            g.slab(part.difference(beds), self.height, SAND if a >= 3.8 else PAVING)
        return connect(self, g)

    def retile(self, root, patch):
        self.plant(root, patch)
        tiles = []
        for area in (self, self.street):
            for i, layer, _, size, bounds, mesh in nearby(root, area.cutout.bounds):
                if layer != 0:
                    continue
                size, bounds, mesh = patch.terrain(i, size, bounds, mesh)
                kept = area.cut(mesh)
                if kept is not None:
                    tiles.append((i, len(mesh), size, bounds, kept))
        if len({t[0] for t in tiles}) != len(tiles):
            raise ValueError("Overlapping street and garden")
        retile(self.floor(), tiles, patch, self.street.floor())
