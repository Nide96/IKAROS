"""Re-use the XI street survey and mesh tools with the XVIII footprint and layers."""

import csv
import json
import os
import re
import struct
import sys
import zlib
from pathlib import Path

import numpy as np
import shapely as s

HERE = Path(__file__).resolve().parent
APP = HERE.parents[1]
ROOT = Path(os.environ.get("IKAROS_RESOURCES", APP)) / "assets/paris"
sys.path.insert(0, str(HERE.parent / "paris_onze_axes"))
import fronts
import survey
import terrain
from paris_halles import Overlay

BOX = (2660, -4095, 5230, -3100)
STREETS = """Rue du Poteau
Rue Ordener
Rue Duhesme
Rue Hermel
Rue du Mont Cenis
Rue Caulaincourt
Rue Marcadet
Rue Damrémont
Rue Lamarck
Rue de Clignancourt
Rue Simart
Boulevard Ornano
Rue du Ruisseau
Rue des Cloÿs
Rue du Nord
Rue Custine
Rue Francœur
Rue Ramey
Boulevard Barbès
Rue de la Fontaine du But
Rue du Baigneur
Rue Duc
Rue Joseph de Maistre
Rue Eugène Carrière
Rue des Poissonniers
Rue Eugène Sue
Rue de Trétaigne
Rue Carpeaux
Rue Bachelet
Rue des Saules
Rue Sainte-Isaure
Rue Championnet
Rue de la Fontanelle
Rue Montcalm
Rue Cyrano de Bergerac
Rue du Square Carpeaux
Rue Nobel
Rue du Canada
Rue Burq
Rue Joseph Dijon
Rue du Simplon
Rue Paul Féval
Rue du Chevalier de la Barre
Rue du Département
Rue Boinod
Rue des Amiraux
Rue du Docteur Goujon
Rue Labat
Rue de l'Abbaye
Rue Vauvenargues
Rue de la Bonne""".splitlines()
NORTH = [
    (2910, -3860),
    (2910, -3380),
    (4480, -1230),
    (5580, -1140),
    (5520, -2730),
    (4970, -3860),
]
FLIGHT = s.Polygon(NORTH).buffer(176)
DISTRICT = s.box(2810, -4040, 5110, -3415)
EXCLUDE = [
    s.box(4000, -4042, 4104, -3880),
    s.Point(3895, -3235).buffer(265),
]
BOUND = DISTRICT.intersection(FLIGHT).difference(s.union_all(EXCLUDE))
s.prepare(BOUND)


def within(p):
    return s.contains_xy(BOUND, *p)


def prior(root):
    txt = (APP / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        txt[
            txt.index("districtFiles") : txt.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    overlay = Overlay(root, names[: names.index("menilmontant.ikh") + 1])
    assert overlay.base <= 63000
    overlay.base = overlay.next = 63000
    return overlay


# Old generators import unqualified module names. Bind the input frame once per process.
survey.STREETS[:] = STREETS
fronts.BOX = BOX
fronts.prior = prior
terrain.within = within
rows = fronts.rows


def mask(root):
    # Local subset of the 32 x 32 IGN road field, origin (2560, -4096).
    sheet = np.zeros((1280, 2816), np.uint8)
    with (root / "streets.iks").open("rb") as f:
        assert f.read(4)[:3] == b"IKR"
        sizes = struct.unpack("<1024I", f.read(4096))
        for idx, n in enumerate(sizes):
            j, i = divmod(idx, 32)
            if not (18 <= i < 29 and j < 5):
                f.seek(n, 1)
                continue
            x, z = (i - 18) * 256, j * 256
            sheet[z : z + 256, x : x + 256] = np.frombuffer(
                zlib.decompress(f.read(n)), np.uint8
            ).reshape(256, 256, 4)[:, :, 0]
    return (sheet.astype(np.float32) - 64) / 16


terrain.mask = mask


class Site(terrain.Site):
    def distance(self, p):
        return super().distance(np.asarray(p) + [2816.0, 2304.0])


class Survey(survey.Survey):
    @staticmethod
    def in_zone(p):
        return 2.311 < p.lon < 2.364 and 48.874 < p.lat < 48.910


def extract(folder, osm=None):
    if osm:
        d = Survey()
        d.apply_file(str(osm), locations=True)
        (folder / "roads.json").write_text(
            json.dumps((d.roads, d.entries, d.crossings), ensure_ascii=False)
        )
    fronts.extract(ROOT, folder)
    source = folder / "faces.csv"
    with source.open() as f:
        rd = csv.DictReader(f)
        rows = list(rd)
    with source.open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=rd.fieldnames)
        writer.writeheader()
        for row in rows:
            x, z, a, b = (float(row[k]) for k in ("x0", "z0", "x1", "z1"))
            if within(((x + a) / 2, (z + b) / 2)):
                writer.writerow(row)


if __name__ == "__main__":
    extract(*map(Path, sys.argv[1:]))
