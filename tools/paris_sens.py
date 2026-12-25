"""Reconstruct the hôtel de Sens and its garden over maraisnord.ikh."""

import argparse
import hashlib
import json
import re
from pathlib import Path

import numpy as np
import shapely as sh
from paris_architecture import ROOT
from paris_halles import Overlay, nearby
from paris_halles_mesh import Mesh
from paris_sens_survey import DATA, DIGEST, FRAME, OSM_DIGEST, TILE

# Original uncompressed source vertices. Half-open triangle ranges in each
# block, selected by the w55541122 outline, not the district bounding box.
SHELL = {
    17394: (
        "22aed79cde339fd1e6bcc6698fe03a95d4873e44035bf84d2cc74fce87aaf3cb",
        ((82, 132), (687, 1061)),
    ),
    7474: (
        "51a433d9c0f6cef61ad6e77689a091e2cd8c1f16160480a7324c85f92dd91867",
        ((72, 84),),
    ),
    21282: (
        "78d0fb4c383576e746bb9a00299ceeba2b8ce878f87add1f633a77237250b6a6",
        ((4, 20), (24, 40), (44, 60)),
    ),
    24868: (
        "391d49a95f1406d1c7630d09e7c8cc7a33a1ba65c56fa4eedf767b79ae6cee3b",
        ((4, 20),),
    ),
    28453: (
        "01622970e63d77751fa8f1efcf5b5bd89a46d4882739d291538520c9a79ce6f5",
        ((4, 20), (24, 40), (44, 60)),
    ),
    32038: (
        "b27d512194ee7a7ecdc2778c2ead57d88b7d099d56c8e726e98cb779420779d2",
        ((4, 20),),
    ),
}


def previous():
    header = (ROOT.parents[1] / "src/metro.hpp").read_text()
    files = re.findall(
        r'"([a-z]+\.ikh)"', header.split("districtFiles{")[1].split("};")[0]
    )
    return files[: files.index("maraisnord.ikh") + 1]


def remove_shell(root, patch, outline):
    # The balconies project ~0.8 m from the wall. Audit both provenance
    # and spatial extent before retaining all other vertices byte for byte.
    region = sh.Polygon(outline).buffer(0.88)
    seen = set()
    for i, layer, detail, size, _, mesh in nearby(root, (5031, 387, 5081, 434)):
        if i not in SHELL:
            continue
        digest, spans = SHELL[i]
        if i in patch.claimed or hashlib.sha256(mesh).hexdigest() != digest:
            raise ValueError(f"Unexpected Sens source block {i}")
        u, v = FRAME.local(mesh["p"][:, :, ::2]).mean(axis=1).T
        selection = sh.intersects_xy(region, u, v)
        mask = np.zeros(len(mesh), bool)
        for start, end in spans:
            mask[start:end] = True
        if not np.array_equal(selection, mask):
            raise ValueError(f"Removal would affect another building at {i}")
        patch.replace(i, len(mesh), size, layer, detail, mesh[~mask])
        seen.add(i)
    if seen != SHELL.keys():
        raise ValueError(f"Missing sources {SHELL.keys() - seen}")


def append(patch, builders):
    # Keep permanent structures and actual openings separate from small
    # joinery and foliage. Spatially bisect within the same level of detail.
    parts = [part for g in builders for part in g.emit()]
    if not 0 < len(parts) <= 16 or patch.empty:
        raise ValueError("Invalid group count")
    points = np.concatenate([mesh["p"] for _, _, mesh in parts])
    indices = np.lexsort(np.moveaxis(points, 2, 0), axis=-1)
    faces = np.take_along_axis(points, indices[..., None], axis=1).reshape(-1, 9)
    unique, counts = np.unique(faces, axis=0, return_counts=True)
    if np.max(counts) > 1:
        raise ValueError(f"Duplicate Sens faces {unique[counts > 1][:4]}")
    while len(parts) < 16:
        i = max(range(len(parts)), key=lambda j: len(parts[j][2]))
        layer, detail, mesh = parts.pop(i)
        p = mesh["p"].mean(axis=1)
        order = np.argsort(p[:, np.argmax(np.ptp(p, axis=0))], kind="stable")
        for chunk in np.array_split(order, 2):
            parts.append((layer, detail, mesh[chunk]))
    for layer, detail, mesh in parts:
        if len(mesh) > 7000:
            raise ValueError(f"Oversized Sens group {len(mesh)}")
        patch.replace(patch.next, 0, 0, layer, detail, mesh)
        patch.next += 1
    print(f"{len(parts)} groups, {len(points)} faces, next {patch.next}")


def build(root, output):
    from paris_sens_ground import Grounds, garden
    from paris_sens_hotel import hotel
    from paris_sens_porch import porch

    data = json.loads(DATA.read_text())
    if (
        data["tile"] != TILE
        or data["sha256"] != DIGEST
        or data["osm"]["sha256"] != OSM_DIGEST
    ):
        raise ValueError("Unexpected source survey")
    patch = Overlay(root, after=previous())
    if patch.base != 52764:
        raise ValueError("Check preceding Paris districts")
    remove_shell(root, patch, data["osm"]["ways"]["w55541122"])
    ground = Grounds(data)
    ground.retile(root, patch)
    builders = []
    for builder in (porch, hotel, garden):
        g = Mesh(FRAME.world)
        builder(g, ground)
        builders.append(g)
    append(patch, builders)
    patch.save(output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--output", type=Path, default=ROOT / "sens.ikh")
    build(ROOT, cli.parse_args().output)
