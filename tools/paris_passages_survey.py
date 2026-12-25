"""IGN LiDAR HD controls for the bend and the two ends of rue Éginhard."""

import argparse
import hashlib
import json
from math import atan2
from pathlib import Path

import numpy as np
from paris_beaubourg_frame import Frame

# OSM w56159571. Positive u heads west from Saint-Paul into the arch.
FRAME = Frame(5287.84, 365.32, atan2(-3.38, -7.47))
TILE = "LHD_FXX_0653_6862_PTS_LAMB93_IGN69.copc.laz"
SOURCE = "8c6a9fd5374c6ae451cd253efce29e7fc9ee332e2ff727df917ca6c8e94e5f43"
DATA = Path(__file__).with_name("paris_passages.json")

# Class 2 on both sides, never inferred through the roof. Class 6 checks
# the retained ridge and the top of the property next to the garden.
WINDOWS = {
    "saint_paul": (-0.62, -1.32, 0.90, 1.17, 2),
    "passage": (8.18, -1.36, 10.1, 1.17, 2),
    "garden": (16.5, -1.38, 19.5, 1.12, 2),
    "bend": (26.4, -1.30, 29.0, 0.94, 2),
    "fountain": (29.9, -1.34, 31.7, 0.94, 2),
    "return": (26.40, -10.0, 28.95, -7.0, 2),
    "ridge": (4.0, -1.29, 6.1, 1.19, 6),
    "eaves": (24.0, 1.90, 30.0, 2.38, 6),
}


def survey(path):
    import laspy

    with path.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != SOURCE:
            raise ValueError(f"Unexpected IGN tile {path}")
    corners = FRAME.world([[-1, -11], [-1, 3], [32, 3], [32, -11]])
    xy = [647900, 6862100] + corners * [1, -1]
    with laspy.CopcReader.open(path) as cloud:
        p = cloud.query(bounds=laspy.copc.Bounds(xy.min(0), xy.max(0)))
    uv = FRAME.local(
        np.column_stack([np.asarray(p.x) - 647900, 6862100 - np.asarray(p.y)])
    )
    u, v = uv.T
    z = np.asarray(p.z) - 26.90
    labels = np.asarray(p.classification)
    result = {"tile": TILE, "sha256": SOURCE, "sections": {}}
    for key, (a, b, c, d, kind) in WINDOWS.items():
        sample = z[(u > a) & (v > b) & (u < c) & (v < d) & (labels == kind)]
        if len(sample) < 12:
            raise ValueError(f"Insufficient measurements at {key}")
        result["sections"][key] = {
            "count": len(sample),
            "height": round(float(np.median(sample)), 3),
        }
    return result


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    cli.add_argument("--out", type=Path, default=DATA)
    opt = cli.parse_args()
    opt.out.write_text(json.dumps(survey(opt.directory / TILE), indent=2) + "\n")
