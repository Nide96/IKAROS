"""Frame and IGN HD controls for Chalon-Luxembourg and Ourscamp."""

import argparse
import json
from math import atan2
from pathlib import Path

import numpy as np
from paris_beaubourg_frame import Frame
from paris_sens_survey import DIGEST, TILE, check, compare_roof

DATA = Path(__file__).with_name("paris_asnier.json")
OURS = Frame(4932.8, 178.8, atan2(5.2, 8.85))
CHALON = Frame(4893.5, 251.2, atan2(11.33, -8.34))

# Preserve the actual party walls of 55620201, 55626691 and 55626681
# in the packed game mesh. The heritage polygon 1124000012 also encloses
# a court and garden. It must not be extruded as a single building.
HOUSE = [
    (-5.113193, -0.016617),
    (-5.262163, 14.337004),
    (4.771983, 14.240457),
    (5.108573, 0.008561),
]
STREET = [
    (-7.617577, -0.725548),
    (6.542867, -0.718799),
    (6.518591, -11.379143),
    (-7.904960, -11.068533),
]
LOGIS = [
    (-7.995272, -25.529688),
    (6.567843, -25.819344),
    (6.280430, -45.102855),
    (4.538945, -44.938368),
    (4.609507, -41.637451),
    (-6.051319, -41.61316),
    (-6.244795, -44.575016),
    (-7.943904, -44.690305),
]


def returns(path):
    import laspy

    check(path, DIGEST)
    chunks = []
    with laspy.open(path) as f:
        for c in f.chunk_iterator(1000000):
            x, z = np.asarray(c.x) - 647900, 6862100 - np.asarray(c.y)
            mask = (x > 4880) & (x < 4960) & (z > 164) & (z < 307)
            if mask.any():
                chunks.append(
                    np.column_stack(
                        [
                            x[mask],
                            z[mask],
                            np.asarray(c.z)[mask] - 26.9,
                            np.asarray(c.classification)[mask],
                        ]
                    )
                )
    return np.concatenate(chunks)


def readings(points, frame, records):
    x, z = frame.local(points[:, :2]).T
    y, k = points[:, 2:].T
    result = {}
    for name, u, v, r, kind, p in records:
        keep = (x - u) ** 2 + (z - v) ** 2 < r * r
        if kind == "ground":
            keep &= k == 2
        elif kind == "well":
            keep &= (k == 1) & (y < 13.2)
        else:
            keep &= np.isin(k, [1, 6]) & (y > 16)
        heights = y[keep]
        if len(heights) < 7:
            raise ValueError(f"Insufficient IGN hits at {name}")
        result[name] = [len(heights), round(float(np.quantile(heights, p)), 3)]
    return result


def controls(q):
    ours = readings(
        q,
        OURS,
        [
            ("house", -2.87, -0.37, 0.78, "ground", 0.5),
            ("shop", 2.62, -0.37, 0.78, "ground", 0.5),
            ("well", 0, 13, 1.3, "well", 0.5),
            ("eave", 0, 0.44, 1.12, "roof", 0.35),
            ("ridge", 0, 6.11, 0.96, "roof", 0.95),
            ("rear", -3.49, 11.9, 1.18, "roof", 0.5),
            ("dormer", -2.86, 2.1, 1.53, "roof", 0.95),
            ("stack", 4.4, 6.65, 0.83, "roof", 0.96),
        ],
    )
    chalon = readings(
        q,
        CHALON,
        [
            ("threshold", 0, 0, 0.98, "ground", 0.5),
            ("court", 0, -13, 1, "ground", 0.5),
            ("centre", 0, -18, 1, "ground", 0.5),
            ("perron", 0, -24, 1, "ground", 0.5),
            ("lawn", 0, -50, 1, "ground", 0.5),
            ("garden", 0, -60, 1, "ground", 0.5),
            ("gate_eave", 0.1, -0.28, 1, "roof", 0.65),
            ("gate_ridge", -1.6, -5, 1.2, "roof", 0.94),
            ("gate_stack", -6.5, -4.8, 1.7, "roof", 0.94),
            ("cornice", -0.7, -25.23, 1.15, "roof", 0.6),
            ("valley", 0, -33.5, 1.7, "roof", 0.5),
            ("front_peak", -0.48, -29.12, 1.8, "roof", 0.946),
            ("garden_peak", -0.5, -36.52, 1.71, "roof", 0.967),
            ("chimney", 2.4, -37, 1, "roof", 0.99),
            ("rear", 0, -41, 0.92, "roof", 0.62),
        ],
    )
    return {
        "tile": TILE,
        "sha256": DIGEST,
        "returns": len(q),
        "ourscamp": ours,
        "chalon": chalon,
    }


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("lidar", type=Path)
    cli.add_argument("--output", type=Path, default=DATA)
    cli.add_argument("--compare", type=Path)
    args = cli.parse_args()
    points = returns(args.lidar / TILE)
    args.output.write_text(json.dumps(controls(points), indent=2) + "\n")
    if args.compare:
        for frame, outline in ((OURS, HOUSE), (CHALON, STREET), (CHALON, LOGIS)):
            compare_roof(args.compare, points, outline, frame, 19, 32)
