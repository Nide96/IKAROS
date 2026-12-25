"""Offline tests, no PBF, server, GIS library or OSM2World install required."""

import json
import math
import re
import tempfile
import unittest
from collections import Counter
from pathlib import Path

import furniture as f


def local(city, lon, lat):
    if city == "perth":
        return f.project(city)(lon, lat)
    # Independent EPSG:2154 forward transform (Lambert-93).
    e = 0.0818191910428158
    phi = math.radians(lat)
    u = math.asinh(math.tan(phi)) - e * math.atanh(e * math.sin(phi))
    radius = 11754255.426096 * math.exp(-0.725607765053267 * u)
    theta = 0.725607765053267 * math.radians(lon - 3)
    return 700000 + radius * math.sin(
        theta
    ) - 647900, 6862100 - 12655612.049876 + radius * math.cos(theta)


class UrbanFurniture(unittest.TestCase):
    def test_from_osm(self):
        classify = f.classify
        self.assertEqual(classify({"amenity": "bench"}), "Bench")
        self.assertEqual(classify({"highway": "bus_stop", "shelter": "yes"}), "Shelter")
        self.assertEqual(
            classify({"amenity": "shelter", "shelter_type": "public_transport"}),
            "Shelter",
        )
        for tags in (
            {"highway": "bus_stop"},
            {"amenity": "shelter", "shelter_type": "picnic_shelter"},
            {"shop": "kiosk", "indoor": "yes"},
            {"amenity": "bench", "level": "-1"},
            {"barrier": "bollard", "access": "private"},
            {"amenity": "bicycle_parking", "bicycle_parking": "lockers"},
        ):
            self.assertIsNone(classify(tags))
        x, z = f.direction({"tags": {"direction": "90"}})
        self.assertAlmostEqual(x, 1)
        self.assertAlmostEqual(z, 0)

    def test_shape_mapping_is_unambiguous(self):
        with tempfile.TemporaryDirectory() as scratch:
            path = Path(scratch)
            source = path / "paris.json"
            row = {"lon": 2.3, "lat": 48.8, "kind": "Bench", "tags": {}}
            other = dict(row, kind="Shelter")
            source.write_text(json.dumps({"n1": row, "n2": other}))
            (path / "paris.obj").write_text(
                "# Coordinate origin (0,0,0): lat 48.8, lon 2.3, ele 0\n"
                "o Bench301\nv -1 0 -.25\nv 1 .55 -.25\nv 0 .30 .25\nf 1/1 2/2 3/3\n"
            )
            result = f.join_shapes(path, "paris")
            self.assertEqual(result["n1"]["o2w"], (2, 0.55, 0.50))
            self.assertEqual(f.models("paris", "n1", result["n1"]), ["Seat"])
            self.assertNotIn("o2w", result["n2"])
            source.write_text(json.dumps({"n1": row, "n2": row}))
            result = f.join_shapes(path, "paris")
            self.assertTrue(all("o2w" not in o for o in result.values()))

    def test_embedded_provenance(self):
        data = (f.ROOT / "src/furniture_data.inc").read_text()
        self.assertIn("© OpenStreetMap contributors, ODbL 1.0", data)
        for city in f.CITIES:
            part = data.split(f"Item {city}Items[]", 1)[1].split("};", 1)[0]
            keys, areas, kinds = set(), Counter(), Counter()
            measured = 0
            for line in part.splitlines()[1:]:
                shape, ref = line.split("//")
                key, area, origin, lon, lat = ref.split()
                self.assertRegex(key, r"^[nw][1-9][0-9]+$")
                self.assertNotIn(key, keys)
                keys.add(key)
                self.assertIn(origin, ["O2W", "OSM"])
                measured += origin == "O2W"
                areas[area] += 1
                name = shape.split("Kind::")[1].split("}")[0].split(",")[0]
                self.assertIn(name, f.MODELS)
                kinds[name] += 1
                x, y, z, ax, az = map(float, re.findall(r"(-?\d+\.\d+)f", shape))
                self.assertAlmostEqual(math.hypot(ax, az), 1.0, places=6)
                self.assertTrue(0 < y < f.CEILING[area])
                x0, z0 = local(city, float(lon), float(lat))
                self.assertEqual(f.zone(city, x0, z0), area)
                limit = {"Stop": 1.81, "Shelter": 1.81, "Kiosk": 1.33}.get(name, 0.46)
                self.assertLess(math.hypot(x - x0, z - z0), limit)
            self.assertEqual(set(areas), set(f.AREAS[city]))
            self.assertGreater(min(areas.values()), 15)
            self.assertGreater(measured, 0.55 * len(keys))
            self.assertGreater(kinds["Cycle"], 25)
            self.assertEqual(bool(kinds["Kiosk"]), city == "paris")

    def test_short_transport_names(self):
        self.assertEqual(
            f.sign("paris", {"name": "Opéra - Rue Halévy", "route_ref": "52"}),
            ("OPÉRA", "52"),
        )
        self.assertEqual(
            f.sign("perth", {"name": "Perth Station", "ref": "12924"}),
            ("PERTH STATION", "12924"),
        )
        self.assertEqual(
            f.sign("paris", {"name": 'unusable"', "route_ref": "Q<>"}), ("PARIS", "")
        )
