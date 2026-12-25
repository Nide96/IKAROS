"""Contrôles CPU du protocole de démarrage, sans envoi et sans pilote graphique."""

import contextlib
import io
import tempfile
import time
import unittest
from pathlib import Path
from unittest.mock import patch

from tools import codex_780m as bridge
from tools import mesurer_780m as bench
from tools import mesurer_demarrage as startup


class Startup(unittest.TestCase):
    def setUp(self):
        stack = contextlib.ExitStack()
        self.addCleanup(stack.close)
        self.root = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        stack.enter_context(patch.object(bridge, "BOX", self.root / "isolated"))
        stack.enter_context(patch.object(bench, "ROOT", self.root))
        stack.enter_context(contextlib.redirect_stdout(io.StringIO()))
        self.options = dict(sdl_gpu=True, startup=True)

    def test_isolation(self):
        for other in (
            dict(sdl_gpu=False),
            dict(startup=1),
            dict(medium=True),
            dict(acro=True),
            dict(profiles=True),
            dict(offscreen=True),
            dict(validation="vols"),
            dict(mondes=True),
            dict(freestyle=True),
            dict(coeur="rendu"),
        ):
            with self.assertRaises(ValueError):
                bridge.request(1, **(self.options | other))
        with self.assertRaises(ValueError):
            bridge.request(3, **self.options)
        job = bridge.request(1, **self.options)
        self.assertIn("hors écran", bridge.describe(job))
        self.assertEqual(job, bridge.request(1, **self.options))
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True, taa=True)
        for override in (
            dict(taa=False),
            dict(startup=False),
            dict(profiles=True),
            dict(medium=True),
        ):
            bridge.save(job["id"] + ".json", job | override)
            with self.assertRaises(ValueError):
                bridge.load()
        with patch.object(bridge, "startup_source_id", return_value="changed"):
            with self.assertRaises(ValueError):
                bridge.check_sources(job)

    @staticmethod
    def output(stem, stats):
        check = f"Contrôle Vulkan • wayland • {bench.MODEL} (RADV PHOENIX) • radv\n"
        return (
            check * 2
            + f"Rapport • runs/{stem}.txt\nMESA: info: disk shader cache: {stats}\n"
        )

    def test_startup_checks(self):
        stem = "demarrage-rivoli-froid-1750123456789"
        log = self.output(stem, "hits = 0, misses = 3")
        read = lambda text: startup.inspect_log(text, bench.MODEL, "rivoli", "froid")
        self.assertEqual(read(log)[-2:], (0, 3))
        for bad in (
            log.replace("wayland", "x11"),
            log.replace(bench.MODEL, "llvmpipe"),
            log.replace("radv", "lavapipe", 1),
            log.replace("misses = 3", "misses = 0"),
            log.replace("hits = 0", "hits = 3"),
            log.replace("rivoli", "lac"),
            log + log,
        ):
            with self.assertRaises(ValueError):
                read(bad)
        with self.assertRaises(ValueError):
            startup.inspect_log(
                log.replace("froid", "chaud"), bench.MODEL, "rivoli", "chaud"
            )

    def test_round_trip(self):
        (self.root / "runs").mkdir()
        (self.root / "captures").mkdir()
        calls = []

        def fake(command, *, cwd, env, **kwargs):
            route = command[1].removeprefix("--demarrage-")
            state = command[2].removeprefix("--")
            cache = Path(env["MESA_SHADER_CACHE_DIR"])
            self.assertEqual(env["XDG_CACHE_HOME"], str(cache))
            self.assertTrue(cache.is_relative_to(self.root))
            self.assertEqual(cache.name, route)
            self.assertEqual(any(cache.iterdir()), state == "chaud")
            (cache / "test").write_text("only this cache")
            calls.append((route, state))
            stem = f"demarrage-{route}-{state}-{time.time_ns() // 1_000_000}"
            path = cwd / "runs" / stem
            light, weather = startup.ROUTES[route][:2]
            zones, size = startup.local_light(route)
            path.with_suffix(".txt").write_text(
                f"IKAROS = demarrage-1\nAPI = vulkan\nRenderer = {bench.MODEL} (RADV PHOENIX)\n"
                "Video driver = wayland\nDriver = radv\nPresent = offscreen\nFullscreen = 0\n"
                "Viewport = 1920x1200\nInternal = 2112x1320\nMirror = 2112x1320\nShadow = 3072\n"
                "TAA = 1\nMSAA = 4\nTraffic = 1\nMode = ACRO\nPhysics Hz = 480\nFrames = 64\n"
                f"Light = {light}\nWeather = {weather}\nLocal light zones = {zones}\n"
                f"Local light bytes = {size}\nRoute = {route}\nCache = {state}\nLimiter ns = 0\n"
                "Device ns = 10\nScene ns = 15\nArea ns = 6\nRender ns = 3\nFirst ns = 34\n"
                "Pipelines = 20\nPipelines at first = 20\nPipelines ns = 5\n"
            )
            path.with_suffix(".csv").write_text(
                "frame,tick,ns\n" + "".join(f"{i},{i*8},9\n" for i in range(64))
            )
            if state == "chaud":
                for t in startup.SHOTS:
                    (cwd / "captures" / f"{stem}-{t}.png").write_bytes(
                        b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR\x00\x00\x07\x80\x00\x00\x04\xb0"
                        + str(t).encode()
                        + b"IEND\xaeB\x60\x82"
                    )
            return self.output(
                stem,
                "hits = 0, misses = 3" if state == "froid" else "hits = 3, misses = 1",
            )

        job = bridge.request(1, **self.options)
        with (
            bridge.measurement(job["id"]) as current,
            patch.object(bench, "build", return_value=self.root / "test"),
            patch.object(startup.subprocess, "check_output", side_effect=fake),
        ):
            bench.measure(1, current)
        self.assertEqual(tuple(calls), startup.ROUNDS)
        done = bridge.load()
        self.assertEqual(done["etat"], "terminee")
        self.assertEqual(bench.verified_summary(done).count("Première image"), 6)
        with self.assertRaises(ValueError), bridge.measurement(job["id"]):
            self.fail("Demande réutilisée")
        csv = next((self.root / "runs").glob("demarrage-*.csv"))
        csv.write_text(csv.read_text().replace("0,0,9", "0,0,1"))
        with self.assertRaises(ValueError):
            bench.verified_summary(done)
