"""Sample roof colour on the interior of a footprint. Do not copy sunlight or shadows into the shader."""

import json
from functools import lru_cache

import numpy as np
import shapely as sh
from paris_fetch import DATA
from PIL import Image

from .blocks import index
from .match import plots
from .settings import EAST_DATA


@lru_cache(maxsize=24)
def photo(i, j):
    folder = DATA if i < 8 else EAST_DATA
    f = folder / f"rgb-{i}-{j - 2}"
    if f.is_file():
        with Image.open(f) as s:
            if s.size != (2048, 2048):
                raise ValueError(f"{f}: unsupported orthophoto resolution")
            return np.array(s, dtype="u1")
    return None


def patches(g):
    west, north, east, south = np.array(g.bounds) * 2
    step = max(1, int(np.ceil(np.sqrt(g.area / 180))))
    a, b = np.meshgrid(
        np.arange(np.floor(west), east, step), np.arange(np.floor(north), south, step)
    )
    inside = sh.contains_xy(
        g.buffer(-min(1.38, 0.149 * np.sqrt(g.area)), quad_segs=1),
        a * 0.5 + 0.25,
        b * 0.5 + 0.25,
    )
    x = a[inside].astype(int) + 4096
    z = b[inside].astype(int) + 8192
    u = x // 2048
    v = z // 2048
    for code in np.unique(u * 100 + v):
        i, j = divmod(code, 100)
        tile = photo(i, j)
        if tile is None:
            continue
        keep = (u == i) & (v == j)
        yield tile[z[keep] % 2048, x[keep] % 2048]


def statistics(g):
    data = list(patches(g))
    if not data:
        return
    img = np.vstack(data).astype(float)
    if len(img) < 12:
        return
    r, g, b = img.T
    mid = img.mean(1)
    # Exclude trees, black shadow and specular glints on rooflights.
    use = (
        (mid > 42)
        & (mid < 231)
        & (g < r + 12)
        & (g < b + np.maximum(16, (r - b) * 0.65))
    )
    if use.sum() < max(12, 0.36 * len(img)):
        return
    px = img[use]
    r, g, b = px.T
    chroma = (r - b) / np.maximum(70, px.mean(1))
    reds = (r - g > 10) & (r - b > 17) & (chroma > 0.17)
    median = np.median(px, axis=0)
    return [
        len(px),
        *[round(float(j), 2) for j in median],
        round(float(reds.mean()), 3),
        round(float(np.median(chroma)), 3),
    ]


def survey(code):
    rows = {}
    for key, p, g, _ in plots(code):
        stats = statistics(g)
        if stats is not None:
            rows[key] = [p["finish"], *stats]
    print(code, len(rows), flush=True)
    (index / (code + ".rgb.json")).write_text(
        json.dumps(rows, sort_keys=True, separators=(",", ":"))
    )
