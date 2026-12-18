"""Reconstruct local road coordinates from the pinned geographic atlas.

Optional, offline only. Requires Pillow, NumPy and SciPy. ODbL 1.0, see
assets/perth/NOTICE.txt. The metre-scale map has no exact lane or kerb survey.
"""

import struct
import zlib
from concurrent.futures import ThreadPoolExecutor

import numpy as np
from perth_fetch import CACHE, ROOT, SHA, valid
from PIL import Image
from scipy import ndimage as ndi

# 32 x 32 blocks of 487.5 m, pitched at two source texels per sample.
TILE = 512
HALO = 48
METRES = 15600 / 16384


def road_mask(b):
    r, g, bb = b.astype("i2").transpose(2, 0, 1)
    y = r - g
    c = g - bb
    # Low chroma of the bitumen in ground.jpg. Reject similar, slightly warmer
    # rooftop shadows and require a connected patch to ignore JPEG speckles.
    asphalt = (abs(y) <= 2) & (c >= -2) & (c <= 4) & (g <= 105)
    score = ndi.gaussian_filter(asphalt.astype("f"), 1.55)
    loose = (abs(y) <= 3) & (c >= -2) & (c <= 6) & (g <= 110)
    score += 0.16 * ndi.gaussian_filter(loose.astype("f"), 1.25)
    m = ndi.binary_closing(score > 0.32, iterations=2)
    labels, _ = ndi.label(m)
    valid = np.bincount(labels.ravel()) > 150
    valid[0] = False
    m = valid[labels]
    return ndi.gaussian_filter(m.astype("f"), 1.12) > 0.53


def field(b):
    road = road_mask(b)

    def blur(a, s):
        return ndi.gaussian_filter(a, s, truncate=3)

    sdf = (ndi.distance_transform_edt(road) - ndi.distance_transform_edt(~road)).astype(
        "f"
    )
    sdf = blur(np.clip(sdf - 0.5 * np.sign(sdf), -7, 18), 1.25)
    # Major eigenvector of the local structure tensor points across the road.
    # Coherence falls near intersections, ends and uncertain road segments.
    z, x = np.gradient(np.clip(sdf, -2, 2))
    t = blur(x * x + z * z, 4.6)
    u = blur(x * x - z * z, 4.6)
    v = blur(2 * x * z, 4.6)
    coherence = np.hypot(u, v) / (t + 0.001)
    h, w = road.shape
    out = np.zeros((h // 2, w // 2, 4), "f")
    out[:, :, 0] = sdf.reshape(h // 2, 2, w // 2, 2).mean((1, 3))
    nz, nx = np.where((out[:, :, 0] > 0.0) & (coherence[::2, ::2] > 0.40))
    ang = 0.5 * np.arctan2(v[2 * nz, 2 * nx], u[2 * nz, 2 * nx])
    nxz = np.array([np.sin(ang), np.cos(ang)])
    p = np.array([nz, nx], dtype="f") * 2 + 0.5

    # Trace towards both kerbs, stopping at the first zero crossing.
    def span(dir):
        result = np.zeros_like(nz, "f")
        for d in range(1, 21, 2):
            val = ndi.map_coordinates(
                sdf, p + float(d * dir) * nxz, order=1, mode="nearest"
            )
            result += np.clip(1 + val, 0, 2) * (result >= d - 1.01)
        return result

    left, right = span(-1), span(1)
    width = left + right
    weight = (
        np.clip((coherence[2 * nz, 2 * nx] - 0.4) * 2, 0, 1)
        * np.clip((width - 5) / 2, 0, 1)
        * np.clip((20 - width) / 4, 0, 1)
    )
    # Estimate the position of the axis in both dimensions, invariant under normals being flipped.
    vec = nxz * ((left - right) * 0.5)
    out[nz, nx, 1] = vec[1]
    out[nz, nx, 2] = vec[0]
    out[nz, nx, 3] = weight
    # Suppress pixel stair-steps along a kerb, without smoothing across the street.
    ez, ex = np.where((out[:, :, 0] > -4.5) & (coherence[::2, ::2] > 0.5))
    angle = 0.5 * np.arctan2(v[2 * ez, 2 * ex], u[2 * ez, 2 * ex])
    e = np.array([ez, ex], dtype="f")
    tangent = np.array([np.cos(angle), -np.sin(angle)])
    total = out[ez, ex] * 2
    acc = np.full(len(ex), 2.0, "f")
    for dist in (-5, -4, -3, -2, -1, 1, 2, 3, 4, 5):
        q = e + dist * tangent
        samples = np.stack(
            [
                ndi.map_coordinates(layer, q, order=1, mode="nearest")
                for layer in out.transpose(2, 0, 1)
            ],
            axis=-1,
        )
        w = np.clip(2.3 - abs(samples[:, 0] - out[ez, ex, 0]), 0, 1) * (
            1.25 - abs(dist) * 0.16
        )
        total += w[:, None] * samples
        acc += w
    out[ez, ex] = total / acc[:, None]
    return out


def footprint():
    """Rasterise wall bases and tree roots at native pitch, independently of the JPEG."""
    data = np.memmap(CACHE / "geo.bin", "<f4", "r").reshape(-1, 3, 16)
    walls = (data[:, 0, 3] == 1) | (data[:, 0, 3] == 2)
    walls &= (data[:, 0, 1] == data[:, 1, 1]) & (data[:, 2, 1] > data[:, 0, 1] + 1)
    ends = data[walls, :2, :3][:, :, [0, 2]]
    mask = np.zeros((16384, 16384), dtype="u1")

    def stamp(p, kind):
        col, row = np.floor(p / METRES + 8192).astype("i4").clip(0, 16383).T
        mask[row, col] |= kind

    for start in range(0, len(ends), 32768):
        a, b = ends[start : start + 32768].transpose(1, 0, 2)
        steps = np.ceil(np.linalg.norm(b - a, axis=1) / METRES).astype(int).clip(1, 512)
        t = (
            np.arange(steps.sum()) - np.repeat(np.cumsum(steps) - steps, steps)
        ) / np.repeat(steps, steps)
        stamp(
            np.repeat(a, steps, axis=0) + np.repeat(b - a, steps, axis=0) * t[:, None],
            1,
        )
    for model in range(12):
        trees = np.fromfile(CACHE / f"tree{model}.inst", "<f4").reshape(-1, 8)
        stamp(trees[:, [0, 2]], 2)
    return mask


def proximity(points, kind, scale):
    if not np.any(points & kind):
        return 0.0
    distance = ndi.distance_transform_edt((points & kind) == 0)
    value = np.exp(-((distance / scale) ** 2))
    h, w = value.shape
    return value.reshape(h // 2, 2, w // 2, 2).mean((1, 3))


def block(atlas, footprint, index):
    z, x = divmod(index, 32)
    col, row = x * TILE, z * TILE
    if not (1 <= z <= 30 and 1 <= x <= 30):
        return zlib.compress(bytes(256 * 256 * 4))
    b = atlas[row - HALO : row + TILE + HALO, col - HALO : col + TILE + HALO]
    h = HALO // 2
    data = field(b)[h:-h, h:-h].copy()
    ground = data[:, :, 0] <= 0
    points = footprint[row - HALO : row + TILE + HALO, col - HALO : col + TILE + HALO]
    walls = proximity(points, 1, 1.95)
    canopy = proximity(points, 2, 4.0)

    # Off the road the two offset channels are free. Store wall and tree proximity
    # instead, including contact darkening at native atlas precision.
    def encode(a):
        if np.isscalar(a):
            return 0
        return np.rint(a[h:-h, h:-h][ground] * 31) * 8

    # Distance to kerb, offset from axis (x,z) in metres and confidence.
    data[:, :, :3] *= METRES * 16
    data[:, :, :3] += (64, 128, 128)
    data[:, :, 3] *= 255
    data[ground, 1] = encode(walls)
    data[ground, 2] = encode(canopy)
    data[ground, 3] = 0
    return zlib.compress(np.rint(data.clip(0, 255)).astype("u1").tobytes(), 6)


def main():
    source = CACHE / "ground.jpg"
    inputs = ["ground.jpg", "geo.bin", *(f"tree{i}.inst" for i in range(12))]
    if not all(valid(CACHE / name, SHA["data/" + name]) for name in inputs):
        raise ValueError("Run tools/perth_fetch.py first")
    Image.MAX_IMAGE_PIXELS = 16384**2
    with Image.open(source) as image:
        if image.size != (16384, 16384) or image.mode != "RGB":
            raise ValueError("Unexpected atlas")
        atlas = np.asarray(image)
    contacts = footprint()
    with ThreadPoolExecutor(6) as pool:
        blocks = list(pool.map(lambda i: block(atlas, contacts, i), range(32 * 32)))
    dest = ROOT / "assets/perth/streets.iks"
    temporary = dest.with_suffix(".tmp")
    with temporary.open("wb") as f:
        f.write(b"IKR1")
        f.write(struct.pack("<1024I", *(len(b) for b in blocks)))
        f.writelines(blocks)
    temporary.replace(dest)
    print(dest, dest.stat().st_size)


if __name__ == "__main__":
    main()
