"""Marais street finishes, shop windows and outdoor cafés after maraissud.ikh.

See docs/v80/maraisrues.md. Re-cut the active terrain once, then seat the
street furniture on its final packed triangles. No height decals.
"""
import argparse
import json
import re
from pathlib import Path

import numpy as np
import shapely as sh
from paris_champs_sol import STRIPES
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay
from paris_hallespie import Ground, strip
from shapely.ops import substring

# Material 36 uses metric joints. Tag 6 is staggered, 5 is unjointed.
SLAB = (36, (148, 143, 136), 0)
CURB = (36, (181, 176, 164), 0)
ROAD = (36, (74, 72, 71), 5)
GRANITE = (36, (134, 125, 117), 6)
CHANNEL = (36, (97, 91, 87), 6)
TRACK = (36, (88, 85, 82), 5)
PAINT = (36, (187, 150, 68), 5)
WHITE = (36, (201, 199, 186), 5)
ZEBRA = (5, (194, 188, 176), STRIPES)


def frame(line, s):
    p = np.array(line.interpolate(s).coords[0])
    u = np.subtract(line.interpolate(s + .5).coords[0], line.interpolate(max(s - .5, 0.)).coords[0])
    u /= np.linalg.norm(u)
    return p, np.array([u, u[::-1] * (-1, 1)])


def band(line, left, right):
    """Asymmetric strip. Positive offsets lie to the right in game X/Z."""
    return strip(line.offset_curve((left + right) * .5, join_style="mitre"), (right - left) * .5)


class Plan:
    def __init__(self):
        records = json.loads(Path(__file__).with_suffix(".json").read_text())
        self.axes = {name: sh.LineString(row["axis"]) for name, row in records.items()}
        self.samples, self.regions = [], []
        self.sections = {}
        for name, row in records.items():
            if row["sections"]:
                self.sections[name] = np.array(row["sections"], float)
                for s, h, count, *_ in row["sections"]:
                    if count >= 8:
                        self.samples.append((*self.axes[name].interpolate(s).coords[0], h))

        # Lateral extent from IGN class 6 on each side, by block. A small
        # margin covers the usual roof overhang. Reject folds at junctions.
        def sidewalk(key, start, end, lower, upper):
            line = self.axes[key]
            rows = self.sections[key]
            bounds = []
            for lo, hi in zip(start, end):
                part = rows[(rows[:, 0] >= lo) & (rows[:, 0] <= hi)]
                a, b = np.clip(np.nanmedian(part[:, 3:5], axis=0) + .58, lower, upper)
                bounds.append(band(substring(line, lo, hi), -a, b))
            return sh.union_all(bounds)

        francs = self.axes["Francs"]
        temple = self.axes["Temple"]
        pavee = self.axes["Pavee"]
        roses = self.axes["Rosiers"]
        bretagne = self.axes["Bretagne"]
        debelleyme = self.axes["Debelleyme"]
        feet = {
            "Francs": sidewalk("Francs", [5, 133, 225, 477], [134, 226, 479, 728], 4., 7.7),
            "Temple": sidewalk("Temple", [13, 360, 553, 632], [361, 554, 633, 862], 3.8, 7.3),
            "Pavee": sidewalk("Pavee", [3, 76, 146], [77, 147, 226], 3.8, 6.1),
            "Bretagne": sidewalk("Bretagne", [11, 150, 295], [151, 296, 460], 8.5, 10.3),
        }
        # The widened square at the east bend of the rue Pavée and the
        # meeting with rue Malher are on a single granite apron.
        square = sh.Polygon([(5240.4, 45.1), (5251.1, 48.5), (5252.8, 56.9),
                             (5245.8, 66.7), (5235.3, 70.0), (5228.9, 60.7)])
        feet["Pavee"] |= square
        for key, shape in feet.items():
            self.coat(key, shape, SLAB, 1.65 if key != "Pavee" else 1.29)

        # The lane side of the kerbs is left open at the adjoining streets.
        # Each entry gives the station, longitudinal skew, side and half-width.
        mouths = {
            "Francs": [(267, -.14, 1, 1.8), (390, .08, -1, 2.), (479, .01, -1, 1.95),
                       (567, -.02, 1, 2.2), (567, .02, -1, 2.2), (684, .04, -1, 3.3), (684, .01, 1, 3.3)],
            "Temple": [(90, -.95, -1, 2.), (90, .86, 1, 2.), (133, .01, -1, 1.9),
                       (258, .13, 1, 1.95), (360, -.39, -1, 2.1), (360, .37, 1, 2.1),
                       (462, -.19, -1, 1.8), (596, .11, -1, 1.7), (614, .01, 1, 1.7),
                       (713, -.27, 1, 1.7), (830, -.28, -1, 1.95), (830, .17, 1, 1.95)],
            "Pavee": [(76.4, -.48, -1, 1.65), (210, .09, -1, 1.85), (210, -.11, 1, 1.85)],
            "Bretagne": [(148, .25, 1, 2.8), (197, -.04, -1, 1.9), (211, -.06, 1, 1.9),
                         (240, .05, -1, 1.9), (291, .12, -1, 2.15), (291, .01, 1, 2.15),
                         (363, .01, -1, 2.), (363, -.02, 1, 2.), (398, .45, -1, 1.9), (398, -.27, 1, 1.9)],
        }
        lanes = {
            "Francs": strip(substring(francs, 4., 730.), 1.95),
            "Temple": strip(substring(temple, 12., 362.), 2.22) | strip(substring(temple, 359., 863.), 1.84),
            "Pavee": strip(substring(pavee, 76.4, 227.), 1.71),
            "Bretagne": (band(substring(bretagne, 10., 151.), -2.96, 2.82)
                         | band(substring(bretagne, 147., 462.), -2.85, 1.9)),
        }
        for key, entries in mouths.items():
            for s, skew, side, half in entries:
                p, axes = frame(self.axes[key], s)
                reach = sh.LineString([p, p + 16 * (skew * axes[0] + side * axes[1])])
                lanes[key] |= strip(reach, half) & feet[key]
        # Parallel parking and short delivery bays on the market side.
        for start, end, width in [(15., 133., 5.9), (158., 193., 5.32), (245., 278., 4.26),
                                  (302., 351., 4.35), (369., 388., 4.05), (406., 445., 4.15)]:
            lanes["Bretagne"] |= band(substring(bretagne, start, end), 1.28, width)
        roads = sh.union_all(list(lanes.values()))
        extent = sh.union_all(list(feet.values()))
        # Keep intersections clear, including the cross-street between the
        # Maison de l'Europe and the Turenne corner, without floating decals.
        self.coat("Francs", roads.buffer(.21, quad_segs=2) & extent, CURB, 1.6)
        self.coat("Francs", roads & extent, ROAD)
        # Two parallel yellow lines bracket the delivery bays on the south side.
        for a, b in [(247., 276.), (304., 338.)]:
            for t in (1.95, 2.16):
                self.coat("Bretagne", band(substring(bretagne, a, b), t, t + .082), PAINT)

        # Opposing bicycle lane on its own OSM alignment. No separator
        # across the junctions where motor traffic crosses the lane.
        cycle = substring(self.axes["Cycle"], 16., 316.)
        mouths_north = sh.union_all([bretagne.interpolate(s).buffer(5.5, quad_segs=3)
                                     for s, _, side, _ in mouths["Bretagne"] if side < 0])
        self.coat("Cycle", strip(cycle, 1.04) - mouths_north, CURB)
        self.coat("Cycle", strip(cycle, .87), TRACK)
        for s in (34., 62., 89., 134., 155., 203., 222., 252., 287.):
            p, axes = frame(self.axes["Cycle"], s)
            for x in (-.39, .39):
                points = p + np.array([(x-.32, -.38), (x, 0.), (x-.32, .38)]) @ axes
                self.coat("Cycle", strip(sh.LineString(points), .06), WHITE)

        # The Saint-Paul riders follow the median of the two OSM
        # Rivoli cycleways. Leave breaks at Pierre-Seel, Pavée and Malher.
        paul = self.axes["SaintPaul"] = sh.LineString([(4998.21, 144.04), (5230.44, 229.65)])
        self.coat("SaintPaul", strip(paul, 2.71), TRACK)
        for a, b in [(1., 55.8), (63., 65.2), (74.7, 77.3), (85.6, 117.9), (130.3, 151.9),
                     (168.8, 226.4), (243.1, 246.8)]:
            part = substring(paul, a, b)
            for t in (-.22, .22):
                self.coat("SaintPaul", band(part, t-.074, t+.074), WHITE)
            self.coat("SaintPaul", band(part, -2.63, -2.45), WHITE)
        for s in (11., 49., 93., 143., 178., 215.):
            p, axes = frame(paul, s)
            for side in (-1, 1):
                for x in (-.45, .45):
                    points = p + side * np.array([(x-.44, .93), (x, 1.39), (x-.44, 1.85)]) @ axes
                    self.coat("SaintPaul", strip(sh.LineString(points), .08), WHITE)

        # Rue des Rosiers. The narrow, flush west half has a central drain
        # between the variegated setts. The eastern half has a service lane.
        west = sidewalk("Rosiers", [1.85, 105], [106.8, 188.], 3.35, 5.1)
        east = sidewalk("Rosiers", [186.], [314.], 5.2, 6.4)
        self.coat("Rosiers", east, SLAB, 1.51)
        self.coat("Rosiers", strip(substring(roses, 185., 314.), 2.09), CURB)
        self.coat("Rosiers", strip(substring(roses, 185., 314.), 1.87), (36, (108, 104, 100), 6))
        self.coat("Rosiers", west - roads, GRANITE)
        self.coat("Rosiers", strip(substring(roses, 2.2, 184.), .31), (36, (153, 145, 133), 6))
        self.coat("Rosiers", strip(substring(roses, 2.2, 184.), .16), CHANNEL)
        # Joints narrow as the channel runs into each cast-iron drain.
        for s in (16., 43., 71., 95., 123., 151., 177.):
            self.coat("Rosiers", strip(substring(roses, s-.24, s+.24), .26), (36, (61, 59, 57), 6), 2.)
        self.coat("Pavee", strip(substring(pavee, 110., 123.), 2.84), (36, (120, 115, 109), 6))
        self.coat("Debelleyme", strip(substring(debelleyme, 2.4, 30.3), 3.48), GRANITE)
        # Road marking stations from OSM crossing nodes. IKJ 354 on
        # Vieille-du-Temple already paints its own crossing in traffic::signs.
        crossings = {
            "Francs": [198.1, 213.3, 258.1, 395.1, 470.5, 483.8, 558.7, 573.7, 677.7, 693.4],
            "Temple": [80.6, 98.4, 136.6, 253.6, 284.2, 349., 366., 467.2, 555.3, 570.,
                       603.6, 626.6, 664.1, 698.1, 716.5, 821.4],
            "Pavee": [109.3, 122.1, 170.5, 204.1, 214.5],
            "Bretagne": [137., 156.4, 204., 233.1, 284.7, 298.3, 355.3, 391.1, 457.6],
        }
        for key, stations in crossings.items():
            for s in stations:
                center, axes = frame(self.axes[key], s)
                length = 4.8 if key == "Bretagne" else 2.2
                self.cross(key, center, axes[1], length)
        self.extent = sh.union_all([g for g, *_ in self.regions])
        self.edges = sh.union_all([g.boundary for g, *_ in self.regions])
        for shape, *_ in self.regions:
            sh.prepare(shape)

    def coat(self, name, shape, material, scale=1., custom=None):
        # Snap visual boundaries only. The existing flight mesh is preserved.
        shape = sh.set_precision(sh.set_precision(shape, .01), 0.)
        line = self.axes[name]
        p, basis = frame(line, line.project(shape.centroid)) if custom is None else custom
        self.regions.append((shape, p, basis * scale, material))

    def cross(self, key, center, axis, half):
        line = sh.LineString([center - half * axis, center + half * axis])
        basis = np.array([axis, axis[::-1]*[-1, 1]])
        self.coat(key, strip(line, 1.36), ZEBRA, custom=(center, basis))

    @staticmethod
    def profile(_, height):
        return height

    def label(self, points, mesh):
        x, z = points.mean(axis=1).T
        for shape, center, basis, material in self.regions:
            active = sh.contains_xy(shape, x, z)
            mesh["id"][active], mesh["tag"][active] = material[0], material[2]
            mesh["rgb"][active] = material[1]
            mesh["uv"][active] = (points[active] - center) @ basis.T


def paving(source, patch):
    plan = Plan()
    blocks = recut(source, patch, plan, np.asarray, np.asarray, "Marais", (5, 36, 41))
    ground = Ground(blocks)
    delta = np.abs([ground(x, z) - h for x, z, h in plan.samples])
    print(f"{len(delta)} IGN stations: median {np.median(delta):.3f}, max {delta.max():.3f} m")
    if len(delta) != 222 or np.median(delta) > .05 or delta.max() > .17:
        raise ValueError("Unexpected Marais grade")
    return plan, ground


def reconstruct(source, out):
    spec = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(r'"([\w-]+\.ikh)"', spec.split("districtFiles", 1)[1].split("};", 1)[0])
    patch = Overlay(source, order[:order.index("maraissud.ikh") + 1])
    plan, ground = paving(source, patch)
    from paris_maraisrues_mobilier import furniture, retire_awnings
    retire_awnings(source, patch)
    furniture(plan, ground, patch)
    if patch.next - patch.base != 16:
        raise ValueError("Unexpected Marais furniture batches")
    out.mkdir(parents=True, exist_ok=True)
    patch.save(out / "maraisrues.ikh")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--out", type=Path, default=ROOT)
    args = cli.parse_args()
    reconstruct(args.source, args.out)
