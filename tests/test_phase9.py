"""Contrôles des mesures, indépendants du périphérique graphique."""

import unittest

from tools.analyse_phase9 import arc_passes, mirror, movement


class Phase9(unittest.TestCase):
    @staticmethod
    def series():
        return [
            {
                "filter": mode,
                "frame": i,
                "seconds": 10 + i / 60,
                "zone": "view",
                "samples": 41 if i == 1 else 1,
                "mean_travel_px": 3,
                "mean_abs_second_delta": 2 if i == 1 else 0,
                "second_delta_over_16": 0,
                "mean_gradient": 4,
            }
            for mode in ("reference", "adaptive")
            for i in range(1, 41)
        ]

    def test_motion(self):
        results = list(movement(self.series(), "perth"))
        self.assertEqual(len(results), 2)
        self.assertEqual(results[0]["samples"], 80)
        self.assertAlmostEqual(results[0]["residual"], 1.025)
        with self.assertRaises(ValueError):
            list(movement(self.series(), "rivoli"))
        for key, value in (
            ("seconds", 50),
            ("mean_travel_px", 0),
            ("second_delta_over_16", 4),
            ("samples", 0),
        ):
            rows = self.series()
            rows[-1][key] = value
            with self.assertRaises(ValueError):
                list(movement(rows, "paris"))

    def test_arc_passes(self):
        rows = [
            {"site": site, "frame": i, "ms": 16.67, "work_ms": 11.5, "quality": 1}
            for site in ("arc-champs", "arc-grande-armee")
            for i in range(240)
        ]
        passes = list(arc_passes(rows))
        self.assertEqual(len(passes), 2)
        for sweep in passes:
            self.assertEqual(sweep["frames"], 240)
            self.assertEqual(sweep["frames_over_20_83ms"], 0)
            self.assertEqual(sweep["median_work_ms"], 11.5)
        for partial in (rows[:240], rows[:-1], [*rows, dict(rows[-1], frame=240)]):
            with self.assertRaises(ValueError):
                list(arc_passes(partial))
        for key, value in (
            ("ms", float("nan")),
            ("work_ms", 17),
            ("quality", 3),
            ("frame", 6),
        ):
            with self.subTest(key=key), self.assertRaises(ValueError):
                list(arc_passes([dict(rows[0], **{key: value}), *rows[1:]]))

    def test_mirror(self):
        rows = [
            {
                "pass": str(i),
                "frame": str(j),
                "mirror_samples": str(count),
                "scene_pct": "100",
                "mirror_pct": "100",
                "ms": 17,
                "record_ms": 2,
                "wait_ms": 10,
                "work_ms": 12,
                "acquire_ms": 1,
            }
            for i, count in enumerate([4, 1, 1, 4])
            for j in range(48)
        ]
        self.assertEqual(len(list(mirror(rows))), 4)
        for r in rows:
            r["mode"] = "visible" if r["pass"] in ("1", "2") else "radial"
            r["mirror_samples"] = "4"
            r["mirror_rows"] = 211 if r["mode"] == "visible" else 1150
        self.assertEqual(list(mirror(rows))[1]["median_rows"], 211)
        rows[18]["mirror_pct"] = "90"
        with self.assertRaises(ValueError):
            list(mirror(rows))
