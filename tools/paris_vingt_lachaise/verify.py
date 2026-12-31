"""Analytic swept volumes through the main portal and down the tree-lined walk."""

import argparse
import struct
import zlib
from pathlib import Path

import numpy as np
from paris_architecture import ROOT, VERTEX
from paris_douze_aligre.verify import boxes, unpack_trees
from paris_est68.existing import active
from paris_vingt_lachaise.build import GATE, WEST


def verify(path):
    _, layers = active()
    with path.open("rb") as f:
        magic, _, n = struct.unpack("<4sII", f.read(12))
        assert magic == b"IKH1"
        for i, _, _, kind, _, count, size, *box in struct.iter_unpack(
            "<7I6f", f.read(52 * n)
        ):
            layers[i] = (path, f.tell(), kind % 256, count, size, box)
            f.seek(size, 1)
        assert f.tell() == path.stat().st_size
    selected = []
    for src, offset, k, n, size, (x, _, z, u, _, v) in layers.values():
        if x > 7412 or u < 7278 or z > -272 or v < -371:
            continue
        with src.open("rb") as f:
            f.seek(offset)
            raw = zlib.decompress(f.read(size))
        if k == 3:
            selected.append(unpack_trees(np.frombuffer(raw, "<f4").reshape(n, 9)))
        else:
            selected.append(np.frombuffer(raw, VERTEX).reshape(n, 3)["p"])
    p = np.concatenate(selected)
    nx, nz = np.array(WEST) / np.linalg.norm(WEST)
    p[:, :, ::2] = (p[:, :, ::2] - GATE) @ np.array([[nz, nx], [-nx, nz]])
    print(len(p), "triangles (trees, terrain, architecture and detail)")
    boxes(p, (-2, 30, -4), (2, 33.6, 13), "Gate")
    # Diagonal climb along the centreline. A linear shear takes this prism
    # into an axis-aligned box before applying the triangle test.
    p[:, :, 1] += p[:, :, 2] * 0.056
    boxes(p, (-1, 30.85, -116), (1, 32.28, -4), "Promenade")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, default=ROOT / "lachaise.ikh")
    verify(parser.parse_args().input)
