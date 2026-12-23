"""Pack 0.22 phase 3. Reuse 128 m terrain sectors and the previous district cuts."""

import argparse
import gzip
import json
from pathlib import Path

import numpy as np
import shapely as sh
from paris_architecture import ROOT
from paris_beaubourg_frame import Frame
from paris_halles import Overlay, nearby, retile
from paris_halles_mesh import LAWN, PAVING, circle
from paris_industrial import Industrial
from paris_mandela import TerrainCut

GRAVEL = (36, (206, 196, 176), 5)
PALES = (41, (178, 169, 155), 1)
PARK = (31, (130, 156, 78), 22)


def controls():
    return json.loads(
        gzip.decompress(Path(__file__).with_name("paris_coeur.json.gz").read_bytes())
    )


class Place(TerrainCut):
    def __init__(self, feature, study):
        self.feature = feature
        self.s = study[feature]
        self.frame = Frame(*self.s["frame"])
        self.world, self.local = self.frame.world, self.frame.local
        self.rim = {}
        if feature in ("oct", "round"):
            self.basin = sh.transform(sh.from_wkt(self.s["polygon"]), self.local)
            self.inside = self.basin.buffer(5.2, join_style="mitre")
            self.trim = 2.25
            self.material = GRAVEL
        elif feature == "tour":
            self.inside = sh.box(-11.1, -11.1, 11.1, 11.1).buffer(2.2, quad_segs=3)
            self.trim = 1.84
            self.material = LAWN
            self.footprint = sh.from_wkt(self.s["polygon"]).buffer(0.38)
        else:
            self.inside = sh.box(-13.61, -13.32, 13.61, 13.32).buffer(
                1.088, quad_segs=3
            )
            self.trim = 1.64
            self.material = PALES
        self.cutout = sh.transform(
            self.inside.buffer(self.trim, join_style="mitre"), self.world
        )

    def height(self, u, v):
        if self.feature == "tour":
            return self.s["park"] + 0.021
        h = self.s["path"]
        if self.feature in ("oct", "round"):
            a, b = self.s["slope"]
            return h + a * u + b * v
        return h + 0.0045 * v - 0.002 * u

    def floors(self, g):
        self.transition(g, self.material)
        if self.feature in ("oct", "round"):
            g.slab(self.inside.difference(self.basin), self.height, GRAVEL)
            # A continuous watertight floor beneath the independent water plane.
            # The lip hides the short slope down to the bed.
            lower = self.basin.buffer(-0.63, join_style="mitre")

            def shore(x, z):
                return (
                    self.height(x, z)
                    if self.basin.boundary.distance(sh.Point(x, z)) < 0.04
                    else self.s["path"] - 0.54
                )

            g.slab(self.basin.difference(lower), shore, GRAVEL)
            g.slab(lower, self.s["path"] - 0.54, GRAVEL)
        elif self.feature == "tour":
            # Paved platform with four approaches and four grass parterres.
            garden = self.inside
            walk = sh.union_all(
                [
                    sh.box(-1.32, -18, 1.32, 18),
                    sh.box(-18, -1.32, 18, 1.32),
                    sh.box(-7.96, -7.96, 7.96, 7.96).buffer(1.02, quad_segs=2),
                ]
            )
            g.slab(garden.difference(walk), self.height, PARK)
            g.slab(garden.intersection(walk), self.height, GRAVEL)
        else:
            basin = sh.Polygon(circle((0, 0), 8.49, 64))
            # Larger slabs to the line of plane trees. Concentric drainage
            # strip and four inlaid bands meet the fountain, not the street.
            drain = basin.buffer(0.244, quad_segs=3, join_style="mitre")
            star = sh.union_all(
                [sh.box(-0.16, -20, 0.16, 20), sh.box(-20, -0.16, 20, 0.16), drain]
            )
            g.slab(self.inside.difference(star), self.height, PALES)
            g.slab(
                self.inside.intersection(star).difference(basin),
                self.height,
                (36, (128, 120, 112)),
            )
            g.slab(basin, self.s["path"] - 0.19, PAVING)

    def cut_ground(self, source, patch):
        floors = Industrial(self.world)
        tiles = []
        for i, l, detail, size, box, mesh in nearby(source, self.cutout.bounds):
            if l != 0:
                continue
            size, box, mesh = patch.terrain(i, size, box, mesh)
            kept = self.cut(mesh)
            if kept is not None:
                tiles.append((i, len(mesh), size, box, kept))
        if not tiles:
            raise ValueError("No terrain selected")
        self.floors(floors)
        retile(floors, tiles, patch)


def landscape(source, patch, place):
    bounds = place.cutout.bounds
    for i, layer, detail, size, box, mesh in nearby(source, bounds):
        if layer == 3:
            u, v = place.local(mesh[:, ::2][:, :2]).T
            if place.feature in ("oct", "round"):
                # False crowns on top of the misclassified rectangular plateau.
                remove = sh.contains_xy(place.inside, u, v)
            else:
                remove = np.hypot(u, v) < (9.2 if place.feature == "tour" else 9.85)
            if remove.any():
                print(place.feature, "false trees", i, int(remove.sum()))
                patch.replace(i, len(mesh), size, layer, detail, mesh[~remove])
        elif place.feature == "tour" and layer in (1, 2):
            x, _, z = mesh["p"].mean(axis=1).T
            remove = sh.contains_xy(place.footprint, x, z)
            if remove.any():
                print("legacy tower", i, int(remove.sum()))
                patch.replace(i, len(mesh), size, layer, detail, mesh[~remove])


def palm_trees(source, patch, frame):
    # Keep the double rows of trees on the square, but clear the water and
    # reduce the canopy overlap on the column's two sightlines.
    for i, layer, detail, size, box, mesh in nearby(source, (4189, -56, 4228, -20)):
        if layer != 3:
            continue
        u, v = frame.local(mesh[:, [0, 2]]).T
        r = np.hypot(u, v)
        near = r < 10.5
        if not near.any():
            continue
        out = mesh.copy()
        # Scale the closest crowns only. Preserve headings, species and trunks.
        out[near, 3] = np.minimum(out[near, 3], 0.82)
        out = out[r >= 8.22]
        if not np.array_equal(out, mesh):
            patch.replace(i, len(mesh), size, layer, detail, out)


def reconstruct(source, output, study):
    output.mkdir(parents=True, exist_ok=True)
    after = [source / "halles.ikh", source / "beaubourg.ikh"]
    for name, features in [
        ("tuileries", ("oct", "round")),
        ("chatelet", ("tour", "inn")),
    ]:
        patch = Overlay(source, after=after)
        for key in features:
            place = Place(key, study)
            print(key)
            place.cut_ground(source, patch)
            landscape(source, patch, place)
            from paris_fontaines import innocents, tuileries, grand_rond
            from paris_saint_jacques import tower

            g = Industrial(place.world)
            if key == "tour":
                tower(g, place.s)
            elif key == "oct":
                tuileries(g, place)
            elif key == "round":
                grand_rond(g, place)
            else:
                innocents(g, place.s)
            patch.add(g)
        if name == "tuileries":
            from paris_carrousel import carrousel

            carrousel(source, patch, study["carrousel"])
        if name == "chatelet":
            from paris_fontaines import palmier

            frame = Frame(*study["palm"]["frame"])
            palm_trees(source, patch, frame)
            g = Industrial(frame.world)
            palmier(g, study["palm"])
            patch.add(g)
        dest = output / (name + ".ikh")
        patch.save(dest)
        after.append(dest.resolve())


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root", type=Path, default=ROOT)
    p.add_argument("--output", type=Path)
    args = p.parse_args()
    reconstruct(args.root.resolve(), (args.output or args.root).resolve(), controls())
