"""Measure the Hôtel Salé, Carnavalet courtyards and rue de Bretagne in IGN LiDAR HD.

The small checked-in summary suffices to rebuild the scene. The COPC file and
the reference photographs are not distributed. All sections use IKAROS metres.
"""

import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from paris_beaubourg_frame import Frame

DATA = Path(__file__).with_name("paris_maraisnord.json")
TILE = "LHD_FXX_0653_6863_PTS_LAMB93_IGN69.copc.laz"
FRAMES = {
    "sale": (5308.655, -280.98, -0.8286),
    "carnavalet": (5348.0, -6.0, -1.118),
    "bretagne": (5293.88, -645.90, 0.659),
}
# Local (u, v) from Paris Data, fontaines-a-boire, gid 450081001, EPSG:4326
# (2.362243904081851, 48.857551112602394) transformed to the frame above.
WALLACE = (8.073, -49.732)
# Keep the gravel path to the fountain open on the north side.
BEDS = ((-18.5, 7.7, "south_garden"), (2.80, 4.29, "north_garden"))
# (class, u0, v0, u1, v1, height percentile). A small crest band avoids
# confusing the nearby chimney cap with the roof ridge. Medians for floors.
WINDOWS = {
    "sale": {
        "ridge": (6, -8, -9.6, 25, -7.7, 75),
        "hip": (6, -7, -15.5, 23, -13.6, 50),
        "brisis": (6, -9, -2.1, 24, -0.9, 50),
        "pavilion": (6, 21.8, -17.9, 27.1, -14.8, 63),
        "gallery": (6, 13, 4, 17.5, 22, 50),
        "corner": (6, 20, 17, 26, 23, 80),
        "west_gate": (6, -10.6, 27, -5.8, 30, 50),
        "court": (2, -8, 3, 10, 7, 50),
        "garden": (2, -5, -31, 21, -22, 50),
        "entry": (2, -0.8, 26.4, 2.4, 30, 50),
    },
    "carnavalet": {
        "gate": (6, -25, 10, -16, 12.5, 74),
        "corner": (6, -31, 10, -27, 13.6, 75),
        "side": (6, -8, -7, -3, 6, 60),
        "central": (6, 1, -19, 10, -14, 70),
        "garden_gallery": (6, -7.6, -52, -4.4, -23, 50),
        "rear": (6, -20.5, -61, -9, -56, 70),
        "north": (6, 16, -48, 20, -25, 55),
        "entry": (2, -23, 14.5, -19, 18, 50),
        "court": (2, 0, -6, 11, 6, 50),
        "south_court": (2, -26, -8, -14, 5, 50),
        "north_garden": (2, -2, -47, 10, -24, 50),
        "south_garden": (2, -27, -51, -14, -25, 50),
        "fountain": (2, 6.7, -51.1, 9.45, -48.35, 50),
    },
    "bretagne": {
        "shop": (6, 3, 1.6, 28, 4.8, 70),
        "eaves": (6, 3, 0.15, 28, 0.8, 50),
        "paving": (2, 3, -2, 17, -0.3, 50),
        "entry": (2, -1.5, -1.8, 1.5, 3.2, 50),
    },
}


def measure(path):
    import laspy

    with path.open("rb") as f:
        digest = hashlib.file_digest(f, "sha256").hexdigest()
    result = {
        "source": TILE,
        "sha256": digest,
        "datum": "Lambert 93 E-647900, 6862100-N, IGN69-26.9",
    }
    with laspy.CopcReader.open(path) as cloud:
        for district, windows in WINDOWS.items():
            f = Frame(*FRAMES[district])
            corners = f.world(
                [
                    [x, z]
                    for _, l, n, r, s, _ in windows.values()
                    for x in (l, r)
                    for z in (n, s)
                ]
            )
            xy = [647900, 6862100] + corners * [1, -1]
            p = cloud.query(
                bounds=laspy.copc.Bounds(xy.min(axis=0) - 0.1, xy.max(axis=0) + 0.1)
            )
            uv = f.local(
                np.column_stack(
                    [np.asarray(p.x) - 647900.0, 6862100.0 - np.asarray(p.y)]
                )
            )
            h = np.asarray(p.z) - 26.9
            stats = {}
            for name, (cls, l, n, r, s, rank) in windows.items():
                sample = h[
                    (np.asarray(p.classification) == cls)
                    & (uv[:, 0] > l)
                    & (uv[:, 0] < r)
                    & (uv[:, 1] > n)
                    & (uv[:, 1] < s)
                ]
                if len(sample) < 12:
                    raise ValueError(
                        f"{district}/{name} lacks classified points ({len(sample)})"
                    )
                stats[name] = {
                    "count": len(sample),
                    "height": round(float(np.percentile(sample, rank)), 3),
                }
            result[district] = stats
    return result


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    cli.add_argument("--out", type=Path, default=DATA)
    args = cli.parse_args()
    args.out.write_text(
        json.dumps(measure(args.directory / TILE), indent=2, ensure_ascii=False) + "\n"
    )
