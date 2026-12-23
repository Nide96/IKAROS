"""Architectural response maps derived from two public Panoramax views.

The four quadrilaterals are restricted to building surfaces and pavement.
The raw photos and street imagery are never distributed. See docs/v58.
"""

import argparse
from pathlib import Path

import numpy as np
from paris_halles_photometry import ROOT, U, V, material, measure, write_layers

DIGESTS = {
    "hd135": "2a26f72516602461895feb49d54689ee1d175a9fbb04b8e3e3126241fee9b91e",
    "hd260": "28feac9f530ff2477defc6cce971d08289ee37f9b95e3c50e4453dcea891143e",
}


def sample(directory, name, corners, scale):
    # Solve the plane-to-pixel projective transform before resampling.
    rows, target = [], []
    for (u, v), (x, y) in zip(((0, 0), (1, 0), (1, 1), (0, 1)), corners, strict=True):
        rows.extend(
            ([u, v, 1, 0, 0, 0, -x * u, -x * v], [0, 0, 0, u, v, 1, -y * u, -y * v])
        )
        target.extend((x, y))
    a, b, c, d, e, f, g, h = np.linalg.solve(rows, target)
    w = (1.0 + g * U + h * V) / scale
    return measure(
        directory, name, (a * U + b * V + c) / w, (d * U + e * V + f) / w, DIGESTS
    )


def build(directory, path):
    # The reference dimensions used for the clicks are 1152 and 1280 pixels.
    gallery = sample(
        directory, "hd260", [(700, 391), (793, 388), (793, 438), (700, 440)], 10 / 3
    )
    lancet = sample(
        directory, "hd135", [(261, 284), (350, 295), (349, 399), (260, 394)], 3
    )
    brick = sample(
        directory, "hd135", [(718, 226), (782, 207), (783, 384), (718, 392)], 3
    )
    paving = sample(
        directory, "hd135", [(717, 606), (951, 590), (1100, 658), (882, 704)], 3
    )
    # Mirror the stone along both axes to keep the fine-scale grain tileable.
    stone = paving[::2, ::2]
    stone = np.block([[stone, stone[:, ::-1]], [stone[::-1], stone[::-1, ::-1]]])
    write_layers(
        [
            material(gallery, 0.55),
            material(lancet, 0.9),
            material(brick, 0.81),
            material(stone, 1.27),
        ],
        path,
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument(
        "--output", type=Path, default=ROOT / "assets/paris/beaubourg.ikf"
    )
    args = parser.parse_args()
    build(args.directory, args.output)
