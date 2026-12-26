"""Rejouer les stations du 9e avec les deux sondes v88 et v90."""

import sys
import tempfile
from pathlib import Path

here = Path(__file__).resolve().parent
sys.path[:0] = [str(here.parent / "v88"), str(here.parent / "v90")]
import controle
import releve

if __name__ == "__main__":
    osm, terrain, avant, apres = sys.argv[1:]
    releve.DISTRICTS = {9537: 9}
    with tempfile.TemporaryDirectory() as d:
        current = Path(d) / "actuel.csv"
        releve.main(osm, terrain, current)
        sys.argv = [sys.argv[0], osm, avant, apres, str(here / "bilan.csv")]
        controle.main(here.parent / "v95/alertes-9.csv", current)
