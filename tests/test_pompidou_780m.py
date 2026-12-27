"""Synthetic files only. No GPU or Codex session is used by these tests."""

import csv
import hashlib
import tempfile
import time
import unittest
from pathlib import Path
from unittest.mock import patch

from tools import codex_780m as bridge
from tools import mesurer_780m as bench
from tools import mesurer_pompidou as reader
from tools import verifier_halles as course


class PompidouRelay(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.runs = self.root / "runs"
        for target, name, value in [
            (bridge, "BOX", self.runs / "codex-780m"),
            (bench, "ROOT", self.root),
        ]:
            p = patch.object(target, name, value)
            p.start()
            self.addCleanup(p.stop)
        self.args = {"sdl_gpu": True, "medium": True, "pompidou": True}

    def test_only_one_visible_flight(self):
        for opt in (
            {"medium": False},
            {"sdl_gpu": False},
            {"offscreen": True},
            {"freestyle": True},
            {"mondes": True},
            {"acro": True},
            {"record": True},
            {"pompidou": 1},
        ):
            with self.subTest(opt=opt), self.assertRaises(ValueError):
                bridge.request(1, **(self.args | opt))
        with self.assertRaises(ValueError):
            bridge.request(3, **self.args)
        job = bridge.request(1, **self.args)
        self.assertEqual(bridge.request(1, **self.args)["id"], job["id"])
        self.assertIn("Beaubourg", bridge.describe(job))
        self.assertTrue(job["taa"])
        for opt in ({"pompidou": False}, {"pompidou": False, "freestyle": True}):
            with self.assertRaises(ValueError):
                bridge.request(1, **(self.args | opt))
        with (
            patch.object(bridge, "pompidou_source_id", return_value="changed"),
            self.assertRaises(ValueError),
        ):
            bridge.check_sources(job)
        for key, value in (
            ("passes", 3),
            ("offscreen", True),
            ("medium", False),
            ("freestyle", True),
            ("pompidou", False),
        ):
            bridge.save(job["id"] + ".json", job | {key: value})
            with self.assertRaises(ValueError):
                bridge.load(job["id"])

    def test_selected_physical_device(self):
        line = "Contrôle Vulkan • wayland • AMD Radeon 780M Graphics (RADV PHOENIX) • radv\n"
        self.assertEqual(reader.startup_device(line * 3, bench.MODEL)[2], "radv")
        for bad in (
            line,
            line * 2,
            line * 2 + line.replace("780M", "680M"),
            line.replace("wayland", "x11") * 3,
            line.replace("radv", "llvmpipe") * 3,
        ):
            with self.assertRaises(ValueError):
                reader.startup_device(bad, bench.MODEL)

    def test_trace_and_report_must_match(self):
        self.check_trace(False)

    def test_tour_is_visible_and_exports_no_timings(self):
        self.check_trace(True)

    def test_tour_cannot_replace_or_reuse_a_benchmark(self):
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True, medium=True, visite=True)
        job = bridge.request(1, **self.args, visite=True)
        self.assertIn("sans chronométrage", bridge.describe(job))
        with self.assertRaises(ValueError):
            bridge.request(1, **self.args)
        with self.assertRaises(ValueError):
            reader.profile(job | {"offscreen": True})

    def test_coeur_profile_and_identity(self):
        self.check_district("coeur", "cite")

    def test_cite_profile_and_identity(self):
        self.check_district("cite", "coeur")

    def check_district(self, code, other):
        opts = {"sdl_gpu": True, "medium": code != "canal", code: "rendu"}
        for opt in (
            {"sdl_gpu": False},
            {"medium": code == "canal"},
            {code: 1},
            {code: "inconnu"},
            {"offscreen": True},
            {"acro": True},
            {"record": True},
            {"pompidou": True},
            {other: "visite"},
            {"visite": True},
            {"mondes": True},
            {"freestyle": True},
        ):
            with self.subTest(opt=opt), self.assertRaises(ValueError):
                bridge.request(1, **(opts | opt))
        with self.assertRaises(ValueError):
            bridge.request(3, **opts)
        job = bridge.request(1, **opts)
        self.assertIn("hors écran", bridge.describe(job))
        self.assertEqual(bridge.load(job["id"])[code], "rendu")
        self.assertEqual(bridge.request(1, **opts)["id"], job["id"])
        with self.assertRaises(ValueError):
            bridge.request(1, **(opts | {code: "visite"}))
        with self.assertRaises(ValueError):
            bridge.check_sources(job | {code: "visite"})
        with self.assertRaises(ValueError):
            reader.profile(job | {other: "rendu"})
        with self.assertRaises(ValueError):
            bridge.request(1, sdl_gpu=True, medium=True, **{other: "rendu"})
        with self.assertRaises(ValueError):
            bridge.check_sources(job | {code + "_sources": "changed"})
        for key, value in (
            (other, "visite"),
            (other + "_sources", "changed"),
            ("passes", 3),
            (code, "ecran"),
            ("visite", True),
            ("offscreen", True),
            ("medium", code == "canal"),
            ("taa", False),
            ("backend", "opengl"),
            ("acro", True),
        ):
            bridge.save(job["id"] + ".json", job | {key: value})
            with self.assertRaises(ValueError):
                bridge.load(job["id"])

    def test_coeur_fullscreen(self):
        self.check_trace(True, coeur=True)

    def test_coeur_render_to_texture(self):
        self.check_trace(False, coeur=True)

    def test_cite_fullscreen(self):
        self.check_trace(True, cite=True)

    def test_cite_render_to_texture(self):
        self.check_trace(False, cite=True)

    def test_rives_profile_and_identity(self):
        self.check_district("rives", "cite")

    def test_rives_fullscreen(self):
        self.check_trace(True, rives=True)

    def test_rives_render_to_texture(self):
        self.check_trace(False, rives=True)

    def test_monuments_profile_and_identity(self):
        self.check_district("monuments", "rives")

    def test_monuments_fullscreen(self):
        self.check_trace(True, monuments=True)

    def test_monuments_render_to_texture(self):
        self.check_trace(False, monuments=True)

    def test_rivedroite_profile_and_identity(self):
        self.check_district("rivedroite", "marais")

    def test_rivedroite_fullscreen(self):
        self.check_trace(True, rivedroite=True)

    def test_rivedroite_render_to_texture(self):
        self.check_trace(False, rivedroite=True)

    def test_marais_profile_and_identity(self):
        self.check_district("marais", "chatelet")

    def test_marais_fullscreen(self):
        self.check_trace(True, marais=True)

    def test_marais_render_to_texture(self):
        self.check_trace(False, marais=True)

    def test_galeries_profile_and_identity(self):
        opts = {"sdl_gpu": True, "galeries": "chrono"}
        for more in ({"medium": True}, {"sdl_gpu": False}, {"galeries": "rendu"},
                     {"offscreen": True}, {"canal": "chrono"}, {"visite": True}):
            with self.subTest(more=more), self.assertRaises(ValueError):
                bridge.request(1, **(opts | more))
        with self.assertRaises(ValueError):
            bridge.request(3, **opts)
        job = bridge.request(1, **opts)
        self.assertEqual(bridge.load(job["id"])["galeries"], "chrono")
        for extra in ({"medium": True}, {"galeries": "rendu"}, {"canal": "chrono"}, {"taa": False}):
            with self.subTest(extra=extra):
                bridge.save(job["id"] + ".json", job | extra)
                with self.assertRaises(ValueError):
                    bridge.load(job["id"])
                with self.assertRaises(ValueError):
                    reader.profile(job | extra)

    def test_vivienne_fullscreen(self):
        self.check_trace(True, vivienne=True)

    def test_vivienne_timed_fullscreen(self):
        self.check_trace(False, vivienne=True, timed_screen=True)

    def test_vivienne_conflicts(self):
        for other in ({"medium": True}, {"galeries": "chrono"}, {"offscreen": True}, {"visite": True}):
            with self.assertRaises(ValueError):
                bridge.request(1, sdl_gpu=True, vivienne="chrono", **other)
        job = bridge.request(1, sdl_gpu=True, vivienne="chrono")
        self.assertTrue(job["taa"])
        for bad in ({"taa": False}, {"vivienne": "rendu"}, {"galeries": "visite"}):
            with self.assertRaises(ValueError):
                reader.profile(job | bad)

    def test_boulevards_fullscreen(self):
        self.check_trace(True, boulevards=True)

    def test_boulevards_timed_fullscreen(self):
        self.check_trace(False, boulevards=True, timed_screen=True)

    def test_boulevards_conflicts(self):
        for other in ({"medium": True}, {"galeries": "chrono"}, {"offscreen": True}, {"visite": True}):
            with self.assertRaises(ValueError):
                bridge.request(1, sdl_gpu=True, boulevards="chrono", **other)
        job = bridge.request(1, sdl_gpu=True, boulevards="chrono")
        self.assertTrue(job["taa"])
        for bad in ({"taa": False}, {"boulevards": "rendu"}, {"galeries": "visite"}):
            with self.assertRaises(ValueError):
                reader.profile(job | bad)

    def test_galeries_fullscreen(self):
        self.check_trace(True, galeries=True)

    def test_galeries_timed_fullscreen(self):
        self.check_trace(False, galeries=True, timed_screen=True)

    def test_canal_profile_and_identity(self):
        self.check_district("canal", "chatelet")

    def test_canal_fullscreen(self):
        self.check_trace(True, canal=True)

    def test_canal_timed_fullscreen(self):
        self.check_trace(False, canal=True, timed_screen=True)

    def test_canal_render_to_texture(self):
        self.check_trace(False, canal=True)

    def test_chatelet_profile_and_identity(self):
        self.check_district("chatelet", "coeur")

    def test_chatelet_fullscreen(self):
        self.check_trace(True, chatelet=True)

    def test_chatelet_render_to_texture(self):
        self.check_trace(False, chatelet=True)

    def test_balanced_boulevards(self):
        self.check_trace(False, boulevards=True, timed_screen=True, balanced=True)

    def test_balanced_gares(self):
        args = dict(sdl_gpu=True, gares="chrono")
        for options in ({"gares": "visite"}, {"gares": False}, {"medium": True},
                        {"gares": False, "vivienne": "chrono"}):
            with self.subTest(options=options), self.assertRaises(ValueError):
                bridge.request(1, balanced=True, **(args | options))
        job = bridge.request(1, balanced=True, **args)
        self.assertEqual(reader.profile(job).arguments, ["--chrono-gares", "--balanced"])
        self.assertIn("Équilibré", bridge.describe(job))
        self.assertNotIn("Extrême", bridge.describe(job))
        self.assertEqual(bridge.request(1, balanced=True, **args)["id"], job["id"])
        bridge.check_sources(job)
        with self.assertRaises(ValueError):
            bridge.check_sources(job | {"balanced_sources": "invalid"})
        with self.assertRaises(ValueError):
            bridge.request(1, **args)

    def check_trace(self, tour, coeur=False, cite=False, rives=False, monuments=False, chatelet=False, marais=False, rivedroite=False, canal=False, galeries=False, boulevards=False, vivienne=False, timed_screen=False, balanced=False):
        extreme = canal or galeries or boulevards or vivienne
        code = "vivienne" if vivienne else "boulevards" if boulevards else "galeries" if galeries else "canal" if canal else "rivedroite" if rivedroite else "marais" if marais else "chatelet" if chatelet else "monuments" if monuments else "rives" if rives else "cite" if cite else "coeur" if coeur else "pompidou"
        texture = (coeur or cite or rives or monuments or chatelet or marais or rivedroite or extreme) and not tour and not timed_screen
        zone_map = getattr(course, code.upper() + "_ZONES")
        legs = [leg for phases in zone_map.values() for leg in phases]
        if coeur or cite or rives or monuments or chatelet or marais or rivedroite or extreme:
            opts = {code: "visite" if tour else "chrono" if timed_screen else "rendu"}
            job = bridge.request(1, sdl_gpu=True, medium=not extreme, balanced=balanced, **opts)
            expected = (
                [f"--visite-{code}"] if tour else [f"--benchmark-{code}"] + (["--offscreen"] if texture else [])
            )
            if vivienne:
                expected = ["--visite-vivienne" if tour else "--chrono-vivienne"]
            if boulevards:
                expected = ["--visite-boulevards" if tour else "--chrono-boulevards"]
            if galeries:
                expected = ["--visite-passages" if tour else "--chrono-passages"]
            if balanced:
                expected.append("--balanced")
            self.assertEqual(reader.profile(job).seconds, 166 if vivienne else 192 if boulevards else 96 if galeries else 326 if rivedroite else 240 if marais else 120 if chatelet or canal else 690 if monuments else 295 if rives else 255 if cite else 230)
            self.assertEqual(reader.profile(job).arguments, expected)
            if timed_screen:
                self.assertIn("mesure en plein écran", bridge.describe(job))
                with self.assertRaises(ValueError):
                    bridge.check_sources(job | {code: "rendu"})
        else:
            job = bridge.request(1, **self.args, visite=tour)
        job["debut_ns"] = time.time_ns() - 1_000_000_000
        presentation = "equilibre" if balanced else "texture" if texture else "ecran"
        stem = f"{code}-{presentation}-{time.time_ns() // 1_000_000}"
        checks = self.runs / f"vulkan-{code}-{job['id']}.txt"
        checks.write_text(f"Contrôle Vulkan • wayland • {bench.MODEL} • radv\n" * 3)
        info = {
            "IKAROS": reader.sdl.VERSION,
            "API": "vulkan",
            "Protocol": f"{code}-v1",
            "Map": "Paris / Grand tour de Paris"
            if monuments
            else "Paris / Luxembourg, Saint-Michel, Auxerrois et Palais-Royal"
            if rives
            else "Paris / Cité, Bourse et République"
            if cite
            else "Paris / Cœur de Paris"
            if coeur
            else "Paris / Rive droite"
            if rivedroite
            else "Paris / Le Marais"
            if marais
            else "Paris / Vivienne et Colbert"
            if vivienne
            else "Paris / Panoramas, Jouffroy et Verdeau"
            if boulevards
            else "Paris / Grand-Cerf et Bourg-l’Abbé"
            if galeries
            else "Paris / Canal Saint-Martin"
            if canal
            else "Paris / Les Halles et Châtelet"
            if chatelet
            else "Paris / Centre Pompidou",
            "Renderer": bench.MODEL,
            "Driver": "radv",
            "Video driver": "wayland",
            "Site": 50 if vivienne else 47 if boulevards else 45 if galeries else 44 if canal else 11 if rivedroite else 24 if marais else 30 if (rives or monuments) else 23 if cite else 21 if coeur or chatelet else 22,
            "Mode": "Acro",
            "Camera": "fpv",
            "Mount": 8,
            "FOV": 78,
            "Resolution": "1920 x 1200",
            "Present": "offscreen" if texture else "immediate",
            "Fullscreen": "no" if texture else "yes",
            "Profile": "medium",
            "Frame cap": 60,
            "MSAA": 4,
            "Temporal AA": "on",
            "Weather": "clear",
            "Lighting": "day",
            "Dynamic city": "on",
            "Warmup": 72,
            "Ticks per frame": 8,
            "Frames": len(legs),
            "Mean FPS": 60,
        }
        if balanced:
            info.update({"Frame cap": 0, "Profile": "balanced", "Protocol": f"{code}-balanced-v1",
                         "Timing": "host intervals including simulation and final GPU wait",
                         "Internal": "adaptive", "Reflection": "adaptive", "Shadow": 1536,
                         "Render scale min": 90, "Reflection scale min": 90, "Mean FPS": 80})
            self.assertIn("Équilibré", bridge.describe(job))
        elif extreme:
            info.update({"Frame cap": 0, "Profile": "extreme110", "Internal": "2112 x 1320",
                         "Reflection": "2112 x 1320", "Shadow": 3072})
            self.assertIn("110 %", bridge.describe(job))
        if tour:
            stem = stem.replace("ecran", "visite")
            del info["Mean FPS"]
            info.update(Protocol=f"{code}-visite-v1", Timing="none")
            info["Focused frames"] = 0
        report = self.runs / (stem + ".txt")
        report.write_text("".join(f"{key} = {value}\n" for key, value in info.items()))
        reference = self.runs / f"reference-{code}-{job['id']}.csv"
        data = report.with_suffix(".csv")
        with reference.open("w") as a, data.open("w") as b:
            a.write(course.SAMPLE + "\n")
            b.write(course.SAMPLE + "," + course.COSTS + "\n")
            for i, leg in enumerate(legs):
                row = [i, "Paris", leg, (i + 1) / 60, *[0] * 15]
                csv.writer(a).writerow(row)
                csv.writer(b).writerow(
                    [
                        *row,
                        12.5 if balanced else 1000 / 60,
                        0.1,
                        1,
                        7,
                        0 if texture else 0.2,
                        8 if balanced else 9,
                        1 if balanced else 2,
                        (90 if i else 100) if balanced else 110 if extreme else 100,
                        (90 if i else 100) if balanced else 110 if extreme else 100,
                        3,
                        1,
                    ]
                )
        if tour:
            data.write_bytes(reference.read_bytes())
        with patch.object(course, code.upper() + "_COUNT", len(legs)):
            text = reader.summary(self.root, bench.MODEL, job, stem)
            if balanced:
                self.assertIn("Équilibré", text)
                self.assertIn("p99 12.500 ms", text)
                self.assertIn("0 images sous 48 i/s", text)
                saved = data.read_bytes()
                data.write_bytes(saved.replace(b",100,100,", b",90,90,", 1))
                with self.assertRaisesRegex(ValueError, "Trame invalide"):
                    reader.summary(self.root, bench.MODEL, job, stem)
                data.write_bytes(saved)
                meta = report.read_text()
                for bad in (meta.replace("Frame cap = 0", "Frame cap = 60"),
                            meta.replace("Render scale min = 90", "Render scale min = 100"),
                            meta.replace("Profile = balanced", "Profile = extreme110")):
                    report.write_text(bad)
                    with self.assertRaises(ValueError):
                        reader.summary(self.root, bench.MODEL, job, stem)
                report.write_text(meta)
            elif extreme and not tour:
                self.assertIn("Extrême 110 %", text)
                saved = data.read_bytes()
                data.write_bytes(saved.replace(b",110,110,", b",110,100,", 1))
                with self.assertRaisesRegex(ValueError, "Trame invalide"):
                    reader.summary(self.root, bench.MODEL, job, stem)
                data.write_bytes(saved)
                meta = report.read_text()
                report.write_text(meta.replace("2112 x 1320", "1920 x 1200", 1))
                with self.assertRaisesRegex(ValueError, "Profil incompatible"):
                    reader.summary(self.root, bench.MODEL, job, stem)
                report.write_text(meta)
            if monuments and tour:
                current = report.read_text()
                report.write_text(current.replace(reader.sdl.VERSION, "0.22.0-dev"))
                archived = reader.summary(self.root, bench.MODEL, job, stem)
                self.assertNotEqual(archived, text)
                with self.assertRaisesRegex(ValueError, "Profil"):
                    reader.summary(
                        self.root, bench.MODEL, job, stem,
                        reader.startup_device(checks.read_text(), bench.MODEL),
                    )
                report.write_text(current)
            self.assertEqual("sans chronométrage" in text, tour)
            self.assertEqual("FPS en moyenne" in text, not tour)
            with self.assertRaises(ValueError):
                course.verify(
                    report,
                    reference,
                    pompidou=not (coeur or cite or rives or monuments or chatelet or marais or rivedroite or extreme),
                    coeur=coeur,
                    chatelet=chatelet,
                    canal=canal,
                    galeries=galeries,
                    boulevards=boulevards,
                    vivienne=vivienne,
                    marais=marais,
                    rivedroite=rivedroite,
                    cite=cite,
                    rives=rives,
                    monuments=monuments,
                    visite=not tour,
                )
            path = self.runs / f"bilan-{code}-780m-{job['id']}.txt"
            path.write_text(text)
            job.update(
                bilan=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest()
            )
            self.assertEqual(bench.verified_summary(job), text.rstrip())
            with self.assertRaises(ValueError):
                reader.summary(self.root, bench.MODEL, job, "pompidou-ecran-1")
            with self.assertRaises(ValueError):
                reader.summary(
                    self.root,
                    bench.MODEL,
                    job,
                    stem.replace(
                        "visite" if tour else presentation,
                        "ecran" if texture else "texture",
                    ),
                )
            reference.write_text(reference.read_text().replace(f",{legs[0]},", ",errone,", 1))
            with self.assertRaises(ValueError):
                bench.verified_summary(job)
