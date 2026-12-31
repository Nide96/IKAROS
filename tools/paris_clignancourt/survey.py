"""Recheck elevations from the local IGN HD survey without a network request."""

import argparse
from pathlib import Path

import laspy
import numpy as np
from paris_clignancourt.build import local


def survey(folder):
    samples = []
    for east in (651, 652):
        src = folder / f"LHD_FXX_0{east}_6867_PTS_LAMB93_IGN69.copc.laz"
        with laspy.CopcReader.open(src) as f:
            points = f.query(
                laspy.copc.Bounds(
                    np.array([651928, 6866030, 0]), np.array([652024, 6866170, 160])
                )
            )
            samples.append(
                np.stack(
                    [
                        np.asarray(points.x) - 647900,
                        6862100 - np.asarray(points.y),
                        np.asarray(points.z) - 26.9,
                        np.asarray(points.classification),
                    ],
                    -1,
                )
            )
    a = np.concatenate(samples)
    u, v = local(a[:, :2]).T
    for name, x, z, w, d in [
        ("entry", 0, 2, 2, 2),
        ("nave", 0, -24, 2, 15),
        ("transept", 0, -52, 3, 3),
        ("tower", -0.368, -73.9, 3.8, 4.5),
    ]:
        area = (abs(u - x) < w) & (abs(v - z) < d)
        if name == "entry":
            area &= a[:, 3] == 2
        else:
            area &= a[:, 3] != 5
        row = a[area]
        print(
            name,
            len(row),
            "samples, elevation range",
            np.percentile(row[:, 2], [0, 50, 100]).round(2),
        )
        if name == "tower":
            highest = row[row[:, 2].argmax(), :3]
            print("tower, highest return (x,z,h)", highest.round(2))
            assert abs(highest[2] - 67.33) < 0.05


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    survey(parser.parse_args().folder)
