"""Reproducible IGN HD sections for the plant market and the Charlemagne courts."""

import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from paris_beaubourg_frame import Frame

DATA = Path(__file__).with_name("paris_rivedroite.json")
TILES = {
    "0651_6863": "d6deddeea7bd065cdefb51bc77e44544884fa3abc60f151f73e4c5a16261260d",
    "0652_6863": "bf4979640dd36f2cfcab89d81955326dcb23e5dc87c67c3eb6845ad4a198b3e1",
    "0653_6862": "8c6a9fd5374c6ae451cd253efce29e7fc9ee332e2ff727df917ca6c8e94e5f43",
}
QUAI = Frame(4059.01, -84.69, 0.392)
TEP = Frame(5162.52, 405.61, -1.053)


def scan(folder, keys, frame, rectangle):
    import laspy

    left, top, right, bottom = rectangle
    corners = frame.world([[left, top], [left, bottom], [right, top], [right, bottom]])
    en = corners * [1, -1] + [647900, 6862100]
    bounds = laspy.copc.Bounds(en.min(0), en.max(0))
    parts = []
    for key in keys:
        path = folder / f"LHD_FXX_{key}_PTS_LAMB93_IGN69.copc.laz"
        with path.open("rb") as fp:
            if hashlib.file_digest(fp, "sha256").hexdigest() != TILES[key]:
                raise ValueError(f"Unexpected IGN tile {key}")
        with laspy.CopcReader.open(path) as reader:
            p = reader.query(bounds=bounds)
            local = frame.local(
                np.column_stack([np.asarray(p.x) - 647900, 6862100 - np.asarray(p.y)])
            )
            parts.append(
                np.column_stack([local, np.asarray(p.z) - 26.9, p.classification])
            )
    return np.vstack(parts).T


def section(points, bounds, category, level, height):
    u, v, y, c = points
    a, b, x, z = bounds
    lo, hi = height
    mask = (
        (u >= a) & (u < x) & (v >= b) & (v < z) & (c == category) & (y > lo) & (y < hi)
    )
    vals = y[mask]
    if vals.size < 12:
        raise ValueError(f"Insufficient returns {bounds}: {vals.size}")
    return {"n": int(vals.size), "y": round(float(np.percentile(vals, level)), 3)}


def survey(folder):
    quay = scan(folder, ("0651_6863", "0652_6863"), QUAI, (-23, 3, 46, 11))
    sports = scan(folder, ("0653_6862",), TEP, (-65, -3, 67, 27))
    shops = {
        str(x): section(quay, (x - 1.6, 5.5, x + 1.6, 8.95), 2, 50, (7, 9.5))
        for x in (-19, -14, -8, -4, 0, 4, 8, 12, 35, 39, 43)
    }
    track = {
        str(z): section(sports, (-54, z - 0.65, 51, z + 0.65), 2, 50, (7, 9))
        for z in (2, 7, 12, 16, 20, 22)
    }
    # Isolate the different tiers. Roof planes of the school and the
    # apartments behind the rampart must not become the wall height.
    caps = {
        "south": (-43, -0.75, -29, 0.2, 14.2, 16.3),
        "wing": (-13, -1.7, -8, 0.2, 13.8, 16.4),
        "tower": (-2.6, -0.35, 2.4, 2.95, 17.1, 19.5),
        "high": (6, -1.05, 27, 0.3, 14.7, 16.2),
        "low": (32, -1.21, 46, 0.25, 12.5, 14),
        "step": (49, -1.32, 53, 0.2, 14.5, 16.1),
        "north": (62.1, -1.1, 64.9, 1.8, 24.6, 28.5),
    }
    wall = {
        k: section(sports, (x, v, a, c), 6, 70, (lo, hi))
        for k, (x, v, a, c, lo, hi) in caps.items()
    }
    return {"tiles": TILES, "shops": shops, "court": track, "wall": wall}


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("tiles", type=Path)
    cli.add_argument("--out", type=Path, default=DATA)
    opt = cli.parse_args()
    readings = survey(opt.tiles)
    opt.out.write_text(json.dumps(readings, indent=2) + "\n")
    for label in ("shops", "court", "wall"):
        print(label, readings[label])
