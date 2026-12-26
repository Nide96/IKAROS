"""Profil IGN des rues du 10e. Mesures en mètres dans le repère du jeu."""

import argparse
import csv
from math import floor, ceil, hypot
from pathlib import Path
import laspy
import numpy as np

# Origin, second point on the axis and final station. See docs/v90/gares.md.
AXES = dict(
    haendel=(5659.15, -2262.82, 5716.96, -2275.01, 68),
    leon=(4690.15, -2018.5, 4707.72, -2012.53, 39),
    fenelon=(4517.34, -2345.45, 4519.62, -2355.52, 40),
    bossuet=(4589.35, -2332.14, 4590.41, -2344.94, 36),
    follereau=(5456.14, -2126.92, 5471.25, -2153.21, 36),
    avenue=(5390.13, -2184.13, 5398.12, -2187.66, 18),
    goublier=(4891.94, -1502.7, 4881.36, -1506.92, 21),
    magenta=(5083.22, -1788.64, 5086.58, -1801.29, 24),
    dubail=(5065.59, -1878.58, 5058.72, -1882.57, 16),
    industrie=(4699.95, -1577.83, 4688.96, -1581.99, 16),
)


def points(directory, x, z, span):
    east, north = 647900 + x, 6862100 - z
    bounds = laspy.copc.Bounds(
        np.array([east - span, north - span]), np.array([east + span, north + span])
    )
    for i in range(floor((east - span) / 1000), floor((east + span) / 1000) + 1):
        for j in range(ceil((north - span) / 1000), ceil((north + span) / 1000) + 1):
            path = directory / f"LHD_FXX_{i:04d}_{j}_PTS_LAMB93_IGN69.copc.laz"
            with laspy.CopcReader.open(path) as reader:
                p = reader.query(bounds=bounds)
            yield np.column_stack(
                (
                    np.asarray(p.x) - east,
                    north - np.asarray(p.y),
                    np.asarray(p.z) - 26.9,
                )
            )


def survey(directory, dest):
    with dest.open("w", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["site", "axe_m", "travers_m", "echos", "p15_m", "p85_m"])
        for name, (x, z, x1, z1, end) in AXES.items():
            first = -38 if name == "industrie" else -10
            X, Z, Y = np.vstack(
                list(points(directory, x, z, max(abs(first), end) + 8))
            ).T
            length = hypot(x1 - x, z1 - z)
            u, v = (x1 - x) / length, (z1 - z) / length
            a, b = X * u + Z * v, Z * u - X * v
            for i in range(first, end, 2):
                use = abs(a - i) < 1
                for j in range(-6, 7):
                    y = Y[use & (abs(b - j) < 0.5)]
                    values = np.percentile(y, [15, 85]).round(3) if len(y) else ("", "")
                    writer.writerow([name, i, j, len(y), *values])


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    cli.add_argument("dest", type=Path)
    args = cli.parse_args()
    survey(args.directory, args.dest)
