"""Repasser les sondes historiques dans les sept arrondissements sur la même carte."""

import subprocess
import sys
import tempfile
from pathlib import Path

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / "v88"))
import releve

with tempfile.TemporaryDirectory() as d:
    probe = Path(d) / "sonde"
    src = (here.parent / "v88/sonde.cpp").read_text()
    src = src.replace(
        "Bounds area{{1450, -50, -3650}, {6500, 150, 500}};",
        "Bounds area{{-700, -50, -3800}, {6700, 150, 2800}};",
    )
    subprocess.run(
        [
            "c++",
            "-x",
            "c++",
            "-",
            "-O2",
            "-std=c++20",
            "-DNDEBUG",
            "-Isrc",
            "-o",
            probe,
            "-lglm",
            "-lz",
            "-lSDL3",
        ],
        input=src,
        text=True,
        check=True,
    )
    # Conserver les limites de chaque campagne. Le lecteur OSM exclut les voies frontières.
    rows = []
    for group in [releve.DISTRICTS, {20873: 5}, {9521: 7}, {9537: 9}]:
        releve.DISTRICTS = group
        rows.extend(releve.sample(sys.argv[1]))
    releve.sample = lambda _: rows
    releve.main(None, probe, here / "registre.csv")
