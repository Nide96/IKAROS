"""Reproduce the Saint-Paul / hôtel de Sully measurements in the original IGN tile."""

import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from paris_beaubourg_frame import Frame

DATA = Path(__file__).with_name("paris_maraissud.json")
CHURCH = Frame(5256.29, 265.36, 0.414)
COURT = Frame(5410.46, 315.94, 0.436)
GARDEN = Frame(5445, 232, 0.260)
TILE = "LHD_FXX_0653_6862_PTS_LAMB93_IGN69.copc.laz"
DIGEST = "8c6a9fd5374c6ae451cd253efce29e7fc9ee332e2ff727df917ca6c8e94e5f43"


def returns(folder):
    import laspy

    rows = []
    path = folder / TILE
    with path.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != DIGEST:
            raise ValueError(f"Unexpected IGN tile {path}")
    with laspy.open(path) as f:
        for c in f.chunk_iterator(1000000):
            x, z = np.asarray(c.x) - 647900, 6862100 - np.asarray(c.y)
            mask = ((x > 5190) & (x < 5310) & (z > 205) & (z < 365)) | (
                (x > 5390) & (x < 5510) & (z > 125) & (z < 350)
            )
            if mask.any():
                rows.append(
                    np.column_stack(
                        [
                            x[mask],
                            z[mask],
                            np.asarray(c.z)[mask] - 26.9,
                            np.asarray(c.classification)[mask],
                        ]
                    )
                )
    return np.concatenate(rows)


def controls(q):
    y, cls = q[:, 2:].T
    built = cls == 6
    ground = cls == 2

    def quant(mask, p=0.5, data=y):
        values = data[mask]
        if len(values) < 12:
            raise ValueError("Insufficient returns for survey control")
        return [len(values), round(float(np.quantile(values, p)), 3)]

    u, v = CHURCH.local(q[:, :2]).T
    radius = np.hypot(u + 0.1, v - 38.70)
    church = {
        "forecourt": quant(ground & (abs(u) < 12) & (v > -10) & (v < -4)),
        "shoulder": quant(built & (abs(u) > 7.5) & (abs(u) < 12) & (v > 1.8) & (v < 4)),
        "pediment": quant(built & (abs(u) < 1.3) & (v > 0) & (v < 4), 0.95),
        "aisle": quant(built & (abs(u) > 12.35) & (abs(u) < 12.9) & (v > 7) & (v < 28)),
        "nave": quant(built & (abs(u) > 7) & (abs(u) < 7.8) & (v > 5) & (v < 27)),
        "ridge": quant(built & (abs(u) < 0.4) & (v > 6) & (v < 15), 0.92),
        "bell": quant(built & (abs(u) < 1.5) & (abs(v - 17.2) < 1.5), 0.97),
        "cornice": quant(built & (radius > 7.2) & (radius < 8) & (y > 47) & (y < 48)),
        # Radial profile holds up better than a fit of a single hemisphere.
        "profile": [
            [
                h + 0.5,
                *quant(built & (radius < 8) & (y >= h) & (y < h + 1), data=radius),
            ]
            for h in range(50, 57)
        ],
        "lantern": quant(
            built & (radius > 2.1) & (radius < 2.7) & (y > 60) & (y < 62.3)
        ),
        "cap": quant(built & (radius < 1.1) & (y > 63) & (y < 65), 0.97),
        # Class 65 points over the tip are excluded. Do not extrapolate the finial.
        "cross": quant(built & (radius < 1.7) & (y > 65), 0.99),
    }
    u, v = COURT.local(q[:, :2]).T
    court = {
        "axis": [
            [z, *quant(ground & (abs(u) < 2.4) & (abs(v - z) < 0.8))]
            for z in [2, -10, -15, -20, -25, -28, -45, -49, -52]
        ],
        "terrace": quant(built & (abs(u) < 3) & (v < -1) & (v > -7)),
        "railing": quant(built & (abs(u) < 3) & (abs(v) < 0.48), 0.94),
        "pavilion_l": quant(built & (abs(u + 10) < 3) & (abs(v + 4) < 1.4), 0.97),
        "pavilion_r": quant(built & (abs(u - 12) < 3) & (abs(v + 4) < 1.4), 0.97),
        "eaves": quant(built & (abs(u) < 7) & (abs(v + 33.67) < 0.41), 0.65),
        "ridge": quant(
            built & (abs(u) > 3) & (abs(u) < 12) & (abs(v + 37.57) < 0.55), 0.9
        ),
        # The eastern stack and most of the west wing are unclassified.
        # Keep these compact islands of high returns, avoiding the party walls.
        "chimneys": [
            [
                x,
                z,
                *quant(
                    ((cls == 1) | built)
                    & (abs(u - x) < w)
                    & (abs(v - z) < d)
                    & (y > base),
                    0.9,
                ),
            ]
            for x, z, w, d, base in (
                (-2.12, -37.64, 0.8, 1.42, 26.8),
                (3.91, -37.63, 0.8, 1.42, 26.8),
                (-15.69, -37.5, 0.61, 1.42, 26.8),
                (-12.34, -25.46, 0.65, 0.56, 24.1),
            )
        ],
        "wing_l": quant(built & (abs(u + 11.6) < 1.2) & (abs(v + 20) < 6), 0.95),
        "wing_r": quant(built & (abs(u - 11.7) < 1.2) & (abs(v + 20) < 6), 0.95),
        "annex": quant(built & (abs(u + 22) < 3) & (abs(v + 46) < 6), 0.90),
    }
    u, v = GARDEN.local(q[:, :2]).T
    garden = {
        "axis": [
            [z, *quant(ground & (abs(u + 2.3 + z * 0.044) < 1.23) & (abs(v - z) < 1.5))]
            for z in [4.5, 12, 19.5, 26, 34]
        ],
        "eaves": quant(
            (built | (cls == 1)) & (abs(u) < 7.49) & (abs(v - 0.6) < 0.31) & (y > 14)
        ),
        "ridge": quant(built & (abs(u) < 7) & (abs(v + 1.6) < 0.6), 0.88),
        "west": quant(built & (abs(u + 11.25) < 1.1) & (abs(v + 1.42) < 1.25), 0.95),
        "east": quant(
            (cls == 1) & (abs(u - 11.75) < 1.8) & (abs(v + 1.42) < 1.8), 0.99
        ),
        "gallery": quant(ground & (abs(u - 21) < 5) & (abs(v + 5.3) < 2)),
    }
    return {
        "tile": TILE,
        "sha256": DIGEST,
        "total": len(q),
        "church": church,
        "court": court,
        "garden": garden,
    }


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("folder", type=Path)
    cli.add_argument("--output", type=Path, default=DATA)
    args = cli.parse_args()
    args.output.write_text(json.dumps(controls(returns(args.folder)), indent=2) + "\n")
