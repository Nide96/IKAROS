"""Recreate the last, street-level Montmartre archive from fitted local data."""

import argparse
import re
from pathlib import Path

from paris_architecture import ROOT
from paris_belair import BEL_AIR, PARISH, Gardens, home, parcel, parish
from paris_funiculaire import Bed, line
from paris_halles import Overlay
from paris_industrial import Industrial
from paris_louise import Louise, square


def build(source, output):
    spec = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([\w-]+\.ikh)"', spec.split("districtFiles", 1)[1].split("};", 1)[0]
    )
    patch = Overlay(source, after=order[: order.index("montmartre.ikh")])
    if patch.base != 52391:
        raise ValueError("Unexpected Paris tile generation")
    lift = Bed()
    lift.cut_stations(patch, source)
    garden = Louise()
    lift.pack(source, patch, garden, Gardens())
    g = Industrial(lift.world)
    line(g)
    patch.add(g)
    g = Industrial(garden.world)
    square(g)
    patch.add(g)
    parcel(patch, source)
    for site, make in ((PARISH, parish), (BEL_AIR, home)):
        g = Industrial(site.world)
        make(g)
        patch.add(g)
    patch.save(output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=ROOT)
    parser.add_argument("output", type=Path)
    opt = parser.parse_args()
    if opt.output.exists():
        parser.error("Choose a new destination")
    build(opt.source, opt.output)
