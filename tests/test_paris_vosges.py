"""Check the packed garden on both sides of the tile shared with Sully."""

import json
import math
import struct
import unittest

from test_paris_cite import archive
from test_paris_coeur import PARIS, TRIANGLE, ground


class SquareLouisXIII(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.grid = json.loads(
            (PARIS.parents[1] / "tools/paris_vosges.json").read_text()
        )
        cls.x, cls.z, angle = cls.grid["frame"]
        cls.c, cls.s = math.cos(angle), math.sin(angle)
        _, cls.site = archive("vosges")
        cls.south = dict(ground("maraissud"))[2170]
        cls.faces = []
        for _, raw in (cls.south, cls.site[2171]):
            cls.faces.extend(TRIANGLE.iter_unpack(raw))

    def local(self, x, z):
        x, z = x - self.x, z - self.z
        return self.c * x + self.s * z, self.c * z - self.s * x

    def floor(self, x, z):
        for a, b, d, e, f, g, h, i, j in self.faces:
            if not (
                min(a, e, h) <= x <= max(a, e, h) and min(d, g, j) <= z <= max(d, g, j)
            ):
                continue
            det = (e - a) * (j - d) - (h - a) * (g - d)
            r = ((x - a) * (j - d) - (z - d) * (h - a)) / det
            t = ((e - a) * (z - d) - (g - d) * (x - a)) / det
            if min(r, t, 1 - r - t) >= -1e-7:
                return b + (f - b) * r + (i - b) * t
        self.fail(f"No terrain at {x}, {z}")

    def test_survey_and_shared_tile(self):
        self.assertEqual(self.south[0][1:3], self.site[2170][0][5:7])
        self.assertEqual(self.south[0][3], 256)
        self.assertEqual((len(self.grid["x"]), len(self.grid["z"])), (14, 14))
        for j, v in enumerate(self.grid["z"]):
            for i, u in enumerate(self.grid["x"]):
                x = self.x + self.c * u - self.s * v
                z = self.z + self.s * u + self.c * v
                self.assertGreaterEqual(self.grid["count"][j][i], 60)
                self.assertAlmostEqual(
                    self.floor(x, z), self.grid["mm"][j][i] / 1000, delta=0.001
                )

    def test_tree_roots(self):
        roots = []
        for block, raw in self.site.values():
            if block[3] != 3:
                continue
            for x, y, z, *_ in struct.iter_unpack("<9f", raw):
                u, v = self.local(x, z)
                if -39.52 < u < 42.57 and -44.15 < v < 37.93:
                    roots.append(self.floor(x, z) - y)
        self.assertEqual(len(roots), 16)
        self.assertTrue(all(0.07 <= depth <= 0.13 for depth in roots))

    def test_fountains_statue_and_railing(self):
        rings = {(i, j): set() for i in (-1, 1) for j in (-1, 1)}
        plinth, fence = set(), set()
        for block, raw in self.site.values():
            if block[3] not in (1, 2):
                continue
            for x, y, z in struct.iter_unpack("<3f12x", raw):
                if y > 9:
                    continue
                u, v = self.local(x, z)
                a, b = u - 1.38, v + 3.18
                if abs(a) < 1.6 and abs(b) < 2.45:
                    plinth.add((x, y, z))
                elif abs(a) < 2.2 and abs(b) < 2.82:
                    fence.add((x, y, z))
                elif abs(math.hypot(abs(a) - 27.4, abs(b) - 27.56) - 4.1) < 0.001:
                    rings[1 if a > 0 else -1, 1 if b > 0 else -1].add((x, y, z))

        def depths(points):
            base = min(y for _, y, _ in points)
            return [self.floor(x, z) - y for x, y, z in points if abs(y - base) < 0.001]

        self.assertEqual(len(plinth), 4)
        self.assertTrue(all(0.26 < d < 0.33 for d in depths(plinth)))
        self.assertGreater(len(fence), 80)
        self.assertTrue(all(0.12 < d < 0.21 for d in depths(fence)))
        for key, pts in rings.items():
            support = depths(pts)
            self.assertEqual(len(support), 28, key)
            self.assertTrue(all(0.05 < d < 0.22 for d in support), key)
