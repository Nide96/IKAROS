"""Rebuild the Mégisserie and Charlemagne patches from the published survey.

Run after passages.ikh. A patch includes the exact sizes and triangle counts
of the preceding ground and accessory blocks that it uses.
"""

import argparse
import json
import re
from pathlib import Path

import paris_charlemagne
import paris_megisserie
from paris_halles import ROOT, Overlay
from paris_rivedroite_survey import DATA, TILES


def build(root, readings, output):
    if readings["tiles"] != TILES or any(
        p["n"] < 12
        for section in ("shops", "wall", "court")
        for p in readings[section].values()
    ):
        raise ValueError("Missing or incompatible IGN HD survey")
    header = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([a-z]+\.ikh)"', header.split("districtFiles{")[1].split("};")[0]
    )
    previous = order[: order.index("megisserie.ikh")]
    if previous[-1] != "passages.ikh" or order[len(previous) : len(previous) + 2] != [
        "megisserie.ikh",
        "charlemagne.ikh",
    ]:
        raise ValueError("Unexpected right-bank layer order")
    for name, module in (
        ("megisserie", paris_megisserie),
        ("charlemagne", paris_charlemagne),
    ):
        patch = Overlay(root, after=previous)
        module.build(root, patch, readings)
        path = output / (name + ".ikh")
        patch.save(path)
        previous.append(path.resolve())


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--survey", type=Path, default=DATA)
    cli.add_argument("--out", type=Path)
    opt = cli.parse_args()
    build(opt.source, json.loads(opt.survey.read_text()), opt.out or opt.source)
