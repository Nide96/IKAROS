"""Read the installed Montmartre archive without the GIS build dependencies."""

import math
import struct
import unittest
from collections import Counter

from test_paris_cite import archive
from test_paris_coeur import PARIS

VERTEX = struct.Struct("<3f3bB3BB2e")


class Montmartre(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.base, cls.parts = archive("montmartre")

    def test_patch_order_and_neighbours(self):
        self.assertEqual(self.base, 52391)
        self.assertLess((PARIS / "montmartre.ikh").stat().st_size, 640 * 1024)
        removed = {}
        for i, (entry, _) in self.parts.items():
            if i >= self.base:
                self.assertEqual(entry[1:3], (0, 0))
            elif entry[3] in (0, 256):
                self.assertEqual(entry[3], 256 if i == 494 else 0)
            else:
                removed[i] = entry[1] - entry[5]
        self.assertEqual(
            removed,
            {
                6827: 12,
                6891: 12,
                6892: 12,  # roof props
                13426: 20,
                13427: 22,  # lift terminals
                14026: 113,
                14057: 637,  # church
                15251: 39,  # Bel Air house
            },
        )
        self.assertEqual(
            [i for i in self.parts if i >= self.base],
            list(range(self.base, self.base + 19)),
        )

    def test_no_residential_windows_and_bounded_detail(self):
        counts = Counter()
        for i, (entry, raw) in self.parts.items():
            if i < self.base:
                continue
            self.assertIn(entry[3], (1, 2))
            self.assertIn(entry[4], (0, 58, 132))
            self.assertLessEqual(entry[5], 3750)
            counts[entry[3]] += entry[5]
            for x, y, z, nx, ny, nz, mat, _, _, _, _, u, v in VERTEX.iter_unpack(raw):
                self.assertTrue(math.isfinite(x + y + z + u + v))
                self.assertTrue(121 < math.hypot(nx, ny, nz) < 132)
                self.assertNotIn(mat, (15, 27))
        self.assertLess(counts[1], 7200)
        self.assertLess(counts[1] + counts[2], 30000)

    def test_spray_distinct_from_pool(self):
        jets = []
        impacts = []
        for i, (entry, raw) in self.parts.items():
            if i < self.base:
                continue
            for x, y, z, _, _, _, mat, _, _, _, _, u, v in VERTEX.iter_unpack(raw):
                if mat == 30:
                    self.assertEqual(entry[3:5], (2, 132))
                    if y < 75.39:
                        jets.append((x, z))
                if mat == 29 and y < 76.0:
                    self.assertEqual(entry[3], 1)
                    self.assertAlmostEqual(y, 75.357, places=3)
                    # The shader reads the vector to the closest impact in the
                    # terrace frame. Recover the three ripple origins.
                    px, pz = x - 3938.2468, z + 3168.68
                    angle = -0.1343
                    impacts.append(
                        (
                            px * math.cos(angle) + pz * math.sin(angle) - u,
                            -px * math.sin(angle) + pz * math.cos(angle) - v,
                        )
                    )
        self.assertGreater(len(jets), 30)
        self.assertTrue(impacts)
        self.assertEqual({round(x) for x, _ in impacts}, {-7, 0, 7})
        for x, z in jets:
            a = -0.1343
            p, q = x - 3938.2468, z + 3168.68
            at = p * math.cos(a) + q * math.sin(a), -p * math.sin(a) + q * math.cos(a)
            self.assertLess(min(math.dist(at, loc) for loc in impacts), 0.56)

    def test_silhouettes(self):
        points = [
            v[:3]
            for i, (entry, raw) in self.parts.items()
            if i >= self.base and entry[3] == 1
            for v in VERTEX.iter_unpack(raw)
        ]
        # The iron cross is above the LiDAR peak of the slate cap.
        for x, z, top in (
            (3869.59, -3292.15, 131.91),
            (3746.78, -3439.65, 105.216),
            (3895.56, -3064.68, 59.74),
            (3888.0, -3170.91, 95.211),
        ):
            with self.subTest(x=x):
                radius = 1.1 if x < 3880 else 10.0
                high = max(y for u, y, v in points if math.hypot(u - x, v - z) < radius)
                self.assertAlmostEqual(high, top, delta=0.22)
