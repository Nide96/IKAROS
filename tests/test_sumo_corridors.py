"""Distribution and closed-network checks. No external SUMO process needed."""

import hashlib
import importlib.util
import struct
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import traffic_freeways

CITIES = {
    "paris": (435, 268, 160, 1, ((640, 5), (960, 11))),
    "perth": (379, 354, 384, 2, ((640, 6), (1280, 18))),
}


class Corridors(unittest.TestCase):
    def test_assets_and_closed_clocks(self):
        manifest = (ROOT / "packaging/linux/SHA256SUMS").read_text().splitlines()
        for city, (route, old, n, sides, plans) in CITIES.items():
            root = ROOT / "assets" / city
            path = root / "corridor.ikc"
            data = path.read_bytes()
            self.assertIn(f"{hashlib.sha256(data).hexdigest()}  {path.relative_to(ROOT)}", manifest)
            magic, roads, sites, size, crc = struct.unpack_from("<4sIIII", data)
            self.assertEqual((magic, size, crc), (b"IKC1", len(data) - 20, zlib.crc32(data[20:])))
            self.assertEqual(roads, zlib.crc32((root / "traffic.ikt").read_bytes()))
            self.assertEqual(sites, zlib.crc32((root / "junctions.ikj").read_bytes()))
            self.assertEqual(struct.unpack_from("<III", data, 20), (route, old, n))
            start = 232 + (804 if city == "paris" else 0)
            for ticks, drivers in plans:
                self.assertEqual(struct.unpack_from("<II", data, start), (ticks, drivers))
                start += 8
                for shift in range(0, 8, 2):
                    states = {(b >> shift) & 3 for b in data[start : start + ticks]}
                    expected = {0, 1, 2} if sides == 2 or shift % 4 == 0 else {0}
                    self.assertEqual(states, expected)
                start += ticks
                lap = ticks * sides
                for _ in range(drivers):
                    clock = struct.unpack_from(f"<{lap}I", data, start)
                    start += 4 * lap
                    self.assertLess(max(clock), n * 65536)
                    step = [(x - clock[i - 1]) % (n * 65536) for i, x in enumerate(clock)]
                    self.assertEqual(sum(step), n * 65536)
                    self.assertLess(max(step), 65536)
            self.assertEqual(start, len(data))

    def test_walcott_keeps_exclusions_and_left_traffic(self):
        data = (ROOT / "assets/perth/corridor.ikc").read_bytes()
        forbidden = traffic_freeways.read_snapshot()
        self.assertEqual(len(forbidden), 19)
        for pos in (32, 132):
            a, x, b, y = struct.unpack_from("<4I", data, pos)
            self.assertLess(a, x)
            self.assertLess(b, y)
            p, q, r, s = struct.unpack_from("<4f", data, pos + 24)
            self.assertFalse(traffic_freeways.excluded(((p + r) / 2, (q + s) / 2), forbidden))

    @unittest.skipUnless(importlib.util.find_spec("scipy") and importlib.util.find_spec("numpy"), "map tools")
    def test_connected_edges_and_demand(self):
        import sumo_corridors as bake

        for city, (_, _, _, sides, _) in CITIES.items():
            mesh = bake.controls.Network(city)
            points, d = bake.measure(mesh)
            for plan in bake.PLANS[city].values():
                with tempfile.TemporaryDirectory() as work:
                    out = Path(work)
                    bake.write_network(out, city, points, d, plan)
                    edges = ET.parse(out / "links.edg.xml").findall("edge")
                    links = {e.get("id"): (e.get("from"), e.get("to")) for e in edges}
                    self.assertAlmostEqual(sum(float(e.get("length")) for e in edges), d[-1], places=4)
                    routes = ET.parse(out / "cars.rou.xml")
                    self.assertEqual(len(routes.findall("vehicle")), plan.cars)
                    self.assertEqual(len(routes.findall("route")), sides)
                    programs = ET.parse(out / "control.add.xml").findall("tlLogic")
                    lights = {x.get("id") for x in programs}
                    self.assertEqual(len(lights), 2 * sides)
                    for route in routes.findall("route"):
                        track = [links[k] for k in route.get("edges").split()]
                        self.assertTrue(lights.issubset({a for a, _ in track}))
                        self.assertTrue(all(track[i - 1][1] == a for i, (a, _) in enumerate(track)))
                    for program in programs:
                        self.assertEqual(sum(float(row.get("duration")) for row in program), plan.seconds)
