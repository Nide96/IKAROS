"""Visible skyline beyond the Trône columns. This does not move the flight limit."""

import argparse
from collections import defaultdict
from pathlib import Path

import numpy as np
from paris_faubourg import (
    EAST,
    LAYERS,
    NORTH,
    ROOT,
    Overlay,
    buildings,
    emit,
    ground_model,
    imagery,
    raster,
    terrain,
)
from scipy import ndimage as ndi


def distant_trees(patch, ground, canopy, colors, occupied):
    """Keep greenness and height maxima outside buildings near the street horizon.
    These are canopy proxies, not surveyed individual municipal trees."""
    r, g, b = colors.astype("f").transpose(2, 0, 1)
    take = (g > 0.5 * (r + b) + 12) & (g > 52) & (canopy > 4.5) & (canopy < 24.0)
    take &= ndi.maximum_filter(occupied, 7) == 0
    values = ndi.gaussian_filter(np.where(take, canopy, 0.0), 1.8)
    peaks = (values > 3.1) & (ndi.maximum_filter(values, 11) == values)
    rng = np.random.default_rng(75020)
    groups = defaultdict(list)
    for i, j in zip(*np.where(peaks)):
        if not (21 <= j < 768 and 21 <= i < 2795):
            continue
        x, z = EAST + j + 0.5, NORTH + i + 0.5
        groups[j // 128, i // 128].append(
            [
                x,
                ground[i, j] - 0.47,
                z,
                min(21.0, max(5.0, values[i, j] * 1.17)) * 0.097,
                rng.uniform(0.0, np.pi * 2),
                *rng.uniform(0.88, 1.10, 3),
                int(rng.integers(5, 8)),
            ]
        )
    for key in sorted(groups):
        emit(patch, 3, np.array(groups[key], "<f4"))
    print("Canopy proxies", sum(map(len, groups.values())))


def main(data, out):
    patch = Overlay(ROOT, (*LAYERS, "faubourg.ikh", "nation.ikh", "arsenal.ikh"))
    columns = (10, 11)
    colors = imagery(data, None, columns[0])
    ground = ground_model(data, columns)
    canopy = raster(data, "MNH", columns)
    terrain(patch, ground, colors, ground_model(data))
    occupancy = buildings(data, ground, canopy, patch, skyline=True)
    distant_trees(patch, ground, canopy, colors, occupancy)
    patch.save(out / "vincennes.ikh")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, required=True)
    parser.add_argument("--out", type=Path, default=ROOT)
    args = parser.parse_args()
    main(args.data, args.out)
