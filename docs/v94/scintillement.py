"""Comparer les deux rotations 780M de chaque galerie, à rayons correspondants."""

import csv
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

F = 600 / np.tan(np.deg2rad(77 / 2))
X = (np.arange(160, 1760, dtype=np.float32) - 959.5) / F
Y = (np.arange(90, 1040, dtype=np.float32)[:, None] - 599.5) / F


def warp(delta):
    a = np.deg2rad(delta)
    c, s = np.cos(a), np.sin(a)
    d = c + X * s
    u, v = 959.5 + F * (X * c - s) / d, 599.5 + F * Y / d
    i, j = u.astype("i"), v.astype("i")
    du, dv = (u - i).astype("f"), (v - j).astype("f")

    def project(pic):
        top = pic[j, i] * (1 - du) + pic[j, i + 1] * du
        bottom = pic[j + 1, i] * (1 - du) + pic[j + 1, i + 1] * du
        return top * (1 - dv) + bottom * dv

    return project


before, after = warp(-0.065), warp(0.065)


def measure(pair):
    path, mode = pair
    total = spikes = detail = pixels = 0

    def frame(i):
        with Image.open(path.parent / f"{path.stem}-{mode}-{i}.png") as image:
            assert image.size == (1920, 1200)
            return np.asarray(image.convert("L"), dtype=np.float32)

    prev, now = frame(0), frame(1)
    for i in range(2, 16):
        nxt = frame(i)
        center = now[90:1040, 160:1760]
        diff = abs(center - (before(prev) + after(nxt)) / 2)
        pixels += diff.size
        total += float(diff.sum(dtype=np.float64))
        spikes += np.count_nonzero(diff > 8)
        detail += float(abs(np.diff(center, axis=1)).mean())
        prev, now = now, nxt
    return (
        path.stem,
        mode,
        round(total / pixels, 5),
        round(100 * spikes / pixels, 5),
        round(detail / 14, 5),
    )


if __name__ == "__main__":
    places = [
        Path(sys.argv[1]) / ("verre-" + s + ".png")
        for s in ("vivienne", "colbert", "cerf", "vero", "prado", "caire", "bourg")
    ]
    output = csv.writer(sys.stdout, lineterminator="\n")
    output.writerow(
        ("lieu", "verre", "residu_moyen", "plus_de_8_pct", "gradient_horizontal")
    )
    with ThreadPoolExecutor(4) as pool:
        output.writerows(
            pool.map(measure, [(p, m) for p in places for m in ("mask", "blend")])
        )
