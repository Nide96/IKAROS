"""Street coverage and IKH1 replacement order, without graphics or GIS tools."""

import csv
import struct
import tempfile
import unittest
from pathlib import Path

from paris_serie import ANCHORS, check_series, overlays


class ParisStreetFronts(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with ANCHORS.open(newline="") as stream:
            cls.rows = list(csv.DictReader(stream))

    def test_map_and_catalogue(self):
        check_series(self.rows)
        doc = ANCHORS.parents[1] / "docs/v145/facades.csv"
        with doc.open(newline="") as stream:
            catalogue = list(csv.DictReader(stream))
        self.assertEqual(len({r["building"] for r in catalogue}), len(self.rows))
        for row, facade in zip(self.rows, catalogue, strict=True):
            for key in ("id", "block", "triangle", "seed", "bays", "floors", "first"):
                self.assertEqual(row[key], facade[key])

    def test_missing_last_row(self):
        with self.assertRaisesRegex(ValueError, "ordered elevations"):
            check_series(self.rows[:-1])

    def test_duplicate_row(self):
        with self.assertRaisesRegex(ValueError, "ordered elevations"):
            check_series(self.rows[:-1] + self.rows[:1])

    def test_last_replacement_owns_block(self):
        # Even a non-wall or deleted replacement must suppress older walls.
        with tempfile.TemporaryDirectory() as name:
            project = Path(name)
            root = project / "assets/paris"
            root.mkdir(parents=True)
            (project / "src").mkdir()
            (project / "src/metro.hpp").write_text(
                'districtFiles{"first.ikh", "last.ikh"};'
            )
            for part, layers in (("first", (1, 1, 1)), ("last", (257, 2, 1))):
                data = bytearray(struct.pack("<4sII", b"IKH1", 10, 3))
                for i, layer in enumerate(layers):
                    n = 0 if part == "last" and i == 2 else 1
                    data.extend(struct.pack("<7I6f", i, 0, 0, layer, 0, n, 2, *([0] * 6)))
                (root / (part + ".ikh")).write_bytes(data + b"abcdef")
            active = overlays(root)
            self.assertEqual(active[0], (root / "last.ikh", 168, 1, 2))
            self.assertIsNone(active[1])
            self.assertIsNone(active[2])
            (root / "last.ikh").write_bytes(data + b"abcde")
            with self.assertRaisesRegex(ValueError, "Truncated data"):
                overlays(root)


if __name__ == "__main__":
    unittest.main()
