"""Append the two townhouses and the market frontage after maraisrues.ikh.

The passages are actual holes in layer 1. There are no exceptions to collision
or renderer rules for the automated route. See docs/v80/maraisnord.md.
"""

import argparse
import json
import re
from pathlib import Path

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import Mesh
from paris_maraisnord_survey import BEDS, DATA, FRAMES, WALLACE

# A neighbouring roof shares vertices with both museums. Only remove triangles
# whose *three* corners belong to the old shell, never by centre of gravity.
SHELLS = {
    "sale": (
        (-11.85, -22.4, 30.75, 31.9),
        {7591: 24, 14363: 510, 14364: 12, 21389: 24, 24975: 8, 28561: 24, 32145: 8},
    ),
    "carnavalet": (
        (-34.5, -63.7, 23.1, 15.9),
        {7593: 12, 14365: 697, 14366: 283},
    ),
    "bretagne": ((1.48, -0.4, 30.1, 6.37), {14360: 2, 14361: 70}),
}


def remove_generic(root, patch, name, frame):
    box, expected = SHELLS[name]
    shape = sh.box(*box)
    found = {}
    for i, layer, detail, size, _, mesh in nearby(
        root, sh.transform(shape, frame.world).bounds
    ):
        if i not in expected:
            continue
        if i in patch.structures:
            mesh = patch.building(i)
        elif i in patch.claimed:
            raise ValueError(f"{name} shared accessory {i} has changed")
        if layer == 2 and np.any(mesh["id"] == 7):
            raise ValueError(f"{name} would alter street lamp block {i}")
        uv = frame.local(mesh["p"][:, :, ::2])
        inside = sh.contains_xy(shape, *uv.transpose(2, 0, 1)).all(axis=1)
        found[i] = int(inside.sum())
        if i in patch.structures:
            patch.rebuild_structure(i, mesh[~inside])
        else:
            patch.replace(i, len(mesh), size, layer, detail, mesh[~inside])
    if found != expected:
        raise ValueError(f"{name} shell mismatch {found}")
    print(
        f"{name}: removed {sum(found.values())} generic triangles from {len(found)} shared blocks"
    )


STONE = (36, (181, 169, 148), 6)
GRAVEL = (36, (177, 161, 130), 5)
GRASS = (31, (110, 142, 64), 22)
EDGE = (36, (202, 189, 166), 0)


class Courtyards:
    """Replace materials on the continuous ground. Preserve the outside rim."""

    def __init__(self, name, heights):
        self.sale = name == "sale"
        self.h = heights
        if self.sale:
            self.extent = sh.box(-11.65, -44, 27.8, 30.5)
            self.zones = [
                (sh.box(-11.6, -1.5, 12.35, 29.7), STONE),
                (sh.box(-11.6, -44, 27.8, -16), GRAVEL),
                (sh.box(-7.2, -44, 24.7, -25.3), GRASS),
            ]
        else:
            self.extent = sh.box(-34, -55.5, 17.4, 14.8)
            self.zones = [(self.extent, STONE), (sh.box(-30, -54, 15, -20.5), GRAVEL)]
            for u, half, _ in BEDS:
                for v in (-46.0, -28.15):
                    self.bed(u, v, half, 5.4)
            self.zones.append((sh.Point(*WALLACE).buffer(0.94, quad_segs=4), STONE))

        self.edges = sh.union_all(
            [self.extent.boundary, self.extent.buffer(-1.5).boundary]
            + [area.boundary for area, _ in self.zones]
        )

    def bed(self, x, z, w, d):
        edge = sh.box(x - w, z - d, x + w, z + d)
        self.zones += [(edge, EDGE), (edge.buffer(-0.19), GRASS)]

    def profile(self, coords, initial):
        u, v = coords.T
        active = sh.contains_xy(self.extent, u, v)
        fade = np.clip(
            sh.distance(sh.points(coords), self.extent.boundary) / 1.5, 0.0, 1.0
        )
        if self.sale:
            target = np.interp(
                v,
                [-30, -18, 1, 5, 28],
                [
                    self.h["garden"],
                    self.h["garden"],
                    self.h["court"] + 0.13,
                    self.h["court"],
                    self.h["entry"],
                ],
            )
        else:
            # Join the higher garden to the paved entrance. The north gallery
            # has a lower service floor, outside both courtyards.
            side = np.clip((-u + 1) / 13.0, 0.0, 1.0)
            target = np.interp(
                v,
                [-22, -9, 3, 15],
                [
                    self.h["north_garden"],
                    self.h["court"] + 0.16,
                    self.h["court"],
                    self.h["entry"] - 0.13,
                ],
            )
            target += side * np.interp(
                v,
                [-22, 0],
                [
                    self.h["south_garden"] - self.h["north_garden"],
                    self.h["south_court"] - self.h["court"],
                ],
            )
            # The LiDAR returns here are paving, not points on the fountain.
            dist = np.hypot(u - WALLACE[0], v - WALLACE[1])
            target += np.clip((5.0 - dist) / 4.0, 0, 1) * (self.h["fountain"] - target)
        return np.where(active, initial + (target - initial) * fade, initial)

    def label(self, uv, mesh):
        for shape, mat in self.zones:
            mask = sh.contains_xy(shape, *uv.mean(1).T)
            mesh["id"][mask] = mat[0]
            mesh["rgb"][mask] = mat[1]
            mesh["tag"][mask] = mat[2]
            mesh["uv"][mask] = uv[mask]


def packed_world(frame):
    # The origin parallel runs through rue de Sévigné. A rotation followed by
    # its inverse must preserve the exact zero at the tile seam.
    def convert(points):
        q = frame.world(points)
        return np.where(abs(q) < 1.0e-10, 0.0, q)

    return convert


def build(root, patch, data, output):
    from paris_marais_hotels import carnavalet, sale
    from paris_marais_marche import marche

    for name, draw in (
        ("sale", sale),
        ("carnavalet", carnavalet),
        ("bretagne", marche),
    ):
        f = Frame(*FRAMES[name])
        h = {key: value["height"] for key, value in data[name].items()}
        remove_generic(root, patch, name, f)
        if name != "bretagne":
            recut(
                root,
                patch,
                Courtyards(name, h),
                f.local,
                packed_world(f),
                name,
                materials=(5, 31, 36),
            )
        g = Mesh(f.world)
        draw(g, h)
        patch.add(g)
    patch.save(output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--survey", type=Path, default=DATA)
    cli.add_argument("--out", type=Path)
    opt = cli.parse_args()
    spec = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([a-z]+\.ikh)"', spec.split("districtFiles{")[1].split("};")[0]
    )
    names = names[: names.index("maraisrues.ikh") + 1]
    build(
        opt.source,
        Overlay(opt.source, after=names),
        json.loads(opt.survey.read_text()),
        opt.out or opt.source / "maraisnord.ikh",
    )
