"""Relevés du LiDAR HD IGN des deux porches et des paliers de Follereau."""

import argparse
import csv
from pathlib import Path

import numpy as np
from paris_foy89 import Strip
from paris_gares90_survey import points

# Axes des voies OSM. Abscisse et décalage sont en mètres.
AXES = {
    "porche": ((5434.25, -2178.05), (5442.44, -2193.33), 20),
    "passerelle": ((5424.38, -2178.09), (5426.57, -2182.47), 9),
    "escalier_nord": ((5467.29, -2146.31), (5474.49, -2142.18), 9),
    "escalier_sud": ((5463.38, -2139.52), (5470.51, -2135.35), 9),
    "allee": ((5456.14, -2126.92), (5471.25, -2153.21), 33),
    "promenade": ((5476.63, -2152.91), (5484.55, -2166.04), 19),
    "rodhain": ((5478.15, -2178.84), (5484.41, -2175.11), 12),
    "bassin": ((5435.24, -2150.67), (5440.24, -2150.67), 6),
}


def survey(directory, dest):
    x, z, y = np.vstack(list(points(directory, 5450, -2160, 60))).T
    coords = np.column_stack((x + 5450, z - 2160))
    with dest.open("w", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["site", "axe_m", "travers_m", "echos", "p12_m", "p88_m"])
        for name, (a, b, last) in AXES.items():
            frame = Strip(a, b, (-6, -6, last, 8), [])
            u, v = frame.local(coords).T
            for i in range(-6, last + 1):
                band = abs(u - i) < 0.5
                values = y[band]
                offsets = v[band]
                for j in range(-6, 9):
                    rows = values[abs(offsets - j) < 0.5]
                    levels = (
                        np.percentile(rows, [12, 88]).round(3)
                        if len(rows)
                        else ("", "")
                    )
                    writer.writerow([name, i, j, len(rows), *levels])


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    cli.add_argument("dest", type=Path)
    args = cli.parse_args()
    survey(args.directory, args.dest)
