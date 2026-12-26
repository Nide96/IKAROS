"""Reproduce the two offline LHD profiles used for the 2nd arrondissement."""

from argparse import ArgumentParser
import csv
import hashlib
from pathlib import Path
import sys

import laspy
import numpy as np
from paris_boulevards_survey import DIGEST
from paris_sentier90 import DOORS, legs

# Local alerts v89. X, Z and unit direction of the corresponding OSM chord.
CAIRE = (
    (29976836, 4341.76, -1218.35, -0.92436, 0.38153),
    (1381330700, 4357.77, -1212.28, 0.35424, -0.93515),
    (29976836, 4400.29, -1242.54, -0.92084, 0.38995),
    (29920290, 4409.92, -1192.53, -0.37207, 0.92820),
    (1381330702, 4509.78, -1152.38, -0.33996, 0.94044),
    (1381330704, 4532.12, -1157.86, -0.96530, -0.26114),
)


def cloud(path, digest, lo, hi):
    with path.open("rb") as src:
        if hashlib.file_digest(src, "sha256").hexdigest() != digest:
            raise ValueError(f"Check LHD tile {path}")
    with laspy.CopcReader.open(path) as reader:
        data = reader.query(bounds=laspy.copc.Bounds(np.array(lo), np.array(hi)))
    points = np.column_stack(
        [np.asarray(data.x) - 647900, 6862100 - np.asarray(data.y)]
    )
    return points, np.asarray(data.z) - 26.9, np.asarray(data.classification) == 2


def survey(panoramas, caire, stream):
    report = csv.writer(stream, lineterminator="\n")
    report.writerow(
        ["voie", "u", "v", "retours", "sol_classe_2", "p10", "mediane", "p90"]
    )

    def row(name, t, d, sel):
        if sel.any():
            report.writerow(
                [
                    name,
                    t,
                    d,
                    int(sel.sum()),
                    int(ground[sel].sum()),
                    *np.round(np.percentile(y[sel], [10, 50, 90]), 3),
                ]
            )

    xy, y, ground = cloud(panoramas, DIGEST, [651620, 6863520], [651800, 6863695])
    for f in legs():
        u, v = f.frame.local(xy).T
        if f.key in DOORS:
            end = f.length if DOORS[f.key][2] > 0 else 0
            row("seuil-" + f.key, round(end, 2), 0, (abs(u - end) < 3) & (abs(v) < 2))
        for t in range(0, int(f.length) + 2, 2):
            for d in range(-2, 3):
                row(f.key, t, d, (abs(u - t) < 1) & (abs(v - d) < 0.5))
    xy, y, ground = cloud(
        caire,
        "389ffbc56a34b99f8bbf97d29826192de800638739313575315f882e240847ad",
        [652210, 6863230],
        [652480, 6863410],
    )
    for way, x, z, dx, dz in CAIRE:
        u, v = ((xy - [x, z]) @ np.array([[dx, -dz], [dz, dx]])).T
        for t in range(-4, 5):
            row(f"{way}@{x}", t, 0, (abs(u - t) < 0.5) & (abs(v) < 0.68))


if __name__ == "__main__":
    cli = ArgumentParser(description=__doc__)
    cli.add_argument("panoramas", type=Path, help="0651_6864 COPC")
    cli.add_argument("caire", type=Path, help="0652_6864 COPC")
    args = cli.parse_args()
    survey(args.panoramas, args.caire, sys.stdout)
