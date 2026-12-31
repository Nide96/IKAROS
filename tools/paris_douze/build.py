"""Rebuild Paris-Lyon and the church on Ledru-Rollin against the XI archive."""

from pathlib import Path
import argparse
import re
import numpy as np
from paris_architecture import ROOT
from paris_halles import Overlay
from paris_onze_eglises.build import components, check
from paris_douze.halle import hall


def build():
    meta = (ROOT.parents[1] / "src/metro.hpp").read_text()
    layers = re.findall(
        r'"([^"]+\.ikh)"',
        meta[
            meta.index("districtFiles") : meta.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    patch = Overlay(ROOT, layers[: layers.index("voltaire.ikh") + 1])
    # Full buildings misidentified as residential blocks. Keep adjacent
    # hotels, offices, and the south and east wings byte-for-byte unchanged.
    for index, slots, count in (
        (50668, (1,), 570),
        (50669, (7, 9), 20),
        (50692, (0, 1, 2, 4), 59),
        (50693, (0, 3, 4, 5, 6, 7, 8, 9), 135),
        (50664, (4,), 28),
    ):
        q = patch.building(index)
        mask = np.isin(components(q), slots)
        assert mask.sum() == count, (index, mask.sum())
        patch.rebuild_structure(index, q[~mask])
    from paris_douze.antoine import church

    patch.add(hall())

    patch.add(church())
    return patch


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    layer = build()
    output = ROOT / "bercy.ikh"
    if args.check:
        check(layer, output)
    else:
        layer.save(output)
