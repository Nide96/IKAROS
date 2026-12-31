"""Make the XVIII storefront and street overlay after menilmontant.ikh."""

import argparse
import csv
import struct
from collections import Counter
from pathlib import Path

import numpy as np

# isort: split
from sector import APP, ROOT, Site

# isort: split
import shops
from boutiques import configure
from crossings import stripes
from marche import hillside, light, stalls
from paris_douze_axes.extras import extras
from paris_onze.upper import generate as upper
from sector import BOX, prior, rows, within
from street_furniture import fittings
from verify import load

from build import Catalog


def generate(folder, out):
    configure()
    m = Site(ROOT, folder)
    m.entries = [(p, k, n if i != 7215668928 else "", i) for p, k, n, i in m.entries]
    c = Catalog()
    chosen, taken = shops.shops(m, folder, c)
    hillside(m, chosen, taken, c)
    stalls(m, chosen, c)
    print(
        "Shops",
        len(chosen),
        "awnings",
        sum(bool(i[-2]) for i in chosen),
        "terraces",
        sum(i[-1] for i in chosen),
        "tables",
        c.types["table"],
    )
    print("Streets", Counter(i[0] for i in chosen))
    with (folder / "shops.csv").open("w", newline="") as fp:
        wr = csv.writer(fp)
        wr.writerow(
            [
                "street",
                "osm",
                "kind",
                "title",
                "x",
                "z",
                "y",
                "width",
                "awning",
                "terrace",
            ]
        )
        wr.writerows(chosen)
    extras(m, chosen, c)
    fittings(m, taken, c)
    stripes(m, c)
    light(m, taken, c)
    street = folder / "street.ikh"
    c.save(ROOT, street, folder)
    patch = prior(ROOT)
    bounds = BOX
    cornice = (folder / "cornice.ikh").resolve()
    upper(folder, prior(ROOT), bounds, rows, within, cornice)
    for path in (street, cornice):
        with path.open("rb") as f:
            magic, base, n = struct.unpack("<4sII", f.read(12))
            assert base == patch.base and magic == b"IKH1"
            index = list(struct.iter_unpack("<7I6f", f.read(n * 52)))
        for row, q in zip(index, load(path), strict=True):
            reach = row[4]
            a, b, d = q["p"].astype(float).transpose(1, 0, 2)
            keep = (np.cross(b - a, d - a) * q["n"][:, 0]).sum(axis=1) > 1.0e-6
            patch.replace(patch.next, 0, 0, 2, reach, q[keep])
            patch.next += 1
    assert len(patch.records) <= 2048
    patch.save(out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--out", type=Path, default=APP / "assets/paris/poteau.ikh")
    args = parser.parse_args()
    generate(args.folder, args.out)
