"""Temporary source tree and queue only. No real relay, display or GPU."""

import sys
import struct
import shutil
import tempfile
import time
import unittest
from pathlib import Path
from unittest.mock import Mock, patch

from tools import codex_780m as bridge
from tools import mesurer_780m as bench
from tools import mesurer_verrieres as sport


class VerrieresRelay(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name).resolve()
        self.app = self.root / ".work/042/app"
        for folder, paths in (
            (self.root, ("CMakeLists.txt", "flight.cfg", "tests/mystery.cpp", "tools/maps.cmake", "tools/mesurer_780m.py",
                         "tools/renderer_check.py", "tools/codex_780m.py", "tools/gpu_materials.cmake",
                         "tools/mesurer_sdlgpu.py", "tools/mesurer_verrieres.py", "src/main.cpp")),
            (self.app, ("CMakeLists.txt", "flight.cfg", "src/gpu/main.cpp", "tests/verrieres.cpp",
                        "tools/maps.cmake", "tools/gpu_materials.cmake")),
        ):
            for name in paths:
                path = folder / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(name)
        (self.root / "assets").mkdir()
        (self.app / "assets").symlink_to(self.root / "assets", target_is_directory=True)
        for module, name, value in (
            (bridge, "ROOT", self.root),
            (bridge, "BOX", self.root / "runs/codex-780m"),
            (bench, "ROOT", self.root),
        ):
            p = patch.object(module, name, value)
            p.start()
            self.addCleanup(p.stop)
        self.opts = {"sdl_gpu": True, "verrieres_sport": True}

    def test_halles_isolated_build(self):
        app = self.root / ".work/043/app"
        shutil.copytree(self.app, app, symlinks=True)
        (app / "tests/verrieres.cpp").rename(app / "tests/ventre.cpp")
        for extra in ({"verrieres_sport": True}, {"medium": True}, {"film_verrieres": True},
                      {"offscreen": True}, {"validation": "vols"}):
            with self.assertRaises(ValueError):
                bridge.request(1, sdl_gpu=True, ventre_sport=True, **extra)
        with patch.object(sys, "argv", ["codex_780m.py", "demander", "--ventre-sport",
                                        "--sdl-gpu", "--passes", "1"]):
            bridge.main()
        job = bridge.load()
        self.assertIn("Le Ventre de Paris", bridge.describe(job))
        self.assertTrue(job["ventre_sport"] and job["taa"])
        self.assertNotIn("verrieres_sport", job)
        self.assertFalse(bridge.valid_verrieres(job | {"verrieres_sport": True}))
        self.assertFalse(bridge.valid_verrieres(job | {"film_verrieres": True}))
        (self.app / "src/gpu/main.cpp").write_text("unrelated change")
        bridge.check_sources(job)
        (app / "tests/ventre.cpp").write_text("changed")
        with self.assertRaisesRegex(ValueError, "Sources modifiées"):
            bridge.check_sources(job)

    def test_sentier_isolated_build(self):
        app = self.root / ".work/044/app"
        shutil.copytree(self.app, app, symlinks=True)
        (app / "tests/verrieres.cpp").rename(app / "tests/sentier.cpp")
        for extra in ({"ventre_sport": True}, {"verrieres_sport": True}, {"medium": True}, {"film_verrieres": True},
                      {"offscreen": True}, {"validation": "vols"}):
            with self.assertRaises(ValueError):
                bridge.request(1, sdl_gpu=True, sentier_sport=True, **extra)
        with patch.object(sys, "argv", ["codex_780m.py", "demander", "--sentier-sport",
                                        "--sdl-gpu", "--passes", "1"]):
            bridge.main()
        job = bridge.load()
        self.assertIn("Les Secrets du Sentier", bridge.describe(job))
        self.assertTrue(job["sentier_sport"] and job["taa"])
        self.assertNotIn("verrieres_sport", job)
        self.assertFalse(bridge.valid_verrieres(job | {"verrieres_sport": True}))
        self.assertFalse(bridge.valid_verrieres(job | {"film_verrieres": True}))
        self.assertFalse(bridge.valid_verrieres(job | {"ventre_sport": True}))
        self.assertFalse(bridge.valid_verrieres(job | {"verrieres_sources": job["sentier_sources"]}))
        self.assertEqual(job, bridge.request(1, sdl_gpu=True, sentier_sport=True))
        (self.app / "src/gpu/main.cpp").write_text("unrelated change")
        bridge.check_sources(job)
        (app / "tests/sentier.cpp").write_text("changed")
        with self.assertRaisesRegex(ValueError, "Sources modifiées"):
            bridge.check_sources(job)

    def navigation_build(self):
        app = self.root / ".work/045/app"
        shutil.copytree(self.app, app, symlinks=True)
        (app / "tests/verrieres.cpp").rename(app / "tests/sentier.cpp")
        return app

    def test_navigation_is_exclusive_and_pins_its_own_build(self):
        app = self.navigation_build()
        shutil.copytree(app, self.root / ".work/044/app", symlinks=True)
        opts = {"sdl_gpu": True, "navigation_paris": True}
        for extra in ({"sentier_sport": True}, {"ventre_sport": True}, {"verrieres_sport": True},
                      {"film_verrieres": True}, {"navigation_paris": 1}, {"record": True}, {"medium": True},
                      {"offscreen": True}, {"validation": "vols"}, {"sdl_gpu": False}):
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                bridge.request(1, **(opts | extra))
        with self.assertRaises(ValueError):
            bridge.request(3, **opts)
        with patch.object(sys, "argv", ["codex_780m.py", "demander", "--navigation-paris",
                                        "--sdl-gpu", "--passes", "1"]):
            bridge.main()
        job = bridge.load()
        self.assertIn("Rue Montorgueil", bridge.describe(job))
        self.assertTrue(job["navigation_paris"] and job["taa"])
        self.assertEqual(sport.key(job), "navigation-paris-" + job["id"])
        self.assertEqual(job, bridge.request(1, **opts))
        sources = job["navigation_sources"]
        self.assertNotEqual(sources, bridge.verrieres_source_id(sentier=True))
        for extra in ({"sentier_sport": True}, {"film_verrieres": False}, {"navigation_paris": 1},
                      {"taa": False}, {"sentier_sources": sources}, {"verrieres_sources": sources}):
            with self.subTest(extra=extra):
                self.assertFalse(bridge.valid_verrieres(job | extra))
        self.assertFalse(bridge.valid_verrieres({"navigation_sources": sources}))
        with self.assertRaisesRegex(ValueError, "autre demande"):
            bridge.request(1, sdl_gpu=True, sentier_sport=True)
        (self.root / ".work/044/app/tests/sentier.cpp").write_text("unrelated change")
        bridge.check_sources(job)
        (app / "tests/sentier.cpp").write_text("changed")
        with self.assertRaisesRegex(ValueError, "Sources modifiées"):
            bridge.check_sources(job)

    def test_pad_requires_navigation_and_is_part_of_request_identity(self):
        self.navigation_build()
        for opts in ({}, self.opts, {"sdl_gpu": True, "sentier_sport": True}):
            with self.subTest(opts=opts), self.assertRaisesRegex(ValueError, "--manette"):
                bridge.request(1, **opts, manette=True)
        with self.assertRaisesRegex(ValueError, "--manette"):
            bridge.request(1, sdl_gpu=True, navigation_paris=True, manette=1)
        with patch.object(sys, "argv", ["codex_780m.py", "demander", "--navigation-paris", "--manette",
                                        "--sdl-gpu", "--passes", "1"]), patch("builtins.print"):
            bridge.main()
        job = bridge.load()
        self.assertIs(job["manette"], True)
        self.assertIn("manette", bridge.describe(job))
        self.assertEqual(job, bridge.request(1, sdl_gpu=True, navigation_paris=True, manette=True))
        with self.assertRaisesRegex(ValueError, "autre demande"):
            bridge.request(1, sdl_gpu=True, navigation_paris=True)
        self.assertFalse(bridge.valid_verrieres({"manette": True}))
        for invalid in (False, None, 1, "yes"):
            self.assertFalse(bridge.valid_verrieres(job | {"manette": invalid}))

    def test_pad_summary_requires_all_steps_on_a_controller(self):
        data = {"Pad type": "Xbox", "Pad steps": "10", "Pad status": "complete"}
        for k in data:
            with self.subTest(k=k), self.assertRaises(ValueError):
                sport.pad_summary({f: v for f, v in data.items() if f != k})
        for invalid in ({"Pad type": "none"}, {"Pad type": "unrecognised"}, {"Pad steps": "9"},
                        {"Pad steps": "-1"}, {"Pad steps": "11"}, {"Pad steps": "1.5"}, {"Pad status": "ok"}):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                sport.pad_summary(data | invalid)
        for status, kind, n in (("skipped", "DualSense", "0"), ("timeout", "Xbox", "9"),
                                ("disconnected", "Gamepad", "6"), ("unavailable", "none", "0")):
            msg = sport.pad_summary({"Pad type": kind, "Pad steps": n, "Pad status": status})
            self.assertIn(f"{kind} • {n}/10 étapes • {status} • non validée", msg)

    def test_navigation_mock_flight_and_replay_validation(self):
        self.mock_navigation(False)

    def test_navigation_with_gamepad(self):
        self.mock_navigation(True)

    def mock_navigation(self, pad):
        app = self.navigation_build()
        (self.root / "local").mkdir()
        (self.root / "local/benchmark-gpu.txt").write_text(bench.MODEL)
        job = bridge.request(1, sdl_gpu=True, navigation_paris=True, manette=pad)
        job["debut_ns"] = 0
        header = ",".join(sport.TRACE)
        rows = [f"{i-1},{i/60:.9f},1,2,3,1,0,0,0,{i},{int(i>=3)},{int(i>=6)},{int(i>=8)}"
                for i in range(1, 9)]
        check = f"Contrôle Vulkan • wayland • {bench.MODEL} • RADV\n"
        profile = {**sport.PROFILE, "IKAROS": "0.45.0", "Protocol": "navigation-paris-v1",
                   "Renderer": bench.MODEL, "Driver": "RADV", "Video driver": "wayland",
                   "Snapshots": "no", "Navigation": "Rue Montorgueil", "Flight": "free",
                   "Frames": "8", "Race seconds": "3"}
        if pad:
            profile.update({"Pad type": "DualSense", "Pad steps": "10", "Pad status": "complete"})
        metadata = "".join(f"{k} = {v}\n" for k, v in profile.items())

        def fake_build(cmd, cwd, **kwargs):
            if cmd[0] == "cmake":
                self.assertEqual(cwd, app)
                return
            self.assertEqual(cmd, [app / "build/sentier_test", "--trace", cwd / "cpu.csv"])
            cmd[-1].write_text("\n".join([header, *rows]))

        def fake_gpu(cmd, cwd, **kwargs):
            self.assertEqual(cmd, [app / "build/ikaros_gpu", "--navigation-paris"] + (["--manette"] if pad else []))
            stem = f"runs/navigation-paris-{time.time_ns() // 1_000_000}"
            (cwd / "runs").mkdir()
            (cwd / (stem + ".txt")).write_text(metadata)
            (cwd / (stem + ".csv")).write_text(
                header + "," + ",".join(sport.TIMING) + "\n" +
                "".join(row + ",16,1,5,4,2,80\n" for row in rows))
            return check * 4 + f"Rapport • {stem}.txt\n"

        with (patch.object(sport.subprocess, "run", side_effect=fake_build),
              patch.object(sport.subprocess, "check_output", side_effect=fake_gpu),
              patch("builtins.print")):
            bench.measure(1, job)
        report = bench.verified_summary(job)
        self.assertIn("Rue Montorgueil", report)
        self.assertIn("Trajectoire de référence du Sentier", report)
        self.assertNotIn("8/8 balises", report)
        if pad:
            self.assertIn("DualSense • 10/10 étapes • complete • validée", report)
        else:
            self.assertNotIn("Manette", report)
        self.assertFalse((self.root / "captures").exists())
        name = sport.key(job)
        path = self.root / "runs" / f"{name}.txt"
        for field in ("IKAROS", "Protocol", "Snapshots", "Navigation", "Flight", "HUD", "Ranked"):
            path.write_text(metadata.replace(f"{field} = ", f"{field} = invalid"))
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, "profil différent"):
                bench.verified_summary(job)
        path.write_text(metadata)
        for log in (check * 3, check * 3 + check.replace("780M", "680M"), check * 5):
            (self.root / "runs" / f"vulkan-{name}.txt").write_text(log)
            with self.assertRaisesRegex(ValueError, "périphérique Vulkan de la carte"):
                bench.verified_summary(job)
        with self.assertRaisesRegex(ValueError, "Vulkan absent"):
            sport.flight_device(check * 4, bench.MODEL, False)

    def paris_mystere_build(self):
        app = self.root / ".work/049/app"
        shutil.copytree(self.app, app, symlinks=True)
        (app / "tests/verrieres.cpp").rename(app / "tests/mystery.cpp")
        return app

    def test_paris_mystere_reports(self):
        runs = self.root / "runs"
        runs.mkdir(exist_ok=True)
        files = [runs / suffix for suffix in ("photo.txt", "trace.csv", "vulkan.txt")]
        for f in files:
            f.write_text(f.name)
        for suffix in sport.mystery_shots(25):
            (runs / ("photo" + suffix)).write_bytes(
                b"\x89PNG\r\n\x1a\n\0\0\0\rIHDR" + struct.pack(">II", 1920, 1200) + suffix.encode())
        expected = {"Renderer": "test", "Driver": "test", "Video driver": "test"}
        job = {"debut_ns": 0}
        for version, count in ((1, 15), (2, 25)):
            if version == 2:
                job["paris_mystere_version"] = version
            meta = expected | {"IKAROS": "0.49.0", "Mode": "GPS", "Camera": "photo", "Warmup": "24",
                               "Protocol": f"paris-mystere-v{version}", "Marks": str(count)}
            def report():
                return sport.mystery_report(self.root, job, "photo", files, meta, expected.copy())

            if version == 2:
                with self.assertRaisesRegex(ValueError, "25 poses"):
                    report()  # previous trace is too short
            files[1].write_text("place,level,frame,ms,score\n" + "".join(
                f"{i},{i%3},{j},20,95\n" for i in range(count) for j in range(125)))
            text = report()
            self.assertIn(f"{count} photos", text)
            self.assertIn(f"{count * 125} images", text)
            self.assertEqual("iena-tour" in text, version == 2)
        meta["Protocol"] = "paris-mystere-v1"
        with self.assertRaisesRegex(ValueError, "profil photo"):
            report()
        meta["Protocol"] = "paris-mystere-v2"
        (runs / "photo-iena-trocadero.png").unlink()
        with self.assertRaisesRegex(ValueError, "absent"):
            report()

    def test_passeport_exclusive_source_identity(self):
        opts = {"sdl_gpu": True, "passeport": True, "guide_passeport": True}
        for extra in ({"manette": True}, {"paris_mystere": True}, {"guide_passeport": 1},
                      {"offscreen": True}, {"sdl_gpu": False}, {"passeport": False}):
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                bridge.request(1, **(opts | extra))
        with patch.object(sys, "argv", ["codex_780m.py", "demander", "--passeport",
                                        "--guide-passeport", "--sdl-gpu", "--passes", "1"]), patch("builtins.print"):
            bridge.main()
        job = bridge.load()
        self.assertIn("50 photos", bridge.describe(job))
        self.assertEqual(sport.key(job), "passeport-" + job["id"])
        self.assertEqual(job["passeport_version"], "0.54.0")
        self.assertFalse(bridge.valid_verrieres(job | {"passeport_version": "0.50.0-rc.1"}))
        self.assertEqual(job, bridge.request(1, **opts))
        for extra in ({"paris_mystere_version": 2}, {"guide_passeport": 1}, {"manette": True}):
            self.assertFalse(bridge.valid_verrieres(job | extra))
        with self.assertRaises(ValueError):
            bridge.request(1, **(opts | {"guide_passeport": False}))

    def test_qualification(self):
        opts = dict(passeport=True, sdl_gpu=True, qualification=True)
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True, qualification=True)
        job = bridge.request(1, **opts)
        self.assertIs(job["qualification"], True)
        self.assertFalse(bridge.valid_verrieres(job | {"qualification": 1}))
        self.assertFalse(bridge.valid_verrieres(job | {"passeport_version": "0.50.0-rc.2"}))
        with self.assertRaises(ValueError):
            bridge.request(1, **(opts | {"qualification": False}))
        trace, motion = self.root / "trace.csv", self.root / "motion.y8"
        rows = "site,pass,frame,ms,render,reflection\n" + "".join(
            f"{s},{p},{i},15,100,90\n" for p in range(3) for s in range(4) for i in range(300))
        trace.write_text(rows)
        motion.touch()
        with self.assertRaises(ValueError):
            sport.check_qualification(trace, motion)
        with motion.open("wb") as stream:
            stream.truncate(4 * 300 * 720 * 225)
        self.assertEqual(len(sport.check_qualification(trace, motion)), 14)
        for bad in (rows.replace(",15,", ",nan,", 1), rows[:-22], rows.replace(",100,", ",110,", 1)):
            trace.write_text(bad)
            with self.assertRaises(ValueError):
                sport.check_qualification(trace, motion)

    def test_passeport_report(self):
        runs = self.root / "runs"
        runs.mkdir(exist_ok=True)
        files = [runs / suffix for suffix in ("photo.txt", "trace.csv", "vulkan.txt")]
        for f in files:
            f.write_text(f.name)
        for suffix in sport.mystery_shots(50):
            (runs / ("passport" + suffix)).write_bytes(
                bytes.fromhex("89504e470d0a1a0a0000000d49484452") + struct.pack(">II", 1920, 1200) + suffix.encode())
        files[1].write_text("place,level,frame,ms,score\n" + "".join(
            f"{i},{i%3},{j},20,95\n" for i in range(50) for j in range(125)))
        expected = {"Renderer": "test", "Driver": "test", "Video driver": "test"}
        job = {"passeport": True, "guide_passeport": True, "debut_ns": 0}
        meta = expected | {"IKAROS": "0.50.0", "Mode": "GPS", "Camera": "photo", "Warmup": "24",
                           "Protocol": "passeport-v1", "Marks": "50", "Menu Vulkan": "test",
                           "Menu fullscreen": "1920x1200", "Passport tabs": "4", "Passport cards": "50",
                           "Passport challenges": "71", "Pad type": "DualSense", "Pad steps": "8/8",
                           "Pad status": "complete"}

        def report(**extra):
            return sport.mystery_report(self.root, job, "passport", files, meta | extra, expected.copy())

        text = report()
        self.assertIn("DualSense 8/8", text)
        self.assertIn("6250 images", text)
        self.assertIn("journal.png", text)
        job["passeport_version"] = "0.50.0-rc.2"
        with self.assertRaises(ValueError):
            report()
        self.assertIn("0.50.0-rc.2", report(IKAROS="0.50.0-rc.2"))
        job["passeport_version"] = "0.50.0"
        self.assertIn("IKAROS 0.50.0", report())
        with self.assertRaises(ValueError):
            report(IKAROS="0.50.0-rc.2")
        job["passeport_version"] = "0.54.0"
        self.assertIn("0.54.0", report(IKAROS="0.54.0"))
        with self.assertRaises(ValueError):
            report(IKAROS="0.50.0")
        del job["passeport_version"]
        for key, value in (("Menu Vulkan", "other"), ("Pad type", "none"), ("Pad status", "timeout"),
                           ("Pad steps", "7/8"), ("Passport challenges", "46"), ("Marks", "25")):
            with self.subTest(key=key), self.assertRaises(ValueError):
                report(**{key: value})
        self.assertIn("5/8 (timeout)", report(**{"Pad status": "timeout", "Pad steps": "5/8"}))
        del job["guide_passeport"]
        with self.assertRaises(ValueError):
            report()
        self.assertIn("simulées", report(**{"Pad status": "simulated", "Pad type": "none", "Pad steps": "0/8"}))

    def test_paris_mystere_exclusive_source_identity(self):
        app = self.paris_mystere_build()
        opts = {"sdl_gpu": True, "paris_mystere": True}
        for extra in ({"manette": 1}, {"paris_mystere": 1}, {"saint_lazare": True},
                      {"navigation_paris": True}, {"sentier_sport": True}, {"film_verrieres": True},
                      {"offscreen": True}, {"medium": True}, {"sdl_gpu": False}, {"record": True}):
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                bridge.request(1, **(opts | extra))
        with self.assertRaises(ValueError):
            bridge.request(3, **opts)
        with patch.object(sys, "argv", ["codex_780m.py", "demander", "--paris-mystere",
                                        "--sdl-gpu", "--passes", "1"]), patch("builtins.print"):
            bridge.main()
        job = bridge.load()
        self.assertIn("Les Secrets de Paris", bridge.describe(job))
        self.assertIn("25 photos", bridge.describe(job))
        self.assertEqual(job["paris_mystere_version"], 2)
        for version in (1, 2.0, True, 3):
            self.assertFalse(bridge.valid_verrieres(job | {"paris_mystere_version": version}))
        self.assertEqual(sport.key(job), "paris-mystere-" + job["id"])
        self.assertTrue(job["paris_mystere"] and job["taa"])
        self.assertEqual(job, bridge.request(1, **opts))
        self.assertFalse(bridge.valid_verrieres(job | {"manette": True}))
        for extra in ({"manette": 1}, {"navigation_paris": True}, {"film_verrieres": True},
                      {"navigation_sources": job["paris_mystere_sources"]}, {"taa": False}):
            self.assertFalse(bridge.valid_verrieres(job | extra))
        for path in (app / "tests/mystery.cpp", app / "src/gpu/main.cpp"):
            original = path.read_text()
            path.write_text("changed")
            with self.assertRaisesRegex(ValueError, "Sources modifiées"):
                bridge.check_sources(job)
            path.write_text(original)
        bridge.check_sources(job)

    def street_launch_build(self):
        app = self.root / ".work/048/app"
        shutil.copytree(self.app, app, symlinks=True)
        (app / "tests/verrieres.cpp").rename(app / "tests/street_launch.cpp")
        return app

    def test_street_launch_exclusive_source_identity(self):
        app = self.street_launch_build()
        opts = {"sdl_gpu": True, "ma_rue": True}
        for extra in ({"manette": 1}, {"ma_rue": 1}, {"saint_lazare": True},
                      {"navigation_paris": True}, {"sentier_sport": True}, {"film_verrieres": True},
                      {"offscreen": True}, {"medium": True}, {"sdl_gpu": False}, {"record": True}):
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                bridge.request(1, **(opts | extra))
        with self.assertRaises(ValueError):
            bridge.request(3, **opts)
        with patch.object(sys, "argv", ["codex_780m.py", "demander", "--ma-rue",
                                        "--sdl-gpu", "--passes", "1"]), patch("builtins.print"):
            bridge.main()
        job = bridge.load()
        self.assertIn("Rue Montorgueil", bridge.describe(job))
        self.assertEqual(sport.key(job), "ma-rue-" + job["id"])
        self.assertTrue(job["ma_rue"] and job["taa"])
        self.assertEqual(job, bridge.request(1, **opts))
        self.assertTrue(bridge.valid_verrieres(job | {"manette": True}))
        for extra in ({"manette": 1}, {"navigation_paris": True}, {"film_verrieres": True},
                      {"navigation_sources": job["ma_rue_sources"]}, {"taa": False}):
            self.assertFalse(bridge.valid_verrieres(job | extra))
        for path in (app / "tests/street_launch.cpp", app / "src/gpu/main.cpp"):
            original = path.read_text()
            path.write_text("changed")
            with self.assertRaisesRegex(ValueError, "Sources modifiées"):
                bridge.check_sources(job)
            path.write_text(original)
        bridge.check_sources(job)

    def test_resume_street_guide(self):
        self.street_launch_build()
        opts = {"sdl_gpu": True, "ma_rue": True, "suite_manette": True}
        with self.assertRaises(ValueError):
            bridge.request(1, **opts)
        job = bridge.request(1, **opts, manette=True)
        self.assertTrue(bridge.valid_verrieres(job))
        self.assertFalse(bridge.valid_verrieres(job | {"manette": False}))
        self.assertFalse(bridge.valid_verrieres(job | {"suite_manette": 1}))
        job["debut_ns"] = 0
        data = self.root / "runs" / (sport.key(job) + ".txt")
        data.parent.mkdir(exist_ok=True)
        good = (f"Menu Vulkan = {bench.MODEL}\nMenu final = {bench.MODEL}\n"
                "Pad type = DualSense\nPad steps = 5\nPad status = complete\n")
        data.write_text(good)
        self.assertIn("5/5", sport.summary(self.root, bench.MODEL, job))
        for bad in (good.replace("steps = 5", "steps = 4"), good.replace(bench.MODEL, "unknown", 1),
                    good.replace("DualSense", "none")):
            data.write_text(bad)
            with self.assertRaises(ValueError):
                sport.summary(self.root, bench.MODEL, job)

    def test_street_comparison(self):
        expected = {**sport.PROFILE, "Renderer": bench.MODEL, "Driver": "RADV", "Video driver": "wayland"}
        meta = {**expected, "IKAROS": "0.48.0", "Protocol": "ma-rue-v2", "Camera": "fpv", "Mode": "GPS",
                "Start": "Rue Montorgueil", "Height": "5", "Home": "verified", "Map": "on-off-off-on",
                "Frames": "1200", "Snapshots": "no"}
        del meta["Ticks per frame"], meta["Marks"]
        csv = self.root / "street.csv"
        trace = "phase,frame,seconds,x,y,z,ms\n" + "".join(
            f'{phase},{i},{(i+1)/60:.9f},4177,{11.73+i/500},{-833-min(i,1199-i)/30},{16 if phase=="mission" else 14}\n'
            for phase in ("mission", "base", "base", "mission") for i in range(1200))
        csv.write_text(trace)
        self.assertIn("Avec mini-carte", sport.mission_report("test", meta, expected, csv, False, True)[5])
        for extra in ({"Start": "Rivoli"}, {"Map": "off"}, {"Home": "no"}, {"Height": "4"}, {"Score": "100"}):
            with self.assertRaises(ValueError):
                sport.mission_report("test", meta | extra, expected, csv, False, True)
        summary = sport.mission_report("test", meta, expected, csv, False, True)
        self.assertIn("2400 images • 62.500", summary[5])
        self.assertIn("62.50 / 71.43 / 71.43 / 62.50", summary[7])
        for bad in (trace.replace("mission,", "base,", 1), trace.replace("4177,", "4178,", 1),
                    "\n".join(trace.splitlines()[:-1200]) + "\n"):
            csv.write_text(bad)
            with self.assertRaises(ValueError):
                sport.mission_report("test", meta, expected, csv, False, True)
        csv.write_text(trace.replace("4177,", "4000,"))
        with self.assertRaises(ValueError):
            sport.mission_report("test", meta, expected, csv, False, True)

    def train_follow_build(self):
        app = self.root / ".work/047/app"
        shutil.copytree(self.app, app, symlinks=True)
        (app / "tests/verrieres.cpp").rename(app / "tests/train_follow.cpp")
        return app

    def test_train_follow_exclusive_source_identity(self):
        app = self.train_follow_build()
        opts = {"sdl_gpu": True, "saint_lazare": True}
        for extra in ({"manette": True}, {"saint_lazare": 1}, {"heure_bleue": True},
                      {"navigation_paris": True}, {"sentier_sport": True}, {"film_verrieres": True},
                      {"offscreen": True}, {"medium": True}, {"sdl_gpu": False}, {"record": True}):
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                bridge.request(1, **(opts | extra))
        with self.assertRaises(ValueError):
            bridge.request(3, **opts)
        with patch.object(sys, "argv", ["codex_780m.py", "demander", "--saint-lazare",
                                        "--sdl-gpu", "--passes", "1"]), patch("builtins.print"):
            bridge.main()
        job = bridge.load()
        self.assertIn("Départ de Saint-Lazare", bridge.describe(job))
        self.assertEqual(sport.key(job), "saint-lazare-" + job["id"])
        self.assertTrue(job["saint_lazare"] and job["taa"])
        self.assertEqual(job, bridge.request(1, **opts))
        for extra in ({"manette": True}, {"navigation_paris": True}, {"film_verrieres": True},
                      {"navigation_sources": job["saint_lazare_sources"]}, {"taa": False}):
            self.assertFalse(bridge.valid_verrieres(job | extra))
        for path in (app / "tests/train_follow.cpp", app / "src/gpu/main.cpp"):
            original = path.read_text()
            path.write_text("changed")
            with self.assertRaisesRegex(ValueError, "Sources modifiées"):
                bridge.check_sources(job)
            path.write_text(original)
        bridge.check_sources(job)

    def test_train_comparison(self):
        meta = {**sport.PROFILE, "IKAROS": "0.47.0", "Protocol": "saint-lazare-v1", "Camera": "follow",
                "Service": "6", "Tracked ms": "23910", "Frames": "1680", "Score": "94", "Snapshots": "no",
                "Renderer": bench.MODEL, "Driver": "RADV", "Video driver": "wayland"}
        del meta["Ticks per frame"], meta["Marks"]
        expected = {**sport.PROFILE, "Renderer": bench.MODEL, "Driver": "RADV", "Video driver": "wayland"}
        csv = self.root / "train.csv"
        csv.write_text("phase,frame,seconds,x,y,z,ms\n" + "".join(
            f"{phase},{i},{(i+1)/60:.9f},{i},2,3,15\n" for phase in ("base", "mission") for i in range(1680)))
        self.assertIn("23.91 s sur 25 s", sport.mission_report("test", meta, expected, csv, True)[3])
        for extra in ({"Service": "5"}, {"Tracked ms": "25001"}, {"Mode": "GPS"}, {"Frames": "1679"}):
            with self.assertRaises(ValueError):
                sport.mission_report("test", meta | extra, expected, csv, True)

    def blue_hour_build(self):
        app = self.root / ".work/046/app"
        shutil.copytree(self.app, app, symlinks=True)
        (app / "tests/verrieres.cpp").rename(app / "tests/blue_hour.cpp")
        return app

    def test_blue_hour_exclusive_source_identity(self):
        app = self.blue_hour_build()
        opts = {"sdl_gpu": True, "heure_bleue": True}
        for extra in ({"manette": True}, {"heure_bleue": 1}, {"verrieres_sport": True},
                      {"navigation_paris": True}, {"sentier_sport": True}, {"film_verrieres": True},
                      {"offscreen": True}, {"medium": True}, {"sdl_gpu": False}, {"record": True}):
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                bridge.request(1, **(opts | extra))
        with self.assertRaises(ValueError):
            bridge.request(3, **opts)
        with patch.object(sys, "argv", ["codex_780m.py", "demander", "--heure-bleue",
                                        "--sdl-gpu", "--passes", "1"]), patch("builtins.print"):
            bridge.main()
        job = bridge.load()
        self.assertIn("L’heure bleue", bridge.describe(job))
        self.assertEqual(sport.key(job), "heure-bleue-" + job["id"])
        self.assertTrue(job["heure_bleue"] and job["taa"])
        self.assertEqual(job, bridge.request(1, **opts))
        for extra in ({"manette": True}, {"navigation_paris": True}, {"film_verrieres": True},
                      {"navigation_sources": job["heure_bleue_sources"]}, {"taa": False}):
            self.assertFalse(bridge.valid_verrieres(job | extra))
        for path in (app / "tests/blue_hour.cpp", app / "src/gpu/main.cpp"):
            original = path.read_text()
            path.write_text("changed")
            with self.assertRaisesRegex(ValueError, "Sources modifiées"):
                bridge.check_sources(job)
            path.write_text(original)
        bridge.check_sources(job)

    def test_blue_hour_paired_mission(self):
        app = self.blue_hour_build()
        (self.root / "local").mkdir()
        (self.root / "local/benchmark-gpu.txt").write_text(bench.MODEL)
        job = bridge.request(1, sdl_gpu=True, heure_bleue=True)
        job["debut_ns"] = 0
        check = f"Contrôle Vulkan • wayland • {bench.MODEL} • RADV\n"
        profile = {**sport.PROFILE, "IKAROS": "0.46.0", "Protocol": "heure-bleue-v1",
                   "Renderer": bench.MODEL, "Driver": "RADV", "Video driver": "wayland",
                   "Mode": "GPS", "Camera": "photo", "Lighting": "blue", "Hold": "3",
                   "Snapshots": "no", "Photo": "clean", "Frames": "300", "Score": "93"}
        del profile["Ticks per frame"], profile["Marks"]
        metadata = "".join(f"{k} = {v}\n" for k, v in profile.items())
        trace = "phase,frame,seconds,x,y,z,ms\n" + "".join(
            f"{phase},{i},{(i+1)/60:.9f},{i},2,3,{ms}\n"
            for phase, ms in (("base", 10), ("mission", 20)) for i in range(300))

        def fake_build(cmd, cwd, **kwargs):
            self.assertEqual(cmd[0], "cmake")
            self.assertEqual(cwd, app)
            if "--target" in cmd:
                self.assertEqual(cmd[cmd.index("--target") + 1:], ["ikaros_gpu"])

        def fake_gpu(cmd, cwd, **kwargs):
            self.assertEqual(cmd, [app / "build/ikaros_gpu", "--heure-bleue-test"])
            self.assertEqual(list((cwd / "local").iterdir()), [cwd / "local/benchmark-gpu.txt"])
            stem = f"runs/heure-bleue-{time.time_ns() // 1_000_000}"
            (cwd / "runs").mkdir()
            (cwd / (stem + ".txt")).write_text(metadata)
            (cwd / (stem + ".csv")).write_text(trace)
            return check * 3 + f"Rapport • {stem}.txt\n"

        with (patch.object(sport.subprocess, "run", side_effect=fake_build),
              patch.object(sport.subprocess, "check_output", side_effect=fake_gpu),
              patch("builtins.print")):
            bench.measure(1, job)
        report = bench.verified_summary(job)
        self.assertIn("93/100", report)
        self.assertIn("Sans mission • 300 images • 100.000 i/s", report)
        self.assertIn("Avec mission • 300 images • 50.000 i/s", report)
        self.assertIn("-50.00 %", report)
        self.assertFalse((self.root / "captures").exists())
        name = sport.key(job)
        runs = self.root / "runs"
        self.assertFalse((runs / f"reference-{name}.csv").exists())
        txt, data = runs / f"{name}.txt", runs / f"{name}.csv"
        for orig, replacement in (("Score = 93", "Score = 101"), ("Photo = clean", "Photo = dirty"),
                                  ("Frames = 300", "Frames = 600"), ("Hold = 3", "Hold = 2"),
                                  ("Snapshots = no", "Snapshots = yes"), ("HUD = on", "HUD = off")):
            txt.write_text(metadata.replace(orig, replacement))
            with self.subTest(field=orig), self.assertRaises(ValueError):
                sport.summary(self.root, bench.MODEL, job)
        txt.write_text(metadata)
        for orig, replacement in (("mission,0,", "base,0,"), ("mission,0,", "mission,1,"),
                                  (",1,2,3,20", ",1,2,4,20"), (",2,3,20", ",2,3,nan"),
                                  ("0.016666667", "0.016"), (",2,3,20", ",2,3,0")):
            data.write_text(trace.replace(orig, replacement, 1))
            with self.subTest(orig=orig, replacement=replacement), self.assertRaises(ValueError):
                sport.summary(self.root, bench.MODEL, job)
        data.write_text(trace)
        (runs / f"vulkan-{name}.txt").write_text(check * 2 + check.replace("780M", "680M"))
        with self.assertRaisesRegex(ValueError, "Vulkan absent"):
            bench.verified_summary(job)

    def test_explicit_circuit(self):
        with (
            patch.object(sys, "argv", ["codex_780m.py", "demander", "--verrieres-sport",
                                       "--sdl-gpu", "--passes", "1", "--attendre"]),
            patch.object(bridge, "online", return_value="confirmé"),
            patch.object(bridge, "wait_for") as wait,
        ):
            bridge.main()
            job = bridge.load()
            wait.assert_called_once_with(job["id"], 600)
        self.assertTrue(job["verrieres_sport"] and job["taa"])
        self.assertNotIn("boulevards", job)
        self.assertNotIn("film_verrieres", job)
        with self.assertRaisesRegex(ValueError, "autre demande"):
            bridge.request(1, **self.opts, film_verrieres=True)
        self.assertEqual(job["verrieres_sources"], bridge.verrieres_source_id())
        self.assertEqual(bridge.request(1, **self.opts), job)
        self.assertIn("Les Trois Verrières", bridge.describe(job))
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True, taa=True)
        reader = Mock()
        with patch("tools.mesurer_verrieres", reader, create=True):
            bench.measure(1, job)
            bench.verified_summary(job)
        reader.run.assert_called_once_with(self.root, bench.MODEL, job)
        reader.verify.assert_called_once_with(self.root, bench.MODEL, job)

    def test_explicit_film_and_duplicate_handling(self):
        with (
            patch.object(sys, "argv", ["codex_780m.py", "demander", "--verrieres-sport",
                                       "--film-verrieres", "--sdl-gpu", "--passes", "1", "--attendre"]),
            patch.object(bridge, "online", return_value="confirmé"),
            patch.object(bridge, "wait_for") as wait,
        ):
            bridge.main()
            job = bridge.load()
            wait.assert_called_once_with(job["id"], 1200)
        self.assertIs(job["film_verrieres"], True)
        self.assertIn("60 i/s", bridge.describe(job))
        self.assertEqual(bridge.request(1, **self.opts, film_verrieres=True), job)
        with self.assertRaisesRegex(ValueError, "autre demande"):
            bridge.request(1, **self.opts)

    def test_film_only_with_valid_sport_request(self):
        film = self.opts | {"film_verrieres": True}
        for override in ({"verrieres_sport": False}, {"sdl_gpu": False}, {"film_verrieres": 1},
                         {"offscreen": True}, {"balanced": True}, {"record": True}):
            with self.subTest(override=override), self.assertRaises(ValueError):
                bridge.request(1, **(film | override))
        with self.assertRaises(ValueError):
            bridge.request(3, **film)
        job = bridge.request(1, **film)
        for value in (1, "true", None):
            with self.subTest(value=value), self.assertRaises(ValueError):
                bridge.save(job["id"] + ".json", job | {"film_verrieres": value})
                bridge.load()
        del job["verrieres_sport"], job["verrieres_sources"]
        bridge.save(job["id"] + ".json", job)
        with self.assertRaises(ValueError):
            bridge.load()

    def test_exclusive_fullscreen_and_signed_fields(self):
        for override in (
            {"sdl_gpu": False}, {"verrieres_sport": 1}, {"medium": True}, {"balanced": True},
            {"offscreen": True}, {"acro": True}, {"profiles": True}, {"startup": True},
            {"boulevards": "chrono"}, {"validation": "vols"}, {"gares": "chrono"},
        ):
            with self.subTest(override=override), self.assertRaises(ValueError):
                bridge.request(1, **(self.opts | override))
        with self.assertRaises(ValueError):
            bridge.request(3, **self.opts)
        job = bridge.request(1, **self.opts)
        for forged in (
            {"taa": False}, {"medium": True}, {"passes": 3}, {"verrieres_sport": 1},
            {"verrieres_sources": {}}, {"verrieres_sources": {"outil": "0" * 64, "prototype": "x"}},
            {"boulevards": "chrono", "boulevards_sources": "0" * 64},
            {"validation": "vols", "validation_sources": "0" * 64},
        ):
            with self.subTest(forged=forged), self.assertRaises(ValueError):
                bridge.save(job["id"] + ".json", job | forged)
                bridge.load()

    def test_prototype_changes_are_rejected_before_and_after_measurement(self):
        for path in (self.root / "tools/mesurer_verrieres.py", self.app / "src/gpu/main.cpp",
                     self.app / "flight.cfg", self.app / "tests/verrieres.cpp"):
            job = bridge.request(1, **self.opts)
            path.write_text(path.read_text() + "changed")
            with self.subTest(path=path), self.assertRaisesRegex(ValueError, "Sources modifiées"):
                with bridge.measurement(job["id"]):
                    self.fail("Modified flight should never start")
            self.assertEqual(bridge.load()["etat"], "erreur")
        job = bridge.request(1, **self.opts)
        with self.assertRaisesRegex(ValueError, "Sources modifiées"):
            with bridge.measurement(job["id"]):
                (self.app / "src/gpu/other.hpp").write_text("changed")
        self.assertEqual(bridge.load()["etat"], "erreur")


if __name__ == "__main__":
    unittest.main()
