"""Resample Vendôme and adjacent sidewalks with docs/v88/sonde.cpp."""

import argparse
from itertools import pairwise
from math import ceil, dist
from pathlib import Path
import subprocess

import osmium
import pyproj

VENDOME = {56983282, 372486666}
SIDEWALKS = {
    1190148963,
    1190359359,
    1190359360,
    1175583773,
    1190149030,
    1175583774,
    1197103434,
    1190148964,
    1190148965,
    112563030,
    112563034,
    112563037,
    112563039,
    599974901,
    1188879159,
}


def stations(pbf):
    proj = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)
    ways = VENDOME | SIDEWALKS
    seen = set()
    for w in (
        osmium.FileProcessor(pbf)
        .with_locations()
        .with_filter(osmium.filter.EntityFilter(osmium.osm.WAY))
        .with_filter(osmium.filter.IdFilter(ways))
    ):
        seen.add(w.id)
        coords = [proj.transform(n.lon, n.lat) for n in w.nodes]
        for (xa, ya), (xb, yb) in pairwise(coords):
            length = dist((xa, ya), (xb, yb))
            if length < 2:
                continue
            dx, dz = (xb - xa) / length, (ya - yb) / length
            count = ceil(length / 3)
            for i in range(count):
                t = 1 + (length - 2) * i / (count - 1) if count > 1 else length / 2
                yield w.id, xa - 647900 + t * dx, 6862100 - ya + t * dz, dx, dz
    if seen != ways:
        raise ValueError(f"Missing ways {ways-seen}")


def check(pbf, probes):
    rows = list(stations(pbf))
    data = "".join(
        f"{i} {x} {z} {dx} {dz}\n" for i, (_, x, z, dx, dz) in enumerate(rows)
    )
    for probe in probes:
        run = subprocess.run(
            [probe], input=data, text=True, capture_output=True, check=True
        )
        stations_seen = contacts = inside = 0
        for line in run.stdout.splitlines():
            if not line.startswith("sol "):
                continue
            _, key, *values = line.split()
            if int(key) != stations_seen or -999 in map(float, values):
                raise ValueError(f"Incomplete sample {line}")
            way, x, z, _, _ = rows[stations_seen]
            stations_seen += 1
            if int(values[-1]):
                print(f"{way} {x:.2f} {z:.2f}")
                contacts += 1
                inside += way in VENDOME
        if stations_seen != len(rows):
            raise ValueError("Missing stations")
        print(
            probe,
            stations_seen,
            "stations,",
            contacts,
            "contacts including",
            inside,
            "at Vendôme",
        )


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("pbf", type=Path)
    cli.add_argument("probes", nargs="+", type=Path)
    args = cli.parse_args()
    check(args.pbf, args.probes)
