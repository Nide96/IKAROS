"""Clignancourt's northern streets, from IGN class 2, 5 and 6 returns.

Run with tools on PYTHONPATH. SURVEY is writable scratch. The municipal
tree source is the Paris Data les-arbres.csv export (ODbL). OSM features
are © OpenStreetMap contributors (ODbL). CACHE has the six IGN LiDAR HD
tiles 0649..0654-6867, prepared via paris_nord18.releves.

    python -m paris_nord18.sources paris.osm.pbf SURVEY
    python -m paris_nord18.horizon CACHE roads.json SURVEY les-arbres.csv

The first 216 records are walkable meshes, sorted by X then Z. Keep the
original IKH base of 61904 so no other district needs renumbering. The
--terrain variant emits the raw foot survey before the station cutouts.
--refit cloys.ikh updates only the apron and two junction tiles, retaining
the original station survey and all other compressed records verbatim.
"""

import argparse
import os
from pathlib import Path

import numpy as np
import shapely as s
from paris_architecture import ROOT
from paris_est68.ground import relief
from paris_est68.trees import GroundQuery
from paris_faubourg import emit
from paris_halles import Overlay, nearby, split
from paris_nord18.immeubles import buildings, forest
from paris_nord18.parvis import TILES, refine, repack
from paris_nord18.reseau import Streets, pack, surface
from paris_nord18.rues import details
from paris_ornano.gates import GATES, open_stairs
from paris_poteau.cenis import escalier
from scipy.spatial import Delaunay

ORIGIN = Path(os.environ.get("IKAROS_RESOURCES", ROOT.parents[1])) / "assets/paris"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("roads", type=Path)
    parser.add_argument("survey", type=Path)
    parser.add_argument("inventory", type=Path)
    parser.add_argument("--out", type=Path, default=ROOT / "cloys.ikh")
    parser.add_argument("--terrain", action="store_true")
    parser.add_argument(
        "--refit",
        type=Path,
        help="Reuse unchanged packets from a matching Clignancourt archive",
    )
    args = parser.parse_args()
    changes = {}
    folder = args.folder
    west, east = 1536, 6144
    north, south = -4864, -4096
    data = [np.load(folder / f"points-{i}-6867.npz") for i in range(649, 655)]

    def field(k):
        return np.hstack([tile[k] for tile in data])[36:804, west - 1100 : east - 1100]

    y = relief(field("ground"))
    canopy = field("plants") * 0.01 - 26.9 - y

    def heights(x, z):
        return y[
            np.clip(np.asarray(z - north, dtype=int), 0, len(y) - 1),
            np.clip(np.asarray(x - west, dtype=int), 0, y.shape[1] - 1),
        ]

    patch = Overlay(ORIGIN)
    patch.base = patch.next = 61904
    pins = {}
    occupied = []
    existing_trees = []
    for i, k, d, l, b, q in nearby(
        ORIGIN, (west, -4200, east, -4096), include_relief=False
    ):
        if k == 3:
            existing_trees.extend(q[:, ::2][:, :2])
        if k not in (0, 1):
            continue
        v = q["p"].reshape(-1, 3)
        if k == 0:
            for x, h, z in v:
                if z == south:
                    pins[x] = h
        if k == 1:
            v = v.reshape(-1, 3, 3)
            f = s.polygons(v[v[:, :, 2].min(axis=1) < south, :, ::2])
            occupied.extend(f[s.area(f) > 0.01])
    overlap = s.union_all(occupied).buffer(0.025)
    s.prepare(overlap)
    print("Edge anchors", len(pins), "existing roofs", overlap.area, flush=True)
    roads = Streets(args.roads, args.survey)
    tiles = []
    terrain = 0
    for x in range(west, east, 128):
        for z in range(north, south, 128):
            if args.refit and (x, z) not in TILES:
                continue
            a, b = np.mgrid[x : x + 129 : 8, z : z + 129 : 8]
            pts = np.column_stack([a.ravel(), b.ravel()])
            if z + 128 == south:
                pts = np.vstack(
                    [
                        pts[pts[:, 1] != south],
                        [(j, south) for j in pins if x <= j <= x + 128],
                    ]
                )
            # Densify interiors only. A single grid of 8 m edge stations
            # keeps neighbouring 128 m cells compatible, including the apron.
            if 2560 <= x < 5376 and -4736 <= z:
                i, j = np.mgrid[x + 4 : x + 128 : 4, z + 4 : z + 128 : 4]
                odd = ((i % 8) != 0) | ((j % 8) != 0)
                pts = np.vstack([pts, np.column_stack([i[odd], j[odd]])])
            u, v = pts.T
            h = heights(u, v).copy()
            for idx in np.where(v == south)[0]:
                h[idx] = pins[u[idx]]
            tri = Delaunay(pts).simplices
            xyz = np.column_stack([u, h, v])[tri]
            if (x, z) in TILES:
                changes[x, z] = refine(x, z, xyz.copy(), roads)
            if args.refit:
                continue
            xyz, tags = surface(xyz, s.box(x, z, x + 128, z + 128), roads)
            q = pack(xyz, tags)
            terrain += len(q)
            tiles.append(q)
            if not args.terrain:
                # Only the two cells intersecting the Porte de Clignancourt
                # entrances. Simplon is cut into the original southern map.
                if (x, z) in TILES:
                    q = changes[x, z]
                elif x == 3968 and z == -4480:
                    q = open_stairs(q)
                emit(patch, 1, q)
        if x % 512 == 0:
            print("Grid", x, terrain, flush=True)
    if args.refit:
        repack(args.refit, args.out, changes)
        return
    query = GroundQuery(tiles)
    if args.terrain:
        np.savez(
            args.survey / "ground.npz",
            **{
                f"{x}_{z}": np.column_stack(parts)
                for (x, z), parts in query.by_cell.items()
            },
        )
    print("Ground", terrain, flush=True)
    if args.terrain:
        return

    # Keep each station, the T3b alignment and bus shelters unobstructed.
    wells = s.union_all([s.LineString([a, b]).buffer(3.21) for a, b, *_ in GATES])
    tram = s.LineString([(3970, -4538.16), (4008, -4539.3), (4210, -4561.42)])
    shelters = [
        (4260.4, -4102.37),
        (4099.24, -4529.57),
        (4043.13, -4502.5),
        (4055.82, -4509.05),
    ]
    wells = s.union_all(
        [
            wells,
            tram.buffer(6.72),
            s.box(4060, -4562, 4110, -4533),
            *(s.Point(p).buffer(4.2) for p in shelters),
        ]
    )
    s.prepare(wells)
    first = patch.next
    lots = buildings(args.survey, patch, heights, field("roof") * 0.01 - 26.9, overlap)
    last = patch.next
    trees = forest(
        patch, args.inventory, canopy, query, existing_trees, lots, roads, wells
    )
    print("Before detail", len(patch.records))

    details(args.survey, roads, patch, first, last, query, trees, wells)
    for layer, detail, q in escalier().emit():
        for part in split(q):
            print("Cenis", layer, detail, len(part))
            patch.replace(patch.next, 0, 0, layer, detail, part)
            patch.next += 1
    assert len(patch.records) <= 2048
    patch.save(args.out)


if __name__ == "__main__":
    main()
