"""Validate the shipped terrain in a plain Python installation, without a renderer."""

import collections
import math
import struct
import unittest
import zlib
from pathlib import Path

PARIS = Path(__file__).resolve().parents[1] / "assets" / "paris"
HEADER = struct.Struct("<4sII")
RECORD = struct.Struct("<7I6f")
TRIANGLE = struct.Struct("<3f12x3f12x3f12x")


def ground(name):
    data = (PARIS / (name + ".ikh")).read_bytes()
    magic, _, records = HEADER.unpack_from(data)
    if magic != b"IKH1":
        raise ValueError("Unexpected patch header")
    offset = HEADER.size + RECORD.size * records
    for record in RECORD.iter_unpack(data[HEADER.size : offset]):
        index, _, _, layer, _, count, packed, *_ = record
        if layer in (0, 256):
            raw = zlib.decompress(data[offset : offset + packed])
            if len(raw) != count * TRIANGLE.size:
                raise ValueError("Incomplete terrain")
            yield index, (record, raw)
        offset += packed
    if offset != len(data):
        raise ValueError("Packed size mismatch")


class CoeurTerrain(unittest.TestCase):
    def test_innocents_retains_halles_side_of_shared_tile(self):
        old = dict(ground("halles"))
        new = dict(ground("chatelet"))
        self.assertEqual(set(old).intersection(new), {1841})
        previous, raw = old[1841]
        update, current = new[1841]
        self.assertEqual(update[3], 256)
        self.assertEqual(update[1:3], previous[5:7])
        self.assertEqual(update[7::3] + update[9::3], previous[7::3] + previous[9::3])

        # Every complete triangle on the north side must survive byte for
        # byte, including the previous height, vertex normals and material.
        def north(data):
            size = TRIANGLE.size
            for pos in range(0, len(data), size):
                if max(TRIANGLE.unpack_from(data, pos)[2::3]) < -416:
                    yield data[pos : pos + size]

        preserved = collections.Counter(north(raw))
        self.assertTrue(preserved)
        self.assertEqual(preserved, collections.Counter(north(current)))
        self.assertNotEqual(raw, current)

    def test_carrousel_continuous_roof_and_sector_edges(self):
        # The weather cover must be in the permanent terrain layer. An
        # object masking the trench at short range would not satisfy this.
        chunks = dict(ground("tuileries"))
        sectors = (1768, 1769, 1832, 1833)
        visible = 0.0
        shared = collections.defaultdict(list)
        for index in sectors:
            record, data = chunks[index]
            west, _, north, east, _, south = record[7:]
            for face, coords in enumerate(TRIANGLE.iter_unpack(data)):
                a, b, c = coords[:3], coords[3:6], coords[6:]
                for p, q in ((a, b), (b, c), (c, a)):
                    if (p[0] == q[0] == 3200 and 3200 in (west, east)) or (
                        p[2] == q[2] == -512 and -512 in (north, south)
                    ):
                        shared[tuple(sorted((p, q)))].append(index)
                # Material 34, subtype 2. Vertex stride is 24 bytes.
                start = face * TRIANGLE.size
                if data[start + 15] != 34 or data[start + 19] != 2:
                    continue
                visible += 0.5 * abs(
                    (b[0] - a[0]) * (c[2] - a[2]) - (c[0] - a[0]) * (b[2] - a[2])
                )
                for x, y, z in (a, b, c):
                    dx, dz = x - 3246.725, z + 485.094
                    co, si = math.cos(0.370619), math.sin(0.370619)
                    radius = max(abs(co * dx + si * dz), abs(co * dz - si * dx))
                    self.assertLessEqual(radius, 7.521)
                    self.assertAlmostEqual(y, 8.477 - radius * 0.05099, delta=0.001)
        self.assertAlmostEqual(visible, 15.04**2, delta=0.01)
        self.assertTrue(shared)
        for segment, sources in shared.items():
            self.assertEqual(len(sources), 2, segment)
            self.assertEqual(len(set(sources)), 2, segment)

    def test_terrain_coverage(self):
        # Area is checked on the actual quantised XZ positions. Also look
        # for cracks that a sum of triangle areas would not reveal.
        count = 0
        # The Halles tile has a pre-existing, sub-centimetre difference on
        # its western edge. Its triangles are compared bytewise above.
        old = dict(ground("halles"))
        for site in ("chatelet", "tuileries", "chapelle", "republique", "bourse"):
            for index, (record, raw) in ground(site):
                with self.subTest(site=site, index=index):
                    x0, y0, z0, x1, _, z1 = record[7:]
                    self.assertGreater(y0, 0.0)
                    self.assertEqual((x1 - x0, z1 - z0), (128, 128))
                    area = 0.0
                    edges = collections.defaultdict(list)
                    for row in TRIANGLE.iter_unpack(raw):
                        self.assertTrue(all(map(math.isfinite, row)))
                        a, b, c = row[:3], row[3:6], row[6:]
                        area += 0.5 * abs(
                            (b[0] - a[0]) * (c[2] - a[2])
                            - (b[2] - a[2]) * (c[0] - a[0])
                        )
                        for p, q in ((a, b), (b, c), (c, a)):
                            p, q = sorted((p, q), key=lambda v: v[::2])
                            edges[p[::2], q[::2]].append((p[1], q[1]))
                    self.assertAlmostEqual(area, 128**2, delta=1e-5)
                    for (a, b), heights in edges.items():
                        border = (a[0] == b[0] and a[0] in (x0, x1)) or (
                            a[1] == b[1] and a[1] in (z0, z1)
                        )
                        self.assertEqual(len(heights), 1 if border else 2, (a, b))
                        if border or heights[0] == heights[1]:
                            continue
                        if (
                            site == "chatelet"
                            and index in old
                            and max(a[1], b[1]) < -416
                        ):
                            self.assertLess(math.dist(*heights), 0.010)
                            continue
                        # At the Innocents the bed drops under solid stone.
                        # Both sides must stay strictly beneath the coping
                        # (inner radius 8.134 m, outer radius 8.56 m).
                        self.assertEqual(site, "chatelet")
                        for p in (a, b):
                            self.assertTrue(
                                8.47 < math.dist(p, (4266.51, -386.809)) < 8.50
                            )
                        for pair in zip(*heights):
                            self.assertAlmostEqual(min(pair), 8.31, places=4)
                            self.assertTrue(8.42 < max(pair) < 8.58)
                    count += 1
        self.assertEqual(count, 17)
