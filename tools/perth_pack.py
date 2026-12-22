"""Rebuild the offline IKAROS sector from Perth Synthetic Reality 1.0.0.
Requires Python 3.11+, NumPy and Pillow. No code from the upstream engine.
The derived database is ODbL 1.0. See assets/perth/NOTICE.txt.
"""

import gzip
import struct
from pathlib import Path

import numpy as np
from perth_fetch import CACHE, ROOT, SHA, valid
from perth_metro import traffic, write_metro
from PIL import Image

OUT = ROOT / "assets/perth"
VERTEX = np.dtype(
    [("pos", "<3f4"), ("n", "3i1"), ("id", "u1"), ("rgb", "3u1"), ("params", "u1"), ("uv", "<2f2")]
)
assert VERTEX.itemsize == 24
parts = []


def mesh(name):
    return np.memmap(CACHE / (name + ".bin"), "<f4", "r").reshape(-1, 3, 16)


def pack_vertices(a):
    p = a[:, :, :3]
    v = np.empty(a.shape[:2], dtype=VERTEX)
    v["pos"] = p
    v["n"] = np.rint(a[:, :, 4:7].clip(-1, 1) * 127)
    v["id"] = a[:, :, 3]
    v["rgb"] = np.rint(a[:, :, 12:15].clip(0, 1) * 255)
    v["params"] = np.rint(a[:, :, 7] * 3).clip(0, 15).astype("u1") * 16 + np.rint(a[:, :, 15] * 4).clip(
        0, 15
    ).astype("u1")
    v["uv"] = a[:, :, 8:10]
    return v


def add(a, kind):
    p = a[:, :, :3]
    c = p.mean(1)
    dist = np.hypot(c[:, 0] - 76, c[:, 2] + 75)
    m = a[:, 0, 3]
    # Keep whole triangles. Outer layers are packed separately by write_metro.
    if kind == "geo":
        mask = (dist < 2550) & (m != 5)
    elif kind == "ground":
        mask = (m == 5) & (dist < 4550)
    elif kind == "life":
        mask = dist < 1140
    else:
        mask = np.ones(len(a), bool)
    a, c, m = a[mask], c[mask], m[mask]
    p = a[:, :, :3]
    v = pack_vertices(a)
    # Recenter UV before conversion to half precision to retain texel accuracy.
    v["uv"][m == 5] = (a[m == 5, :, 8:10] - 0.5) * 8 / 3 + 0.5
    size = np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1)
    tier = np.select([size > 6, size > 0.55, size > 0.035], [0, 1, 2], 3)
    if kind in ("geo", "ground"):
        tier[:] = 0
    if kind == "landmarks":
        tier = np.select([size > 0.48, size > 0.03, size > 0.004], [0, 1, 2], 3)
        tier[(m == 1) | (m == 2) | (m == 3) | (m == 4)] = 0
        leaves = m == 6
        # Always keep a canopy silhouette. Only the smallest individual leaves
        # need to be drawn at very close range.
        tier[leaves] = np.select([size[leaves] > 0.42, size[leaves] > 0.14], [1, 2], 3)
    if kind == "trees":
        tier[:] = 1
    # Distinct cells for each layer, so a large terrain tile cannot retain fine detail.
    pitch = 14 if kind == "landmarks" else 56
    ix, iz = np.floor(c[:, [0, 2]] / pitch).astype("i4").T
    key = (
        (["geo", "landmarks", "life", "trees", "ground"].index(kind) * 512 + ix + 256) * 512 + iz + 256
    ) * 4 + tier
    parts.append((key, v))
    print(kind, len(a), np.bincount(tier), flush=True)


def trees():
    # Coarse native templates, with detailed palms on the waterfront.
    for i in range(12):
        inst = np.fromfile(CACHE / f"tree{i}.inst", "<f4").reshape(-1, 8)
        d = np.hypot(inst[:, 0] - 76, inst[:, 2] + 75)
        inst = inst[d < 1300]
        if not len(inst):
            continue
        a = mesh("tree" + str(5 + i % 3 if i < 4 or i >= 10 else i))
        g = np.broadcast_to(a, (len(inst), *a.shape)).copy()
        s = np.sin(inst[:, 4, None, None])
        c = np.cos(inst[:, 4, None, None])
        for j in (0, 4):
            x, z = g[:, :, :, j].copy(), g[:, :, :, j + 2].copy()
            g[:, :, :, j] = c * x + s * z
            g[:, :, :, j + 2] = c * z - s * x
        g[:, :, :, :3] *= inst[:, None, None, 3:4]
        g[:, :, :, :3] += inst[:, None, None, :3]
        g[:, :, :, 12:15] *= inst[:, None, None, 5:8]
        add(g.reshape(-1, 3, 16), "trees")


def detail_layer():
    # The central land texture keeps the native source spacing (about 95 cm).
    Image.MAX_IMAGE_PIXELS = 16384**2
    with Image.open(CACHE / "ground.jpg") as img:
        assert img.size == (16384, 16384)
        ground = np.asarray(img.crop((6656, 6656, 9728, 9728))).copy()
        ground &= 252
    target = OUT / "central.ikt"
    with target.with_suffix(".tmp").open("wb") as file, gzip.GzipFile(
        "", mode="wb", fileobj=file, mtime=0, compresslevel=5
    ) as f:
        f.write(b"IKT1")
        f.write(ground.tobytes())
    target.with_suffix(".tmp").replace(target)
    print(target, target.stat().st_size)


def east_bank_runs():
    """Recover the vertex runs used by Perth::clearEastBank from the pinned models."""
    import zlib

    # In landmarks.bin each of these 18 contiguous figures has 16 leg,
    # 16 arm, 10 torso, 12 head and 12 hair triangles. Furniture is interleaved.
    starts = np.array([
        146523, 146623, 146743, 146809, 146875, 146941, 147041, 147107, 147173,
        147239, 147359, 147425, 147491, 147591, 147657, 147723, 147843, 147909,
    ])
    ids = starts[:, None] + np.arange(66)
    people = pack_vertices(mesh("landmarks")[ids].reshape(-1, 3, 16))
    with gzip.open(OUT / "quay.ikp", "rb") as f:
        magic, nc, nv = struct.unpack("<4sII", f.read(12))
        if magic != b"IKP1" or nv % 3:
            raise ValueError("Unexpected quay mesh")
        f.read(nc * 16)
        packed = np.frombuffer(f.read(nv * VERTEX.itemsize), VERTEX).reshape(-1, 3)
    # Match all bytes of the three vertices, including normals and tint.
    x, _, z = packed["pos"][:, 0].T
    bank = np.flatnonzero((104 < x) & (x < 135) & (-114 < z) & (z < -48))
    triangle = np.dtype(("V", VERTEX.itemsize * 3))
    target = people.view(triangle).ravel()
    hits = bank[np.isin(packed[bank].view(triangle).ravel(), target)]
    if not np.array_equal(np.sort(packed[hits].view(triangle).ravel()), np.sort(target)):
        raise ValueError("Missing or repeated pedestrian faces")
    runs = np.split(hits, np.flatnonzero(np.diff(hits) > 1) + 1)
    print(", ".join(f"{{{3 * r[0]}, {3 * len(r)}}}" for r in runs))
    print(f"{len(hits)} faces, CRC32 0x{zlib.crc32(packed[hits].tobytes()):08x}")


def build():
    for k, d in SHA.items():
        if not valid(CACHE / Path(k).name, d):
            raise ValueError(f"Run tools/perth_fetch.py first ({k})")
    moving, lanes = traffic(mesh("life"))
    write_metro(CACHE, OUT, mesh, pack_vertices, moving, lanes)
    for layer in ("geo", "landmarks"):
        add(mesh(layer), layer)
    add(mesh("life")[~moving], "life")
    add(mesh("geo"), "ground")
    trees()
    keys = np.concatenate([k for k, _ in parts])
    order = np.argsort(keys, kind="stable")
    data = np.concatenate([v for _, v in parts])[order]
    parts.clear()
    idx, counts = np.unique(keys, return_counts=True)
    total = np.zeros((idx[-1] // 4 + 1) * 4, dtype="<u4")
    total[idx] = 3 * counts
    total = total.reshape(-1, 4)
    total = total[total.any(1)].cumsum(1, dtype="<u4")
    # The high profile replaces the compact tree layer with instanced trees.
    first_tree = int(np.searchsorted(keys[order], 3 * 512 * 512 * 4)) * 3
    last_tree = int(np.searchsorted(keys[order], 4 * 512 * 512 * 4)) * 3
    target = OUT / "groves.ikg"
    with target.with_suffix(".tmp").open("wb") as file, gzip.GzipFile(
        "", mode="wb", fileobj=file, mtime=0
    ) as f:
        f.write(struct.pack("<4sII", b"IKG1", first_tree, last_tree))
        for i in range(12):
            inst = np.fromfile(CACHE / f"tree{i}.inst", "<f4").reshape(-1, 8)
            inst = inst[np.hypot(inst[:, 0] - 76, inst[:, 2] + 75) < 1300]
            verts = pack_vertices(mesh(f"tree{i}"))
            f.write(struct.pack("<II", verts.size, len(inst)))
            f.write(verts.tobytes())
            f.write(inst.tobytes())
    target.with_suffix(".tmp").replace(target)
    print("Trees", first_tree, last_tree, target.stat().st_size)
    print(len(total), "cells", len(data), "triangles", flush=True)
    # Centre 5.85 km of the land-cover atlas and a linear-light binned sky.
    Image.MAX_IMAGE_PIXELS = 16384**2
    with Image.open(CACHE / "ground.jpg") as img:
        img.draft("RGB", (8192, 8192))
        assert img.size == (8192, 8192)
        ground = np.asarray(img.crop((2560, 2560, 5632, 5632))).copy()
        ground &= 252
    src = np.memmap(CACHE / "sky.rgba16", "<f2", "r").reshape(2051, 8192, 4)
    sky = src[:2048, :, :3].reshape(512, 4, 2048, 4, 3).mean((1, 3), dtype="f4")
    sky = np.rint(np.sqrt(sky.clip(0, 4)) * 127.5).astype("u1")
    dest = OUT / "quay.ikp"
    with dest.with_suffix(".tmp").open("wb") as out, gzip.GzipFile(
        "", mode="wb", fileobj=out, mtime=0, compresslevel=5
    ) as f:
        f.write(struct.pack("<4sII", b"IKP1", len(total), len(data) * 3))
        for array in (total, data, ground, sky):
            f.write(array.tobytes())
    dest.with_suffix(".tmp").replace(dest)
    print(dest, dest.stat().st_size)
    detail_layer()


if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--east-bank", action="store_true", help="check the baked figures without rebuilding")
    if parser.parse_args().east_bank:
        east_bank_runs()
    else:
        build()
