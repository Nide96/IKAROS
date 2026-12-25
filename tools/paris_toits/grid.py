import laspy
import numpy as np

from .convert import las
from .settings import base


def surface(code):
    dest = base / "source" / (code + ".npy")
    i, j = map(int, code.split("_"))
    src = las(i, j)
    if dest.exists() or not src.is_file():
        return
    with laspy.open(src) as f:
        h = f.header
        assert (
            h.point_format.size == 20
            and np.allclose(h.scales, [0.01] * 3)
            and np.allclose(h.offsets, [0, 0, 0])
        )
        cloud = np.memmap(
            src,
            h.point_format.dtype(),
            shape=(h.point_count,),
            offset=h.offset_to_point_data,
            mode="r",
        )
    keep = (cloud["raw_classification"] & 31) == 6
    x = (cloud["X"][keep] - i * 100000) // 100
    y = (j * 100000 - cloud["Y"][keep]) // 100
    z = cloud["Z"][keep]
    valid = (0 <= x) & (x < 1000) & (0 <= y) & (y < 1000) & (0 < z) & (z < 65000)
    index = x[valid] + y[valid] * 1000
    packed = np.sort(index.astype("u8") * 65536 + z[valid].astype("u8"))
    sub = np.bincount(index, minlength=1000000)
    begins = np.cumsum(sub) - sub
    good = sub >= 3
    grid = np.zeros((1000000, 3), "u2")
    for k, q in enumerate([0.19, 0.50, 0.81]):
        off = begins[good] + np.rint((sub[good] - 1) * q).astype(int)
        grid[good, k] = packed[off] & 65535
    file = dest.with_suffix(".tmp.npy")
    np.save(file, grid.reshape(1000, 1000, 3))
    file.replace(dest)
    print(code, len(packed), int(good.sum()), flush=True)


class Field:
    def __init__(self):
        self.open = {}

    def ground(self, x, z):
        gx, gy = np.asarray(x) + 647900.0, 6862100.0 - np.asarray(z)
        ix, iy = np.floor(gx / 1000).astype(int), np.ceil(gy / 1000).astype(int)
        key = ix * 10000 + iy
        result = np.zeros((len(gx), 3), dtype="u2")
        for q in np.unique(key):
            i, j = divmod(q, 10000)
            if q not in self.open:
                p = base / "source" / f"{i}_{j}.npy"
                if p.exists():
                    self.open[q] = np.load(p, mmap_mode="r")
                else:
                    continue
            t = key == q
            result[t] = self.open[q][
                np.floor(j * 1000 - gy[t]).astype(int),
                np.floor(gx[t] - i * 1000).astype(int),
            ]
        return result.astype(float) * 0.01 - 26.9
