"""Reopen the original passage between rue Saint-Paul and rue Charlemagne."""

import argparse
import hashlib
import json
import re
from pathlib import Path

import numpy as np
import shapely as sh
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import Mesh
from paris_passages_survey import DATA, FRAME, SOURCE, TILE

# Two intact rectangular ends of the narrow building spanning Éginhard.
# The shared block also contains earlier edits near the church. Match the
# four original faces in the final data by value, not by their array offset.
ORIGINAL = (502, 503, 506, 507)
DIGEST = "44478a4b9d6df7c947c7396218fb65fae7f5e5d7f398fdc9a94f0ffb8a322c54"
BLOCK = 17449


def layers(root):
    header = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([a-z]+\.ikh)"', header.split("districtFiles{")[1].split("};")[0]
    )
    if "passages.ikh" in order:
        return order[: order.index("passages.ikh")]
    # The model can also be inspected before registering the new files.
    for name in ("sens.ikh", "miron.ikh", "morland.ikh", "village.ikh", "asnier.ikh"):
        if name not in order and (root / name).is_file():
            order.append(name)
    return order


def open_ends(root, patch, soffit):
    raw = next(
        m
        for i, _, _, _, _, m in nearby(
            root, (5278, 360, 5289, 368), include_relief=False
        )
        if i == BLOCK
    )
    source = raw[list(ORIGINAL)]
    if hashlib.sha256(source).hexdigest() != DIGEST:
        raise ValueError("Éginhard walls differ from the original Paris mesh")
    current = patch.building(BLOCK)
    indices = []
    for face in source:
        hits = np.flatnonzero(np.all(current == face, axis=1))
        if len(hits) != 1:
            raise ValueError("A prior district has already changed a passage end")
        indices.append(int(hits[0]))
    # Crop the bases below the new soffit. Preserve the top positions, UVs,
    # roof and both party walls. The replacement jambs fill only the reveals.
    m = current.copy()
    ends = m[indices]
    for j in (0, 2):
        wall = ends[j : j + 2]
        low, high = wall["p"][:, :, 1].min(), wall["p"][:, :, 1].max()
        uv = wall["uv"][:, :, 1]
        mask = wall["p"][:, :, 1] == low
        uv[mask] = np.interp(soffit, [low, high], [uv.min(), uv.max()])
        wall["p"][:, :, 1][mask] = soffit
    m[indices] = ends
    if not np.array_equal(
        np.flatnonzero(np.any(m != current, axis=1)), np.sort(indices)
    ):
        raise ValueError("Unexpected change outside the passage")
    patch.rebuild_structure(BLOCK, m)
    print(
        f"Éginhard: four original faces {indices} shortened in {BLOCK}, {len(m) - 4} unchanged"
    )
    return FRAME.local(source[[2, 0], :2]["p"][:, :, ::2])


class Lane:
    """Replace only the plain surface inside the two façades and the bend."""

    def __init__(self, h):
        self.h = h
        self.extent = sh.Polygon(
            [
                (-0.18, -2.16),
                (25.69, -2.18),
                (26.16, -2.60),
                (26.63, -13.21),
                (30.13, -13.21),
                (29.74, -2.14),
                (34.21, -2.08),
                (34.03, 1.15),
                (23.94, 1.14),
                (12.87, 1.09),
                (-0.18, 1.21),
            ]
        )
        self.gutter = sh.LineString(
            [(-0.18, -0.46), (28.04, -0.46), (28.38, -13.21)]
        ).buffer(0.125, cap_style="flat", join_style="mitre")
        self.drain = sh.box(27.29, -0.89, 27.90, -0.20)
        guides = [
            self.extent.boundary,
            self.extent.buffer(-0.43, join_style="mitre").boundary,
            self.gutter.boundary,
            self.drain.boundary,
        ]
        for x in (0.47, 4.0, 9.1, 13.0, 18.0, 23.5, 27.7, 30.8, 33.5):
            guides.append(
                sh.LineString([(x, -2.15), (x, 1.21)]).intersection(self.extent)
            )
        for z in (-12.7, -8.5, -4.5):
            guides.append(sh.LineString([(26, z), (31, z)]).intersection(self.extent))
        self.edges = sh.union_all(guides)

    def profile(self, coords, initial):
        h = self.h
        u, v = coords.T
        street = np.interp(
            u,
            [0.47, 9.1, 18.0, 27.7, 30.8],
            [h[k] for k in ("saint_paul", "passage", "garden", "bend", "fountain")],
        )
        turn = np.interp(v, [-8.5, -2.18], [h["return"], h["bend"]])
        grade = np.where(v < -2.18, turn, street)
        d = sh.distance(sh.points(coords), self.extent.boundary)
        return np.where(
            sh.contains_xy(self.extent, u, v),
            initial + np.minimum(1, d / 0.43) * (grade - initial),
            initial,
        )

    def label(self, coords, mesh):
        if np.any(mesh["tag"] != 0) or not np.all(mesh["rgb"] == [175, 170, 155]):
            raise ValueError("Refusing to overwrite an existing Éginhard surface")
        u, v = coords.mean(axis=1).T
        for shape, rgb, kind in (
            (self.extent, (145, 137, 129), 36),
            (self.gutter, (94, 90, 84), 36),
            (self.drain, (72, 70, 62), 32),
        ):
            take = sh.contains_xy(shape, u, v)
            mesh["id"][take], mesh["tag"][take], mesh["rgb"][take] = (
                kind,
                6 if kind == 36 else 0,
                rgb,
            )
            mesh["uv"][take] = coords[take]


def build(root, out, data):
    from paris_passages_detail import fountain, lane, passage

    if data["tile"] != TILE or data["sha256"] != SOURCE:
        raise ValueError("Unexpected Saint-Paul reference")
    patch = Overlay(root, after=layers(root))
    h = {k: v["height"] for k, v in data["sections"].items()}
    top = round(h["saint_paul"] + 3.68, 3)
    ends = open_ends(root, patch, top)
    recut(root, patch, Lane(h), FRAME.local, FRAME.world, "Éginhard")
    if patch.recut != {2233}:
        raise ValueError(f"Unexpected terrain at Éginhard {patch.recut}")
    g = Mesh(FRAME.world)
    passage(g, ends, h, top)
    fountain(g, h)
    lane(g, h)
    triangles = np.concatenate([m["p"] for _, _, m in g.emit()])
    order = np.lexsort(np.moveaxis(triangles, 2, 0), axis=-1)
    ordered = np.take_along_axis(triangles, order[..., None], axis=1).reshape(-1, 9)
    if len(np.unique(ordered, axis=0)) != len(triangles):
        raise ValueError("Duplicate faces at Éginhard")
    patch.add(g)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--out", type=Path)
    cli.add_argument("--survey", type=Path, default=DATA)
    opt = cli.parse_args()
    build(
        opt.source,
        opt.out or opt.source / "passages.ikh",
        json.loads(opt.survey.read_text()),
    )
