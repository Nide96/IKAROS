"""Reproduire les coupes longitudinales du IIIe depuis les dalles IGN HD locales."""

import argparse
import csv
from itertools import pairwise
from pathlib import Path
import sys

import laspy
import numpy as np
from paris_marais90 import axes


def points(folder, path):
    x, z = np.min(path, axis=0) - 4
    X, Z = np.max(path, axis=0) + 4
    clip = laspy.copc.Bounds(
        np.array([647900 + x, 6862100 - Z]), np.array([647900 + X, 6862100 - z])
    )
    chunks = []
    for i in range(int((647900 + x) // 1000), int((647900 + X) // 1000) + 1):
        for j in range(int((6862100 - Z) // 1000) + 1, int((6862100 - z) // 1000) + 2):
            tile = folder / f"LHD_FXX_{i:04d}_{j}_PTS_LAMB93_IGN69.copc.laz"
            with laspy.CopcReader.open(tile) as reader:
                g = reader.query(bounds=clip)
            chunks.append(
                np.column_stack(
                    [
                        np.asarray(g.x) - 647900,
                        6862100 - np.asarray(g.y),
                        np.asarray(g.z) - 26.9,
                        np.asarray(g.classification),
                    ]
                )
            )
    return np.vstack(chunks)


def survey(folder):
    out = csv.writer(sys.stdout)
    out.writerow(("voie", "troncon", "distance", "retours", "p10", "p80", "mediane_classe_2"))
    for name, path in axes.items():
        cloud = points(folder, path)
        for i, (a, b) in enumerate(pairwise(path)):
            d = np.subtract(b, a)
            length = np.linalg.norm(d)
            u, v = d / length
            along, lateral = ((cloud[:, :2] - a) @ np.array([[u, -v], [v, u]])).T
            for t in range(-2, round(length) + 3):
                rows = cloud[(abs(lateral) < 0.75) & (abs(along - t) < 0.5)]
                floor = rows[rows[:, 3] == 2, 2]
                quantiles = (
                    np.round(np.percentile(rows[:, 2], [10, 80]), 2) if len(rows) else ("", "")
                )
                out.writerow(
                    (
                        name,
                        i,
                        t,
                        len(rows),
                        *quantiles,
                        round(np.median(floor), 2) if len(floor) else "",
                    )
                )


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("folder", type=Path)
    survey(cli.parse_args().folder)
