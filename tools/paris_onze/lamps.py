"""Generate ground light positions from the actual poles, one pool per standard."""

import csv
from pathlib import Path
import sys
import numpy as np
from paris_architecture import ROOT

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "paris_onze_places"))
from build import previous
from mairie import world
from sol import Sol


def emit(items):
    positions = []
    with open(items, encoding="utf-8") as f:
        for record in csv.DictReader(f):
            if record["type"] == "street_lamp":
                positions.append(
                    (float(record["x"]), float(record["y"]) + 4.24, float(record["z"]))
                )
    assert len(positions) == 241
    pavement = Sol(previous())
    for u, v in ((-9.17, 5.9), (9.17, 5.9), (-7.23, 21.38), (10.73, 23.77)):
        x, z = world(np.array([u, v]))
        positions.append((x, pavement.at(x, z) + 3.88, z))
    target = ROOT.parents[1] / "src/gpu/onze_lamps.inc"
    target.write_text(
        "// tools/paris_onze/lamps.py. Lamp posts © OpenStreetMap contributors, ODbL 1.0.\n"
        + "".join("    {%.3ff, %.3ff, %.3ff},\n" % p for p in positions)
    )


if __name__ == "__main__":
    emit(sys.argv[1])
