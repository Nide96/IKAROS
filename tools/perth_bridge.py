"""Rebuild Elizabeth Quay's load-bearing parts without moving the walkway.

The 94 runs are derived by matching original triangles after the stable
spatial sort. Reuse 1,696 face slots for the arches, cables and piers,
and the existing 1,536 edge-beam faces for the continuous fascia and
intermediate handrail. The walking surface stays byte-for-byte identical.
See docs/v76 for photographic references and measured vs. modelled parts.
"""

import argparse
import gzip
import hashlib
import struct
from itertools import pairwise
from pathlib import Path

import numpy as np
from perth_pack import OUT, VERTEX, pack_vertices
from perth_pack import mesh as mesh_data

SOURCE = "128b10c0f0defcc4601b23a2766465391ad605192e9074a28815ac2045fd15dd"
STEEL = (9, (228, 231, 229))
SILVER = (9, (167, 180, 184))
WIRE = (9, (111, 121, 127))
CONCRETE = (0, (206, 204, 194))
UP = np.array([0.0, 1.0, 0.0])

# Original end points and crown of each inclined parabola. The deck
# attachments are paired measurements along the OUTER edge of the S.
SPANS = [
    (
        [
            [35.37645, 1.95, -108.44910],
            [59.41830, 22.0, -105.11920],
            [77.46015, 1.95, -89.38930],
        ],
        [
            [36.8004, 3.9398, -101.8192],
            [39.7889, 4.3643, -97.3264],
            [43.6081, 4.7546, -93.2977],
            [48.1029, 5.1028, -90.2237],
            [53.1218, 5.4015, -87.9989],
            [58.4504, 5.6445, -86.9780],
            [64.1347, 5.8269, -86.7294],
            [69.7689, 5.9448, -87.0843],
        ],
        [[31.52, 2.88, -107.78], [75.77, 5.52, -85.58]],
    ),
    (
        [
            [77.59546, 1.95, -81.59048],
            [91.66747, 22.0, -59.40105],
            [111.73949, 1.95, -49.61163],
        ],
        [
            [84.7026, 5.9448, -82.9578],
            [89.9911, 5.8269, -81.6605],
            [94.9626, 5.6445, -79.4445],
            [99.5489, 5.4015, -76.3696],
            [103.2355, 5.1028, -72.3614],
            [106.5612, 4.7546, -67.7158],
            [109.1399, 4.3643, -62.8594],
            [110.7408, 3.9398, -57.4052],
        ],
        [[79.33, 5.52, -85.41], [115.49, 2.88, -50.67]],
    ),
]


def unit(direction):
    return direction / np.linalg.norm(direction, axis=-1, keepdims=True)


def ring(c, u, v):
    return np.array([c - u - v, c + u - v, c + u + v, c - u + v])


class Mesh:
    def __init__(self):
        self.faces = []

    def quad(self, points, material, normals=None):
        p = np.asarray(points)
        if normals is None:
            normals = np.tile(unit(np.cross(p[1] - p[0], p[2] - p[0])), (4, 1))
        for selection in ([0, 1, 2], [0, 2, 3]):
            self.faces.append((p[selection], np.asarray(normals)[selection], *material))

    def sweep(self, loops, materials, smooth=False, caps=True):
        """Weld sections exactly. Only blend normals along the length of a plate."""
        if caps:
            self.quad(loops[0][::-1], materials[0])
        for j in range(4):
            i = (j + 1) % 4
            edge = loops[:, i] - loops[:, j]
            along = np.gradient((loops[:, j] + loops[:, i]) * 0.5, axis=0)
            normals = unit(np.cross(edge, along))
            for k, (a, b) in enumerate(pairwise(loops)):
                n = normals[[k, k, k + 1, k + 1]] if smooth else None
                self.quad([a[j], a[i], b[i], b[j]], materials[k], n)
        if caps:
            self.quad(loops[-1], materials[-1])

    def packed(self):
        p, n, mat, col = map(np.asarray, zip(*self.faces))
        a = np.zeros(p.shape[:2], dtype=VERTEX)
        a["pos"] = p
        a["n"] = np.rint(n * 127)
        a["id"] = mat[:, None]
        a["rgb"] = col[:, None, :]
        triangles = a["pos"].astype(float)
        cross = np.cross(
            triangles[:, 1] - triangles[:, 0], triangles[:, 2] - triangles[:, 0]
        )
        if not (np.sum(cross[:, None] * n, axis=-1) > 1.0e-7).all():
            raise ValueError("Degenerate or inverted bridge face")
        return a


def pier(mesh, foot, saddle):
    # The concrete cap uses the exact terminal section of the arch,
    # including its pitch. The second branch connects to the deck.
    shoe = foot.mean(axis=0)
    reach = unit((saddle - shoe) * [1, 0, 1])
    across = np.cross(reach, UP)
    origin = shoe + reach * 1.13
    knuckle = origin * [1, 0, 1] + UP * 0.82
    bottom = origin * [1, 0, 1] - UP * 0.62
    mid = ring(knuckle, across * 1.12, reach * 1.16)
    cap = foot if np.cross(foot[1] - foot[0], foot[2] - foot[0])[1] > 0 else foot[::-1]
    cap = min(
        (np.roll(cap, i, axis=0) for i in range(4)),
        key=lambda a: np.linalg.norm(a - mid),
    )
    mesh.sweep(
        np.array([ring(bottom, across * 1.15, reach * 1.19), mid, cap]), [CONCRETE] * 2
    )
    inner = shoe + reach * 0.15 - UP * 0.72
    rings = [
        ring(inner, across * 0.92, reach * 0.88),
        ring(inner * 0.48 + saddle * 0.52, across * 0.97, reach * 0.86),
        ring(saddle, across * 1.09, reach * 0.83),
    ]
    mesh.sweep(np.array(rings), [CONCRETE] * 2)


def span(mesh, definition):
    (a, crown, b), feet, seats = map(np.asarray, definition)
    lift = crown - 0.5 * (a + b)
    plane = unit(np.cross(b - a, lift))

    def centre(t):
        return a + (b - a) * t + 4 * t * (1 - t) * lift

    def tangent(t):
        return unit(b - a + 4 * (1 - 2 * t) * lift)

    # The outer foot meets a lower deck than the foot at mid-river.
    left = 0.022 if seats[0, 1] > 4 else 0.005
    right = 1 - (0.022 if seats[1, 1] > 4 else 0.005)
    loops = []
    for t in np.linspace(left, right, 61):
        normal = np.cross(plane, tangent(t))
        k = (2 * t - 1) ** 2
        loops.append(
            ring(centre(t), normal * (0.48 + 0.38 * k), plane * (0.54 + 0.23 * k))
        )
    # Ends embedded in the concrete. 60 spans with a continuous box
    # section replace 36 disconnected nine-sided cylinders per arch.
    mesh.sweep(np.array(loops), [STEEL] * 60, True, False)
    for t, foot in zip(np.linspace(0.13, 0.87, 8), feet, strict=True):
        start = centre(t)
        end = foot - UP * 0.208
        axis = unit(end - start)
        v = unit(np.cross(axis, tangent(t)))
        u = np.cross(v, axis)
        rings = [
            ring(start, u * 0.52, v * 0.125),
            ring(start + axis * 1.05, u * 0.112, v * 0.097),
            ring(start + axis * 1.46, u * 0.040, v * 0.040),
            ring(end - axis * 0.71, u * 0.040, v * 0.040),
            ring(end, u * 0.142, v * 0.134),
        ]
        mesh.sweep(np.array(rings), [STEEL, SILVER, WIRE, SILVER])
    for foot, seat in zip((loops[0], loops[-1]), seats, strict=True):
        pier(mesh, foot, seat)


def trim(deck):
    """Sweep both edge plates at the exact 65 joins of the retained deck."""
    mesh = Mesh()
    a, b = deck[:, 0, 0, :3], deck[:, -1, -1, :3]
    left = np.vstack((a, deck[-1, 0, 1, :3])).astype(float)
    right = np.vstack((b, deck[-1, 0, 2, :3])).astype(float)
    direction = unit(left - right)
    for i in range(len(deck)):
        for path, sign in ((left, 1), (right, -1)):

            def point(step, d, h, path=path, sign=sign, i=i):
                j = i + step
                return path[j] + direction[j] * (sign * d) + UP * h

            # Lower bevel, brushed side plate, cap and a slim second rail.
            contour = [(-0.06, -0.55), (0.223, -0.42), (0.234, -0.048), (-0.012, 0)]
            tube = [(0.032, 0.631), (-0.032, 0.631), (0, 0.695), (0.032, 0.631)]
            for outline, colour in ((contour, SILVER), (tube, STEEL)):
                for p, q in pairwise(outline):
                    corners = [point(0, *p), point(1, *p), point(1, *q), point(0, *q)]
                    mesh.quad(corners[::-1] if sign > 0 else corners, colour)
    return mesh.packed()


def original(path, source):
    with gzip.open(path, "rb") as f:
        magic, nc, nv = struct.unpack("<4sII", f.read(12))
        if (magic, nv) != (b"IKP1", 6983328) or nc > 50000:
            raise ValueError("Unexpected quay archive")
        levels = np.frombuffer(f.read(nc * 16), "<u4").reshape(nc, 4)
        sectors = np.r_[0, np.cumsum(levels[:-1, 3], dtype=np.int64)]
        data = np.frombuffer(f.read(nv * VERTEX.itemsize), VERTEX).reshape(-1, 3)
    x, y, z = data[:, 0]["pos"].T
    pick = np.flatnonzero((x > 20) & (x < 130) & (z < -22) & (z > -150) & (y < 25))
    locations = {data[i].tobytes(): int(i) for i in pick}
    slots = np.array([locations[t.tobytes()] for t in source])
    cells = np.searchsorted(sectors, 3 * slots, side="right") - 1
    if (3 * slots[:1696] + 3 > sectors[cells[:1696]] + levels[cells[:1696], 0]).any():
        raise ValueError("Not a permanent triangle")
    hits = np.sort(slots)
    if (
        len(set(slots)) != 3232
        or hashlib.sha256(data[hits].tobytes()).hexdigest() != SOURCE
    ):
        raise ValueError("Wrong set of bridge faces")
    return slots


def assign(old, new):
    """Match nearby old slots recursively to preserve sector locality."""
    if old.shape != new.shape:
        raise ValueError("Vertex budget changed")
    x = old["pos"].mean(1)
    y = new["pos"].mean(1)
    result = np.empty_like(new)

    def split(a, b):
        if len(a) == 1:
            result[a] = new[b]
            return
        axis = (np.ptp(x[a], axis=0) + np.ptp(y[b], axis=0)).argmax()
        a = a[x[a, axis].argsort(kind="stable")]
        b = b[y[b, axis].argsort(kind="stable")]
        j = len(a) // 2
        split(a[:j], b[:j])
        split(a[j:], b[j:])

    split(np.arange(len(x)), np.arange(len(y)))
    return result


def build(path):
    mesh = Mesh()
    for definition in SPANS:
        span(mesh, definition)
    landmarks = mesh_data("landmarks")
    deck = landmarks[55637:60501].reshape(64, 76, 3, 16)
    bands = deck[:, np.r_[4:16, 40:52]].reshape(-1, 3, 16)
    initial = pack_vertices(np.concatenate([landmarks[60501:62197], bands]))
    slots = original(OUT / "quay.ikp", initial)
    hits = np.sort(slots)
    runs = np.split(hits, np.where(np.diff(hits) > 1)[0] + 1)
    if len(runs) != 94:
        raise ValueError("Incorrect sector runs")
    arches = assign(initial[:1696], mesh.packed())
    packed = np.concatenate([arches, trim(deck[:, :2])])[np.argsort(slots)]
    with path.open("xb") as f, gzip.GzipFile("", mode="wb", fileobj=f, mtime=0) as out:
        out.write(b"IKV1")
        for run in runs:
            out.write(struct.pack("<II", 3 * run[0], 3 * len(run)))
        out.write(packed.tobytes())
    print(path, len(packed), "faces,", path.stat().st_size, "bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    build(parser.parse_args().output)
