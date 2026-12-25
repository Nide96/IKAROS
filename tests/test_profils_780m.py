"""CPU-only protocol checks. No relay messages or hardware work."""

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools import codex_780m as bridge
from tools import galerie_profils as gallery
from tools import mesurer_profils as reader


class Comparison(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        p = patch.object(bridge, "BOX", self.root / "isolated")
        p.start()
        self.addCleanup(p.stop)

    def test_gallery_matches_sites_by_key(self):
        path = self.root / "controle.csv"
        header = "id;echantillons_2m;sol_m;moyenne_m;haut_m;resident_sommets;resident_haut_m\n"
        catalog = gallery.places()
        self.assertEqual(len(catalog), 200)
        # A bridge may have vertices over water but no terrain sample.
        lines = [p["id"] + ";10;7.2;8.1;15.3;0;\n" for p in catalog]
        lines[0] = catalog[0]["id"] + ";0;;;;21;16.4\n"
        path.write_text(header + "".join(reversed(lines)))
        sites = gallery.places(path)
        self.assertIsNone(sites[0]["zone"]["ground"])
        self.assertEqual(sites[0]["zone"]["peak"], 16.4)
        self.assertEqual(sites[1]["zone"]["ground"], 7.2)
        for invalid in (
            lines[:-1],
            [*lines[:-1], lines[0]],
            [lines[0].replace("16.4", "nan"), *lines[1:]],
        ):
            path.write_text(header + "".join(invalid))
            with self.assertRaises(ValueError):
                gallery.places(path)

    def test_isolated_extremes(self):
        opts = {"sdl_gpu": True, "profiles": True, "extremes": True}
        with self.assertRaises(ValueError):
            bridge.request(1, **(opts | {"profiles": False}))
        job = bridge.request(1, **opts)
        self.assertEqual(job, bridge.load())
        self.assertTrue(job["extremes"])
        self.assertTrue(job["taa"])
        with self.assertRaises(ValueError):
            bridge.request(1, **(opts | {"extremes": False}))
        shots = reader.images("seine", extremes=True)
        self.assertIn("extreme125-terrasse", shots)
        self.assertIn("extreme125-clair", shots)
        self.assertNotIn("fpv-terrasse", shots)

    def test_lower_extremes(self):
        opts = {"sdl_gpu": True, "profiles": True, "extremes110": True}
        for invalid in ({"extremes": True}, {"profiles": False}, {"extremes110": 1}):
            with self.assertRaises(ValueError):
                bridge.request(1, **(opts | invalid))
        job = bridge.request(1, **opts)
        self.assertEqual(job, bridge.load())
        self.assertTrue(job["extremes110"] and job["taa"])
        self.assertNotIn("extremes", job)
        self.assertIn("110 % et 125 %", bridge.describe(job))
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True, profiles=True, extremes=True)
        self.assertEqual(reader.pair(extremes110=True), ("extreme110", "extreme125"))
        with self.assertRaises(ValueError):
            reader.pair(True, True)
        shots = reader.images("seine", extremes110=True)
        self.assertIn("extreme110-terrasse", shots)
        self.assertIn("extreme110-inverse", shots)
        self.assertIn("extreme125-clair", shots)
        self.assertNotIn("extreme-clair", shots)
        self.assertEqual(
            51, sum(len(reader.images(key, extremes110=True)) for key in reader.ROUTES)
        )

    def test_isolated_profile(self):
        kwargs = {"sdl_gpu": True, "profiles": True}
        for override in (
            {"medium": True},
            {"mondes": True},
            {"sdl_gpu": False},
            {"acro": True},
            {"pompidou": True},
            {"monuments": "rendu"},
            {"freestyle": True},
            {"offscreen": True},
            {"profiles": "yes"},
        ):
            with self.assertRaises(ValueError):
                bridge.request(1, **(kwargs | override))
        with self.assertRaises(ValueError):
            bridge.request(3, **kwargs)
        job = bridge.request(1, **kwargs)
        self.assertEqual(job, bridge.load())
        self.assertTrue(job["taa"])
        self.assertNotIn("medium", job)
        self.assertEqual(job["id"], bridge.request(1, **kwargs)["id"])
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True, taa=True)
        bridge.check_sources(job)
        with self.assertRaises(ValueError):
            bridge.check_sources(job | {"profiles_sources": "wrong"})
        for changes in (
            {"taa": False},
            {"offscreen": True},
            {"medium": True},
            {"passes": 3},
        ):
            bridge.save(job["id"] + ".json", job | changes)
            with self.assertRaises(ValueError):
                bridge.load()

    def test_reject_incomplete(self):
        path = self.root / "truncated.csv"
        path.write_text("section,fps,weather,camera,frame\n")
        with self.assertRaises(ValueError):
            reader.samples(path, "seine")
        with self.assertRaises(ValueError):
            reader.water(path)
        with self.assertRaises(ValueError):
            reader.analyse(
                self.root,
                "AMD Radeon 780M Graphics",
                0,
                "quay",
                "../profils-seine-1234567890123",
            )
        self.assertEqual(
            47, sum(len(reader.images(key, True)) for key in reader.ROUTES)
        )
        self.assertEqual(51, sum(len(reader.images(key)) for key in reader.ROUTES))

    def test_fixed_quality(self):
        fixed = {
            "profile": "extreme",
            "scale": 150,
            "mirror": 150,
            "width": 2880,
            "height": 1800,
            "mirror_w": 2880,
            "mirror_h": 1800,
            "shadow": 3072,
        }
        reader.check_extent(fixed)
        medium = {
            "profile": "extreme125",
            "scale": 125,
            "mirror": 125,
            "width": 2400,
            "height": 1500,
            "mirror_w": 2400,
            "mirror_h": 1500,
            "shadow": 3072,
        }
        reader.check_extent(medium)
        low = {
            "profile": "extreme110",
            "scale": 110,
            "mirror": 110,
            "width": 2112,
            "height": 1320,
            "mirror_w": 2112,
            "mirror_h": 1320,
            "shadow": 3072,
        }
        reader.check_extent(low)
        for bad in (
            {"profile": "extreme125"},
            {"mirror_w": 2400},
            {"shadow": 1536},
            {"height": 1200},
            {"scale": 100},
            {"mirror": 90},
        ):
            with self.assertRaises(ValueError):
                reader.check_extent(low | bad)
        for bad in ({"profile": "extreme"}, {"mirror_w": 2880}, {"shadow": 1536}):
            with self.assertRaises(ValueError):
                reader.check_extent(medium | bad)
        for bad in (
            {"profile": "balanced"},
            {"scale": 100},
            {"width": 1920},
            {"mirror_h": 1200},
            {"shadow": 1536},
        ):
            with self.assertRaises(ValueError):
                reader.check_extent(fixed | bad)

    def test_counter_duration(self):
        path = self.root / "charge.csv"
        header = "section,profile,weather,camera,elapsed_ns,gfx_ns\n"
        key = ("seine", "extreme", 0, 1)
        records = {key: [{"ms": 35}]}
        path.write_text(header + "seine,extreme,0,1,35000000,33000000\n")
        self.assertEqual(
            reader.counters(path, records)[key[:2]], [(33000000, 35000000)]
        )
        for malformed in (
            "",
            "seine,extreme,0,1,35000000,35001000",
            "seine,extreme,0,1,3,",
        ):
            path.write_text(header + malformed)
            with self.assertRaises(ValueError):
                reader.counters(path, records)

    def test_intervals(self):
        s = reader.stats(
            [{"ms": t, "scale": 100, "mirror": 90} for t in (16.6, 17, 20.2, 21.0)], 60
        )
        self.assertEqual(s[4:9], (2, 3, 1, 100, 90))
        self.assertEqual(s[2:4], (21.0, 21.0))
        with self.assertRaises(ValueError):
            reader.sdl.device("wayland", "llvmpipe", "radv", "AMD Radeon 780M Graphics")
