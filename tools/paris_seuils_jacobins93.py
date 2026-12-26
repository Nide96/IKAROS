"""Jacobins. Effacer l'ancienne voie automobile sous le marché et sur ses parvis."""

from math import dist

if __package__:
    from .paris_seuils89 import repair as thresholds
else:
    from paris_seuils89 import repair as thresholds

SOUTH = (3062.05, -1062.27)
NORTH = (3098.26, -1146.62)


def repair(data):
    length = dist(SOUTH, NORTH)
    dx, dz = ((b - a) / length for a, b in zip(SOUTH, NORTH))
    steps = 14
    spans = []
    for i in range(steps):
        u = i * length / steps
        spans.append(
            (
                SOUTH[0] + u * dx,
                SOUTH[1] + u * dz,
                dx,
                dz,
                length / steps + 1,
                0,
                -3.85,
                3.55,
            )
        )
    doors = [
        (*SOUTH, -dx, -dz, 5.48, 0, -3.62, 3.87),
        (*NORTH, dx, dz, 5.84, 0.104, -3.86, 3.56),
    ]
    return thresholds(thresholds(data, spans, 1), doors, 2)
