"""Verify orientation and continuity of the Paris trim layers. CPU only."""

import struct
import zlib

import numpy as np
from paris_architecture import FINE, INDEX, ROOT, STREET, VERTEX, survey, unit
from paris_modenatures import QUARTER


def load(path):
    with path.open("rb") as f:
        magic, count = struct.unpack("<4sI", f.read(8))
        if magic != b"IKA1" or not 0 < count <= 4096:
            raise ValueError("Invalid trim archive")
        directory = [INDEX.unpack(f.read(INDEX.size)) for _ in range(count)]
        chunks = []
        for reach, size, packed, *_ in directory:
            data = zlib.decompress(f.read(packed))
            chunk = np.frombuffer(data, VERTEX).reshape(size, 3)
            if reach not in (58, 132) or not np.isin(chunk["id"], (0, 8, 32)).all():
                raise ValueError("Unexpected draw group or material")
            chunks.append(chunk)
        if f.read(1):
            raise ValueError("Trailing trim data")
    return np.concatenate(chunks), np.asarray(directory)


def haussmann_wall():
    # The only open backs must be contained in this solid support.
    for block in survey(ROOT):
        p = block["p"]
        keep = (
            (block["id"][:, 0] == 15)
            & (abs(p[:, 0, 0] - 3327.2) < 0.002)
            & (abs(p[:, 1, 0] - 3266.4) < 0.002)
            & (block["tag"][:, 0] == 22)
            & (p[:, 0, 1] == p[:, 1, 1])
        )
        if keep.any():
            a, b, c = p[keep][0].astype(float)
            return a, b, c
    raise ValueError("Missing Haussmann wall")


def check_support(points):
    a, b, c = haussmann_wall()
    along = unit(b - a)
    outward = unit(np.cross(along, c - a))
    height = points[:, 1]
    across = (points - a) @ along
    depth = (a - points) @ outward
    if not (
        ((height >= a[1]) & (height <= c[1])).all()
        and ((across > 0) & (across < np.linalg.norm(b - a))).all()
        and (abs(depth - 0.012) < 0.0002).all()
    ):
        raise ValueError("An open profile is exposed")
    return depth


def check(mesh, directory):
    # Connect faces using exact stored corners, across IKA1 page boundaries.
    if len(directory) != 34 + 2 * len(QUARTER):
        raise ValueError("Missing or repeated street frontage")
    offset = int(directory[:34, 1].sum())
    for i, (x, z, end_x, end_z, *_) in enumerate(QUARTER):
        start = np.array([x, z])
        axis = np.array([end_x, end_z]) - start
        tangent = unit(axis)
        normal = np.array([-tangent[1], tangent[0]])
        for lod, reach in enumerate((STREET, FINE)):
            row = directory[34 + 2 * i + lod]
            span = int(row[1])
            part = mesh[offset : offset + span]
            offset += span
            points = part["p"].reshape(-1, 3).astype(float)
            ground = points[:, [0, 2]] - start
            across, depth = ground @ tangent, ground @ normal
            if (
                row[0] != reach
                or span > 6500
                or span == 0
                or part["tag"].any()
                or points[:, 1].min() < 10.60
                or across.min() <= 0
                or across.max() >= np.linalg.norm(axis)
                or depth.min() < -0.06
                or depth.max() > 0.56
            ):
                raise ValueError(f"Out-of-bounds street ornaments near {x} {z}")
    p = mesh["p"]
    positions = p.astype(float)
    a, b, c = positions.transpose(1, 0, 2)
    normal = np.cross(b - a, c - a)
    length = np.linalg.norm(normal, axis=1)
    if not (length > 1e-7).all():
        raise ValueError("Degenerate triangle")
    packed = np.rint(normal * (127 / length[:, None]))
    if (packed[:, None] != mesh["n"]).any():
        raise ValueError("Winding disagrees with a packed vertex normal")
    edges = {}
    for i, face in enumerate(p):
        for start, end in zip(face, face[[1, 2, 0]], strict=True):
            edge = (start.tobytes(), end.tobytes())
            if edge in edges:
                raise ValueError("Repeated half-edge or flipped face")
            edges[edge] = i
    adjacent = [[] for _ in p]
    border = []
    for (u, v), i in edges.items():
        other = edges.get((v, u))
        if other is None:
            border.append(np.frombuffer(u, dtype="<f4"))
        else:
            adjacent[i].append(other)
    depth = check_support(np.array(border))

    # Checking each connected solid separately catches a completely inverted
    # volume, even when its normals were regenerated from inverted triangles.
    visited = set()
    boxes = profiles = 0
    owner = np.repeat(np.arange(len(directory)), directory[:, 1].astype(int))
    split = set()
    shared = 0
    for first in range(len(p)):
        if first in visited:
            continue
        visited.add(first)
        faces = [first]
        for k in faces:
            for j in adjacent[k]:
                if j not in visited:
                    faces.append(j)
                    visited.add(j)
        parts = tuple(sorted(set(owner[faces])))
        if len(parts) > 1:
            shared += 1
            split.add(parts)
        centre = positions[faces].mean(axis=(0, 1))
        if not (np.einsum("ij,ij->i", a[faces] - centre, normal[faces]) > 0).all():
            raise ValueError(f"Inverted solid at face {first}")
        if all(len(adjacent[k]) == 3 for k in faces):
            boxes += 1
        else:
            profiles += 1
    print(
        f"{len(p)} outward triangles, {boxes} closed solids, {profiles} wall-backed profiles"
    )
    print(
        f"{len(border)} border edges, depth {1000 * min(depth):.3f} to {1000 * max(depth):.3f} mm"
    )
    print(f"{shared} solids crossing block boundaries")
    return a, normal, directory, split


def count_rear(a, normal, directory, split):
    # Poses from the v126 survey. Totals precede range and frustum rejection.
    for label, start, travel, side in (
        (
            "Haussmann",
            [3280, 15, -1743.2],
            [30, 2, 6.6],
            (a[:, 0] > 3000) & (a[:, 0] < 3500),
        ),
        ("Rivoli", [2818, 16, -881], [28, 2, 16], a[:, 0] < 3000),
    ):
        points, n = a[side], normal[side]
        counts = []
        previous = np.zeros(len(directory), dtype=bool)
        for t in np.linspace(0, 1, 96):
            eye = start + t * np.asarray(travel)
            nearest = np.clip(eye, directory[:, 3:6], directory[:, 6:9])
            distance = np.linalg.norm(eye - nearest, axis=1)
            previous = distance <= directory[:, 0] + previous * 8
            for ids in split:
                active = previous[list(ids)]
                if active.any() and not active.all():
                    raise ValueError(f"{label} would draw part of one solid at {t}")
            counts.append(np.count_nonzero(np.einsum("ij,ij->i", eye - points, n) < 0))
        print(
            f"{label}: {min(counts)} to {max(counts)} of {len(points)} rear triangles, mean {np.mean(counts) / len(points):.2%}"
        )


if __name__ == "__main__":
    count_rear(*check(*load(ROOT / "modenatures.ikd")))
