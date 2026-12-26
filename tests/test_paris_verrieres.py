"""Regression test for z-fighting at the glazed gallery ends, on packed game data."""

import math
import struct
import unittest
import zlib

from test_paris_coeur import HEADER, PARIS, RECORD

# 24-byte vertex: position, packed normal, material and tint, tag and UV.
FACE = struct.Struct("<3f3x4s5x3f12x3f12x")
ZINC = bytes.fromhex("0a6a717b")
STONE = {
    bytes.fromhex("15ddd0b9"),
    bytes.fromhex("00eadbc0"),
    bytes.fromhex("00f0e3c9"),
    bytes.fromhex("00e7dcc8"),
    bytes.fromhex("15c8bba2"),
}


def upper_walls(path, colors=STONE | {ZINC}):
    data = path.read_bytes()
    magic, base, n = HEADER.unpack_from(data)
    if magic != b"IKH1":
        raise ValueError(path)
    offset = HEADER.size + RECORD.size * n
    for index, _, _, layer, _, _, size, *_ in RECORD.iter_unpack(
        data[HEADER.size : offset]
    ):
        start, offset = offset, offset + size
        if index < base or layer not in (1, 2, 257, 258):
            continue
        for x, y, z, tint, u, v, w, a, b, c in FACE.iter_unpack(
            zlib.decompress(data[start:offset])
        ):
            if tint in colors and max(y, v, b) > 11.7:
                yield tint, ((x, y, z), (u, v, w), (a, b, c))


def overlap(left, right):
    # Separating axes of the two triangles projected onto the vertical wall.
    # Touching edges are intentional. Allow for float32 rounding on the Paris grid.
    for face in (left, right):
        for (x, y), (a, b) in zip(face, face[1:] + face[:1]):
            dx, dy = a - x, b - y
            lo = [dx * v - dy * u for u, v in left]
            hi = [dx * v - dy * u for u, v in right]
            if min(max(lo), max(hi)) - max(min(lo), min(hi)) <= 0.001 * math.hypot(
                dx, dy
            ):
                return False
    return True


def cells(face):
    # Allow for the coplanarity tolerance at grid boundaries.
    xs, _, zs = zip(*face)
    for i in range(
        math.floor((min(xs) - 0.002) / 5), math.floor((max(xs) + 0.002) / 5) + 1
    ):
        for j in range(
            math.floor((min(zs) - 0.002) / 5), math.floor((max(zs) + 0.002) / 5) + 1
        ):
            yield i, j


def clashes(path):
    panels, liners = [], []
    for tint, tri in upper_walls(path):
        (liners if tint == ZINC else panels).append(tri)
    if not liners or not panels:
        raise ValueError(f"No zinc or stone in {path}")
    grid = {}
    for panel in panels:
        for cell in cells(panel):
            grid.setdefault(cell, set()).add(panel)
    for tri in liners:
        x, _, z = tri[0]
        u, _, v = max(tri, key=lambda p: math.hypot(p[0] - x, p[2] - z))
        length = math.hypot(u - x, v - z)
        if length < 0.01:
            continue
        dx, dz = (u - x) / length, (v - z) / length

        def vertical(face, dx=dx, dz=dz, x=x, z=z):
            return all(abs(dx * (b - z) - dz * (a - x)) < 0.001 for a, _, b in face)

        def project(face, dx=dx, dz=dz, x=x, z=z):
            return [(dx * (a - x) + dz * (b - z), h) for a, h, b in face]

        if vertical(tri):
            for panel in set().union(*(grid.get(cell, ()) for cell in cells(tri))):
                if vertical(panel) and overlap(project(tri), project(panel)):
                    yield tri[0]


class GlazedEnds(unittest.TestCase):
    def test_stone_clear_of_zinc(self):
        for name in (
            "galeries",
            "boulevards",
            "vivienne",
            "brady",
            "caire",
            "vero",
            "prado",
        ):
            with self.subTest(overlay=name):
                self.assertIsNone(next(clashes(PARIS / (name + ".ikh")), None))

    def test_bouloi_letters_clear_of_facade(self):
        # Both faces of block 14015 project onto the lintel at different
        # depths. The first G used to be hidden behind the northern wall.
        angle = math.atan2(38.78, 70.98)
        dx, dz = math.cos(angle), math.sin(angle)
        left, right = 0.0, 0.0
        for _, tri in upper_walls(PARIS / "vero.ikh", {bytes.fromhex("001f252b")}):
            for x, y, z in tri:
                u = dx * (x - 3658.67) + dz * (z + 653.74)
                v = dx * (z + 653.74) - dz * (x - 3658.67)
                if -2 < u < 1 and abs(v) < 2.45 and 12.95 < y < 13.38:
                    wall = -0.566 - 0.411 * v if v < -1.46 else -0.220 - 0.444 * v
                    self.assertGreater(wall - u, 0.10)
                    left, right = min(left, v), max(right, v)
        self.assertLess(left, -2.0)
        self.assertGreater(right, 2.0)
