"""Protect the station well and the river on tiles shared with the new streets."""

import unittest
from test_paris_coeur import TRIANGLE, ground


def selected(raw, keep):
    return [
        raw[i * TRIANGLE.size : (i + 1) * TRIANGLE.size]
        for i, face in enumerate(TRIANGLE.iter_unpack(raw))
        if keep(face)
    ]


class ChateletLayers(unittest.TestCase):
    def compare(self, name, tile, keep):
        prior, before = dict(ground(name))[tile]
        current, after = dict(ground("hallespie"))[tile]
        self.assertEqual(current[1:3], prior[5:7])
        self.assertEqual(current[3], 256)
        self.assertEqual(current[7:], prior[7:])
        self.assertNotEqual(before, after)
        original = selected(before, keep)
        self.assertTrue(original)
        self.assertEqual(selected(after, keep), original)

    def test_pont_au_change_shore_and_riverbed(self):
        self.compare("ponts", 2032, lambda p: min(p[1::3]) <= 0.01 or max(p[2::3]) > -8)

    def test_station_well(self):
        self.compare("navarre", 1904, lambda p: min(p[1::3]) < 7 and max(p[2::3]) < -350)
