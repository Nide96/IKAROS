"""Validate the ordered Paris overlays without a renderer or survey dependencies."""

import collections
import itertools
import struct
import unittest
import zlib

from test_paris_coeur import HEADER, PARIS, RECORD, TRIANGLE, ground

RIVES = ("michel", "auxerrois", "royal", "luxembourg")

REPERES = (
    "antin",
    "gervais",
    "sulpice",
    "bourgogne",
    "germain",
    "grace",
    "sorbonne",
    "etienne",
    "arenes",
    "samaritaine",
    "orangerie",
    "chevet",
    "louis",
    "trinite",
    "vincent",
    "lorette",
    "roch",
    "prieure",
    "nicolas",
    "laurent",
    "rouge",
    "galette",
    "tertre",
    "nord",
    "est",
    "lazare",
    "montpar",
    "auster",
    "lafayette",
    "brongniart",
    "branly",
    "canal",
    "observatoire",
    "jussieu",
    "plantes",
    "vosges",
    "monceau",
    "batignolles",
    "champ",
    "temple",
    "beaugrenelle",
    "expo",
    "rex",
    "ima",
    "maillot",
    "maine",
    "arts",
    "denis",
    "martin",
    "quadrige",
    "vendome",
    "dauphine",
    "augustin",
    "bastille",
    "bourbon",
    "chaillot",
    "horloge",
    "hotel",
    "invalides",
    "napoleon",
    "alexandre",
    "sacre",
    "concorde",
)


def archive(name):
    data = (PARIS / (name + ".ikh")).read_bytes()
    magic, blocks, count = HEADER.unpack_from(data)
    if magic != b"IKH1":
        raise ValueError("Invalid district archive")
    start = HEADER.size + RECORD.size * count
    records = {}
    for entry in RECORD.iter_unpack(data[HEADER.size : start]):
        number, _, _, layer, _, faces, size, *_ = entry
        raw = zlib.decompress(data[start : start + size])
        if layer != 3 and len(raw) != faces * TRIANGLE.size:
            raise ValueError("Partial mesh")
        if number in records:
            raise ValueError("Duplicate sector")
        records[number] = entry, raw
        start += size
    if start != len(data):
        raise ValueError("Extraneous archive data")
    return blocks, records


class CiteArchive(unittest.TestCase):
    def test_exact_predecessors(self):
        names = (
            "halles",
            "beaubourg",
            "tuileries",
            "chatelet",
            "chapelle",
            "republique",
            "bourse",
            *RIVES,
            *REPERES,
        )
        records = {}
        next_id = None
        for district in names:
            start, blocks = archive(district)
            if next_id is not None:
                self.assertEqual(next_id, start)
            next_id = start
            shared = {}
            for number, (entry, _) in blocks.items():
                with self.subTest(district=district, sector=number):
                    if number in records:
                        previous = records[number]
                        self.assertEqual(entry[1:3], previous[5:7])
                        self.assertIn(previous[3], (0, 1))
                        self.assertEqual(entry[3], previous[3] + 256)
                        shared[number] = entry[3]
                    else:
                        self.assertLess(entry[3], 4)
                    if number >= start:
                        self.assertEqual(number, next_id)
                        self.assertEqual(entry[1:3], (0, 0))
                        next_id += 1
                    records[number] = entry
            if district == "bourse":
                self.assertEqual(shared, {1710: 256, 1774: 256, 13433: 257, 13434: 257})

    def test_shared_edges(self):
        # A common edge must be the same 3D polyline on both sides. A
        # horizontal coverage check alone misses a vertical crack or a T-joint.
        for district, count in (
            ("bourse", 1),
            ("republique", 3),
            ("royal", 5),
            ("luxembourg", 4),
            ("sorbonne", 1),
            ("arenes", 1),
            ("nord", 8),
            ("est", 12),
            ("lazare", 8),
            ("montpar", 10),
            ("canal", 6),
            ("plantes", 5),
            ("vosges", 1),
            ("jussieu", 5),
            ("monceau", 4),
            ("batignolles", 3),
            ("champ", 18),
            ("temple", 2),
            ("dauphine", 1),
            ("hotel", 4),
            ("bastille", 2),
            ("bourbon", 1),
            ("invalides", 4),
            ("sacre", 1),
            ("concorde", 2),
        ):
            chunks = dict(ground(district))
            boundaries = collections.defaultdict(list)
            for i, (entry, raw) in chunks.items():
                left, _, top, right, _, bottom = entry[7:]
                for t in TRIANGLE.iter_unpack(raw):
                    a, b, c = t[:3], t[3:6], t[6:]
                    for p, q in ((a, b), (b, c), (c, a)):
                        if (p[0] == q[0] and p[0] in (left, right)) or (
                            p[2] == q[2] and p[2] in (top, bottom)
                        ):
                            boundaries[tuple(sorted((p, q)))].append(i)
            joins = set()
            for (p, q), sectors in boundaries.items():
                x, z = (p[0] + q[0]) / 2, (p[2] + q[2]) / 2
                expected = {
                    i
                    for i, (r, _) in chunks.items()
                    if r[7] <= x <= r[10] and r[9] <= z <= r[12]
                }
                self.assertCountEqual(sectors, expected, (district, p, q))
                joins.update(itertools.combinations(sorted(sectors), 2))
            self.assertEqual(len(joins), count, district)

    def test_no_superposed_faces(self):
        # Inspect the packed positions, including different detail levels
        # that are not necessarily submitted in the same GPU draw.
        for district in ("chapelle", "republique", "bourse", *RIVES, *REPERES):
            faces = set()
            for entry, mesh in archive(district)[1].values():
                if entry[3] not in (1, 2, 257):
                    continue
                for t in TRIANGLE.iter_unpack(mesh):
                    points = tuple(sorted((t[:3], t[3:6], t[6:])))
                    if points in faces:
                        self.fail(
                            f"{district} sector {entry[0]} repeats a face at {points}"
                        )
                    faces.add(points)

    def test_materials(self):
        file = (PARIS / "cite.ikf").read_bytes()
        self.assertEqual(HEADER.unpack_from(file), (b"IKF1", 4, 768))
        pos = HEADER.size
        layers = set()
        for _ in range(4):
            (length,) = struct.unpack_from("<I", file, pos)
            image = file[pos + 4 : pos + 4 + length]
            self.assertEqual((image[:2], image[-2:]), (b"\xff\xd8", b"\xff\xd9"))
            pos += length + 4
            layers.add(image)
        self.assertEqual(pos, len(file))
        self.assertEqual(len(layers), 4)
        # Shader tags for the two different glasses, bronze and stone details.
        for district, expected in {
            "chapelle": {(35, 3), (38, 8)},
            "republique": {(44, 222), (38, 9)},
            "bourse": {(34, 3), (38, 10), (38, 11)},
        }.items():
            materials = set()
            for entry, mesh in archive(district)[1].values():
                if entry[3] in (1, 2, 257):
                    materials.update(zip(mesh[15::72], mesh[19::72]))
            self.assertTrue(expected <= materials, (district, expected - materials))
