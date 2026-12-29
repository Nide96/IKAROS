"""Verify orientation and continuity of the Paris trim layers. CPU only."""

import csv
import hashlib
import struct
import zlib
from pathlib import Path

import numpy as np
from paris_architecture import FINE, INDEX, ROOT, STREET, VERTEX, frame, survey, unit
from paris_modenatures import QUARTER, survey_walls
from paris_serie import (
    ANCHORS,
    PAINTED_RAIL_WALLS,
    PRESERVED_SERIES,
    PREVIOUS_WALLS,
    blocks,
    check_series,
)

PILOT_BLOCKS = 50


def read_block(f, row, i):
    reach, size, packed, *bounds = row
    if not (0 < size <= 6500 and 0 < packed <= 512 * 1024):
        raise ValueError(f"Invalid trim page size at {i}")
    if reach not in (STREET, FINE) or (i >= 34 and reach != (STREET, FINE)[i % 2]):
        raise ValueError(f"Unexpected draw radius at {i}")
    stream = zlib.decompressobj()
    expected = size * 3 * VERTEX.itemsize
    raw = stream.decompress(f.read(packed), expected + 1)
    if not stream.eof or stream.unused_data or len(raw) != expected:
        raise ValueError(f"Invalid compressed payload at {i}")
    chunk = np.frombuffer(raw, VERTEX).reshape(size, 3)
    if chunk["tag"].any() or not np.isin(chunk["id"], (0, 8, 32)).all():
        raise ValueError(f"Unexpected trim material at {i}")
    points = chunk["p"].reshape(-1, 3)
    actual = np.concatenate((points.min(0), points.max(0)))
    if not np.array_equal(actual, bounds) or not (abs(actual) <= 8192).all():
        raise ValueError(f"Incorrect trim bounds at {i}")
    return chunk


def series_anchors():
    """Read each final IKS3 or IKH1 page once, rejecting replaced district walls."""
    with ANCHORS.open(newline="") as f:
        rows = list(csv.DictReader(f))
    check_series(rows)
    for walls, release in ((500, "0.58"), (5000, "0.59"), (10000, "0.60")):
        with Path(__file__).with_name(f"paris_{walls}.csv").open(newline="") as f:
            if rows[:walls] != list(csv.DictReader(f)):
                raise ValueError(f"The first {walls} anchors differ from {release}")
    by_block = {}
    for r in rows:
        by_block.setdefault(int(r["block"]), []).append(r)
    anchors = {}
    seen = {tuple(np.round(spec[:4], 2)) for spec in QUARTER}
    for block, mesh in blocks(by_block):
        for r in by_block[block]:
            index = int(r["triangle"])
            t, other = mesh[index : index + 2]
            a, b, c = t["p"].astype(float)
            d = other["p"][2].astype(float)
            uv = t["uv"].astype(float)
            bays, floors, first = (int(r[k]) for k in ("bays", "floors", "first"))
            coords = (a[0], a[2], b[0], b[2])
            key = tuple(np.round(coords, 2))
            if (
                key in seen
                or index < 0
                or coords != tuple(float(r[k]) for k in ("x", "z", "u", "v"))
                or not (mesh["id"][index : index + 2] == 15).all()
                or not (t["tag"] == int(r["tag"])).all()
                or int(r["tag"]) % 16 != int(r["style"])
                or not 0 <= int(r["style"]) <= 8
                or not np.array_equal(other["p"][:2], [a, c])
                or not np.array_equal(a[[0, 2]], d[[0, 2]])
                or not np.array_equal(b[[0, 2]], c[[0, 2]])
                or not a[1] == b[1] < c[1] == d[1] == float(r["top"])
                or not np.array_equal(
                    uv, [[0, uv[0, 1]], [bays, uv[0, 1]], [bays, floors]]
                )
                or not (3 <= bays <= 7 and max(2, uv[0, 1]) <= first <= floors - 3)
            ):
                raise ValueError(f"Unregistered or repeated wall {r['id']}")
            h = (c[1] - a[1]) / (floors - uv[0, 1])
            if not (abs(h - float(r["h"])) < 1e-8 and 2.6 <= h <= 4.1):
                raise ValueError(f"Incorrect storey height on wall {r['id']}")
            anchors[int(r["id"])] = (a, b, c, h, bays, floors, first, int(r["style"]))
            seen.add(key)
    if len(anchors) != len(rows):
        raise ValueError("Missing or replaced wall anchor")
    return anchors


def check_series_wall(pair, anchor, *, extension):
    a, b, c, h, bays, floors, first, style = anchor
    width = np.linalg.norm(b - a)
    origin = [a[0], c[1] - h * floors, a[2]]
    basis = frame(unit(np.cross(b - a, c - a)))
    street, fine = [(page["p"] - origin) @ basis.T for page in pair]
    for local in (street, fine):
        x, y, depth = local.reshape(-1, 3).T
        if not (
            0 < x.min() <= x.max() < width
            and first * h <= y.min() <= y.max() < floors * h
            and -0.03 <= depth.min() <= depth.max() <= 0.30
        ):
            raise ValueError("Trim escapes the upper-storey wall")
    # Independent probes in parisWall UV space. The coarse page contains
    # stonework, the fine page contains the two intersecting sash members.
    rise = h * (0.339, 0.339, 0.308, 0.302, 0.272, 0.272, 0.353, 0.339, 0.302)[style]
    centres = np.array(
        [
            ((j + 0.5) * width / bays, (k + 0.5) * h)
            for j in range(bays)
            for k in range(first, floors)
        ]
    )
    for local, dy, lo, hi in (
        (street, -rise - 0.02, 0.10, 0.18),
        (street, rise + 0.04, 0.10, 0.11),
        (street, 0, 0, 0),
        (fine, 0, 0.062, 0.066),
        (fine, 0.127 * h, 0.077, 0.082),
    ):
        for depth in front_depth(local, centres + [0, dy]):
            if not lo <= depth <= hi:
                raise ValueError(f"Bay depth {depth:.4f}, expected {lo}..{hi}")
    rail_probes = 0
    if extension and style not in (4, 5, 6):
        # The shader's grille must pass in front of the 64 mm mullion.
        # Probe both sides too, including the rows with curved guards.
        for dx in (-0.12, 0.0, 0.12):
            probes = centres + [dx * width / bays, -0.159 * h]
            for depth in front_depth(fine, probes):
                if not 0.076 <= depth <= 0.154:
                    raise ValueError(f"Missing or misplaced handrail at {depth:.4f} m")
            rail_probes += len(probes)
    return len(centres), rail_probes


def check_previous(f, directory):
    """Recreate every protected IKA1 index and its original compressed pages."""
    start = f.tell()
    for walls, (release, expected) in PRESERVED_SERIES.items():
        pages = PILOT_BLOCKS + 2 * walls
        digest = hashlib.sha256(struct.pack("<4sI", b"IKA1", pages))
        digest.update(directory[: pages * INDEX.size])
        for i in range(pages):
            size = INDEX.unpack_from(directory, i * INDEX.size)[2]
            if not 0 < size <= 512 * 1024:
                raise ValueError(f"Invalid compressed size at {i}")
            digest.update(f.read(size))
        if digest.hexdigest() != expected:
            raise ValueError(f"Changed index or compressed pages from {release}")
        f.seek(start)
        print(f"{pages} original pages, {release} archive SHA-256 {digest.hexdigest()}")


def load(path):
    """Audit the extension one wall at a time. Return only the original survey."""
    anchors = series_anchors()
    with path.open("rb") as f:
        magic, count = struct.unpack("<4sI", f.read(8))
        if magic != b"IKA1" or count != PILOT_BLOCKS + 2 * len(anchors):
            raise ValueError("Invalid trim archive")
        raw_directory = f.read(count * INDEX.size)
        if len(raw_directory) != count * INDEX.size:
            raise ValueError("Truncated trim directory")
        check_previous(f, raw_directory)
        directory = list(INDEX.iter_unpack(raw_directory))
        pilot = np.concatenate(
            [read_block(f, directory[i], i) for i in range(PILOT_BLOCKS)]
        )
        if len(pilot) != 72510 or zlib.crc32(pilot) != 0x0CA60B6E:
            raise ValueError("The original 50 trim blocks changed")
        previous_crc = zlib.crc32(pilot)
        triangles = windows = new_windows = new_triangles = rail_probes = new_rails = 0
        for i in range(PILOT_BLOCKS, count, 2):
            rows = directory[i : i + 2]
            wall = (i - PILOT_BLOCKS) // 2 + 1
            pair = [read_block(f, directory[j], j) for j in (i, i + 1)]
            mesh = np.concatenate(pair)
            if wall <= 500:
                previous_crc = zlib.crc32(mesh, previous_crc)
            try:
                bays, rails = check_series_wall(
                    pair, anchors[wall], extension=wall > PAINTED_RAIL_WALLS
                )
                rail_probes += rails
                check_geometry(mesh, np.asarray(rows), pilot=False)
            except ValueError as exc:
                raise ValueError(f"Wall {wall}, trim pages {i}/{i + 1}: {exc}") from exc
            windows += bays
            triangles += len(mesh)
            if wall > PREVIOUS_WALLS:
                new_rails += rails
                new_windows += bays
                new_triangles += len(mesh)
        if previous_crc != 0x6808FCB0:
            raise ValueError("Changed geometry in the 1,050 trim blocks from 0.58")
        if f.read(1):
            raise ValueError("Trailing trim data")
    print(
        f"{len(anchors)} street/close pairs, {windows} bays, {5 * windows} depth probes, {triangles} outward triangles"
    )
    print(
        f"{rail_probes} handrail probes across {rail_probes // 3} traditional windows"
    )
    print(
        f"Added in 0.61, {len(anchors) - PREVIOUS_WALLS} walls, {new_windows} bays, "
        f"{new_rails} handrail probes and {new_triangles} outward triangles"
    )
    return pilot, np.asarray(directory[:PILOT_BLOCKS])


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


def front_depth(triangles, probes):
    """Cast rays normal to one elevation. Zero means exposed shader."""
    a, b, c = triangles.transpose(1, 0, 2)
    b, c = b - a, c - a
    det = b[:, 0] * c[:, 1] - b[:, 1] * c[:, 0]
    facing = det > 1e-8
    a, b, c, det = a[facing], b[facing], c[facing], det[facing]
    for i in range(0, len(probes), 128):
        x, y = probes[i : i + 128, :2].T
        dx, dy = x[:, None] - a[:, 0], y[:, None] - a[:, 1]
        u = (dx * c[:, 1] - dy * c[:, 0]) / det
        v = (dy * b[:, 0] - dx * b[:, 1]) / det
        z = a[:, 2] + u * b[:, 2] + v * c[:, 2]
        inside = (u >= 0) & (v >= 0) & (u + v <= 1)
        yield from np.maximum(0, np.where(inside, z, 0).max(axis=1))


def check_bays(triangles, wall, spec):
    """Check the packed surface against the UVs and masks used by parisWall."""
    *_, pattern, bays, floors, first, finish = spec
    a, b, c = wall["p"].astype(float)
    pitch = np.linalg.norm(b - a) / bays
    h = (c[1] - a[1]) / (floors - float(wall["uv"][0, 1]))
    origin = [a[0], c[1] - h * floors, a[2]]
    local = (triangles - origin) @ frame(unit(np.cross(b - a, c - a))).T
    # Evaluate the shader in single precision independently of the cooker.
    n = unit(wall["n"][0].astype("f") / 127 + 0.00001)
    tag = np.floor(wall["rgb"][0, :2].astype("f") / 255 * 127)
    tag += np.floor(n[[0, 2]] * 4 + 0.001)

    seed = tag @ np.array([0.06711, 0.005837], dtype="f")
    block = np.float32(52.982) * (seed % np.float32(1)) % np.float32(1)
    plaster = pattern & 15 == 2
    half = pitch * (0.197 if plaster else 0.204 + 0.028 * block)
    rise = h * (0.308 if plaster else 0.339)
    ribbon = finish in ("ribbon", "loggia")
    probes = []
    for j in range(bays):
        x = (j + 0.5) * pitch
        for k in range(first, floors):
            mid = (k + 0.5) * h
            lo, hi = mid - rise, mid + rise
            # Limits are in metres. Below the sash, a curved guard may
            # be the first object hit instead of the timber.
            probes.append((x, mid, 0.052, 0.082))
            probes.append((x + 0.12, mid + 0.127 * h, 0.072, 0.091))
            if not ribbon:
                probes.extend(
                    [
                        (x + 0.115, lo + 0.025, 0.04, 0.168),
                        (x + 0.115, hi - 0.025, 0.04, 0.05),
                        (x + 0.133, lo - 0.022, 0.17, 0.18),
                        (x + 0.133, lo - 0.073, 0.11, 0.13),
                    ]
                )
            for sign in (-1, 1):
                probes.append((x + sign * half / 2, mid, 0, 0))
                if not ribbon:
                    probes.append((x + sign * (half - 0.015), mid, 0.05, 0.055))
                # Check both old shutter masks. The 64 rue Rambuteau
                # cladding must also be clear of raised wooden frames.
                for dy in (-0.285, -0.159, 0.019, 0.212, 0.288):
                    for dx in (0.047, 0.124, 0.198):
                        u = x + sign * (half + dx * pitch)
                        limit = 0.034 if finish == "cream" and dx > 0.1 else 0.56
                        probes.append((u, mid + dy * h, 0.023, limit))
    probes = np.asarray(probes)
    for depth, (x, y, near, far) in zip(
        front_depth(local, probes), probes, strict=True
    ):
        if not near <= depth <= far:
            raise ValueError(
                f"{finish} at {x:.3f}, {y:.3f}: expected {near}..{far}, got {depth}"
            )
    return len(probes)


def check(mesh, directory):
    # Connect faces using exact stored corners, across IKA1 page boundaries.
    if len(directory) != 34 + 2 * len(QUARTER):
        raise ValueError("Missing or repeated street frontage")
    _, anchors = survey_walls()
    probes = 0
    offset = int(directory[:34, 1].sum())
    for i, (x, z, end_x, end_z, *_) in enumerate(QUARTER):
        begin = offset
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
        probes += check_bays(
            mesh["p"][begin:offset], anchors[QUARTER[i]][0], QUARTER[i]
        )
    print(f"{probes} window depth probes")
    return check_geometry(mesh, directory, pilot=True)


def check_closed(points, positions, normal, split):
    """Match half-edges in both detail pages, then check every connected solid."""
    # Use exact bytes, including signed zeros, as in the original pilot check.
    corners = np.ascontiguousarray(points).view("V12").reshape(-1)
    unique, ids = np.unique(corners, return_inverse=True)
    u = ids.reshape(-1, 3).astype(np.int64)
    v = np.roll(u, -1, axis=1)
    forward = (u * len(unique) + v).ravel()
    reverse = (v * len(unique) + u).ravel()
    order = np.argsort(forward)
    back = np.argsort(reverse)
    sorted_edges = forward[order]
    if (sorted_edges[1:] == sorted_edges[:-1]).any():
        raise ValueError("Repeated half-edge or flipped face")
    if not np.array_equal(sorted_edges, reverse[back]):
        raise ValueError("Open solid in a new trim page")
    if ((order < 3 * split) != (back < 3 * split)).any():
        raise ValueError("Solid split between street and close detail")

    # Each face has exactly three neighbours. Propagate the lowest face index
    # per connected component without a Python walk over millions of edges.
    adjacent = np.empty_like(order)
    adjacent[order] = back // 3
    adjacent = adjacent.reshape(-1, 3)
    labels = np.arange(len(points))
    while True:
        nearest = np.minimum(labels, labels[adjacent].min(axis=1))
        if np.array_equal(labels, nearest):
            break
        labels = nearest[nearest]
    sums = np.column_stack(
        [np.bincount(labels, axis) for axis in positions.sum(axis=1).T]
    )
    centres = sums[labels] / (3 * np.bincount(labels)[labels, None])
    if not (np.einsum("ij,ij->i", positions[:, 0] - centres, normal) > 0).all():
        raise ValueError("Inverted solid in a new trim page")


def check_geometry(mesh, directory, *, pilot):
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
    if not pilot:
        return check_closed(p, positions, normal, int(directory[0, 1]))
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
    depth = check_support(np.array(border))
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
