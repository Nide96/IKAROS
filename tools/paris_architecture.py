"""Build the Paris close-range architecture layer from the shipped surveys.

Run with Python and NumPy from the project root. Dimensions are metres.
Keep the IKS3 and IKP2 sources immutable so this can run without GIS tools.
"""

import argparse
import gzip
import itertools
import json
import struct
import zlib
from collections import Counter
from math import tau
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[1] / "assets/paris"
VERTEX = np.dtype(
    [
        ("p", "<f4", 3),
        ("n", "i1", 3),
        ("id", "u1"),
        ("rgb", "u1", 3),
        ("tag", "u1"),
        ("uv", "<f2", 2),
    ]
)
INDEX = struct.Struct("<3I6f")


def survey(root):
    """Read the exact baked facade heights and roof UVs (IKS3, whole blocks)."""
    source = root / "metro.iks"
    f = source.open("rb")
    try:
        magic, count, cars, atlas = struct.unpack("<4sIII", f.read(16))
        if magic != b"IKS3":
            raise ValueError("Expected Paris IKS3")
        f.seek(atlas, 1)
        for _ in range(3):
            f.seek(struct.unpack("<I", f.read(4))[0] * VERTEX.itemsize, 1)
        f.seek(cars * (36 + 288 * VERTEX.itemsize), 1)
        blocks = list(INDEX.iter_unpack(f.read(count * INDEX.size)))
        part = 0
        for layer, n, size, x, _, z, xx, _, zz in blocks:
            if f.tell() + size > 80 * 1024**2:
                f.close()
                part += 1
                f = source.with_name(f"{source.name}.{part}").open("rb")
            if layer != 1 or xx < 2200 or x > 4550 or zz < -1850 or z > 100:
                f.seek(size, 1)
                continue
            mesh = np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(n, 3)
            yield mesh
    finally:
        f.close()


def monuments(root):
    """Yield the resident full resolution meshes, in the atlas order."""
    sites = json.loads((root / "monuments.json").read_text())
    with gzip.open(root / "seine.ikp", "rb") as f:
        magic, count, _ = struct.unpack("<4sII", f.read(12))
        if magic != b"IKP2" or count != len(sites):
            raise ValueError("Expected Paris IKP2")
        table = list(struct.iter_unpack("<4I", f.read(count * 16)))
        for site, (_, n, _, _) in zip(sites, table, strict=True):
            yield (
                site["name"],
                np.frombuffer(f.read(n * VERTEX.itemsize), VERTEX).reshape(-1, 3),
            )


UP = np.array([0.0, 1.0, 0.0])
FINE, STREET, LANDMARK = 58, 132, 232
STONE = (8, (209, 195, 170))
EDGE = (8, (229, 218, 196))
IRON = (0, (42, 48, 49))
RAILING = (32, (51, 56, 59))
BRASS = (0, (183, 135, 67))
SCULPT = (21, (217, 204, 181))
ZINC = (0, (104, 115, 128))
QUAD = np.array([[0, 1, 2], [2, 3, 0]])
CORNERS = (
    np.array(
        [
            [-1, -1, -1],
            [1, -1, -1],
            [1, 1, -1],
            [-1, 1, -1],
            [-1, -1, 1],
            [1, -1, 1],
            [1, 1, 1],
            [-1, 1, 1],
        ]
    )
    * 0.5
)
BOX = CORNERS[
    np.array(
        [
            [0, 3, 2, 1],
            [4, 5, 6, 7],
            [0, 1, 5, 4],
            [2, 3, 7, 6],
            [1, 2, 6, 5],
            [0, 4, 7, 3],
        ]
    )[:, QUAD]
].reshape(-1, 3, 3)


def unit(v):
    return v / np.linalg.norm(v)


def frame(n):
    across = unit(np.cross(UP, n))
    return np.array([across, np.cross(n, across), n])


def landmark_frame(name, mesh):
    """Use the largest vertical panels of the actual IKP2 mesh for registration."""
    facing = [114, 0, 55] if name == "paris-arc-de-triomphe" else [-56, 0, 114]
    a, b, c = (
        mesh["p"][(mesh["n"][:, 0] == facing).all(axis=1)]
        .astype(float)
        .transpose(1, 0, 2)
    )
    normal = np.cross(b - a, c - a).sum(0)
    normal[1] = 0
    axes = frame(unit(normal) * np.sign(normal @ facing))
    points = mesh["p"].reshape(-1, 3) @ axes.T
    mid = (points.min(0) + points.max(0)) * [0.5, 0.0, 0.5]
    return mid @ axes, axes


class Geometry:
    """Small batches in a local right / up / outward frame. All surfaces are solid."""

    def __init__(self, origin, basis):
        self.origin = np.asarray(origin)
        self.basis = np.asarray(basis)
        self.batches = {}

    def add(self, faces, material, reach):
        self.batches.setdefault(reach, []).append(
            (np.asarray(faces).reshape(-1, 3, 3), material)
        )

    def box(self, at, size, material=STONE, reach=STREET):
        self.add(BOX * size + at, material, reach)

    def bar(self, a, b, thickness, depth, material=IRON, reach=FINE):
        # Rectangular stock in the local XY plane.
        v = np.subtract(b, a)
        u = unit(np.array([v[1], -v[0], 0.0]))
        axes = np.array([u * thickness, v, [0.0, 0.0, depth]])
        self.add(BOX @ axes + a + v * 0.5, material, reach)

    def profile(self, left, right, contour, material=EDGE, reach=STREET):
        # Walk from the bottom outwards and up, closing onto the supporting
        # wall. Each small trapezoid has its own end caps.
        contour = [(contour[0][0], -0.012), *contour]
        for (y, d), (top, far) in itertools.pairwise(contour):
            a, b, c, e = (
                (left, y, d),
                (right, y, d),
                (right, top, far),
                (left, top, far),
            )
            self.add(np.array([a, b, c, e])[QUAD], material, reach)
            if top > y:
                for x in (left, right):
                    side = np.array(
                        [(x, y, -0.012), (x, y, d), (x, top, far), (x, top, -0.012)]
                    )
                    self.add(
                        side[QUAD if x == left else QUAD[:, ::-1]], material, reach
                    )

    def emit(self, archive):
        for reach, batches in self.batches.items():
            local = np.concatenate([p for p, _ in batches])
            mesh = np.zeros((len(local), 3), dtype=VERTEX)
            mesh["p"] = local @ self.basis + self.origin
            a, b, c = mesh["p"].astype(float).transpose(1, 0, 2)
            norm = np.cross(b - a, c - a)
            length = np.linalg.norm(norm, axis=1)
            if not np.all(length > 1.0e-7):
                raise ValueError(f"Collapsed face near {self.origin}")
            mesh["n"] = np.rint(norm * (127 / length[:, None]))[:, None]
            counts = [len(p) for p, _ in batches]
            mesh["id"] = np.repeat([k for _, (k, _) in batches], counts)[:, None]
            mesh["rgb"] = np.repeat([rgb for _, (_, rgb) in batches], counts, axis=0)[
                :, None
            ]
            archive.setdefault(reach, []).append(mesh)


def pack(archive):
    # Bound upload time even when many consecutive properties have balconies.
    # Split by altitude too, so a ray in a shop never needs a roof BVH.
    blocks = []
    for reach, batches in sorted(archive.items()):
        mesh = np.concatenate(batches)
        centers = mesh["p"].mean(1)
        cells = np.floor(centers / [24, 14, 24]).astype(int)
        key = cells @ [1, 1000, 100000]
        order = np.argsort(key, kind="stable")
        for group in np.split(order, np.flatnonzero(np.diff(key[order])) + 1):
            for start in range(0, len(group), 6500):
                v = mesh[group[start : start + 6500]]
                lo, hi = v["p"].min((0, 1)), v["p"].max((0, 1))
                data = zlib.compress(v.tobytes(), 6)
                blocks.append((INDEX.pack(reach, len(v), len(data), *lo, *hi), data))
    if not 0 < len(blocks) <= 4096:
        raise ValueError("Invalid architecture block count")
    return struct.pack("<4sI", b"IKA1", len(blocks)) + b"".join(
        b"".join(group) for group in zip(*blocks)
    )


def balcony(g, width, count, y, depth, upper):
    # The existing photographic rail stays in the distance. Return both ends
    # to the wall, clear of the pipe, without extending over the cross streets.
    x0, x1 = 0.19, width - 0.15
    span = x1 - x0
    center = (x0 + x1) * 0.5
    g.profile(
        x0 - 0.025,
        x1 + 0.025,
        [
            (y - 0.22, 0.13),
            (y - 0.19, depth - 0.12),
            (y - 0.13, depth - 0.05),
            (y - 0.12, depth + 0.045),
            (y - 0.035, depth + 0.045),
            (y, depth),
            (y, -0.012),
        ],
    )
    z = depth - 0.071
    height = 0.87 if upper else 0.99
    for dy, h, w in [
        (0.098, 0.044, 0.055),
        (height - 0.16, 0.034, 0.045),
        (height, 0.066, 0.086),
    ]:
        g.box((center, y + dy, z), (span, h, w), RAILING)
        for end in (x0, x1):
            g.box((end, y + dy, 0.5 * z), (w, h * 0.94, z - 0.012), RAILING)
    for end in (x0, x1):
        for d in np.linspace(0.035, z, 4):
            g.box((end, y + height * 0.5, d), (0.048, height + 0.012, 0.051), RAILING)
    bays = 2 * count
    pitch = span / bays
    for i in range(bays):
        x = x0 + (i + 0.5) * pitch
        if i:
            g.box(
                (x - pitch * 0.5, y + height * 0.5, z), (0.054, height, 0.068), RAILING
            )
        # Repeated braced iron panels, with a brass boss at each centre.
        for sign in (-1, 1):
            g.bar(
                (x + sign * 0.2, y + 0.115, z),
                (x - sign * 0.2, y + height - 0.18, z),
                0.031,
                0.039,
                RAILING,
            )
        g.box(
            (x, y + height * 0.5 - 0.03, z + 0.018), (0.081, 0.081, 0.068), BRASS, FINE
        )
        steps = max(2, round((pitch - 0.45) / 0.42))
        for sign in (-1, 1):
            for dx in np.linspace(0.24, pitch * 0.5 - 0.17, steps):
                g.box(
                    (x + sign * dx, y + height * 0.5, z),
                    (0.029, height, 0.036),
                    RAILING,
                    FINE,
                )
        if upper or i % 2 == 0:
            g.box((x, y - 0.26, 0.2), (0.204, 0.237, 0.45), STONE, FINE)


def storefront(g, x, w, h, back, paint):
    # Match the actual glass and transoms in parisWall. Do not cover glass
    # with a second polygon or interfere with the portal at the end of a run.
    def trim(u, v, d, width, height, depth, finish=paint, reach=STREET):
        # Under the arcades the return pedestrian lane leaves only 9 cm
        # beyond its clearance envelope. Keep full relief over head height.
        if back and v * h - height / 2 < 2.85:
            d, depth = d * 0.36, depth * 0.36
        g.box((x + u * w, v * h, d - back), (width, height, depth), finish, reach)

    for s in (-1, 1):
        trim(s * 0.426, 0.475, 0.078, w * 0.062, h * 0.794, 0.182)
        trim(s * 0.425, 0.806, 0.116, w * 0.089, 0.152, 0.252, EDGE, FINE)
        trim(s * 0.241, 0.5, 0.049, 0.051, h * 0.752, 0.127, IRON)
        trim(s * 0.383, 0.486, 0.056, 0.025, h * 0.754, 0.131, BRASS, FINE)
        trim(s * 0.036, 0.306, 0.118, 0.026, h * 0.128, 0.031, BRASS, FINE)
        for y in (0.248, 0.363):
            trim(s * 0.036, y, 0.063, 0.029, 0.026, 0.148, BRASS, FINE)
    trim(0, 0.5, 0.053, 0.064, h * 0.776, 0.135)
    for y in (0.127, 0.627, 0.806):
        trim(0, y, 0.07, w * 0.801, 0.082, 0.177)
    trim(0, 0.063, 0.09, w * 0.921, h * 0.126, 0.207)
    trim(0, 0.916, 0.082, w * 0.914, h * 0.104, 0.204)
    trim(0, 0.967, 0.129, w * 0.951, 0.078, 0.297, EDGE)
    trim(0, 0.945, 0.186, w * 0.857, 0.028, 0.041, BRASS, FINE)


def fronts(walls, photos, archive, stats):
    first = 0
    palette = [(42, 70, 62), (57, 64, 78), (105, 52, 45), (86, 64, 48)]
    for i, wall in enumerate(walls):
        a, b = np.array(wall["edge"])
        width = np.linalg.norm(b - a)
        n = unit(np.array([a[1] - b[1], 0.0, b[0] - a[0]]))
        gallery = wall["gallery"]
        ids = range(first, first + len(wall["views"]))
        panels = photos[np.isin(photos["tag"][:, 0], list(ids))]
        first += len(ids)
        if len(panels) != len(ids) * 2:
            raise ValueError("Missing IKS3 facade")
        p = panels["p"].reshape(-1, 3)
        base = float(p[:, 1].min()) - (7.12 if gallery else 3.93)
        top = float(p[:, 1].max()) - base
        g = Geometry([a[0], base, a[1]], frame(n))
        count = max(1, round(width / (3.66 if gallery else 3.08)))
        pitch = width / count
        # A stepped drip and cavetto proud of the three pre-existing stone bands.
        g.profile(
            0.075,
            width - 0.075,
            [
                (top - 0.441, 0.115),
                (top - 0.388, 0.196),
                (top - 0.337, 0.29),
                (top - 0.204, 0.335),
                (top - 0.171, 0.429),
                (top - 0.091, 0.499),
                (top + 0.063, 0.499),
                (top + 0.105, 0.437),
                (top + 0.105, -0.012),
            ],
        )
        if gallery:
            balcony(g, width, count, 7.53, 0.81, False)
            balcony(g, width, count, top - 1.82, 0.572, True)
            stats["balconies"] += 2
            g.profile(
                0.162,
                width - 0.086,
                [
                    (12.14, 0.087),
                    (12.234, 0.23),
                    (12.31, 0.25),
                    (12.326, 0.205),
                    (12.326, -0.012),
                ],
            )
        for k in range(count):
            x = (k + 0.5) * pitch
            if gallery:
                # Deep rectangular window hoods on the two arcaded floors.
                g.profile(
                    x - 0.302 * pitch,
                    x + 0.302 * pitch,
                    [
                        (11.26, 0.072),
                        (11.49, 0.212),
                        (11.54, 0.317),
                        (11.64, 0.317),
                        (11.64, -0.012),
                    ],
                    STONE,
                    FINE,
                )
            for u in (-0.318, 0, 0.318):
                g.box(
                    (x + u * pitch, top - 0.489, 0.125),
                    (0.163, 0.195, 0.298),
                    STONE,
                    FINE,
                )
            storefront(
                g,
                x,
                pitch,
                5.33 if gallery else 3.93,
                3.82 if gallery else 0,
                (0, palette[(i + k // 3) % len(palette)]),
            )
        g.emit(archive)
        stats["shop_bays"] += count
        stats["facades"] += 1
    if first * 2 != len(photos):
        raise ValueError("Unexpected photo order")


def surfaces(root, walls):
    """Match only the surveyed properties. Retain the game's exact plane UVs."""
    photos, roofs = [], []
    for block in survey(root):
        ids = block["id"][:, 0]
        photos.append(block[ids == 26])
        roofs.append(block[(ids == 10) & (block["tag"][:, 0] >= 128)])
    roofs = np.concatenate(roofs)
    p = roofs["p"].mean(1)[:, [0, 2]]
    keep = np.zeros(len(p), bool)
    for wall in walls:
        a, b = np.array(wall["edge"])
        axis = unit(b - a)
        ids = np.flatnonzero(
            (np.abs(p - (a + b) * 0.5) < (np.linalg.norm(b - a) * 0.5 + 30)).all(axis=1)
        )
        x, z = ((p[ids] - a) @ np.column_stack([axis, axis[::-1] * [1, -1]])).T
        keep[ids[(x > -2) & (x < np.linalg.norm(b - a) + 2) & (z > -1) & (z < 26)]] = (
            True
        )
    return np.concatenate(photos), roofs[keep]


def pitches(roofs):
    """Gather coplanar triangles across sector seams by shared XYZ and metric UV."""
    selected = roofs[(roofs["tag"][:, 0] & 11) != 0]
    neighbors = {}
    for i, tri in enumerate(selected):
        for v in tri:
            neighbors.setdefault(
                (v["p"].tobytes(), v["tag"], v["uv"].tobytes()), []
            ).append(i)
    used = set()
    for i in range(len(selected)):
        if i in used:
            continue
        queue = [i]
        parts = []
        while queue:
            j = queue.pop()
            if j in used:
                continue
            used.add(j)
            parts.append(j)
            for v in selected[j]:
                queue.extend(neighbors[(v["p"].tobytes(), v["tag"], v["uv"].tobytes())])
        patch = selected[parts]
        uv = patch["uv"].astype(float)
        xyz = patch["p"].astype(float)
        a, b, c = xyz.transpose(1, 0, 2)
        normals = np.cross(b - a, c - a)
        if np.linalg.norm(normals, axis=1).sum() < 7:
            continue
        n = unit((normals * np.sign(normals[:, 1, None])).sum(0))
        if not 0.11 < n[1] < 0.81:
            continue
        basis = frame(n)
        # IKS3 keeps the original UV handedness even if the roof normal was
        # flipped upwards. Reflect U around zero (symmetric window grid).
        if np.ptp(xyz @ basis[0] - uv[:, :, 0]) > 0.054:
            uv[:, :, 0] *= -1
        offsets = xyz - uv @ basis[:2]
        origin = offsets.mean((0, 1))
        if abs(offsets - origin).max() > 0.027:
            continue
        yield Geometry(origin, basis), uv, int(patch["tag"][0, 0]), patch["rgb"][0, 0]


def inside(uv, points):
    """Point membership in the union. Retain the source courtyard holes."""
    inside = np.zeros(len(points), bool)
    for a, b, c in uv:
        m = np.array([b - a, c - a])
        if abs(np.linalg.det(m)) < 1.0e-6:
            continue
        u, v = ((points - a) @ np.linalg.inv(m)).T
        inside |= (u >= 0) & (v >= 0) & (u + v <= 1)
    return inside


def courses(g, uv, clay, tint):
    # Laid clay tiles and the bottom four courses of slate. Match the module
    # and half-tile offset of parisRoof, including its half-period seam.
    w, h = (0.24, 0.347) if clay else (0.222, 0.167)
    left, _ = uv.min((0, 1))
    right, high = uv.max((0, 1))
    count = 0
    for row in range(int(high / h) if clay else 4):
        y = h * (row + 0.5)
        centers = w * (
            np.arange(np.floor(left / w), np.ceil(right / w)) + 0.5 * (row % 2)
        )
        corners = np.array([[-0.5, 0], [0.5, 0], [0.5, 0.92], [-0.5, 0.92]]) * [w, h]
        q = corners + np.column_stack([centers, np.full_like(centers, y)])[:, None]
        valid = inside(uv, q.reshape(-1, 2)).reshape(-1, 4).all(1)
        centers = centers[valid]
        if not len(centers):
            continue
        # The lower edge and its return go into the underlying LiDAR plane.
        # Slightly raised nose, no parallel backing polygon.
        lift = 0.045 if clay else 0.024
        shape = np.array(
            [
                [-0.485 * w, 0, -0.013],
                [0.485 * w, 0, -0.013],
                [-0.485 * w, 0, lift],
                [0.485 * w, 0, lift],
                [-0.485 * w, h * 0.94, -0.013],
                [0.485 * w, h * 0.94, -0.013],
            ]
        )
        triangles = shape[
            [[0, 1, 3], [0, 3, 2], [2, 3, 5], [2, 5, 4], [0, 2, 4], [1, 5, 3]]
        ]
        starts = np.column_stack(
            [centers, np.full_like(centers, y), np.zeros_like(centers)]
        )
        g.add(starts[:, None, None] + triangles, (0, tuple(tint)), FINE)
        count += len(centers)
    return count


def rooflights(planes, archive, stats):
    for g, uv, tag, tint in pitches(planes):
        if tag & 8:
            lower, upper = uv[:, :, 0].min(), uv[:, :, 0].max()
            for i in range(int(np.floor(lower / 3.26)), int(np.ceil(upper / 3.26))):
                x = (i + 0.5) * 3.26
                # The four corners and the intermediate edge samples have
                # to fit the pitch. Keep the existing reflective glass.
                test = np.array(
                    [(x + a, b) for a in (-0.68, 0, 0.68) for b in (0.78, 1.76, 2.77)]
                )
                if not inside(uv, test).all():
                    continue
                for sign in (-1, 1):
                    g.box((x + sign * 0.512, 1.76, 0.076), (0.148, 1.763, 0.208), ZINC)
                    g.box(
                        (x + sign * 0.421, 1.76, 0.069),
                        (0.039, 1.49, 0.182),
                        IRON,
                        FINE,
                    )
                g.box((x, 0.947, 0.137), (1.262, 0.154, 0.324), ZINC)
                g.box((x, 2.565, 0.116), (1.235, 0.162, 0.291), ZINC)
                g.box(
                    (x, 2.673, 0.129), (1.306, 0.083, 0.32), (0, (137, 146, 153)), FINE
                )
                g.box((x, 1.76, 0.052), (0.049, 1.52, 0.144), IRON, FINE)
                g.box((x, 2.0, 0.058), (0.9, 0.047, 0.142), IRON, FINE)
                stats["rooflights"] += 1
        if tag & 7 in (1, 2):
            clay = tag & 7 == 1
            stats["clay_tiles" if clay else "slates"] += courses(g, uv, clay, tint)
        g.emit(archive)


def chimney(record, archive, stats):
    x, y, z, top, dx, dz, w, depth, hits = record
    if hits < 6 or not 0.84 < top - y < 3.81:
        raise ValueError("Chimney not supported by the cloud")
    g = Geometry([x, y, z], frame(unit(np.array([-dz, 0.0, dx]))))
    height = top - y
    body = height - 0.45
    brick = (0, (151, 99, 75))
    g.box((0, (body - 0.16) * 0.5, 0), (w, body + 0.16, depth), STONE)
    g.box((0, body - 0.109, 0), (w + 0.051, 0.089, depth + 0.051), brick)
    g.box((0, body + 0.021, 0), (w + 0.127, 0.094, depth + 0.127), EDGE)
    pots = max(2, round(w / 0.427))
    theta = np.arange(8) * (-tau / 8)
    radial = np.column_stack([np.cos(theta), np.zeros_like(theta), np.sin(theta)])
    for i in range(pots):
        pos = np.array([(i + 0.5) * w / pots - w * 0.5, height - 0.011 * (i % 3), 0])
        last = None
        for y, r, tint in [
            (-0.426, 0.152, brick),
            (-0.088, 0.118, brick),
            (-0.08, 0.146, brick),
            (0, 0.146, brick),
            (0, 0.087, brick),
            (-0.21, 0.087, IRON),
        ]:
            ring = pos + r * radial + y * UP
            if last is not None:
                bands = np.stack(
                    [last, np.roll(last, -1, 0), np.roll(ring, -1, 0), ring], axis=1
                )
                g.add(bands[:, QUAD], tint, STREET)
            last = ring
    g.emit(archive)
    stats["stacks"] += 1
    stats["pots"] += pots


def sculptures(root, sites, archive, stats):
    from paris_arc import reliefs
    from paris_sculptures import pediment

    for name, mesh in monuments(root):
        if name not in sites:
            continue
        data = sites[name]
        origin, basis = landmark_frame(name, mesh)
        if abs(mesh["p"][:, :, 1].max() - data["crown"]) > 1.1:
            raise ValueError(f"{name} crown is out of registration")
        if name == "paris-arc-de-triomphe":
            for hits, _, mid, _ in data["depth"]:
                if hits < 6 or abs(mid - 11.10) > 0.35:
                    raise ValueError("Check Arc spandrel depth")
            for face in (1, -1):
                g = Geometry(origin, basis * np.array([[face], [1], [face]]))
                reliefs(g, archive, VERTEX, LANDMARK, face < 0, stats)
        elif name == "paris-madeleine":
            hits, _, mid, high = data["depth"][0]
            if hits < 100 or abs(mid - 49.90) > 0.46:
                raise ValueError("Check Madeleine pediment depth")
            g = Geometry(origin, basis)
            scale = np.clip(high - 49.90, 0.72, 1.04)
            pediment().emit(g, archive, VERTEX, 49.90, scale, 1, LANDMARK)
            # Dentils under the two rakes.
            for side in (-1, 1):
                for i in range(24):
                    x = 0.42 + i * 0.747
                    y = data["crown"] - 0.461 - x * 0.321
                    g.box((side * x, y, 50.308), (0.31, 0.215, 0.382), SCULPT, STREET)
            g.emit(archive)
            stats["pediments"] += 1


def build(root=ROOT):
    walls = json.loads((root / "facades.json").read_text())["walls"]
    measured = json.loads(
        Path(__file__).with_name("paris_architecture.json").read_text()
    )
    photos, roofs = surfaces(root, walls)
    archive = {}
    stats = Counter()
    fronts(walls, photos, archive, stats)
    rooflights(roofs, archive, stats)
    for record in measured["stacks"]:
        chimney(record, archive, stats)
    sculptures(root, measured["sites"], archive, stats)
    for reach, batches in archive.items():
        stats[f"triangles_{reach}m"] = sum(map(len, batches))
    return pack(archive), stats


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "relief.ikd")
    args = parser.parse_args()
    data, stats = build()
    if not args.output.exists() or args.output.read_bytes() != data:
        temp = args.output.with_suffix(".ikd.tmp")
        temp.write_bytes(data)
        temp.replace(args.output)
    print(json.dumps(stats, indent=2))
    print(struct.unpack_from("<I", data, 4)[0], "blocks,", len(data), "bytes")
