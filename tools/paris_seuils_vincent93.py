"""Marquage piéton autour de Saint-Vincent, données OSM citées dans docs/v93/vincent.md."""

from itertools import pairwise
from math import ceil, dist

if __package__:
    from .paris_seuils89 import repair as thresholds
else:
    from paris_seuils89 import repair as thresholds

# Stay inside the pedestrian zone. v90 already covers the two lower flights.
WALKS = (
    # 22940854, 29700162, 29700407, 52245762
    (
        (4546.54, -2464.71),
        (4532.55, -2391.41),
        (4526.53, -2392.89),
        (4524.79, -2384.57),
        (4524.06, -2377.22),
        (4523.47, -2369.54),
        (4521.89, -2363.41),
    ),
    # 29700182, 29700292, 52245761, 41814911
    (
        (4604.89, -2452.46),
        (4591.43, -2380.18),
        (4597.46, -2379.07),
        (4595.78, -2369.55),
        (4593.98, -2363.64),
        (4591.2, -2357.30),
        (4589.8, -2351.07),
    ),
    # 29700179
    (
        (4591.43, -2380.18),
        (4583.62, -2381.83),
        (4581.64, -2375.08),
        (4579.36, -2370.08),
        (4574.01, -2367.50),
        (4567.33, -2367.70),
        (4558.82, -2369.29),
        (4546.51, -2371.91),
        (4541.5, -2376.12),
        (4539.38, -2381.17),
        (4540.2, -2389.88),
        (4532.55, -2391.41),
    ),
)


def strokes():
    for path in WALKS:
        for a, b in pairwise(path):
            n = ceil(dist(a, b) / 6)
            dx, dz = (b[0] - a[0]) / n, (b[1] - a[1]) / n
            for i in range(n):
                yield (
                    a[0] + i * dx,
                    a[1] + i * dz,
                    dx,
                    dz,
                    dist(a, b) / n + 0.8,
                    0,
                    -2.62,
                    2.62,
                )


def repair(data):
    return thresholds(data, strokes(), 1.72)
