"""Generate XX pedestrian strips from packed ground under both feet."""

import argparse
from pathlib import Path
from unittest.mock import patch

# isort: split
from sector import APP, ROOT, Site

# isort: split
import walks
from verify import load

# Hand-selected endpoints including the turning circles. Reserve 0.50 m from
# any detail above shoe height and check against the actual game collisions.
ROUTES = [
    ("Dénoyez", 6502.79254, -1626.05977, 6515.01935, -1589.65833, 0.52, 7),
    ("Dénoyez", 6493.58352, -1635.88913, 6497.91385, -1622.99696, 0.89, 3),
    ("Belleville", 6489.18233, -1672.45681, 6537.46312, -1691.76913, 0.89, 10),
    ("Belleville", 6454.16947, -1658.34396, 6480.53821, -1668.89146, 0.89, 5),
    ("Balthazar", 7009.69800, -850.23600, 7040.89800, -808.63600, 0.89, 10),
    ("Quartier Rouge", 7999.64735, 13.64223, 7953.13714, 36.89734, 0.89, 10),
    ("Quartier Rouge", 7978.51204, 12.69414, 7958.29798, 22.80116, 0.89, 4),
    ("Quartier Rouge", 7950.82952, 26.08818, 7925.42778, 38.78905, 0.89, 5),
    ("Boyer", 7521.79735, -1229.32543, 7508.11525, -1279.49315, 0.52, 10),
    ("Laverie", 7379.51899, -1270.07700, 7352.71341, -1260.69504, 0.89, 5),
    ("Pères", 8210.97063, 736.89610, 8223.27308, 778.72443, 0.89, 8),
    ("Pères", 8203.37753, 737.30524, 8216.18788, 780.86043, 0.52, 9),
    ("Gambetta", 7852.09276, -848.00677, 7862.67427, -847.38106, 0.52, 3),
    ("Gambetta", 7815.72036, -838.53728, 7865.23387, -835.60945, 0.52, 9),
    ("Ménilmontant", 6989.94718, -1137.75595, 7038.91047, -1155.26583, 0.77, 10),
    ("Ménilmontant", 6997.29713, -1130.50760, 7046.26042, -1148.01748, 0.89, 10),
    ("Couronnes", 7307.04276, -1692.42227, 7308.05598, -1708.39016, 0.89, 3),
    ("Couronnes", 7305.09545, -1661.73399, 7306.74195, -1687.68180, 0.89, 5),
    ("Couronnes", 7312.67680, -1667.51549, 7314.27263, -1692.66491, 0.77, 5),
    ("Bagnolet", 7850.58269, 60.07823, 7877.38435, 56.81162, 0.89, 5),
    ("Bagnolet", 7808.12252, 65.05184, 7843.26248, 60.76894, 0.52, 7),
    ("Bagnolet", 7820.17279, 75.06750, 7863.25399, 69.81672, 0.61, 8),
    ("Chine", 8024.30694, -1077.14972, 8001.20494, -1110.29272, 0.61, 8),
    ("Chine", 7994.08190, -1120.68657, 7977.27006, -1144.80548, 0.89, 6),
    ("Chine", 8035.19844, -1074.98986, 8007.52180, -1114.69582, 0.77, 9),
    ("Belleville", 6497.35449, -1526.25422, 6466.74452, -1568.29027, 0.89, 10),
    ("Lacroix", 7064.55474, -1250.43572, 7047.71278, -1285.16767, 0.77, 7),
    ("Sorbier", 7317.48203, -1243.98133, 7344.79448, -1199.73169, 0.52, 10),
    ("Vignoles", 7885.52287, 481.89195, 7909.36197, 471.51420, 0.52, 5),
    ("Réunion", 8173.07052, 233.94925, 8164.68464, 220.08862, 0.77, 3),
]


def generate(probe, folder, output):
    # XI packs the same seven lateral levels used by cadet_walks::ground.
    # Restrict its collision test to the underlying *new* furnishings.
    def furniture(_):
        yield from load(ROOT / "menilmontant.ikh")

    full_survey = walks.survey

    def relative_heights(exe, points):
        data = full_survey(exe, points)
        data[:, 2] -= 48.0
        assert abs(data[:, 2]).max() < 32.76
        return data

    with (
        patch.object(walks, "Site", Site),
        patch.object(walks, "survey", relative_heights),
        patch.object(walks, "ROUTES", ROUTES),
        patch.object(walks, "load", furniture),
        patch.object(walks, "ROOT", ROOT.parents[1]),
    ):
        walks.generate(probe.resolve(), folder, output)
    output.write_text(
        output.read_text()
        .replace(
            "Pavement heights in millimetres.",
            "Pavement heights in millimetres relative to 48 m.",
        )
        .replace("paris_onze_axes/walks.py", "paris_vingt_axes/promeneurs.py")
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe", type=Path)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--output", type=Path, default=APP / "src/vingt_walks.inc")
    args = parser.parse_args()
    generate(args.probe, args.folder, args.output)
