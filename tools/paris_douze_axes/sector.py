"""Re-use the XI street survey and mesh tools with the XII footprint and layers."""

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

BOX = (5460, 350, 8360, 2010)
STREETS = """Avenue Daumesnil
Rue de Lyon
Avenue Ledru-Rollin
Rue de Bercy
Boulevard Diderot
Rue de Charenton
Rue Crozatier
Rue de Reuilly
Rue Montgallet
Rue d'Aligre
Rue Traversière
Rue de Cotte
Rue Érard
Rue de Picpus
Rue Parrot
Rue de Cîteaux
Rue Chaligny
Rue Hector Malot
Rue du Charolais
Rue Abel
Rue de Prague
Rue Charles Baudelaire
Rue de Rambouillet
Rue Jules César
Rue Michel Chasles
Rue de la Gare de Reuilly
Rue du Sergent Bauchat
Avenue de Saint-Mandé
Boulevard de la Bastille
Rue du Colonel Rozanoff
Rue Van Gogh
Rue Moreau
Rue Saint-Nicolas
Rue de la Fosse aux Ours
Rue de Wattignies
Rue du Rendez-Vous
Rue Claude Tillier
Avenue du Bel Air
Boulevard de Picpus
Rue Fabre d'Églantine
Rue du Faubourg Saint-Antoine
Rue Crémieux""".splitlines()

# Paris XII, OSM relation 9525. The local game's east envelope follows src/paris.hpp.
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
CREMIEUX = s.LineString([(5876.66, 1205.25), (5982.11, 1109.24)])
VIADUCT = s.LineString(
    [
        (5966.81, 855.49),
        (5974.69, 866.31),
        (5984.37, 878.04),
        (5996.09, 889.33),
        (6018.96, 907.04),
        (6027.62, 913.58),
        (6028.5, 914.24),
        (6050.67, 930.88),
        (6060.83, 938.62),
        (6085.39, 956.82),
        (6119.65, 982.6),
        (6153.88, 1009.01),
        (6163.06, 1015.65),
        (6257.77, 1085.75),
        (6270.87, 1095.43),
        (6286.75, 1107.09),
        (6330.73, 1138.97),
        (6333.94, 1141.34),
        (6368.98, 1167.54),
        (6371.17, 1169.06),
        (6380.02, 1175.54),
        (6416.89, 1203.08),
        (6424.74, 1208.96),
        (6459.9, 1235.27),
        (6572.49, 1319.43),
        (6722.99, 1430.64),
        (6731.26, 1433.54),
        (6743.32, 1441.76),
        (6765.62, 1458.25),
        (6786.54, 1473.36),
        (6786.92, 1480.09),
        (6788.53, 1482.25),
        (6817.23, 1503.34),
        (6824.86, 1501.74),
        (6835.59, 1509.37),
        (6844.29, 1515.69),
        (6846.41, 1517.26),
        (6851.86, 1521.4),
        (6874.02, 1538.48),
    ]
)
station = np.array([6078.3, 1401.69])
STATION = s.Polygon(
    [
        station + np.array([-0.646, 0.763]) * u + np.array([-0.763, -0.646]) * v
        for u, v in [(-84, -14), (-84, 24), (7, 24), (7, -14)]
    ]
)
a = np.array([0.883, 0.47])
b = a[::-1] * [-1, 1]
MARKET = s.Polygon(
    [
        np.array([6436.9, 920.8]) + a * u + b * v
        for u, v in [(-18, -25), (18, -25), (18, 25), (-18, 25)]
    ]
)
EXCLUDE = [
    s.Point(5840, 446).buffer(110),
    s.Point(7725, 995).buffer(187),
    s.Point(6481, 946).buffer(34),
    MARKET.buffer(3),
    VIADUCT.buffer(10),
    STATION.buffer(2),
    CREMIEUX.buffer(8),
]
BOUND = DISTRICT.buffer(-16).intersection(FLIGHT).difference(s.union_all(EXCLUDE))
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
    return Overlay(root, names[: names.index("voltaire.ikh") + 1])


# Old generators import unqualified module names. Bind the input frame once per process.
survey.STREETS[:] = STREETS
fronts.BOX = BOX
fronts.prior = prior
terrain.within = within
rows = fronts.rows


def mask(root):
    # Same origin as the XI curb field. Include the outer Reuilly strip.
    sheet = np.zeros((4096, 3328), np.uint8)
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
                if i < 29 or j < 16 or j >= 25:
                    f.seek(n, 1)
                    continue
                x, z = (i - 29) * 256, (j - 9) * 256
                sheet[z : z + 256, x : x + 256] = np.frombuffer(
                    zlib.decompress(f.read(n)), np.uint8
                ).reshape(256, 256, 4)[:, :, 0]
    return (sheet.astype(np.float32) - 64) / 16


terrain.mask = mask
Site = terrain.Site


class Survey(survey.Survey):
    @staticmethod
    def in_zone(p):
        return 2.358 < p.lon < 2.412 and 48.829 < p.lat < 48.858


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
    with (
        source.open("w", newline="") as f,
        (folder / "cremieux.csv").open("w", newline="") as h,
    ):
        objects = [csv.DictWriter(out, fieldnames=rd.fieldnames) for out in (f, h)]
        for writer in objects:
            writer.writeheader()
        for row in rows:
            x, z, a, b = (float(row[k]) for k in ("x0", "z0", "x1", "z1"))
            if row["nom"] == "Rue Crémieux":
                objects[1].writerow(row)
            elif row["nom"] != "Rue du Faubourg Saint-Antoine" and within(
                ((x + a) / 2, (z + b) / 2)
            ):
                objects[0].writerow(row)


if __name__ == "__main__":
    extract(*map(Path, sys.argv[1:]))
