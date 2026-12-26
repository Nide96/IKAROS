"""Contrôles des berges et des calques de rue dans le 1er arrondissement."""

import math
import unittest
import zlib
from collections import Counter
from functools import lru_cache
from itertools import pairwise

from test_paris_coeur import PARIS, TRIANGLE, ground

from tools.paris_seuils89 import HEADER
from tools.paris_seuils_halles93 import PATHS, repair


class HallesStreet(unittest.TestCase):
    def test_island_river_bed(self):
        def wet(raw):
            for i in range(0, len(raw), TRIANGLE.size):
                if min(TRIANGLE.unpack_from(raw, i)[1::3]) <= 0.01:
                    yield raw[i : i + TRIANGLE.size]

        before = dict(ground("dauphine"))
        after = dict(ground("saint"))
        for index in (2093, 2094):
            with self.subTest(tile=index):
                previous, old = before[index]
                recut, new = after[index]
                self.assertEqual(recut[3], 256)
                self.assertEqual(recut[1:3], previous[5:7])
                self.assertEqual(recut[7:], previous[7:])
                self.assertNotEqual(old, new)
                bed = Counter(wet(old))
                self.assertTrue(bed)
                self.assertEqual(Counter(wet(new)), bed)

    def test_pedestrian_thresholds(self):
        data = (PARIS / "streets.iks").read_bytes()
        self.assertTrue(repair(data) == data)
        _, *sizes = HEADER.unpack_from(data)

        @lru_cache(maxsize=6)
        def tile(k):
            start = HEADER.size + sum(sizes[:k])
            return zlib.decompress(data[start : start + sizes[k]])

        def edge(x, z):
            i, j = math.floor(x) + 2048, math.floor(z) + 4096
            mask = tile(32 * (j // 256) + i // 256)
            return mask[4 * (256 * (j % 256) + i % 256)] - 64

        for _, path in PATHS:
            for a, b in pairwise(path):
                with self.subTest(start=a):
                    n = math.ceil(4 * math.dist(a, b))
                    for i in range(n + 1):
                        self.assertLess(
                            edge(
                                a[0] + (b[0] - a[0]) * i / n,
                                a[1] + (b[1] - a[1]) * i / n,
                            ),
                            0,
                        )
        # Rue Saint-Honoré and rue Berger remain on the carriageway side.
        for point in [(3927, -465), (4027, -505)]:
            self.assertGreater(edge(*point), 0)
