"""Check the directed IGN extract and the packaged route without GIS libraries."""

import itertools
import json
import math
import struct
import unittest
import zlib
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def segments_by_cell(roads):
    """Index the segments within four metres of each 32 m cell."""
    cells = defaultdict(list)

    def extent(a, b):
        return range(int((min(a, b) - 4) // 32), int((max(a, b) + 4) // 32) + 1)

    for _, _, _, survey in roads:
        points = [(x - 647900, 6862100 - y) for x, y in survey]
        for (x, z), (x1, z1) in itertools.pairwise(points):
            for key in itertools.product(extent(x, x1), extent(z, z1)):
                cells[key].append((x, z, x1 - x, z1 - z))
    return cells


def distance(p, segment):
    x, z, dx, dz = segment
    u, v = p[0] - x, p[1] - z
    t = min(1.0, max(0.0, (u * dx + v * dz) / (dx * dx + dz * dz)))
    return math.hypot(u - t * dx, v - t * dz)


class ParisTour(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = (ROOT / "tools/paris_deuche.json").read_text(encoding="utf-8")
        cls.source = json.loads(source)
        cls.roads = cls.source["segments"]
        data = (ROOT / "assets/paris/deuche.ikv").read_bytes()
        cls.header = struct.unpack_from("<4I", data)
        cls.payload = data[16:]
        points = cls.payload[: 12 * cls.header[1]]
        cls.path = [(x, z) for x, _, z in struct.iter_unpack("<fff", points)]

    def test_survey(self):
        self.assertEqual(self.source["crs"], "EPSG:2154")
        self.assertEqual(len(self.roads), 154)
        for a, b in itertools.pairwise(self.roads + self.roads[:1]):
            self.assertEqual(a[3][-1], b[3][0])
            self.assertGreaterEqual(a[1], 2.8)
        names = [name for name, *_ in self.roads]
        self.assertNotIn("Rue de la Michodière", names)
        places = [k for k, _ in itertools.groupby(names) if k]
        self.assertEqual(
            places[:3],
            ["Rue de Rivoli", "Place de la Concorde", "Avenue des Champs Élysées"],
        )
        self.assertEqual(
            places[-4:],
            ["Place de l'Opéra", "Avenue de l'Opéra", "Rue de Rohan", "Rue de Rivoli"],
        )

    def test_archive_follows_survey(self):
        magic, count, ticks, crc = self.header
        self.assertEqual(magic, 0x31564B49)
        self.assertEqual(zlib.crc32(self.payload), crc)
        self.assertEqual(len(self.payload), 12 * count + 2 * (ticks + 1))
        self.assertEqual(count, 18050)
        cells = segments_by_cell(self.roads)
        for p in self.path:
            near = cells[p[0] // 32, p[1] // 32]
            self.assertTrue(any(distance(p, s) < 4 for s in near), p)

    def test_landmarks(self):
        # The clock is shifted one signal period, starting westbound at Rivoli.
        start = struct.unpack_from("<H", self.payload, 12 * len(self.path) + 128 * 2)[0]
        self.assertLess(math.dist(self.path[start], (3024, -780)), 4)
        self.assertLess(self.path[start + 1][0], self.path[start][0])
        arc = [
            (x - 391, z + 1882)
            for x, z in self.path
            if math.hypot(x - 391, z + 1882) < 80
        ]
        self.assertGreater(min(math.hypot(x, z) for x, z in arc), 60)
        angles = (math.atan2(z, x) for x, z in arc)
        turn = sum(
            math.remainder(b - a, math.tau) for a, b in itertools.pairwise(angles)
        )
        self.assertAlmostEqual(turn, -math.tau, delta=0.1)
