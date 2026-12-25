"""Pedestrian spine of the Concorde octagon, with two level crossings.

Keep the existing fountains, obelisk and their bases. The continuous stone
carpet is clipped into disjoint pieces. Nothing is draped over the carriageway.
"""

from itertools import pairwise
from math import cos, sin, pi
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles_mesh import FAR, MID, CLOSE
from paris_plantes import Parterre

LENGTH = 63.8
WIDTH = 17.955
CURB = (36, (154, 145, 131), 6)
FIELD = (36, (179, 167, 150), 6)
STONE = (36, (204, 193, 175))
BELT = (36, (129, 123, 115), 6)
GUTTER = (36, (125, 118, 111), 6)
PINK = (36, (171, 147, 129), 6)
BLOCK = (21, (171, 160, 143))
EDGE = (21, (192, 183, 165))
IRON = (43, (64, 74, 73))


class Concorde(Parterre):
    # Tile 1633 reaches the river, although the plaza does not.
    keep_bank = True
    ground_ids = (5, 20)

    def __init__(self, site):
        self.frame = Frame(*site["frame"])
        self.local, self.world = self.frame.local, self.frame.world
        self.rim = {}
        self.levels = site["controls"]
        self.inside = sh.LineString([(0, -LENGTH), (0, LENGTH)]).buffer(WIDTH, quad_segs=24)
        self.cutout = sh.transform(self.inside.buffer(1.13, join_style="mitre"), self.world)

    def height(self, u, v):
        # Same datum as level_concorde and the bases in the original IKP2.
        return self.levels["street"][1]

    def floors(self, g):
        self.transition(g, GUTTER)

        def fill(poly, mat):
            g.slab(poly, self.height, mat)

        field = self.inside
        for distance, mat in ((0.67, CURB), (0.296, BELT), (0.85, FIELD), (0.236, BELT)):
            next_area = field.buffer(-distance, join_style="mitre")
            fill(field.difference(next_area), mat)
            field = next_area
        # The two light transverse walks and the darker strips at their edges.
        for sign in (-1, 1):
            for a, b, mat in [
                (14.47, 14.861, BELT),
                (14.861, 23.659, STONE),
                (23.659, 24.05, BELT),
            ]:
                l, r = sorted((sign * a, sign * b))
                cut = sh.box(-WIDTH, l, WIDTH, r)
                fill(field.intersection(cut), mat)
                field = field.difference(cut)
        # Match the surveyed fountain group. Concentric rings have shared
        # vertices. The square paving frame is aligned with the pedestal.
        for x, z in ((-0.35, -63.68), (0.26, 63.88), (0, 0)):
            prev, tone = None, FIELD
            layers = (
                ((9.851, BELT), (9.441, STONE), (8.123, PINK), (7.779, CURB))
                if z
                else ((7.068, BELT), (6.753, STONE), (5.754, PINK), (5.361, CURB))
            )
            for radius, material in layers:
                ring = (
                    sh.Point(x, z).buffer(radius, quad_segs=24)
                    if z
                    else sh.box(-radius, -radius, radius, radius)
                )
                if prev is None:
                    field = field.difference(ring)
                else:
                    fill(prev.difference(ring), tone)
                prev, tone = ring, material
            fill(prev, tone)
        fill(field, FIELD)


def concorde(g, h):
    b = h["street"]

    def section(a, c):
        # Individual granite kerbs stop at the flush crossings. The depth
        # of each block is below grade, and the gaps are completely paved.
        pts = [a(17.314), a(17.846), c(17.846), c(17.314)]
        g.solid(pts, b - 0.083, b + 0.103, BLOCK, FAR, cap=EDGE)

    for sign in (-1, 1):
        for k in range(48):
            if k in (22, 23, 24, 25):
                continue

            def arc(j):
                ang = pi * j / 48
                return lambda r: (sign * r * cos(ang), sign * (LENGTH + r * sin(ang)))

            section(arc(k + 0.004), arc(k + 0.996))
        for a, c in pairwise(
            (-LENGTH, -60.997, -24.05, -14.47, -3.622, 3.622, 14.47, 24.05, 60.997, LENGTH)
        ):
            if (a <= 0 < c) or abs(abs(a + c) * 0.5 - 19.26) < 0.01 or c - a < 3:
                continue
            count = round((c - a) / 1.242)
            for i in range(count):

                def straight(j):
                    return lambda r: (sign * r, a + (c - a) * j / count)

                section(straight(i + 0.005), straight(i + 0.995))
        # Slots in the drain covers on the road side of the limestone lip.
        for z in (-55.162, -33.954, -9.843, 9.843, 33.954, 55.162):
            x = sign * 18.168
            g.box(x - 0.181, z - 0.357, x + 0.181, z + 0.357, b - 0.078, b + 0.019, IRON, MID)
            for i in range(9):
                k = z - 0.304 + 0.076 * i
                g.box(
                    x - 0.139, k - 0.014, x + 0.139, k + 0.014, b + 0.012, b + 0.039, BLOCK, CLOSE
                )
