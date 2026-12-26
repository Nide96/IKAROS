"""CPU-only fixtures for the 0.23 relay. Never dispatch a hardware job."""

import csv
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools import codex_780m as bridge
from tools import validation_vol as reader


class LongFlight(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        isolate = patch.object(bridge, "BOX", self.root / "isolated")
        isolate.start()
        self.addCleanup(isolate.stop)

    def test_apercus_quartiers(self):
        for kind in (None, "vols", "inspection"):
            with self.assertRaises(ValueError):
                bridge.request(1, sdl_gpu=True, validation=kind, quartiers=True)
        job = bridge.request(1, sdl_gpu=True, validation="apercus", quartiers=True)
        self.assertTrue(job["quartiers"])
        self.assertEqual(job, bridge.load())
        self.assertTrue(job["taa"])
        self.assertEqual(reader.workload("apercus", True)[:2], ("quartiers", ("paris",)))
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True, validation="apercus")

    def test_strict_protocol(self):
        for kind in ("apercus", "vols", "inspection"):
            options = {"sdl_gpu": True, "validation": kind}
            for invalid in (
                {"medium": True},
                {"mondes": True},
                {"sdl_gpu": False},
                {"profiles": True},
                {"offscreen": True},
                {"validation": "unexpected"},
                {"acro": True},
                {"coeur": "visite"},
                {"validation": True},
                {"freestyle": True},
            ):
                with self.assertRaises(ValueError):
                    bridge.request(1, **(options | invalid))
            with self.assertRaises(ValueError):
                bridge.request(3, **options)
            job = bridge.request(1, **options)
            self.assertTrue(job["taa"])
            self.assertEqual(job, bridge.load())
            self.assertEqual(job["id"], bridge.request(1, **options)["id"])
            with self.assertRaises(ValueError):
                bridge.request(
                    1, sdl_gpu=True, validation="apercus" if kind == "vols" else "vols"
                )
            with self.assertRaises(ValueError):
                bridge.check_sources(job | {"validation_sources": "replaced"})
            for changes in (
                {"taa": False},
                {"profiles": True},
                {"medium": True},
                {"validation": "unknown"},
                {"passes": 3},
            ):
                bridge.save(job["id"] + ".json", job | changes)
                with self.assertRaises(ValueError):
                    bridge.load()
            bridge.save(job["id"] + ".json", job)
            bridge.cancel(job["id"])

    def test_clock_and_frames(self):
        # Artificial 20 Hz clock and straight line; this is only an analyser
        # fixture, not evidence for the hardware or the flight controller.
        paths = [self.root / "flight.csv", self.root / "trace.csv"]
        count = 2401
        ns = 50_000_000

        def generate(error):
            with paths[0].open("w") as a, paths[1].open("w") as b:
                csv1, csv2 = csv.writer(a), csv.writer(b)
                csv1.writerow(
                    [
                        "frame",
                        "tick",
                        "ns",
                        "x",
                        "y",
                        "z",
                        "up",
                        "speed",
                        "scale",
                        "mirror",
                        "width",
                        "height",
                        "mirror_w",
                        "mirror_h",
                        "shadow",
                        "uploaded",
                        "walkers",
                        "cars",
                        "trains",
                    ]
                )
                csv2.writerow(
                    [
                        "view",
                        "frame",
                        "monotonic_ns",
                        "route_ns",
                        "wait_ns",
                        "near_updated",
                    ]
                )
                for i in range(count):
                    dark = -1 if i in (44 * 20, 91 * 20) else 1
                    csv1.writerow(
                        [
                            i,
                            i * 24 + int(error == "tick" and i == 20),
                            ns,
                            300 if error == "jump" and i == 7 else 0.4 * i,
                            4,
                            25,
                            1 if error == "flip" else dark,
                            8,
                            110,
                            110,
                            2112,
                            1320,
                            2112,
                            1320,
                            1536 if error == "shadow" else 3072,
                            1,
                            7,
                            -1 if error == "cars" and i == 16 else 9,
                            0,
                        ]
                    )
                    csv2.writerow(["rivoli", i, 100000000 + i * ns, 234, 345, 0])

        report = {"Frames": count, "Duration ns": count * ns, "Distance m": 960}
        generate("")
        self.assertIn("20.00 i/s", reader.flight_rows(*paths, "rivoli", report))
        for error in ("tick", "jump", "shadow", "flip", "cars"):
            generate(error)
            with self.assertRaises(ValueError):
                reader.flight_rows(*paths, "rivoli", report)

    def test_previews_check_baked_lighting_before_accepting_clips(self):
        # A stale light grid can otherwise result in plausible-looking images.
        stem = "apercus-perth-1798153665731"
        folder = self.root / "captures" / stem
        folder.mkdir(parents=True)
        path = self.root / "runs" / (stem + ".txt")
        path.parent.mkdir()
        model = "AMD Radeon 780M Graphics"
        fields = {
            **reader.FIXED,
            "Renderer": model,
            "Video driver": "wayland",
            "Driver": "radv",
            "IKAROS": "apercus-1",
            "Map": "perth",
            "Present": "offscreen",
            "Viewport": "1920x1200",
            "Internal": "2112x1320",
            "Fullscreen": 0,
            "Frames": 60,
            "FPS": 20,
            "Sites": 6,
        }
        for zones, size, key in (
            ("", 0, "Local light zones"),
            ("quay", 0, "Local light bytes"),
            ("chalet", 7048296, "Local light zones"),
        ):
            fields["Local light zones"] = zones
            fields["Local light bytes"] = size
            path.write_text("".join(f"{k} = {v}\n" for k, v in fields.items()))
            with self.assertRaisesRegex(ValueError, key):
                reader.previews(self.root, model, 0, "perth", stem)

    def test_device(self):
        path = self.root / "report"
        model = "AMD Radeon 780M Graphics"
        for video, device, driver, accept in (
            ("wayland", model + " (RADV PHOENIX)", "Mesa RADV", True),
            ("x11", model, "RADV", False),
            ("wayland", model, "llvmpipe", False),
            ("wayland", "AMD Radeon 680M Graphics", "RADV", False),
            ("wayland", model + " (Lavapipe)", "RADV", False),
        ):
            metadata = reader.FIXED | {
                "Video driver": video,
                "Renderer": device,
                "Driver": driver,
            }
            path.write_text(
                "".join(f"{key} = {value}\n" for key, value in metadata.items())
            )
            if accept:
                report, gpu = reader.data(path, {}, model, None)
                self.assertEqual((video, device, driver), gpu)
                self.assertEqual(report, metadata)
                with self.assertRaises(ValueError):
                    reader.data(path, {}, model, ("wayland", model, "RADV"))
            else:
                with self.assertRaises(ValueError):
                    reader.data(path, {}, model, None)

    def test_video_is_not_a_benchmark(self):
        stream = {
            "codec_type": "video",
            "codec_name": "h264",
            "width": 1920,
            "height": 1200,
            "pix_fmt": "yuv420p",
            "r_frame_rate": "30/1",
            "avg_frame_rate": "30/1",
            "nb_frames": "3600",
            "duration": "120.000000",
        }
        reader.check_stream([stream])
        for bad in (
            [],
            [stream, {"codec_type": "audio"}],
            [stream | {"r_frame_rate": "60/1"}],
            [stream | {"nb_frames": "3599"}],
            [stream | {"duration": "119.966"}],
            [stream | {"width": 960}],
        ):
            with self.assertRaises(ValueError):
                reader.check_stream(bad)
        self.assertNotEqual(
            reader.workload("inspection")[0], reader.workload("vols")[0]
        )
        self.assertNotEqual(
            reader.workload("inspection")[2], reader.workload("vols")[2]
        )
        paris = (
            "rivoli,halles,bretagne,thorigny,sevigne,rosiers,sully,"
            "sens,beauvais,village,eginhard,morland,megisserie,forum,galeries,louvre,boulevards,vivienne,brady,vendomecour,caire,vero,prado"
        )
        self.assertEqual(reader.local_light("rivoli"), (paris, 98838408))
        self.assertEqual(reader.local_light("perth"), ("quay", 7048296))
        self.assertEqual(reader.local_light("lac"), ("chalet", 7339320))

    def test_visual_clock_and_rolls(self):
        route = "rivoli"
        moments = reader.ROUTES[route][2:4]
        points = [
            {
                "frame": i,
                "tick": i * 16,
                "x": i / 3,
                "y": 0,
                "z": 0,
                "up": -1 if i in {30 * t for t in moments} else 1,
                "speed": 10,
                "walkers": 0,
                "cars": 1,
                "trains": 0,
            }
            for i in range(3600)
        ]
        with patch.object(reader, "rows", return_value=points):
            reader.inspect_poses(None, route, 1200)
            for i, changes in (
                (72, {"tick": 1200}),
                (12, {"x": 100}),
                (1200, {"up": float("nan")}),
                (96, {"cars": -1}),
                (30 * moments[0], {"up": 1}),
                (30 * moments[1], {"up": 1}),
            ):
                with patch.dict(points[i], changes), self.assertRaises(ValueError):
                    reader.inspect_poses(None, route, 1200)
            points.pop()
            with self.assertRaises(ValueError):
                reader.inspect_poses(None, route, 1200)
