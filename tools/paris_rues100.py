"""Construire les quatre lots indépendants du relevé v99 dans un seul calque."""

import argparse
import re
from pathlib import Path

from paris_halles import ROOT, Overlay


def current():
    names = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, names[: names.index("sept.ikh") + 1])
    if patch.base != 54302:
        raise ValueError("Fond de carte incompatible")
    return patch


def build(out):
    import paris_centre100
    import paris_nord100
    import paris_quais100
    import paris_rive100

    patch = current()
    for module in (paris_quais100, paris_rive100, paris_centre100, paris_nord100):
        previous = set(patch.records)
        module.apply(patch)
        print(module.__name__, sorted(set(patch.records) - previous))
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
