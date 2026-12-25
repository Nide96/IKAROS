"""Reproduce the bridge checks in docs/v76 from IGN LiDAR HD COPC tiles.

Optional offline tool. Requires NumPy and laspy with a LAZ backend.
All sample coordinates and distances are metres. Positive offset is to
the right of the oriented axis in the map (Z south). No point cloud
or third-party photograph is embedded in the game.
"""

import argparse
import csv
from collections import defaultdict
from pathlib import Path

import laspy
import numpy as np

EAST, NORTH, LEVEL = 647900, 6862100, 26.9
AXES = {
    "debilly": ((488, -694), (551, -571)),
    "rouelle": ((-618, 460), (-530, 492)),
    "viaduc": ((5765, 1474), (5658, 1565)),
    "senghor": ((2586, -593), (2524, -468)),
    "tournelle": ((4833, 679), (4770, 785)),
    "invalides": ((1507, -810), (1510, -663)),
    "notre-dame": ((4325, 60), (4288, 158)),
    "marie": ((4971, 444), (4920, 536)),
    "gaulle": ((5875, 1567), (5711, 1697)),
    "carrousel": ((3182, -318), (3126, -171)),
    "sully-g": ((5060, 793), (4922, 857)),
    "sully-d": ((5231, 717), (5142, 755)),
    "arcole": ((4475, 136), (4430, 226)),
    "michel": ((4027, 318), (3993, 365)),
    "change": ((4194, -5), (4153, 97)),
    "petit": ((4187, 415), (4175, 445)),
    "philippe": ((4757, 327), (4698, 421)),
    "archeveche": ((4530, 596), (4504, 659)),
    "louis": ((4575, 502), (4640, 482)),
    "double": ((4298, 491), (4281, 525)),
    "grenelle": ((-805, 644), (-643, 802)),
    "garigliano": ((-1683, 1872), (-1511, 1993)),
    "austerlitz": ((5641, 1314), (5507, 1428)),
}
# Station, offset, half-length, half-width of the diagnostic windows.
CHECKS = {
    "debilly": [(60, -4.6, 3, 0.64), (60, 4.6, 3, 0.64)],
    "rouelle": [(48, 0, 4, 9)],
    "viaduc": [(75, 0, 5, 7)],
    "invalides": [(74, -10.38, 2, 1.52), (74, 10.38, 2, 1.52)],
    "tournelle": [(101.5, -17.35, 1, 1.12)],
    "senghor": [
        (s, z, 1, 1.6) for s in (28, 40, 52, 62, 76, 88, 100) for z in (0, 4.1)
    ],
}


def windows():
    for key, (a, b) in AXES.items():
        delta = np.subtract(b, a)
        length = np.linalg.norm(delta)
        u = delta / length
        v = u[::-1] * [-1, 1]
        for fraction in (0.25, 0.5, 0.75):
            yield key, "deck", length * fraction, 0.0, 1.5, 1.9, a, u, v
        for station, offset, ds, dt in CHECKS.get(key, ()):
            yield key, "detail", station, offset, ds, dt, a, u, v


def survey(source, path):
    tiles = defaultdict(list)
    samples = list(windows())
    heights = [[] for _ in samples]
    for i, (_, _, s, t, ds, dt, a, u, v) in enumerate(samples):
        centre = a + s * u + t * v + [EAST, -NORTH]
        extent = ds * abs(u) + dt * abs(v)
        x0, z0 = np.floor((centre - extent) / 1000).astype(int)
        x1, z1 = np.floor((centre + extent) / 1000).astype(int)
        for x in range(x0, x1 + 1):
            for z in range(z0, z1 + 1):
                tiles[f"LHD_FXX_{x:04}_{-z}_PTS_LAMB93_IGN69.copc.laz"].append(i)
    for name in sorted(tiles):
        print(name, flush=True)
        with laspy.open(source / name) as archive:
            for chunk in archive.chunk_iterator(1000000):
                x = np.asarray(chunk.x) - EAST
                z = NORTH - np.asarray(chunk.y)
                for i in tiles[name]:
                    _, _, s, t, ds, dt, a, u, v = samples[i]
                    cx, cz = a + s * u + t * v
                    outer = (np.abs(x - cx) < ds + dt) & (np.abs(z - cz) < ds + dt)
                    if not outer.any():
                        continue
                    p = np.column_stack((x[outer], z[outer])) - a
                    y = np.asarray(chunk.z[outer]) - LEVEL
                    # Keep unclassified steel, exclude high vegetation.
                    keep = (
                        (np.abs(p @ u - s) < ds)
                        & (np.abs(p @ v - t) < dt)
                        & (y > 0)
                        & (np.asarray(chunk.classification[outer]) != 5)
                    )
                    if keep.any():
                        heights[i].append(y[keep])
    rows = []
    for sample, matches in zip(samples, heights, strict=True):
        key, feature, s, t, ds, dt, a, u, v = sample
        x, z = a + s * u + t * v
        if not matches:
            raise ValueError(f"No returns at {key} {s:.2f} {t:.2f}")
        points = np.concatenate(matches)
        q = np.quantile(points, [0.50, 0.95, 0.985, 1.0])
        rows.append(
            [
                key,
                feature,
                f"{s:.3f}",
                t,
                ds,
                dt,
                len(points),
                *(f"{value:.2f}" for value in q),
                f"{x:.4f}",
                f"{z:.4f}",
                f"{u[0]:.9f}",
                f"{u[1]:.9f}",
            ]
        )
    with path.open("x", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        writer.writerow(
            (
                "section feature station_m offset_m half_length_m half_width_m count "
                "p50_m p95_m p98_5_m max_m x_m z_m axis_x axis_z"
            ).split()
        )
        writer.writerows(rows)
    print(f"{len(rows)} windows in {len(tiles)} tiles")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=Path(".work/toits-paris/lidar"))
    cli.add_argument("output", type=Path)
    opt = cli.parse_args()
    survey(opt.source, opt.output)
