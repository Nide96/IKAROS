"""The portal approaches must stay pedestrian without removing the cross streets."""

from functools import lru_cache
import math
import unittest
import zlib

from test_paris_coeur import PARIS
from tools.paris_seuils89 import HEADER, repair


class StreetThresholds(unittest.TestCase):
    def test_mask(self):
        data = (PARIS / "streets.iks").read_bytes()
        self.assertTrue(repair(data) == data, "Unapplied or unstable road correction")
        _, *sizes = HEADER.unpack_from(data)

        @lru_cache(maxsize=8)
        def tile(k):
            start = HEADER.size + sum(sizes[:k])
            return zlib.decompress(data[start : start + sizes[k]])

        def edge(x, z):
            i, j = math.floor(x) + 2048, math.floor(z) + 4096
            mask = tile(32 * (j // 256) + i // 256)
            return mask[4 * (256 * (j % 256) + i % 256)] - 64

        # Independent points along the six frontages, on either side of the
        # preserved kerb. Positive signed distance means a motor carriageway.
        for x, z, dx, dz, reach in [
            (4696.89, -1602.51, -0.93, -0.37, 5.46),
            (4796.0, -1563.17, 0.93, 0.37, 6.70),
            (4822.8, -1554.58, -0.93, -0.37, 5.91),
            (4899.2, -1520.99, 0.88, 0.48, 5.70),
            (5421.73, -999.22, -0.92, 0.39, 3.93),
            (4553.40, -1239.78, 0.915, 0.402, 4.52),
        ]:
            with self.subTest(x=x):
                for v in (-0.7, 0.0, 0.7):
                    for step in range(1, int(4 * (reach - 0.85))):
                        t = step * 0.25
                        self.assertLess(
                            edge(x + dx * t - dz * v, z + dz * t + dx * v), 0
                        )
                    self.assertGreater(
                        edge(
                            x + dx * (reach + 1.25) - dz * v,
                            z + dz * (reach + 1.25) + dx * v,
                        ),
                        0,
                    )

    def test_quartier_thresholds(self):
        from tools.paris_seuils90 import repair as repair_quartiers

        data = (PARIS / "streets.iks").read_bytes()
        self.assertTrue(repair_quartiers(data) == data)
        _, *sizes = HEADER.unpack_from(data)

        @lru_cache(maxsize=16)
        def tile(k):
            start = HEADER.size + sum(sizes[:k])
            return zlib.decompress(data[start : start + sizes[k]])

        def edge(x, z):
            i, j = math.floor(x) + 2048, math.floor(z) + 4096
            mask = tile(32 * (j // 256) + i // 256)
            return mask[4 * (256 * (j % 256) + i % 256)] - 64

        # Sidewalk first, then the retained cross street, both in metres.
        for x, z, dx, dz, reach in [
            (3823.44, -1469.07, -0.164, 0.986, 3.4),
            (3875.42, -1486.62, 0.988, 0.16, 8.1),
            (3782.7, -1536.57, -0.976, -0.224, 4.8),
            (3780.35, -1475.3, -0.185, 0.983, 2.2),
            (4633.12, -789.55, 0.946, 0.324, 3.4),
            (4504.58, -579.26, -0.929, -0.37, 2.8),
            (4550.8, -560.58, 0.929, 0.37, 5.2),
            (4688.0, -1582.2, -0.935, -0.355, 4.45),
            (4891.94, -1502.7, 0.93, 0.37, 6.0),
        ]:
            with self.subTest(x=x):
                for v in (-0.7, 0.0, 0.7):
                    for step in range(1, int(4 * (reach - 0.85))):
                        t = step * 0.25
                        self.assertLess(
                            edge(x + dx * t - dz * v, z + dz * t + dx * v), 0
                        )
                    self.assertGreater(
                        edge(
                            x + dx * (reach + 1.25) - dz * v,
                            z + dz * (reach + 1.25) + dx * v,
                        ),
                        0,
                    )

        for x, z in [
            (2904, -494.2),
            (5576, -201.4),
            (5556.44, -190),
            (5670, -2265),
            (4700, -2015.15),
            (4590, -2340),
            (4519.44, -2354.53),
        ]:
            with self.subTest(x=x):
                self.assertLess(edge(x, z), 0)
