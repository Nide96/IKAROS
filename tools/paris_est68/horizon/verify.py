"""Mirror paris_assets.cpp on all dry edges incident on a new tile."""

import hashlib
import sys
from collections import Counter

import numpy as np
from old import X0, X1, D, selected
from paris_est68 import check as schema


def edges(q):
    p = q["p"].astype(float)
    a = p.reshape(-1, 3)
    b = np.roll(p, -1, axis=1).reshape(-1, 3)
    mask = (a[:, 1] > 0) & (b[:, 1] > 0)
    x = (a[:, 0] == b[:, 0]) & (a[:, 0] >= X0) & (a[:, 0] < X1) & (a[:, 0] % 128 == 0)
    z = (a[:, 2] == b[:, 2]) & (abs(a[:, 2]) < 4096) & (a[:, 2] % 128 == 0)
    take = mask & (x | z)
    for u, v in zip(a[take], b[take]):
        yield tuple(sorted((tuple(u), tuple(v))))


def check(name):
    path = D / name
    schema.EAST = X1
    blocks = list(schema.load(path, 55324))
    pair = Counter()
    for k, q in blocks:
        if k == 0:
            pair.update(edges(q))
    for k, q in selected():
        if k:
            continue
        for edge in edges(q):
            a, c = edge
            west = min(a[0], c[0])
            on0 = a[0] == c[0] and (
                (a[0] == 6144 and abs((a[2] + c[2]) / 2) > 2304)
                or (
                    a[0] == 8704
                    and ((a[2] + c[2]) / 2 < -1024 or (a[2] + c[2]) / 2 > 1792)
                )
            )
            on1 = a[2] == c[2] and (
                (abs(a[2]) == 2304 and 6144 <= west < 8704)
                or (a[2] in (-1024, 1792) and west >= 8704)
            )
            if on0 or on1:
                pair[edge] += 1
    bad = [e for e, n in pair.items() if n != 2]
    print("Non-matching edges", len(bad), "total", len(pair))
    assert not bad, bad[:4]
    print(
        "Groups",
        Counter(k for k, q in blocks),
        "Faces",
        {k: sum(len(q) for l, q in blocks if l == k) for k in (0, 1)},
    )
    print(
        "File",
        str(path),
        path.stat().st_size,
        hashlib.sha256(path.read_bytes()).hexdigest(),
    )


if __name__ == "__main__":
    check(sys.argv[1])
