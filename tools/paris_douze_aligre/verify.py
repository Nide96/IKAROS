"""Conservative flight clearances in the decoded overlay, in metres. No renderer."""

import argparse
import struct
import zlib
from pathlib import Path

import numpy as np
from paris_architecture import ROOT, VERTEX
from paris_douze_aligre import hall, viaduc


def boxes(p, low, high, name):
    # Separating-axis test between a swept rectangular corridor and each triangle.
    # Apply it also to the LOD details when present. No sampling along the route.
    a = np.asarray(low)
    b = np.asarray(high)
    mask = ((p.max(1) >= a) & (p.min(1) <= b)).all(1)
    if mask.any():
        d = (b - a) / 2
        t = p[mask] - (a + b) / 2
        edges = t - np.roll(t, 1, 1)
        axes = [np.cross(edges[:, 0], edges[:, 1])]
        axes.extend(
            np.cross(edge, world)
            for edge in edges.transpose(1, 0, 2)
            for world in np.eye(3)
        )
        separated = np.zeros(len(t), bool)
        for axis in axes:
            r = abs(axis) @ d
            q = np.sum(axis[:, None, :] * t, axis=-1)
            separated |= (q.min(1) > r) | (q.max(1) < -r)
        bad = t[~separated] + (a + b) / 2
        if len(bad):
            raise ValueError(
                f"{name}: {len(bad)} triangles inside corridor. First is {bad[0]}"
            )
    print(name, low, high, "clear")


def unpack_trees(instances):
    """Mirror Metro::load for position, instance yaw and scale, including foliage."""
    with (ROOT / "metro.iks").open("rb") as f:
        magic, _, _, atlas = struct.unpack("<4sIII", f.read(16))
        assert magic == b"IKS3"
        f.seek(atlas, 1)
        models = []
        for _ in range(3):
            n = struct.unpack("<I", f.read(4))[0]
            assert 0 < n <= 512 and n % 3 == 0
            models.append(
                np.fromfile(f, VERTEX, count=n)["p"].reshape(-1, 3, 3).astype(float)
            )
    faces = []
    for tree in instances:
        x, h, z, scale, angle, _, _, _, model = tree
        p = models[int(model) - 5].copy()
        c, s = np.cos(angle), np.sin(angle)
        p[:, :, ::2] = p[:, :, ::2] @ np.array([[c, -s], [s, c]])
        faces.append(p * scale + [x, h, z])
    return np.vstack(faces)


def verify(path):
    faces = []
    trees = []
    count = 0
    opal = 0
    with path.open("rb") as f:
        magic, base, records = struct.unpack("<4sII", f.read(12))
        assert magic == b"IKH1" and 0 < records <= 2048
        last = 0
        for i, _, _, kind, depth, n, size, *bounds in struct.iter_unpack(
            "<7I6f", f.read(records * 52)
        ):
            assert i > last and 0 < n <= 50000 and 0 < size <= 4000000
            last = i
            raw = zlib.decompress(f.read(size))
            if kind == 3:
                trees.append(np.frombuffer(raw, "<f4").reshape(n, 9))
                continue
            if i < base:
                continue
            f3 = np.frombuffer(raw, VERTEX).reshape(n, 3)
            assert kind in (1, 2) and (
                depth == 0 or (kind == 2 and 32 <= depth <= 300 and n <= 7000)
            )
            opal += int(np.sum((f3["id"][:, 0] == 0) & (f3["tag"][:, 0] == 231)))
            p = f3["p"].astype(float)
            assert np.isfinite(p).all()
            a, b, c = p.transpose(1, 0, 2)
            cross = np.cross(b - a, c - a)
            assert (np.sum(cross * f3["n"][:, 0], axis=1) > 0).all()
            faces.append(p)
            if kind == 1:
                count += n
        assert not f.read(1)
    p = np.vstack(faces)
    idx = np.lexsort(np.moveaxis(p, -1, 0), axis=-1)
    sorted_p = np.take_along_axis(p, idx[:, :, None], axis=1)
    assert len(p) == len(np.unique(sorted_p.reshape(-1, 9), axis=0))
    print(
        "New triangles",
        len(p),
        "permanent",
        count,
        "zero-area, duplicate or reversed normals",
        0,
    )
    assert opal >= 700
    print("Hall interior opal lighting and windows", opal)
    m = p.mean(axis=1)
    market = p[(m[:, 0] > 6380) & (m[:, 0] < 6522) & (m[:, 2] < 1020)]
    hall_p = market.copy()
    hall_p[:, :, :2] = (market[:, :, ::2] - hall.ORIGIN) @ hall.ROT.T
    hall_p[:, :, 2] = market[:, :, 1]
    boxes(
        hall_p,
        (0.75, -22, 10.22),
        (1.72, 22, 11.38),
        "Beauvau, from one portal to the opposite one",
    )
    boxes(hall_p, (-28, 0.75, 10.22), (28, 1.49, 11.38), "Beauvau, transverse aisle")
    # Four overlapping corridors form a complete circuit around the fountain.
    for a, b in [(-2.01, -0.74), (0.74, 2.01)]:
        boxes(hall_p, (a, -2.01, 10.22), (b, 2.01, 11.38), "Fountain side")
        boxes(hall_p, (-2.01, a, 10.22), (2.01, b, 11.38), "Fountain face")
    boxes(hall_p, (-23, 29.5, 7.49), (23, 32.5, 10.43), "Outdoor market pedestrians")
    t = np.vstack(trees)
    uv = viaduc.local(t[:, [0, 2]])
    elevated = (
        (abs(t[:, 1] - viaduc.WALK) < 0.24)
        & (abs(uv[:, 1]) < viaduc.WIDTH)
        & (uv[:, 0] > viaduc.START)
        & (uv[:, 0] < viaduc.END)
    )
    assert elevated.sum() == 136
    assert (abs(uv[elevated, 1]) >= 3.42).all()
    v = np.vstack((p[(m[:, 2] > 800) & (m[:, 0] < 6800)], unpack_trees(t)))
    vp = v.copy()
    vp[:, :, :2] = viaduc.local(v[:, :, ::2])
    vp[:, :, 2] = v[:, :, 1]
    boxes(
        vp, (-308, -0.79, 16.91), (571, 0.79, 19.37), "Path beneath five rose trellises"
    )
    # Reference camera +/- 0.26 m swept along the initial and final
    # frame positions, rounded outwards in the rotated coordinate frame.
    boxes(
        vp,
        (129.07, -1.15, 19.1),
        (139.2, -0.34, 20.13),
        "Promenade camera with tree crowns",
    )
    # The rear sidewalk turns west at Hennel. A street tree stands just
    # outside the arch, on the right when walking from avenue Daumesnil.
    boxes(vp, (411.25, -5.0, 9.73), (419.6, 5.0, 12.92), "Passage Hennel")
    boxes(vp, (413.78, -8, 9.73), (415.74, 8, 12.92), "Approach across the sidewalks")
    for x in viaduc.STAIRS:
        boxes(
            vp,
            (x - 0.86, -4.05, viaduc.WALK - 0.98),
            (x + 0.86, -2.14, viaduc.WALK + 0.21),
            "Landing aperture",
        )
    for x in viaduc.STAIRS:
        assert not np.any(
            (uv[elevated, 0] > x - 8.8)
            & (uv[elevated, 0] < x + 1.3)
            & (uv[elevated, 1] < 0)
        )
    print("Walkway trunks anchored to both beds", int(elevated.sum()))


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("file", nargs="?", type=Path, default=ROOT / "aligre.ikh")
    verify(p.parse_args().file)
