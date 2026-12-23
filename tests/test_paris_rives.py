"""Exercise the installed districts on a CPU, without GIS libraries."""

import collections
import json
import math
import struct
import unittest

from test_paris_cite import PARIS, RIVES, TRIANGLE, archive, ground

STUDY = json.loads((PARIS.parents[1] / "tools/paris_rives.json").read_text())


def faces(name, material, tag=None):
    """Vertex layout in the IKH stream, including half-float UVs."""
    for entry, mesh in archive(name)[1].values():
        if entry[3] not in (1, 2):
            continue
        for offset in range(0, len(mesh), TRIANGLE.size):
            if (
                mesh[offset + 15] != material
                or tag is not None
                and mesh[offset + 19] != tag
            ):
                continue
            yield (
                TRIANGLE.unpack_from(mesh, offset),
                mesh[offset : offset + TRIANGLE.size],
            )


class RivesTerrain(unittest.TestCase):
    def test_controls_and_tiles(self):
        self.assertEqual(sum(STUDY[k]["returns"] for k in RIVES), 3830314)
        counts = {name: len(dict(ground(name))) for name in RIVES}
        self.assertEqual(
            counts, {"michel": 1, "auxerrois": 1, "royal": 5, "luxembourg": 4}
        )
        for name in ("royal", "luxembourg"):
            tags = set()
            for _, (_, mesh) in ground(name):
                tags.update(zip(mesh[15::72], mesh[19::72]))
            self.assertTrue({(36, 5), (31, 22)} <= tags)

    def test_water_surfaces(self):
        # Water follows the inner edge of the stone coping. Compare its
        # actual area on disk, not just the polygon in the survey notes.
        for name, expected in {
            "michel": {7.966: 53.54, 8.314: 41.61, 9.234: 31.92, 10.044: 21.13},
            "royal": {7.02: 492.72, 7.413: 76.85},
            "luxembourg": {17.885: 2204.89, 19.958: 0.998},
        }.items():
            areas = collections.defaultdict(float)
            for t, _ in faces(name, 29):
                self.assertEqual(t[1::3], (t[1],) * 3)
                dx, dz = t[3] - t[0], t[5] - t[2]
                areas[round(t[1], 3)] += (
                    abs(dx * (t[8] - t[2]) - dz * (t[6] - t[0])) * 0.5
                )
            self.assertEqual(areas.keys(), expected.keys())
            for y, area in areas.items():
                self.assertAlmostEqual(area, expected[y], delta=0.02, msg=(name, y))
        # The circular garden pool is not the coarsened BD TOPO octagon.
        self.assertGreater(STUDY["royal"]["circle"][2], 12.75)
        self.assertEqual(STUDY["luxembourg"]["cup_count"], 11)

    def test_buren_grid_and_uvs(self):
        sector = STUDY["royal"]
        x0, z0, angle = sector["frame"]
        x, z = sector["columns"]["first"]
        pitch = sector["columns"]["step"]
        spans = collections.defaultdict(collections.Counter)
        for t, raw in faces("royal", 44, 223):
            dx = sum(t[::3]) / 3 - x0
            dz = sum(t[2::3]) / 3 - z0
            u = math.cos(angle) * dx + math.sin(angle) * dz
            v = math.cos(angle) * dz - math.sin(angle) * dx
            i, j = round((u - x) / pitch), round((v - z) / pitch)
            self.assertLess(math.hypot(u - x - i * pitch, v - z - j * pitch), 0.31)
            values = [struct.unpack_from("<e", raw, k)[0] for k in (20, 44, 68)]
            spans[i, j][min(values), max(values)] += 1
        self.assertEqual(set(spans), {(i, j) for i in range(20) for j in range(13)})
        # 16 contiguous side panels, 2 triangles each and 11 full
        # black/white periods. One wrong seam survives a simple face count.
        expected = {(i * 11 / 16, (i + 1) * 11 / 16): 2 for i in range(16)}
        for key, row in spans.items():
            self.assertEqual(row, expected, key)
        self.assertEqual(sum(1 for _ in faces("royal", 44, 224)), 18 * 16 * 18)

    def test_frontage_materials(self):
        for name, material, tag in [
            ("michel", 44, 225),
            ("michel", 44, 226),
            ("michel", 30, 4),
            ("auxerrois", 35, 3),
            ("auxerrois", 44, 221),
            ("royal", 31, 23),
            ("luxembourg", 31, 23),
        ]:
            with self.subTest(district=name, material=material, tag=tag):
                self.assertIsNotNone(next(faces(name, material, tag), None))
