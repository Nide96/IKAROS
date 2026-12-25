"""Reproduce the two transverse walks in the Village Saint-Paul from IGN returns."""

import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from paris_beaubourg_frame import Frame

DATA = Path(__file__).with_name("paris_village.json")
TILE = "LHD_FXX_0653_6862_PTS_LAMB93_IGN69.copc.laz"
AXIS = (5216.97, 426.31, -1.053)
# Class, uMin, vMin, uMax, vMax. The roof windows are independent of
# the street samples. Airborne points cannot measure the four soffits.
WINDOWS = {
    "central_west": (2, 0.5, -28.3, 3.8, -27.1),
    "central_inner_w": (2, 0.6, -17.35, 3.7, -15.6),
    "central_inner_e": (2, 0.4, 14.4, 2.9, 17.1),
    "central_east": (2, -0.4, 27.3, 2.6, 28.6),
    "rabelais_west": (2, -38.5, -30.4, -35.1, -29.1),
    "rabelais_inner_w": (2, -38.4, -19.7, -35.5, -17.5),
    "rabelais_inner_e": (2, -34.2, 9.3, -31.6, 11.6),
    "rabelais_east": (2, -37.4, 24.3, -34.5, 25.6),
    "rabelais": (2, -41, -13, -39, -9),
    "terrace": (2, -30.5, 7.3, -26.4, 10.8),
    "link": (2, -19.2, 2.2, -13, 4.4),
    "charlemagne": (2, -1.7, -3.9, 2.7, 0.1),
    "west_ridge": (6, -38, -26, -35, -24),
    "east_ridge": (6, -35.2, 16, -32.8, 18),
    "central_west_roof": (6, 0.7, -23, 3.4, -21),
    "central_east_roof": (6, 0.4, 21.5, 2.6, 23.5),
    "rabelais_crown": (5, -39, -16, -34, -6),
    "charlemagne_crown": (5, -12, -12, -4, -1),
}


def measure(path):
    import laspy

    frame = Frame(*AXIS)
    bounds = frame.world([[-44, -32], [-44, 30], [6, -32], [6, 30]])
    xy = np.array([647900, 6862100]) + bounds * [1, -1]
    with laspy.CopcReader.open(path) as cloud:
        samples = cloud.query(bounds=laspy.copc.Bounds(xy.min(axis=0), xy.max(axis=0)))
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
    for key, (kind, x, z, xx, zz) in WINDOWS.items():
        subset = alt[(cls == kind) & (u > x) & (u < xx) & (v > z) & (v < zz)]
        if len(subset) < 12:
            raise ValueError(f"{key} lacks classified points ({len(subset)})")
        stats[key] = {
            "count": len(subset),
            "height": round(float(np.median(subset)), 3),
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
