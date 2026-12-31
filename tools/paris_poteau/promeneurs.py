"""Generate XVIII pedestrian strips from packed ground under both feet."""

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
    ("Poteau bas", 3979.72843, -3973.49032, 3939.78093, -4006.77991, 0.61, 10),
    ("Poteau", 3954.72043, -3983.44517, 3914.90719, -4016.89522, 0.89, 10),
    ("Duhesme", 3896.21833, -4014.75438, 3902.79541, -4021.74738, 0.86, 3),
    ("Hermel", 3993.13092, -3633.34849, 3989.89137, -3615.64241, 0.52, 3),
    ("Cenis", 3936.75702, -3653.80105, 3930.05453, -3640.38178, 0.52, 3),
    ("Cenis", 3934.98374, -3669.72110, 3923.27673, -3646.28211, 0.89, 5),
    ("Marcadet", 3619.28463, -3803.39388, 3630.15293, -3801.69685, 0.89, 3),
    ("Marcadet", 3637.06863, -3805.47516, 3649.51778, -3803.53130, 0.89, 3),
    ("Marcadet", 3603.43073, -3797.46880, 3651.44889, -3789.97103, 0.77, 9),
    ("Damrémont", 3325.91782, -3805.82201, 3308.60490, -3760.41031, 0.86, 9),
    ("Damrémont", 3322.06336, -3820.13401, 3313.44252, -3797.52159, 0.52, 5),
    ("Damrémont", 3302.79173, -3771.83034, 3291.96224, -3743.42467, 0.86, 6),
    ("Lamarck", 3547.23369, -3669.16367, 3584.46070, -3661.14889, 0.86, 7),
    ("Lamarck", 3545.50782, -3661.14735, 3575.22686, -3654.74900, 0.52, 6),
    ("Lamarck", 3578.15966, -3654.11759, 3597.90717, -3649.86605, 0.52, 4),
    ("Clignancourt", 4324.03654, -3719.15809, 4327.24321, -3741.52944, 0.89, 4),
    ("Clignancourt", 4327.31682, -3747.68124, 4330.40997, -3769.26068, 0.61, 4),
    ("Clignancourt", 4332.35898, -3718.72283, 4339.59527, -3769.20685, 0.77, 10),
    ("Simart", 4256.41089, -3786.65783, 4290.08861, -3747.03698, 0.89, 10),
    ("Simart", 4247.43296, -3784.25010, 4281.11068, -3744.62925, 0.52, 10),
    ("Ornano", 4313.51650, -4034.43510, 4338.17708, -3988.65458, 0.77, 10),
    ("Ornano", 4311.24072, -3993.11354, 4326.32160, -3965.11699, 0.77, 6),
    ("Ornano", 4293.24324, -4026.52452, 4299.59808, -4014.72723, 0.77, 3),
    ("Ruisseau", 3722.38876, -4013.35042, 3724.03491, -4023.41670, 0.77, 3),
    ("Ruisseau", 3729.62906, -4011.15312, 3732.79225, -4030.49618, 0.89, 4),
    ("Cloÿs", 3553.88278, -3994.54518, 3544.35566, -3998.71578, 0.52, 3),
    ("Cloÿs", 3524.45453, -4009.61097, 3510.16385, -4015.86688, 0.52, 3),
    ("Cloÿs", 3523.01354, -4018.53810, 3509.27250, -4024.55339, 0.52, 3),
    ("Cloÿs", 3543.51031, -4008.25546, 3534.34961, -4012.26566, 0.52, 3),
    ("Nord", 4488.91671, -3976.19895, 4501.95007, -3972.31419, 0.86, 3),
    ("Francœur", 3701.96693, -3770.53153, 3684.61542, -3781.63492, 0.77, 4),
    ("Francœur", 3721.14326, -3759.09139, 3708.53518, -3767.15949, 0.52, 3),
    ("Francœur", 3728.02220, -3763.47497, 3708.14378, -3776.19536, 0.89, 4),
    ("Ramey", 4109.94751, -3721.25825, 4128.57898, -3675.72246, 0.89, 9),
    ("Ramey", 4099.34687, -3724.19244, 4119.03868, -3676.06518, 0.61, 10),
]


def generate(probe, folder, output):
    # XI packs the same seven lateral levels used by cadet_walks::ground.
    # Restrict its collision test to the underlying *new* furnishings.
    def furniture(_):
        yield from load(ROOT / "poteau.ikh")

    full_survey = walks.survey

    def relative_heights(exe, points):
        data = full_survey(exe, points)
        data[:, 2] -= 46.0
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
            "Pavement heights in millimetres relative to 46 m.",
        )
        .replace("paris_onze_axes/walks.py", "paris_poteau/promeneurs.py")
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe", type=Path)
    parser.add_argument("folder", type=Path)
    parser.add_argument(
        "--output", type=Path, default=APP.parent / "axes/poteau_walks.inc"
    )
    args = parser.parse_args()
    generate(args.probe, args.folder, args.output)
