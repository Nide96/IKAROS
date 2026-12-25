"""IGN LiDAR HD controls for 11, 13 and 68 rue François-Miron.

The building and street coordinates are IKAROS metres. The outline at the
party wall uses the actual packed city edge, common to both properties.
"""

import argparse
import hashlib
import json
from math import atan2
from pathlib import Path

import numpy as np
from paris_beaubourg_frame import Frame

DATA = Path(__file__).with_name("paris_miron.json")
TILE = "LHD_FXX_0652_6862_PTS_LAMB93_IGN69.copc.laz"
SOURCE = "c2d222a761de157bf312c2bcbeff7cf454c73c551c1c88206c2ace4124be0ccd"

# Positive v points south, i.e. outside the houses and into the hotel.
HOUSES = Frame(4908.77, 156.00, atan2(2.80, 9.52))
HOTEL = Frame(5009.56, 196.92, atan2(3.39, 28.31))
# (u0, v0, u1, v1, class, percentile). Narrow sections along each ridge
# prevent a higher neighbouring building from setting the whole roof.
WINDOWS = {
    "houses": {
        "street": (-4.0, 0.1, 4.7, 1.1, 2, 50),
        "faucheur": (-2.96, -8.7, -2.31, -1.0, 6, 82),
        "valley": (-0.48, -5.8, 0.02, -0.5, 6, 45),
        "mouton": (2.12, -6.68, 2.77, -0.65, 6, 80),
        "eaves": (4.38, -7.0, 4.85, -0.8, 6, 70),
        "rear": (-1.11, -13.6, 0.15, -11.2, 6, 70),
        "annex": (3.15, -14.1, 4.79, -10.61, 6, 50),
    },
    "hotel": {
        "door": (11.4, -1.9, 17.5, -0.6, 2, 50),
        "cornice": (2.1, 0.18, 26.1, 0.56, 6, 65),
        "ridge": (2.9, 7.72, 25.25, 8.48, 6, 82),
        "back": (6.2, 16.03, 10.71, 16.67, 6, 50),
        "bow": (11.7, 17.05, 14.6, 17.63, 6, 70),
        "wing": (0.25, 18.6, 3.17, 22.1, 6, 70),
        "gallery": (5.0, 30.1, 7.3, 35.1, 6, 50),
        # No class 6 on this narrow wall. Class 1 contains a vertical
        # slice of the screen and its cap between the two adjacent roofs.
        "screen": (18.0, 25.0, 21.0, 27.7, 1, 95),
        "terrace": (11.60, 35.89, 14.05, 37.43, 6, 50),
        "portico": (10.2, 19.65, 15.72, 21.3, 2, 50),
        "court": (8.5, 22.5, 17.84, 26.5, 2, 50),
        "apse": (10.4, 31.7, 15.64, 34.0, 2, 50),
    },
}


def measure(path):
    import laspy

    with path.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != SOURCE:
            raise ValueError(f"Unexpected IGN cloud {path}")
    result = {"tile": TILE, "sha256": SOURCE}
    with laspy.CopcReader.open(path) as cloud:
        for district, frame in (("houses", HOUSES), ("hotel", HOTEL)):
            windows = WINDOWS[district]
            corners = frame.world(
                [
                    (u, v)
                    for a, b, c, d, _, _ in windows.values()
                    for u in (a, c)
                    for v in (b, d)
                ]
            )
            xy = [647900, 6862100] + corners * [1, -1]
            p = cloud.query(bounds=laspy.copc.Bounds(xy.min(0) - 0.1, xy.max(0) + 0.1))
            xz = np.column_stack([np.asarray(p.x) - 647900, 6862100 - np.asarray(p.y)])
            u, v = frame.local(xz).T
            y, labels = np.asarray(p.z) - 26.90, np.asarray(p.classification)
            stats = {}
            for key, (a, b, c, d, label, rank) in windows.items():
                sample = y[(u > a) & (v > b) & (u < c) & (v < d) & (labels == label)]
                if len(sample) < 12:
                    raise ValueError(
                        f"Too few returns for {district}/{key}: {len(sample)}"
                    )
                stats[key] = {
                    "count": len(sample),
                    "height": round(float(np.percentile(sample, rank)), 3),
                }
            result[district] = stats
    return result


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    cli.add_argument("--out", type=Path, default=DATA)
    opt = cli.parse_args()
    opt.out.write_text(json.dumps(measure(opt.directory / TILE), indent=2) + "\n")
