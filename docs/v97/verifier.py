"""Rejouer les sondes historiques dans le 5e et vérifier le registre local."""

import csv
import subprocess
import sys
import tempfile
from pathlib import Path

here = Path(__file__).resolve().parent
sys.path[:0] = [str(here.parent / "v88"), str(here.parent / "v90")]
import controle as diagnostic
import releve


def build(src, target):
    code = src.read_text()
    if src.name == "sonde.cpp":
        # La fenêtre d’origine couvre la rive droite. Le 5e s’étend au sud.
        old = "Bounds area{{1450, -50, -3650}, {6500, 150, 500}};"
        assert code.count(old) == 1
        code = code.replace(old, "Bounds area{{3200, -50, 100}, {5900, 150, 2600}};")
    subprocess.run(
        [
            "c++",
            "-std=c++20",
            "-O2",
            "-DNDEBUG",
            "-Isrc",
            "-x",
            "c++",
            "-",
            "-o",
            target,
            "-lglm",
            "-lz",
            "-lSDL3",
        ],
        text=True,
        input=code,
        check=True,
    )


def main(pbf):
    releve.DISTRICTS = {20873: 5}
    with tempfile.TemporaryDirectory() as work:
        work = Path(work)
        build(here.parent / "v88/sonde.cpp", work / "terrain")
        build(here.parent / "v90/sonde.cpp", work / "contact")
        build(here / "traverse.cpp", work / "axes")
        releve.main(pbf, work / "terrain", work / "stations.csv")
        with (work / "stations.csv").open() as f:
            current = list(csv.DictReader(f))
        with (here / "alertes-5.csv").open() as f:
            saved = list(csv.DictReader(f))
        assert current == [{k: r[k] for k in current[0]} for r in saved]
        alerts = diagnostic.keys(work / "stations.csv")
        rows = sorted(
            (
                r
                for r in releve.sample(pbf)
                if (r[2], round(r[4], 2), round(r[5], 2)) in alerts
            ),
            key=lambda r: (r[4] // 100, r[5] // 100),
        )
        records = diagnostic.run(work / "contact", rows, alerts)
        for ref, rec in zip(saved, records, strict=True):
            assert rec[4] == ref["bloc"]
            assert rec[5] == ref["contact_type"].replace("sol nu", "terrain")
            assert rec[6] == ref["premier_ecart_libre_m"]
        lines = subprocess.check_output(
            [work / "axes"], text=True, input=(here / "axes.txt").read_text()
        ).splitlines()
        assert [line for line in lines if not line.startswith("Paris")] == (
            here / "profils.txt"
        ).read_text().splitlines()
        print(len(saved), "stations signalées et profils identiques")


if __name__ == "__main__":
    main(sys.argv[1])
