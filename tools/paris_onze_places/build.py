"""Generate blum.ikh from the 0.68 stack. Run from IKAROS root, PYTHONPATH=tools."""

import argparse
import re
from pathlib import Path

import mairie
import numpy as np
import shapely as sh
from metro import CHARONNE, VOLTAIRE, stair
from mobilier import forecourt, island, signals
from paris_architecture import ROOT
from paris_halles import Overlay
from paris_halles_mesh import Mesh
from sol import Sol, crossings

# Eleven OSM crossings in the local frame. Each entry holds the survey
# origin, crossing direction, half width and usable carriageway spans (m).
# Projected onto the IGN kerb mask across the *full* stripe width. Angled
# approaches at Charonne and both halves opposite the mairie are aligned
# with the packed street rather than extrapolated from the OSM sidewalk.
MAIRIE = (6567.816, -96.718)
ACROSS = (0.663302, -0.748352)
BLUM = [
    ((6659.31, -58.72), (2.52, 13.50), 1.70, ((1.25, 12.67),)),
    ((6638.82, -23.78), (17.66, -7.56), 1.65, ((0.58, 13.32), (13.99, 18.48))),
    ((6603.37, -37.19), (10.43, 8.21), 1.70, ((1.18, 12.25),)),
    ((6599.47, -56.87), (8.81, -16.85), 1.70, ((0.96, 4.82), (7.56, 17.82))),
    ((6625.18, -81.39), (13.74, -0.37), 1.70, ((1.02, 12.25),)),
    (MAIRIE, ACROSS, 1.70, ((-7.88, -3.47), (-1.5, 4.90))),
    (MAIRIE, ACROSS, 1.70, ((5.9, 10.26),)),
]
CHAR = [
    ((6986.525, 300.00), (-0.364041, -0.931383), 1.43, ((-2.94, 3.48),)),
    ((7011.02, 291.075), (0.329029, 0.944320), 1.43, ((-2.27, 2.13),)),
    # Both transverse crossings over Voltaire. Leave the two narrow
    # refuges free, shifting the NW approach 1.45 m clear of the trunks.
    (
        (7007.00, 303.555),
        (-0.670, 0.742361),
        1.70,
        ((-8.67, -4.15), (-2.97, 3.59), (4.72, 9.24)),
    ),
    (
        (6987.38, 285.944),
        (-0.670, 0.742361),
        1.70,
        ((-9.06, -4.56), (-3.19, 3.34), (4.54, 9.06)),
    ),
]


def previous():
    txt = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        txt[
            txt.index("districtFiles") : txt.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    return Overlay(ROOT, names[: names.index("lointain.ikh") + 1])


def clear_mairie(patch):
    i = 50727
    assert patch.structures[i][0].name == "toits.ikh"
    old = patch.building(i)
    p = (old["p"][:, :, ::2] - mairie.FRONT) @ mairie.R.T
    envelope = sh.Polygon(
        [(-14.6, 0.8), (14.6, 0.8), (25, -55.65), (-25, -55.65)]
    ).buffer(0.45)
    chosen = sh.contains_xy(envelope, *p.mean(axis=1).T)
    corners = sh.contains_xy(envelope, *p.transpose(2, 0, 1))
    # No neighbouring wall or roof shares the replacement perimeter.
    assert chosen.sum() == 90 and np.array_equal(corners.any(axis=1), chosen)
    assert np.array_equal(corners.all(axis=1), chosen)
    assert set(np.unique(old[chosen]["id"])) == {10, 15}
    patch.rebuild_structure(i, old[~chosen])


def build(patch):
    clear_mairie(patch)
    sol = Sol(patch)
    patch.add(mairie.build())
    for name, pairs, portals in (
        ("VOLTAIRE", BLUM, VOLTAIRE),
        ("CHARONNE", CHAR, CHARONNE),
    ):
        g = Mesh(lambda p: p)
        crossings(g, sol, pairs)
        if name == "VOLTAIRE":
            forecourt(g, sol)
            island(g, sol, patch)
            signals(
                g,
                sol,
                [
                    (6664.61, -43.77, 1.36),
                    (6661.14, -62.51, -1.76),
                    (6638.87, -21.12, -0.41),
                    (6602.68, -40.88, 1.21),
                    (6596.79, -57.15, -1.11),
                    (6622.65, -83.79, 3.08),
                ],
            )
        else:
            signals(
                g,
                sol,
                [
                    (6978.12, 295.74, 1.21),
                    (7001.17, 284.96, 2.30),
                    (7017.34, 299.54, -1.88),
                    (6993.57, 305.51, -0.82),
                ],
            )
        for i, spec in enumerate(portals):
            stair(g, spec, sol, name, i != 1)
        patch.add(g)
    sol.finish()
    print("changed IDs", sorted(key for key in patch.records if key < patch.base))
    return patch


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--check",
        action="store_true",
        help="Compare against the assembled archive without writing to disk.",
    )
    parser.add_argument("--output", type=Path, default=ROOT / "blum.ikh")
    args = parser.parse_args()
    layer = build(previous())
    if args.check:
        from verify import check

        check(layer, args.output)
    else:
        layer.save(args.output)
