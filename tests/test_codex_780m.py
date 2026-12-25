"""Tests isolés du relais. Aucune connexion à Codex, aucun rendu ni profil utilisateur."""

import contextlib
import io
import os
import re
import struct
import subprocess
import sys
import tempfile
import time
import unittest
import zlib
from pathlib import Path
from unittest.mock import patch
from uuid import uuid4

from tools import codex_780m as bridge
from tools import mesurer_780m as bench


class RelayTests(unittest.TestCase):
    def setUp(self):
        stack = contextlib.ExitStack()
        self.addCleanup(stack.close)
        self.root = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        stack.enter_context(patch.object(bridge, "BOX", self.root / "runs/codex-780m"))
        stack.enter_context(patch.object(bench, "ROOT", self.root))
        stack.enter_context(contextlib.redirect_stdout(io.StringIO()))
        self.thread = str(uuid4())

    def test_requires_ack(self):
        def fake_cli(cmd, **kwargs):
            self.assertEqual(
                cmd[:5], ["codex", "queue", "--thread", self.thread, "--message"]
            )
            self.assertEqual(cmd[-1], "--resume")
            self.assertFalse(kwargs.get("shell"))
            self.assertNotIn("mesurer_780m.py", cmd[5])
            token = re.search(r"confirmer ([a-f0-9]{24})", cmd[5])[1]
            with self.assertRaises(ValueError):
                bridge.confirm("bad")
            bridge.confirm(token)
            with self.assertRaises(ValueError):
                bridge.confirm(token)

        with (
            bridge.lock("relais", wait=False),
            patch.object(subprocess, "run", side_effect=fake_cli),
        ):
            bridge.connect(self.thread)
            self.assertEqual(bridge.online(), "confirmé")
            with self.assertRaises(BlockingIOError), bridge.lock("relais", wait=False):
                self.fail()
        self.assertEqual(bridge.online(), "arrêté")

    def test_duplicate_and_cancel(self):
        key = bridge.request(1)["id"]
        self.assertEqual(key, bridge.request(1)["id"])
        with self.assertRaises(ValueError):
            bridge.request(3)
        with patch.object(bridge, "send") as send:
            bridge.dispatch(self.thread)
            bridge.dispatch(self.thread)
            send.assert_called_once()
            thread, message = send.call_args.args
            self.assertEqual(thread, self.thread)
            self.assertIn(f"python3 tools/mesurer_780m.py --demande {key}", message)
            self.assertIn("require_escalated", message)
        self.assertEqual(bridge.load(key)["etat"], "transmise")
        bridge.cancel(key)
        with self.assertRaises(ValueError), bridge.measurement(key):
            self.fail()
        self.assertNotEqual(key, bridge.request(3)["id"])

    def test_wait_requires_a_confirmed_bridge(self):
        with (
            patch.object(sys, "argv", ["codex_780m.py", "demander", "--attendre"]),
            self.assertRaises(ValueError),
        ):
            bridge.main()
        self.assertIsNone(bridge.load())

    def test_uncertain_send_does_not_retry(self):
        key = bridge.request(3)["id"]
        with patch.object(
            bridge, "send", side_effect=subprocess.TimeoutExpired("codex", 30)
        ) as send:
            bridge.dispatch(self.thread)
            bridge.dispatch(self.thread)
            send.assert_called_once()
        self.assertEqual(bridge.load(key)["etat"], "incertaine")
        bridge.cancel(key, refused=True)
        self.assertEqual(bridge.load(key)["etat"], "refusee")
        with self.assertRaises(ValueError), bridge.measurement(key):
            self.fail()

    def test_timeout_does_not_requeue(self):
        key = bridge.request(1)["id"]
        with self.assertRaises(TimeoutError):
            bridge.wait_for(key, 0)
        self.assertEqual(bridge.load(key)["etat"], "attente")
        with (
            patch.object(time, "time", return_value=time.time() + bridge.TTL + 1),
            self.assertRaises(ValueError),
            bridge.measurement(key),
        ):
            self.fail()
        self.assertEqual(bridge.load(key)["etat"], "expiree")

    def test_wrong_input(self):
        for bad in ("../job", "0" * 23 + ";", "", "not-an-id"):
            with self.assertRaises(ValueError):
                bridge.load(bad)
        for passes in (0, -1, 42, True, "3 ; echo", 1.0):
            with self.assertRaises(ValueError):
                bridge.request(passes)
        with self.assertRaises(ValueError):
            bridge.send("invalid", "")

    def test_changed_source(self):
        key = bridge.request(3)["id"]
        with (
            patch.object(bridge, "source_id", return_value="changed"),
            patch.object(bridge, "send") as send,
        ):
            bridge.dispatch(self.thread)
            send.assert_not_called()
        self.assertEqual(bridge.load(key)["etat"], "erreur")
        key = bridge.request(3)["id"]
        with (
            self.assertRaises(ValueError),
            patch.object(bridge, "source_id", return_value="changed"),
            bridge.measurement(key),
        ):
            self.fail()
        self.assertEqual(bridge.load(key)["etat"], "erreur")

    def test_renderer_rejected_before_first_run(self):
        for renderer in (
            "llvmpipe",
            "softpipe",
            "lavapipe",
            "AMD Radeon 760M Graphics",
        ):
            key = bridge.request(3)["id"]
            diagnostic = f"IKAROS 0.14 • wayland • {renderer} • test"
            with (
                patch.object(sys, "argv", ["mesurer_780m.py", "--demande", key]),
                patch.object(subprocess, "run"),
                patch.object(
                    subprocess, "check_output", return_value=diagnostic
                ) as simulate,
                self.assertRaises(ValueError),
            ):
                bench.main()
            simulate.assert_called_once()
            self.assertEqual(bridge.load(key)["etat"], "erreur")

    def test_lock_excludes_direct_measurement(self):
        key = bridge.request(1)["id"]
        with (
            patch.object(sys, "argv", ["mesurer_780m.py", "--demande", key]),
            patch.object(bench, "run") as run,
            bridge.lock("gpu"),
            self.assertRaises(ValueError),
        ):
            bench.main()
        run.assert_not_called()
        self.assertEqual(bridge.load(key)["etat"], "erreur")

    def fixtures(self, passes, *, requested):
        # Durées synthétiques dans le seul dossier du test, jamais dans runs/ du jeu.
        self.assertTrue(requested)
        stamp = time.time_ns() // 1_000_000
        for index in range(passes):
            for route, name in bench.ROUTES.items():
                stem = self.root / "runs" / f"benchmark-{route}-{stamp + index}"
                stem.with_suffix(".txt").write_text(
                    f"Renderer = {bench.MODEL} (test)\nMap = {name}\n"
                    "Lighting = 1\nWindow = 1920 x 1200\nInternal = 1920 x 1200\n"
                    "Profile = 2\nMSAA = 4\nReflection = 1920 x 1200\nSwap interval = 0\n"
                    "Frames = 3000\nMean FPS = 100\n1% low FPS = 100\np99 ms = 10\n"
                    "Mean GL ms = 8\nWorst GL ms = 8\nVideo driver = test\n"
                )
                stem.with_suffix(".csv").write_text(
                    "frame,ms,gl_ms,blocks_uploaded,blocks_warmed,blocks_reused,lamp_refresh\n"
                    + "".join(f"{i},10,8,1,1,2,0\n" for i in range(3000))
                )
                yield bench.analyse(stem, requested=True)

    def test_texture_metrics(self):
        bridge.request(1)
        list(self.fixtures(1, requested=True))
        path = next((self.root / "runs").glob("benchmark-paris-*.csv"))
        first, *rows = path.read_text().splitlines()
        header = (
            first
            + ",tiles_prefetched,tiles_synchronous,tiles_gpu,stream_wall_ms,geometry_wall_ms,tiles_wall_ms,shadows_wall_ms\n"
        )

        def inject(gpu, total):
            path.write_text(
                header + "".join(f"{r},22,0,{gpu},{total},1.1,0.01,0.2\n" for r in rows)
            )

        inject(22, 1.31)
        self.assertIn(
            "Dalles copiées sur GPU 22", bench.analyse(path, requested=True)[1]
        )
        for copies, total in ((23, 1.31), (22, 1.6), (0, "nan")):
            inject(copies, total)
            with self.assertRaises(ValueError):
                bench.analyse(path, requested=True)

    def test_round_trip(self):
        key = bridge.request(3)["id"]

        def fast_delivery(thread, message):
            # La réponse peut arriver avant le retour de codex queue.
            with (
                patch.object(sys, "argv", ["mesurer_780m.py", "--demande", key]),
                patch.object(bench, "run", side_effect=self.fixtures) as run,
            ):
                bench.main()
                with self.assertRaises(ValueError):
                    bench.main()
                run.assert_called_once()

        with patch.object(bridge, "send", side_effect=fast_delivery):
            bridge.dispatch(self.thread)
        job = bridge.load(key)
        self.assertEqual(job["etat"], "terminee")
        bridge.wait_for(key, 0)
        with self.assertRaises(ValueError):
            bench.verified_summary({**job, "debut_ns": time.time_ns() + 10**9})
        with self.assertRaises(ValueError):
            bench.verified_summary({**job, "passes": 1})
        report = next((self.root / "runs").glob("benchmark-paris-*.txt"))
        report.write_text(report.read_text().replace("(test)", "(Lavapipe)"))
        with self.assertRaises(ValueError):
            bridge.wait_for(key, 0)
        (self.root / "runs" / job["bilan"]).write_text("incomplet")
        with self.assertRaises(ValueError):
            bench.verified_summary(job)

    def test_sdl_relay_is_exclusive(self):
        key = bridge.request(1, sdl_gpu=True)["id"]
        self.assertEqual(key, bridge.request(1, sdl_gpu=True)["id"])
        with self.assertRaises(ValueError):
            bridge.request(1)
        with (
            patch.object(bridge, "sdl_source_id", return_value="changed"),
            self.assertRaises(ValueError),
            bridge.measurement(key),
        ):
            self.fail()
        self.assertEqual(bridge.load(key)["etat"], "erreur")
        bridge.request(1)
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True)

    def sdl_fixtures(self, cmd, *, historical=False, winter=True, **kwargs):
        # Données synthétiques réservées au répertoire temporaire du test.
        self.assertEqual(cmd[0], self.root / "build" / "ikaros_gpu")
        self.assertIn(
            cmd[1],
            (
                "--benchmark-paris",
                "--benchmark-rivoli",
                "--benchmark-perth",
                "--benchmark-alpine",
            ),
        )
        self.assertIn(cmd[2:], ([], ["--taa"], ["--medium"]))
        medium = "--medium" in cmd
        winter = medium and winter
        frames, ms = (1500, 20) if medium else (3000, 10)
        temporal = f"on\nTemporal frames = {frames - 2}" if cmd[2:] else "off"
        weather = "variable" if medium else "clear"
        route = cmd[1].removeprefix("--benchmark-")
        world = bench.sdl.WORLDS.get(route)
        stamp = time.time_ns() // 1_000_000
        renderer = f"{bench.MODEL} (RADV PHOENIX)"
        stem = self.root / "runs" / f"sdlgpu-{route}-{stamp}"
        version = "0.17.0-dev" if historical else bench.sdl.VERSION
        features = (
            ""
            if historical
            else (
                "Tree culling = compute\nWeather simulation = compute\n"
                "Temporal sample = 8\nOcclusion = depth\n"
            )
        )
        if medium:
            features += (
                "Profile = medium\nFrame cap = 60\nDynamic city = on\n"
                "Optimizations = reference\nCamera frames = 300\n"
                "Adaptive changes = 3\nQuality min = 0\nQuality max = 2\n"
            )
        if world:
            activity = "quay" if route == "perth" else "alpine"
            features = features.replace("Dynamic city", "Dynamic scene")
            features += f"Scene activity = {activity}\n"
        elif winter:
            features += "Paris activity = winter\n"
        stem.with_suffix(".txt").write_text(
            f"Renderer = {renderer}\nDriver = radv\nAPI = vulkan\n"
            f"IKAROS = {version}\nMap = {world or bench.ROUTES[route]}\n"
            f"Timing = CPU frame intervals, final queue drained\n{features}"
            "Video driver = wayland\nWindow = 1920 x 1200\nInternal = 1920 x 1200\n"
            f"MSAA = 4\nLighting = 1\nWeather = {weather}\nTemporal AA = {temporal}\n"
            "Present = immediate\nReflection = 1920 x 1200\n"
            f"Swap interval = 0\nFrames = {frames}\nMean FPS = {1000 / ms}\n"
            f"1% low FPS = {1000 / ms}\np99 ms = {ms}\nWorst ms = {ms}\n"
        )
        csv_data = (
            "frame,ms"
            + (
                ",work_ms,quality,rain,snow,tiles_uploaded,tiles_reused,tiles_staged"
                if medium
                else ""
            )
            + (",cars_near,vans_near,holiday_triangles" if winter else "")
            + (",walkers,birds,boats" if world else "")
            + "\n"
        )
        for i in range(frames):
            extra = ""
            if medium:
                tier = (1, 0, 1, 2)[i * 4 // frames]
                snow = int(i >= 1000 and route != "perth")
                tiles = (
                    "0,0,0" if world else f"0,{22 if i == 1000 else 0},{int(i < 56)}"
                )
                extra = f",12,{tier},{int(500 <= i < 1000)},{snow},{tiles}"
            if winter:
                extra += (
                    f",{4 + i % 3},{1 + i % 2},600" if route == "rivoli" else ",0,0,0"
                )
            if world:
                extra += ",4,2,1"
            csv_data += f"{i},{ms}{extra}\n"
        stem.with_suffix(".csv").write_text(csv_data)
        folder = self.root / "captures"
        folder.mkdir(exist_ok=True)

        def chunk(tag, data):
            return (
                struct.pack(">I", len(data))
                + tag
                + data
                + struct.pack(">I", zlib.crc32(tag + data))
            )

        captures = [("", 0), ("-meteo", 80)]
        if not historical:
            # A static control frame need not change with TAA.
            captures.extend([("-brut", 0), ("-taa", 0)])
        if medium:
            captures.extend([("-bleu", 98), ("-vie", 25)])
            if route != "alpine":
                captures.append(("-passants", 65))
            with bench.sdl.camera_path(stem).open("w") as out:
                out.write("camera,frame,ms,work_ms,scale_pct,quality\n")
                for i, camera in enumerate(bench.sdl.CAMERAS):
                    captures.append(("-" + camera, 33 + i))
                    for frame in range(bench.sdl.CAMERA_FRAMES):
                        out.write(f"{camera},{frame},16.667,12,100,1\n")
        if winter:
            captures.append(("-noel", 125))
        for suffix, color in captures:
            (folder / (stem.name + suffix + ".png")).write_bytes(
                b"\x89PNG\r\n\x1a\n"
                + chunk(b"IHDR", struct.pack(">II5B", 1920, 1200, 8, 0, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress((b"\0" + bytes([color]) * 1920) * 1200))
                + chunk(b"IEND", b"")
            )
        # Fast fixtures can complete inside the same coarse filesystem
        # clock tick as start_ns. Timestamp only the temporary test files.
        finished = time.time_ns()
        for fixture in [
            stem.with_suffix(".txt"),
            stem.with_suffix(".csv"),
            *folder.glob(stem.name + "*.png"),
            *stem.parent.glob("cameras-" + stem.name + ".csv"),
        ]:
            os.utime(fixture, ns=(finished, finished))
        return (
            f"Contrôle Vulkan • wayland • {renderer} • radv\n"
            f"Contrôle Vulkan • wayland • {renderer} • radv\n"
            f"Rapport • runs/{stem.name}.txt\n"
        )

    def test_sdl_round_trip(self):
        with patch.object(
            sys, "argv", ["codex_780m.py", "demander", "--sdl-gpu", "--passes", "1"]
        ):
            bridge.main()
        key = bridge.load()["id"]
        with (
            patch.object(sys, "argv", ["mesurer_780m.py", "--demande", key]),
            patch.object(subprocess, "run") as build,
            patch.object(subprocess, "check_output", side_effect=self.sdl_fixtures),
        ):
            bench.main()
        self.assertEqual(build.call_args.args[0][-1], "ikaros_gpu")
        job = bridge.load(key)
        self.assertEqual(job["etat"], "terminee")
        bridge.wait_for(key, 0)
        summary = bench.verified_summary(job)
        self.assertIn("SDL GPU / Vulkan RADV", summary)
        self.assertNotIn("MSAA 4", summary)
        report = next((self.root / "runs").glob("sdlgpu-paris-*.txt"))
        original = report.read_text()
        with self.assertRaises(ValueError):
            bench.analyse(report, requested=True)
        for bad, replacement in (
            ("780M", "760M"),
            ("RADV PHOENIX", "Lavapipe"),
            ("Driver = radv", "Driver = swrast"),
            ("vulkan", "opengl"),
            ("wayland", "x11"),
            (bench.sdl.VERSION, "0.16.0-dev"),
            (bench.sdl.VERSION, "0.17.0-dev"),
            ("Temporal AA = off", "Temporal AA = on"),
            ("Temporal AA = off", "Temporal AA = off\nParis activity = winter"),
            ("Tree culling = compute\n", ""),
            ("Weather simulation = compute", "Weather simulation = cpu"),
            ("Temporal sample = 8", "Temporal sample = 7"),
            ("Occlusion = depth", "Occlusion = off"),
            ("Timing = CPU frame intervals, final queue drained", "Timing = gpu"),
            ("1920 x 1200", "1280 x 720"),
            ("Worst ms = 10", "Worst ms = 11"),
        ):
            report.write_text(original.replace(bad, replacement))
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                bench.verified_summary(job)
        report.write_text(original)
        image = self.root / "captures" / (report.stem + ".png")
        for suffix in ("-brut", "-taa"):
            shot = image.with_name(report.stem + suffix + ".png")
            saved = shot.read_bytes()
            shot.unlink()
            with self.subTest(suffix=suffix), self.assertRaises(ValueError):
                bench.verified_summary(job)
            shot.write_bytes(saved[:24])
            with self.assertRaises(ValueError):
                bridge.wait_for(key, 0)
            shot.write_bytes(saved)
        weather = image.with_name(report.stem + "-meteo.png")
        original_png = weather.read_bytes()
        weather.unlink()
        with self.assertRaises(ValueError):
            bridge.wait_for(key, 0)
        for invalid in (
            original_png[:24],
            original_png[:50] + b"bad" + original_png[53:],
            image.read_bytes(),
        ):
            weather.write_bytes(invalid)
            with self.assertRaises(ValueError):
                bridge.wait_for(key, 0)
        weather.write_bytes(original_png)
        image.write_bytes(image.read_bytes()[:24])
        with self.assertRaises(ValueError):
            bridge.wait_for(key, 0)

    def test_sdl_taa(self):
        with self.assertRaises(ValueError):
            bridge.request(1, taa=True)
        with (
            patch.object(sys, "argv", ["mesurer_780m.py", "--taa"]),
            contextlib.redirect_stderr(io.StringIO()),
            self.assertRaises(SystemExit),
        ):
            bench.main()
        with patch.object(
            sys,
            "argv",
            ["codex_780m.py", "demander", "--sdl-gpu", "--taa", "--passes", "1"],
        ):
            bridge.main()
        key = bridge.load()["id"]
        self.assertEqual(key, bridge.request(1, sdl_gpu=True, taa=True)["id"])
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True)
        with (
            patch.object(sys, "argv", ["mesurer_780m.py", "--demande", key]),
            patch.object(subprocess, "run"),
            patch.object(subprocess, "check_output", side_effect=self.sdl_fixtures),
        ):
            bench.main()
        job = bridge.load(key)
        bridge.wait_for(key, 0)
        self.assertIn("TAA actif", bench.verified_summary(job))
        with self.assertRaises(ValueError):
            bench.verified_summary({**job, "taa": False})
        report = next((self.root / "runs").glob("sdlgpu-paris-*.txt"))
        with patch.object(
            sys,
            "argv",
            ["mesurer_780m.py", "--sdl-gpu", "--taa", "--analyse", str(report)],
        ):
            bench.main()
        original = report.read_text()
        for number in ("2996", "3000"):
            report.write_text(original.replace("2998", number))
            bench.analyse(report, sdl_gpu=True, taa=True)
        for number in ("2995", "3001", "2998.0", "nan", ""):
            report.write_text(original.replace("2998", number))
            with self.subTest(number=number), self.assertRaises(ValueError):
                bench.analyse(report, sdl_gpu=True, taa=True)
        report.write_text(original.replace("Temporal frames = 2998\n", ""))
        with self.assertRaises(ValueError):
            bench.analyse(report, sdl_gpu=True, taa=True)

    def test_adaptive_telemetry(self):
        report = {
            "Render scale min": "90",
            "Reflection scale min": "90",
            "Resolution resets": "2",
        }
        rows = [
            {
                "frame": i,
                "scale_pct": scale,
                "reflection_pct": mirror,
                "blocks_direct": 0,
                "blocks_staged": 1,
                "record_ms": 2,
                "wait_ms": 10,
                "acquire_ms": 0.1,
                "work_ms": 12,
                "ms": 16.67,
            }
            for i, (scale, mirror) in enumerate(
                ((100, 100), (100, 90), (90, 90), (100, 90), (100, 100))
            )
        ]
        self.assertIn("90 %", bench.validate_adaptive(rows, report))
        for field, value in (
            ("scale_pct", 89),
            ("reflection_pct", 100),
            ("blocks_staged", 2),
            ("acquire_ms", 8),
            ("wait_ms", "nan"),
            ("record_ms", 1.99),
        ):
            damaged = rows.copy()
            damaged[2] = {**rows[2], field: value}
            with self.subTest(field=field), self.assertRaises(ValueError):
                bench.validate_adaptive(damaged, report)
        with self.assertRaises(ValueError):
            bench.validate_adaptive(rows, {**report, "Resolution resets": "1"})

    def test_sdl_medium(self):
        with self.assertRaises(ValueError):
            bridge.request(1, medium=True)
        with (
            patch.object(sys, "argv", ["mesurer_780m.py", "--medium"]),
            contextlib.redirect_stderr(io.StringIO()),
            self.assertRaises(SystemExit),
        ):
            bench.main()
        flags = ["--sdl-gpu", "--medium", "--passes", "1"]
        with patch.object(sys, "argv", ["codex_780m.py", "demander", *flags]):
            bridge.main()
        job = bridge.load()
        key = job["id"]
        self.assertTrue(job["medium"] and job["taa"])
        self.assertEqual(
            key, bridge.request(1, sdl_gpu=True, taa=True, medium=True)["id"]
        )
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True, taa=True)
        with (
            patch.object(sys, "argv", ["mesurer_780m.py", "--demande", key]),
            patch.object(subprocess, "run"),
            patch.object(
                subprocess, "check_output", side_effect=self.sdl_fixtures
            ) as binary,
        ):
            bench.main()
        self.assertEqual(binary.call_args.args[0][2:], ["--medium"])
        job = bridge.load(key)
        bridge.wait_for(key, 0)
        summary = bench.verified_summary(job)
        self.assertIn("Profil Moyen", summary)
        self.assertIn("limite à 60 FPS", summary)
        self.assertIn("0.00% sous 48 FPS", summary)
        self.assertIn("Véhicules à moins de 150 m   4 à 6", summary)
        self.assertIn("Dont fourgons et minibus   1 à 2", summary)
        self.assertIn("Noël   600 à 600 triangles", summary)
        self.assertIn("Véhicules à moins de 150 m   0 à 0", summary)
        with self.assertRaises(ValueError):
            bench.verified_summary({**job, "medium": False})
        report = next((self.root / "runs").glob("sdlgpu-paris-*.txt"))
        with patch.object(
            sys,
            "argv",
            ["mesurer_780m.py", "--sdl-gpu", "--medium", "--analyse", str(report)],
        ):
            bench.main()
        with self.assertRaises(ValueError):
            bench.analyse(report, sdl_gpu=True, taa=True)
        cameras = bench.sdl.camera_path(report)
        original_trace = cameras.read_text()
        for damaged in (
            original_trace.replace("fpv,1,", "cinema,1,", 1),
            original_trace.replace("fpv,1,", "fpv,0,", 1),
            original_trace.replace("16.667", "nan", 1),
            original_trace.replace(",12,100,", ",17,100,", 1),
            original_trace.rsplit("\n", 2)[0] + "\n",
        ):
            cameras.write_text(damaged)
            with self.assertRaises(ValueError):
                bench.sdl.camera_samples(report)
        cameras.write_text(original_trace.replace(",12,100,", ",13,100,", 1))
        with self.assertRaises(ValueError):
            bench.verified_summary(job)
        cameras.write_text(original_trace)
        trace = report.with_suffix(".csv")
        data = trace.read_text()
        for bad in ("nan,1,0,0", "24,1,0,0", "12,3,0,0", "12,1,1,1"):
            trace.write_text(data.replace("12,1,0,0", bad, 1))
            with self.assertRaises(ValueError):
                bench.analyse(report, sdl_gpu=True, medium=True)
        trace.write_text(data.replace(",0,22,0,", ",0,22,1,"))
        with self.assertRaises(ValueError):
            bench.analyse(report, sdl_gpu=True, medium=True)
        trace.write_text(data)
        original = report.read_text()
        for field, value in (
            ("Profile", "high"),
            ("Frame cap", "0"),
            ("Dynamic city", "off"),
            ("Paris activity", "summer"),
            ("Weather", "clear"),
            ("Temporal AA", "off"),
            ("Temporal frames", "0"),
            ("Adaptive changes", "-1"),
            ("Adaptive changes", "1.5"),
            ("Quality min", "-1"),
            ("Quality max", "3"),
        ):
            report.write_text(
                re.sub(
                    rf"^{field} = .*",
                    f"{field} = {value}",
                    original,
                    flags=re.MULTILINE,
                )
            )
            with self.subTest(field=field, value=value), self.assertRaises(ValueError):
                bench.analyse(report, sdl_gpu=True, medium=True)
        report.write_text(
            original.replace("Quality min = 0", "Quality min = 2").replace(
                "Quality max = 2", "Quality max = 1"
            )
        )
        with self.assertRaises(ValueError):
            bench.analyse(report, sdl_gpu=True, medium=True)
        with (
            patch.object(sys, "argv", ["mesurer_780m.py", *flags]),
            patch.object(subprocess, "run"),
            patch.object(
                subprocess, "check_output", side_effect=self.sdl_fixtures
            ) as binary,
        ):
            bench.main()
        self.assertEqual(binary.call_args.args[0][2:], ["--medium"])

    def test_sdl_worlds_request(self):
        for flags in ([], ["--sdl-gpu"], ["--medium"], ["--sdl-gpu", "--taa"]):
            with (
                patch.object(sys, "argv", ["mesurer_780m.py", "--mondes", *flags]),
                contextlib.redirect_stderr(io.StringIO()),
                self.assertRaises(SystemExit),
            ):
                bench.main()
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True, mondes=True)
        flags = ["--sdl-gpu", "--medium", "--mondes"]
        with patch.object(
            sys, "argv", ["codex_780m.py", "demander", *flags, "--passes", "1"]
        ):
            bridge.main()
        profile = {"sdl_gpu": True, "medium": True, "mondes": True}
        key = bridge.load()["id"]
        self.assertEqual(key, bridge.request(1, **profile)["id"])
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True, medium=True)
        with patch.object(bridge, "send") as send:
            bridge.dispatch(self.thread)
            self.assertIn(f"mesurer_780m.py --demande {key}", send.call_args.args[1])
        with (
            patch.object(sys, "argv", ["mesurer_780m.py", "--demande", key]),
            patch.object(subprocess, "run"),
            patch.object(
                subprocess, "check_output", side_effect=self.sdl_fixtures
            ) as binary,
        ):
            bench.main()
        self.assertEqual(
            [call.args[0][1:] for call in binary.call_args_list],
            [["--benchmark-perth", "--medium"], ["--benchmark-alpine", "--medium"]],
        )
        job = bridge.load(key)
        bridge.wait_for(key, 0)
        summary = bench.verified_summary(job)
        self.assertTrue(job["bilan"].startswith("bilan-sdlgpu-mondes-780m-"))
        for name in (
            "Perth / Elizabeth Quay (IKQ1)",
            "Lac alpin (IKL1)",
            "Promeneurs   4 à 4",
            "Oiseaux   2 à 2",
            "Bateaux   1 à 1",
        ):
            self.assertIn(name, summary)
        self.assertNotIn("Paris", summary)
        with self.assertRaises(ValueError):
            bench.verified_summary({**job, "mondes": False})
        report = next((self.root / "runs").glob("sdlgpu-perth-*.txt"))
        with patch.object(
            sys, "argv", ["mesurer_780m.py", *flags, "--analyse", str(report)]
        ):
            bench.main()
        with self.assertRaises(ValueError):
            bench.analyse(report, sdl_gpu=True, medium=True)
        original = report.read_text()
        for field, change in (
            ("Scene activity = quay", "Scene activity = alpine"),
            ("Scene activity = quay", "Paris activity = winter"),
            ("Dynamic scene = on", "Dynamic scene = off"),
            ("RADV PHOENIX", "Lavapipe"),
        ):
            report.write_text(original.replace(field, change))
            with self.subTest(field=field), self.assertRaises(ValueError):
                bench.analyse(report, **profile)
        report.write_text(original)
        (self.root / "captures" / (report.stem + "-noel.png")).unlink()
        with self.assertRaises(ValueError):
            bench.verified_summary(job)

    def test_sdl_worlds_activity(self):
        (self.root / "runs").mkdir()
        for route in ("perth", "alpine"):
            cmd = [
                self.root / "build" / "ikaros_gpu",
                f"--benchmark-{route}",
                "--medium",
            ]
            out = self.sdl_fixtures(cmd)
            report = self.root / out.split("Rapport • ")[1].strip()
            trace = report.with_suffix(".csv")
            data = trace.read_text()
            if route == "perth":
                invalid = data.replace("12,1,0,0", "12,1,0,1", 1)
            else:
                invalid = data.replace(",0,0,0,4,2,1\n", ",1,0,0,4,2,1\n", 1)
            for bad in (
                invalid,
                data.replace(",birds,", ",boats,"),
                data.replace(",4,2,1\n", ",4,-2,1\n", 1),
                data.replace(",4,2,1\n", ",4,2,\n", 1),
            ):
                trace.write_text(bad)
                with self.assertRaises(ValueError):
                    bench.analyse(report, sdl_gpu=True, medium=True, mondes=True)

    def test_sdl_winter_counters(self):
        (self.root / "runs").mkdir()
        cmd = [self.root / "build" / "ikaros_gpu", "--benchmark-rivoli", "--medium"]
        out = self.sdl_fixtures(cmd)
        report = self.root / out.split("Rapport • ")[1].strip()
        trace = report.with_suffix(".csv")
        data = trace.read_text()
        for bad in (
            data.replace("cars_near,", ""),
            data.replace("cars_near,", "cars_near,cars_near,"),
            data.replace(",4,1,600\n", ",4,5,600\n", 1),
            data.replace(",4,1,600\n", ",4,-1,600\n", 1),
            data.replace(",4,1,600\n", ",4,1,\n", 1),
            data.replace(",600\n", ",0\n"),
            re.sub(r",[456],[12],600\n", ",4,1,600\n", data),
        ):
            trace.write_text(bad)
            with self.assertRaises(ValueError):
                bench.analyse(report, sdl_gpu=True, medium=True)
        trace.write_text(data)
        report.write_text(report.read_text().replace("Paris activity = winter\n", ""))
        with self.assertRaises(ValueError):
            bench.analyse(report, sdl_gpu=True, medium=True)

    def test_sdl_medium_before_winter(self):
        (self.root / "runs").mkdir()
        binary = self.root / "build" / "ikaros_gpu"
        out = self.sdl_fixtures(
            [binary, "--benchmark-rivoli", "--medium"], winter=False
        )
        report = self.root / out.split("Rapport • ")[1].strip()
        result = bench.analyse(report, sdl_gpu=True, medium=True)
        self.assertNotIn("Véhicules", result[1])
        with (
            patch.object(subprocess, "check_output", return_value=out),
            patch.object(bench.sdl.time, "time_ns", return_value=0),
            self.assertRaisesRegex(ValueError, "Paris activity"),
        ):
            bench.sdl.run_one(self.root, binary, "rivoli", bench.MODEL, medium=True)

    def test_sdl_medium_archive_protocols(self):
        (self.root / "runs").mkdir()
        binary = self.root / "build" / "ikaros_gpu"
        out = self.sdl_fixtures([binary, "--benchmark-rivoli", "--medium"])
        report = self.root / out.split("Rapport • ")[1].strip()
        current = report.read_text()
        for version in (
            "0.30.0", "0.23.0-dev", "0.22.0-rc.1+paris", "0.22.0-rc.1", "0.22.0-dev", "0.21.0-rc.1", "0.21.0-dev", "0.20.0-rc.1",
            "0.20.0-dev", "0.19.0-rc.1", "0.19.0-dev", "0.18.0-dev", "0.17.1-dev",
        ):
            with self.subTest(version=version):
                archived = current.replace(bench.sdl.VERSION, version)
                if version == "0.17.1-dev":
                    archived = archived.replace(
                        "Optimizations = reference\nCamera frames = 300\n", ""
                    )
                    bench.sdl.camera_path(report).unlink()
                report.write_text(archived)
                bench.sdl.check_files(report, 0, medium=True)
                entry = bench.analyse(report, sdl_gpu=True, medium=True)[1]
                self.assertEqual("Caméras SHA256" in entry, version != "0.17.1-dev")
                with self.assertRaisesRegex(ValueError, "archives"):
                    bench.sdl.check_files(report, 0, medium=True, live=True)
                field = (
                    "Camera frames" if version != "0.17.1-dev" else "Temporal sample"
                )
                report.write_text(archived.replace(field, "Champ inconnu"))
                with self.assertRaisesRegex(ValueError, field):
                    bench.analyse(report, sdl_gpu=True, medium=True)

    def test_sdl_legacy_read_only(self):
        key = bridge.request(1, sdl_gpu=True)["id"]
        binary = self.root / "build" / "ikaros_gpu"

        def historical(*args, **kwargs):
            return self.sdl_fixtures(*args, historical=True, **kwargs)

        # Reconstruct the prior release's stored results in the temporary tree.
        with bridge.measurement(key) as job:
            reports = []
            for route in bench.ROUTES:
                out = historical([binary, f"--benchmark-{route}"])
                reports.append(self.root / out.split("Rapport • ")[1].strip())
            results = [bench.analyse(p, sdl_gpu=True) for p in reports]
            with patch.object(bench, "run_sdl", return_value=results):
                bench.measure(1, job)
        bridge.wait_for(key, 0)
        with patch.object(
            sys,
            "argv",
            ["mesurer_780m.py", "--sdl-gpu", "--analyse", *map(str, reports)],
        ):
            bench.main()
        # A fresh execution must reject the same old version, even if its clocks
        # and hardware identity match the current protocol.
        with (
            patch.object(subprocess, "check_output", side_effect=historical),
            self.assertRaisesRegex(ValueError, "archives"),
        ):
            bench.sdl.run_one(self.root, binary, "paris", bench.MODEL)

    def test_sdl_invalid_startup(self):
        check = f"Contrôle Vulkan • wayland • {bench.MODEL} • radv\n"
        for startup in (
            "",
            check,
            check * 3,
            check + check.replace("780M", "760M"),
            check.replace(bench.MODEL, "Lavapipe") * 2,
            check.replace("780M", "760M") * 2,
            check.replace("radv", "softpipe") * 2,
        ):
            with (
                patch.object(subprocess, "check_output", return_value=startup),
                self.assertRaisesRegex(ValueError, "initial|refusé"),
            ):
                bench.sdl.run_one(self.root, "binary", "paris", bench.MODEL)


if __name__ == "__main__":
    unittest.main()
