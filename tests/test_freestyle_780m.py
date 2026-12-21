"""Contrôles du nouveau trajet sans connexion, fenêtre ou périphérique."""

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools import codex_780m as bridge
from tools import mesurer_freestyle as flight


class FreestyleTests(unittest.TestCase):
    def setUp(self):
        cache = tempfile.TemporaryDirectory()
        self.addCleanup(cache.cleanup)
        self.root = Path(cache.name)
        self.enterContext(patch.object(bridge, "BOX", self.root))
        self.options = {"sdl_gpu": True, "medium": True, "passes": 1, "freestyle": True}

    def test_only_one_visible_flight(self):
        for extra in (
            {"acro": True},
            {"mondes": True},
            {"offscreen": True},
            {"medium": False},
            {"sdl_gpu": False},
            {"passes": 3},
        ):
            with self.assertRaises(ValueError):
                bridge.request(**(self.options | extra))
        job = bridge.request(**self.options)
        self.assertEqual(job, bridge.request(**self.options))
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True, medium=True)
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True, medium=True, record=True)
        with self.assertRaises(ValueError):
            bridge.request(**self.options, record=True)
        bridge.check_sources(job)
        with (
            patch.object(bridge, "freestyle_source_id", return_value="stale"),
            self.assertRaises(ValueError),
        ):
            bridge.check_sources(job)
        bridge.save(job["id"] + ".json", dict(job, offscreen=True))
        with self.assertRaises(ValueError):
            bridge.load(job["id"])

    def test_frames_and_sky(self):
        self.enterContext(patch.object(flight, "FRAMES", 2))
        self.enterContext(patch.object(flight, "SEAM", 1))
        cpu = self.root / "ref.csv"
        data = self.root / "view.csv"
        first = "0,Paris,sky,0.0166667,0,40,0,0,0,0,1,0,0,0,1,0,0,0,0"
        last = first.replace("0,Paris", "1,Perth").replace("0.0166667", "0.0333333")
        cpu.write_text(f"{flight.FIELDS}\n{first}\n{last}\n")
        prefix = f"{flight.FIELDS},ms,view_y,scale_pct\n{first},17,1,100\n"
        data.write_text(prefix + last + ",17,1,90\n")
        self.assertEqual(flight.trace_times(cpu, data), [17, 17])
        for bad in ("", first + ",17,1,90", last + ",17,0,90", last + ",nan,1,90"):
            data.write_text(prefix + bad)
            with self.assertRaises(ValueError):
                flight.trace_times(cpu, data)

    def test_no_software_renderer(self):
        with self.assertRaises(ValueError):
            flight.sdl.device(
                "wayland",
                "AMD Radeon 780M Graphics (llvmpipe)",
                "radv",
                "AMD Radeon 780M Graphics",
            )
