"""Measure the portal and two stage fronts in the original IGN HD returns."""

import argparse
import hashlib
import json
from pathlib import Path

import laspy
import numpy as np
from paris_navarre import DATA, EAST, NAV, WEST

TILES = {
    6862: "c2d222a761de157bf312c2bcbeff7cf454c73c551c1c88206c2ace4124be0ccd",
    6863: "bf4979640dd36f2cfcab89d81955326dcb23e5dc87c67c3eb6845ad4a198b3e1",
}


def returns(folder):
    rows = []
    for tile, digest in TILES.items():
        path = folder / f"LHD_FXX_0652_{tile}_PTS_LAMB93_IGN69.copc.laz"
        with path.open("rb") as f:
            if hashlib.file_digest(f, "sha256").hexdigest() != digest:
                raise ValueError(f"Unexpected tile {tile}")
        with laspy.open(path) as f:
            for c in f.chunk_iterator(1000000):
                x, z = np.asarray(c.x) - 647900, 6862100 - np.asarray(c.y)
                idx = ((x > 4075) & (x < 4307) & (z > -115) & (z < 26)) | (
                    (x > 4134) & (x < 4166) & (z > -391) & (z < -346)
                )
                if idx.any():
                    rows.append(
                        np.column_stack(
                            [
                                x[idx],
                                z[idx],
                                np.asarray(c.z)[idx] - 26.9,
                                np.asarray(c.classification)[idx],
                            ]
                        )
                    )
    return np.concatenate(rows)


def controls(q):
    u, v = NAV.local(q[:, :2]).T
    y, c = q[:, 2:].T
    result = {"total": len(q), "ribs": []}
    for t in range(-24, 1):
        # Exclude the glass lift beside the western end of the canopy.
        points = (abs(u) < 9.2) & (abs(v - t) < 0.46) & (y > 11.8) & (y < 13.55)
        if t < -19:
            points &= u < 6
        if points.sum() < 25:
            raise ValueError(f"No rib {t}")
        left, right = np.quantile(u[points], [0.01, 0.99])
        edge, crown = np.quantile(y[points], [0.10, 0.90])
        result["ribs"].append([t, *np.round([left, right, edge, crown], 3)])
    for name, f, drum in [("west", WEST, -12.0), ("east", EAST, -7.0)]:
        u, v = f.local(q[:, :2]).T

        def at(mask, frac):
            a = y[mask]
            if len(a) < 20:
                raise ValueError(f"No {name} control")
            return [int(len(a)), round(float(np.quantile(a, frac)), 3)]

        core = (abs(u) < 10) & (c == 6)
        result[name] = {
            "base": at((abs(u) < 20) & (c == 2) & (v > 3) & (v < 9), 0.5),
            "ledge": at(core & (v > -2.3) & (v < 0.6), 0.85),
            "attic": at(core & (v > drum + 0.8) & (v < -5), 0.75),
            "sill": at(core & (v > drum - 1.6) & (v < drum + 0.1), 0.85),
            "crest": at(core & (v > -22) & (v < drum) & (y < 42), 0.98),
        }
    return result


if __name__ == "__main__":
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("folder", type=Path)
    DATA.write_text(json.dumps(controls(returns(args.parse_args().folder)), indent=2) + "\n")
