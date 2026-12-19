"""Compare matching in-game vertical rays with IGN MNT + MNH at cell centres."""

import argparse
import csv
import io
import subprocess
from pathlib import Path

import numpy as np
import shapely as sh
from paris_lidar import TILES, footprints
from paris_pack import DATA, DATUM, ROOT, E, N, raster, sample
from shapely.geometry import shape


def samples():
    cells = []
    buildings = []
    for feature in footprints():
        poly = shape(feature["geometry"])
        inside = sh.transform(poly, lambda p: (p - [E, N]) * [1, -1]).buffer(-1.5)
        if inside.is_empty:
            continue
        # Same 3 m grid even if this footprint falls back to the legacy mesh.
        l, t, r, b = np.ceil((np.array(inside.bounds) - 0.5) / 3)
        x, z = np.meshgrid(np.arange(l, r) * 3 + 0.5, np.arange(t, b) * 3 + 0.5)
        keep = sh.contains_xy(inside, x, z)
        cells.append(np.column_stack((x[keep], z[keep])))
        buildings.extend([feature["properties"]["key"]] * len(cells[-1]))
    p = np.concatenate(cells)
    mnh = sample(raster("MNH"), p)
    mnt = sample(raster("MNT"), p)
    valid = (mnh > 2.4) & (mnh < 165) & (mnt > 26) & (mnt < 170)
    x, z = p.T
    order = np.lexsort((x, z, x // 48, z // 48))
    ids = order[valid[order]]
    return p[ids], (mnt + mnh - DATUM)[ids], np.asarray(buildings)[ids]


def measure(directory, probe, points, reference):
    query = io.StringIO()
    np.savetxt(query, points, fmt="%.1f")
    result = subprocess.run(
        [probe],
        input=query.getvalue(),
        cwd=directory,
        text=True,
        capture_output=True,
        check=True,
    )
    rows = np.loadtxt(
        [s[6:] for s in result.stdout.splitlines() if s.startswith("probe ")]
    )
    if not np.array_equal(rows[:, :2], points):
        raise ValueError(f"{directory}: incomplete survey")
    error = np.abs(rows[:, 2] - reference)
    median, p90 = np.quantile(error, [0.5, 0.9])
    print(f"{directory}: {len(rows)} samples, median {median:.3f} m, P90 {p90:.3f} m")
    print(f"  <1 m: {(error < 1).sum()}, >3 m: {(error > 3).sum()}")
    return rows[:, 2]


def review(path, points, reference, buildings, old, new):
    """Recheck the largest regressions against classified returns, not the raster."""
    import laspy

    increase = np.abs(new - reference) - np.abs(old - reference)
    indices = np.flatnonzero(increase > 3)
    indices = indices[np.argsort(-increase[indices])]
    # Grid centres are 3 m apart. A return within 60 cm can only match one.
    # The covered area is less than 10,000 grid rows high.
    keys = np.rint((points[indices] - 0.5) / 3).astype(int) @ [10000, 1]
    hits = {key: [] for key in keys}
    for tile in TILES:
        source = DATA / "lidar" / f"LHD_FXX_{tile}_PTS_LAMB93_IGN69.copc.laz"
        with laspy.open(source) as stream:
            for part in stream.chunk_iterator(1_000_000):
                building = np.asarray(part.classification) == 6
                x = np.asarray(part.x)[building] - E - 0.5
                z = N - np.asarray(part.y)[building] - 0.5
                a, b = np.rint(x / 3), np.rint(z / 3)
                close = (x - 3 * a) ** 2 + (z - 3 * b) ** 2 <= 0.6**2
                key = (10000 * a[close] + b[close]).astype(int)
                height = np.asarray(part.z)[building][close] - DATUM
                for k, h in zip(key, height):
                    if k in hits:
                        hits[k].append(h)
    paired = confirmed = 0
    with path.open("w", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        writer.writerow(
            [
                "bati",
                "x",
                "z",
                "avant_m",
                "apres_m",
                "grille_m",
                "hausse_ecart_m",
                "retours_bati",
                "mediane_lidar_m",
                "hausse_sup_3m_confirmee",
            ]
        )
        for i, key in zip(indices, keys):
            heights = hits[key]
            value, match = "", ""
            if len(heights) >= 4:
                median = np.median(heights)
                value = f"{median:.2f}"
                paired += 1
                worse = abs(new[i] - median) - abs(old[i] - median) > 3
                match = "oui" if worse else "non"
                confirmed += int(worse)
            writer.writerow(
                [
                    buildings[i],
                    *points[i],
                    f"{old[i]:.2f}",
                    f"{new[i]:.2f}",
                    f"{reference[i]:.2f}",
                    f"{increase[i]:.2f}",
                    len(heights),
                    value,
                    match,
                ]
            )
    print(
        f"{path}: {len(indices)} flagged, {paired} with enough returns, {confirmed} above 3 m in both comparisons"
    )


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument(
        "maps",
        type=Path,
        nargs="*",
        default=[ROOT],
        help="Game directories containing assets/paris",
    )
    cli.add_argument(
        "--review",
        type=Path,
        help="Compare two maps to cached LAZ and write a review CSV",
    )
    args = cli.parse_args()
    if args.review and len(args.maps) != 2:
        cli.error("--review requires the previous and current game directories")
    probe = DATA.parent / "paris_probe"
    subprocess.run(
        [
            "c++",
            "-std=c++20",
            "-O3",
            "-I",
            ROOT / "src",
            ROOT / "tools/paris_probe.cpp",
            "-lz",
            "-pthread",
            "-o",
            probe,
        ],
        check=True,
    )
    points, reference, buildings = samples()
    results = [measure(directory, probe, points, reference) for directory in args.maps]
    if args.review:
        review(args.review, points, reference, buildings, *results)
