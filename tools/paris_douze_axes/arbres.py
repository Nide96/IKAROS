"""Re-anchor trees in the two avenue alignments within Aligre's shared grove pages."""

import csv
import struct
import zlib
from collections import defaultdict
from pathlib import Path

import numpy as np
from paris_architecture import ROOT
from paris_halles import encode, nearby

SOURCE = Path(__file__).with_suffix(".csv")
BOX = (5750, 640, 7500, 1840)


def corridors():
    for i, k, d, b, _, q in nearby(ROOT, BOX, include_relief=False):
        if k == 3 and i in {39006, 40383}:
            yield i, (len(q), b, q)
    with (ROOT / "faubourg.ikh").open("rb") as f:
        n = struct.unpack("<4sII", f.read(12))[-1]
        for i, _, _, k, d, c, b, *bbox in struct.iter_unpack("<7I6f", f.read(n * 52)):
            if k != 3 or i not in (51168, 51205, 51206, 51226, 51227, 51247, 51248):
                f.seek(b, 1)
                continue
            q = np.frombuffer(zlib.decompress(f.read(b)), "<f4").reshape(-1, 9)
            yield i, (c, b, q)


def corriger(patch):
    # Shared IDs are reused in-place, preserving every planting on the raised promenade.
    changes = defaultdict(list)
    with SOURCE.open() as f:
        for i, j, x, z, a, h, b, r in csv.reader(f):
            changes[int(i)].append(
                (int(j), float(x), float(z), float(a), float(h), float(b), float(r))
            )
    old = dict(corridors())
    moved = removed = 0
    for i, rows in changes.items():
        if i in patch.records:
            count, size, info, data = patch.records[i]
            assert struct.unpack_from("<I", info)[0] == 3
            q = np.frombuffer(zlib.decompress(data), "<f4").reshape(-1, 9)
        else:
            count, size, q = old[i]
            if i >= 50000:
                assert patch.groves[i] == ("faubourg.ikh", count, size)
            else:
                assert i not in patch.claimed
        keep = np.ones(len(q), bool)
        out = q.copy()
        for j, x, z, a, h, b, r in rows:
            if abs(x - q[j, 0]) > 0.002 or abs(z - q[j, 2]) > 0.002:
                raise ValueError(f"Unmatched tree in packet {i}, row {j}")
            if r == 0:
                keep[j] = False
                removed += 1
                continue
            out[j, :4] = (a, h, b, r)
            moved += 1
        assert np.any(keep)
        patch.records[i] = (count, size, *encode(3, 0, out[keep]))
    print(
        "Daumesnil and Montgallet",
        moved,
        "shifted trees,",
        removed,
        "cleared,",
        len(changes),
        "packets",
    )
