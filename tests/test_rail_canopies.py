"""Verify the shipped station correction without rebuilding Paris."""

import hashlib
import unittest

from test_paris_cite import archive
from test_paris_coeur import PARIS
from rail_canopies import FACE, SLOTS, VERTEX, detached, repair


class StationCanopies(unittest.TestCase):
    def test_six_repacked_slots(self):
        _, records = archive("est")
        kept = bytearray()
        for i in SLOTS:
            row, mesh = records[i]
            self.assertEqual(row[3:6], (1, 0, 2))
            self.assertEqual(len(mesh), 2 * FACE)
            vertices = [v[:3] for v in VERTEX.iter_unpack(mesh)]
            bounds = [fn(column) for fn in (min, max) for column in zip(*vertices)]
            self.assertEqual(tuple(bounds), row[7:])
            self.assertFalse(any(detached(f) for f in (mesh[:FACE], mesh[FACE:])))
            kept.extend(mesh)
        # Exact byte sequence of the twelve surviving source triangles.
        self.assertEqual(
            hashlib.sha256(kept).hexdigest(),
            "6f86adfb212430f6bd31217b6cdec5a61ab9570f51b5740f05f59f5b44ad13ad",
        )
        with self.assertRaises(ValueError):
            repair((PARIS / "est.ikh").read_bytes())

    def test_later_roof_overlay(self):
        _, station = archive("est")
        _, roofs = archive("toits")
        self.assertTrue(set(SLOTS).isdisjoint(roofs))
        source, _ = station[13520]
        overlay, mesh = roofs[13520]
        self.assertEqual(overlay[1:3], source[5:7])
        # These are filtered after decompression by station_trains.hpp.
        self.assertEqual(overlay[5], 27)
        self.assertEqual(
            sum(detached(mesh[i : i + FACE]) for i in range(0, len(mesh), FACE)),
            19,
        )
