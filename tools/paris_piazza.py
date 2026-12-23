"""The west incline, the perimeter streets and Brancusi's two studio sheds."""

import itertools
import math

import numpy as np
import shapely as sh
from paris_beaubourg_frame import centre, merri
from paris_halles_mesh import CLOSE, FAR, MID
from paris_industrial import (
    CONCRETE,
    DARK,
    METAL,
    PAPER,
    PAVERS,
    RED,
    ROOF,
    STEEL,
    WHITE,
    WINDOW,
    cowl,
)
from paris_mandela import TerrainCut
from paris_pompidou import DOOR

SLABS = (41, (181, 176, 173), 1)
NORTH, SOUTH, BACK = -68.42, 57.4, -7.0


class Piazza(TerrainCut):
    def __init__(self, data):
        self.world, self.local = centre.world, centre.local
        self.rim = {}
        self.u = [*data["u"], -30, -23.2, BACK]
        self.v = [NORTH, *data["v"], SOUTH]
        self.y = [np.array([*row, DOOR, DOOR, DOOR]) for row in data["y"]]
        self.street = data["street"]
        self.basin = data["basin"][1]
        # Include the pedestrian link to Stravinsky in the same cut. A
        # shared perimeter eliminates cracks at the street intersection.
        link = centre.from_frame(
            merri, [(-12, -113), (31, -113), (31, -17), (-12, -17)]
        )
        self.inside = sh.box(-92, -91.5, 32, 87.6).union(sh.Polygon(link))
        self.cutout = sh.transform(
            self.inside.buffer(2.4, join_style="mitre"), self.world
        )

    def piazza(self, u, v):
        column = [np.interp(u, self.u, row) for row in self.y]
        return float(np.interp(v, self.v[1:-1], column))

    def upper(self, u, v):
        a, b, c, d = self.street
        left = np.interp(u, [-87, -40], [a, b])
        right = np.interp(u, [-80, -37], [d, c])
        return float(np.interp(v, [NORTH, SOUTH, 87.6], [left, right, self.basin]))

    def height(self, u, v):
        if NORTH < v < SOUTH and u < BACK:
            return self.piazza(u, v)
        return self.upper(u, v)

    def replant(self, mesh):
        p = self.local(mesh[:, [0, 2]])
        keep = sh.contains_xy(self.inside, *p.T)
        if not keep.any():
            return None
        trees = mesh.copy()
        for i in np.flatnonzero(keep):
            trees[i, 1] = self.height(*p[i]) - 0.08
        return trees

    def floors(self, g):
        # Give both sides of the transition ring identical vertices before
        # float32 conversion. The three vertical edges have retaining walls.
        self.inside = self.inside.union(sh.box(-92, NORTH, BACK, SOUTH))
        outline = []
        for (u, v), (x, z) in itertools.pairwise(self.inside.exterior.coords):
            outline.append((u, v))
            if abs(u + 92) < 1e-5 and abs(x + 92) < 1e-5:
                outline.extend(
                    [
                        (u, w)
                        for w in sorted(self.v, reverse=z < v)
                        if min(v, z) < w < max(v, z)
                    ]
                )
        self.inside = sh.Polygon(outline)
        self.transition(g, PAVERS)
        for a, b in itertools.pairwise(self.u):
            for v, w in itertools.pairwise(self.v):
                g.slab(sh.box(a, v, b, w), self.piazza, PAVERS)
        # Slabs at street level. Split on each change of slope to preserve
        # the water clearance even where the square changes orientation.
        upper = self.inside.difference(sh.box(-92, NORTH, BACK, SOUTH))
        for a, b in itertools.pairwise([-100, -87, -80, -40, -37, BACK, 40]):
            for v, w in itertools.pairwise([-100, NORTH, SOUTH, 87.6, 200]):
                g.slab(upper.intersection(sh.box(a, v, b, w)), self.upper, SLABS)

    def retaining_wall(self, g, v, sign):
        # From the place to the rue Saint-Merri and rue Rambuteau.
        # Cast stone plinth with a stainless rail and open stairs.
        for u, w in itertools.pairwise([-92, -87, -80, -40, -37, BACK]):
            a, b = self.upper(u, v), self.upper(w, v)
            g.quad((u, v, 5.25), (w, v, 5.25), (w, v, b), (u, v, a), CONCRETE)
            if u >= -80:
                g.beam((u, v, a + 0.085), (w, v, b + 0.085), 0.32, PAPER, FAR, 0.19)
        gap = (-59.2, -54.4) if sign > 0 else (-45.6, -40.8)
        for a, b in [(-79, gap[0]), (gap[1], -30.8)]:
            for d in (0.5, 0.98):
                g.beam(
                    (a, v, self.upper(a, v) + d),
                    (b, v, self.upper(b, v) + d),
                    0.059,
                    DARK,
                )
            for x in np.linspace(a, b, 1 + math.ceil((b - a) / 1.84)):
                y = self.upper(x, v)
                g.beam((x, v, y + 0.06), (x, v, y + 1.01), 0.059, STEEL)
        lo, hi = gap
        top = self.upper(lo, v)
        floor = self.piazza(hi, v)
        n = math.ceil((top - floor) / 0.163)
        steps = np.linspace(top, floor, n + 1)
        for i, y in enumerate(steps[:-1]):
            a = v - sign * 0.336 * i
            b = a - sign * 0.336
            g.box(lo, min(a, b), hi, max(a, b), floor - 0.12, y, CONCRETE, FAR, PAPER)
        for x in (lo + 0.07, hi - 0.07):
            g.beam(
                (x, v, top + 1.0), (x, v - sign * 0.336 * n, floor + 1.0), 0.064, DARK
            )
            for i, y in enumerate(steps[:-1:4]):
                w = v - sign * 0.336 * (4 * i + 0.12)
                g.beam((x, w, y - 0.05), (x, w, y + 0.986), 0.055, STEEL)

    def furniture(self, g):
        self.retaining_wall(g, NORTH, -1)
        self.retaining_wall(g, SOUTH, 1)
        g.wall((BACK, NORTH), (BACK, SOUTH), 5.24, 9.68, CONCRETE)
        # Three pairs of white ventilation mouths. The returns resolve
        # their top edges even under the avenue's double row of plane trees.
        for v in (-53.25, -14.85, 23.55):
            for w in (v - 1.68, v + 1.68):
                h = self.piazza(-84.1, w)
                cowl(g, -84.1, w, h, 1.52, 5.03, 0, FAR)
            for x in (-81.45, -86.66):
                for w in [v - 3.54, v + 3.54]:
                    y = self.piazza(x, w)
                    g.box(
                        x - 0.13,
                        w - 0.13,
                        x + 0.13,
                        w + 0.13,
                        y - 0.12,
                        y + 0.65,
                        CONCRETE,
                    )
        for v in [-63, -33, -23, -5, 4, 32, 42, 51]:
            u = -81.86
            y = self.piazza(u, v)
            g.box(
                u - 0.29, v - 1.64, u + 0.29, v + 1.64, y + 0.31, y + 0.47, PAPER, MID
            )
            for z in [v - 1.24, v + 1.24]:
                g.box(
                    u - 0.25, z - 0.15, u + 0.25, z + 0.15, y - 0.1, y + 0.31, DARK, MID
                )
        for v in [-63, -33, 31, 53]:
            for x in (-27.4, -31.9):
                y = self.piazza(x, v)
                g.post((x, v), 0.075, y - 0.1, y + 0.97, STEEL, CLOSE)
                g.post((x, v), 0.086, y + 0.87, y + 0.96, RED, CLOSE)
        for u in np.arange(-74, -37, 2.1):
            v = 63.7
            y = self.upper(u, v)
            g.post((u, v), 0.171, y - 0.07, y + 0.61, CONCRETE, MID)
            g.post((u, v), 0.175, y + 0.61, y + 0.66, METAL, CLOSE)


def studio(g, heights):
    top, ridge = heights
    # The low square atelier has two north-facing roof lights. The street
    # entrance and the sunken facade have different sill heights.
    g.box(-75.82, -91.08, -52.22, -68.5, 8.15, top, (0, (184, 178, 164)), FAR, ROOF)
    g.box(-75.86, -68.62, -52.18, -68.47, 6.12, top - 0.24, PAPER)
    for u in (-75.84, -52.27):
        g.box(u, -91.12, u + 0.095, -68.51, top, top + 0.23, METAL)
    for v in (-91.13, -68.6):
        g.box(-75.86, v, -52.17, v + 0.122, top, top + 0.23, METAL)
    for a in (-88.52, -79.27):
        lo, hi = -73.12, -59.18
        b = a + 6.21
        for x in (lo, hi):
            g.tri((x, a, top), (x, a, ridge), (x, b, top), PAPER)
        g.wall((lo, a), (hi, a), top, ridge, WINDOW)
        g.quad((lo, a, ridge), (lo, b, top), (hi, b, top), (hi, a, ridge), ROOF)
        for x in np.linspace(lo, hi, 13):
            g.beam((x, a, top), (x, a, ridge), 0.066, WHITE)
            g.beam((x, a, ridge), (x, b, top), 0.064, STEEL)
    g.box(-75.92, -90.1, -75.87, -75.4, 9.2, 11.88, WINDOW, FAR, STEEL)
    g.box(-77.42, -86.08, -75.68, -79.91, 11.24, 11.47, PAPER, FAR, METAL, True)
    for v in np.linspace(-90, -75.5, 11):
        g.beam((-75.946, v, 9.03), (-75.946, v, 11.98), 0.094, STEEL)
    for x in np.arange(-73.6, -53.0, 2.52):
        g.box(x, -68.47, x + 2.32, -68.425, 9.57, 11.78, WINDOW)
        g.box(x - 0.10, -68.41, x + 2.44, -68.36, 9.41, 9.57, WHITE, MID)
