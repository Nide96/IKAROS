"""Prado. Retirer le bitume de l'allée et des deux trottoirs jusqu'aux bordures."""

from itertools import pairwise
from math import ceil, dist

if __package__:
    from .paris_seuils89 import repair as thresholds
else:
    from paris_seuils89 import repair as thresholds

AXIS = ((4684.56, -1381.65), (4702.79288045, -1434.18521363), (4643.02, -1454.93))
# Raccord sur les deux bordures intactes de l'atlas IKR1. Le cheminement
# cadastral est légèrement décalé côté Faubourg, vers le nord.
DOORS = (
    (*AXIS[0], -0.328, 0.945, 10.83, 0.035, -2.52, 2.52),
    (*AXIS[2], -0.945, -0.328, 3.95, 0.018, -2.32, 3.28),
)


def strokes():
    for k, (a, b) in enumerate(pairwise(AXIS)):
        length = dist(a, b)
        n = ceil(length / 7)
        dx, dz = (b[0] - a[0]) / length, (b[1] - a[1]) / length
        for i in range(n):
            t = i * length / n
            yield (
                a[0] + t * dx,
                a[1] + t * dz,
                dx,
                dz,
                length / n + 1,
                0,
                -2.41,
                3.32 if k else 2.41,
            )


def repair(data):
    return thresholds(thresholds(data, strokes(), 1), DOORS, 2.2)
