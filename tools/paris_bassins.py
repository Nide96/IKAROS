"""Cut the open pounds of the Canal Saint-Martin into the streamed terrain.

OSM footprints, © OpenStreetMap contributors, ODbL 1.0, see assets/paris/NOTICE.txt.
The protected central reach was already rebuilt from BD TOPO in canal.ikh.
All additions are offline. Each chamber illustrates a single static lock state.
"""

import argparse
import hashlib
import json
import math
import re
from itertools import pairwise
from pathlib import Path

import numpy as np
import paris_pacome
import shapely as sh
from paris_canal import BANK, BASIN, Pound
from paris_canal_axes import PBF, Roads
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import STONE, WARM, Mesh
from paris_mandela import edgekey
from paris_rives import Square

# Approximate free surfaces in metres above the game datum, from the two
# banks of the shipped height field. Retain the old reach levels upstream
# (12.72) and downstream (6.97). The last two values in each tuple are the
# next lock gate and the downstream chamber level, if present.
SURFACES = {
    250822723: (20.07, (5954.6, -2914.2), 18.42),  # Jaurès
    250822722: (18.42,),
    13862341: (18.42,),  # Louis Blanc
    250823004: (18.42,),  # Combat
    13862344: (14.02, (5601.7, -2304.7), 12.72),  # Écluse des Morts
    250847215: (12.72,),
    76910101: (12.72,),  # Récollets, northern reach
    13862349: (6.97,),  # Marais, southern reach
    76910085: (4.39,),  # Temple
    76910065: (1.96,),
    76910110: (1.96,),
}


# Only this mapped subsurface polygon is opened. Its deck is a separate
# structure, unlike the other bridges which still use the original ground.
PACOME_WATER = 250823005
PACOME_DECK = {
    1016396881,
    1016396879,
    626979052,
    1016396878,
    1191260076,
    1191260081,
    1191260082,
    1191260085,
}


class Survey(Roads):
    def __init__(self):
        super().__init__()
        self.ids = []
        self.protected = []
        self.pacome = []
        self.underpass = None
        self.deck = None

    def way(self, way):
        count = len(self.water)
        super().way(way)
        self.ids.extend([way.id] * (len(self.water) - count))
        tags = way.tags
        if way.id == PACOME_WATER:
            if (
                tags.get("water") != "canal"
                or tags.get("tunnel") != "yes"
                or tags.get("layer") != "-1"
            ):
                raise ValueError("Unexpected Pacôme underpass")
            self.underpass = sh.Polygon([self.xy(n.location) for n in way.nodes])
            return
        bridge = tags.get("man_made") == "bridge"
        deck = tags.get("bridge", "no") != "no"
        walk = tags.get("area") == "yes" and "highway" in tags
        if not (bridge or deck or walk):
            return
        if len(way.nodes) < 2 or not all(n.location.valid() for n in way.nodes):
            return
        a = way.nodes[0].location
        if not (2.34 < a.lon < 2.40 and 48.856 < a.lat < 48.901):
            return
        line = sh.LineString([self.xy(n.location) for n in way.nodes])
        if way.id == paris_pacome.DECK:
            self.deck = sh.Polygon(line.coords)
        protected = self.pacome if way.id in PACOME_DECK else self.protected
        if line.is_ring and (bridge or walk):
            protected.append(sh.Polygon(line.coords).buffer(0.25))
        elif deck:
            protected.append(line.buffer(1.05))


def levels(shape, level, gate=None, lower=None):
    if gate is None:
        yield shape, level
        return
    # The two paired lock flights run in the same NE/SW direction.
    x, z = gate
    cross = sh.LineString([(x - 24, z - 14), (x + 24, z + 14)])
    a, b = sorted(
        sh.get_parts(shape.difference(cross.buffer(0.24))), key=lambda g: g.centroid.y
    )
    yield a, level
    yield b, lower


def pieces(survey):
    controls = json.loads(Path(__file__).with_name("paris_reperes.json").read_text())
    existing = Pound(controls["canal"]).cutout.buffer(0.35)
    if (
        not SURFACES.keys() <= set(survey.ids)
        or survey.underpass is None
        or survey.deck is None
        or not survey.pacome
    ):
        raise ValueError("Incomplete canal survey")
    # Keep both abutments dry. The two metre margin between the excavation
    # and each pier is measured in the skew frame of the real crossing.
    aperture = sh.Polygon(
        np.array(sh.box(-6.5, -13.0, 6.5, 13.0).exterior.coords) @ paris_pacome.FRAME
        + paris_pacome.CENTER
    )
    tunnel = survey.underpass.intersection(aperture)
    deck = sh.union_all(survey.pacome).difference(aperture)
    spans = sh.union_all([existing, deck, *survey.protected])
    polygons = {
        way: sh.Polygon(ring)
        for way, ring in zip(survey.ids, survey.water, strict=True)
        if way in SURFACES
    }
    # Join the three original OSM rings *before* clipping the oblique
    # opening. Otherwise a rounded intersection on a common edge can
    # leave a hairline slit which widens to a ledge when we inset the bed.
    reach = sh.union_all(
        [polygons[13862341], survey.underpass, polygons.pop(250823004)]
    )
    polygons[13862341] = sh.difference(
        reach, survey.underpass.difference(aperture), grid_size=0.0001
    )
    if (
        polygons[13862341].geom_type != "Polygon"
        or tunnel.intersection(spans).area > 1e-6
    ):
        raise ValueError("Incomplete Louis Blanc to Combat connection")
    for way, shape in polygons.items():
        for group, y in levels(shape, *SURFACES[way]):
            # Ground outside the canal stays intact, including every
            # crossing which does not have a dedicated deck mesh.
            clipped = group.buffer(-0.15, join_style="mitre").difference(spans)
            for part in sh.get_parts(clipped):
                if part.area < 15:
                    continue
                outline = part.simplify(0.02).buffer(-0.025, join_style="mitre")
                if not group.covers(outline) or outline.intersects(spans):
                    raise ValueError("Bank protection failed")
                bed = Bed(way, outline, y)
                if way == 13862341:
                    corridor = sh.Polygon(
                        np.array(sh.box(-5.4, -15.0, 5.4, 15.0).exterior.coords)
                        @ paris_pacome.FRAME
                        + paris_pacome.CENTER
                    )
                    if not bed.inside.covers(corridor):
                        raise ValueError("Discontinuous water under Pont Maria Pacôme")
                yield bed


class Bed(Square):
    ground_ids = (5, 20)
    local = staticmethod(np.asarray)
    world = staticmethod(np.asarray)

    def __init__(self, way, cutout, level):
        self.way, self.cutout, self.level = way, cutout, level
        self.rim = {}
        self.inside = cutout.buffer(-0.48, join_style="mitre")
        if (
            self.inside.geom_type != "Polygon"
            or self.inside.is_empty
            or self.inside.interiors
        ):
            raise ValueError(f"Unusable pound {way}")

    def floors(self, g):
        # Slice the hidden slopes BEFORE emitting float32 vertices. On a
        # millimetre-wide edge, clipping an already rounded 3D triangle to
        # the grid can give the same rim point two different elevations.
        bed = self.level - 1.30

        def height(x, z):
            v = self.rim.get(edgekey((x, z)))
            return v[2] if v else bed

        outline = sorted(
            self.rim.values(),
            key=lambda p: self.cutout.exterior.project(sh.Point(p[:2])),
        )
        bank = sh.Polygon([v[:2] for v in outline])
        if not bank.is_valid or abs(bank.area - self.cutout.area) > 0.005:
            raise ValueError(f"Incomplete rim for way {self.way}")
        slope = bank.difference(self.inside)
        self.bank = bank
        x0, z0, x1, z1 = [math.floor(v / 128) for v in bank.bounds]
        for x in range(x0, x1 + 1):
            for z in range(z0, z1 + 1):
                tile = sh.box(128 * x, 128 * z, 128 * (x + 1), 128 * (z + 1))
                g.slab(slope.intersection(tile), height, BANK)
                g.slab(self.inside.intersection(tile), bed, BANK)

    def model(self, g):
        # The coping belongs wholly to the cut. Follow the actual old terrain
        # along each bank, including the drop beside the lock chambers.
        boundary = self.cutout.exterior
        ring = sorted(
            (boundary.project(sh.Point(x, z)), y) for x, z, y in self.rim.values()
        )
        dist, y = zip(*ring)
        shape = sh.orient_polygons(self.inside.segmentize(2.5))
        edge = list(shape.exterior.coords)
        if min(y) < self.level + 0.22:
            raise ValueError(f"Overtopped bank at {self.way}")

        # One continuous band, including all the vertices on the actual
        # footprint of the 128 m terrain cuts. Raised 3 cm for the coping.
        def crest(x, z):
            v = self.rim.get(edgekey((x, z)))
            if v:
                return v[2] + 0.03
            station = boundary.project(sh.Point(x, z))
            return np.interp(station, dist, y, period=boundary.length) + 0.06

        g.slab(self.bank.difference(shape), crest, STONE)
        outer = list(sh.orient_polygons(self.bank, exterior_cw=True).exterior.coords)
        for a, b in pairwise(outer):
            h, k = crest(*a), crest(*b)
            g.quad((*a, h - 0.033), (*b, k - 0.033), (*b, k), (*a, h), WARM)
        bottom = self.level - 1.30
        for a, b in pairwise(edge):
            h, k = crest(*a), crest(*b)
            g.wall(a, b, bottom, self.level + 0.125, (21, (87, 101, 83)))
            g.quad(
                (*a, self.level + 0.125),
                (*b, self.level + 0.125),
                (*b, k - 0.13),
                (*a, h - 0.13),
                WARM,
            )
            g.quad((*a, h - 0.13), (*b, k - 0.13), (*b, k), (*a, h), STONE)
        g.slab(shape, self.level, BASIN)
        print(
            f"  way {self.way} water {shape.area:.1f} m² @ {self.level:.2f} m, banks {min(y):.2f}..{max(y):.2f}"
        )


def build(root, pbf, output):
    with pbf.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != PBF:
            raise ValueError("Different OSM snapshot")
    survey = Survey()
    survey.apply_file(str(pbf), locations=True)
    beds = list(pieces(survey))
    header = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([a-z]+\.ikh)"', header.split("districtFiles{")[1].split("};")[0]
    )
    patch = Overlay(root, after=order[: order.index("forum.ikh") + 1])
    beds[0].pack(root, patch, *beds[1:])
    area = sh.union_all([bed.cutout for bed in beds])
    removed = 0
    for i, layer, detail, size, _, mesh in nearby(
        root, area.bounds, include_relief=False
    ):
        if layer != 3:
            continue
        unwanted = sh.contains_xy(area, mesh[:, 0], mesh[:, 2])
        if unwanted.any():
            removed += int(unwanted.sum())
            patch.replace(i, len(mesh), size, layer, detail, mesh[~unwanted])
    builder = Mesh(np.asarray)
    for bed in beds:
        bed.model(builder)
    ((layer, detail, faces),) = builder.emit()
    bridge = paris_pacome.bridge(survey.deck)
    # Keep the twelve streamed blocks. Give the bridge its own block for
    # each detail level, separate from the long banks and water.
    for indices in np.array_split(
        np.argsort(faces["p"][:, :, 2].mean(axis=1), kind="stable"), 12 - len(bridge)
    ):
        patch.replace(patch.next, 0, 0, layer, detail, faces[indices])
        patch.next += 1
    for kind, reach, mesh in bridge:
        patch.replace(patch.next, 0, 0, kind, reach, mesh)
        patch.next += 1
    print(f"  Pont Maria Pacôme, {sum(len(mesh) for _, _, mesh in bridge)} triangles")
    print(
        f"  {sum(b.inside.area for b in beds):.1f} m² of water, {removed} trunks in water removed, {len(faces)} triangles"
    )
    patch.save(output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("pbf", type=Path)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--out", type=Path, default=ROOT / "bassins.ikh")
    opt = cli.parse_args()
    build(opt.source, opt.pbf, opt.out)
