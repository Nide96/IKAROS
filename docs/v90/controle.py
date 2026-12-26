"""Rejouer les alertes sur deux versions du moteur, à coordonnées non arrondies."""

import argparse
import csv
from collections import Counter
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "v88"))
from releve import sample

LAYERS = {
    "-": "",
    "-1": "résident",
    "0": "terrain",
    "1": "structure",
    "2": "détail",
    "3": "arbre",
}


def keys(path):
    with path.open(encoding="utf-8") as stream:
        return {
            (int(r["osm"]), float(r["x"]), float(r["z"])): int(r["contact"])
            for r in csv.DictReader(stream)
        }


def run(probe, rows, alerts):
    data = "".join(
        f"{i} {x} {z} {dx} {dz}\n" for i, (*_, x, z, dx, dz) in enumerate(rows)
    )
    proc = subprocess.run(
        [probe], input=data, text=True, stdout=subprocess.PIPE, check=True
    )
    records = []
    for line in proc.stdout.splitlines():
        if not line.startswith("diag "):
            continue
        _, k, h, a, b, l, r, hit, block, layer, clear = line.split()
        _, _, osm, _, x, z, *_ = rows[int(k)]
        key = (osm, round(x, 2), round(z, 2))
        along = abs(float(b) - float(a))
        cross = max(abs(float(l) - float(h)), abs(float(r) - float(h)))
        if (
            int(k) != len(records)
            or int(hit) != alerts.get(key, 0)
            or (key in alerts) != (bool(int(hit)) or along >= 0.30 or cross >= 0.45)
        ):
            raise ValueError(f"Different survey for {key}")
        records.append(
            [h, round(along, 3), round(cross, 3), hit, block, LAYERS[layer], clear]
        )
    if len(records) != len(rows):
        raise ValueError("Incomplete diagnostic")
    return records


def main(previous=HERE.parent / "v89/alertes.csv", current=HERE / "alertes.csv"):
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("pbf")
    cli.add_argument("before")
    cli.add_argument("after")
    cli.add_argument("csv", type=Path)
    opt = cli.parse_args()
    old = keys(previous)
    new = keys(current)
    keep = old.keys() | new.keys()
    rows = sorted(
        (r for r in sample(opt.pbf) if (r[2], round(r[4], 2), round(r[5], 2)) in keep),
        key=lambda r: (r[0], r[1], r[2], r[4], r[5]),
    )
    if len(rows) != len(keep):
        raise ValueError("OSM stations changed")
    before = run(opt.before, rows, old)
    after = run(opt.after, rows, new)
    print("Contacts", Counter(r[5] for r in before), Counter(r[5] for r in after))
    cols = ["sol", "axe_2m", "travers_2m", "contact", "bloc", "nature", "decalage_m"]
    with opt.csv.open("w", encoding="utf-8", newline="") as stream:
        w = csv.writer(stream, lineterminator="\n")
        w.writerow(
            ["arr", "rue", "osm", "x", "z", "signal"]
            + [f"{s}_{t}" for t in ("avant", "apres") for s in cols]
        )
        for (arr, name, osm, _, x, z, *_), a, b in zip(
            rows, before, after, strict=True
        ):
            key = osm, round(x, 2), round(z, 2)
            result = (
                "apparu" if key not in old else "maintenu" if key in new else "levé"
            )
            w.writerow([arr, name, *key, result, *a, *b])


if __name__ == "__main__":
    main()
