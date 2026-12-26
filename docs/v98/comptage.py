"""Comparer la sonde après travaux avec le relevé initial conservé du 5e."""

import csv
import subprocess
import sys
import tempfile
from collections import Counter
from pathlib import Path

here = Path(__file__).resolve().parent
before = here.parent / "v97"
sys.path.insert(0, str(before))
from verifier import build, diagnostic, releve


def compare(stations, terrain, contact, axes):
    with tempfile.TemporaryDirectory() as work:
        current = Path(work) / "courant.csv"
        releve.DISTRICTS = {20873: 5}
        releve.sample = lambda _: stations
        releve.main(None, terrain, current)
        previous = before / "alertes-5.csv"
        alerts = diagnostic.keys(current)
        with previous.open() as f:
            old = {
                (int(r["osm"]), float(r["x"]), float(r["z"])): r
                for r in csv.DictReader(f)
            }
        keys = old.keys() | alerts.keys()

        def key(r):
            return r[2], round(r[4], 2), round(r[5], 2)

        selection = sorted(
            (r for r in stations if key(r) in keys),
            key=lambda r: (r[1], r[2], r[4], r[5]),
        )
        assert len(selection) == len(keys)
        records = diagnostic.run(contact, selection, alerts)
        counts = Counter()
        with (here / "bilan.csv").open("w", newline="") as f:
            out = csv.writer(f, lineterminator="\n")
            cols = [
                "sol",
                "axe_2m",
                "travers_2m",
                "contact",
                "bloc",
                "contact_type",
                "premier_ecart_libre_m",
            ]
            out.writerow(
                ["rue", "osm", "x", "z", "signal"]
                + [f"{c}_{when}" for when in ("avant", "apres") for c in cols]
            )
            for s, record in zip(selection, records, strict=True):
                k = key(s)
                status = (
                    "nouveau" if k not in old else "maintenu" if k in alerts else "levé"
                )
                counts[status] += 1
                out.writerow(
                    [
                        s[1],
                        *k,
                        status,
                        *[old.get(k, {}).get(col, "") for col in cols],
                        *record,
                    ]
                )
        print(counts)
        lines = subprocess.check_output(
            [axes], text=True, input=(before / "axes.txt").read_text()
        ).splitlines()
        (here / "profils.txt").write_text(
            "".join(line + "\n" for line in lines if not line.startswith("Paris"))
        )


if __name__ == "__main__":
    releve.DISTRICTS = {20873: 5}
    with tempfile.TemporaryDirectory() as work:
        w = Path(work)
        build(here.parent / "v88/sonde.cpp", w / "terrain")
        build(here.parent / "v90/sonde.cpp", w / "contacts")
        build(before / "traverse.cpp", w / "axes")
        compare(
            list(releve.sample(sys.argv[1])), w / "terrain", w / "contacts", w / "axes"
        )
