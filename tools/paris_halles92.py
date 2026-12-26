"""Étienne-Marcel, tramées de pierre des Halles et rampe Marguerite-de-Navarre.

Plan metres X east, Z south. See docs/v92/halles.md for observations and assumptions.
"""

import argparse
import re
from itertools import pairwise
from pathlib import Path

import numpy as np
import shapely as sh
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import FAR, IRON, LIME, MID, Mesh
from paris_hallespie import Ground, strip
from paris_maraisrues import (
    CHANNEL,
    CURB,
    GRANITE,
    ROAD,
    SLAB,
    WHITE,
    ZEBRA,
    Plan,
    frame,
)


def current():
    order = re.findall(
        r'"([a-z]+\.ikh)"',
        (ROOT.parents[1] / "src/metro.hpp")
        .read_text()
        .split("districtFiles{")[1]
        .split("};")[0],
    )
    return Overlay(ROOT, order[: order.index("follereau.ikh") + 1])


# End points at the dropped kerbs, OSM 1050648273, 1050674713, 1054401419, 1144037198.
CROSSINGS = [
    ((4037.93, -863.33), (4032.59, -854.40)),
    ((4037.03, -849.34), (4042.61, -846.61)),
    ((4054.61, -842.26), (4069.12, -835.13)),
    ((4068.90, -851.78), (4072.07, -837.75)),
]


class Surface(Plan):
    def seal(self, more=()):
        shapes = [g for g, *_ in self.regions]
        self.extent = sh.union_all(shapes)
        self.edges = sh.union_all([g.boundary for g in shapes] + list(more))
        for g in shapes:
            sh.prepare(g)


class Marcel(Surface):
    def __init__(self):
        main = sh.LineString([(4016, -866.72), (4056.28, -851.87), (4096, -837.1)])
        south = sh.LineString([(4056.28, -851.87), (4061.73, -836.67), (4071, -810.8)])
        north = sh.LineString(
            [(4056.28, -851.87), (4053.95, -860.14), (4047.1, -884.4)]
        )
        diagonal = sh.LineString(
            [(4043, -852.2), (4040.51, -847.64), (4039.2, -844.88), (4014, -825.65)]
        )
        self.axes = {"main": main, "south": south, "north": north, "diagonal": diagonal}
        self.regions = []
        # OSM kerb arcs, extended to the two already paved sides of Montmartre.
        # The incoming ends are outside the cut, so no kerb ever crosses a lane.
        road = sh.Polygon(
            [
                (4005, -875.6),
                (4037.93, -863.33),
                (4047.04, -859.93),
                (4057.8, -855.83),
                (4058.5, -855.53),
                (4068.9, -851.78),
                (4075.74, -849.18),
                (4105, -838.42),
                (4105, -827.27),
                (4076.45, -837.91),
                (4075.47, -838.15),
                (4074.61, -838.24),
                (4073.8, -838.21),
                (4072.53, -837.94),
                (4072.07, -837.75),
                (4071.55, -837.53),
                (4070.83, -837.06),
                (4070.18, -836.52),
                (4069.57, -835.82),
                (4069.12, -835.13),
                (4068.83, -834.51),
                (4068.5, -833.51),
                (4068.35, -831.83),
                (4068.46, -831.03),
                (4068.83, -829.75),
                (4076.6, -808),
                (4068.67, -808),
                (4059.96, -832.2),
                (4054.61, -842.26),
                (4053.94, -844.01),
                (4053.22, -845.22),
                (4052.63, -845.9),
                (4051.13, -847.04),
                (4050.45, -847.39),
                (4049.29, -847.81),
                (4048.16, -848.02),
                (4046.71, -848.09),
                (4045.79, -847.98),
                (4044.67, -847.68),
                (4043.72, -847.25),
                (4042.61, -846.61),
                (4040.41, -844.97),
                (4013, -824),
                (4009, -828.8),
                (4034.52, -845.42),
                (4035.79, -846.53),
                (4036.42, -847.31),
                (4036.97, -848.68),
                (4037.07, -849.77),
                (4036.99, -850.39),
                (4036.48, -851.82),
                (4035.63, -852.88),
                (4034.49, -853.68),
                (4032.59, -854.4),
                (4005, -864.7),
            ]
        )
        # Match the actual 6.30 m corridor within the southern street.
        self.domain = sh.union_all(
            [
                strip(main, 10.65),
                strip(south, 9.3),
                strip(north, 7.8),
                strip(diagonal, 6.45),
            ]
        )
        self.domain = self.domain.intersection(
            sh.Polygon(
                [
                    (4020, -878),
                    (4055, -877),
                    (4098, -859),
                    (4092, -822),
                    (4060, -818),
                    (4038, -837),
                    (4020, -825),
                ]
            )
        )

        def coat(key, shape, mat, scale=1.0, custom=None):
            q = shape.intersection(self.domain)
            if q.area > 0.001:
                self.coat(key, q, mat, scale, custom)

        coat("main", self.domain, SLAB, 1.26)
        coat("north", strip(north, 7.8).difference(road), SLAB, 1.26)
        coat("north", strip(north, 3.32).difference(road), CHANNEL)
        coat("north", strip(north, 3.05).difference(road), GRANITE, 1.23)
        coat("south", strip(south, 9.25).difference(road), SLAB, 1.23)
        coat("main", road.buffer(0.25, quad_segs=2), CURB)
        coat("main", road, CHANNEL)
        coat("main", road.buffer(-0.17, quad_segs=2), ROAD)
        for a, b in CROSSINGS:
            line = sh.LineString([a, b])
            p, axes = frame(line, line.length / 2)
            coat("main", strip(line, 1.51).intersection(road), ZEBRA, custom=(p, axes))
            for q in (a, b):
                tactile = sh.Polygon(
                    np.asarray(q)
                    + np.array(
                        [[-0.59, -1.23], [0.59, -1.23], [0.59, 1.23], [-0.59, 1.23]]
                    )
                    @ axes
                )
                coat("main", tactile.difference(road), (36, (185, 178, 160), 6), 2.0)
        for lo, hi in [(0, 18), (59, 80)]:
            for u in np.arange(lo, hi - 1.0, 4.5):
                p, axes = frame(main, u)
                coat(
                    "main", strip(sh.LineString([p, p + axes[0] * 1.92]), 0.065), WHITE
                )
        self.seal()


# Edge of the surface opening, low carriageway and public walk. Interpolated
# between IGN class 2 profiles. The separate RER escalators are farther east.
SECTIONS = np.array(
    [
        # z, west edge, east edge, traffic, east pavement
        (-387.6, 4125.36, 4136.53, 4.95, 9.20),
        (-384, 4126.38, 4136.54, 5.25, 9.16),
        (-379, 4127.91, 4136.55, 5.58, 9.09),
        (-375, 4129.12, 4136.60, 5.90, 9.00),
        (-370, 4130.69, 4137.36, 6.29, 8.90),
        (-365, 4132.22, 4138.65, 6.71, 8.78),
        (-360, 4133.77, 4140.29, 7.13, 8.70),
        (-355, 4135.42, 4142.08, 7.49, 8.59),
        (-350, 4137.13, 4144.21, 7.78, 8.53),
        (-345, 4138.77, 4146.32, 8.03, 8.49),
        (-341, 4140.19, 4148.11, 8.17, 8.40),
        (-337, 4141.56, 4149.83, 8.29, 8.34),
    ]
)


def section(z, k):
    return np.interp(z, SECTIONS[:, 0], SECTIONS[:, k])


class Halles(Surface):
    def __init__(self):
        self.regions = []
        self.axes = {"ramp": sh.LineString([(4129, -388), (4134, -369), (4146, -333)])}
        # Keep a generous paved through route south of the measured tree line.
        trees = sh.LineString(
            [
                (4175.63, -380.01),
                (4198.23, -375.75),
                (4220.13, -371.63),
                (4240.11, -368.09),
                (4273.22, -361.76),
            ]
        )
        self.axes["trees"] = trees
        self.axes["walk"] = walk = sh.LineString(
            [
                (4165.52, -378.51),
                (4174.8, -377.21),
                (4205.7, -371.5),
                (4220.2, -368.85),
                (4245.18, -364.25),
                (4279.43, -357.81),
            ]
        )
        self.coat("walk", strip(walk, 2.52), SLAB, 1.3)
        self.coat("walk", strip(walk, 1.84), CHANNEL)
        self.coat("walk", strip(walk, 1.67), GRANITE, 1.45)
        for x, z in ROOTS:
            self.coat("trees", sh.Point(x, z).buffer(0.91, quad_segs=5), CURB)
            self.coat(
                "trees", sh.Point(x, z).buffer(0.76, quad_segs=5), (36, (80, 69, 55), 5)
            )
        self.levels = SECTIONS[:, 0]

        def side(k, d):
            return np.column_stack((SECTIONS[:, k] + d, self.levels))

        def span(left, right):
            return sh.Polygon(np.vstack([left, right[::-1]]))

        self.regrade = sh.union_all(
            [
                span(side(1, -2.62), side(2, 3.8)),
                sh.Polygon(
                    [
                        (4122.74, -387.6),
                        (4136.53 + 3.8, -387.6),
                        (4140.33, -391.45),
                        (4122.74, -391.45),
                    ]
                ),
            ]
        )
        self.coat("ramp", self.regrade, SLAB, 1.26)
        self.coat("ramp", span(side(1, -0.38), side(2, 0.38)), CURB)
        self.coat("ramp", span(side(1, 0), side(2, 0)), CHANNEL)
        self.coat("ramp", span(side(1, 0.17), side(2, -0.17)), ROAD)
        for k, r in [(1, 1), (2, -1)]:
            self.coat("ramp", span(side(k, r * 0.36), side(k, r * 0.48)), WHITE)
        # Isolate all break lines. The 12 cm stone batter shares vertices
        # with the road and retains only a single surface for collision.
        guides = [
            sh.LineString(side(k, d))
            for k, d in [(1, -0.12), (2, 0.12), (1, -0.88), (2, 2.93)]
        ]
        for z in [*self.levels, -387.72, -388.02, -389.5, -339]:
            guides.append(
                sh.LineString([(4118, z), (4155, z)]).intersection(self.regrade)
            )
        guides.extend(
            [
                sh.LineString([(x, -387.6), (x, -391.2)])
                for x in (4125.24, 4125.36, 4136.53, 4136.65)
            ]
        )
        self.seal(guides)

    def profile(self, points, h):
        x, z = points.T
        w, e, road, high = (section(z, k) for k in range(1, 5))
        clip = lambda q: np.clip(q, 0.0, 1.0)
        width = np.minimum.reduce([x - w, e - x, z + 387.60])
        pavement = np.where(x < w, 8.66, high)
        wall = clip(-width / 0.12)
        top = road + 0.013 * (x - (e + w) / 2)
        proposed = top + (pavement - top) * wall
        weight = (
            clip((x - w + 2.60) / 1.92)
            * clip((e + 3.78 - x) / 1.12)
            * clip((z + 391.44) / 1.9)
            * clip((-337.02 - z) / 2.4)
        )
        return h + weight * (proposed - h)

    def label(self, points, m):
        super().label(points, m)
        x, z = points.mean(1).T
        w, e = (section(z, k) for k in (1, 2))
        d = np.minimum.reduce([x - w, e - x, z + 387.60])
        wall = (d > -0.121) & (d < 0) & (z < -337)
        m["id"][wall] = 21
        m["rgb"][wall] = (149, 143, 131)
        m["tag"][wall] = 0
        m["uv"][wall, :, 0] = np.where(
            (z[wall] < -387.6)[:, None],
            points[wall, :, 0] - 4130,
            points[wall, :, 1] + 370,
        )
        m["uv"][wall, :, 1] = m["p"][wall, :, 1]


def railings(g):
    for k, offset in [(1, -0.24), (2, 0.24)]:
        bends = []
        for a, b in pairwise(SECTIONS[:10]):
            for f in np.linspace(0, 1, 1 + int(np.ceil((b[0] - a[0]) / 1.65)))[:-1]:
                z, x, y, east = (a + f * (b - a))[[0, k, 3, 4]]
                bends.append((x + offset, z, east if k == 2 else 8.66))
        bends.append(
            (SECTIONS[9, k] + offset, -345, SECTIONS[9, 4] if k == 2 else 8.66)
        )
        if k == 2:
            bends[0] = (bends[0][0], -387.84, bends[0][2])
            bends = [
                (4125.12, -387.84, 8.66),
                *[(4125.12 + j * 1.45, -387.84, 9.20) for j in range(1, 8)],
                *bends,
            ]
        for x, z, y in bends:
            g.post((x, z), 0.054, y - 0.1, y + 1.03, IRON, FAR, n=8)
        for (x, z, h), (u, v, t) in pairwise(bends):
            for height, thick, detail in [
                (1.02, 0.079, FAR),
                (0.57, 0.043, MID),
                (0.19, 0.043, MID),
            ]:
                g.beam((x, z, h + height), (u, v, t + height), thick, IRON, detail)
    # The underpass is not navigable beyond the surveyed portal.
    for a, b in ((4125.92, 4130.53), (4131.18, 4136.07)):
        g.wall((a, -387.57), (b, -387.57), 4.78, 8.14, (0, (38, 40, 41)))
        for y in np.arange(5.18, 8.15, 0.28):
            g.beam((a, -387.52, y), (b, -387.52, y), 0.048, IRON, MID)


# The 95th percentile of returns within 1.90 m of each existing root,
# rounded, minus the difference between the planted base and the walkway.
ROOTS = {
    (4175.63, -380.01): 10.5,
    (4181.28, -378.73): 9.0,
    (4186.90, -377.86): 10.3,
    (4192.45, -376.80): 10.9,
    (4198.23, -375.75): 10.7,
    (4203.84, -374.68): 9.3,
    (4215.65, -372.43): 10.4,
    (4220.13, -371.63): 10.8,
    (4240.11, -368.09): 12.3,
    (4244.90, -367.10): 12.2,
    (4250.66, -366.02): 11.8,
    (4256.26, -364.91): 11.3,
    (4262.50, -363.79): 8.2,
    (4268.70, -362.60): 10.9,
    (4273.22, -361.76): 8.7,
}


def raise_crowns(patch, ground, g):
    from paris_berges92 import girths, lift_crown

    db = girths()
    left = ROOTS.copy()
    for i, layer, _, size, _, m in nearby(ROOT, (4170, -382, 4277, -355)):
        if layer != 3 or i not in (38729, 40935):
            continue
        rows = m.copy()
        for row in rows:
            x, z = map(float, row[[0, 2]])
            key = next((k for k in left if np.hypot(x - k[0], z - k[1]) < 0.05), None)
            if key:
                lift_crown(g, row, ground(x, z), left.pop(key), db)
        patch.replace(i, len(m), size, 3, 0, rows)
    if left:
        raise ValueError(left)


def porches(patch):
    """Two OSM covered links at Palais-Royal. Wall intercepts in the local
    (along, across) frame, including the oblique cut on the Beaujolais side."""
    from paris_halles_mesh import GLASS, GOLD, IVORY, WARM
    from paris_sentier90 import Leg, cut

    for block, f, front, rear, width, ceiling in [
        (
            14013,
            Leg("deux", (3623.66, -1007.21, 9.90), (3608.48, -999.75, 10.0)),
            (0.925, 0.961),
            (12.206, 0.989),
            1.29,
            13.64,
        ),
        (
            13984,
            Leg("beau", (3484.94, -1032.33, 8.85), (3492.16, -1029.56, 9.16)),
            (0.328, 0.023),
            (8.042, 0.045),
            1.18,
            12.35,
        ),
    ]:
        if block in patch.structures:
            mesh = patch.building(block)
        else:
            size, mesh = next(
                (s, m)
                for i, l, _, s, _, m in nearby(
                    ROOT, (3483, -1035, 3495, -1026), include_relief=False
                )
                if i == block
            )
        result = cut(
            mesh,
            f,
            front[0] - abs(front[1]) * width - 0.15,
            rear[0] + abs(rear[1]) * width + 0.15,
            width,
            ceiling,
        )
        if block in patch.structures:
            patch.rebuild_structure(block, result)
        else:
            patch.replace(block, len(mesh), size, 1, 0, result)
        g = Mesh(f.frame.world)

        def end(face, v):
            return (face[0] + v * face[1], v)

        def roof(face, v, ceiling=ceiling):
            return (*end(face, v), ceiling)

        g.quad(
            roof(front, -width),
            roof(rear, -width),
            roof(rear, width),
            roof(front, width),
            IVORY,
        )
        for side in (-1, 1):
            v = side * width
            a, b = end(front, v), end(rear, v)
            g.wall(a, b, f.low - 1, ceiling, LIME)
            # A recessed shop window rhythm inside each covered part.
            for u, t in pairwise(
                np.linspace(a[0] + 0.28, b[0] - 0.28, 5 if block == 14013 else 4)
            ):
                low = f.floor((u + t) / 2) + 0.32
                edge = v - side * 0.063
                g.box(u, v - side * 0.033, t, edge, low, low + 2.18, GLASS)
                for x in (u + 0.06, (u + t) / 2, t - 0.06):
                    g.beam((x, edge, low), (x, edge, low + 2.25), 0.074, IRON, MID)
                for y, mat in [(low, WARM), (low + 1.79, IRON), (low + 2.21, GOLD)]:
                    g.beam((u, edge, y), (t, edge, y), 0.078, mat, MID)
            for y in (ceiling - 0.17, ceiling - 0.08):
                g.beam((*a, y), (*b, y), 0.09, WARM)
        for u in np.linspace(front[0] + 1.72, rear[0] - 1.72, 3):
            g.beam(
                (u, -width, ceiling - 0.055), (u, width, ceiling - 0.055), 0.11, WARM
            )
            g.box(
                u - 0.29,
                -0.16,
                u + 0.29,
                0.16,
                ceiling - 0.19,
                ceiling - 0.107,
                IRON,
                bottom=True,
            )
            g.box(
                u - 0.25,
                -0.12,
                u + 0.25,
                0.12,
                ceiling - 0.212,
                ceiling - 0.18,
                (0, (249, 217, 155)),
                bottom=True,
            )
        patch.add(g)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    opt = cli.parse_args()
    patch = current()
    recut(ROOT, patch, Marcel(), np.asarray, np.asarray, "Marcel", (5, 36, 41))
    blocks = recut(
        ROOT,
        patch,
        Halles(),
        np.asarray,
        np.asarray,
        "Navarre",
        (0, 5, 20, 21, 32, 36, 41),
    )
    g = Mesh(np.asarray)
    railings(g)
    raise_crowns(patch, Ground(blocks), g)
    patch.add(g)
    porches(patch)
    print(sorted(patch.records))
    patch.save(opt.out)
