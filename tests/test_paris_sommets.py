"""CPU checks for the Paris skyline and the two Montmartre shopfronts."""

import math
import struct
import unittest

from test_paris_cite import archive
from test_paris_coeur import PARIS

VERTEX = struct.Struct("<3f3bB3BB2e")


class Summits(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.base, cls.parts = archive("sommets")
        cls.far = [
            v
            for i, (entry, mesh) in cls.parts.items()
            if entry[3] == 1 and (i >= cls.base or i == 12650)
            for v in VERTEX.iter_unpack(mesh)
        ]

    def test_patch_order_and_budget(self):
        self.assertEqual(self.base, 52364)
        self.assertEqual(
            [i for i in self.parts if i < self.base],
            [12650, 13024, 15200, 15590, 15632, 16639, 16640],
        )
        self.assertEqual(
            [i for i in self.parts if i >= self.base],
            list(range(self.base, self.base + 27)),
        )
        self.assertLess((PARIS / "sommets.ikh").stat().st_size, 768 * 1024)
        self.assertEqual(self.parts[12650][0][1], 10)
        self.assertEqual(self.parts[15632][0][3], 257)
        self.assertLess(len(self.far) // 3, 12500)
        for i, (entry, raw) in self.parts.items():
            self.assertIn(entry[3], (1, 2, 257))
            if i >= self.base:
                self.assertEqual(entry[1:3], (0, 0))
            for x, y, z, nx, ny, nz, material, _, _, _, _, u, v in VERTEX.iter_unpack(
                raw
            ):
                self.assertTrue(math.isfinite(x + y + z + u + v))
                if i >= self.base or i == 12650:
                    self.assertTrue(121 < math.hypot(nx, ny, nz) < 132)
                    self.assertNotIn(material, (15, 27))

    def test_cafe_fronts(self):
        tile, mesh = self.parts[15200]
        self.assertEqual(tile[1:4], (2294, 41401, 1))
        painted = list(VERTEX.iter_unpack(mesh))
        self.assertEqual(len(painted), 2294 * 3)
        # Two sides of the Consulat and four sides of the pink corner.
        for rgb, count, x, z in [
            ((231, 154, 145), 8, 3676, -3433),
            ((224, 214, 189), 4, 3692, -3329),
        ]:
            wall = [p for p in painted if p[6:10] == (0, *rgb)]
            self.assertEqual(len(wall), count * 3)
            self.assertTrue(all(math.hypot(p[0] - x, p[2] - z) < 11 for p in wall))
        for i, x, z, y in [(52383, 3677, -3433, 85.65), (52387, 3688, -3328, 96.1)]:
            entries = [self.parts[j] for j in range(i, i + 4)]
            self.assertEqual(
                [e[3:5] for e, _ in entries], [(1, 0), (2, 0), (2, 58), (2, 132)]
            )
            for entry, raw in entries:
                for a, b, c, *rest in VERTEX.iter_unpack(raw):
                    self.assertLess(math.hypot(a - x, c - z), 14.0)
                    if entry[3] == 1:
                        self.assertLess(b - y, 3.2)
            self.assertGreater(
                sum(v[6] == 45 for v in VERTEX.iter_unpack(entries[1][1])), 10
            )

    def test_street_elevations(self):
        # Check the three reliefs separately from the far silhouettes. The
        # rotating camera must see the aperture, not a row of apartment bays.
        reliefs = [
            v
            for i, (entry, mesh) in self.parts.items()
            if entry[3] == 2 and i >= self.base
            for v in VERTEX.iter_unpack(mesh)
        ]
        for x, z, y, radius, material in [
            (2167.34, -184.71, 27.04, 4.1, 35),  # stained glass at Sainte-Clotilde
            (670.56, -1209.92, 24.34, 5.2, 43),  # central door, avenue Marceau
            (817.25, -564.23, 11.14, 3.2, 43),  # portico on the quay
        ]:
            with self.subTest(x=x, z=z):
                samples = [
                    1
                    for a, b, c, *_, mat, r, g, blue, tag, u, v in reliefs
                    if mat == material and math.dist((a, b, c), (x, y, z)) < radius
                ]
                self.assertGreater(len(samples), 30)
        for x, y, z, nx, ny, nz, material, *_ in VERTEX.iter_unpack(
            self.parts[13024][1]
        ):
            dx, dz = x - 819.21, z + 554.43
            if math.hypot(dx, dz) < 11.0 and y < 22.0:
                self.assertNotIn(material, (15, 16))

    def test_measured_crowns(self):
        # Horizontal tolerance includes the width of the narrowest finials.
        # Both spires and all four secondary domes must survive separately.
        for x, z, top in [
            (-758.33, 749.43, 22.63),
            (811.08, -810.61, 10.87),
            (2157.46, -184.43, 73.12),
            (2172.98, -176.61, 73.12),
            (666.98, -1190.40, 81.19),
            (4736.10, 1660.70, 51.73),
            (819.21, -554.43, 39.17),
            (810.27, -560.50, 32.10),
            (813.26, -545.39, 32.10),
            (825.29, -563.35, 32.10),
            (828.14, -548.25, 32.10),
            (906.21, -2302.12, 63.28),
        ]:
            with self.subTest(x=x, z=z):
                self.assertAlmostEqual(
                    max(
                        y for a, y, b, *_ in self.far if math.hypot(a - x, b - z) < 1.70
                    ),
                    top,
                    delta=0.08,
                )
        self.assertFalse(any(2161.8 < x < 2168.2 and y > 53 for x, y, *_ in self.far))
        # The old rectangular island tower must be gone above the plinth.
        self.assertFalse(
            any(
                x < 0 and y > 14 and math.hypot(x + 756.70, z - 749.58) > 2.50
                for x, y, z, *_ in self.far
            )
        )
