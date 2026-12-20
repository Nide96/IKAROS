"""Measure resident surfaces at common MNT/MNH pixel centres in both IKP2 files.

Only the detailed mesh used for contacts contributes, never a proxy, tree or
adjacent city block. The comparison is a calibration check, not an independent
survey. A change of footprint also changes which pixels can be compared.
"""

import argparse
import csv
import gzip
import struct
from pathlib import Path

import numpy as np
from paris_monuments import BRIDGES, NAMES
from paris_pack import DATUM, OFFSET, OUT, raster, vertex


def meshes(path):
    with gzip.open(path) as f:
        magic, n, total = struct.unpack("<4sII", f.read(12))
        if magic != b"IKP2" or n != len(NAMES):
            raise ValueError(f"{path}: unexpected resident mesh")
        cells = np.frombuffer(f.read(16 * n), "<u4").reshape(n, 4)
        if sum(map(int, cells[:, 3])) != total or total > 10_000_000:
            raise ValueError(f"{path}: invalid vertex count")
        for count in cells[:, 3]:
            data = f.read(vertex.itemsize * int(count))
            yield np.frombuffer(data, dtype=vertex, count=int(count))["pos"].reshape(
                -1, 3, 3
            )


def surface(t, org, shape):
    # Rasterise the top envelope of the mesh at LiDAR cell centres.
    t = np.asarray(t, dtype="f8")
    x, z = org
    u, v = t[:, :, 0] - x - 0.5, t[:, :, 2] - z - 0.5
    dh = t[:, :, 1]
    a, b = u[:, 1] - u[:, 0], v[:, 1] - v[:, 0]
    c, d = u[:, 2] - u[:, 0], v[:, 2] - v[:, 0]
    det = a * d - b * c
    xmin, zmin = (
        np.maximum(np.ceil(u.min(1)).astype(int), 0),
        np.maximum(np.ceil(v.min(1)).astype(int), 0),
    )
    xmax, zmax = (
        np.minimum(np.floor(u.max(1)).astype(int), shape[1] - 1),
        np.minimum(np.floor(v.max(1)).astype(int), shape[0] - 1),
    )
    w, depth = xmax - xmin + 1, zmax - zmin + 1
    ids = np.flatnonzero((w > 0) & (depth > 0) & (abs(det) > 1.0e-7))
    out = np.full(shape, -np.inf)
    for k in range(0, len(ids), 3000):
        i = ids[k : k + 3000]
        n = w[i] * depth[i]
        tri = np.repeat(i, n)
        key = np.arange(len(tri)) - np.repeat(np.cumsum(n) - n, n)
        col, row = xmin[tri] + key % w[tri], zmin[tri] + key // w[tri]
        X, Z = col - u[tri, 0], row - v[tri, 0]
        s = (d[tri] * X - c[tri] * Z) / det[tri]
        t2 = (a[tri] * Z - b[tri] * X) / det[tri]
        ok = (s >= -1.0e-6) & (t2 >= -1.0e-6) & (s + t2 < 1.000001)
        i = tri[ok]
        h = dh[i, 0] * (1 - s[ok] - t2[ok]) + dh[i, 1] * s[ok] + dh[i, 2] * t2[ok]
        np.maximum.at(out, (row[ok], col[ok]), h)
    return out


def compare(before, after, output):
    ground = raster("MNT") - DATUM
    canopy = raster("MNH")
    all_errors = [[], []]
    records = []
    for i, (old, new) in enumerate(zip(meshes(before), meshes(after), strict=True)):
        xyz = np.concatenate((old, new)).reshape(-1, 3)
        p = xyz[:, [0, 2]]
        org = np.floor(p.min(0)).astype(int)
        end = np.ceil(p.max(0)).astype(int)
        x, z = org + OFFSET
        r, c = end + OFFSET
        g = ground[z:c, x:r]
        height = canopy[z:c, x:r]
        lid = g + height
        a, b = [surface(v, org, g.shape) for v in (old, new)]
        valid = (lid > 2) & (lid < 26) if i in BRIDGES else (height > 3) & (lid < 400)
        stable = np.isfinite(a) & np.isfinite(b) & valid
        if not stable.any():
            raise ValueError(f"{NAMES[i]}: no common elevated samples")
        data = []
        for j, v in enumerate((a, b)):
            errors = np.abs(v[stable] - lid[stable])
            all_errors[j].append(errors)
            data.extend(
                [round(float(np.mean(errors)), 3), round(float(np.median(errors)), 3)]
            )
        records.append(
            [
                NAMES[i],
                int(stable.sum()),
                *data,
                int(np.isfinite(a).sum()),
                int(np.isfinite(b).sum()),
            ]
        )
    with output.open("w", encoding="utf-8", newline="") as out:
        w = csv.writer(out, lineterminator="\n")
        w.writerow(
            (
                "site",
                "common_samples",
                "mae_before_m",
                "median_before_m",
                "mae_after_m",
                "median_after_m",
                "area_before_m2",
                "area_after_m2",
            )
        )
        w.writerows(records)
    for path, parts in zip((before, after), all_errors):
        errors = np.concatenate(parts)
        print(
            f"{path} • {len(errors)} • MAE {errors.mean():.3f} m • médiane {np.median(errors):.3f} m"
        )
    print(
        "Baisse de l’écart moyen",
        sum(r[4] < r[2] for r in records),
        "• hausse",
        sum(r[4] > r[2] for r in records),
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("--after", type=Path, default=OUT / "seine.ikp")
    parser.add_argument("--output", type=Path, required=True)
    opt = parser.parse_args()
    compare(opt.before, opt.after, opt.output)
