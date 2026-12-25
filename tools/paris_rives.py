"""Build the four phase 5 districts, in the same order as Metro::overlay.

Use the stored measurements offline. Terrain patches are cut into the
original mesh. The central lawns inside the basins must not survive under
the new water surfaces. See docs/v61/rives.md for source and QA details.
"""

import argparse
import json
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np
import shapely as sh
from paris_architecture import ROOT
from paris_beaubourg_frame import Frame
from paris_cite import ASHLAR, GRANITE, JOINT, OLD, palace_cut
from paris_cite import SITES as CITE
from paris_halles import Overlay, nearby, retile
from paris_halles_mesh import LAWN, circle
from paris_industrial import Industrial
from paris_mandela import TerrainCut

DISTRICTS = ("michel", "auxerrois", "royal", "luxembourg")
SAND = (36, (207, 193, 166), 5)
COURT = (41, (118, 121, 125), 3)
CHANNEL = (41, (69, 74, 77), 4)
EDGES = (36, (182, 172, 150), 0)


def controls():
    return json.loads(Path(__file__).with_name("paris_rives.json").read_text())


class Square(TerrainCut):
    def __init__(self, key, study):
        self.key = key
        self.s = study[key if key != "honneur" else "royal"]
        self.frame = Frame(*self.s["frame"])
        self.local, self.world = self.frame.local, self.frame.world
        self.rim = {}
        trim = 1.77
        if key == "michel":
            self.inside = sh.Polygon(
                [
                    (-9.75, -17.8),
                    (9.05, -17.8),
                    (8.44, -7.2),
                    (8.33, 1.63),
                    (-8.57, 1.63),
                    (-9.5, -8.37),
                ]
            )
            self.material = GRANITE
            trim = 1.05
        elif key == "auxerrois":
            self.inside = sh.Polygon(
                [
                    (-44.1, -35.4),
                    (-26.2, -36.8),
                    (-30.21, 12.99),
                    (-40.8, 14.91),
                    (-43.8, 13.42),
                ]
            )
            self.material = ASHLAR
        elif key == "honneur":
            self.inside = sh.box(-34.97, 109.7, 33.13, 189.64)
            self.material = GRANITE
            self.court = sh.box(-33.13, 141.41, 31.42, 185.96)
            x, z = self.s["columns"]["first"]
            step = self.s["columns"]["step"]
            self.grilles = sh.union_all(
                [
                    sh.box(
                        x - 1,
                        z + 3 * step - 1.42,
                        x + 19 * step + 1,
                        z + 3 * step + 1.42,
                    ),
                    *(
                        sh.box(
                            x + i * step - 1.38,
                            z - 1.04,
                            x + i * step + 1.38,
                            z + 12 * step + 1.55,
                        )
                        for i in (3, 16)
                    ),
                ]
            )
        elif key == "royal":
            x, z, r = self.s["circle"]
            self.basin = sh.Polygon(circle((x, z), r, 88))
            self.inside = sh.box(-18.21, -92.68, 16.56, 92.17)
            self.material = SAND
            self.beds = [
                sh.box(-10.25, -88.1, 8.52, -21.3),
                sh.box(-10.25, 21.22, 8.52, 86.84),
            ]
        elif key == "luxembourg":
            self.basin = sh.transform(sh.from_wkt(study["polygons"][key]), self.local)
            self.inside = sh.box(-74.2, -80.3, 74, 81.85).intersection(
                sh.union_all(
                    [
                        sh.box(-41, -85, 41, 85),
                        sh.box(-31.8, -1, 31.8, 1).buffer(43.2, quad_segs=12),
                    ]
                )
            )
            self.material = SAND
            self.beds = [
                sh.box(-21.7, -78, 21.7, -43.1),
                sh.box(-21.72, 44, 21.72, 79.7),
            ]
            for side in (-1, 1):
                q = sh.Polygon(circle((side * 41.7, 0), 25.98, 68))
                self.beds.append(
                    q.intersection(
                        sh.box(
                            40.9 if side == 1 else -70,
                            -28,
                            70 if side == 1 else -40.9,
                            28,
                        )
                    )
                )
        else:
            raise ValueError(key)
        self.cutout = sh.transform(
            self.inside.buffer(trim, join_style="mitre"), self.world
        )

    def height(self, u, v):
        name = "court" if self.key == "honneur" else "ground"
        a, b, h = self.s[name]["plane"]
        if self.key == "luxembourg":
            # Blend the central apron into the measured side walks. Keep
            # the roof of the Senate and the upper terraces untouched.
            b *= min(1, 38 / max(38, abs(v)))
            h += max(0, (abs(u) - 34) / 36) * (0.26 if u < 0 else 0.6)
        elif self.key == "royal":
            v = np.clip(v, -30, 30)
        return a * u + b * v + h

    def floors(self, g):
        self.transition(g, self.material)
        if self.key == "honneur":
            g.slab(self.inside.difference(self.court), self.height, ASHLAR)
            g.slab(self.court.difference(self.grilles), self.height, COURT)
            g.slab(self.grilles, self.height, CHANNEL)
        elif self.key in ("royal", "luxembourg"):
            # Planar bed set back under the masonry. Both sides of the
            # hidden slope meet the exact XZ boundary used by the coping.
            outer = self.basin.buffer(0.51, join_style="mitre")
            lower = self.basin.buffer(-0.44, join_style="mitre")
            ground = self.inside.difference(outer)
            for bed in self.beds:
                border = bed.buffer(0.36, join_style="mitre")
                g.slab(bed, self.height, LAWN)
                g.slab(border.difference(bed), self.height, EDGES)
                ground = ground.difference(border)
            g.slab(ground, self.height, SAND)
            bottom = self.s["water"] - 0.39

            def shore(x, z):
                return (
                    self.height(x, z)
                    if outer.boundary.distance(sh.Point(x, z)) < 0.02
                    else bottom
                )

            g.slab(outer.difference(lower), shore, EDGES)
            g.slab(lower, bottom, EDGES)
        else:
            if self.key == "michel":
                plaque = sh.box(-7.74, -8.15, 7.74, 1.22)
            else:
                plaque = sh.box(-40.37, -12.1, -30.56, 12.38)
            band = plaque.buffer(0.147, join_style="mitre")
            g.slab(self.inside.difference(band), self.height, self.material)
            g.slab(band.difference(plaque), self.height, JOINT)
            g.slab(plaque, self.height, EDGES)

    def pack(self, source, patch, *others):
        # The garden and the court share a 128 m tile. Weld both holes in
        # a single pass so the second cut cannot restore the first lawn.
        places = (self, *others)
        shapes = [p.cutout for p in places]
        if any(a.intersects(b) for j, a in enumerate(shapes) for b in shapes[:j]):
            raise ValueError("Intersecting ground edits")
        tiles = []
        banks = {}
        for i, layer, _, size, box, mesh in nearby(source, sh.union_all(shapes).bounds):
            if layer != 0:
                continue
            size, box, mesh = patch.terrain(i, size, box, mesh)
            out = mesh
            for place in places:
                cut = place.cut(out)
                if cut is not None:
                    out = cut
            if out is not mesh:
                if getattr(self, "keep_bank", False) and box[1] <= 0.01:
                    banks[i] = mesh
                tiles.append((i, len(mesh), size, box, out))
        if not tiles:
            raise ValueError("Missing terrain")
        surfaces = []
        for place in places:
            g = Industrial(place.world)
            place.floors(g)
            surfaces.append(g)
        retile(surfaces[0], tiles, patch, *surfaces[1:], riverbanks=banks)


def clear(source, patch, place, study):
    key = place.key
    plots = {k: sh.from_wkt(v) for k, v in study["polygons"].items()}
    targets = {
        "auxerrois": ("porch", "aisles", "nave", "belfry"),
        "michel": ("michel",),
    }
    if key in targets:
        area = sh.union_all([plots[i] for i in targets[key]]).buffer(0.99)
    elif key == "honneur":
        # These walls cross the whole opening. Include triangles whose
        # centre lies outside, interpolating the surviving side walls.
        cut = (-32.87, 109.8, 31.12, 146.44)
        area = sh.transform(sh.box(*cut), place.world)
    else:
        return
    if key == "auxerrois":
        from paris_mairie import WEST

        municipal = Frame(*place.s["municipal"]["frame"])
        frontage = sh.transform(sh.box(*WEST), municipal.world)
        if not frontage.intersects(plots["municipal"]) or not frontage.contains(
            plots["vestibule"]
        ):
            raise ValueError("Missing civic facade")
        # Narrow clip. Keep the rear wing, its openings and both courtyards.
        search = area.union(frontage)
    else:
        search = area
    removed = [0, 0, 0]
    for i, layer, detail, size, _, mesh in nearby(source, search.bounds):
        if layer == 3:
            if key == "honneur":
                # The two spheres were identified as trees in the base pack.
                u, v = place.local(mesh[:, [0, 2]]).T
                which = (abs(u) < 32) & (v > 110) & (v < 142)
                if which.any():
                    patch.replace(i, len(mesh), size, layer, detail, mesh[~which])
            continue
        if layer not in (1, 2):
            continue
        pos = mesh["p"].astype(float)
        x, _, z = pos.mean(1).T
        mat = mesh["id"][:, 0]
        if key == "honneur":
            out = palace_cut(mesh, place.frame, cut)
            if np.array_equal(out, mesh):
                continue
        else:
            keep_out = sh.contains_xy(area, x, z)
            if key == "michel":
                # Retain the back of the neighbouring apartment building,
                # including its own half of the mansard and the shop awning.
                v = place.local(pos[:, :, ::2])[:, :, 1]
                keep_out &= (v.max(1) < 5.56) & (v.min(1) < 5.25)
                keep_out &= np.isin(mat, (10, 15, 16, 27) if layer == 1 else (8, 24))
            elif layer == 2:
                keep_out &= np.isin(mat, (8, 24)) & (
                    place.local(pos[:, :, ::2])[:, :, 0].max(1) < 40.5
                )
            out = mesh[~keep_out]
            if key == "auxerrois":
                out = palace_cut(out, municipal, WEST)
            if np.array_equal(out, mesh):
                continue
        removed[layer] += len(mesh) - len(out)
        patch.replace(i, len(mesh), size, layer, detail, out)
    expected = {"michel": [16, 16], "auxerrois": [1300, 32], "honneur": [-33, 0]}
    if removed[1:] != expected[key]:
        raise ValueError(f"Unverified building cut in {key}: {removed[1:]}")
    print(key, "net triangles removed", removed[1:])


def reconstruct(source, output, study):
    from paris_auxerrois import church
    from paris_bassins import garden
    from paris_figures import Carvings
    from paris_mairie import frontage
    from paris_michel import fountain
    from paris_royal import colonnade

    output.mkdir(parents=True, exist_ok=True)
    after = [source / (name + ".ikh") for name in (*OLD, *CITE)]
    for district in DISTRICTS:
        patch = Overlay(source, after=after)
        keys = ("honneur", "royal") if district == "royal" else (district,)
        places = [Square(key, study) for key in keys]
        places[0].pack(source, patch, *places[1:])
        for place in places:
            clear(source, patch, place, study)
            g = (Carvings if place.key == "michel" else Industrial)(place.world)
            build = {"michel": fountain, "auxerrois": church, "honneur": colonnade}.get(
                place.key, garden
            )
            build(g, place)
            patch.add(g)
            if place.key == "auxerrois":
                civic = place.s["municipal"]
                wing = Industrial(Frame(*civic["frame"]).world)
                frontage(wing, civic)
                patch.add(wing)
        dest = output / (district + ".ikh")
        patch.save(dest)
        after.append(dest)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root", type=Path, default=ROOT)
    p.add_argument("--output", type=Path)
    args = p.parse_args()
    dest = (args.output or args.root).resolve()
    dest.mkdir(parents=True, exist_ok=True)
    # A failed cut or fit must never leave the next archive chained to
    # a partially rebuilt block list.
    with TemporaryDirectory(prefix=".rives-", dir=dest) as work:
        reconstruct(args.root.resolve(), Path(work), controls())
        for district in DISTRICTS:
            name = district + ".ikh"
            (Path(work) / name).replace(dest / name)
