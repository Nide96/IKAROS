"""Static clearance check on the packed route, including the three city tree models."""

import argparse
import re
import struct
import zlib
from pathlib import Path

import numpy as np
from paris_architecture import ROOT, VERTEX
from paris_halles import nearby

from paris_ligne2.axis import STOPS, X, Y, Z
from paris_ligne2.build import BOX, trees


def geometry(path):
    tiles = {i: (k, q) for i, k, _, _, _, q in nearby(ROOT, BOX)}
    text = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        text[
            text.index("districtFiles") : text.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    for asset in [*[ROOT / n for n in names[: names.index("ornano.ikh") + 1]], path]:
        with asset.open("rb") as f:
            magic, _, n = struct.unpack("<4sII", f.read(12))
            assert magic == b"IKH1"
            for i, _, _, kind, _, _, size, x, _, z, a, _, b in struct.iter_unpack(
                "<7I6f", f.read(52 * n)
            ):
                if x > BOX[2] or z > BOX[3] or a < BOX[0] or b < BOX[1]:
                    f.seek(size, 1)
                    tiles.pop(i, None)
                    continue
                q = np.frombuffer(
                    zlib.decompress(f.read(size)), VERTEX if kind != 3 else "<f4"
                )
                tiles[i] = (kind % 256, q.reshape(-1, 3 if kind != 3 else 9))
    models = trees()
    for i, (k, q) in tiles.items():
        if k != 3:
            yield i, k, q["p"].astype(float)
            continue
        for row in q:
            x, _y, z, scale, a, *_ = row
            if not (4240 < x < 5578) or abs(z - np.interp(x, X, Z)) > 35:
                continue
            c = np.cos(a)
            s = np.sin(a)
            m = models[int(row[-1])]
            p = (
                np.column_stack(
                    (c * m[:, 0] + s * m[:, 2], m[:, 1], c * m[:, 2] - s * m[:, 0])
                )
                * scale
                + row[:3]
            )
            yield i, k, p.reshape(-1, 3, 3)


def clip(q, l, h, j):
    """Sutherland-Hodgman in one local slab, retaining degenerate contacts."""
    for s, t in [(1, l), (-1, h)]:
        r = []
        for a, b in zip(q, list(q[1:]) + list(q[:1])):
            u = s * (a[j] - t)
            v = s * (b[j] - t)
            if u >= 0:
                r.append(a)
            if (u > 0 and v < 0) or (u < 0 and v > 0):
                r.append(a + (b - a) * u / (u - v))
        q = r
    return q


def in_range(v, l, h):
    return (v.min(axis=1) <= h) & (v.max(axis=1) >= l)


def measure(block, k, q):
    x, y, z = q.transpose(2, 0, 1)
    a = y - np.interp(x, X, Y)
    d = z - np.interp(x, X, Z)
    for side in (-1, 1):
        sel = (
            in_range(x, X[0], X[-1])
            & in_range(a, 0.048, 3.98)
            & in_range(d * side, 0.78, 3.34)
        )
        for face in q[sel]:
            for i in np.flatnonzero(
                (X[:-1] < face[:, 0].max() + 0.001) & (X[1:] > face[:, 0].min() - 0.001)
            ):
                f = clip(face, X[i], X[i + 1], 0)
                if not f:
                    continue
                f = np.array(f)
                f[:, 1] -= np.interp(f[:, 0], X, Y)
                f[:, 2] = (
                    side
                    * (f[:, 2] - np.interp(f[:, 0], X, Z))
                    / np.hypot(1.0, (Z[i + 1] - Z[i]) / (X[i + 1] - X[i]))
                )
                if clip(clip(f, 0.048, 3.98, 1), 0.795, 3.255, 2):
                    raise ValueError(
                        f"Block {block} crosses the rolling envelope {face}"
                    )
    if k == 3:
        for x0, h, _, _, length in STOPS:
            mask = (
                in_range(x, x0 - length / 2 - 2, x0 + length / 2 + 2)
                & in_range(y, h + 0.91, h + 5.32)
                & in_range(d, -8.0, 8.0)
            )
            if mask.any():
                raise ValueError(f"Grove {block} obstructs the platform {x0}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("asset", nargs="?", type=Path, default=ROOT / "ligne2.ikh")
    args = parser.parse_args()
    count = 0
    for i, k, q in geometry(args.asset):
        measure(i, k, q)
        count += len(q)
    print(
        f"{count} triangles inspected, both travel corridors and platform trees clear"
    )
