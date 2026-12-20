"""Campagnes entièrement synthétiques, sans relais externe, compilation ni GPU."""

import contextlib
import csv
import io
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools import campagne_780m as suite
from tools import codex_780m as relay
from tools import mesurer_780m as bench

if __package__:
    from . import test_codex_780m as fixtures
else:
    import test_codex_780m as fixtures


class CampaignTests(unittest.TestCase):
    def setUp(self):
        stack = contextlib.ExitStack()
        self.addCleanup(stack.close)
        self.root = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        self.runs = self.root / "runs"
        stack.enter_context(contextlib.redirect_stdout(io.StringIO()))
        stack.enter_context(patch.object(relay, "BOX", self.runs / "codex-780m"))
        stack.enter_context(patch.object(bench, "ROOT", self.root))
        stack.enter_context(patch.object(relay, "sdl_source_id", return_value="b" * 64))
        self.source = stack.enter_context(
            patch.object(relay, "source_id", return_value="a" * 64)
        )
        self.online = stack.enter_context(
            patch.object(relay, "online", return_value="confirmé")
        )
        self.wait = stack.enter_context(
            patch.object(relay, "wait_for", side_effect=self.finish)
        )
        self.builder = fixtures.RelayTests()
        self.builder.root = self.root
        self.ids = []
        self.adaptive = False
        self.versions = {}

    def finish(self, key, seconds):
        self.ids.append(key)
        with relay.measurement(key) as job:
            results = []
            mondes = job.get("mondes", False)
            routes = list(bench.sdl.WORLDS if mondes else bench.ROUTES)
            for route in routes * job["passes"]:
                cmd = [
                    self.root / "build" / "ikaros_gpu",
                    "--benchmark-" + route,
                    "--medium",
                ]
                output = self.builder.sdl_fixtures(cmd)
                report = self.root / output.rsplit(" • ", 1)[-1].strip()
                if route in self.versions:
                    report.write_text(
                        report.read_text().replace(
                            bench.sdl.VERSION, self.versions[route]
                        )
                    )
                if self.adaptive:
                    self.add_adaptive_data(report)
                with bench.sdl.camera_path(report).open("w") as out:
                    columns = ",reflection_pct" if self.adaptive else ""
                    out.write(f"camera,frame,ms,work_ms,scale_pct,quality{columns}\n")
                    for i, camera in enumerate(bench.sdl.CAMERAS):
                        for frame in range(300):
                            ms = 30 if frame < 3 else 20
                            extra = ",90" if self.adaptive else ""
                            out.write(f"{camera},{frame},{ms},{10 + i},100,1{extra}\n")
                results.append(
                    bench.analyse(report, sdl_gpu=True, medium=True, mondes=mondes)
                )
            with patch.object(bench, "run_sdl", return_value=results):
                bench.measure(job["passes"], job)

    def add_adaptive_data(self, report):
        report.write_text(
            report.read_text().replace(
                "Optimizations = reference", "Optimizations = adaptive"
            )
            + "Resolution resets = 0\nRender scale min = 100\nReflection scale min = 100\n"
        )
        trace = report.with_suffix(".csv")
        lines = trace.read_text().splitlines()
        col = lines[0].split(",").index("cars_near")

        def insert(row, extra):
            values = row.split(",")
            return ",".join([*values[:col], extra, *values[col:]]) + "\n"

        trace.write_text(
            insert(
                lines[0],
                "record_ms,wait_ms,acquire_ms,scale_pct,reflection_pct,blocks_direct,blocks_staged,shadow_staged,shadow_reused",
            )
            + "".join(insert(line, "2,10,0.1,100,100,0,0,0,0") for line in lines[1:])
        )
        prefix = self.root / "captures" / report.stem
        for suffix in ("-scene90", "-scene100", "-reflet90"):
            prefix.with_name(prefix.name + suffix + ".png").write_bytes(
                prefix.with_suffix(".png").read_bytes()
            )

    def test_adaptive_campaign_and_flight_digest(self):
        self.adaptive = True
        base = suite.main(["--passes", "1"])
        self.assertIn("100 % / 90 %", base.with_suffix(".html").read_text())
        trace = next(self.runs.glob("sdlgpu-rivoli-*.csv"))
        # Preserve timing, totals and medians while changing just one row.
        trace.write_text(trace.read_text().replace(",2,10,0.1,", ",3,9,0.1,", 1))
        with self.assertRaises(ValueError):
            suite.main(["--bilan", *self.ids])

    def test_archive_version_and_mixed_batches(self):
        self.versions = {route: "0.18.0-dev" for route in suite.ROUTES}
        self.adaptive = True
        suite.main(["--passes", "1"])
        base = suite.main(["--bilan", *self.ids])
        for ext in (".html", ".txt"):
            content = base.with_suffix(ext).read_text()
            self.assertIn("0.18.0-dev", content)
            self.assertNotIn(bench.sdl.VERSION, content)
        self.versions.clear()
        suite.main(["--passes", "1"])
        with self.assertRaisesRegex(ValueError, "versions"):
            suite.main(["--bilan", self.ids[0], self.ids[-1]])

    def test_mixed_versions_within_batch(self):
        self.versions["rivoli"] = "0.18.0-dev"
        with self.assertRaisesRegex(ValueError, "Versions IKAROS"):
            suite.main(["--passes", "1"])
        self.assertEqual(self.wait.call_count, 1)

    def test_round_trip_and_archive(self):
        base = suite.main([])
        self.assertEqual(len(self.ids), 2)
        with base.with_name("vols-" + base.name + ".csv").open() as src:
            flights = list(csv.DictReader(src))
        page = base.with_suffix(".html").read_text()
        self.assertEqual(page.count("<article>"), 16)
        self.assertEqual(page.count("<svg "), 4)
        self.assertIn("144 / 14400 images", page)
        self.assertIn("0 / 18000 images", page)
        self.assertEqual(len(flights), 12)
        self.assertEqual({row["route"] for row in flights}, set(suite.ROUTES))
        self.assertTrue(all(int(row["frames"]) == 1500 for row in flights))
        self.assertIn("Sous 48 FPS   9/900", base.with_suffix(".txt").read_text())
        self.assertNotIn("mondes", relay.load(self.ids[0]))
        self.assertTrue(relay.load(self.ids[1])["mondes"])
        with base.with_suffix(".csv").open() as src:
            rows = list(csv.DictReader(src))
        self.assertEqual(
            [(r["route"], r["camera"]) for r in rows],
            [(r, c) for r in suite.ROUTES for c in suite.sdl.CAMERAS],
        )
        self.assertEqual(float(rows[0]["low_1pct_fps"]), 33.333)
        self.assertEqual(float(rows[0]["p99_ms"]), 20)
        self.assertEqual(float(rows[-1]["work_median_ms"]), 13)
        self.assertEqual(rows[1]["below_48"], "3")
        self.assertEqual(rows[1]["below_48_total"], "9")
        self.assertIn("Échelle min. 100 %", base.with_suffix(".txt").read_text())
        self.source.return_value = "c" * 64
        self.online.return_value = "arrêté"
        with patch.object(relay, "request", side_effect=AssertionError):
            reread = suite.main(["--bilan", *self.ids])
        self.assertEqual(
            base.with_suffix(".csv").read_bytes(),
            reread.with_suffix(".csv").read_bytes(),
        )
        self.assertEqual(self.wait.call_count, 2)

    def test_timeline_preserves_single_peaks(self):
        traces = [
            [
                {"ms": 16, "work_ms": 11},
                {"ms": 41, "work_ms": 39},
                {"ms": 16, "work_ms": 10},
            ],
            [
                {"ms": 16, "work_ms": 11},
                {"ms": 40, "work_ms": 12},
                {"ms": 16, "work_ms": 13},
            ],
        ]
        line = suite.report.timeline(traces)
        self.assertEqual(len(line), 600)
        self.assertEqual(line[:3], [39, 13, 0])

    def test_aggregation(self):
        frame = {"ms": "20", "work_ms": "10", "scale_pct": "90", "reflection_pct": "90"}
        self.assertEqual(suite.metrics([frame])["min_reflection_pct"], 90)
        samples = {
            (route, camera): [
                (
                    str(fps),
                    {
                        "fps": fps,
                        "below_48": n,
                        "worst_ms": 1000 / fps,
                        "min_scale_pct": scale,
                        "min_reflection_pct": scale,
                    },
                )
                for fps, n, scale in [(60, 0, 100), (41, 90, 90), (59, 2, 100)]
            ]
            for route in suite.ROUTES
            for camera in suite.sdl.CAMERAS
        }
        row = next(suite.aggregate(samples))
        self.assertEqual(
            (row["fps"], row["below_48"], row["below_48_total"]), (59, 2, 92)
        )
        self.assertEqual(
            (row["min_scale_pct"], row["absolute_min_scale_pct"]), (100, 90)
        )
        self.assertEqual(row["absolute_min_reflection_pct"], 90)
        self.assertEqual(row["absolute_worst_ms"], 24.39)

    def test_resume_only_once_and_refuse_changed_data(self):
        first = relay.request(1, sdl_gpu=True, medium=True)
        suite.main(["--reprendre", first["id"]])
        with self.assertRaisesRegex(ValueError, "autre demande"):
            suite.main(["--reprendre", first["id"]])
        second = relay.load()
        relay.update(second, "terminee", sources="d" * 64)
        with self.assertRaisesRegex(ValueError, "Sources"):
            suite.main(["--bilan", *self.ids])
        relay.update(second, "terminee", sources=first["sources"])
        trace = next(self.runs.glob("cameras-sdlgpu-rivoli-*.csv"))
        original = trace.read_text()
        for value in (
            original.replace(",100,", ",90,"),
            original.replace("fpv,0,", "fpv,2,"),
        ):
            trace.write_text(value)
            with self.assertRaises(ValueError):
                suite.main(["--bilan", *self.ids])
        trace.write_text(original)
        report = next(self.runs.glob("sdlgpu-rivoli-*.txt"))
        report.write_text(report.read_text().replace(bench.MODEL, "llvmpipe"))
        with self.assertRaisesRegex(ValueError, "logiciel"):
            suite.main(["--bilan", *self.ids])

    def test_unavailable_or_refused(self):
        self.online.return_value = "arrêté"
        with self.assertRaisesRegex(ValueError, "non confirmé"):
            suite.main([])
        self.assertIsNone(relay.load())
        self.online.return_value = "confirmé"
        self.wait.side_effect = lambda key, seconds: relay.cancel(key, refused=True)
        with self.assertRaisesRegex(ValueError, "refusee"):
            suite.main([])
        first = relay.load()
        self.assertEqual(first["passes"], 3)
        with self.assertRaises(ValueError):
            suite.main(["--reprendre", first["id"]])
        with self.assertRaisesRegex(ValueError, "refusée"):
            suite.main([])
        self.assertEqual(relay.load()["id"], first["id"])
        self.assertEqual(self.wait.call_count, 1)

    def test_timeout_keeps_the_same_pending_job(self):
        self.wait.side_effect = TimeoutError
        with self.assertRaises(TimeoutError):
            suite.main(["--passes", "1"])
        first = relay.load()
        with self.assertRaises(TimeoutError):
            suite.main(["--reprendre", first["id"]])
        self.assertEqual(first, relay.load())
        self.assertEqual(first["etat"], "attente")

    def test_stop_if_sources_change_before_worlds(self):
        first = relay.request(1, sdl_gpu=True, medium=True)
        self.finish(first["id"], 600)
        self.source.return_value = "c" * 64
        with self.assertRaisesRegex(ValueError, "Sources modifiées"):
            suite.main(["--reprendre", first["id"]])
        self.assertEqual(relay.load()["id"], first["id"])
