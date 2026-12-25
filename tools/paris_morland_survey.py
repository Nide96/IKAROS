"""Measure the Morland roofs and open courtyards in IGN LiDAR HD.

The input COPC and reference photographs are not distributed. All windows
are in the IKAROS survey frame, (u towards Schomberg, v towards the Seine).
"""

import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from paris_beaubourg_frame import Frame

DATA = Path(__file__).with_name("paris_morland.json")
TILE = "LHD_FXX_0653_6862_PTS_LAMB93_IGN69.copc.laz"
AXIS = (5329.0, 844.0, 0.881)
# (IGN classification, u0, v0, u1, v1, height percentile)
WINDOWS = {
    "entrance": (2, -3, -62.5, 3, -58.3, 50),
    "garden": (2, -20.5, -47, 21, -31, 25),
    "annex": (6, 19, 12, 27, 22, 50),
    "court": (2, 10.5, 3.5, 16, 22, 50),
    "gate": (2, -2.0, 54.5, 4.0, 57, 50),
    "hostel": (6, -19, -54.3, 20, -49.2, 45),
    "arcade": (6, -21.3, -29.5, 20, -25.6, 50),
    "west": (6, -40, -48, -32, 19, 40),
    "east": (6, 34, -48, 42, 19, 40),
    "plant_room": (6, -34.6, -18.3, -30, -16.3, 67),
    "terrace": (6, -14.5, -3.1, 16, -1.6, 50),
    "upper": (6, -14.5, -18.8, 16, -5.3, 50),
    "market": (6, -7.3, 7, -5.7, 25.5, 50),
    "residence": (6, -3.0, 7, 4.8, 23.1, 50),
    "river": (6, -1.6, 36, 4.6, 52.3, 50),
    "pavilion_paving": (2, -103, -63, -98, -61.7, 50),
    "pavilion_ridge": (6, -101.4, -54, -100.2, -32, 67),
    "pavilion_eaves": (6, -112.1, -54, -110.9, -32, 50),
    "pavilion_pediment": (6, -102.1, -61.8, -99.2, -59.3, 90),
}


# Centres of crown clusters in the two courts, not a trunk inventory.
CROWNS = [
    (-15.0, -41.0),
    (-17.0, -36.0),
    (-8.8, -45.0),
    (3.0, -42.0),
    (8.0, -45.0),
    (8.0, -34.6),
    (14.0, -39.0),
    (19.0, -35.0),
    (-10.7, -33.5),
    (-23.0, 9.0),
    (-17.0, 8.0),
    (-22.0, 22.5),
    (-16.0, 20.0),
]
for i, (u, v) in enumerate(CROWNS):
    WINDOWS[f"crown_{i}"] = (5, u - 1.85, v - 1.85, u + 1.85, v + 1.85, 95)


def measure(path):
    import laspy

    frame = Frame(*AXIS)
    bounds = frame.world(
        [
            [u, v]
            for _, x, z, xx, zz, _ in WINDOWS.values()
            for u in (x, xx)
            for v in (z, zz)
        ]
    )
    xy = np.array([647900, 6862100]) + bounds * [1, -1]
    with laspy.CopcReader.open(path) as cloud:
        samples = cloud.query(
            bounds=laspy.copc.Bounds(xy.min(axis=0) - 0.1, xy.max(axis=0) + 0.1)
        )
    u, v = frame.local(
        np.column_stack(
            [np.asarray(samples.x) - 647900, 6862100 - np.asarray(samples.y)]
        )
    ).T
    alt = np.asarray(samples.z) - 26.9
    cls = np.asarray(samples.classification)
    with path.open("rb") as source:
        digest = hashlib.file_digest(source, "sha256").hexdigest()
    stats = {}
    for key, (kind, x, z, xx, zz, rank) in WINDOWS.items():
        subset = alt[(cls == kind) & (u > x) & (u < xx) & (v > z) & (v < zz)]
        if len(subset) < 12:
            raise ValueError(f"{key} lacks classified points ({len(subset)})")
        stats[key] = {
            "count": len(subset),
            "height": round(float(np.percentile(subset, rank)), 3),
        }
    return {
        "source": TILE,
        "sha256": digest,
        "datum": "Lambert 93 E-647900, 6862100-N, IGN69-26.9",
        "heights": stats,
    }


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    cli.add_argument("--out", type=Path, default=DATA)
    opt = cli.parse_args()
    opt.out.write_text(json.dumps(measure(opt.directory / TILE), indent=2) + "\n")
