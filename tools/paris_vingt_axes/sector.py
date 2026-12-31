"""Re-use the XI street survey and mesh tools with the XX footprint and layers."""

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

BOX = (6325, -1940, 8420, 1180)
STREETS = """Rue des Pyrénées
Boulevard de Charonne
Boulevard de Ménilmontant
Avenue Gambetta
Rue de Ménilmontant
Rue des Couronnes
Rue de Bagnolet
Rue de la Chine
Boulevard de Belleville
Rue Julien Lacroix
Rue de Buzenval
Rue Planchat
Rue de la Mare
Rue des Amandiers
Rue des Vignoles
Rue Sorbier
Rue de la Réunion
Rue des Rondeaux
Rue Orfila
Rue Villiers de l'Isle Adam
Rue de la Bidassoa
Rue des Panoyaux
Rue des Cascades
Rue Stendhal
Rue des Orteaux
Rue des Haies
Rue de l'Ermitage
Rue Bisson
Rue Alexandre Dumas
Rue de Terre-Neuve
Rue du Repos
Rue de Belleville
Rue Ramponeau
Rue Duris
Rue Piat
Rue de Tourtille
Rue de Tlemcen
Rue d'Avron
Rue de Fontarabie
Rue d'Annam
Rue du Retrait
Rue Ramus
Rue des Envierges
Rue de Pali-Kao
Rue Boyer
Rue des Maronites
Rue Ligner
Rue des Partants
Rue Belgrand
Rue Étienne Dolet
Rue de la Cour des Noues
Rue Henri Chevreau
Rue des Grands Champs
Rue du Transvaal
Rue Dénoyez
Rue des Prairies
Place de la Réunion
Rue du Cambodge
Rue des Plâtrières
Rue d'Eupatoria
Rue Malte-Brun""".splitlines()

# Paris XX, OSM relation 9529. The local game's east envelope follows src/paris.hpp.
DISTRICT = s.from_wkt((HERE / "district.wkt").read_text())
FLIGHT = s.Polygon(
    [
        (6230, -1730),
        (5520, -1470),
        (5660, 1270),
        (6170, 1670),
        (7640, 1670),
        (7960, 1230),
        (8100, -350),
        (7990, -900),
        (7350, -1520),
        (6900, -1660),
    ]
).buffer(248)
CEMETERY = s.from_wkt((HERE / "cimetiere.wkt").read_text())
EXCLUDE = [
    s.Point(7971, -832).buffer(100),
    s.Point(7725, 995).buffer(187),
    s.LineString([(7096, -1224), (7216, -1268)]).buffer(31),
    s.Point(7925, 243).buffer(38),
    CEMETERY.buffer(5),
]
BOUND = DISTRICT.buffer(-2.2).intersection(FLIGHT).difference(s.union_all(EXCLUDE))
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
    return Overlay(root, names[: names.index("reuilly.ikh") + 1])


# Old generators import unqualified module names. Bind the input frame once per process.
survey.STREETS[:] = STREETS
fronts.BOX = BOX
fronts.prior = prior
terrain.within = within
rows = fronts.rows


def mask(root):
    # The XX curb field extends north by two tiles.
    sheet = np.zeros((4608, 3328), np.uint8)
    tiles = [
        ("streets", range(32), range(32)),
        ("faubourg", range(32, 40), range(12, 24)),
        ("belleville", range(32, 42), range(7, 25)),
    ]
    for name, xs, zs in tiles:
        order = [
            (i, j)
            for j in zs
            for i in xs
            if name != "belleville" or not (i < 40 and 12 <= j < 24)
        ]
        with (root / (name + ".iks")).open("rb") as f:
            if f.read(4)[:3] != b"IKR":
                raise ValueError(f"{name}.iks is not a street archive")
            sizes = struct.unpack(f"<{len(order)}I", f.read(4 * len(order)))
            for (i, j), n in zip(order, sizes):
                if i < 29 or j < 7 or j >= 25:
                    f.seek(n, 1)
                    continue
                x, z = (i - 29) * 256, (j - 7) * 256
                sheet[z : z + 256, x : x + 256] = np.frombuffer(
                    zlib.decompress(f.read(n)), np.uint8
                ).reshape(256, 256, 4)[:, :, 0]
    return (sheet.astype(np.float32) - 64) / 16


terrain.mask = mask


class Site(terrain.Site):
    def distance(self, p):
        return super().distance(np.asarray(p) + [0.0, 512.0])


class Survey(survey.Survey):
    @staticmethod
    def in_zone(p):
        return 2.376 < p.lon < 2.432 and 48.840 < p.lat < 48.881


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
