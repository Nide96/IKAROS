"""Remove asphalt on pedestrian paths leading to the new stone thresholds."""

import argparse
from itertools import pairwise
from math import ceil, dist
from pathlib import Path

if __package__:
    from .paris_seuils89 import repair as thresholds
else:
    from paris_seuils89 import repair as thresholds

# First and last points are kept on the pedestrian side of the kerb.
PATHS = [
    (
        2.43,
        [
            (3925.86, -462.02),
            (3924.88, -457.27),
            (3923.01, -448.24),
            (3918.33, -424.51),
        ],
    ),
    (
        2.40,
        [(4153.57, -745.36), (4130.9, -746.83), (4110.78, -748.08), (4099.12, -747.64)],
    ),
    (
        2.42,
        [(4206.45, -305.38), (4213.2, -337.1), (4216.12, -353.48), (4219.28, -371.21)],
    ),
    (
        2.35,
        [
            (4027.95, -510.73),
            (4045.02, -504.42),
            (4054.09, -500.15),
            (4069.87, -492.83),
        ],
    ),
]


def strokes():
    for half, path in PATHS:
        for a, b in pairwise(path):
            length = dist(a, b)
            dx, dz = (b[0] - a[0]) / length, (b[1] - a[1]) / length
            n = ceil(length / 7)
            for i in range(n):
                u = i * length / n
                yield (
                    a[0] + u * dx,
                    a[1] + u * dz,
                    dx,
                    dz,
                    length / n + 0.7,
                    0.0,
                    -half,
                    half,
                )


def repair(data):
    return thresholds(data, strokes(), 0.7)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path)
    cli.add_argument("--out", required=True, type=Path)
    args = cli.parse_args()
    patched = repair(args.source.read_bytes())
    if repair(patched) != patched:
        raise ValueError("Non-idempotent patch")
    args.out.write_bytes(patched)
