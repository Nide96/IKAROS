"""Contrôle du Palais-Royal par les cordes de la v88, y compris les axes sous bâti."""

import argparse
import math
import subprocess
from collections import Counter
from itertools import pairwise
from pathlib import Path

import numpy as np
import osmium
import pyproj
from paris_royal89 import SITE

# © contributeurs OpenStreetMap, ODbL 1.0.
WAYS = {
    54053749: "Chartres jardin",
    220154681: "Chartres cour",
    54054008: "Valois",
    54054010: "Beaujolais",
    54053747: "Cour d’honneur",
    54053751: "Proues cour",
    193170073: "Proues jardin",
    54054007: "Montpensier",
    54054881: "Jardin",
    220154680: "Chartres sud",
}


def points(pbf):
    proj = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)
    for way in (
        osmium.FileProcessor(str(pbf))
        .with_locations()
        .with_filter(osmium.filter.EntityFilter(osmium.osm.WAY))
    ):
        if way.id not in WAYS:
            continue
        coords = [proj.transform(n.lon, n.lat) for n in way.nodes]
        for (x, y), (xx, yy) in pairwise(coords):
            length = math.hypot(xx - x, yy - y)
            if length < 2:
                continue
            dx, dz = (xx - x) / length, (y - yy) / length
            for t in np.linspace(1, length - 1, math.ceil(length / 3)):
                yield way.id, x - 647900 + dx * t, 6862100 - y + dz * t, dx, dz


def check(pbf, sonde):
    stations = list(points(pbf))
    counts = Counter(k for k, *_ in stations)
    if counts.keys() != WAYS.keys() or len(stations) != 331:
        raise ValueError(f"Vérifier l'extrait OSM {counts}")
    query = "".join(
        f"{i} {x} {z} {dx} {dz}\n" for i, (_, x, z, dx, dz) in enumerate(stations)
    )
    result = subprocess.run(
        [sonde], input=query, text=True, stdout=subprocess.PIPE, check=True
    )
    hits = Counter()
    seen = set()
    for line in result.stdout.splitlines():
        if not line.startswith("sol "):
            continue
        _, key, _, ground, _, _, _, hit = line.split()
        i = int(key)
        if i in seen or float(ground) < 0:
            raise ValueError(line)
        seen.add(i)
        hits[stations[i][0]] += int(hit)
    if seen != set(range(len(stations))):
        raise ValueError("Relevé incomplet")
    for k, name in WAYS.items():
        print(f"{k} {name:16s} {hits[k]:2d} / {counts[k]:2d}")
    print("Contacts", sum(hits.values()), "/", len(stations))


def periods(data):
    # Nuage en (X, Z, Y, classe, ...), comme paris_rives_survey.scan()["royal"].
    u, v = SITE.local(data[:, :2]).T
    y = data[:, 2]
    for name, x, z, x0, x1, z0, z1 in (
        ("Valois", u + 0.0078 * v, v, 44, 51, -105, 105),
        ("Montpensier", -u + 0.0050 * v, v, 45, 52, -75, 105),
        ("Beaujolais", -v + 0.0132 * u, u, 110, 120, -44, 45),
    ):
        selected = (x > x0) & (x < x1) & (z > z0) & (z < z1) & (y > 7.7) & (y < 10)
        # Rechercher la période concentrant les impacts sur une même phase.
        steps = np.arange(3.08, 3.32, 0.0001)
        coherence = abs(np.exp(2j * np.pi * z[selected] / steps[:, None]).mean(axis=1))
        i = coherence.argmax()
        print(
            f"{name} {selected.sum()} retours, pas {steps[i]:.4f} m, cohérence {coherence[i]:.2f}"
        )


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("pbf", type=Path)
    cli.add_argument("sonde", type=Path)
    cli.add_argument("--cloud", type=Path)
    args = cli.parse_args()
    if args.cloud:
        periods(np.load(args.cloud))
    check(args.pbf, args.sonde)
