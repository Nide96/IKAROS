"""Verify the shipped SUMO data and the network writer without SUMO installed."""

import struct
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import sumo_traffic as traffic


class Queues(unittest.TestCase):
    def test_archives_match_game_routes_and_signals(self):
        for city, count in (("paris", 413), ("perth", 937)):
            folder = ROOT / "assets" / city
            raw = (folder / "queues.ikq").read_bytes()
            lanes = list(traffic.approaches(folder))
            self.assertEqual(len(lanes), count)
            self.assertEqual(len(raw), 20 + 426 * count)
            self.assertEqual(len({(q.route, q.stop) for q in lanes}), count)
            packets = [raw[i : i + 426] for i in range(20, len(raw), 426)]
            self.assertEqual(traffic.archive(folder, packets), raw)
            for lane, packet in zip(lanes, packets):
                fields = struct.unpack("<213H", packet)
                self.assertEqual(fields[:4], (lane.route, lane.stop, lane.site, round(lane.wait * 1000)))
                down, up, follow = fields[4:29], fields[29:62], fields[62:]
                self.assertIn(lane.rule, (0, 2, 3))
                self.assertEqual((down[0], down[-1], up[0], up[-1]), (10000, 0, 0, 10000))
                self.assertEqual((follow[0], follow[-1]), (10000, 10000))
                self.assertLessEqual(max(follow), 10000)
                self.assertEqual(list(reversed(down)), sorted(down))
                self.assertEqual(list(up), sorted(up))

    def test_network_and_headway(self):
        with tempfile.TemporaryDirectory() as work:
            folder = Path(work)
            lanes = [next(traffic.approaches(ROOT / "assets" / city)) for city in ("paris", "perth")]
            traffic.write_network(folder, lanes)
            edges = ET.parse(folder / "edges.edg.xml").findall("edge")
            signals = ET.parse(folder / "control.add.xml").findall("tlLogic")
            routes = ET.parse(folder / "vehicles.rou.xml")
            cars = routes.findall("vehicle")
            self.assertEqual([float(q.get("depart")) for q in cars], [0.0, 0.0, 8.0, 8.0])
            for i, lane in enumerate(lanes):
                self.assertEqual(edges[i * 2].get("to"), edges[i * 2 + 1].get("from"))
                self.assertEqual(float(edges[i * 2].get("speed")), lane.speed)
                self.assertEqual(cars[i].get("route"), cars[i + 2].get("route"))
                phase = signals[i].find("phase")
                self.assertEqual(phase.get("state"), "r")
                self.assertAlmostEqual(float(phase.get("duration")), 12 + lane.wait, delta=0.051)

    def test_unrepresentable_samples(self):
        lane = next(traffic.approaches(ROOT / "assets/paris"))
        lead = [1.0] * 100 + [0.0] * 40 + [1.0] * 160
        tail = [1.0] * 220
        self.assertEqual(len(traffic.encode(lane, lead, tail)), 426)
        for a, b in (
            (lead[:-1], tail),
            (lead, tail[1:]),
            (lead, [0.0] * 220),
            ([1.0] * 300, tail),
            ([0.0] * 300, tail),
            ([1.2] * 300, tail),
        ):
            with self.assertRaises(ValueError):
                traffic.encode(lane, a, b)


if __name__ == "__main__":
    unittest.main()
