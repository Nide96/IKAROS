"""Rebuild Beaubourg with the packaged survey and the unchanged Paris archives.

By default the two replacement meshes, the district overlay and the triangle
counts go to assets/paris. --output can point to an empty staging directory.
"""

import argparse
import gzip
import json
import struct
from pathlib import Path

import numpy as np
import shapely as sh
from paris_architecture import ROOT, VERTEX
from paris_beaubourg_frame import BOUNDS, centre, merri
from paris_halles import Overlay, nearby, retile
from paris_industrial import Industrial
from paris_merri import church
from paris_piazza import Piazza, studio
from paris_pompidou import model
from paris_stravinsky import fountain, ircam


def controls():
    return json.loads(
        gzip.decompress(
            Path(__file__).with_name("paris_beaubourg.json.gz").read_bytes()
        )
    )


def update_manifest(root, out, lods):
    records = json.loads((root / "monuments.json").read_text())
    if (
        len(records) != 33
        or records[0]["name"] != "centre-pompidou"
        or records[0]["bounds_xzwh_m"] != [4532, -463, 117, 181]
    ):
        raise ValueError("Unexpected landmark projection")
    records[0].update(near=len(lods[0]) // 3, far=len(lods[1]) // 3)
    (out / "monuments.json").write_text(
        json.dumps(records, indent=2, ensure_ascii=False) + "\n"
    )


def resident(root, out, lods):
    """Replace only the first near and first far mesh. Retain the sky bytes."""
    data = memoryview(gzip.decompress((root / "seine.ikp").read_bytes()))
    magic, n, count = struct.unpack_from("<4sII", data)
    if magic != b"IKP2" or n != 33:
        raise ValueError("Unexpected IKP2")
    head = 12 + 16 * n
    blocks = np.frombuffer(data, "<u4", 4 * n, 12).reshape(n, 4)
    if (
        blocks[:, 3].sum() != count
        or len(data) != head + 24 * (count + int(blocks[:, 0].sum())) + 2048 * 512 * 3
    ):
        raise ValueError("Truncated IKP2")
    far, near = map(int, blocks[0, [0, 3]])
    for start, length in ((0, near), (count, far)):
        v = np.frombuffer(data, VERTEX, length, head + 24 * start)
        if (
            not np.isin(v["tag"], [1, 34, 67, 100]).all()
            or np.linalg.norm(v["p"][:, ::2].mean(0) - centre.center) > 100
        ):
            raise ValueError("Unexpected landmark order")
    first, last = map(len, lods)
    tmp = out / "seine.ikp.tmp"
    with (
        tmp.open("wb") as file,
        gzip.GzipFile("seine.ikp", "wb", compresslevel=5, fileobj=file, mtime=0) as f,
    ):
        f.write(
            struct.pack(
                "<4s6I", magic, n, count + first - near, last, first, first, first
            )
        )
        f.write(data[28:head])
        f.write(lods[0].tobytes())
        f.write(data[head + 24 * near : head + 24 * count])
        f.write(lods[1].tobytes())
        f.write(data[head + 24 * (count + far) :])
    tmp.replace(out / "seine.ikp")
    update_manifest(root, out, lods)
    print(f"Centre Pompidou: {first // 3} / {last // 3} resident triangles")


def reconstruct(source, output, survey):
    output.mkdir(parents=True, exist_ok=True)
    patch = Overlay(source, after="halles.ikh")
    plots = [sh.from_wkt(w) for w in survey["buildings"].values()]
    union = sh.union_all(plots + [p.simplify(0.33) for p in plots])
    walls = union.buffer(0.16)
    balconies = union.buffer(1.25)
    sh.prepare(walls)
    sh.prepare(balconies)
    district = Piazza(survey["piazza"])
    tiles = []
    for index, layer, detail, size, bounds, mesh in nearby(source, BOUNDS):
        if layer == 0:
            kept = district.cut(mesh)
            if kept is not None:
                tiles.append((index, len(mesh), size, bounds, kept))
            continue
        if layer == 3:
            kept = district.replant(mesh)
        else:
            x, _, z = mesh["p"].astype(float).mean(axis=1).T
            remove = sh.contains_xy(walls, x, z)
            if layer == 2:
                remove |= np.isin(mesh["id"][:, 0], (8, 24)) & sh.contains_xy(
                    balconies, x, z
                )
                remove &= np.isin(mesh["id"][:, 0], (0, 8, 24))
            if not np.any(remove):
                continue
            kept = mesh[~remove]
        if kept is not None:
            patch.replace(index, len(mesh), size, layer, detail, kept)
    print("Piazza et atelier")
    floors = Industrial(centre.world)
    district.floors(floors)
    retile(floors, tiles, patch)
    g = Industrial(centre.world)
    district.furniture(g)
    studio(g, survey["studio"])
    patch.add(g)
    print("Chenille et galeries")
    lods, detail = model(survey["museum"])
    patch.add(detail)
    print("Place Igor-Stravinsky")
    g = Industrial(merri.world)
    fountain(g, survey)
    ircam(g, survey["buildings"])
    patch.add(g)
    print("Saint-Merri")
    g = Industrial(merri.world)
    church(g, survey)
    patch.add(g)
    patch.save(output / "beaubourg.ikh")
    resident(source, output, lods)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    reconstruct(args.root, args.output or args.root, controls())
