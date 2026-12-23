"""CPU-only fixtures for the Halles report reader. No renderer is opened."""

import csv
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools import verifier_halles as halls


class HallesReader(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        root = Path(folder.name)
        self.report = root / "fixture.txt"
        self.ref = root / "cpu.csv"
        self.legs = [leg for parts in halls.ZONES.values() for leg in parts]
        self.count = len(self.legs)
        limit = patch.object(halls, "COUNT", self.count)
        limit.start()
        self.addCleanup(limit.stop)
        self.meta = {
            "IKAROS": "test fixture",
            "Renderer": "AMD Radeon 780M Graphics (RADV PHOENIX)",
            "Driver": "radv",
            "API": "vulkan",
            "Video driver": "wayland",
            "Protocol": "halles-v1",
            "Map": "Paris / Les Halles",
            "Site": "21",
            "Mode": "Acro",
            "Camera": "fpv",
            "Mount": "8",
            "FOV": "78",
            "Resolution": "1920 x 1200",
            "Present": "immediate",
            "Fullscreen": "yes",
            "Profile": "medium",
            "Frame cap": "60",
            "MSAA": "4",
            "Temporal AA": "on",
            "Weather": "clear",
            "Lighting": "day",
            "Dynamic city": "on",
            "Warmup": "72",
            "Ticks per frame": "8",
            "Frames": str(self.count),
            "Mean FPS": "60",
        }
        self.cpu = [
            [i, "Paris", leg, (i + 1) / 60, *([0] * 15)]
            for i, leg in enumerate(self.legs)
        ]
        self.gpu = [
            [*r, 1000 / 60, 0.1, 1, 11, 0.2, 12, 2, 100, 100, 4, 0] for r in self.cpu
        ]

    def read(self):
        self.report.write_text("".join(f"{k} = {v}\n" for k, v in self.meta.items()))
        for path, header, rows in (
            (
                self.report.with_suffix(".csv"),
                halls.SAMPLE + "," + halls.COSTS,
                self.gpu,
            ),
            (self.ref, halls.SAMPLE, self.cpu),
        ):
            with path.open("w", newline="") as stream:
                stream.write(header + "\n")
                csv.writer(stream).writerows(rows)
        return halls.verify(self.report, self.ref)

    def test_counts_each_interval_once(self):
        d = self.read()
        self.assertEqual(d["all"]["frames"], self.count)
        self.assertEqual(d["zones"]["forum"]["frames"], 5)
        self.assertEqual(d["all"]["over17"], 0)

    def test_no_software_or_wrong_device(self):
        for model in [
            "llvmpipe",
            "AMD Radeon 780M Graphics (Lavapipe)",
            "AMD Radeon 680M",
        ]:
            with self.subTest(model=model), self.assertRaises(ValueError):
                self.meta["Renderer"] = model
                self.read()

    def test_no_implicit_offscreen(self):
        self.meta["Present"] = "offscreen"
        with self.assertRaises(ValueError):
            self.read()
        self.meta["Fullscreen"] = "no"
        with self.assertRaises(ValueError):
            self.read()
        for row in self.gpu:
            row[23] = 0
        self.assertEqual(self.read()["profile"]["Fullscreen"], "no")

    def test_no_truncation_or_duplicated_frame(self):
        self.gpu[-1] = self.gpu[0].copy()
        with self.assertRaises(ValueError):
            self.read()
        self.gpu.pop()
        with self.assertRaises(ValueError):
            self.read()

    def test_route_and_interval_check(self):
        for column, value in [
            ("x", 23.0),
            ("pitch", float("nan")),
            ("ms", float("inf")),
            ("ms", 23.0),
            ("physics_ms", 2.0),
            ("wait_ms", 0.0),
            ("scale_pct", 30),
            ("seconds", -3.0),
        ]:
            j = (halls.SAMPLE + "," + halls.COSTS).split(",").index(column)
            with (
                self.subTest(column=column, value=value),
                self.assertRaises(ValueError),
            ):
                old = self.gpu[4][j]
                self.gpu[4][j] = value
                self.read()
            self.gpu[4][j] = old


if __name__ == "__main__":
    unittest.main()
