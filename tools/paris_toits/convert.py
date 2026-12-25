import time

import laspy
import numpy as np
from pyproj import CRS

from .ign import base, cache, name


def las(i, j):
    return base / "raw" / f"{i}_{j}.las"


def crop(code):
    i, j = code
    source = cache / name(i, j)
    out = las(i, j)
    if out.exists():
        return
    start = time.monotonic()
    head = laspy.LasHeader(point_format=0, version="1.2")
    head.scales = [0.01, 0.01, 0.01]
    head.offsets = [0.0, 0.0, 0.0]
    head.add_crs(CRS.from_epsg(2154))
    tmp = out.with_suffix(".tmp.las")
    use = laspy.DecompressionSelection.base().decompress_z().decompress_classification()
    with (
        laspy.open(source, decompression_selection=use) as f,
        laspy.open(tmp, mode="w", header=head) as dest,
    ):
        n = 0
        assert np.allclose(f.header.scales, head.scales) and np.allclose(
            f.header.offsets, head.offsets
        )
        for c in f.chunk_iterator(1000000):
            typ = np.asarray(c.classification)
            idx = (typ == 2) | (typ == 6)
            q = laspy.ScaleAwarePointRecord.zeros(int(idx.sum()), header=head)
            q.X = np.asarray(c.X)[idx]
            q.Y = np.asarray(c.Y)[idx]
            q.Z = np.asarray(c.Z)[idx]
            q.classification = typ[idx]
            q.return_number[:] = 1
            q.number_of_returns[:] = 1
            dest.write_points(q)
            n += len(q)
    tmp.replace(out)
    print(i, j, n, round(time.monotonic() - start, 1), flush=True)
