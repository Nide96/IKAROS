"""Rebuild IKAROS boulevard Ornano after placing the northern ground tiles."""

import argparse
import os
from pathlib import Path

from paris_architecture import ROOT
from paris_halles import Overlay, nearby
from paris_onze_eglises.build import check
from paris_ornano.gates import GATES, open_stairs
from paris_ornano.metro import entrance
from paris_ornano.ney import models
from paris_vingt_gambetta.build import verify


def build(base=None):
    source = Path(os.environ.get("IKAROS_RESOURCES", ROOT.parents[1])) / "assets/paris"
    patch = Overlay(source)
    if base:
        assert base >= patch.base
        patch.base = patch.next = base
    for i, k, d, s, b, q in nearby(
        source, (4250, -4095, 4290, -4080), include_relief=False
    ):
        if i == 49:
            assert k == 0 and len(q) == 478
            patch.replace(i, len(q), s, k, d, open_stairs(q))
    assert set(patch.records) == {49}
    for model in (*map(entrance, range(len(GATES))), *models()):
        verify(model)
        patch.add(model)
    return patch


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--base", type=int)
    parser.add_argument("--output", type=Path, default=ROOT / "ornano.ikh")
    args = parser.parse_args()
    layer = build(args.base)
    if args.check:
        check(layer, args.output)
    else:
        layer.save(args.output)
