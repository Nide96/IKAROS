"""Generate XII pedestrian strips from packed ground under both feet."""

import argparse
from pathlib import Path
from unittest.mock import patch

# isort: split
from sector import APP, ROOT

# isort: split
import walks
from verify import load

# Hand-selected endpoints including the turning circles. Reserve 0.50 m from
# any detail above shoe height and check against the actual game collisions.
ROUTES = [
    ("Cadrans", 6102.32500, 1264.26620, 6058.44129, 1271.01753, 0.83, 9),
    ("Daumesnil", 6541.63343, 1310.34820, 6561.45675, 1325.25042, 0.77, 5),
    ("Daumesnil", 6510.28771, 1315.43309, 6546.73704, 1342.83394, 0.92, 9),
    ("Daumesnil", 6554.89074, 1348.46308, 6582.86720, 1369.49443, 0.83, 7),
    ("Lyon", 5984.07403, 1099.85586, 5980.74553, 1087.91094, 0.92, 3),
    ("Lyon", 6004.69088, 1103.43301, 5990.73264, 1053.34142, 0.83, 11),
    ("Ledru-Rollin", 6202.97572, 820.48728, 6216.82380, 801.43911, 0.83, 6),
    ("Ledru-Rollin", 6202.45069, 845.01781, 6228.67678, 808.94356, 0.61, 9),
    ("Bercy", 5788.99007, 1115.99053, 5803.36141, 1131.77936, 0.83, 5),
    ("Bercy", 5782.70411, 1121.71214, 5808.01382, 1149.51823, 0.92, 8),
    ("Diderot", 6272.84480, 1260.55013, 6221.64214, 1269.62139, 0.92, 11),
    ("Diderot", 6268.81507, 1237.80434, 6217.61241, 1246.87559, 0.92, 11),
    ("Charenton", 6739.39469, 1367.96513, 6694.79227, 1351.92191, 0.61, 10),
    ("Crozatier", 6806.09377, 1339.50624, 6802.21006, 1332.05797, 0.61, 3),
    ("Crozatier", 6802.93213, 1311.38145, 6794.97976, 1296.13023, 0.83, 4),
    ("Reuilly", 7312.06005, 1402.48265, 7330.29575, 1425.79830, 0.92, 6),
    ("Reuilly", 7294.98564, 1399.96777, 7312.60527, 1422.49572, 0.92, 6),
    ("Montgallet", 7057.07158, 1610.26777, 7088.59495, 1588.69191, 0.92, 8),
    ("Montgallet", 7091.33519, 1598.44966, 7098.43207, 1593.59227, 0.61, 3),
    ("d'Aligre", 6495.79785, 876.75461, 6487.32817, 891.95410, 0.52, 4),
    ("d'Aligre", 6501.10205, 853.26598, 6475.79036, 898.68975, 0.92, 11),
    ("Traversière", 6163.93336, 997.07251, 6188.41150, 951.19418, 0.92, 11),
    ("Cotte", 6474.04394, 792.66415, 6492.13938, 754.31946, 0.52, 9),
    ("Érard", 7077.53689, 1199.85877, 7114.43589, 1164.65275, 0.83, 11),
    ("Parrot", 6086.04709, 1171.72712, 6035.25617, 1182.87533, 0.92, 11),
    ("Parvis", 6062.08650, 1390.68586, 6095.49650, 1350.83826, 0.92, 11),
    ("Beauvau", 6454.68401, 954.66254, 6475.54587, 915.46888, 0.86, 9),
]


def generate(probe, folder, output):
    # XI packs the same seven lateral levels used by cadet_walks::ground.
    # Restrict its collision test to the underlying *new* furnishings.
    def furniture(_):
        yield from load(ROOT / "daumesnil.ikh")

    with (
        patch.object(walks, "ROUTES", ROUTES),
        patch.object(walks, "load", furniture),
        patch.object(walks, "ROOT", ROOT.parents[1]),
    ):
        walks.generate(probe.resolve(), folder, output)
    output.write_text(
        output.read_text().replace(
            "paris_onze_axes/walks.py", "paris_douze_axes/promeneurs.py"
        )
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe", type=Path)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--output", type=Path, default=APP / "src/douze_walks.inc")
    args = parser.parse_args()
    generate(args.probe, args.folder, args.output)
