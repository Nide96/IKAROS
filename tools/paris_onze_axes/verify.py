"""Audit the packed overlay, optionally rebased after the landmark overlays."""

import csv
import hashlib
import struct
import sys
import zlib
from collections import Counter
from pathlib import Path

import numpy as np
from paris_architecture import VERTEX


def load(file):
    with file.open("rb") as f:
        magic, base, num = struct.unpack("<4sII", f.read(12))
        assert magic == b"IKH1" and 1 <= num <= 2048
        print("base", base, "total blocks", num)
        for i, row in enumerate(struct.iter_unpack("<7I6f", f.read(52 * num)), base):
            idx, old, prior, k, d, n, size, *box = row
            assert idx == i and old == prior == 0 and k == 2 and 32 <= d <= 300
            assert 0 < n <= 7000 and 0 < size <= 4000000
            q = np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(n, 3)
            assert np.isfinite(q["p"]).all() and np.isfinite(q["uv"]).all()
            assert np.min(np.linalg.norm(q["n"].astype(float), axis=2)) > 124
            assert np.all(q["p"] >= box[:3]) and np.all(q["p"] <= box[3:])
            yield q
        assert not f.read(1)


def verify(file, folder):
    rows = np.concatenate(list(load(file)))
    print("triangles", len(rows), "bytes", file.stat().st_size)
    a, b, c = rows["p"].astype(float).transpose(1, 0, 2)
    cross = np.cross(b - a, c - a)
    area = np.linalg.norm(cross, axis=1)
    print(
        "zero-area faces",
        np.sum(area < 1e-8),
        "flipped normals",
        np.sum((cross * rows["n"][:, 0]).sum(axis=1) <= 0),
    )
    assert np.all(area > 1e-8) and np.all((cross * rows["n"][:, 0]).sum(axis=1) > 0)
    shops = list(csv.DictReader((folder / "shops.csv").open()))
    assert len(shops) == len({r["osm"] for r in shops})
    print("streets", len({r["street"] for r in shops}), "shops", len(shops))
    print(
        "display tags",
        Counter((rows[rows["id"][:, 0] == 45]["tag"][:, 0] / 8).astype(int).tolist()),
    )
    print("hash of payloads", hashlib.sha256(rows.tobytes()).hexdigest())


if __name__ == "__main__":
    verify(*map(Path, sys.argv[1:]))
