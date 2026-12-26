"""Remove the spurious carriageway under the Caire arcades and on the six footways."""

import argparse
from math import dist, ceil
from pathlib import Path

if __package__:
    from .paris_seuils89 import repair as thresholds
    from .paris_caire_survey import ROUTES
else:
    from paris_seuils89 import repair as thresholds
    from paris_caire_survey import ROUTES

# Kerb stations fitted on each side of the door. The oblique kerb at
# Alexandrie changes depth quite sharply from one side to the other.
DOORS = (
    (4330.09, -1213.54, -0.924, 0.383, 1.31, -0.17, -2.36, 2.38),
    (4406.04, -1244.98, 0.924, -0.383, 3.54, 0.34, -2.41, 2.40),
    (4405.92, -1182.58, -0.36, 0.933, 4.62, -0.09, -2.34, 2.46),
    (4353.95, -1202.21, -0.355, 0.935, 3.61, 0.01, -2.50, 2.48),
    (4506.94, -1144.51, -0.34, 0.94, 3.22, 0.04, -2.54, 2.46),
    (4531.16, -1158.12, 0.965, 0.264, 4.14, 0.11, -2.38, 2.51),
)


def strokes():

    for a, b, *_ in ROUTES.values():
        length = dist(a, b)
        n = ceil(length / 7)
        dx, dz = (b[0] - a[0]) / length, (b[1] - a[1]) / length
        for i in range(n):
            t = i * length / n
            yield a[0] + t * dx, a[1] + t * dz, dx, dz, length / n + 0.7, 0, -1.92, 1.92


def repair(data):
    return thresholds(thresholds(data, strokes(), 0.85), DOORS, 2.1)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path)
    cli.add_argument("--out", required=True, type=Path)
    opt = cli.parse_args()
    patched = repair(opt.source.read_bytes())
    if repair(patched) != patched:
        raise ValueError("Non-idempotent patch")
    opt.out.write_bytes(patched)
