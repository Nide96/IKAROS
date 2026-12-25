"""Measure the square Louis-XIII garden in the IGN HD ground returns."""

import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from paris_beaubourg_frame import Frame

DATA = Path(__file__).with_name("paris_vosges.json")
TILE = "LHD_FXX_0653_6862_PTS_LAMB93_IGN69.copc.laz"
DIGEST = "8c6a9fd5374c6ae451cd253efce29e7fc9ee332e2ff727df917ca6c8e94e5f43"
X = (-39.52, -32, -24, -16, -11, -6.14, 1.38, 8.52, 13, 18, 24, 32, 37, 42.57)
Z = (-44.15, -38, -32, -24, -16, -10.51, -3.18, 4.24, 10, 16, 22, 30, 34, 37.93)


def survey(directory):
    import laspy

    tile = directory / TILE
    with tile.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != DIGEST:
            raise ValueError(f"Unexpected IGN tile {tile}")
    frame = json.loads(DATA.with_name("paris_reperes.json").read_text())["vosges"][
        "frame"
    ]
    origin = np.array([647900 + frame[0], 6862100 - frame[1]])
    with laspy.CopcReader.open(tile) as cloud:
        p = cloud.query(bounds=laspy.copc.Bounds(origin - 74, origin + 74))
    ground = np.asarray(p.classification) == 2
    uv = Frame(*frame).local(
        np.column_stack(
            (np.asarray(p.x)[ground] - 647900, 6862100 - np.asarray(p.y)[ground])
        )
    )
    height = np.asarray(p.z)[ground] - 26.9
    counts, levels = [], []
    for z in Z:
        counts.append([])
        levels.append([])
        for x in X:
            distance = np.hypot(*(uv - [x, z]).T)
            # Ignore ground returns on the stepped plinth and the local
            # depression beside the eastern walk. Use the adjacent path.
            if z == -3.18 and x in (1.38, 32):
                mask = (distance >= 4) & (distance < 7)
            else:
                mask = distance < 3
            if mask.sum() < 60:
                raise ValueError(f"Not enough ground points at {x}, {z}")
            counts[-1].append(int(mask.sum()))
            levels[-1].append(round(1000 * float(np.median(height[mask]))))
    return {
        "tile": TILE,
        "sha256": DIGEST,
        "frame": frame,
        "x": X,
        "z": Z,
        "count": counts,
        "mm": levels,
    }


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    cli.add_argument("--out", type=Path, default=DATA)
    args = cli.parse_args()
    args.out.write_text(json.dumps(survey(args.directory)) + "\n")
