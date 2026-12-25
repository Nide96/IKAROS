"""Repack the two Saint-Antoine monuments after hallespie.ikh."""

import argparse
import hashlib
import json
import re
import zlib
from pathlib import Path

import numpy as np
from paris_architecture import ROOT, VERTEX
from paris_halles import Overlay, encode, nearby
from paris_halles_mesh import Mesh
from paris_maraissud_survey import CHURCH, COURT, DATA, DIGEST, GARDEN, TILE

# The source sorts ground walls and roof triangles separately. A selection
# by bounding rectangle would also delete neighbouring party walls and
# the whole school around the apse. These half-open face spans refer to
# the *uncompressed* last revision of each block, checked before removal.
CUTS = {
    # Saint-Paul, two pieces of the same parcel, plus its generic balconies.
    17422: ("d33772f2a94e2402", ((486, 536), (3170, 4136))),
    17449: ("dac0dd6afce1184c", ((971, 1007), (5989, 6408))),
    7535: ("eef1ca54a80ddaa7", ((247, 259),)),
    21394: ("f37b691ec3bfae5b", ((28, 34), (62, 68), (96, 102))),
    24980: ("2ce87e3d782f99b7", ((28, 34),)),
    28566: ("1e8fe25688a1e3bd", ((29, 35), (63, 69), (98, 104))),
    32150: ("b83e51a301a5ab35", ((28, 34),)),
    # Orangery, then court, gate, main residence and its west annex.
    17477: ("f3d453a8d08c7766", ((114, 128), (437, 459))),
    17478: ("384c18d6b729c38c", ((219, 267), (794, 866))),
    7655: ("94cb4ef357d4eced", ((118, 130),)),
    7656: ("86985e0a62eb6baa", ((144, 156),)),
    21449: ("ed3a516d531598f0", ((13, 31), (67, 85), (121, 139))),
    25035: ("5ccf88b0cf82e1f3", ((13, 31),)),
    28621: ("2071136b6fbd6c2f", ((12, 30), (64, 82), (115, 133))),
    32205: ("4b8e6376eaea1f38", ((13, 31),)),
}


def previous():
    header = (ROOT.parents[1] / "src/metro.hpp").read_text()
    files = re.findall(
        r'"([a-z]+\.ikh)"', header.split("districtFiles{")[1].split("};")[0]
    )
    return files[: files.index("hallespie.ikh") + 1]


def remove_shells(root, patch):
    touched = set()
    for i, layer, detail, size, _, mesh in nearby(root, (5210, 218, 5475, 335)):
        if i not in CUTS:
            continue
        if i in patch.structures:
            mesh = patch.building(i)
        if i in patch.accessories:
            path, offset, n, size, _, detail = patch.accessories[i]
            with path.open("rb") as f:
                f.seek(offset)
                mesh = np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(
                    n, 3
                )
        prefix, spans = CUTS[i]
        if not hashlib.sha256(mesh).hexdigest().startswith(prefix):
            raise ValueError(f"Changed source mesh {i}")
        keep = np.ones(len(mesh), bool)
        for a, b in spans:
            keep[a:b] = False
        if i in patch.accessories:
            patch.records[i] = (len(mesh), size, *encode(258, detail, mesh[keep]))
        elif i in patch.structures:
            patch.rebuild_structure(i, mesh[keep])
        else:
            patch.replace(i, len(mesh), size, layer, detail, mesh[keep])
        touched.add(i)
    if touched != CUTS.keys():
        raise ValueError(f"Missing sources {CUTS.keys() - touched}")


def append_groups(patch, builders):
    # Stable count for the overlays further north. Spatial splits are made
    # within each site's material and LOD, keeping all openings permanent.
    parts = [entry for builder in builders for entry in builder.emit()]
    if not 0 < len(parts) <= 28 or patch.empty:
        raise ValueError("Unexpected group count")
    # Check the final float32 positions across all levels of detail.
    # The same triangle in two groups would flicker at close range.
    points = np.concatenate([mesh["p"] for _, _, mesh in parts])
    corners = np.lexsort(np.moveaxis(points, 2, 0), axis=-1)
    faces = np.take_along_axis(points, corners[..., None], axis=1).reshape(-1, 9)
    if len(np.unique(faces, axis=0)) != len(faces):
        raise ValueError("Duplicate Saint-Antoine faces")
    while len(parts) < 28:
        i = max(range(len(parts)), key=lambda k: len(parts[k][2]))
        layer, detail, mesh = parts.pop(i)
        p = mesh["p"].mean(axis=1)
        order = np.argsort(p[:, np.argmax(np.ptp(p, axis=0))], kind="stable")
        for chunk in np.array_split(order, 2):
            parts.append((layer, detail, mesh[chunk]))
    for layer, detail, mesh in parts:
        if len(mesh) > 7000:
            raise ValueError(f"Oversized batch {len(mesh)}")
        patch.replace(patch.next, 0, 0, layer, detail, mesh)
        patch.next += 1
    print(
        f"{len(parts)} groups, {sum(len(m) for _, _, m in parts)} faces, next {patch.next}"
    )


def build(root, output):
    from paris_maraissud_ground import Floors
    from paris_maraissud_paul import church
    from paris_maraissud_sully import court, garden

    data = json.loads(DATA.read_text())
    if data["tile"] != TILE or data["sha256"] != DIGEST:
        raise ValueError("Measurements do not match the Saint-Antoine tile")
    patch = Overlay(root, after=previous())
    remove_shells(root, patch)
    floor = Floors(data)
    floor.retile(root, patch)
    builders = []
    for frame, func in ((CHURCH, church), (COURT, court), (GARDEN, garden)):
        g = Mesh(frame.world)
        func(g, floor)
        builders.append(g)
    append_groups(patch, builders)
    patch.save(output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--output", type=Path, default=ROOT / "maraissud.ikh")
    build(ROOT, cli.parse_args().output)
