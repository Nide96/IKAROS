"""Bake north-up launch charts from the game's metric layers (offline only).

Requires the local sources from paris_fetch.py and perth_fetch.py, NumPy,
SciPy and Pillow. See assets/{paris,perth}/NOTICE.txt for derivation and credits.
"""

import json
import struct
import zlib
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as ndi

ROOT = Path(__file__).resolve().parents[1]
SIZE = 2048


def seine(data=ROOT / ".work/paris/data"):
    # Keep islands and avoid drawing the same feature twice on district seams.
    layers = sorted(
        data.glob("surface_hydrographique-*.geojson")
    )
    if len(layers) != 5:
        raise ValueError("Missing BD TOPO hydrography")
    water = Image.new("L", (SIZE, SIZE))
    draw = ImageDraw.Draw(water)
    seen = set()
    for path in layers:
        for f in json.loads(path.read_bytes())["features"]:
            if f["id"] in seen or f["properties"]["nature"] != "Ecoulement naturel":
                continue
            seen.add(f["id"])
            geom = f["geometry"]
            polys = geom["coordinates"]
            for poly in polys if geom["type"] == "MultiPolygon" else [polys]:
                for n, ring in enumerate(poly):
                    draw.polygon(
                        [
                            ((x - 647900 + 2048) / 4, (6862100 - y + 4096) / 4)
                            for x, y, *_ in ring
                        ],
                        fill=int(n == 0),
                    )
    return np.asarray(water, dtype=bool)


def swan():
    # The scene stores dry land as triangles above the water plane.
    from perth_fetch import CACHE, SHA, valid

    path = CACHE / "geo.bin"
    if not valid(path, SHA["data/geo.bin"]):
        raise ValueError("Missing Perth terrain")
    mesh = np.memmap(path, "<f4", "r").reshape(-1, 3, 16)
    ground = mesh[mesh[:, 0, 3] == 5, :, :3]
    water = Image.new("L", (SIZE, SIZE), 1)
    draw = ImageDraw.Draw(water)
    for triangle in (
        ((ground[ground[:, :, 1].mean(axis=1) > 0][:, :, [0, 2]] / 15600 + 0.5) * SIZE)
        .reshape(-1, 6)
        .tolist()
    ):
        draw.polygon(triangle, fill=0)
    return np.asarray(water, dtype=bool)


def streets(path):
    # IKR3 wraps around the unchanged 8 × 12 Faubourg strip. Keep the
    # sparse file order identical to the runtime tile lookup.
    magic, cols, rows = {
        "streets.iks": (b"IKR1", 32, 32),
        "faubourg.iks": (b"IKR2", 8, 12),
        "belleville.iks": (b"IKR3", 10, 18),
    }[path.name]
    tiles = [(y, x) for y in range(rows) for x in range(cols)
             if not (magic == b"IKR3" and x < 8 and 5 <= y < 17)]
    count = len(tiles)
    layers = np.zeros((rows * 64, cols * 64, 3), np.float32)
    with path.open("rb") as f:
        if f.read(4) != magic:
            raise ValueError(path)
        for i, size in enumerate(struct.unpack(f"<{count}I", f.read(count * 4))):
            a = np.frombuffer(zlib.decompress(f.read(size)), np.uint8).reshape(
                256, 256, 4
            )
            curb = a[:, :, 0].astype("f")
            signals = a[:, :, :3].astype("f") / 255
            signals[curb >= 43, 1:] = 0
            signals[:, :, 0] = ((curb - 28) / 86).clip(0, 1)
            y, x = tiles[i]
            layers[64 * y : 64 * y + 64, 64 * x : 64 * x + 64] = signals.reshape(
                64, 4, 64, 4, 3
            ).mean((1, 3))
    return layers.transpose(2, 0, 1)


def bake(city, water):
    folder = ROOT / "assets" / city
    road, wall, tree = streets(folder / "streets.iks")
    if not 0.005 < water.mean() < 0.5:
        raise ValueError("Check water coverage")
    if city == "paris":
        strip = np.zeros((3, SIZE, 640), dtype="f")
        strip[:, 448:1600] = streets(folder / "belleville.iks")
        strip[:, 768:1536, :512] = streets(folder / "faubourg.iks")
        road, wall, tree = np.concatenate(((road, wall, tree), strip), axis=2)
        water = np.pad(water, ((0, 0), (0, 640)))
    base = np.array([24, 42, 59], dtype="f")
    surface = base + wall[:, :, None] * [21, 26, 32]

    def paint(alpha, rgb):
        surface[:] += (rgb - surface) * alpha[:, :, None]

    paint((ndi.gaussian_filter(tree, 3) * 4 + tree * 0.6).clip(0, 1), [30, 81, 75])
    paint(water, [13, 68, 101])
    paint(water & ~ndi.binary_erosion(water), [45, 114, 142])
    paint((road**0.78).clip(0, 1), [84, 108, 129])
    Image.fromarray(surface.astype("u1")).save(
        folder / "launch.jpg", quality=91, subsampling=0, optimize=True
    )
    print(city, water.mean())


if __name__ == "__main__":
    bake("paris", seine())
    bake("perth", swan())
