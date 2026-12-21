"""Synthetic protocol checks. No devices, game startup, or relay messages."""

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools import codex_780m as bridge
from tools import mesurer_acro as acro
from tools import rapport_acro


class AcroTests(unittest.TestCase):
    def test_isolated_request(self):
        with (
            tempfile.TemporaryDirectory() as folder,
            patch.object(bridge, "BOX", Path(folder)),
        ):
            for passes, options in [
                (1, {}),
                (3, {"sdl_gpu": True}),
                (1, {"sdl_gpu": True, "medium": True, "mondes": True}),
            ]:
                with self.assertRaises(ValueError):
                    bridge.request(passes, acro=True, **options)
            job = bridge.request(1, sdl_gpu=True, acro=True)
            self.assertTrue(job["taa"])
            self.assertEqual(job, bridge.request(1, sdl_gpu=True, acro=True))
            with self.assertRaises(ValueError):
                bridge.request(1, sdl_gpu=True, taa=True)
            with self.assertRaises(ValueError):
                bridge.request(1, sdl_gpu=True, acro=True, medium=True)
            with (
                patch.object(bridge, "acro_source_id", return_value="changed"),
                self.assertRaises(ValueError),
            ):
                bridge.check_sources(job)
            bridge.cancel(job["id"])
            self.assertNotEqual(
                job["id"], bridge.request(1, sdl_gpu=True, acro=True, medium=True)["id"]
            )

    def setUp(self):
        self.ref = {}
        self.rows = []
        for i, p, m, t in acro.sequence(acro.ORDER):
            values = [float(p)] * 12 + [0.0, 0.1, 0.2]
            self.ref["alpine", p, m, t] = values
            self.rows.append(
                [
                    i,
                    p,
                    m,
                    t,
                    *map(str, values),
                    "16.69",
                    ".028",
                    "2",
                    "100",
                    "100",
                    "2",
                    "9",
                    "0.1",
                    "0",
                    "0",
                    "0",
                    "0",
                ]
            )

    def check_run(self, medium=True):
        return acro.compare(self.rows, "alpine", self.ref, medium)

    def test_paired_runs(self):
        self.assertEqual(len(self.rows), 4320)
        self.assertEqual(len(self.check_run()), 2)
        for r in self.rows:
            r[25] = "0"
        self.assertEqual(len(self.check_run(False)), 2)
        self.rows[0][22:24] = ["100", "90"]
        with self.assertRaises(ValueError):
            self.check_run(False)
        for r in self.rows:
            r[25] = "9"
        self.check_run()
        with self.assertRaises(ValueError):
            self.check_run(False)

    def test_offscreen_is_separate(self):
        with (
            tempfile.TemporaryDirectory() as folder,
            patch.object(bridge, "BOX", Path(folder)),
        ):
            with self.assertRaises(ValueError):
                bridge.request(1, sdl_gpu=True, offscreen=True)
            job = bridge.request(1, sdl_gpu=True, acro=True, offscreen=True)
            self.assertTrue(job["offscreen"])
            with self.assertRaises(ValueError):
                bridge.request(1, sdl_gpu=True, acro=True)
        with self.assertRaises(ValueError):
            acro.compare(self.rows, "alpine", self.ref, True, offscreen=True)
        for r in self.rows:
            r[26] = "0"
        self.assertEqual(
            len(acro.compare(self.rows, "alpine", self.ref, False, offscreen=True)), 2
        )
        with self.assertRaises(ValueError):
            acro.compare(self.rows, "alpine", self.ref, False)

    def test_flip_control(self):
        ref = {("paris", *key[1:]): v for key, v in self.ref.items()}
        for run, phase, move, tick in acro.controls():
            self.rows.append(
                [
                    run,
                    phase,
                    move,
                    tick,
                    *map(str, ref["paris", phase, move, tick]),
                    "16.70",
                    ".03",
                    "1",
                    "100",
                    "100",
                    "2",
                    "9",
                    ".1",
                    "0",
                    "0",
                    "0",
                    "0",
                ]
            )
        for r in self.rows:
            if r[2] == "flip" and r[0] not in ("5", "8") and r[3] == "352":
                r[-1] = "1"
                r[22:24] = ["70", "70"]
        self.assertEqual(len(acro.compare(self.rows, "paris", ref, True)), 4)
        self.rows[-1][22:24] = ["70", "70"]
        with self.assertRaises(ValueError):
            acro.compare(self.rows, "paris", ref, True)
        self.rows[-1][22:24] = ["100", "100"]
        for index, value in [(30, "1"), (27, "0.4"), (25, "20"), (24, "nan")]:
            prev = self.rows[-1][index]
            self.rows[-1][index] = value
            with self.assertRaises(ValueError):
                acro.compare(self.rows, "paris", ref, True)
            self.rows[-1][index] = prev
        with self.assertRaises(ValueError):
            acro.compare(self.rows[:-1], "paris", ref, True)

    def test_missing_and_reordered(self):
        self.rows[0], self.rows[1] = self.rows[1], self.rows[0]
        with self.assertRaises(ValueError):
            self.check_run()
        self.rows.pop()
        with self.assertRaises(ValueError):
            self.check_run()

    def test_do_not_mix_benchmarks(self):
        baseline = {
            "etat": "terminee",
            "acro": True,
            "acro_version": 2,
            "offscreen": True,
            "sources": "game",
            "sdl_sources": "renderer",
            "acro_sources": "course",
        }
        for field, value in (
            ("offscreen", False),
            ("acro_course", 3),
            ("acro_version", 1),
            ("sources", "other"),
            ("sdl_sources", "other"),
            ("acro_sources", "other"),
        ):
            with (
                self.subTest(field=field),
                tempfile.TemporaryDirectory() as folder,
                patch.object(
                    bridge, "load", side_effect=[baseline, {**baseline, field: value}]
                ),
                patch.object(rapport_acro.bench, "verified_summary", return_value=""),
                self.assertRaisesRegex(ValueError, "Versions"),
            ):
                rapport_acro.export(["a", "b"], Path(folder))

    def test_legacy_recordings(self):
        self.assertEqual(acro.order({}), acro.LEGACY)
        self.assertEqual(acro.order({"acro_version": 2}), acro.PHASE4)
        self.assertEqual(len(list(acro.sequence(acro.PHASE4))), 3120)
        self.assertEqual(acro.order({"acro_version": 2, "acro_course": 3}), acro.ORDER)
        for version in (0, True, 2, 4):
            with self.assertRaises(ValueError):
                acro.order({"acro_version": 2, "acro_course": version})
        with self.assertRaises(ValueError):
            acro.order({"acro_version": True})
        ref = {}
        rows = []
        for key in acro.sequence(acro.LEGACY):
            ref["alpine", *key[1:]] = [0.0] * 12
            rows.append([*key, *(["0"] * 12), "16.70", ".03", "1", "100", "100"])
        self.assertEqual(len(acro.compare(rows, "alpine", ref, True, acro.LEGACY)), 2)

    def test_idle_wait_included_but_identified(self):
        samples = [
            {
                "ms": str(ms),
                "physics_ms": ".02",
                "scale_pct": "100",
                "reflection_pct": "100",
                "move": "roll",
                "tick": str(tick),
            }
            for tick, ms in ((8, 10), (952, 22), (960, 28))
        ]
        result = rapport_acro.stats(samples)
        self.assertEqual(result["fps"], 50.0)
        self.assertEqual(result["below_48"], 2)
        self.assertEqual(result["nonfinal_below_48"], 1)
        self.assertEqual(result["nonfinal_max_ms"], 22.0)

    def test_wrong_phase_or_telemetry(self):
        for field, bad in [
            (1, "5"),
            (3, "9"),
            (5, "12"),
            (10, "nan"),
            (16, "nan"),
            (16, "9"),
            (17, "0"),
            (18, "0"),
            (19, "nan"),
            (19, "9"),
            (20, "0"),
            (20, "17"),
            (21, "5"),
            (22, "90"),
            (23, "80"),
        ]:
            with self.subTest(field=field, bad=bad):
                old = self.rows[0][field]
                self.rows[0][field] = bad
                with self.assertRaises(ValueError):
                    self.check_run()
                self.rows[0][field] = old

    def test_stale_data(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "flight.csv"
            path.write_text("test")
            with self.assertRaises(ValueError):
                acro.fresh(path, path.stat().st_mtime_ns + 1)
            alias = path.with_name("copy.csv")
            alias.symlink_to(path)
            with self.assertRaises(ValueError):
                acro.fresh(alias, 0)


if __name__ == "__main__":
    unittest.main()
