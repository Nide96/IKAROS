"""Rebuild Jules Joffrin after menilmontant.ikh. See README.md."""

import argparse
import re

import numpy as np
from paris_architecture import ROOT
from paris_est68.trees import GroundQuery
from paris_halles import Overlay, nearby
from paris_joffrin.hall import mairie
from paris_joffrin.place import carousel, flowers, street
from paris_joffrin.station import entrance, open_stairs
from paris_onze_eglises.build import check, components
from paris_vingt_gambetta.build import verify


def build(base=None):
    text = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        text[
            text.index("districtFiles") : text.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    patch = Overlay(ROOT, names[: names.index("menilmontant.ikh") + 1])
    if base:
        assert base >= patch.base
        patch.base = patch.next = base
    ground = None
    for i, l, d, s, b, q in nearby(ROOT, (4001, -3966, 4068, -3880)):
        if i == 111:
            assert l == 0 and len(q) == 530
            ground = GroundQuery([q])
            patch.replace(i, len(q), s, l, d, open_stairs(q))
        if i == 6947:
            # One chimney left from the west wing of the original town hall.
            assert l == 2 and len(q) == 130
            keep = components(q) != 3
            assert keep.sum() == 118
            patch.replace(i, len(q), s, l, d, q[keep])
        if i == 14085:
            # South section of the church shares this sector with the town hall.
            assert l == 1 and len(q) == 2920
            labels = components(q)
            assert (labels == 11).sum() == 1474 and (labels == 17).sum() == 77
            patch.replace(i, len(q), s, l, d, q[~np.isin(labels, (11, 17))])
    assert set(patch.records) == {111, 6947, 14085}
    for model in (
        mairie(),
        entrance(0),
        entrance(1),
        carousel(),
        street(ground),
        flowers(ground),
    ):
        verify(model)
        patch.add(model)
    return patch


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--base", type=int)
    args = parser.parse_args()
    layer = build(args.base)
    output = ROOT / "joffrin.ikh"
    if args.check:
        check(layer, output)
    else:
        layer.save(output)
