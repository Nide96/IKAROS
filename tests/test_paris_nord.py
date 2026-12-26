"""Check the two public offline views without a browser, a PBF or a GPU."""

import csv
import json
import math
import re
import unittest
from collections import Counter
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / "docs/v82"


def embedded(name):
    src = (DOCS / name).read_text()
    return json.JSONDecoder().raw_decode(src.split("const data=", 1)[1])[0]


class ParisNord(unittest.TestCase):
    def test_canal_map_extends_the_street_survey(self):
        north = embedded("Paris-Centre-Nord.html")
        canal = embedded("Canal-Saint-Martin.html")
        self.assertEqual(len(canal["axes"]), 50)
        self.assertEqual(len(canal["eau"]), 14)
        self.assertEqual(len(canal["promenades"]), 43)
        self.assertEqual(sum(lane[1] for lane in canal["promenades"]), 312)
        old = {row[3] for row in north["ajouts"]}
        added = {row[3] for row in canal["ajouts"]}
        self.assertFalse(added & old)
        self.assertEqual(len(added), 135)
        names = {axis["nom"] for axis in north["axes"] + canal["axes"]}
        self.assertEqual(len(names), 102)
        x, z, width, height = canal["cadre"]
        for i, count, ends in canal["promenades"]:
            self.assertIn(i, (1, 4))
            self.assertGreater(count, 0)
            for u, v in ends:
                self.assertTrue(x <= u <= x + width and z <= v <= z + height)

    def test_map_tracks_the_actual_storefronts(self):
        names = ("montmartre", "montorgueil", "republique", "boulevards", "portes")
        expected = []
        source = (ROOT / "src/storefront_data.inc").read_text().split("};", 1)[0]
        nodes = set()
        for row in source.splitlines():
            if "{{" not in row:
                continue
            node, area, lon, lat = row.split("// ")[1].split()
            self.assertNotIn(node, nodes)
            nodes.add(node)
            if area in names:
                x, _, z = re.search(r"\{\{([^}]+)\}", row)[1].split(",")
                expected.append(
                    [names.index(area) + 1, round(float(x[:-1]), 2), round(float(z[:-1]), 2), node]
                )
        self.assertEqual(len(expected), 226)
        self.assertEqual(embedded("Paris-Centre-Nord.html")["ajouts"], expected)

    def test_static_alerts_match_exported_segments(self):
        with (DOCS / "contacts.csv").open(newline="") as src:
            contacts = list(csv.DictReader(src))
        counts = Counter()
        for c in contacts:
            mask = int(c["masque"])
            self.assertIn(mask, range(1, 64))
            size = math.hypot(float(c["x0"]) - float(c["x1"]), float(c["z0"]) - float(c["z1"]))
            self.assertTrue(0 < size <= 5.002)
            counts[c["voie"], mask == 63] += 1
        axes = embedded("Paris-Centre-Nord.html")["axes"]
        with (DOCS / "axes.csv").open(newline="") as src:
            for a, record in zip(axes, csv.DictReader(src), strict=True):
                for key in ("nom", "lot", "n", "forts", "vitrines", "nouvelles", "mobilier"):
                    self.assertEqual(str(a[key]), record[key])
                self.assertEqual(len(a["alertes"]), counts[a["nom"], True])
                self.assertEqual(len(a["partiels"]), counts[a["nom"], False])
                self.assertEqual(len(a["alertes"]), a["forts"])
        self.assertEqual(sum(len(a["alertes"]) + len(a["partiels"]) for a in axes), len(contacts))

    def test_each_store_has_a_moving_customer(self):
        data = embedded("Forum-des-Halles.html")
        frames = data["frames"]
        self.assertEqual(len(data["names"]), 7)
        self.assertEqual(len(frames), data["hz"] * 24 + 1)
        for frame in frames:
            self.assertEqual(len(frame), 15)
            self.assertEqual(sum(len(p) == 22 for p in frame), 9)
        for i in range(7):
            # Centimetres from the back wall. The shop front is 4 m away.
            customer = [frame[i] for frame in frames]
            self.assertTrue(all(int(p[0] / data["bay"]) == i for p in customer))
            self.assertLess(min(p[1] for p in customer), 210)
            self.assertGreater(max(p[1] for p in customer), 435)
