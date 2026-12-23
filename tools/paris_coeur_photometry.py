"""Architectural response of three public panoramas, see docs/v59.

Only small stone and belfry patches are sampled. The corners are in the
original equirectangular images. Interpolate sight rays, not longitudes.
No street scene, face or colour imagery is shipped in the IKF.
"""

import argparse
from pathlib import Path

import numpy as np
from paris_halles_photometry import ROOT, U, V, material, measure, write_layers

DIGESTS = {
    "tour12": "57c7497bf4b1aa2eae0c304d18dcbf3c6870db2242f1b6ba62d37b50b28485d9",
    "inn129": "358f259a07d39355af87321fda0d02fc1470b4aba48c2e3739810531f41a58c4",
    "palm279": "83b6330b85728ea6c3994e0389561a643d95a7edd519f1189508d03bef39762c",
}

# The observation order matches material 38, tags 4..7, in the shared shader.
REGIONS = [
    (
        "tour12",
        5760,
        (4882, 548),
        [(177, 138), (192, 145), (141, 274), (122, 265)],
        0.69,
    ),
    ("tour12", 5760, (4882, 548), [(45, 668), (149, 719), (144, 745), (39, 694)], 0.94),
    (
        "inn129",
        12288,
        (2282, 2300),
        [(231, 586), (256, 584), (258, 638), (230, 639)],
        1.9,
    ),
    (
        "palm279",
        12288,
        (2001, 2240),
        [(360, 623), (450, 638), (448, 695), (359, 707)],
        1.48,
    ),
]


def sample(directory, name, width, offset, corners, gain):
    longitude, latitude = (np.array(corners) + offset).T * (2 * np.pi / width)
    directions = np.array(
        [
            np.sin(latitude) * np.cos(longitude),
            np.sin(latitude) * np.sin(longitude),
            np.cos(latitude),
        ]
    ).T
    # Intersect the rays with the local tangent plane. A homography maps a
    # square on the mesh into that plane for a rectified panel.
    center = directions.mean(axis=0)
    center /= np.linalg.norm(center)
    east = np.cross([0, 0, 1], center)
    east /= np.linalg.norm(east)
    basis = np.stack((east, np.cross(center, east)))
    plane = (directions @ basis.T) / (directions @ center)[:, None]
    rows = []
    for (u, v), (x, y) in zip([(0, 0), (1, 0), (1, 1), (0, 1)], plane, strict=True):
        rows.extend(
            ([u, v, 1, 0, 0, 0, -u * x, -v * x], [0, 0, 0, u, v, 1, -u * y, -v * y])
        )
    a, b, c, d, e, f, g, h = np.linalg.solve(rows, plane.ravel())
    scale = 1 + g * U + h * V
    x, y, z = (
        center[:, None, None]
        + east[:, None, None] * ((a * U + b * V + c) / scale)
        + basis[1, :, None, None] * ((d * U + e * V + f) / scale)
    )
    column = np.mod(np.arctan2(y, x) / (2 * np.pi), 1) * width
    row = np.arctan2(np.hypot(x, y), z) * width / (2 * np.pi)
    return material(measure(directory, name, column, row, DIGESTS), gain)


def build(directory, path):
    write_layers([sample(directory, *patch) for patch in REGIONS], path)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("directory", type=Path)
    p.add_argument("--output", type=Path, default=ROOT / "assets/paris/coeur.ikf")
    args = p.parse_args()
    build(args.directory, args.output)
