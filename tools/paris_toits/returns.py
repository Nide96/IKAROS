"""Preserve individual class-6 returns at cm precision in 4 m bins."""

from functools import lru_cache

import laspy
import numpy as np
import shapely as sh

from .settings import base

folder = base / "returns"


def ordered(source):
    idx = folder / (source.stem + ".index.npy")
    if idx.is_file():
        return
    i, j = map(int, source.stem.split("_"))
    with laspy.open(source) as f:
        h = f.header
        assert (
            h.point_format.size == 20
            and np.allclose(h.scales, [0.01] * 3)
            and np.allclose(h.offsets, [0, 0, 0])
        )
        cloud = np.memmap(
            source,
            h.point_format.dtype(),
            shape=(h.point_count,),
            offset=h.offset_to_point_data,
            mode="r",
        )
    keep = (cloud["raw_classification"] & 31) == 6
    x = cloud["X"][keep] - i * 100000
    z = j * 100000 - cloud["Y"][keep]
    y = cloud["Z"][keep]
    inside = (0 <= x) & (x < 100000) & (0 <= z) & (z < 100000) & (0 < y) & (y < 65000)
    x, z, y = x[inside], z[inside], y[inside]
    bins = (z // 400) * 250 + x // 400
    data = np.column_stack([x % 400, z % 400, y]).astype("<u2")
    counts = np.bincount(bins, minlength=62500)
    counts = np.r_[0, np.cumsum(counts)].astype("<u4")
    order = np.argsort(bins, kind="stable")
    np.save(folder / (source.stem + ".npy"), data[order])
    np.save(idx, counts)
    print(source.stem, len(data), flush=True)


@lru_cache(maxsize=24)
def fetch(i, j):
    id_ = folder / f"{i}_{j}.index.npy"
    if not id_.is_file():
        raise ValueError(f"No indexed returns: {i}_{j}")
    return np.load(id_), np.load(folder / f"{i}_{j}.npy", mmap_mode="r")


def points(g, margin=0.41):
    geom = g.buffer(-margin, quad_segs=1)
    if geom.is_empty:
        return np.empty((0, 3))
    xmin, zmin, xmax, zmax = g.bounds
    gx0, gx1 = int(np.floor((647900 + xmin) / 4)), int(np.floor((647900 + xmax) / 4))
    gz0, gz1 = int(np.floor((zmin - 6862100) / 4)), int(np.floor((zmax - 6862100) / 4))
    arrays = []
    for bx in range(gx0 // 250, gx1 // 250 + 1):
        for bz in range(gz0 // 250, gz1 // 250 + 1):
            xs, zs = np.meshgrid(
                np.arange(max(gx0, bx * 250), min(gx1 + 1, (bx + 1) * 250)),
                np.arange(max(gz0, bz * 250), min(gz1 + 1, (bz + 1) * 250)),
            )
            index = (xs % 250 + (zs % 250) * 250).ravel()
            offsets, coords = fetch(bx, -bz)
            lo = offsets[index].astype(int)
            count = offsets[index + 1] - lo
            number = int(count.sum())
            if not number:
                continue
            baseids = np.repeat(lo - np.cumsum(count) + count, count)
            x, z, y = (
                coords[baseids.astype(int) + np.arange(number)].T.astype(float) * 0.01
            )
            x += np.repeat(xs.ravel() * 4 - 647900, count)
            z += np.repeat(zs.ravel() * 4 + 6862100, count)
            ok = sh.contains_xy(geom, x, z)
            if np.any(ok):
                arrays.append(np.column_stack([x[ok], z[ok], y[ok] - 26.9]))
    return np.vstack(arrays) if arrays else np.empty((0, 3))


def probes(g):
    data = points(g)
    if len(data) < 70:
        data = points(g, 0.22)
    if len(data) < 20:
        return np.empty((0, 2)), np.empty(0)
    # Thin by spatial cells, choosing an actual sampled return at the
    # median elevation rather than a synthetic point on a faceted roof.
    lo = data[:, :2].min(0)
    step = max(0.48, np.sqrt(g.area / 960))
    bins = np.floor((data[:, :2] - lo) / step).astype(int)
    key = bins[:, 0] + bins[:, 1] * (bins[:, 0].max() + 1)
    order = np.lexsort([data[:, 2], key])
    _, offset, counts = np.unique(key[order], return_index=True, return_counts=True)
    lo = data[order[offset + counts // 5], 2]
    hi = data[order[offset + counts * 4 // 5], 2]
    use = (counts >= 2) & (hi - lo < max(2.2, 1.56 * step))
    sample = data[order[offset[use] + counts[use] // 2]]
    return sample[:, :2], sample[:, 2]
