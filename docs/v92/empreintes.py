import json
import re
import struct
import sys
import zlib
from pathlib import Path

import numpy as np
from paris_halles import ROOT, VERTEX, nearby

# Track triangles actually replaced in each intervention. Keep cache only for blocks modified later.
folder = Path(sys.argv[1])
layers = re.findall(
    r'"([a-z]+\.ikh)"',
    Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
)


def rows(n):
    with open(ROOT / n, "rb") as f:
        h, _base, c = struct.unpack("<4sII", f.read(12))
        assert h == b"IKH1"
        for r in struct.iter_unpack("<7I6f", f.read(c * 52)):
            yield r, f.read(r[6])


later = {r[0] for n in layers for r, _ in rows(n) if r[1]}
previous = {}


def asmesh(m, l):
    if l == 3:
        return m, m.view("V36").ravel()
    return m, m.view("V72").ravel()


for i, l, di, s, b, m in nearby(ROOT, (-9000, -9000, 11000, 9100)):
    if i in later:
        previous[i] = asmesh(m, l)


def diff(r, raw):
    i, old, _prior, kind, _, count, _packed, *_ = r
    l = kind % 256
    m, keys = asmesh(
        np.frombuffer(zlib.decompress(raw), "<f4" if l == 3 else VERTEX).reshape(
            count, -1
        ),
        l,
    )
    if old:
        _pm, pk = previous[i]
        assert len(pk) == old
        # Skip triangles kept from the preceding block in any order.
        eq = (
            np.isin(keys, pk, kind="sort")
            if keys.dtype == pk.dtype
            else np.zeros(len(m), bool)
        )
    else:
        eq = np.zeros(len(m), bool)
    if i in later:
        previous[i] = (m, keys)
    if l == 3:
        q = m[~eq][:, ::2][:, :2]
    else:
        q = m["p"][~eq][:, :, ::2].mean(1)
    return np.floor(q / 12).astype(int)


out = {}
for n in layers:
    coords = set()
    for r, raw in rows(n):
        a = diff(r, raw)
        if len(a):
            coords.update(np.unique(a[:, 0] * 10000 + a[:, 1]).tolist())
    out[n[:-4]] = sorted(coords)
    print(n, len(coords), flush=True)
(folder / "cover.json").write_text(json.dumps(out, separators=(",", ":")))
