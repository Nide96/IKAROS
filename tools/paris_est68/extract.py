"""Offline Lambert-93 rasterization of IGN LiDAR HD classification returns."""

import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import laspy
import numpy as np

# COPC tile Y is its northern edge. Missing far-margin cells remain zero here.
TILES = [(i, j) for i in range(654, 657) for j in (6861, 6864)] + [
    (654, 6865),
    (654, 6860),
]


def read_laser(job):
    source, dest, (i, j) = job
    output = dest / f"points-{i}-{j}.npz"
    start = time.monotonic()
    inp = source / f"LHD_FXX_0{i}_{j}_PTS_LAMB93_IGN69.copc.laz"
    sel = laspy.DecompressionSelection.base().decompress_z().decompress_classification()
    sz = 1000**2
    count = np.zeros(sz, dtype=np.int32)
    total = np.zeros(sz, dtype=np.float64)
    roof = np.zeros(sz, np.int32)
    plants = np.zeros(sz, np.int32)
    river = np.zeros(sz, np.uint16)
    with laspy.open(
        inp, decompression_selection=sel, laz_backend=laspy.LazBackend.Lazrs
    ) as f:
        assert np.allclose(f.header.scales, 0.01) and not np.any(f.header.offsets)
        for pts in f.chunk_iterator(1000000):
            x = (np.asarray(pts.X) - i * 100000) // 100
            z = (j * 100000 - np.asarray(pts.Y)) // 100
            where = np.clip(z, 0, 999) * 1000 + np.clip(x, 0, 999)
            elev = np.asarray(pts.Z)
            cls = np.asarray(pts.classification)
            mask = (cls == 2) & (elev >= 2000) & (elev < 16000)
            np.add.at(total, where[mask], elev[mask])
            np.add.at(count, where[mask], 1)
            mask = cls == 6
            np.maximum.at(roof, where[mask], elev[mask])
            mask = cls == 5
            np.maximum.at(plants, where[mask], elev[mask])
            mask = cls == 9
            np.add.at(river, where[mask], 1)
    ground = np.where(count, total / np.maximum(count, 1), 0)
    arrays = {
        k: v.reshape(1000, 1000).astype(np.uint16)
        for k, v in {
            "ground": np.rint(ground),
            "roof": roof,
            "plants": plants,
            "water": river,
        }.items()
    }
    np.savez(output, **arrays)
    print(
        i,
        j,
        {k: np.count_nonzero(v) for k, v in arrays.items()},
        round(time.monotonic() - start, 1),
        flush=True,
    )


if __name__ == "__main__":
    source, dest = map(Path, sys.argv[1:3])
    dest.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(max_workers=4) as pool:
        list(pool.map(read_laser, [(source, dest, t) for t in TILES]))
