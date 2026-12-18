"""Perth 0.4 • independent compressed city blocks and traffic from the pinned geographic layers."""

import itertools
import struct
import zlib

import numpy as np
from PIL import Image


def traffic(a):
    # Consecutive cars with identical velocity describe straight sections of the same lane.
    # Limit animation to verified single-file groups of 3+ compact cars on gentle grades.
    v = a[:, 0, 10:12]
    ends = np.r_[0, np.flatnonzero((v[:-1] != v[1:]).any(1)) + 1, len(a)]
    # Pinned life.bin triangle offsets. Leave these groups parked: the metre-by-metre
    # clearance scan encounters obstacles or a change of grade on part of the loop.
    parked = {
        78544,
        82974,
        110628,
        124340,
        124628,
        139016,
        191110,
        196908,
        210998,
        268838,
        278218,
        321118,
        321800,
        322088,
        324982,
        345644,
        350094,
        351548,
        415586,
        431620,
        451192,
        466976,
        474302,
        482972,
        484542,
    }
    moving = np.zeros(len(a), dtype=bool)
    lanes = []
    for i, j in itertools.pairwise(ends):
        if i in parked or not (288 <= j - i <= 960 and (j - i) % 96 == 0):
            continue
        cars = a[i:j].reshape(-1, 288, 16)
        p = cars[:, :, :3]
        center = (p.min(1) + p.max(1)) * 0.5
        speed = np.linalg.norm(v[i])
        if speed < 0.1 or (p[:, :, 1].min(1) < 0).any():
            continue
        axis = v[i] / speed
        xz = center[:, [0, 2]]
        along = (xz - xz[0]) @ axis
        length = along[-1]
        if length < 35 or length > 240 or np.min(np.diff(along)) < 7:
            continue
        if np.max(np.abs(xz - xz[0] - along[:, None] * axis)) > 0.45:
            continue
        y = p[:, :, 1].min(1)
        slope = (y[-1] - y[0]) / length
        if abs(slope) > 0.07 or np.max(np.abs(y - y[0] - slope * along)) > 0.16:
            continue
        moving[i:j] = True
        velocity = np.array([axis[0], slope, axis[1]])
        # Extend by one spacing to keep a gap when vehicles wrap to the start.
        length += np.min(np.diff(along))
        for car, c, u in zip(cars, center, along):
            lanes.append((car, c, velocity, u, length, np.clip(speed * 6.0, 4.0, 14.0)))
    return moving, lanes


def write_metro(cache, out, mesh, pack, moving, lanes):
    dest = out / "metro.iks"
    blocks = []

    def group(pos, data, kind, pitch):
        ids = np.floor(pos[:, [0, 2]] / pitch).astype("i4")
        keys = ids[:, 0] * 2048 + ids[:, 1]
        order = np.argsort(keys, kind="stable")
        cut = np.r_[0, np.flatnonzero(np.diff(keys[order])) + 1, len(keys)]
        for i, j in itertools.pairwise(cut):
            block = data[order[i:j]]
            if kind == 3:
                xyz = block[:, :3]
                radius = float(block[:, 3].max()) * 20
            else:
                xyz = block["pos"].reshape(-1, 3)
                radius = 0.0
            raw = block.tobytes()
            compressed = zlib.compress(raw, 5)
            blocks.append(
                (
                    struct.pack(
                        "<III6f",
                        kind,
                        len(block),
                        len(compressed),
                        *(xyz.min(0) - radius),
                        *(xyz.max(0) + radius),
                    ),
                    compressed,
                )
            )

    geo = mesh("geo")
    pos = geo[:, :, :3].mean(1)
    d = np.hypot(pos[:, 0] - 76, pos[:, 2] + 75)
    land = geo[:, 0, 3] == 5
    for kind, mask in [(0, land & (d >= 4550) & (d < 10000)), (1, ~land & (d >= 2550))]:
        group(pos[mask], pack(geo[mask]), kind, 384)
    life = mesh("life")
    pos = life[:, :, :3].mean(1)
    mask = (np.hypot(pos[:, 0] - 76, pos[:, 2] + 75) >= 1140) & ~moving
    group(pos[mask], pack(life[mask]), 2, 192)
    trees = []
    for i in range(12):
        inst = np.fromfile(cache / f"tree{i}.inst", "<f4").reshape(-1, 8)
        keep = np.hypot(inst[:, 0] - 76, inst[:, 2] + 75) >= 1300
        inst = inst[keep]
        trees.append(
            np.column_stack((inst, np.full(len(inst), 5 + i % 3, dtype="<f4")))
        )
    trees = np.concatenate(trees)
    group(trees[:, :3], trees, 3, 128)
    Image.MAX_IMAGE_PIXELS = 16384**2
    with Image.open(cache / "ground.jpg") as img:
        img.draft("RGB", (4096, 4096))
        assert img.size == (4096, 4096)
        atlas = np.asarray(img).copy()
        atlas &= 252
        atlas = zlib.compress(atlas.tobytes(), 5)
    print(
        "Metro",
        len(blocks),
        "blocks",
        len(trees),
        "outer trees",
        len(lanes),
        "moving cars",
    )
    with dest.with_suffix(".tmp").open("wb") as f:
        f.write(struct.pack("<4sIII", b"IKS1", len(blocks), len(lanes), len(atlas)))
        f.write(atlas)
        for i in (5, 6, 7):
            model = pack(mesh(f"tree{i}"))
            f.write(struct.pack("<I", model.size))
            f.write(model.tobytes())
        for car, c, velocity, u, length, speed in lanes:
            f.write(struct.pack("<9f", *c, *velocity, u, length, speed))
            f.write(pack(car.reshape(-1, 3, 16)).tobytes())
        for desc, _ in blocks:
            f.write(desc)
        for _, data in blocks:
            f.write(data)
    dest.with_suffix(".tmp").replace(dest)
    print(dest, dest.stat().st_size)
