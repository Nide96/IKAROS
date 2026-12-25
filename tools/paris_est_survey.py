"""Download the public source layers for the east Paris offline builders.
This tool is never executed during compilation or play.
"""

import argparse
import csv
import hashlib
import sys
import time
from pathlib import Path

import paris_fetch as geo
from paris_toits import ign

TREES = (
    "https://opendata.paris.fr/api/explore/v2.1/catalog/datasets/les-arbres/exports/csv"
)
REGIONS = {"nation": (6120, -1024, 8192, 2048), "vincennes": (8172, -1024, 10240, 2048)}


def fetch_east(folder, section):
    folder.mkdir(parents=True, exist_ok=True)
    geo.DATA = folder
    geo.REGIONS = dict(geo.REGIONS, **REGIONS)
    for name in (
        ("troncon_de_route", "batiment") if section == "nation" else ("batiment",)
    ):
        geo.vectors(name, section)
    for k in ("MNT", "MNH", "rgb"):
        for i in (8, 9) if section == "nation" else (10, 11):
            for j in (3, 4, 5):
                geo.terrain((k, i, j))
                time.sleep(0.31)
    if section == "nation":
        geo.fetch(
            folder / "les-arbres.csv",
            TREES,
            {
                "select": "geo_point_2d,hauteurenm,genre,circonferenceencm,domanialite",
                "where": "in_bbox(geo_point_2d,48.837,2.371,48.868,2.403)",
                "delimiter": ";",
            },
            lambda b: len(b) > 10000 and b"geo_point_2d" in b[:512],
        )


TILES = ((655, 6862), (655, 6861), (653, 6862))
# East, south, capture radius in the game's metric coordinate system.
CHECKS = {
    "dalou": (7769.6, 1003.1, 10.0),
    "trone_nord": (7958.96, 1009.5, 8.0),
    "trone_sud": (7953.71, 1050.0, 8.0),
    "pavillon_nord": (7984.0, 982.0, 12.0),
    "pavillon_sud": (7967.0, 1084.0, 12.0),
    "juillet": (5808.974, 456.467, 4.0),
    "place_ouest": (5790.0, 470.0, 2.0),
    "place_est": (5831.0, 456.0, 2.0),
    "escalier_haut": (5779.0, 547.0, 3.0),
    "escalier_cote": (5787.0, 560.0, 2.0),
    "viaduc": (5774.0, 594.0, 3.0),
}


def lasers(folder):
    folder.mkdir(parents=True, exist_ok=True)
    expected = ign.manifest("lidar.sha256")
    for i, j in TILES:
        name = ign.name(i, j)
        if not (folder / name).is_file():
            geo.fetch(
                folder / name,
                ign.RELEASE + name,
                {},
                lambda b, digest=expected[name]: (
                    b[:4] == b"LASF" and hashlib.sha256(b).hexdigest() == digest
                ),
            )
            time.sleep(1.05)
        ign.confirm(folder / name, expected[name])


def measure(folder):
    # All return classes, including statues, parapets and technical equipment.
    import laspy
    import numpy as np

    expected = ign.manifest("lidar.sha256")
    sample = {key: [] for key in CHECKS}
    for i, j in TILES:
        filename = ign.name(i, j)
        ign.confirm(folder / filename, expected[filename])
        with laspy.open(folder / filename) as src:
            for chunk in src.chunk_iterator(600000):
                x = np.asarray(chunk.x) - geo.E
                z = geo.N - np.asarray(chunk.y)
                for key, (a, b, r) in CHECKS.items():
                    if not i - 1 <= (a + geo.E) * 0.001 <= i + 2:
                        continue
                    mask = (x - a) ** 2 + (z - b) ** 2 <= r * r
                    if mask.any():
                        sample[key].append(np.asarray(chunk.z)[mask] - 26.9)
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(
        (
            "site",
            "x_m",
            "z_m",
            "radius_m",
            "samples",
            "p05_m",
            "median_m",
            "p95_m",
            "p99_m",
            "max_m",
        )
    )
    for name, points in sample.items():
        h = np.concatenate(points)
        if h.size < 20:
            raise ValueError(f"{name}: not enough returns")
        writer.writerow(
            (
                name,
                *CHECKS[name],
                h.size,
                *np.percentile(h, [5, 50, 95, 99, 100]).round(2),
            )
        )


def inventory(folder):
    for p in sorted(folder.iterdir()):
        if p.is_file() and p.name.startswith(
            ("MNT-", "MNH-", "rgb-", "batiment-", "LHD_", "les-arbres", "troncon_")
        ):
            with p.open("rb") as f:
                print(hashlib.file_digest(f, "sha256").hexdigest(), p.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, required=True)
    parser.add_argument("layer", choices=(*REGIONS, "lidar", "inventory", "measure"))
    args = parser.parse_args()
    if args.layer == "lidar":
        lasers(args.data)
    elif args.layer == "inventory":
        inventory(args.data)
    elif args.layer == "measure":
        measure(args.data)
    else:
        fetch_east(args.data, args.layer)
