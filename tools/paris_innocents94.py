"""Châtelet crossings and the approach to the Innocents. See docs/v94/innocents.md."""

import argparse
import re
from itertools import pairwise
from pathlib import Path

import numpy as np
import shapely as sh
from paris_boulevards_detail import place
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles92 import ROOTS, Surface
from paris_halles_mesh import CLOSE, IRON, MID, TRIM, Mesh
from paris_hallespie import Ground, strip
from paris_maraisrues import CHANNEL, CURB, ROAD, SLAB, TRACK, WHITE, ZEBRA, frame

# Endpoints at dropped kerbs on avenue Victoria and place du Châtelet.
# OSM 1194324105, 1094640013, 1094640014 and 1094640015.
CROSSINGS = [
    ((4187.65, -77.27), (4193.58, -91.71)),
    ((4209.38, -67.83), (4215.47, -82.58)),
    ((4229.38, -60.12), (4235.83, -74.55)),
    ((4232.09, -55.94), (4249.31, -48.66)),
]
# West theatre access now only 4.4 m across. Clip the older full-width
# OSM crossings 1194324103 and 1192662328 to that strip between the benches.
WEST = [
    ((4189.07, -71.68), (4204.0, -65.55), (4196.70, -68.53)),
    ((4171.58, -30.8), (4190.81, -26.47), (4181.79, -28.40)),
]


class Square(Surface):
    def __init__(self):
        self.axes = {}
        self.regions = []
        # The corners interpolate the low kerbs and the OSM sidewalk.
        # The cycleway (1188170510) meets Victoria on the eastern side.
        north = sh.LineString(
            [
                (4182.19, -79.48),
                (4187.65, -77.27),
                (4209.38, -67.83),
                (4229.38, -60.12),
                (4231.1, -59.13),
                (4231.94, -57.86),
                (4232.09, -55.94),
                (4224.08, -35.53),
            ]
        )
        far = sh.LineString(
            [
                (4188.10, -93.97),
                (4193.58, -91.71),
                (4198.23, -89.77),
                (4215.47, -82.58),
                (4235.83, -74.55),
                (4241.75, -72.03),
                (4245.92, -69.89),
                (4250.51, -67.29),
            ]
        )
        east = sh.LineString([(4254.13, -60.88), (4249.31, -48.66), (4242.32, -28.14)])
        self.axes["Victoria"] = north
        # Keep the northern junction open where hallespie.ikh ends on the
        # service access. Carry Victoria through the obsolete end of the apron.
        road = sh.Polygon(
            [
                *north.coords,
                (4223, -30),
                (4242, -21),
                *list(east.coords)[::-1],
                (4261, -67),
                *list(far.coords)[::-1],
                (4181, -95),
                (4177, -81),
            ]
        )
        if not road.is_valid:
            raise ValueError("Check Châtelet kerbs")
        axis = sh.LineString([(4202.13, -82.01), (4196.7, -68.53)])
        mouth = strip(axis, 2.24)
        self.coat("Victoria", road.intersection(strip(axis, 9.24)), ROAD)
        self.coat("Victoria", mouth, ROAD)
        for line in (north, far, east):
            lip = strip(line, 0.22) - mouth
            self.coat(
                "Victoria", strip(line, 2.52).difference(road) - mouth, SLAB, 1.34
            )
            self.coat("Victoria", strip(line, 0.45).intersection(road) - mouth, CHANNEL)
            self.coat("Victoria", lip, CURB)
        bike = sh.LineString([(4240.08, -65.31), (4235.85, -54.44), (4228.02, -34.10)])
        self.coat("Victoria", strip(bike, 1.57), WHITE)
        self.coat("Victoria", strip(bike, 1.5), TRACK)
        for t in np.arange(2.0, bike.length - 1, 4.0):
            p, axes = frame(bike, t)
            self.coat(
                "Victoria", strip(sh.LineString([p, p + axes[0] * 1.4]), 0.052), WHITE
            )
        for a, b in CROSSINGS:
            self.walk(a, b)
        for a, b, c in WEST:
            axis = np.subtract(b, a)
            axis /= np.linalg.norm(axis)
            self.walk(c - axis * 2.15, c + axis * 2.15)
        self.seal()

    def walk(self, a, b):
        line = sh.LineString([a, b])
        p, axes = frame(line, line.length / 2)
        self.coat("Victoria", strip(line, 1.54), ZEBRA, custom=(p, axes))
        for q, sign in ((a, -1), (b, 1)):
            start = q + sign * 0.25 * axes[0]
            stop = q + sign * 0.79 * axes[0]
            self.coat(
                "Victoria",
                strip(sh.LineString([start, stop]), 1.35),
                (36, (201, 194, 167), 6),
                2.3,
                custom=(p, axes),
            )


# Place Joachim-du-Bellay, four OSM stone seats, clockwise starting west.
# Leave space for the two existing seat models and the eastern café arrivals.
SEATS = [
    ((4256.89, -400.09), (4250.04, -380.60), ((0.12, 0.91),)),
    ((4261.76, -402.38), (4281.49, -395.23), ((0.06, 0.92),)),
    (
        (4276.25, -372.73),
        (4283.01, -391.20),
        ((0.06, 0.165), (0.26, 0.39), (0.61, 0.77)),
    ),
    ((4271.26, -370.47), (4251.51, -377.55), ((0.05, 0.41), (0.59, 0.95))),
]
STONE = (21, (179, 168, 151))
CAP = (21, (210, 201, 185))
SOIL = (0, (87, 74, 55))


def seats(patch, ground):
    # The planting is on the outside of each bench, facing the trees.
    g = Mesh(np.asarray)
    for a, b, runs in SEATS:
        axis = np.subtract(b, a)
        length = np.linalg.norm(axis)
        along = axis / length
        out = along[::-1] * [1, -1]
        if out @ np.subtract(a, (4266.51, -386.809)) < 0:
            out = -out
        for lo, hi in runs:
            p = np.asarray(a) + lo * axis
            run = (hi - lo) * length
            bench = Mesh(np.asarray)
            h = ground(*(p + 0.5 * run * along))
            bench.box(0.035, -0.215, run - 0.035, 0.708, h - 0.26, h + 0.32, STONE)
            bench.box(0.018, 0.285, run - 0.018, 0.715, h + 0.314, h + 0.36, SOIL)
            for x0, x1 in pairwise(np.linspace(0, run, round(run / 1.53) + 1)):
                bench.box(
                    x0 + 0.008,
                    -0.273,
                    x1 - 0.008,
                    0.275,
                    h + 0.301,
                    h + 0.45,
                    STONE,
                    cap=CAP,
                    bottom=True,
                )
            bench.box(
                0.012, 0.684, run - 0.012, 0.764, h + 0.315, h + 0.41, STONE, cap=CAP
            )
            for k, x in enumerate(np.linspace(0.26, run - 0.26, round(run / 0.39))):
                for i in range(7):
                    angle = 2.4 * (i + k * 0.77)
                    y = h + 0.6 + 0.15 * np.cos(angle * 2.0)
                    t = np.array([np.cos(angle), np.sin(angle)]) * 0.29
                    n = t[::-1] * [-0.31, 0.31]
                    leaf = (0, [(74, 106, 56), (69, 94, 49), (123, 146, 69)][i % 3])
                    bench.quad(
                        (x, 0.49, h + 0.35),
                        (x + n[0] + t[0] * 0.45, 0.49 + n[1] + t[1] * 0.45, h + 0.49),
                        (x + t[0], 0.49 + t[1], y),
                        (x - n[0] + t[0] * 0.45, 0.49 - n[1] + t[1] * 0.45, h + 0.49),
                        leaf,
                        CLOSE,
                    )
            # Keep a direct basis so stone caps always face up.
            if along[0] * out[1] < along[1] * out[0]:
                p = p + run * along
                basis = np.asarray([-along, out])
            else:
                basis = np.asarray([along, out])

            def transform(points, origin=p, axes=basis):
                points[:, :, :2] = origin + points[:, :, :2] @ axes

            place(g, bench, transform)
    patch.add(g)


def guards(patch, ground):
    g = Mesh(np.asarray)
    # Radial cast iron grilles follow the existing circular planting pits.
    for c in ROOTS:

        def point(r, t, center=c):
            x, z = center + r * np.array([np.cos(t), np.sin(t)])
            return x, z, ground(x, z) + 0.041

        for t, u in pairwise(np.linspace(0.19, 2 * np.pi + 0.19, 17)):
            for r in (0.379, 0.72):
                g.beam(point(r, t), point(r, u), 0.065, IRON, TRIM, 0.044)
            g.beam(point(0.399, t), point(0.706, t), 0.047, IRON, TRIM, 0.039)
    patch.add(g)
    # Four two-sided stands, OSM node 13672458271. Keep the main walk free.
    a = np.array([0.983, 0.184])
    c = np.array([4178.59, -379.49])
    rack = Mesh(lambda p: c + p @ np.array([a, a[::-1] * [-1, 1]]))
    for u in (-1.36, -0.45, 0.45, 1.36):
        y = ground(*(c + u * a))
        for v in (-0.348, 0.348):
            rack.post((u, v), 0.066, y - 0.115, y + 0.052, IRON, MID)
        rack.strips(
            [
                (u, -0.348, y - 0.06),
                (u, -0.348, y + 0.68),
                (u, -0.24, y + 0.79),
                (u, 0.24, y + 0.79),
                (u, 0.348, y + 0.68),
                (u, 0.348, y - 0.06),
            ],
            0.046,
            IRON,
            MID,
        )
        rack.beam((u, -0.348, y + 0.43), (u, 0.348, y + 0.43), 0.034, IRON, CLOSE)
    patch.add(rack)


def build(dest):
    names = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, names[: names.index("vincentbis.ikh") + 1])
    if patch.base != 54088:
        raise ValueError("Check preceding Paris overlays")
    floors = []
    for i, layer, _, size, box, mesh in nearby(
        ROOT, (4174, -409, 4290, -358), include_relief=False
    ):
        if not layer:
            floors.append(patch.terrain(i, size, box, mesh)[-1])
    ground = Ground(floors)
    for i, layer, _, size, box, mesh in nearby(
        ROOT, (4180, -92, 4254, -25), include_relief=False
    ):
        if i == 2032:
            old = patch.terrain(i, size, box, mesh)[-1]
    cuts = recut(ROOT, patch, Square(), np.asarray, np.asarray, "Châtelet", (5, 36))

    def bank(m):
        return m[(m["p"][:, :, 1].min(1) <= 0.01) | (m["p"][:, :, 2].max(1) > -8)]

    if not len(bank(old)) or bank(old).tobytes() != bank(cuts[0]).tobytes():
        raise ValueError("Shoreline or riverbed changed")
    seats(patch, ground)
    guards(patch, ground)
    patch.save(dest)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    build(cli.parse_args().out)
