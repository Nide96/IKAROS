"""Rebuild the Champs-Élysées district on the distributed Paris map."""
import argparse
from pathlib import Path
import re

from paris_architecture import ROOT
from paris_champs_sol import Avenue, pave
from paris_champs_mobilier import arcades, entrance, fountain
from paris_champs_plan import world
from paris_industrial import Industrial
from paris_champs_tunnel import tunnel
from paris_champs_walks import walks
from paris_halles import Overlay


def reconstruct(source, output, tables):
    spec = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(r'"([\w-]+\.ikh)"', spec.split("districtFiles", 1)[1].split("};", 1)[0])
    patch = Overlay(source, order[: order.index("champs.ikh")])
    avenue = Avenue()
    floor = pave(source, patch, avenue)
    tunnel(patch, floor)
    g = Industrial(world)
    for n, basin in enumerate(avenue.data["basins"]):
        fountain(g, floor, basin, .42 + n * .754)
    patch.add(g)
    for stair in avenue.stairs:
        g = Industrial(world)
        entrance(g, floor, stair)
        patch.add(g)
    arcades(patch, avenue, floor, tables)
    walks(floor, tables.parent)
    patch.save(output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--out", type=Path, default=ROOT / "champs.ikh")
    cli.add_argument("--tables", type=Path, default=ROOT.parents[1] / "src/champs_tables.inc")
    cfg = cli.parse_args()
    reconstruct(cfg.source, cfg.out, cfg.tables)
