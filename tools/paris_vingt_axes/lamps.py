"""Generate ground light positions from the actual poles, one pool per standard."""

import csv
import sys

from paris_architecture import ROOT


def emit(items):
    positions = []
    with open(items, encoding="utf-8") as f:
        for record in csv.DictReader(f):
            if record["type"] == "street_lamp":
                positions.append(
                    (float(record["x"]), float(record["y"]) + 4.24, float(record["z"]))
                )
    assert len(positions) == 59
    target = ROOT.parents[1] / "src/gpu/vingt_lamps.inc"
    target.write_text(
        "// tools/paris_vingt_axes/lamps.py. Lamp posts © OpenStreetMap contributors, ODbL 1.0.\n"
        + "".join("    {{{:.3f}f, {:.3f}f, {:.3f}f}},\n".format(*p) for p in positions)
    )


if __name__ == "__main__":
    emit(sys.argv[1])
