"""Install the missing elevated portions of line 2. Run after Ornano."""

import argparse
import re
import struct
from pathlib import Path

import numpy as np
from paris_architecture import ROOT, VERTEX
from paris_est68.trees import GroundQuery
from paris_halles import Overlay, nearby
from paris_onze_eglises.build import check, components
from paris_vingt_gambetta.build import verify

from paris_ligne2.axis import STOPS, X, Y, Z, save

# Connected components only, unchanged blocks retain their compressed length.
# The false mansards on the two stations have accessories in four passes.
CUT = {
    13465: (505, [2]),
    13477: (88, [0]),
    13519: (36, [0]),
    15646: (980, [6, 8]),
    15685: (1005, [0, 1]),
    15730: (1879, [3, 4]),
    15773: (1351, [18, 19]),
    15813: (1292, [5, 6]),
    7202: (261, [0]),
    7509: (288, [12]),
    20945: (174, [22, 24, 25, 27, 28]),
    21009: (144, [1, 2, 13]),
    21316: (215, [6, 7, 8, 33]),
    24531: (58, [22, 24, 25, 27, 28]),
    24595: (48, [1, 2, 13]),
    24902: (71, [6, 7, 8, 33]),
    28116: (174, [22, 24, 25, 27, 28]),
    28180: (144, [1, 2, 13]),
    28487: (215, [6, 7, 8, 33]),
    31701: (58, [22, 24, 25, 27, 28]),
    31765: (48, [1, 2, 13]),
    32072: (71, [6, 7, 8, 33]),
}
BOX = (4215, -3060, 5562, -2895)


def base():
    text = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        text[
            text.index("districtFiles") : text.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    return Overlay(ROOT, names[: names.index("ornano.ikh") + 1])


def approach(q):
    """Continue the old cut/fill through its 2 m eastern lip.
    Preserve all plan positions, tile edges, source ground materials and UV.
    """
    r = q.copy()
    p = r["p"]
    x, y, z = p.astype(float).transpose(2, 0, 1)
    lateral = np.abs(z - np.interp(x, X, Z))
    use = (x > 4264.2) & (x < 4296) & (lateral < np.where(x < 4277, 4.42, 5.46))
    p[:, :, 1][use] = np.minimum(y, np.interp(x, X, Y) - 0.63)[use]
    a, b, c = p.astype(float).transpose(1, 0, 2)
    normals = np.cross(b - a, c - a)
    modified = (p != q["p"]).any(axis=(1, 2))
    t = normals[modified]
    t[t[:, 1] < 0] *= -1
    r["n"][modified] = np.rint(127 * t / np.linalg.norm(t, axis=1)[:, None])[:, None]
    assert modified.any() and np.all(t[:, 1] > 0)
    return r


def trees():
    result = {}
    with (ROOT / "metro.iks").open("rb") as f:
        f.seek(12)
        f.seek(struct.unpack("<I", f.read(4))[0], 1)
        for k in (5, 6, 7):
            n = struct.unpack("<I", f.read(4))[0]
            result[k] = np.frombuffer(f.read(n * VERTEX.itemsize), VERTEX)["p"].astype(
                float
            )
    return result


def prune(q, models):
    """Limit crown spread at rail level, retaining all original trunks and tints."""
    r = q.copy()
    for row in r:
        x, _h, z, scale, angle, *_ = row.astype(float)
        d = z - np.interp(x, X, Z)
        if x < 4264 or x > 5552 or abs(d) > 16:
            continue
        model = models[int(row[-1])]
        c, s = np.cos(angle), np.sin(angle)
        nx = c * model[:, 0] + s * model[:, 2]
        nz = c * model[:, 2] - s * model[:, 0]
        np.interp(x, X, Y)
        delta = np.sign(d) * nz - 0.202 * abs(nx)
        # Trim the foliage along both platforms and the two stair enclosures.
        for center, height, _, _, length in STOPS:
            if center - length / 2 - 21 < x < center + length / 2 + 6:
                limit = 8.91 if center < 4800 else 8.29
                if abs(d) < limit + scale * (-delta.min()):
                    row[3] = min(scale, max(0.43, (abs(d) - limit) / (-delta.min())))
                    scale = float(row[3])
        lateral = d * np.sign(d) + scale * delta
        conflict = lateral < 4.17
        if conflict.any():
            row[3] = min(scale, (abs(d) - 4.17) / max(-delta.min(), 0.01))
            assert row[3] > 0.3
    return r


def prepare(patch):
    models = trees()
    tiles = []
    for i, k, d, s, b, q in nearby(ROOT, BOX, include_relief=False):
        if i in CUT:
            n, slots = CUT[i]
            assert n == len(q)
            mask = np.isin(components(q), slots)
            assert mask.any()
            patch.replace(i, len(q), s, k, d, q[~mask])
        elif k == 0:
            s, b, q = patch.terrain(i, s, b, q)
            if i == 625:
                old = q
                q = approach(q)
                patch.replace(i, len(old), s, k, d, q)
            tiles.append(q)
        elif k == 3:
            r = prune(q, models)
            if not np.array_equal(q, r):
                patch.replace(i, len(q), s, k, d, r)
    assert set(CUT) <= (set(patch.records) | {i for i, *_ in patch.empty})
    return GroundQuery(tiles)


def build():
    from paris_ligne2.ironwork import spans
    from paris_ligne2.cour import court
    from paris_ligne2.stations import station

    patch = base()
    H = prepare(patch)
    for model in (*spans(H), station(0, H), station(1, H), court(H)):
        verify(model)
        patch.add(model, limit=3400)
    return patch


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--output", type=Path, default=ROOT / "ligne2.ikh")
    parser.add_argument("--tracks", type=Path)
    args = parser.parse_args()
    layer = build()
    if args.check:
        check(layer, args.output)
    else:
        layer.save(args.output)
    if args.tracks:
        save(args.tracks)
