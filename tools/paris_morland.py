"""Reconstruct the Morland passage and the Pavillon de l'Arsenal street front.

Only generic IKS3 shells are eligible. Ground and neighbourhood checks use the
preceding archives in their actual order. See docs/v81/morland.md.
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
from paris_morland_survey import AXIS, DATA

# The rear party walls and old buildings flanking the central river gate
# stay where they were. The street wings stop at the two irregular returns.
MORLAND = sh.union_all(
    [
        sh.box(-44, -57, 46.1, 26.2),
        sh.box(-8.24, -1.7, 10.08, 56.9),
        sh.box(30.31, 24, 45.3, 30.30),
        sh.box(-42.88, 24, -28.55, 30.01),
    ]
)
PAVILION = sh.box(-112.77, -62.51, -88.62, -60.79)
# Exact triangle counts in the shared base blocks. Awnings are two separate
# meshes (roof and valance), as are the generic balconies and glass rails.
FRONT = {9933: 2, 12095: 2, 17452: 13, 33873: 6, 35363: 2, 36853: 6, 38341: 2}
ISLAND = {
    7600: 48,
    17453: 1715,
    17454: 3,
    17482: 250,
    21398: 12,
    24984: 4,
    28570: 12,
    32154: 4,
    33874: 30,
    33897: 6,
    35364: 10,
    35387: 2,
    36854: 30,
    36877: 6,
    38342: 10,
    38365: 2,
}


def remove_generic(root, patch, frame):
    expected = FRONT | ISLAND
    found = {}
    bounds = sh.transform(sh.union_all([PAVILION, MORLAND]), frame.world).bounds
    for i, layer, detail, size, _, mesh in nearby(root, bounds):
        if i not in expected:
            continue
        if layer not in (1, 2):
            raise ValueError(f"Unexpected Morland layer {layer} in {i}")
        if i in patch.structures:
            mesh = patch.building(i)
        elif i in patch.claimed:
            raise ValueError(f"Cannot replace a dedicated accessory in {i}")
        uv = frame.local(mesh["p"][:, :, ::2])
        shape = PAVILION if i in FRONT else MORLAND
        inside = sh.contains_xy(shape, *uv.transpose(2, 0, 1)).all(axis=1)
        if i == 17453:
            # Shared parcel lines. Leave the two neighbours' eight wall
            # triangles and six gable triangles intact. The former glass
            # block alone has its footing at 5.102 m and eaves at 30.18 m.
            u, v = uv.transpose(2, 0, 1)
            y = mesh["p"][:, :, 1].min(1)
            party = (v.min(1) > 29.6) & ((u.min(1) > 9.6) | (u.max(1) < -7.5))
            party &= (mesh["id"][:, 0] == 27) & (u.max(1) - u.min(1) < 0.34)
            party &= (abs(y - 5.102) > 0.01) & (abs(y - 30.18) > 0.03)
            if np.count_nonzero(party & inside) != 14:
                raise ValueError("Unexpected party wall at Morland")
            inside &= ~party
        if not np.isin(mesh["id"][inside], (0, 8, 10, 15, 16, 24, 27, 28)).all():
            raise ValueError(f"Unexpected material in the generic shell {i}")
        found[i] = int(inside.sum())
        if i in patch.structures:
            patch.rebuild_structure(i, mesh[~inside])
        else:
            patch.replace(i, len(mesh), size, layer, detail, mesh[~inside])
    if found != expected:
        raise ValueError(f"Changed generic shell {found}")
    print(
        f"Morland and Pavillon: {sum(found.values())} faces in {len(found)} shared blocks"
    )


STONE = (36, (182, 170, 150), 6)
GRIT = (36, (189, 176, 150), 5)
RIM = (36, (201, 188, 165), 0)
LAWN = (31, (99, 138, 64), 22)
# Tree islands are sketches of the crown clusters. The two diagonal paths
# through the northern garden and the little court to the west stay open.
PLOTS = [
    [
        (-20.2, -44.7),
        (-15.9, -46.8),
        (-9.7, -40.4),
        (-10.2, -37.4),
        (-17.7, -32.7),
        (-20.4, -34.9),
    ],
    [(-12.4, -46.7), (-5.1, -46.7), (-7.3, -42.2)],
    [(1.9, -46.7), (12.3, -46.7), (3.1, -39.2), (-1.6, -40.2)],
    [(14.7, -46.2), (21.6, -46.8), (21.8, -32.3), (6.1, -32.2), (4.5, -35.9)],
    [(-15.1, -32.1), (-9.7, -35.1), (-6.9, -31.9)],
    [(-27.6, 4.7), (-13.1, 4.7), (-13.3, 9.3), (-24.4, 15.2), (-27.4, 14.7)],
    [(-27.7, 21.2), (-14.6, 14.5), (-13.5, 26.8), (-27.7, 26.5)],
]


def island(points):
    return sh.Polygon(points).buffer(-0.64).buffer(0.64, quad_segs=4)


class Courts:
    def __init__(self, h):
        self.h = h
        self.extent = sh.union_all(
            [sh.box(-29.6, -58.6, 31.7, 28.1), sh.box(-7.95, 14.5, 9.7, 55.8)]
        )
        self.zones = [(self.extent, STONE), (sh.box(-21.8, -47.7, 22.8, -30.4), GRIT)]
        self.gardens = [island(points) for points in PLOTS]
        for bed in self.gardens:
            self.zones.extend([(bed, RIM), (bed.buffer(-0.19), LAWN)])
        # Keep a continuous surface on both sides of each 128-metre seam.
        apron = self.extent.buffer(-1.6)
        self.edges = sh.union_all(
            [apron.boundary]
            + [shape.boundary for shape, _ in self.zones]
            + [
                sh.LineString([(-32, z), (34, z)]).intersection(apron)
                for z in (-48.3, -23.2, 1.2, 25.7, 36.0, 52.0)
            ]
        )

    def level(self, v):
        h = self.h
        return np.interp(
            v,
            [-57.0, -48.3, -23.2, 1.2, 25.7, 52.0],
            [
                h["entrance"],
                h["garden"],
                h["garden"],
                h["court"],
                h["court"],
                h["gate"],
            ],
        )

    def profile(self, coords, initial):
        inside = sh.contains_xy(self.extent, *coords.T)
        fade = np.clip(
            sh.distance(sh.points(coords), self.extent.boundary) / 1.6, 0.0, 1.0
        )
        return np.where(
            inside, initial + (self.level(coords[:, 1]) - initial) * fade, initial
        )

    def label(self, uv, mesh):
        for shape, mat in self.zones:
            inside = sh.contains_xy(shape, *uv.mean(1).T)
            mesh["id"][inside] = mat[0]
            mesh["rgb"][inside] = mat[1]
            mesh["tag"][inside] = mat[2]
            mesh["uv"][inside] = uv[inside]


def preceding(root):
    reader = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([a-z]+\.ikh)"', reader.split("districtFiles{")[1].split("};")[0]
    )
    names = names[: names.index("maraisnord.ikh") + 1]
    for name in ("sens.ikh", "miron.ikh"):
        if (root / name).is_file():
            names.append(name)
    return names


def build(root, data, out):
    from paris_morland_architecture import build_island, pavilion

    frame = Frame(*AXIS)
    patch = Overlay(root, after=preceding(root))
    h = {key: item["height"] for key, item in data["heights"].items()}
    remove_generic(root, patch, frame)
    courts = Courts(h)
    recut(root, patch, courts, frame.local, frame.world, "Morland", materials=(5, 20))
    g = Mesh(frame.world)
    build_island(g, h, courts)
    patch.add(g)
    g = Mesh(frame.world)
    pavilion(g, h)
    patch.add(g)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--survey", type=Path, default=DATA)
    cli.add_argument("--out", type=Path)
    opt = cli.parse_args()
    build(
        opt.source,
        json.loads(opt.survey.read_text()),
        opt.out or opt.source / "morland.ikh",
    )
