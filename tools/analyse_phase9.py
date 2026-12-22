"""Contrôles CPU des vols Vulkan des phases 9 et 10, sans accès à la carte graphique."""

import argparse
import csv
import hashlib
import json
import math
import re
from collections import defaultdict
from pathlib import Path
from statistics import median

if __package__:
    from .mesurer_780m import ROOT, verified_summary
else:
    from mesurer_780m import ROOT, verified_summary


def check(ok, why):
    if not ok:
        raise ValueError(why)


def read(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def stats(rows):
    ms = [float(r["ms"]) for r in rows]
    work = [float(r["work_ms"]) for r in rows]
    return {
        "frames": len(ms),
        "mean_fps": round(1000 * len(ms) / sum(ms), 5),
        "median_work_ms": round(median(work), 5),
        "p99_ms": round(sorted(ms)[int(0.99 * (len(ms) - 1))], 5),
        "worst_ms": round(max(ms), 5),
        "frames_over_20_83ms": sum(t > 1000 / 48 for t in ms),
    }


def movement(rows, route):
    samples = defaultdict(list)
    zones = ["view", "arcades"] if route == "rivoli" else ["view"]
    for row in rows:
        key = row["zone"], row["filter"]
        samples[key].append(row)
    check(
        set(samples) == {(z, f) for z in zones for f in ("reference", "adaptive")},
        "Paires incomplètes",
    )
    for zone in zones:
        anchor = None
        for mode in ("reference", "adaptive"):
            window = samples[zone, mode]
            times = [float(row["seconds"]) for row in window]
            check(
                [int(row["frame"]) for row in window] == list(range(1, 41)),
                "Série de 40 triplets requise",
            )
            check(
                all(abs(t - times[0] - i / 60) < 1e-6 for i, t in enumerate(times)),
                "Temps discontinu",
            )
            check(anchor is None or anchor == times, "Poses temporelles différentes")
            anchor = times
            n = sum(int(r["samples"]) for r in window)
            for r in window:
                check(
                    0 <= int(r["second_delta_over_16"]) <= int(r["samples"])
                    and int(r["samples"]) > 0
                    and 0.25 <= float(r["mean_travel_px"]) <= 32
                    and 0 <= float(r["mean_abs_second_delta"]) <= 510
                    and 0 <= float(r["mean_gradient"]) <= 255,
                    "Mesure en déplacement invalide",
                )

            def weighted(col, window=window, n=n):
                return round(
                    sum(float(r[col]) * int(r["samples"]) for r in window) / n, 6
                )

            yield {
                "zone": zone,
                "filter": mode,
                "start": times[0],
                "end": times[-1],
                "samples": n,
                "mean_travel_px": weighted("mean_travel_px"),
                "residual": weighted("mean_abs_second_delta"),
                "over_16_pct": round(
                    100 * sum(int(r["second_delta_over_16"]) for r in window) / n, 6
                ),
                "gradient": weighted("mean_gradient"),
            }


def verify_cost(row, costs):
    check(
        abs(float(row["work_ms"]) - float(costs["record_ms"]) - float(costs["wait_ms"]))
        < 0.0001
        and float(row["work_ms"]) + float(costs["acquire_ms"])
        < float(row["ms"]) + 0.0001
        and all(
            0 <= float(costs[k]) < math.inf
            for k in ("record_ms", "wait_ms", "acquire_ms")
        ),
        "Temps de travail incohérent",
    )


def mirror(rows):
    check(len(rows) == 192, "Comparatif des reflets incomplet")
    cropped = "mode" in rows[0]
    for i, count in enumerate([4] * 4 if cropped else [4, 1, 1, 4]):
        mode = "radial" if not cropped or i in (0, 3) else "visible"
        series = rows[i * 48 : (i + 1) * 48]
        for j, row in enumerate(series):
            check(
                row["pass"] == str(i)
                and row["frame"] == str(j)
                and row["scene_pct"] == row["mirror_pct"] == "100"
                and row["mirror_samples"] == str(count)
                and row.get("mode", "radial") == mode
                and (not cropped or 0 < int(row["mirror_rows"]) <= 1200),
                "Ordre ou résolution du miroir incorrects",
            )
            verify_cost(row, row)
        yield dict(
            series=i,
            samples=count,
            mode=mode,
            median_rows=median(int(r["mirror_rows"]) for r in series)
            if cropped
            else "",
            **stats(series),
        )


def arc_passes(rows):
    sites = ("arc-champs", "arc-grande-armee")
    check({r["site"] for r in rows} == set(sites), "Face de l’Arc manquante")
    for site in sites:
        sweep = [r for r in rows if r["site"] == site]
        for i, row in enumerate(sweep):
            check(
                int(row["frame"]) == i
                and 0 < float(row["work_ms"]) <= float(row["ms"]) < math.inf
                and 0 <= int(row["quality"]) <= 2,
                "Trace du survol de l’Arc incohérente",
            )
        total = sum(float(r["ms"]) for r in sweep)
        check(
            total >= 4000 and total - float(sweep[-1]["ms"]) < 4000, "Survol incomplet"
        )
        yield dict(
            site=site,
            **stats(sweep),
            quality_min=min(int(r["quality"]) for r in sweep),
            quality_max=max(int(r["quality"]) for r in sweep),
        )


def process(key, output):
    check(re.fullmatch(r"[a-f0-9]{24}", key), "Identifiant Codex invalide")
    runs = ROOT / "runs"
    job = json.loads((runs / "codex-780m" / (key + ".json")).read_text())
    check(
        job["id"] == key
        and job["etat"] == "terminee"
        and job["backend"] == "sdlgpu"
        and job["medium"]
        and job["taa"],
        "Mesure 780M incomplète ou mauvais profil",
    )
    proof = verified_summary(job)
    for stem in re.findall(r"sdlgpu-(?:rivoli|paris|alpine|perth)-[0-9]+", proof):
        route = stem.split("-")[1]
        base = {"route": route, "request": key, "report": stem}
        report = dict(
            line.split(" = ", 1)
            for line in (runs / (stem + ".txt")).read_text().splitlines()
            if " = " in line
        )
        check(
            "AMD Radeon 780M Graphics" in report["Renderer"]
            and report["Driver"] == "radv"
            and report["Adaptive TAA"] == "on",
            "Rendu inattendu",
        )
        count = report["Reflection samples"]

        def trace(prefix, stem=stem):
            path = runs / (prefix + stem + ".csv")
            check(
                not path.is_symlink() and path.stat().st_mtime_ns >= job["debut_ns"],
                "Trace périmée",
            )
            output["traces"].append(
                {
                    "file": path.name,
                    "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
                }
            )
            return read(path)

        flight = trace("")
        output["vols"].append(
            dict(
                **base,
                renderer=report["Renderer"],
                **stats(flight),
                low_1pct_fps=report["1% low FPS"],
                scene_min=report["Render scale min"],
                mirror_min=report["Reflection scale min"],
                mirror_samples=count,
                checked=report["Surface triangles checked"],
                duplicates=report["Surface duplicates"],
                conflicts=report["Surface conflicts"],
                dual_decoder_frames=report.get("Dual decoder frames", ""),
                terrain_forecasts=report.get("Terrain forecasts", ""),
                terrain_hits=report.get("Terrain list hits", ""),
                direct=sum(int(r["blocks_direct"]) for r in flight),
                staged=sum(int(r["blocks_staged"]) for r in flight),
            )
        )
        cameras, costs = trace("cameras-"), trace("couts-camera-")
        for r, c in zip(cameras, costs, strict=True):
            check(
                r["camera"] == c["camera"]
                and r["frame"] == c["frame"]
                and c["mirror_samples"] == count
                and 0 < int(c.get("mirror_rows", 1)) <= 1200,
                "Désalignement des caméras",
            )
            verify_cost(r, c)
        for cam in ("fpv", "poursuite", "cinema", "verticale"):
            view = [r for r in cameras if r["camera"] == cam]
            output["cameras"].append(
                dict(
                    **base,
                    camera=cam,
                    **stats(view),
                    scene_min=min(int(r["scale_pct"]) for r in view),
                    mirror_min=min(int(r["reflection_pct"]) for r in view),
                )
            )
        for result in movement(trace("stabilite-"), route):
            output["stabilite"].append(dict(**base, **result))
        if route == "paris":
            for result in mirror(trace("miroir-")):
                output["miroir"].append(dict(**base, **result))
            # The dedicated Arc traces are a pair. Preserve compatibility
            # with earlier flights which have neither file.
            if any(
                (runs / (prefix + stem + ".csv")).exists()
                for prefix in ("relief-", "relief-stabilite-")
            ):
                for result in arc_passes(trace("relief-")):
                    output["arc"].append(dict(**base, **result))
                for result in movement(trace("relief-stabilite-"), route):
                    output["arc-stabilite"].append(dict(**base, **result))
    return job["sources"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("requests", nargs="+")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    output = defaultdict(list)
    check(
        len({process(key, output) for key in args.requests}) == 1,
        "Versions de code différentes",
    )
    args.out.mkdir(exist_ok=True, parents=True)
    for name, rows in output.items():
        with (args.out / (name + ".csv")).open("w", newline="") as f:
            writer = csv.DictWriter(f, rows[0].keys(), lineterminator="\n")
            writer.writeheader()
            writer.writerows(rows)
        print(name, len(rows))


if __name__ == "__main__":
    main()
