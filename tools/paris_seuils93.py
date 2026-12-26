"""Rejoindre les trottoirs et les seuils des quatre chantiers après garesnouveau."""

import argparse
from math import ceil, dist
from pathlib import Path

if __package__:
    from . import (
        paris_seuils_halles93,
        paris_seuils_jacobins93,
        paris_seuils_prado93,
        paris_seuils_vincent93,
    )
    from .paris_seuils89 import repair as thresholds
else:
    import paris_seuils_halles93
    import paris_seuils_jacobins93
    import paris_seuils_prado93
    import paris_seuils_vincent93
    from paris_seuils89 import repair as thresholds


def strokes():
    for a, b, w in [
        ((3658.67, -653.74), (3729.65, -614.96), 2.88),
        ((3659.45, -660.48), (3703.05, -692.68), 2.56),
        ((3659.45, -660.48), (3647.19, -655.22), 2.62),
        ((3433.41, -886.97), (3450.18, -881.18), 2.54),
        ((3570.7, -980.37), (3577.94, -1000.33), 3.0),
        ((3409.15, -696.24), (3428.79, -689.61), 2.35),
        ((3428.79, -689.61), (3419.27, -663.51), 3.03),
    ]:
        length = dist(a, b)
        n = ceil(length / 7)
        dx, dz = (b[0] - a[0]) / length, (b[1] - a[1]) / length
        for i in range(n):
            t = i * length / n
            yield a[0] + t * dx, a[1] + t * dz, dx, dz, length / n + 0.3, 0, -w, w


def repair(data):
    data = thresholds(
        thresholds(data, strokes(), 0.87),
        [
            (3658.67, -653.74, -0.878, -0.48, 5.25, -0.28, -2.67, 2.8),
            (3729.65, -614.96, 0.878, 0.48, 4.31, -0.45, -2.54, 2.94),
            (3433.41, -886.97, -0.945, -0.33, 2.15, 0, -2.63, 2.48),
        ],
        1.8,
    )
    for sector in (
        paris_seuils_jacobins93,
        paris_seuils_prado93,
        paris_seuils_halles93,
        paris_seuils_vincent93,
    ):
        data = sector.repair(data)
    return data


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path)
    cli.add_argument("--out", type=Path, required=True)
    opt = cli.parse_args()
    patched = repair(opt.source.read_bytes())
    if repair(patched) != patched:
        raise ValueError("Non-idempotent patch")
    opt.out.write_bytes(patched)
