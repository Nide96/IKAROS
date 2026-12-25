"""Rebuild the Seine bridge layer from the distributed map and local sections.

The 56 blocks are a dedicated run of IKS3 produced by paris_pack.crossings.
Verify their uncompressed geometry before reusing IDs. The two Pont des Arts
blocks belong to the earlier Arts district and must not be changed here.
"""

import argparse
import hashlib
import re
import struct
import zlib
from pathlib import Path

import numpy as np
from paris_architecture import INDEX, ROOT, VERTEX
from paris_bridge_banks import clear_lamps, light_inventory, low_quay
from paris_bridge_rail import debilly, rouelle, senghor, viaduct
from paris_bridge_spans import iron_crossings, steel_crossings, stone_crossings
from paris_bridge_statues import invalides, tournelle
from paris_halles import Overlay, nearby, split

START, STOP = 4107, 4163
ARTS = {4130, 4131}
ORIGINAL = "c8779b03877b447a41bc8d14d4e77bcbc01e784a12f1b4e715dca2d7b728e51d"


def retire(patch, source):
    if patch.claimed.intersection(range(START, STOP)) != ARTS:
        raise ValueError("Unexpected overlap with another district")
    path = source / "metro.iks"
    f = path.open("rb")
    fingerprint = hashlib.sha256()
    try:
        magic, count, cars, atlas = struct.unpack("<4s3I", f.read(16))
        if magic != b"IKS3" or not STOP <= count <= 100000:
            raise ValueError("Expected the indexed Paris archive")
        f.seek(atlas, 1)
        for _ in range(3):
            f.seek(struct.unpack("<I", f.read(4))[0] * VERTEX.itemsize, 1)
        f.seek(cars * (36 + 288 * VERTEX.itemsize), 1)
        blocks = f.read(count * INDEX.size)
        if len(blocks) != count * INDEX.size:
            raise ValueError("Short Paris block index")
        part = 0
        for i, (layer, n, size, *_) in enumerate(INDEX.iter_unpack(blocks)):
            if i >= STOP:
                break
            if f.tell() + size > 80 * 1024**2:
                f.close()
                part += 1
                f = path.with_name(f"{path.name}.{part}").open("rb")
            if i < START:
                f.seek(size, 1)
                continue
            if layer != 1 or n > 16000 or size > 4000000:
                raise ValueError("Expected a legacy bridge sector")
            raw = zlib.decompress(f.read(size))
            if len(raw) != 3 * n * VERTEX.itemsize:
                raise ValueError("Invalid old bridge mesh")
            fingerprint.update(raw)
            if i not in ARTS:
                patch.replace(i, n, size, 1, 0, [])
    finally:
        f.close()
    if fingerprint.hexdigest() != ORIGINAL:
        raise ValueError("Legacy bridge fingerprint mismatch")


def clear_track(patch, source):
    """Only retire the six trees whose crown or trunk crosses the M5 deck."""
    sites = {
        39387: [(5777.642, 1385.248), (5774.5, 1421.5)],
        39651: [(5760.5, 1470.5)],
        40882: [(5632.134, 1609.336), (5635.294, 1612.613), (5627.859, 1604.918)],
    }
    for i, layer, detail, size, _, trees in nearby(
        source, (5580, 1350, 5800, 1670), include_relief=False
    ):
        if i not in sites:
            continue
        if layer != 3:
            raise ValueError(f"Expected tree instances in {i}")
        targets = sites.pop(i)
        delta = trees[:, None, [0, 2]] - np.asarray(targets)
        match = np.linalg.norm(delta, axis=2) < 0.002
        if not (match.sum(axis=0) == 1).all():
            raise ValueError(f"Unrecognised tree positions in {i}")
        patch.replace(i, len(trees), size, layer, detail, trees[~match.any(axis=1)])
    if sites:
        raise ValueError("Missing tree block along the viaduct")


def structures():
    yield from stone_crossings()
    yield from iron_crossings()
    yield from steel_crossings()
    for design in (tournelle, invalides, debilly, senghor, rouelle, viaduct):
        yield design()


def build(source, output, lighting=None):
    spec = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([\w-]+\.ikh)"', spec.split("districtFiles", 1)[1].split("};", 1)[0]
    )
    patch = Overlay(source, order[: order.index("ponts.ikh")])
    retire(patch, source)
    clear_track(patch, source)
    lights = light_inventory(source)
    clear_lamps(patch, source)
    # Keep neighbouring pages of each bridge close in the archive and all
    # distance-limited pages below the renderer's 7000 triangle limit.
    totals = [0, 0, 0]
    for g in structures():
        low_quay(patch, source, g)
        faces = [0, 0, 0]
        for layer, detail, mesh in g.emit():
            faces[2 if detail else layer - 1] += len(mesh)
            for section in split(mesh, 4096):
                if patch.empty:
                    index, n, size = patch.empty.pop()
                else:
                    index, n, size = patch.next, 0, 0
                    patch.next += 1
                patch.replace(index, n, size, layer, detail, section)
        totals = [a + b for a, b in zip(totals, faces)]
        print(f"{g.name:16}", *faces)
    print("far mid close", *totals)
    patch.save(output)
    if lighting is not None:
        lighting.mkdir(parents=True, exist_ok=True)
        for name, data in zip(("lamps.ikl", "hiver.ikx"), lights, strict=True):
            with (lighting / name).open("xb") as f:
                f.write(data)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument(
        "--lighting", type=Path, help="Output directory for lamps.ikl and hiver.ikx"
    )
    cli.add_argument("output", type=Path)
    opt = cli.parse_args()
    if opt.output.exists():
        cli.error("Choose a new destination")
    build(opt.source, opt.output, opt.lighting)
