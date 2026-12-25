"""Regression checks for the Perth freeway audit. No map download needed."""

import csv
from collections import Counter
import struct
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import traffic_freeways as ways
import perth_walks


class Freeways(unittest.TestCase):
    def test_pavement_replacements_match_distributed_paths(self):
        with perth_walks.TABLE.open(encoding="utf-8") as src:
            rows = list(csv.DictReader(src))
        removed = [int(r["id"]) for r in rows if r["id"]]
        self.assertEqual(len(set(removed)), 43)
        self.assertEqual(len(set(r["candidate"] for r in rows)), 98)
        with (ROOT / "assets/perth/walks.ikt").open("rb") as src:
            magic, n, parked = struct.unpack("<4sII", src.read(12))
            self.assertEqual((magic, n, parked), (b"IKT1", 3255, 0))
            positions = []
            for _ in range(n):
                length, _, _ = struct.unpack("<III", src.read(12))
                x, _, z = struct.unpack("<fff", src.read(12))
                src.seek((length - 1) * 12, 1)
                positions.append((x, z, length // 32))
            self.assertFalse(src.read())
        self.assertEqual(sum(p[2] for p in positions), 14662)
        added = 0
        extra_ids = iter(range(perth_walks.COUNT, n))
        for r in rows:
            i = int(r["id"]) if r["id"] else next(extra_ids)
            x, z, walkers = positions[i]
            self.assertAlmostEqual(x, float(r["new_x"]), delta=0.001)
            self.assertAlmostEqual(z, float(r["new_z"]), delta=0.001)
            added += walkers
        self.assertEqual(added, 201)

    def test_pavement_relocation_keeps_other_ids_and_refuses_stale_data(self):
        paths = [(0, 0, [[i, 0, i]] * 64) for i in range(perth_walks.COUNT + 1)]
        paths[1] = (1, 42, [[0, 0, 0]] * 64)
        with tempfile.TemporaryDirectory() as d:
            table = Path(d) / "walks.csv"
            table.write_text(",".join(perth_walks.FIELDS) + "\n1,0,0,3200,3200,3200\n")
            result = perth_walks.apply(paths, table)
            self.assertEqual(len(result), 3200)
            self.assertIs(result[1], paths[3200])
            self.assertTrue(all(result[i] is paths[i] for i in range(3200) if i != 1))
            paths[1] = paths[3]
            with self.assertRaisesRegex(ValueError, "changed"):
                perth_walks.apply(paths, table)

    def test_controls_preserve_nearby_sites(self):
        # Both a paired and a single crossing, with the same simulated midpoint.
        single = "3 10 5 8 4294967295 0 0 1.5 2 6 8 10 " + "1 " * 13
        paired = "2 4 5 8 6 2 5 2.3 2.6 2 6 8 10 " + "2 " * 13
        priority = "1 7 11 14 8 22 22 1"
        nearby = "3 11 5 8 4294967295 0 0 1.5 4 6 10 10 " + "1 " * 13
        junction = "0 1 4 9 2 1 3 2 2"
        rows = [priority, single, junction, paired, nearby]
        data = "IKJ1 12 5\n" + "\n".join(rows) + "\n"
        self.assertEqual(ways.centre(single.split()), (5.0, 8.0))
        self.assertEqual(ways.centre(paired.split()), (5.0, 8.0))
        self.assertIsNone(ways.centre(priority.split()))
        # Keep the junction at index 2, using the last walk to fill index 1.
        result = ways.strip(data, [(5, 8)])
        self.assertEqual(result.splitlines(), ["IKJ1 12 3", priority, nearby, junction])
        self.assertEqual(ways.strip(result, [(5, 8)]), result)
        with self.assertRaises(ValueError):
            ways.strip(data.replace("12 5", "12 3"), [(5, 8)])

    def test_active_walks_clear_of_recorded_freeways(self):
        points = ways.read_snapshot()
        self.assertEqual(len(set(points)), 19)
        with ways.SNAPSHOT.open(encoding="utf-8") as src:
            records = list(csv.DictReader(src))
        self.assertEqual(Counter(r["road"] for r in records), {"motorway": 12, "motorway_link": 7})
        self.assertTrue(
            all(
                0 <= float(r["distance_m"]) <= 7
                and 0 <= float(r["angle_deg"]) <= 30
                and float(r["crossing_m"]) > 20
                and int(r["way"]) > 0
                for r in records
            )
        )
        perth = (ROOT / "assets/perth/junctions.ikj").read_text()
        self.assertEqual(ways.strip(perth, points), perth)
        rows = perth.splitlines()[1:]
        self.assertEqual(Counter(int(x.split()[0]) for x in rows), {0: 5, 1: 22, 2: 396, 3: 195})
        # The two visual checks are keyed by both site id and physical route.
        self.assertEqual(rows[4].split()[1], "199")
        self.assertEqual(rows[354].split()[1], "379")


if __name__ == "__main__":
    unittest.main()
