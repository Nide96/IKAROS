"""Recheck the roof intervals and the five street thresholds from the IGN source."""

import argparse
import hashlib
from pathlib import Path

import laspy
import numpy as np
from paris_boulevards_survey import TILE, DIGEST
from paris_vivienne import C, D, halls


def survey(source):
    tile = source / TILE
    with tile.open("rb") as file:
        if hashlib.file_digest(file, "sha256").hexdigest() != DIGEST:
            raise ValueError(f"Unexpected tile {tile}")
    with laspy.CopcReader.open(tile) as cloud:
        points = cloud.query(
            bounds=laspy.copc.Bounds(
                np.array([651460, 6863060]), np.array([651620, 6863260])
            )
        )
    xz = np.column_stack(
        [np.asarray(points.x) - 647900, 6862100 - np.asarray(points.y)]
    )
    y = np.asarray(points.z) - 26.9
    ground = np.asarray(points.classification) == 2
    print("way,section,from_m,to_m,count,median_y,model_y")

    def record(way, key, a, b, selection, model):
        if selection.sum() < 10:
            raise ValueError(f"Too few returns at {way} {key}")
        measured = np.median(y[selection])
        print(
            f"{way},{key},{a:.2f},{b:.2f},{selection.sum()},{measured:.3f},{model:.3f}"
        )

    for way, f in zip(
        (220149430, 220149430, 220149429, 220149427, 220149427), halls(), strict=True
    ):
        u, v = f.local(xz).T
        for a, b, top, _ in f.lights:
            record(
                way,
                "ridge",
                a,
                b,
                (u > a + 0.38) & (u < b - 0.38) & (abs(v) < 0.40) & (y > 12) & (y < 25),
                top,
            )
        for end, (s, _) in f.fronts.items():
            record(
                way, "street", s, s, ground & ((u - s) ** 2 + v * v < 16), f.floor(s)
            )
    radius = np.linalg.norm(xz - C[1], axis=1)
    record(220149427, "rotunda", D, D, ground & (radius < 4), 9.47)
    record(220149427, "crown", D, D, (radius < 1.6) & (y > 18) & (y < 26), 23.96)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    survey(cli.parse_args().directory)
