"""Reduce district architecture already modelled in IKAROS for distant views."""

import struct
import zlib

import numpy as np

VERTEX = np.dtype(
    [("p", "<f4", 3), ("n", "3i1"), ("id", "u1"), ("rgb", "3u1"), ("rest", "V5")]
)
SECTION = struct.Struct("<7I6f")


def districts(folder):
    # The bulk terrain and roof overlays are already represented by the
    # terrain mesh and parcel index. The Montparnasse tower is permanently
    # resident, including its material-specific far proxy.
    bulk = {"toits.ikh", "faubourg.ikh", "vincennes.ikh", "maine.ikh"}
    for path in sorted(folder.glob("*.ikh")):
        if path.name in bulk:
            continue
        with path.open("rb") as stream:
            magic, base, n = struct.unpack("<4sII", stream.read(12))
            if magic != b"IKH1" or not 1 <= n <= 2048:
                raise ValueError(f"{path.name}: bad district header")
            entries = [SECTION.unpack(stream.read(SECTION.size)) for _ in range(n)]
            components = []
            for index, old, size, kind, detail, count, length, *_ in entries:
                # Take only new opaque buildings, never re-cut ground, tree
                # instances, detail layers, or replacement street blocks.
                # The Liberty sculpture consumes the solitary former housing
                # block on the tip of the island, not an appended slot.
                plinth = (
                    path.stem == "sommets" and index == 12650 and old == 10 and size > 0
                )
                if (index < base and not plinth) or kind != 1:
                    stream.seek(length, 1)
                    continue
                if ((old or size) and not plinth) or detail or not 1 <= count <= 50000:
                    raise ValueError(f"{path.name}: inconsistent district part")
                raw = zlib.decompress(stream.read(length))
                if len(raw) != count * 3 * VERTEX.itemsize:
                    raise ValueError(f"{path.name}: truncated district")
                part = np.frombuffer(raw, VERTEX).reshape(count, 3)
                if path.stem in ("sommets", "montmartre"):
                    # Individual sites kilometres apart must never share
                    # their transition distance or their maximum elevation.
                    yield f"{path.stem}-{index}", part
                else:
                    components.append(part)
            if stream.tell() != path.stat().st_size:
                raise ValueError(f"{path.name}: incomplete district")
        if components:
            yield path.stem, np.concatenate(components)


def silhouette(mesh, terrain):
    # Collapse details smaller than a pixel at roughly two kilometres.
    # Work across all parts of one building so internal seams stay welded.
    p = mesh["p"]
    x, _, z = p.mean(axis=1).T
    ix, iz = np.floor((x + 2048) / 2).astype(int), np.floor((z + 4096) / 2).astype(int)
    if np.any((ix < 0) | (ix >= 5120) | (iz < 0) | (iz >= 4096)):
        raise ValueError("District outside Paris")
    ground = np.maximum(0.0, terrain[iz, ix] * 0.1)
    height = p[:, :, 1].max(axis=1) - ground
    # Exclude trees, emissive signs, fountains, water and ground finishes.
    opaque = ~np.isin(mesh["id"][:, 0], [6, 14, 29, 30, 31, 32, 36, 37, 38])
    if not np.any(opaque & (height >= 8.0)):
        return
    keep = opaque & (height >= 1.8)
    xyz = p[keep].astype(float)
    rgb = mesh["rgb"][keep].astype(float)
    areas = np.linalg.norm(
        np.cross(xyz[:, 1] - xyz[:, 0], xyz[:, 2] - xyz[:, 0]), axis=1
    )
    # Keep narrow finials and ridge lines at the summit. The common class
    # key is computed from position alone, including duplicated roof seams.
    cloud = xyz.reshape(-1, 3)
    top = cloud[:, 1].max()
    fine = (cloud[:, 1] > top - 4.0) & (np.ptp(cloud[:, 1]) >= 18.0)
    width = np.where(fine, 0.40, 1.25)
    cells = np.rint(cloud / width[:, None]).astype(int)
    _, remap = np.unique(np.column_stack((cells, fine)), axis=0, return_inverse=True)
    remap = remap.ravel()
    weight = np.repeat(np.minimum(areas, 20.0) + 0.001, 3)
    total = np.bincount(remap, weight)

    def average(data):
        return np.column_stack(
            [np.bincount(remap, weight * a) / total for a in data.reshape(-1, 3).T]
        )

    # Snap to the actual packed grid *before* removing collapsed triangles.
    scale = np.array([4.0, 10.0, 4.0])
    nodes = np.rint(average(xyz) * scale).astype(np.int32)
    apex = cloud[:, 1].argmax()
    nodes[remap[apex]] = np.rint(cloud[apex] * scale).astype(np.int32)
    colours = np.rint(average(rgb)).astype("u1")
    faces = remap.reshape(-1, 3)
    a, b, c = nodes[faces].astype(np.int64).transpose(1, 0, 2)
    faces = faces[np.any(np.cross(b - a, c - a), axis=1)]
    if not len(faces):
        return
    # A thin finial can lose its entire shaft on the quarter-metre grid.
    # Extend its own surviving tip, never an adjacent tower or roof. Test
    # incident triangles after lifting to preserve the packed mesh contract.
    tip = nodes[remap[apex]]
    highest = faces.ravel()[nodes[faces.ravel(), 1].argmax()]
    gap = tip[1] - nodes[highest, 1]
    if 0 < gap <= 15 and np.max(np.abs(nodes[highest, ::2] - tip[::2])) <= 2:
        incident = faces[(faces == highest).any(axis=1)]
        nodes[highest, 1] += gap
        a, b, c = nodes[incident].astype(np.int64).transpose(1, 0, 2)
        if not np.all(np.any(np.cross(b - a, c - a), axis=1)):
            nodes[highest, 1] -= gap
    _, unique = np.unique(np.sort(faces, axis=1), axis=0, return_index=True)
    faces = faces[np.sort(unique)]
    indices, back = np.unique(faces.ravel(), return_inverse=True)
    return nodes[indices] / scale, colours[indices], back.reshape(-1, 3)


def split(points, faces):
    # Keep tile-local indices and the existing 512 m bounds cap. Cells
    # sharing an edge use the exact same quantised positions and colours.
    indices, back = np.unique(faces.ravel(), return_inverse=True)
    span = np.ptp(points[indices][:, [0, 2]], axis=0)
    if max(span) <= 512 and len(indices) <= 4096 and faces.size <= 16384:
        yield indices, back.reshape(-1, 3)
        return
    if len(faces) < 2:
        raise ValueError("Oversized district triangle")
    axis = 0 if span[0] >= span[1] else 2
    order = np.argsort(points[faces, axis].mean(axis=1), kind="stable")
    for group in np.array_split(order, 2):
        yield from split(points, faces[group])
