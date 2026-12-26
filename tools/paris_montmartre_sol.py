"""Chevet de Saint-Eustache to rue du Jour. One ground surface including the fan."""

import json
import numpy as np
import shapely as sh
from shapely.ops import substring
from paris_guichets_sol import recut
from paris_maraisrues import Plan as StreetPlan, ROAD, CURB, CHANNEL, SLAB, frame
from paris_montorgueil_survey import DATA
from paris_turbigo import TILE, recut as stairs


class Plan(StreetPlan):
    def __init__(self):
        # OSM 409280801 and 159099439. The surveyed pedestrian edge on way
        # 626349264 passes 1.6 m south of the centre line in the bend.
        axis = sh.LineString(json.loads(DATA.read_text())["Rue Montmartre"]["axis"])
        line = sh.LineString(
            [
                (4145.26, -682.25),
                (4139.80, -680.44),
                (4132.5, -678.01),
                *substring(axis, 0, 110).coords,
            ]
        )
        self.regions = []
        self.axes = {"Turbigo": line}

        def coat(shape, material, scale=1.0):
            self.coat("Turbigo", shape, material, scale, custom=frame(line, 31.0))

        # Join the earlier sidewalks on each side, without repainting them.
        coat(line.buffer(8.15, cap_style="flat", quad_segs=5), SLAB, 1.23)
        apron = sh.Polygon(
            [
                (4109.06, -672.60),
                (4112.56, -674.35),
                (4113.66, -675.77),
                (4114.19, -690.6),
                (4119.02, -680.50),
                (4128.29, -676.26),
                (4131.06, -675.90),
                (4145.79, -680.65),
                (4145.79, -677.27),
                (4133.92, -673.30),
                (4132.17, -668.48),
                (4131.61, -666.80),
                (4126.3, -668.55),
                (4124.88, -664.28),
                (4121.68, -662.73),
                (4118.02, -652.49),
                (4111.06, -654.90),
            ]
        )
        coat(apron, (36, (162, 155, 145), 6), 1.64)
        for width, mat in [(1.74, CURB), (1.54, CHANNEL), (1.39, ROAD)]:
            coat(line.buffer(width, cap_style="flat", quad_segs=7), mat, 1.3)
        self.extent = sh.union_all([g for g, *_ in self.regions])
        self.edges = sh.union_all(
            [g.boundary for g, *_ in self.regions], grid_size=0.01
        )

    def label(self, coords, mesh):
        mask = (mesh["id"][:, 0] == 5) & (mesh["tag"][:, 0] == 0)
        selected = mesh[mask]
        super().label(coords[mask], selected)
        mesh[mask] = selected


def build(root, patch):
    # Recut in plan before inserting the stepped heights. Reversing this
    # order would weld both ends of each vertical riser onto the same Y.
    class Tiles:
        terrain = staticmethod(patch.terrain)
        details = None

        def replace(self, i, length, size, layer, detail, mesh):
            if i == TILE:
                mesh, self.details = stairs(mesh)
            patch.replace(i, length, size, layer, detail, mesh)

    tiles = Tiles()
    recut(root, tiles, Plan(), np.asarray, np.asarray, "Montmartre sud", (5, 36, 41))
    if tiles.details is None:
        raise ValueError("Missing Turbigo stairs")
    patch.add(tiles.details)
