"""Cross-check shipped Paris additions without a display or GIS packages."""

import hashlib
import json
import math
import struct
import unittest
from collections import Counter

from test_paris_cite import REPERES, archive
from test_paris_coeur import PARIS, TRIANGLE, ground

ROOT = PARIS.parents[1]
SURVEY = json.loads((ROOT / "tools/paris_reperes.json").read_text())


class ParisReperes(unittest.TestCase):
    def test_survey_sources(self):
        self.assertEqual(set(SURVEY), set(REPERES))
        for district, site in SURVEY.items():
            with self.subTest(district=district):
                self.assertRegex(site["tile"], r"^0\d{3}_\d{4}$")
                self.assertEqual(len(site["frame"]), 3)
                for key, outline in site["plots"].items():
                    self.assertTrue(key.isdecimal())
                    self.assertTrue(outline.startswith(("POLYGON", "MULTIPOLYGON")))
                for label, (n, median, p95, p99) in site["controls"].items():
                    self.assertGreaterEqual(n, 5, label)
                    self.assertLessEqual(median, p95)
                    self.assertLessEqual(p95, p99)
                    self.assertTrue(-4 < median <= p99 < 240)
        axes = SURVEY["galette"]["axes"]
        self.assertEqual(len(axes), 2)
        for u, v, count, angle, _, residual in axes:
            self.assertGreater(count, 50)
            self.assertTrue(math.isfinite(angle))
            self.assertLess(residual, 0.20)
        self.assertGreater(math.dist(axes[0][:2], axes[1][:2]), 60)
        self.assertGreater(abs(axes[0][3] - axes[1][3]), 0.4)
        arena = SURVEY["arenes"]
        self.assertEqual([x[0] for x in arena["edge"]], list(range(0, 360, 10)))
        self.assertTrue(all(x[1] >= 18 and 17 < x[2] <= 33 for x in arena["edge"]))
        self.assertTrue(all(n >= 15 and y > 24 for _, _, n, y in arena["canopy"]))
        court = SURVEY["sorbonne"]["controls"]
        self.assertAlmostEqual(court["court_upper"][1] - court["court_lower"][1], 0.85, places=2)

    def test_installed_mesh(self):
        manifest = (ROOT / "packaging/linux/SHA256SUMS").read_text().splitlines()
        paths = {s.split("  ", 1)[1] for s in manifest}
        for name in REPERES:
            with self.subTest(district=name):
                self.assertIn(f"assets/paris/{name}.ikh", paths)
                start, records = archive(name)
                layers = Counter()
                for idx, (r, raw) in records.items():
                    layer, reach, n = r[3:6]
                    self.assertTrue(all(map(math.isfinite, r[7:])))
                    self.assertTrue(all(lo <= hi for lo, hi in zip(r[7:10], r[10:13])))
                    if layer == 3:
                        self.assertEqual(len(raw), n * 36)
                        for x, y, z, scale, angle, ru, gu, bu, model in struct.iter_unpack(
                            "<9f", raw
                        ):
                            self.assertIn(model, (5, 6, 7))
                            self.assertTrue(0.05 < scale <= 4)
                        continue
                    if layer in (0, 256):
                        continue
                    layers[layer] += n
                    self.assertIn(reach, (0, 58, 132))
                    if idx >= start:
                        self.assertLessEqual(n, 3750)
                    for tri in TRIANGLE.iter_unpack(raw):
                        if (
                            not all(map(math.isfinite, tri))
                            or len({tri[:3], tri[3:6], tri[6:]}) != 3
                        ):
                            self.fail(f"{name} / {idx} corrupt triangle {tri}")
                self.assertGreater(layers[1], 300)
                self.assertGreater(layers[2], 100)

    def test_alexandre_approaches(self):
        """Neither the old bank slope nor the two trees may enter the passage."""
        x0, z0, angle = SURVEY["alexandre"]["frame"]
        c, s = math.cos(angle), math.sin(angle)

        def local(x, z):
            return ((x - x0) * c + (z - z0) * s, (z - z0) * c - (x - x0) * s)

        landings = []
        _, records = archive("alexandre")
        for record, raw in records.values():
            if record[3] != 3:
                continue
            for x, y, z, *_ in struct.iter_unpack("<9f", raw):
                u, v = local(x, z)
                if abs(u + 0.385) < 33.26 and -81.12 < v < -60:
                    self.assertGreater(abs(u + 0.385), 25.25)
                    self.assertLess(v, -75.23)
                    self.assertAlmostEqual(y, 7.703 - 0.0023 * (abs(u + 0.385) - 25), delta=0.003)
                    landings.append(u > 0)
        self.assertCountEqual(landings, [False, True])
        # Check the final packed row on both sides. A slope starting before
        # this row leaks into the stone lining despite clear central sweeps.
        rows = [set(), set()]
        for _, (_, raw) in ground("alexandre"):
            for face in TRIANGLE.iter_unpack(raw):
                for x, y, z in zip(face[::3], face[1::3], face[2::3]):
                    u, v = local(x, z)
                    station = abs(v) - (62.842 if v > 0 else 65.837)
                    if abs(u + 0.385) < 19.8 and abs(station - 3.051) < 0.001:
                        self.assertTrue(1.95 < y < 2.24, (u, v, y))
                        rows[v > 0].add(round(u, 2))
        for row in rows:
            self.assertGreaterEqual(len(row), 6)

    def test_riverbanks(self):
        # Before any edits, record each mixed IKS3 tile's horizontal area,
        # all wet triangles and the exact boundary excluding grid seams.
        # This catches a hole, a false dry tile and a displaced riverbank.
        for district, expected in {
            "hotel": {
                2035: (
                    16384.0,
                    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
                    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
                ),
                2098: (
                    15252.696815490723,
                    "5c2051095b7ba4198f1d5c112ad65a02cdfb07adfc063b4f8085f4e05b72683d",
                    "b88d5fffa219d361fb495238990e86cefd9ebcb0f04326299a493ee541e511b9",
                ),
                2099: (
                    16384.0,
                    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
                    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
                ),
                2100: (
                    16384.0,
                    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
                    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
                ),
                2163: (
                    10492.599624633789,
                    "56fd60b554fb4e6fde4f3e6b51b71787f47b7ef8d808ac1ac412f1f9cbb998eb",
                    "7aa257a1aae50fb0d95a39e5a027dcf66c1173f24131f61158154fcf4413d24e",
                ),
            },
            "concorde": {
                1569: (
                    16384.0,
                    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
                    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
                ),
                1570: (
                    16384.0,
                    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
                    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
                ),
                1633: (
                    15919.475769042969,
                    "9d94c485ce9875336894325201a743cc92a3c7549e9fda29238f1f0717e483f3",
                    "903c41deac07131682c4ff28c7a955cf1fb7d45248d2f2e7dc65d9fa6b2a85b4",
                ),
            },
            "alexandre": {
                1629: (
                    12480.156951904297,
                    "ee63194a816548ea41454d2d9040f53debaf3fe3e987b99ad481685dd991d2db",
                    "c38716b2040fa219fbd2045a4d3e98916049cd52d477a1272d25355c052412a8",
                ),
                1693: (
                    6471.457336425781,
                    "0c881138e1811c20bb01c424253cdda40aa766e6da9198a40fe87011079d31d2",
                    "0a5227cfc52431919a38e7fe80085af6d8fb39757da2c7b86c008ff20b29cd5b",
                ),
            },
            "dauphine": {
                2093: (
                    10398.06015753746,
                    "88358c1d0e6b577a686900a978414ba3f77fcffc6ba7e95cc021ebb4e211deed",
                    "9598f30359fd00138553efa6c0707892339356a617d9334b8621e328872ca7f8",
                ),
                2094: (
                    15177.72237657383,
                    "ace9fec5b35b7061f54dd77e70d8811c6ac6b709ff82e000d135b252675af5f7",
                    "d6db05b5f94371c5764d27d749908ecdd1cede5d1ff0665360793259e8911a73",
                ),
            },
        }.items():
            tiles = dict(ground(district))
            self.assertEqual(set(tiles), set(expected))
            for idx, (r, raw) in tiles.items():
                with self.subTest(district=district, tile=idx):
                    wet = hashlib.sha256()
                    edges = Counter()
                    area = 0.0
                    for t in TRIANGLE.iter_unpack(raw):
                        p, q, k = t[:3], t[3:6], t[6:9]
                        if min(t[1::3]) <= 0.01:
                            wet.update(TRIANGLE.pack(*t))
                        area += 0.5 * abs(
                            (p[0] - k[0]) * (q[2] - k[2]) - (p[2] - k[2]) * (q[0] - k[0])
                        )
                        for u, v in ((p, q), (q, k), (k, p)):
                            if u[0] == v[0] and u[0] in (r[7], r[10]):
                                continue
                            if u[2] == v[2] and u[2] in (r[9], r[12]):
                                continue
                            edges[tuple(sorted((u, v)))] += 1
                    edge = hashlib.sha256()
                    for (u, v), count in sorted(edges.items()):
                        self.assertIn(count, (1, 2))
                        if count == 1:
                            edge.update(struct.pack("<6f", *u, *v))
                    self.assertAlmostEqual(area, expected[idx][0], delta=1e-6)
                    self.assertEqual(wet.hexdigest(), expected[idx][1])
                    self.assertEqual(edge.hexdigest(), expected[idx][2])

    def test_filled_tiles(self):
        """Check the final triangles after float32 quantisation and tiling."""
        for name, ids in (
            ("sorbonne", {2477, 2541}),
            ("arenes", {2738, 2739}),
            ("tertre", {429}),
            ("canal", {1146, 1210, 1211, 1274, 1275, 1339}),
            ("plantes", {2807, 2868, 2869, 2870, 2871, 2933}),
            ("vosges", {2170, 2171}),
            ("jussieu", {2611, 2612, 2613, 2676, 2677}),
            ("monceau", {731, 732, 795, 796}),
            ("batignolles", {92, 93, 94, 157}),
            (
                "champ",
                {
                    1875,
                    1938,
                    1939,
                    2001,
                    2002,
                    2003,
                    2004,
                    2067,
                    2068,
                    2069,
                    2132,
                    2133,
                    2134,
                    2197,
                    2198,
                },
            ),
            ("temple", {1656, 1657, 1720}),
            ("bastille", {2301, 2302, 2365}),
            ("bourbon", {1760, 1824}),
            ("invalides", {2012, 2013, 2076, 2077}),
            ("sacre", {430, 494}),
            ("nord", {693, 694, 756, 757, 758, 821, 822}),
            ("est", {823, 824, 825, 887, 888, 889, 951, 952, 953}),
            ("lazare", {867, 868, 931, 932, 933, 995, 996}),
            ("montpar", {2911, 2912, 2974, 2975, 2976, 3038, 3039, 3040}),
        ):
            tiles = dict(ground(name))
            self.assertEqual(set(tiles), ids)
            for i, (r, raw) in tiles.items():
                with self.subTest(district=name, tile=i):
                    area = 0.0
                    edges = Counter()
                    x0, _, z0, x1, _, z1 = r[7:]
                    for t in TRIANGLE.iter_unpack(raw):
                        a, b, c = t[:3], t[3:6], t[6:]
                        tri = abs((b[0] - a[0]) * (c[2] - a[2]) - (c[0] - a[0]) * (b[2] - a[2]))
                        self.assertGreater(tri, 0)
                        area += tri * 0.5
                        for p, q in ((a, b), (b, c), (c, a)):
                            if (p[0] == q[0] and p[0] in (x0, x1)) or (
                                p[2] == q[2] and p[2] in (z0, z1)
                            ):
                                continue
                            edges[tuple(sorted((p, q)))] += 1
                    self.assertAlmostEqual(area, 128**2, delta=1e-5)
                    bad = [pair for pair, n in edges.items() if n != 2]
                    self.assertFalse(bad[:2], f"{len(bad)} unpaired internal edges")
