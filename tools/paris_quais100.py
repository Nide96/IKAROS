"""Reprises locales du 7e. Conserver les socles d’Alexandre III et les niveaux des ponts."""

from math import dist

import numpy as np
from paris_foy89 import Paving, Strip
from paris_guichets_sol import recut
from paris_halles import ROOT, nearby
from paris_nord100 import lamp

# Le foyer continue de coïncider avec la lumière et les suspensions du jeu.
MASTS = {
    46217: ((428.65, -524.5), (429.595, -523.087, 1.86)),
    46222: ((438.5, 123.94), (436.842, 123.563, 7.23)),
    46277: ((618.78, -57.97), (618.416, -59.631, 7.38)),
    46572: ((1217.73, 729.92), (1216.331, 728.954, 9.61)),
}
# Plants implantés dans le mur sous le quai haut. Garder les autres instances.
WALL = {
    42082: [(2978.37, -250.05)],
    42150: [
        (2955.77, -261.41),
        (2961.44, -258.44),
        (2966.91, -255.65),
        (2973.01, -252.60),
    ],
}


def sections():
    # Promenade Marceline Loridan-Ivens. Reprendre le profil v99 jusqu'au coude.
    yield Strip(
        (2977, -253.12),
        (2999.67, -242.02),
        (-29.5, -0.52, -1.5, 2.52),
        [(-29.5, 1.89), (-15, 1.84), (0, 1.81)],
        None,
        (-0.41, -0.32, 2.14, 2.27),
    )
    # Port de la Bourdonnais. Rester sur les triangles secs en retrait du bord.
    for a, b, h1, h2 in [
        ((420.0, -519.0), (477.82, -557.65), 1.87, 1.82),
        ((477.82, -557.65), (532.5, -587.2), 1.82, 1.79),
    ]:
        yield Strip(
            a,
            b,
            (0, -0.3, dist(a, b), 2.72),
            [(0, h1), (dist(a, b), h2)],
            None,
            (-0.16, -0.05, 2.32, 2.42),
        )
    # Les extrémités suivent les altitudes des seuils de la carte.
    for a, b, left, right, h in [
        (
            (87.2, -96.94),
            (71.14, -78.16),
            -2.27,
            2.32,
            [(0, 6.83), (12, 6.8), (25, 6.76)],
        ),
        (
            (2697.92, 244.9),
            (2711.25, 253.75),
            -1.67,
            1.68,
            [(0, 9.39), (5, 9.34), (11, 8.76), (16, 8.62)],
        ),
        (
            (2159.3, 868.2),
            (2175, 863.21),
            -2.2,
            2.2,
            [(0, 9.52), (5, 9.51), (8, 9.67), (13, 10.17), (17, 10.22)],
        ),
    ]:
        yield Strip(
            a,
            b,
            (0, left, dist(a, b), right),
            h,
            None,
            (left + 0.12, left + 0.21, right - 0.21, right - 0.12),
        )


def apply(patch):
    recut(
        ROOT,
        patch,
        Paving(list(sections())),
        np.asarray,
        np.asarray,
        "Quais 7e",
        materials=(5, 20, 36, 41),
    )
    left = set(MASTS) | set(WALL)
    for i, layer, detail, size, _, m in nearby(ROOT, (390, -548, 3005, 780)):
        if i not in left:
            continue
        if i in MASTS:
            new = lamp(m, *MASTS[i])
        else:
            keep = np.ones(len(m), dtype=bool)
            for xz in WALL[i]:
                (j,) = np.flatnonzero(np.linalg.norm(m[:, [0, 2]] - xz, axis=1) < 0.025)
                keep[j] = False
            new = m[keep]
        patch.replace(i, len(m), size, layer, detail, new)
        left.remove(i)
    if left:
        raise ValueError(left)
