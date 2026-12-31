"""Audit the assembled XX overlay regardless of the allocator's final base index."""

import csv
import hashlib
import sys
from collections import Counter
from pathlib import Path

import numpy as np

# isort: split
from sector import HERE

# isort: split
from verify import load

EXPECTED = "6e8f8ed85c0c945a6ca59765dc83d98e4109c60af55bbc489980523462b0292e"


def check(path, survey):
    assert HERE.name == "paris_vingt_axes"
    records = list(load(path))
    assert len(records) == 1334
    geom = np.concatenate(records)
    assert len(geom) == 1095166
    assert not np.isin(geom["id"], (24, 30)).any()
    a, b, c = geom["p"].astype(float).transpose(1, 0, 2)
    cross = np.cross(b - a, c - a)
    assert np.all((cross * geom["n"][:, 0]).sum(1) > 1.0e-6)
    # Identical vertex triplets even if the winding or material changes.
    points = geom["p"].copy().view("V12").squeeze()
    keys = np.sort(points, axis=1).view("V36").ravel()
    assert len(np.unique(keys)) == len(keys)
    sha = hashlib.sha256(geom.tobytes()).hexdigest()
    assert sha == EXPECTED, sha
    with (survey / "shops.csv").open() as fp:
        shops = list(csv.DictReader(fp))
    assert len(shops) == len({r["osm"] for r in shops}) == 574
    assert len({r["street"] for r in shops}) == 50
    assert sum(float(r["awning"]) > 0 for r in shops) == 167
    assert sum(int(r["terrace"]) for r in shops) == 41
    assert {
        ("Rue de Ménilmontant", "LA LAVERIE"),
        ("Rue de Belleville", "AUX FOLIES"),
        ("Rue Boyer", "LA BELLEVILLOISE"),
    } <= {(r["street"], r["title"]) for r in shops}
    with (survey / "items.csv").open() as fp:
        items = Counter(r["type"] for r in csv.DictReader(fp))
    assert items["fresque"] == 49 and items["crossing"] == 320 and items["table"] == 75
    print(
        len(geom),
        "triangles, 574 devantures sur 50 rues, 49 fresques et 320 traversées",
    )
    print("Contenu vérifié", sha)


if __name__ == "__main__":
    check(*map(Path, sys.argv[1:]))
