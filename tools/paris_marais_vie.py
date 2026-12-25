"""Refresh the seven transverse ground samples of each Marais walk from installed Paris tiles.

Route origins, directions, lengths and radii stay in marais_vie.hpp. This
offline pass changes only the packed level table and its index ranges.
"""

import argparse
import re
from pathlib import Path

import numpy as np
from paris_halles import ROOT, Overlay, nearby
from paris_hallespie import Ground


def terrain(source):
    order = (
        (ROOT.parents[1] / "src/metro.hpp")
        .read_text()
        .split("districtFiles{")[1]
        .split("};")[0]
    )
    patch = Overlay(source, re.findall(r'"([\w-]+\.ikh)"', order))
    tiles = []
    for i, layer, _, size, box, mesh in nearby(
        source, (4950, -710, 5670, 360), include_relief=False
    ):
        if layer == 0:
            tiles.append(patch.terrain(i, size, box, mesh)[2])
    return Ground(tiles)


def profile(ground, x, z, dx, dz, length, radius):
    distances = np.linspace(
        -radius, length + radius, round(10 * (length + 2 * radius)) + 1
    )
    lateral = np.linspace(-radius, radius, 7)
    levels = np.array(
        [
            [ground(x + dx * s - dz * d, z + dz * s + dx * d) for d in lateral]
            for s in distances
        ]
    )
    # Retain both ends. Recursively add the point with the largest vertical
    # residual, accounting for the storage precision at every iteration.
    keep = [0, len(distances) - 1]
    while True:
        where = np.rint(100 * distances[keep]).astype(int)
        mm = np.rint(1000 * levels[keep]).astype(int)
        fit = np.stack(
            [np.interp(distances, where * 0.01, rail * 0.001) for rail in mm.T], axis=1
        )
        error = abs(levels - fit).max(axis=1)
        if error.max() < 0.013:
            return [
                f"{{{s}, {{{', '.join(map(str, row))}}}}}" for s, row in zip(where, mm)
            ]
        index = int(error.argmax())
        if index in keep:
            raise ValueError(f"Unrepresentable ground error at {x}, {z}")
        keep.append(index)
        keep.sort()


def refresh(source):
    ground = terrain(source)
    template = (ROOT.parents[1] / "src/marais_vie.hpp").read_text()
    table = "inline constexpr city_walks::Level grades[]{\n"
    before, after = template.split(table)
    lines = []
    first = 0

    def update(match):
        nonlocal first
        params = re.findall(r"(-?\d+\.\d+)f", match["route"])
        grades = profile(ground, *map(float, params))
        for i in range(0, len(grades), 2):
            lines.append("    " + ", ".join(grades[i : i + 2]) + ",\n")
        start = first
        first += len(grades)
        return f"{match['route']}{start}, {len(grades)}"

    before, count = re.subn(
        r"(?P<route>    way\(.+?f, \d+, )\d+, \d+(?=, Activity::)", update, before
    )
    if count == 0 or count != before.count("    way("):
        raise ValueError("Missing or unreadable Marais routes")
    print(f"{count} routes, {first} sections")
    return before + table + "".join(lines) + "};\n" + after.split("};\n", 1)[1]


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--output", type=Path, required=True)
    args = cli.parse_args()
    args.output.write_text(refresh(args.source))
