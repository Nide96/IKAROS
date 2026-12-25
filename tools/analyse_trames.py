#!/usr/bin/env python3
"""Relire une trace de saccades du profil Moyen. Ne lance ni IKAROS ni le relais."""

import argparse
import csv
from itertools import groupby
from pathlib import Path
import re

if __package__:
    from . import mesurer_780m as bench
else:
    import mesurer_780m as bench


STEPS = (
    "events route command acquire scene actors lights shadows weather reflection "
    "submit_reflection main resolve prefetch submit wait limit"
).split()
LIMIT = 1000 / 48


def breakdown(row, sample):
    """Les intervalles muraux et le temps du fil se recouvrent, on ne les additionne pas."""
    view = sample.get("camera", "vol")
    if row["view"] != view or row["frame"] != sample["frame"]:
        raise ValueError("Décalage entre la trace et les intervalles mesurés.")
    wall, cpu = {}, {}
    for step in STEPS:
        if step == "prefetch" and "prefetch_ns" not in row:
            continue  # Le témoin antérieur à la séparation du préchargement.
        wall[step] = int(row[step + "_ns"]) / 1e6
        cpu[step] = int(row[step + "_thread_ns"]) / 1e6
        if min(wall[step], cpu[step]) < 0:
            raise ValueError("Durée négative.")
    ms = float(sample["ms"])
    # The official interval also includes bookkeeping between two traces
    # and the final drain. Preserve this residual even if it is the spike.
    outside = ms - sum(wall.values())
    if outside < -0.001:
        raise ValueError("Trace plus longue que l’intervalle mesuré.")
    host = [s for s in wall if s not in ("acquire", "wait", "limit")]
    largest = max(host, key=wall.get)
    return (
        f"{view} #{row['frame']}  {ms:.2f} ms  "
        f"préparation et envoi {sum(wall[k] for k in host):.2f} "
        f"(fil {sum(cpu[k] for k in host):.2f}, dont {largest} "
        f"{wall[largest]:.2f} mur / {cpu[largest]:.2f} fil)  "
        f"acquisition {wall['acquire']:.2f}  attente {wall['wait']:.2f}  "
        f"limiteur {wall['limit']:.2f}  hors marqueurs {max(0., outside):.2f}  "
        f"préemptions {int(row['involuntary'])}  défauts majeurs {int(row['major_faults'])}"
    )


def inspect(trace, samples):
    previous = 0
    results = []
    for row, sample in zip(trace, samples, strict=True):
        stamp = int(row["monotonic_ns"])
        if stamp <= previous:
            raise ValueError("Horloge non croissante.")
        previous = stamp
        results.append((row["view"], float(sample["ms"]), breakdown(row, sample)))
    for view, rows in groupby(results, key=lambda x: x[0]):
        group = list(rows)
        spikes = [msg for _, ms, msg in group if ms > LIMIT]
        yield f"{view} · {len(spikes)}/{len(group)} au-delà de 20,83 ms"
        yield from spikes or [max(group, key=lambda x: x[1])[2]]


def analyse(path):
    match = re.fullmatch(r"sdlgpu-(rivoli|paris|perth|alpine)-[0-9]+", path.stem)
    if not match:
        raise ValueError("Rapport sdlgpu attendu.")
    route, *_ = bench.analyse(
        path, sdl_gpu=True, medium=True, mondes=match[1] in ("perth", "alpine")
    )
    cameras, _ = bench.sdl.camera_samples(path.with_suffix(".txt"))
    with path.with_suffix(".csv").open(newline="") as src:
        samples = list(csv.DictReader(src)) + cameras
    with path.with_name("etapes-" + path.stem + ".csv").open(newline="") as src:
        report = list(inspect(csv.DictReader(src), samples))
    return "\n".join([route, *report])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rapports", type=Path, nargs="+")
    args = parser.parse_args()
    print(
        "Durées en ms côté processeur. Toutes les pointes ou, à défaut, le maximum par vue."
    )
    try:
        for report in args.rapports:
            print(analyse(report))
    except (OSError, KeyError, TypeError, ValueError) as err:
        parser.error(str(err))
