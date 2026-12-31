"""Make the XII shop window, street and Crémieux overlay after voltaire.ikh."""

import argparse
import csv
from collections import Counter
from pathlib import Path

# isort: split
from sector import APP, ROOT, Site

# isort: split
import shops
from boutiques import configure
from crossings import stripes
from extras import extras
from street_furniture import fittings

from build import Catalog


def generate(folder, out):
    configure()
    m = Site(ROOT, folder)
    # Keep one named frontage for the two Paris Pêche outlets on the same street.
    m.entries = [(p, k, n if i != 1224795720 else "", i) for p, k, n, i in m.entries]
    c = Catalog()
    chosen, taken = shops.shops(m, folder, c)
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
    from cremieux import houses

    houses(m, c)
    c.save(ROOT, out, folder)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--out", type=Path, default=APP / "assets/paris/daumesnil.ikh")
    args = parser.parse_args()
    generate(args.folder, args.out)
