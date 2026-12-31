"""Audit blum.ikh including its integration after the parish overlay."""

import hashlib
import struct
import zlib
from collections import Counter

import numpy as np
from paris_architecture import VERTEX


def check(patch, path):
    groups = Counter()
    new = []
    with path.open("rb") as f:
        magic, base, records = struct.unpack("<4sII", f.read(12))
        if magic != b"IKH1" or base < patch.base or records != len(patch.records):
            raise ValueError(f"Unexpected header in {path}")
        entries = struct.iter_unpack("<7I6f", f.read(52 * records))
        for row, (i, (n0, b0, info, payload)) in zip(
            entries, sorted(patch.records.items()), strict=True
        ):
            idx, old, prior, kind, detail, count, size, *bounds = row
            target = i if i < patch.base else i + base - patch.base
            k0, d0, c0, _, *box = struct.unpack("<4I6f", info)
            if (idx, old, prior, kind, detail, count, bounds) != (
                target,
                n0,
                b0,
                k0,
                d0,
                c0,
                box,
            ):
                raise ValueError(f"Unexpected index record {idx}")
            actual = zlib.decompress(f.read(size))
            if actual != zlib.decompress(payload):
                raise ValueError(f"Unexpected decoded data at {idx}")
            if idx < base:
                continue
            groups[kind, detail] += count
            if kind == 3:
                tree = np.frombuffer(actual, "<f4").reshape(-1, 9)
                assert len(tree) == count and count <= 512
                assert ((tree[:, 3] > 0.3) & (tree[:, 3] < 0.7)).all()
                continue
            assert kind in (1, 2) and count <= (7000 if detail else 50000)
            mesh = np.frombuffer(actual, VERTEX).reshape(count, 3)
            assert np.isfinite(mesh["p"]).all() and np.isfinite(mesh["uv"]).all()
            assert np.all(mesh["p"] >= bounds[:3]) and np.all(mesh["p"] <= bounds[3:])
            new.append(mesh)
        if f.read(1):
            raise ValueError(f"Unexpected trailing bytes in {path}")
    mesh = np.concatenate(new)
    pos = mesh["p"].astype(float)
    a, b, c = pos.transpose(1, 0, 2)
    normals = np.cross(b - a, c - a)
    assert np.min(np.linalg.norm(normals, axis=1)) > 1.0e-6
    assert np.min(np.linalg.norm(mesh["n"], axis=2)) > 124
    assert (np.einsum("ij,ij->i", normals, mesh["n"][:, 0]) > 0).all()
    order = np.lexsort(pos.transpose(2, 0, 1))
    canonical = np.take_along_axis(pos, order[:, :, None], axis=1)
    assert len(np.unique(canonical.reshape(-1, 9), axis=0)) == len(mesh)
    assert abs(pos[:, :, 1].max() - 45.53) < 0.001
    print(
        "Base", base, "matching records", records, "by layer and detail", dict(groups)
    )
    print(
        len(mesh), "new triangles, no exact duplicates, zero area or inverted normals"
    )
    print("SHA256", hashlib.sha256(path.read_bytes()).hexdigest())
