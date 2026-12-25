"""CPU exercises for the optional survey environment, separate from runtime tests."""

import struct
import tempfile
import unittest
from pathlib import Path

import numpy as np
import shapely as sh
from paris_halles import Overlay, nearby

from . import daylight, quality, simple


class Geometry(unittest.TestCase):
    def test_building_inventory_does_not_open_relief(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            (root / "metro.iks").write_bytes(
                struct.pack("<4s6I", b"IKS3", 0, 0, 0, 0, 0, 0)
            )
            self.assertEqual(list(nearby(root, include_relief=False)), [])
            with self.assertRaises(FileNotFoundError):
                list(nearby(root))

    def test_irregular_return_groups(self):
        g = sh.box(0, 0, 20, 12)
        x, z = np.meshgrid(np.arange(0.5, 20), np.arange(0.5, 12))
        p = np.column_stack([x.ravel(), z.ravel()])
        for name, h in [
            ("terrace", x * 0 + 27),
            ("plane", 23 + x * 0.32),
            ("ridge", 28 - np.abs(z - 6) * 0.73),
            ("valley", 24 + np.abs(z - 6) * 0.62),
        ]:
            with self.subTest(name=name):
                kind, model = simple.propose(g, p, h.ravel())
                self.assertEqual(kind, name)
                pred = simple.surface(model, p)
                self.assertLess(float(np.mean(abs(h.ravel() - pred))), 0.21)
        self.assertIsNone(simple.propose(g, p[:4], np.ones(4)))
        self.assertIsNone(
            simple.propose(g, p, np.where(np.arange(len(p)) % 2, 20.0, 32.0))
        )

    def test_courtyard_is_never_capped(self):
        g = sh.box(0, 0, 24, 16).difference(sh.box(7, 4, 13, 12))
        for fold in (0, -0.8, 0.33):
            with self.subTest(fold=fold):
                (tops, roof, _walls, _), counts = simple.build(
                    g, [12, 8, 31, 0, 0, 0, 1, 0, fold]
                )
                self.assertEqual(len(tops), 8)
                self.assertEqual(sum(counts), len(roof))
                hit = quality.elevation(
                    roof, np.array([[3.0, 8.0], [9.0, 8.0], [20.0, 4.0]])
                )
                self.assertTrue(np.isneginf(hit[1]))
                np.testing.assert_allclose(hit[[0, 2]], [31, 31 + 4 * fold])
                a, b, c = roof.transpose(1, 0, 2)
                self.assertAlmostEqual(
                    float(np.abs(np.cross(b - a, c - a)[:, 1]).sum()) * 0.5,
                    g.area,
                    places=5,
                )

    def test_window_row_does_not_cross_a_void(self):
        def panes(steep, cut=False, inhabited=True):
            def rect(x, x1):
                return [[[x, 0], [x1, 0], [x1, 4]], [[x, 0], [x1, 4], [x, 4]]]

            uv = np.array(rect(0, 28) if not cut else rect(0, 10) + rect(18, 28), float)
            n = len(uv)
            params = np.full(n, 128, dtype=np.uint8)
            daylight.place(
                uv,
                [n],
                np.tile([28.0, 4.0], (n, 1)),
                np.full(n, steep),
                np.ones(n),
                np.zeros((n, 3)),
                params,
                colour=None,
                finish="0",
                inhabited=inhabited,
            )
            self.assertTrue(np.all(params == params[0]))
            return int(params[0])

        self.assertEqual(panes(0.99), 128)
        self.assertEqual(panes(0.62, inhabited=False), 128)
        self.assertEqual(panes(0.62), 128 + 7 * 16 + 8)
        self.assertLess(panes(0.62, True), 128 + 4 * 16 + 8)
        self.assertEqual(panes(0.86) & 8, 0)
        self.assertGreater(panes(0.86) & 112, 0)

    def test_depend_on_exact_accessory_and_draw_distance(self):
        with tempfile.TemporaryDirectory() as d:
            base = Path(d)
            for name in ("metro.iks", "relief.ikd"):
                (base / name).write_bytes(struct.pack("<4sI", b"IKS3", 3))

            def district(
                name, kind=258, old=12, size=18, detail=132, idx=6, payload=18
            ):
                (base / name).write_bytes(
                    struct.pack(
                        "<4sII7I6f",
                        b"IKH1",
                        6 if name == "a.ikh" else 7,
                        1,
                        idx,
                        old,
                        size,
                        kind,
                        detail,
                        12,
                        18,
                        0,
                        0,
                        0,
                        10,
                        10,
                        10,
                    )
                    + bytes(payload)
                )

            district("a.ikh", kind=2, old=0, size=0)
            district("toits.ikh")
            self.assertEqual(Overlay(base, ["a.ikh", "toits.ikh"]).base, 7)
            for wrong in [
                {"old": 13},
                {"size": 19},
                {"detail": 58},
                {"kind": 257},
                {"idx": 5},
                {"kind": 2, "idx": 7},
                {"payload": 17},
            ]:
                with self.subTest(wrong=wrong):
                    district("toits.ikh", **wrong)
                    with self.assertRaises(ValueError):
                        Overlay(base, ["a.ikh", "toits.ikh"])
            district("other.ikh")
            with self.assertRaises(ValueError):
                Overlay(base, ["a.ikh", "other.ikh"])
