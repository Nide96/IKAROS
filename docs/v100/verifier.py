"""Rejouer les sondes du v99 sur le calque commun et contrôler le registre comparatif."""

import csv
import subprocess
import sys
import tempfile
from pathlib import Path

here = Path(__file__).resolve().parent
sys.path[:0] = [str(here.parent / "v88"), str(here.parent / "v90")]
import controle
import releve


def main(work, pbf):
    # Garder les mêmes groupes de limites, car les voies frontières sont exclues par groupe.
    stations = []
    for group in [releve.DISTRICTS, {20873: 5}, {9521: 7}, {9537: 9}]:
        releve.DISTRICTS = group
        stations.extend(releve.sample(pbf))
    if len(stations) != 107066:
        raise ValueError("Échantillon OSM différent du relevé initial")
    releve.sample = lambda _: stations
    for v in (88, 90):
        src = (
            (here.parent / f"v{v}/sonde.cpp")
            .read_text()
            .replace(
                "Bounds area{{1450, -50, -3650}, {6500, 150, 500}};",
                "Bounds area{{-700, -50, -3800}, {6700, 150, 2800}};",
            )
        )
        subprocess.run(
            [
                "c++",
                "-x",
                "c++",
                "-",
                "-O1",
                "-std=c++20",
                "-DNDEBUG",
                "-Isrc",
                "-o",
                work / f"new{v}",
                "-lglm",
                "-lz",
                "-lSDL3",
            ],
            input=src,
            text=True,
            check=True,
        )
    check(work, stations)


def check(work, stations):
    releve.sample = lambda _: stations
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "registre.csv"
        releve.main(None, work / "new88", path)
        if path.read_bytes() != (here / "registre.csv").read_bytes():
            raise ValueError("Modification du registre courant")
    baseline = controle.keys(here.parent / "v99/registre.csv")
    alerts = controle.keys(here / "registre.csv")
    if not alerts.keys() <= baseline.keys():
        raise ValueError("Nouveau signal")
    subset = sorted(
        (r for r in stations if (r[2], round(r[4], 2), round(r[5], 2)) in baseline),
        key=lambda r: (r[0], r[1], r[2], r[4], r[5]),
    )
    with (here / "bilan.csv").open() as f:
        saved = list(csv.DictReader(f))
    if len(saved) != len(baseline):
        raise ValueError("Bilan incomplet")
    actual = controle.run(work / "new90", subset, alerts)
    for row, diag, line in zip(subset, actual, saved, strict=True):
        key = (row[2], round(row[4], 2), round(row[5], 2))
        if key != (int(line["osm"]), float(line["x"]), float(line["z"])):
            raise ValueError(key)
        if (key in alerts) != (line["signal"] == "maintenu"):
            raise ValueError(key)
        if baseline[key] != int(line["contact_avant"]):
            raise ValueError(key)
        if list(map(str, diag)) != list(line.values())[-7:]:
            raise ValueError((key, diag))
    print(len(saved), "points contrôlés,", len(alerts), "signaux maintenus")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as folder:
        main(Path(folder), sys.argv[1])
