"""Profil des porches et des toits du Sentier dans le repère du jeu."""

import argparse
import csv
import sys
from itertools import pairwise
from pathlib import Path

import numpy as np
from paris_marais90_survey import points
from paris_seuils_sentier92 import axes


def survey(folder):
    out = csv.writer(sys.stdout)
    out.writerow(("voie", "tronçon", "distance", "retours", "p10", "p80", "médiane_classe_2"))
    for name, line in axes.items():
        cloud = points(folder, line)
        # Both glass roofs are measured along the straightened mall.
        if name == "Ponceau":
            line = (line[0], line[-1])
        for i, (a, b) in enumerate(pairwise(line)):
            d = np.subtract(b, a)
            length = np.linalg.norm(d)
            u, v = d / length
            x, z = ((cloud[:, :2] - a) @ np.array([[u, -v], [v, u]])).T
            for t in range(-2, round(length) + 3):
                rows = cloud[(abs(z) < 0.75) & (abs(x - t) < 0.5)]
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
