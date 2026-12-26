"""Rejoin pedestrian thresholds in the Sentier and near the Palais-Royal."""

import argparse
from itertools import pairwise
from math import ceil, dist
from pathlib import Path

if __package__:
    from .paris_seuils89 import repair as thresholds
else:
    from paris_seuils89 import repair as thresholds

# OpenStreetMap centre lines in local IKAROS coordinates. See docs/v92/sentier.md.
axes = {
    # Two footways at Palais-Royal. Clear the painted road under the
    # buildings, including the open stretch on the garden side.
    "Pavillons": ((3623.66, -1007.21), (3612.86, -1001.88), (3608.48, -999.75)),
    "Beaujolais": (
        (3484.94, -1032.33),
        (3492.16, -1029.56),
        (3494.89, -1029.89),
        (3498.06, -1028.85),
    ),
    "Montmartre": ((3981.42, -965.92), (4011.67, -986.63)),
    "Beaurepaire": (
        (4294.41, -920.28),
        (4296.34, -928.62),
        (4302.36, -954.59),
        (4291.45, -957.63),
        (4292.47, -960.96),
    ),
    "Impasse": ((4362.58, -948.26), (4439.36, -928.42), (4446.86, -926.23)),
    "Trinite": (
        (4476.74, -971.85),
        (4484.28, -969.03),
        (4505.79, -960.98),
        (4517.19, -961.2),
        (4534.62, -955.48),
        (4541.18, -953.27),
    ),
    "Greneta": ((4407.31, -904.8), (4426.35, -899.38), (4438.13, -896.04)),
    "Roi": (
        (4524.82, -1092.47),
        (4537.35, -1088.09),
        (4543.43, -1085.96),
        (4561.51, -1099.08),
        (4563.2, -1103.69),
    ),
    "Lemoine": (
        (4579.52, -1284.14),
        (4591.24, -1280.08),
        (4604.1, -1275.67),
        (4612.25, -1272.76),
        (4621.31, -1269.6),
        (4628.16, -1263.73),
        (4643.49, -1258.15),
        (4653.56, -1257.96),
        (4664.24, -1254.32),
        (4677.92, -1249.48),
    ),
    "Ponceau": ((4547.31, -1169.49), (4597.19, -1156.04), (4638.11, -1144.25)),
}

# Mouth of the porch, outward vector, depth of pavement, kerb slope, lateral bounds.
DOORS = (
    (3623.66, -1007.21, 0.89748, -0.44105, 2.85, 0.94, -2.35, 2.35),
    (3484.94, -1032.33, -0.93365, -0.3582, 1.94, -0.04, -2.35, 2.35),
    (4011.67, -986.63, 0.825, -0.565, 3.54, -0.4, -2.5, 2.4),
    (4294.41, -920.28, -0.225, 0.974, 1.42, -0.07, -2.5, 2.5),
    (4446.86, -926.23, 0.96, 0.28, 5, 0.06, -2.5, 2.5),
    (4476.74, -971.85, -0.937, -0.35, 3.9, 0, -2.5, 2.5),
    (4524.82, -1092.47, -0.944, -0.33, 3.7, -0.21, -2.5, 2.5),
    (4578.51, -1284.5, -0.945, -0.328, 2.18, 0, -2.42, 2.42),
    (4677.27, -1249.67, 0.942, 0.336, 8.36, 0, -2.5, 2.5),
    (4547.26, -1169.51, -0.965, -0.26, 3.17, 0.02, -2.5, 2.5),
    (4638.11, -1144.25, 0.961, 0.277, 7.3, -0.05, -2.5, 2.5),
)


def strokes():
    for name, points in axes.items():
        if name == "Greneta":
            continue  # no false asphalt on this path
        for a, b in pairwise(points):
            length = dist(a, b)
            n = ceil(length / 7)
            dx, dz = (b[0] - a[0]) / length, (b[1] - a[1]) / length
            half = 2.45 if name in ("Beaujolais", "Pavillons") else 1.92
            for i in range(n):
                t = i * length / n
                yield (
                    a[0] + t * dx,
                    a[1] + t * dz,
                    dx,
                    dz,
                    length / n + 0.7,
                    0,
                    -half,
                    half,
                )


def repair(data):
    return thresholds(thresholds(data, strokes(), 0.85), DOORS, 2.1)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path)
    cli.add_argument("--out", required=True, type=Path)
    args = cli.parse_args()
    patched = repair(args.source.read_bytes())
    if repair(patched) != patched:
        raise ValueError("Non-idempotent patch")
    args.out.write_bytes(patched)
