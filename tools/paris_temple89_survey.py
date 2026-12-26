"""Reproduce the two roof sections and street heights for the Passage Vendôme."""

import argparse
import hashlib
from pathlib import Path

import laspy
import numpy as np
from paris_temple89 import FRAME, HIGH, LOW, LIGHTS

TILES = {
    "0653_6863": "2bc06b1c134de300747cfc6eeeefe33bf5ea8ea3de63ffed6608f82061e0004a",
    "0653_6864": "e19ef6abaffee5678ee73941695b488686c07a0021c2ca8fbc62cca3eed5b1f5",
}


def points(directory):
    for name, digest in TILES.items():
        path = directory / f"LHD_FXX_{name}_PTS_LAMB93_IGN69.copc.laz"
        with path.open("rb") as source:
            if hashlib.file_digest(source, "sha256").hexdigest() != digest:
                raise ValueError(f"Check IGN tile {name}")
        with laspy.CopcReader.open(path) as cloud:
            pts = cloud.query(
                bounds=laspy.copc.Bounds(
                    np.array([653271, 6863063]), np.array([653435, 6863180])
                )
            )
        xz = np.column_stack([np.asarray(pts.x) - 647900, 6862100 - np.asarray(pts.y)])
        yield np.column_stack(
            [FRAME.local(xz), np.asarray(pts.z) - 26.9, np.asarray(pts.classification)]
        )


def survey(directory):
    u, v, y, kind = np.vstack(list(points(directory))).T
    print("position,offset_m,points,median_y,model_y")

    def record(label, mask, offset, model):
        if mask.sum() < 10:
            raise ValueError(f"Too few returns at {label}")
        print(f"{label},{offset:.2f},{mask.sum()},{np.median(y[mask]):.3f},{model:.3f}")

    for name, a, b, h in (
        ("Béranger", -3.0, -0.4, HIGH),
        ("République", 58.0, 62.0, LOW),
    ):
        record(name, (kind == 2) & (a < u) & (u < b) & (abs(v) < 1.5), 0, h)
    for a, b, ridge, curb, arched in LIGHTS:
        # Median on the ridge and midway down both sides. Retain the
        # asymmetric real returns instead of mirroring the measurements.
        for off in (-1.0, 0.0, 1.0):
            eligible = (
                (u > a + 0.57)
                & (u < b - 0.57)
                & (abs(v - off) < 0.25)
                & (y > 16)
                & (y < 25)
            )
            t = abs(off) / 2
            factor = np.sqrt(1 - t * t) if arched else 1 - t
            record(
                "cintre" if arched else "pans",
                eligible,
                off,
                curb + (ridge - curb) * factor,
            )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    survey(parser.parse_args().directory)
