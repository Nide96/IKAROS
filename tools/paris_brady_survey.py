"""Reproduce Brady and rue d'Alsace height samples from the local IGN HD tiles."""

import argparse
import csv
import hashlib
from pathlib import Path
import sys

import laspy
import numpy as np

TILES = {
    6864: "389ffbc56a34b99f8bbf97d29826192de800638739313575315f882e240847ad",
    6865: "1a7b170a874353e48198d978f09ca91ca47e7878d12c7d832e068082c47f6f73",
}


def points(folder, tile, x, z, end_x, end_z):
    path = folder / f"LHD_FXX_0652_{tile}_PTS_LAMB93_IGN69.copc.laz"
    with path.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != TILES[tile]:
            raise ValueError(f"Vérifier la révision IGN de {path}")
    clip = laspy.copc.Bounds(
        np.array([647900 + x, 6862100 - end_z]), np.array([647900 + end_x, 6862100 - z])
    )
    with laspy.CopcReader.open(path) as cloud:
        rows = cloud.query(bounds=clip)
    return np.column_stack(
        (
            np.asarray(rows.x) - 647900,
            6862100 - np.asarray(rows.y),
            np.asarray(rows.z) - 26.9,
        )
    )


def sample(out, cloud, name, centre, along, half_width, half_length):
    delta = cloud[:, :2] - centre
    dx, dz = np.array(along) / np.linalg.norm(along)
    heights = cloud[
        (abs(delta @ [dx, dz]) < half_length) & (abs(delta @ [-dz, dx]) < half_width), 2
    ]
    stats = np.percentile(heights, [10, 50, 90]) if heights.size else [np.nan] * 3
    out.writerow([name, *np.round(centre, 3), len(heights), *np.round(stats, 3)])


def survey(folder):
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(["secteur", "x", "z", "retours", "p10", "mediane", "p90"])
    brady = points(folder, 6864, 4680, -1630, 4915, -1500)
    for name, p, q in [
        ("galerie", (4697.74, -1602.17), (4796.76, -1562.88)),
        ("rue", (4822.8, -1554.58), (4877.69, -1532.72)),
        ("porche", (4877.69, -1532.72), (4899.20, -1520.99)),
    ]:
        axis = np.subtract(q, p)
        length = np.linalg.norm(axis)
        for t in np.arange(-4 if name == "galerie" else 0, length + 3, 2):
            sample(out, brady, name, p + t * axis / length, axis, 0.5, 1)
    stairs = points(folder, 6865, 5000, -2340, 5070, -2240)
    for pt in [
        (5029.6, -2277.31),
        (5031.54, -2285.64),
        (5035.25, -2288.85),
        (5036.68, -2295.65),
        (5030.08, -2290.01),
        (5032.02, -2296.85),
        (5034.76, -2298.99),
    ]:
        sample(out, stairs, "alsace", pt, (1.94, -8.33), 0.75, 0.75)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("folder", type=Path)
    survey(cli.parse_args().folder)
