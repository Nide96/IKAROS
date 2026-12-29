"""Check the roof delivery without GIS packages or graphics access."""

import csv
import hashlib
import json
import struct
import tempfile
import unittest
from collections import Counter
from pathlib import Path

from paris_toits import ign
from test_paris_coeur import HEADER, PARIS, RECORD

ROOT = PARIS.parents[1]
DOCS = ROOT / "docs/v63"


def headers(name):
    with (PARIS / (name + ".ikh")).open("rb") as f:
        magic, base, count = HEADER.unpack(f.read(HEADER.size))
        if magic != b"IKH1":
            raise ValueError(f"Bad archive {name}")
        rows = list(RECORD.iter_unpack(f.read(RECORD.size * count)))
        if len(rows) != count or f.tell() + sum(row[6] for row in rows) != f.seek(0, 2):
            raise ValueError(f"Partial archive {name}")
        return base, rows


class PublishedRoofs(unittest.TestCase):
    def test_survey_inventory(self):
        lidar = ign.manifest("lidar.sha256")
        self.assertEqual(len(lidar), 115)
        self.assertEqual(set(lidar), {ign.name(*key) for key in ign.pairs()})
        self.assertIn(ign.name(654, 6858), lidar)
        self.assertIn(ign.name(658, 6864), lidar)
        for folder in (
            "city.sha256",
            "lidar.sha256",
            "aerial.sha256",
            "original.sha256",
        ):
            for value in ign.manifest(folder).values():
                self.assertRegex(value, r"^[0-9a-f]{64}$")
        self.assertEqual(len(ign.manifest("city.sha256")), 39)
        self.assertEqual(sum("/rgb-" in p for p in ign.manifest("aerial.sha256")), 76)

    def test_incomplete_or_displaced_lidar(self):
        with tempfile.TemporaryDirectory() as d:
            f = Path(d) / "tile.laz"
            head = bytearray(375)
            head[:4] = b"LASF"
            head[24:26] = b"\x01\x04"
            struct.pack_into("<Q", head, 247, 1200000)
            struct.pack_into("<dd", head, 187, 650000.0, 6861000.0)
            f.write_bytes(head)
            self.assertEqual(ign.checked(f, 650, 6861), 1200000)
            with self.assertRaises(ValueError):
                ign.checked(f, 651, 6861)
            digest = hashlib.sha256(head).hexdigest()
            ign.confirm(f, digest)
            f.write_bytes(head[:32])
            with self.assertRaises(ValueError):
                ign.checked(f, 650, 6861)
            with self.assertRaises(ValueError):
                ign.confirm(f, digest)

    def test_sector_counts_and_error(self):
        data = json.loads((DOCS / "toitures.json").read_text())
        with (DOCS / "toitures.csv").open(newline="") as f:
            groups = list(csv.DictReader(f))
        self.assertEqual(len({r["sector"] for r in groups}), 39)
        for key in (
            "plots",
            "replaced",
            "preserved",
            "protected_or_unmatched",
            "old_flat",
            "new_slope",
            "recovered_relief",
            "terraces",
            "chimneys",
            "probes",
        ):
            self.assertEqual(sum(int(r[key]) for r in groups), data[key])
        self.assertEqual(
            data["plots"],
            data["replaced"] + data["preserved"] + data["protected_or_unmatched"],
        )
        self.assertEqual(
            data["replaced"], data["west"] + data["east"] + data["horizon"]
        )
        self.assertEqual(sum(data["methods"].values()), data["replaced"])
        for group in groups:
            self.assertGreater(
                float(group["mae_before_m"]), float(group["mae_after_m"])
            )
            self.assertLessEqual(int(group["new_slope"]), int(group["old_flat"]))
        self.assertGreater(data["replaced"], 90000)
        self.assertLess(data["mean_after"], 0.2)

    def test_overlays_replace_actual_preceding_blocks(self):
        # The loader walks the declared order, including terrain recuts.
        import re

        spec = (ROOT / "src/metro.hpp").read_text()
        names = re.findall(
            r'"([\w-]+)\.ikh"', spec.split("districtFiles", 1)[1].split("};", 1)[0]
        )
        self.assertEqual(
            names[names.index("faubourg") :],
            ["faubourg", "nation", "arsenal", "vincennes", "toits", "sommets", "montmartre", "ponts", "champs", "guichets",
             "navarre", "hallespie", "maraissud", "maraisrues", "maraisnord",
             "sens", "miron", "morland", "village", "asnier", "passages", "megisserie", "charlemagne", "forum",
             "bassins", "canaldetail", "montorgueil", "galeries", "boulevards", "vivienne",
             "brady", "courroyale", "saintefoy", "templecour",
             "gares", "quais", "sentier", "marais",
             "caire", "portlouvre", "parvis", "follereau",
             "centrepieton", "berges", "sentierbis", "garesnouveau",
             "vero", "prado", "saint", "vincentbis", "louvrebis", "innocentsbis", "verdunbis", "neuf", "cinq", "sept", "ruesfin", "faisceaux",
             "tunnelrive", "traversees", "porches", "patrimoine", "galeriefpv"],
        )
        blocks = {}
        for name in names[: names.index("toits")]:
            _, rows = headers(name)
            for row in rows:
                blocks[row[0]] = row
        base, rows = headers("toits")
        self.assertEqual(base, 52364)
        self.assertEqual([r[0] for r in rows], sorted({r[0] for r in rows}))
        self.assertEqual(
            Counter((r[3], r[4]) for r in rows),
            {(257, 0): 858, (258, 0): 269, (258, 132): 64},
        )
        for i, old, size, kind, detail, count, packed, *bounds in rows:
            prior = blocks[i]
            self.assertEqual((prior[5], prior[6]), (old, size))
            self.assertEqual(prior[3] % 256, kind - 256)
            self.assertEqual(prior[4], detail)
            self.assertGreater(count, 0)
            self.assertGreater(packed, 0)
            self.assertLessEqual(bounds[3], 10240.0)

    def test_shipping_manifest(self):
        staged = {
            name: sha
            for sha, name in (
                row.split("  ", 1)
                for row in (ROOT / "packaging/linux/SHA256SUMS")
                .read_text()
                .splitlines()
            )
        }
        for part in (
            "metro.iks",
            "metro.iks.1",
            "metro.iks.2",
            "metro.iks.3",
            "faubourg.ikh",
            "faubourg.ikt",
            "faubourg.iks",
            "vincennes.ikh",
            "arsenal.ikh",
            "nation.ikh",
            "toits.ikh",
            "sommets.ikh",
            "montmartre.ikh",
            "ponts.ikh",
            "champs.ikh",
            "guichets.ikh",
            "navarre.ikh",
            "hallespie.ikh",
            "maraissud.ikh",
            "maraisrues.ikh",
            "maraisnord.ikh",
            "sens.ikh",
            "miron.ikh",
            "morland.ikh",
            "village.ikh",
            "asnier.ikh",
            "passages.ikh",
            "megisserie.ikh",
            "charlemagne.ikh",
            "forum.ikh",
            "bassins.ikh",
            "canaldetail.ikh",
            "montorgueil.ikh",
            "galeries.ikh",
            "boulevards.ikh",
            "vivienne.ikh",
            "brady.ikh",
            "courroyale.ikh",
            "saintefoy.ikh",
            "templecour.ikh",
            "gares.ikh",
            "quais.ikh",
            "sentier.ikh",
            "marais.ikh",
            "caire.ikh",
            "portlouvre.ikh",
            "parvis.ikh",
            "follereau.ikh",
            "centrepieton.ikh",
            "berges.ikh",
            "sentierbis.ikh",
            "garesnouveau.ikh",
            "vero.ikh",
            "prado.ikh",
            "saint.ikh",
            "vincentbis.ikh",
            "louvrebis.ikh",
            "innocentsbis.ikh",
            "verdunbis.ikh",
            "neuf.ikh",
            "cinq.ikh",
            "sept.ikh",
            "ruesfin.ikh",
            "faisceaux.ikh",
            "tunnelrive.ikh",
            "traversees.ikh",
            "porches.ikh",
            "patrimoine.ikh",
            "raccords.ikd",
            "lamps.ikl",
            "hiver.ikx",
        ):
            path = PARIS / part
            self.assertLessEqual(path.stat().st_size, 80 * 1024**2)
            ign.confirm(path, staged["assets/paris/" + part])

        # CMake reassembles large archives. The limit applies to each
        # distributed fragment, and the Linux installer ships their exact join.
        archive = "paris/modenatures.ikd"
        parts = ROOT / "assets/parts"
        expected = staged["assets/" + archive]
        self.assertIn(f"{expected}  {archive}", (parts / "SHA256SUMS").read_text().splitlines())
        files = sorted(parts.glob(archive + ".part*"))
        self.assertGreater(len(files), 1)
        digest = hashlib.sha256()
        for i, file in enumerate(files):
            self.assertEqual(file, parts / f"{archive}.part{i:02d}")
            self.assertGreater(file.stat().st_size, 0)
            self.assertLessEqual(file.stat().st_size, 80 * 1024**2)
            digest.update(file.read_bytes())
        self.assertEqual(digest.hexdigest(), expected)
        ign.confirm(ROOT / "assets" / archive, expected)
