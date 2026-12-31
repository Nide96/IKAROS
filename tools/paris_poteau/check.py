"""Audit the assembled XVIII overlay regardless of the allocator's final base index."""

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

EXPECTED = "fbd47ec3458e6ad6d9f81a5a3b9b05e4ab79279d947cb4ce2b088b64f6221fe5"


def check(path, survey):
    assert HERE.name == "paris_poteau"
    records = list(load(path))
    assert len(records) == 725
    geom = np.concatenate(records)
    assert len(geom) == 587764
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
    assert len(shops) == len({r["osm"] for r in shops}) == 375
    assert len({r["street"] for r in shops}) == 29
    assert sum(float(r["awning"]) > 0 for r in shops) == 134
    assert sum(int(r["terrace"]) for r in shops) == 35
    assert {
        ("Rue du Poteau", "CAFÉ POTEAU"),
        ("Rue Hermel", "CAFÉ VICTOR"),
        ("Rue Caulaincourt", "FRANCIS LABUTTE"),
    } <= {(r["street"], r["title"]) for r in shops}
    with (survey / "items.csv").open() as fp:
        items = Counter(r["type"] for r in csv.DictReader(fp))
    assert items["étal"] == 20 and items["crossing"] == 239 and items["table"] == 67
    print(
        len(geom),
        "triangles, 375 devantures sur 29 rues, 20 étals et 239 traversées",
    )
    print("Contenu vérifié", sha)


if __name__ == "__main__":
    check(*map(Path, sys.argv[1:]))
