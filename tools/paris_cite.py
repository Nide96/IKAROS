"""Rebuild the three 0.22 phase 4 landmark patches from the stored survey.

Run after the four preceding districts. Preserve every triangle outside
the replacement plots, including the Halles end of the two shared tiles.
"""

import argparse
import json
from pathlib import Path

import numpy as np
import shapely as sh
from paris_architecture import ROOT
from paris_beaubourg_frame import Frame
from paris_halles import Overlay, nearby, retile, split, world
from paris_halles_mesh import circle
from paris_industrial import Industrial
from paris_mandela import OUTLINE, TerrainCut

ASHLAR = (36, (195, 184, 167), 0)
JOINT = (36, (121, 115, 108), 0)
GRANITE = (41, (170, 164, 159), 0)
PALE = (36, (207, 197, 177), 0)
OLD = ("halles", "beaubourg", "tuileries", "chatelet")
SITES = ("chapelle", "republique", "bourse")


def controls():
    return json.loads(Path(__file__).with_name("paris_cite.json").read_text())


class Court(TerrainCut):
    def __init__(self, key, s):
        self.key = key
        self.s = s
        self.frame = Frame(*s["frame"])
        self.world, self.local = self.frame.world, self.frame.local
        self.rim = {}
        if key == "bourse":
            # The old circular road was still visible beyond the portico.
            # Keep the existing Mandela heights on the shared eastern edge.
            garden = sh.Polygon(self.local(world(OUTLINE)))
            self.inside = sh.Polygon(circle((0, 0), 43.92, 96)).difference(
                garden.buffer(2.17, join_style="mitre")
            )
            self.material = ASHLAR
        elif key == "republique":
            # The promenade continues under the five rows of trees on
            # both sides. Retain the perimeter roads and the two pavilions.
            # Use explicit shared stations at the break in slope. Cutting
            # collinear triangles a second time would round their ends apart.
            a, b, c, d = (
                (-27.06, -35.17),
                (-25.2, -35.15),
                (26.53, -34.5),
                (28.39, -34.47),
            )
            self.ramp = sh.Polygon([b, c, (c[0], -18.48), (b[0], -18.48)])
            self.apron = sh.Polygon([a, b, c, d, (d[0], -16.62), (a[0], -16.62)])
            self.inside = sh.Polygon(
                [
                    (-102.2, -36.11),
                    a,
                    b,
                    c,
                    d,
                    (104.72, -33.5),
                    (109.55, -25.1),
                    (109.39, 17.41),
                    (102.0, 23.42),
                    (-98.1, 21.04),
                    (-104.2, 15.51),
                    (-104.8, -27.5),
                ]
            )
            self.grates = []
            self.material = GRANITE
        else:
            # Stay within the courtyard and behind the adjoining walls.
            self.inside = sh.box(-29.0, -6.0, 21.65, 13.43).buffer(1.5, quad_segs=2)
            self.material = ASHLAR
        self.cutout = sh.transform(
            self.inside.buffer(1.94, join_style="mitre"), self.world
        )

    def height(self, u, v):
        a, b, h = self.s["ground"]["plane"]
        if self.key == "republique" and -25.21 < u < 26.54 and v < -18.5:
            x, z, y = self.s["ramp"]["plane"]
            return min(a * u + b * v + h, x * u + z * v + y)
        return a * u + b * v + h

    def floors(self, g):
        self.transition(g, self.material)
        if self.key == "republique":
            disk = sh.Polygon(circle((0, 0), 10.85, 72))
            margin = sh.Polygon(circle((0, 0), 11.09, 72))
            g.slab(disk, self.height, GRANITE)
            g.slab(margin.difference(disk), self.height, JOINT)
            # The approach on the north side descends between the two
            # raised tree terraces. Share both edges of its narrow apron.
            ramp, lip = self.ramp, self.apron
            g.slab(ramp, self.height, GRANITE)
            g.slab(lip.difference(ramp), self.height, GRANITE)
            grates = sh.union_all(self.grates)
            g.slab(grates, self.height, JOINT)
            g.slab(
                self.inside.difference(margin).difference(lip).difference(grates),
                self.height,
                GRANITE,
            )
        elif self.key == "chapelle":
            band = sh.box(-23.1, -0.3, 20, 10.05)
            g.slab(self.inside.difference(band), self.height, ASHLAR)
            g.slab(band, self.height, PALE)
        else:
            # The former road texture went through the portico. The annular
            # pedestrian pavement meets the existing approach to the garden.
            ring = sh.Polygon(circle((0, 0), 36.82, 80))
            lip = sh.Polygon(circle((0, 0), 36.99, 80))
            g.slab(self.inside.difference(lip), self.height, ASHLAR)
            g.slab(lip.difference(ring), self.height, JOINT)
            g.slab(ring, self.height, PALE)

    def garden_edge(self, mesh):
        # Correct the two shared paving vertices on *both* sides of the
        # inherited seam before cutting into the old Halles district.
        mesh = mesh.copy()
        points = mesh["p"]
        changed = np.zeros(len(mesh), dtype=bool)
        for x, z, height, _ in self.s["garden_join"]:
            station = np.array([x, z], dtype=points.dtype)
            mask = (points[:, :, ::2] == station).all(axis=2)
            if mask.any():
                if (mesh["id"][mask] != 36).any():
                    raise ValueError("Garden join outside paving")
                points[:, :, 1][mask] = height
                changed |= mask.any(axis=1)
        a, b, c = points[changed].astype(float).transpose(1, 0, 2)
        n = np.cross(b - a, c - a)
        if (n[:, 1] <= 0).any():
            raise ValueError("Inverted paving triangle")
        mesh["n"][changed] = np.rint(n * (127 / np.linalg.norm(n, axis=1))[:, None])[
            :, None
        ]
        return mesh

    def pack(self, source, patch):
        floors = Industrial(self.world)
        tiles = []
        for i, layer, detail, size, box, mesh in nearby(source, self.cutout.bounds):
            if layer == 3 and self.key == "republique":
                # Municipal tree positions are fixed. Change the elevation
                # only where both the planting bed and its rim are surveyed.
                local = self.local(mesh[:, [0, 2]])
                mask = sh.contains_xy(self.inside.buffer(-1.07), *local.T)
                if mask.any():
                    trees = mesh.copy()
                    for j in np.flatnonzero(mask):
                        u, v = local[j]
                        trees[j, 1] = self.height(u, v) - 0.08
                        self.grates.append(
                            sh.box(u - 0.724, v - 0.724, u + 0.724, v + 0.724)
                        )
                    patch.replace(i, len(mesh), size, layer, detail, trees)
                continue
            if layer != 0:
                continue
            size, box, mesh = patch.terrain(i, size, box, mesh)
            if self.key == "bourse":
                mesh = self.garden_edge(mesh)
            out = self.cut(mesh)
            if out is not None:
                tiles.append((i, len(mesh), size, box, out))
        if not tiles:
            raise ValueError("Missing ground under monument")
        self.floors(floors)
        retile(floors, tiles, patch)


def palace_cut(mesh, frame, bounds=(-10.65, -22.05, 43.32, 31.0)):
    """Clip the original inner wings, retaining interpolated wall/roof UVs.

    The Palais roof spans the entire block. A centroid filter would also
    tear off the adjacent courtyard. Split in the vertical half-planes of
    the cut, which works on edge-on triangles as well as horizontal ones.
    """
    uv = frame.local(mesh["p"][:, :, ::2])
    west, north, east, south = bounds
    masks = ((0, 1, west), (0, -1, -east), (1, 1, north), (1, -1, -south))
    possible = np.ones(len(mesh), bool)
    for axis, sign, limit in masks:
        possible &= (sign * uv[:, :, axis]).max(axis=1) > limit
    if not possible.any():
        return mesh
    parts = []
    for face, local in zip(mesh[possible], uv[possible]):
        ring = list(np.column_stack((local, face["p"], face["uv"])))
        for axis, sign, limit in masks:
            kept, rest = [], []
            for a, b in zip(ring, ring[1:] + ring[:1]):
                da, db = sign * a[axis] - limit, sign * b[axis] - limit
                (rest if da >= 0 else kept).append(a)
                if (da >= 0) != (db >= 0):
                    cross = a + (b - a) * da / (da - db)
                    kept.append(cross)
                    rest.append(cross)
            for j in range(2, len(kept)):
                tri = np.array([kept[0], kept[j - 1], kept[j]])
                cut = face.copy()
                cut["p"] = tri[:, 2:5]
                cut["uv"] = tri[:, 5:]
                a, b, c = cut["p"].astype(float)
                if np.linalg.norm(np.cross(b - a, c - a)) > 1.0e-6:
                    parts.append(cut)
            ring = rest
            if not ring:
                break
    return np.concatenate(
        [mesh[~possible], np.array(parts, dtype=mesh.dtype).reshape(-1, 3)]
    )


def clear_legacy(source, patch, court, polygons):
    key = court.key
    area = polygons[key if key != "bourse" else "rotunda"]
    if key == "bourse":
        area = area.union(polygons["dome"])
        if area.interiors:
            area = sh.Polygon(area.exterior)
    outer = area.buffer(1.34)
    counts = [0, 0, 0]
    shared = []
    extent = outer.bounds
    if key == "chapelle":
        extent = sh.transform(sh.box(-27, -24, 44, 32), court.world).bounds
    for i, layer, detail, size, box, mesh in nearby(source, extent):
        if layer not in (1, 2):
            continue
        if key == "bourse" and layer == 1 and i in patch.structures:
            # Two pages include the previous Halles edit. Neither contains
            # anything else after that edit. Reuse both for the new rotunda.
            m = patch.building(i)
            x, _, z = m["p"].reshape(-1, 3).T
            if not sh.contains_xy(outer, x, z).all():
                raise ValueError("Foreign building in rotunda block")
            counts[1] += len(m)
            shared.append(i)
            continue
        p = mesh["p"].astype(float)
        x, _, z = p.mean(axis=1).T
        mat = mesh["id"][:, 0]
        if key == "chapelle":
            # The Palace and chapel share block 17159 and even touch at
            # the north buttresses. Classify whole walls and sloped roofs,
            # never their centroids alone. Keep the adjoining gallery.
            if layer == 1:
                high = p[:, :, 1].max(axis=1)
                remove = (abs(high - 26.13) < 0.002) | (abs(high - 29.23) < 0.002)
                remove &= sh.contains_xy(outer, x, z)
            else:
                remove = (mat == 0) & sh.contains_xy(area, x, z)
            if i == 17159 or (layer == 2 and np.isin(mat, (8, 24)).all()):
                rest = mesh[~remove]
                cut = palace_cut(rest, court.frame)
                if remove.any() or not np.array_equal(cut, mesh):
                    counts[layer] += int(remove.sum())
                    patch.replace(i, len(mesh), size, layer, detail, cut)
                continue
        elif layer == 1:
            remove = sh.contains_xy(outer, x, z)
        else:
            remove = sh.contains_xy(outer, x, z) & np.isin(mat, (0, 8, 24))
        if remove.any():
            counts[layer] += int(remove.sum())
            patch.replace(i, len(mesh), size, layer, detail, mesh[~remove])
    print(key, "previous triangles", counts[1:], shared)
    if counts[1] != {"chapelle": 403, "republique": 37, "bourse": 1308}[key]:
        raise ValueError(f"Unverified building in {key}")
    if key == "bourse" and len(shared) != 2:
        raise ValueError("Expected both rotunda blocks")
    return shared


def fill_exchange(g, patch, shared):
    for layer, detail, mesh in g.emit():
        for part in split(mesh):
            if shared and layer == 1:
                patch.rebuild_structure(shared.pop(0), part)
            else:
                i = patch.next
                patch.next += 1
                patch.replace(i, 0, 0, layer, detail, part)
        print(f"  layer {layer}, radius {detail:3d} : {len(mesh):6d} triangles")
    if shared:
        raise ValueError("Unreplaced rotunda surface")


def reconstruct(source, output, study):
    from paris_bourse import bourse
    from paris_figures import Carvings
    from paris_republique import monument
    from paris_sainte_chapelle import chapel

    output.mkdir(parents=True, exist_ok=True)
    after = [source / (name + ".ikh") for name in OLD]
    plots = {k: sh.from_wkt(s) for k, s in study["polygons"].items()}
    for key, build in zip(SITES, (chapel, monument, bourse), strict=True):
        patch = Overlay(source, after=after)
        court = Court(key, study[key])
        court.pack(source, patch)
        shared = clear_legacy(source, patch, court, plots)
        g = (Carvings if key in ("republique", "chapelle") else Industrial)(court.world)
        build(g, court)
        if shared:
            fill_exchange(g, patch, shared)
        else:
            patch.add(g)
        dest = output / (key + ".ikh")
        patch.save(dest)
        after.append(dest)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root", type=Path, default=ROOT)
    p.add_argument("--output", type=Path)
    args = p.parse_args()
    reconstruct(args.root.resolve(), (args.output or args.root).resolve(), controls())
