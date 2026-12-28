"""Bridge asset invariants, including the two inventories used for night flying.
No renderer, NumPy, network or LiDAR cache needed.
"""

import collections
import csv
import gzip
import math
import struct
import unittest
import zlib

from test_paris_cite import archive
from test_paris_coeur import PARIS, TRIANGLE

ROOT = PARIS.parents[1]
PERTH = PARIS.parent / "perth"
VERTEX = struct.Struct("<3f3bB3BB2e")
INDEX = struct.Struct("<3I6f")


def terrain(stream):
    magic, n, cars, atlas = struct.unpack("<4s3I", stream.read(16))
    if magic != b"IKS3":
        raise ValueError("Invalid source map")
    stream.seek(atlas, 1)
    for _ in range(3):
        stream.seek(struct.unpack("<I", stream.read(4))[0] * VERTEX.size, 1)
    stream.seek(cars * (36 + 288 * VERTEX.size), 1)
    index = stream.read(n * INDEX.size)
    for number, (layer, count, size, *_) in enumerate(INDEX.iter_unpack(index)):
        if layer:
            break
        yield number, count, size, stream.tell()
        stream.seek(size, 1)


def footprint(raw):
    return (
        sum(
            abs((ax - cx) * (bz - cz) - (az - cz) * (bx - cx))
            for ax, _, az, bx, _, bz, cx, _, cz in TRIANGLE.iter_unpack(raw)
        )
        * 0.5
    )


class Seine(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.base, cls.blocks = archive("ponts")

    def test_ownership_and_streaming(self):
        reused = {i for i in self.blocks if 4107 <= i < 4163}
        self.assertEqual(reused, set(range(4107, 4163)) - {4130, 4131})
        self.assertTrue(reused.isdisjoint(archive("arts")[1]))
        self.assertEqual(
            [i for i in self.blocks if i >= self.base],
            list(range(self.base, max(self.blocks) + 1)),
        )
        retired = collections.Counter()
        for i, (e, raw) in self.blocks.items():
            _, old, packed, layer, detail, count, size, *box = e
            self.assertTrue(all(map(math.isfinite, box)))
            self.assertTrue(0 < size <= 4_000_000 and 0 < count <= 50_000)
            if i >= self.base:
                self.assertEqual((old, packed), (0, 0))
            elif i not in reused:
                if layer == 3:
                    self.assertEqual(len(raw), count * 36)
                    self.assertIn(i, (39387, 39651, 40882))
                elif layer == 2:
                    self.assertEqual((old - count) % 48, 0)
                else:
                    self.assertEqual(layer, 0)
                retired[layer] += old - count
            if detail:
                self.assertTrue(layer == 2 and 32 <= detail <= 132 and count <= 4096)
        self.assertEqual(retired[3], 6)
        self.assertEqual(retired[2], 17 * 48)

    def test_quays_keep_the_terrain_footprint(self):
        changed = {i for i, (e, _) in self.blocks.items() if e[3] == 0}
        self.assertEqual(changed, {1764, 2032, 2096, 2097, 2355, 2358, 2419})
        with (PARIS / "metro.iks").open("rb") as source:
            original = list(terrain(source))
            for i in changed:
                e, raw = self.blocks[i]
                _, count, size, offset = original[i]
                self.assertEqual(e[1:3], (count, size))
                source.seek(offset)
                old = zlib.decompress(source.read(size))
                self.assertAlmostEqual(footprint(old), footprint(raw), delta=0.05)
                self.assertLess(e[8], 0.0)
                self.assertTrue(
                    all(math.isfinite(v) for f in TRIANGLE.iter_unpack(raw) for v in f)
                )

    def test_night_anchors(self):
        data = (PARIS / "lamps.ikl").read_bytes()
        magic, count = struct.unpack_from("<4sI", data)
        # Montmartre replaces seven stock lights with seventeen lanterns.
        self.assertEqual((magic, count), (b"IKL1", 35086 - 7 + 17))
        lamps = sorted(
            struct.iter_unpack("<3f", data[8:]), key=lambda p: (p[0], p[2], p[1])
        )
        self.assertEqual(len(lamps), count)
        winter = (PARIS / "hiver.ikx").read_bytes()
        magic, crc, n = struct.unpack_from("<4sII", winter)
        self.assertEqual((magic, n, len(winter)), (b"IKX1", 14239, 12 + 8 * 14239))
        self.assertEqual(
            crc, zlib.crc32(b"".join(struct.pack("<3f", *p) for p in lamps))
        )
        used = set()
        for a, b in struct.iter_unpack("<2I", winter[12:]):
            self.assertTrue(a < count and b < count and a not in used and b not in used)
            used.update((a, b))

    def test_survey(self):
        with (ROOT / "docs/v76/profils.csv").open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        self.assertEqual(len({r["section"] for r in rows}), 23)
        self.assertEqual(len(rows), 90)
        for r in rows:
            self.assertGreater(int(r["count"]), 0)
            self.assertAlmostEqual(
                math.hypot(float(r["axis_x"]), float(r["axis_z"])), 1.0
            )
            self.assertTrue(math.isfinite(float(r["x_m"]) + float(r["z_m"])))
            q = [float(r[k]) for k in ("p50_m", "p95_m", "p98_5_m", "max_m")]
            self.assertEqual(q, sorted(q))


class ElizabethQuay(unittest.TestCase):
    def test_welded_arches_and_stays(self):
        raw = gzip.decompress((PERTH / "bridge.ikv").read_bytes())
        self.assertEqual(raw[:4], b"IKV1")
        pos = 4 + 94 * 8
        self.assertEqual(len(raw), pos + 3232 * 3 * VERTEX.size)
        previous = total = 0
        for start, count in struct.iter_unpack("<II", raw[4:pos]):
            self.assertTrue(
                start >= previous and count > 0 and start % 3 == count % 3 == 0
            )
            total += count
            previous = start + count
        self.assertLessEqual(previous, 6983328)
        self.assertEqual(total, 3232 * 3)
        cables = collections.Counter()
        high = [0, 0]
        for v in VERTEX.iter_unpack(raw[pos:]):
            x, y, z = v[:3]
            self.assertTrue(25 < x < 124 and -1 < y < 24 and -118 < z < -40)
            self.assertTrue(126 < math.hypot(*v[3:6]) < 128)
            self.assertIn(v[6], (0, 9))
            if v[7:10] == (111, 121, 127):
                cables[v[:3]] += 1
            if y > 22:
                high[x > 76] += 1
        self.assertTrue(all(high))
        # One continuous rectangular section on each of the 16 stays.
        self.assertEqual(len(cables), 16 * 8)
        self.assertEqual(set(cables.values()), {3})


if __name__ == "__main__":
    unittest.main()
