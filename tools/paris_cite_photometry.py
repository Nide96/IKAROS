"""Directional microrelief of four Etalab 2.0 architectural samples.

Only the high-pass response and slopes are stored. No full photo or
colour sample is distributed. The original photograph names, dates
and sources are listed in docs/v60/cite.md and assets/paris/NOTICE.txt.
"""

import argparse
from pathlib import Path

import numpy as np
from paris_halles_photometry import ROOT, U, V, material, measure, write_layers

DIGESTS = {
    "sc41": "a19aa14db40a7df151fb037ce3653edf2743e3a50dca7767d92712478002be51",
    "rep167": "0a6d5f26003e2e262cf9cc5e18eeb7ed1d966ec863b5cde7a2d96dd84ea4e7f8",
    "bourse322": "f945009fcfaf9906520409771881b73bfa9a17e864635fde25d42231466a75e4",
}


def perspective(directory, name, corners, gain):
    # Back-project each texel, using a local plane for the carved surface.
    p = np.asarray(corners)
    rows = []
    for (x, y), (a, b) in zip([(0, 0), (1, 0), (1, 1), (0, 1)], p, strict=True):
        rows.extend(
            ([x, y, 1, 0, 0, 0, -x * a, -y * a], [0, 0, 0, x, y, 1, -x * b, -y * b])
        )
    a, b, c, d, e, f, g, h = np.linalg.solve(rows, p.ravel())
    den = g * U + h * V + 1
    return material(
        measure(
            directory,
            name,
            (a * U + b * V + c) / den,
            (d * U + e * V + f) / den,
            DIGESTS,
        ),
        gain,
    )


def portico(directory, x, y):
    # Translate rectilinear pick coordinates back to the full 360 view.
    # Roll zero, pitch .218 rad, 74 degree horizontal field.
    a = np.arctan2(3887.45 - 3821.79, -655.97 + 632.21) - np.deg2rad(17)
    scale = np.tan(np.deg2rad(37)) / 512
    x, y = (x - 512) * scale, (y - 350) * scale
    tilt = 0.218
    z = y * np.sin(tilt) + np.cos(tilt)
    longitude = a + np.arctan2(x, z)
    latitude = np.arctan2(y * np.cos(tilt) - np.sin(tilt), np.hypot(x, z))
    return measure(
        directory,
        "bourse322",
        6144 + longitude * (6144 / np.pi),
        3072 + latitude * (6144 / np.pi),
        DIGESTS,
    )


def build(directory, output):
    # A limestone shaft at the east end of the chapel. The second sample
    # covers only the bronze relief on the back of the plinth.
    pier = perspective(
        directory, "sc41", [(1231, 996), (1257, 997), (1242, 1150), (1217, 1149)], 1.42
    )
    tablet = perspective(
        directory,
        "rep167",
        [(1533, 1134), (1614, 1136), (1612, 1178), (1533, 1177)],
        2.04,
    )
    frieze = portico(directory, 668 + 60 * U, 354 + 17 * V + 3 * U)
    tympanum = portico(directory, 351 + 254 * U, 157 + 46 * V)
    mask = np.clip((V - 2 * abs(U - 0.5)) * 15.0, 0.0, 1.0)
    write_layers(
        (pier, tablet, material(frieze, 1.51), material(tympanum, 0.96, mask)), output
    )


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("directory", type=Path)
    p.add_argument("--output", type=Path, default=ROOT / "assets/paris/cite.ikf")
    args = p.parse_args()
    build(args.directory, args.output)
