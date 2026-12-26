"""Vérification du masque routier dans les cours et aux débouchés du Sentier."""

import math
import unittest
import zlib
from functools import lru_cache
from itertools import pairwise

from test_paris_coeur import PARIS

from tools.paris_seuils89 import HEADER
from tools.paris_seuils_sentier92 import DOORS, axes, repair


class SentierStreet(unittest.TestCase):
    def test_pedestrian_passages(self):
        data = (PARIS / "streets.iks").read_bytes()
        self.assertTrue(repair(data) == data)
        _, *sizes = HEADER.unpack_from(data)

        @lru_cache(maxsize=8)
        def tile(k):
            start = HEADER.size + sum(sizes[:k])
            return zlib.decompress(data[start : start + sizes[k]])

        def edge(x, z):
            i, j = math.floor(x) + 2048, math.floor(z) + 4096
            mask = tile(32 * (j // 256) + i // 256)
            return mask[4 * (256 * (j % 256) + i % 256)] - 64

        for x, z, dx, dz, reach, *_ in DOORS:
            with self.subTest(x=x):
                for i in range(-4, int((reach - 0.68) * 4) + 1):
                    self.assertLess(edge(x + dx * i / 4, z + dz * i / 4), 0)
                self.assertGreater(edge(x + dx * (reach + 1.5), z + dz * (reach + 1.5)), 0)
        for name, path in axes.items():
            for a, b in pairwise(path):
                n = math.ceil(4 * math.dist(a, b))
                with self.subTest(name=name, start=a):
                    for i in range(n + 1):
                        self.assertLess(
                            edge(a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n), 0
                        )
