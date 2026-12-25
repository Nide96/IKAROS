"""Index the final, post-district building and accessory blocks only."""

import json
import struct
import zlib
from collections import Counter

import numpy as np
from paris_faubourg import LAYERS, VERTEX
from paris_halles import nearby

from .settings import base
from .settings import original as ROOT

index = base / "source"
files = (*LAYERS, "faubourg.ikh", "nation.ikh", "arsenal.ikh", "vincennes.ikh")


def iterate():
    with (ROOT / "metro.iks").open("rb") as f:
        n = struct.unpack("<4sI", f.read(8))[1]
    claimed = {}
    for filename in files:
        with (ROOT / filename).open("rb") as f:
            _magic, _first, count = struct.unpack("<4sII", f.read(12))
            offset = 12 + 52 * count
            for _ in range(count):
                i, _old, _prior, kind, detail, total, size, *box = struct.unpack(
                    "<7I6f", f.read(52)
                )
                if i < n or filename in ("faubourg.ikh", "vincennes.ikh"):
                    claimed[i] = (filename, offset, kind, detail, total, size, box)
                offset += size
    for i, layer, detail, size, bb, q in nearby(
        ROOT, (-6000, -6000, 12000, 6000), include_relief=False
    ):
        if layer not in (1, 2) or i in claimed:
            continue
        yield i, layer, detail, size, bb, 0, q
    for i, (name, offset, kind, detail, total, size, bb) in sorted(claimed.items()):
        if kind not in (1, 2, 257):
            continue
        with (ROOT / name).open("rb") as f:
            f.seek(offset)
            q = np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(total, 3)
        yield (
            i,
            kind % 256,
            detail,
            size,
            bb,
            2 if name == "vincennes.ikh" else 1 if name == "faubourg.ikh" else 3,
            q,
        )


def capture():
    start = 0
    table = {}
    hist = Counter()
    counts = Counter()
    groups = Counter()
    with (index / "triangles.bin").open("wb") as f:
        for i, layer, detail, size, bb, band, q in iterate():
            table[i] = [start, len(q), size, layer, detail, band, bb]
            start += len(q)
            f.write(q.tobytes())
            variants, ct = np.unique(q["id"][:, 0], return_counts=True)
            hist.update({(band, layer, int(j)): int(k) for j, k in zip(variants, ct)})
            counts[band, layer] += 1
            groups[band, layer] += len(q)
    print(start, "triangles in", len(table), "blocks")
    print(counts)
    print(groups)
    print(sorted(hist.items(), key=lambda i: -i[1])[:45])
    (index / "index.json").write_text(json.dumps(table, separators=(",", ":")))


class Blocks:
    def __init__(self):
        self.table = {
            int(k): v
            for k, v in json.loads((index / "index.json").read_bytes()).items()
        }
        self.q = np.memmap(index / "triangles.bin", dtype=VERTEX, mode="r").reshape(
            -1, 3
        )
        self.starts = np.array([v[0] for v in self.table.values()])
        self.numbers = np.array(list(self.table.keys()))
        self.xyz = self.q["p"]
        self.uv = self.xyz[:, :, [0, 2]]
        self.y = self.xyz[:, :, 1]
        self.ids = self.q["id"][:, 0]
        self.layers = np.repeat(
            np.array([v[3] for v in self.table.values()], np.uint8),
            [v[1] for v in self.table.values()],
        )
        self.bands = np.repeat(
            np.array([v[5] for v in self.table.values()], np.uint8),
            [v[1] for v in self.table.values()],
        )

    def blocks(self, indices):
        return self.numbers[np.searchsorted(self.starts, indices, side="right") - 1]

    def __getitem__(self, key):
        start, length = self.table[key][:2]
        return self.q[start : start + length]
