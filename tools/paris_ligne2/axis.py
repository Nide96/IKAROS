"""OSM track centrelines with level stops, matched to both surveyed crossings."""

import numpy as np
from paris_vincent93 import EST, NORD

GAUGE = 1.435
SIDE = 2.025
STOPS = [
    (4473.0, 39.38, -2962.41, -0.102, 79.6),
    (5198.5, 33.42, -3022.64, 0.0141, 75.6),
]


def deck(a, b, profile, end):
    unit = np.subtract(b, a)
    unit /= np.linalg.norm(unit)
    origin = np.add(a, [unit[1] * 12.09, -unit[0] * 12.09])
    u, _, _, y, _ = np.array(profile).T
    # Use the actual joints of Deck.viaduct. Linear interpolation of its
    # input survey alone is 19 mm too low at the toe of the north crossing.
    count = round((132 if end > 100 else 52) / 3)
    return [
        (x, np.interp(t, u, y) + 0.025, z)
        for t in np.linspace(1.05, end, count + 1)
        for x, z in [origin + t * unit]
    ]


N = deck((4908.78, -2993.0), (4987.89, -3001.14), NORD, 132.95)
E = deck((5352.85, -3008.06), (5404.59, -3007.06), EST, 56.95)


def stop(k):
    x, y, z, d, _L = STOPS[k]
    return [(x + t, y, z + d * t) for t in (-48.0, 0.0, 48.0)]


PROFILE = [
    (4265.07, 35.907, -2930.76),
    (4275, 36.211, -2932.53),
    (4290, 36.54, -2935.19),
    (4305, 36.94, -2937.85),
    (4325, 37.82, -2941.45),
    (4350, 38.85, -2945.92),
    (4366, 39.31, -2948.73),
    (4383, 39.52, -2951.56),
    (4400, 39.52, -2953.98),
    (4412, 39.43, -2955.93),
    *stop(0),
    (4538, 39.3, -2969.01),
    (4568, 38.94, -2971.94),
    (4616, 38.29, -2976.7),
    (4662, 37.72, -2981.24),
    (4713, 37.19, -2986.45),
    (4764, 36.82, -2991.58),
    (4801, 36.75, -2995.00),
    (4837, 36.75, -2998.42),
    *N,
    (5054, 34.43, -3020.31),
    (5077, 34.10, -3022.34),
    (5093, 33.82, -3023.43),
    (5110, 33.57, -3023.71),
    (5130, 33.45, -3023.55),
    *stop(1),
    (5272, 33.345, -3021.16),
    (5310, 33.10, -3020.76),
    *E,
    (5440, 31.69, -3018.44),
    (5470, 31.34, -3018.0),
    (5481, 31.19, -3017.5),
    (5492, 31.02, -3016.6),
    (5515, 30.80, -3014.19),
    (5553, 30.74, -3010.24),
]
X, Y, Z = np.array(PROFILE).T
assert np.all(np.diff(X) > 0)


def tangent(x):
    k = np.clip(np.searchsorted(X, x, side="right") - 1, 0, len(X) - 2)
    d = np.diff(Z) / np.diff(X)
    for crossing in (N, E):
        if crossing[0][0] <= x <= crossing[-1][0]:
            return (crossing[-1][2] - crossing[0][2]) / (
                crossing[-1][0] - crossing[0][0]
            )
    mid = (X[:-1] + X[1:]) * 0.5
    i = np.searchsorted(X, x)
    if i < len(X) and x == X[i] and i > 0 and i < len(X) - 1:
        return np.interp(x, mid, d)
    return d[k]


def point(x, d=0, h=0):
    a = tangent(x)
    n = d / np.hypot(1.0, a)
    return (x - a * n, np.interp(x, X, Z) + n, np.interp(x, X, Y) + h)


def save(folder):
    for name, s in [("sud", 1), ("nord", -1)]:
        path = np.array([point(x, s * SIDE) for x in X])
        length = np.r_[0, np.hypot(*np.diff(path[:, :2], axis=0).T).cumsum()]
        with open(folder / ("m2_" + name + ".inc"), "w") as stream:
            for a, b, y in path:
                print(f"{{{a:.6f}, {y:.6f}, {b:.6f}}},", file=stream)
        print(name, len(path), length[-1])
        for x, *_ in STOPS:
            j = np.flatnonzero(X == x)[0]
            print(length[j], path[j, [0, 2, 1]])


if __name__ == "__main__":
    from pathlib import Path

    save(Path.cwd())
