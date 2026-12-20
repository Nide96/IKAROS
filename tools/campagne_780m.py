#!/usr/bin/env python3
"""Campagne Vulkan de quatre parcours et quatre vues via le relais Codex du ThinkPad."""

import argparse
import csv
import hashlib
import math
import re
import time
from statistics import median

if __package__:
    from . import codex_780m as relay
    from . import mesurer_780m as bench
    from . import rapport_780m as report
else:
    import codex_780m as relay
    import mesurer_780m as bench
    import rapport_780m as report

sdl = bench.sdl
ROUTES = {**bench.ROUTES, **sdl.WORLDS}
VIEWS = {
    "fpv": "FPV",
    "poursuite": "Poursuite",
    "cinema": "Cinéma",
    "verticale": "Verticale",
}


def metrics(rows):
    """Même convention de centiles et de 1 % bas que pour les vols de 30 secondes."""
    times = sorted(float(row["ms"]) for row in rows)
    work = sorted(float(row["work_ms"]) for row in rows)
    worst = times[-math.ceil(len(times) / 100) :]
    p99 = int(0.99 * (len(times) - 1))
    result = {
        "fps": 1000 * len(times) / sum(times),
        "low_1pct_fps": 1000 * len(worst) / sum(worst),
        "p99_ms": times[p99],
        "worst_ms": times[-1],
        "work_median_ms": median(work),
        "work_p99_ms": work[p99],
        "below_48": sum(ms > 1000 / 48 for ms in times),
        "min_scale_pct": min(int(row.get("scale_pct", 100)) for row in rows),
    }
    if "reflection_pct" in rows[0]:
        result["min_reflection_pct"] = min(int(row["reflection_pct"]) for row in rows)
    return result


def load_batch(key, *, mondes):
    with relay.lock("etat"):
        job = relay.load(key)
    if not (
        job.get("backend") == "sdlgpu"
        and job.get("medium")
        and job.get("taa")
        and job.get("mondes", False) == mondes
        and all(
            re.fullmatch("[0-9a-f]{64}", job[k]) for k in ("sources", "sdl_sources")
        )
    ):
        raise ValueError(
            f"{key} • profil, parcours ou empreinte de sources incorrects."
        )
    if job["etat"] in relay.ACTIVE:
        relay.wait_for(key, 600)
        with relay.lock("etat"):
            job = relay.load(key)
    if job["etat"] != "terminee":
        raise ValueError(relay.describe(job))

    # Vérifie notamment le GPU de chaque rapport, le protocole et le SHA256 du bilan.
    # Revérifier les octets lus évite d'agréger un CSV remplacé depuis ce contrôle.
    summary = bench.verified_summary(job)
    parts = re.split(
        rf"^(\S+) +wayland +(sdlgpu-(?:{'|'.join(ROUTES)})-[0-9]+)\b",
        summary,
        flags=re.MULTILINE,
    )
    versions = set(parts[1::3])
    if len(parts[1::3]) != 2 * job["passes"] or len(versions) != 1:
        raise ValueError("Versions IKAROS incohérentes entre les passages.")
    modes = set()
    samples = {}
    laps, traces = {}, {}
    for stem, section in zip(parts[2::3], parts[3::3]):
        mode = re.search(
            r"^    Optimisations (reference|adaptive) ", section, re.MULTILINE
        )
        if not mode:
            raise ValueError(f"{stem} • campagne de caméras requise.")
        modes.add(mode[1])
        route = stem.split("-")[1]
        trace = (bench.ROOT / "runs" / (stem + ".csv")).read_bytes()
        if mode[1] == "adaptive":
            sha = hashlib.sha256(trace).hexdigest()
            if f"    Vol SHA256 {sha}" not in section.splitlines():
                raise ValueError(f"{stem} • trace du vol modifiée.")
        flight = list(csv.DictReader(trace.decode().splitlines()))
        traces.setdefault(route, []).append(flight)
        lap = metrics(flight)
        lap.update(
            frames=len(flight),
            route=route,
            report=stem,
            optimizations=mode[1],
        )
        laps.setdefault(route, []).append(lap)
        rows, digest = sdl.camera_samples(bench.ROOT / "runs" / (stem + ".txt"))
        if f"    Caméras SHA256 {digest}" not in section.splitlines():
            raise ValueError(f"{stem} • trace de caméras modifiée.")
        for i, camera in enumerate(sdl.CAMERAS):
            start = i * sdl.CAMERA_FRAMES
            data = metrics(rows[start : start + sdl.CAMERA_FRAMES])
            samples.setdefault((route, camera), []).append((stem, data))
    if len(modes) != 1:
        raise ValueError("Optimisations incohérentes entre les passages.")
    timelines = {k: report.timeline(v) for k, v in traces.items()}
    return {**job, "ikaros": versions.pop()}, modes.pop(), samples, laps, timelines


def aggregate(samples):
    for route in ROUTES:
        for camera in sdl.CAMERAS:
            stems, series = zip(*samples[route, camera])
            stats = {
                name: round(median(run[name] for run in series), 3)
                for name in series[0]
                if name != "min_reflection_pct"
            }
            # Conserver aussi les creux isolés que la médiane des passages masque.
            scale = min(run["min_scale_pct"] for run in series)
            reflections = [
                run["min_reflection_pct"]
                for run in series
                if "min_reflection_pct" in run
            ]
            yield {
                "route": route,
                "camera": camera,
                "passes": len(series),
                "frames_per_pass": sdl.CAMERA_FRAMES,
                **stats,
                "below_48_total": sum(run["below_48"] for run in series),
                "absolute_worst_ms": round(max(r["worst_ms"] for r in series), 3),
                "absolute_min_scale_pct": scale,
                "absolute_min_reflection_pct": (
                    min(reflections) if len(reflections) == len(series) else ""
                ),
                "reports": " ".join(stems),
            }


def publish(paris, worlds):
    first, mode, city, city_laps, city_timelines = paris
    second, other_mode, other, other_laps, other_timelines = worlds
    if mode != other_mode or any(
        first[k] != second[k] for k in ("sources", "sdl_sources", "passes", "ikaros")
    ):
        raise ValueError(
            "Sources, versions, optimisations ou nombres de passages différents."
        )
    rows = [dict(optimizations=mode, **row) for row in aggregate({**city, **other})]
    lines = [
        f"IKAROS {first['ikaros']} • {bench.MODEL} • Vulkan RADV • Wayland",
        f"Moyen • 1920 × 1200 • TAA • limite de 60 FPS • optimisations {mode}",
        ("Médianes de trois passages" if first["passes"] == 3 else "Un passage")
        + f" de {sdl.CAMERA_FRAMES} images par vue.",
        "Les intervalles incluent le limiteur. Le travail exclut son attente.",
        "Les durées en ms sont mesurées côté CPU. L’échelle minimale couvre tous les passages.",
        f"Paris {first['id']} • Perth et lac {second['id']}",
        f"Sources {first['sources']} • SDL {first['sdl_sources']}",
    ]
    if mode == "reference":
        lines.append(
            "Les vols de référence historiques ne disposent pas d’empreinte intégrale du CSV."
        )
    flights = []
    for route, group in {**city_laps, **other_laps}.items():
        flights.extend(group)
        lines.append(
            f"{ROUTES[route]} • vol FPV 30 s   {median(r['fps'] for r in group):.2f} FPS"
            f"   Travail médian {median(r['work_median_ms'] for r in group):.2f} ms"
            f"   Pic {max(r['worst_ms'] for r in group):.2f} ms"
            f"   Sous 48 FPS {sum(r['below_48'] for r in group)}/{sum(r['frames'] for r in group)}"
        )
    for row in rows:
        if row["camera"] == sdl.CAMERAS[0]:
            lines.extend(["", ROUTES[row["route"]]])
        reflection = row["absolute_min_reflection_pct"]
        lines.append(
            f"{VIEWS[row['camera']]:10} {row['fps']:5.2f} FPS   1 % bas {row['low_1pct_fps']:5.2f}"
            f"   P99 image {row['p99_ms']:5.2f}   Travail médian {row['work_median_ms']:5.2f}"
            f"   P99 travail {row['work_p99_ms']:5.2f}   Sous 48 FPS {row['below_48_total']:3}/{row['passes'] * sdl.CAMERA_FRAMES}"
            f"   Pic {row['absolute_worst_ms']:.2f} ms   Échelle min. {row['absolute_min_scale_pct']} %"
            + (f"   Reflets min. {reflection} %" if reflection else "")
        )
    base = bench.ROOT / "runs" / f"campagne-780m-{time.time_ns()}"
    route_path = base.with_name("vols-" + base.name + ".csv")
    for path, data in [(route_path, flights), (base.with_suffix(".csv"), rows)]:
        with path.open("x", newline="") as out:
            writer = csv.DictWriter(out, fieldnames=data[0].keys(), lineterminator="\n")
            writer.writeheader()
            writer.writerows(data)
    page = report.render(
        base,
        ROUTES,
        VIEWS,
        rows,
        flights,
        {**city_timelines, **other_timelines},
        first["ikaros"],
        bench.MODEL,
    )
    with base.with_suffix(".html").open("x", encoding="utf-8") as out:
        out.write(page)
    text = "\n".join(lines) + "\n"
    with base.with_suffix(".txt").open("x") as out:
        out.write(text)
    print(
        text,
        route_path,
        base.with_suffix(".html"),
        base.with_suffix(".txt"),
        base.with_suffix(".csv"),
        sep="\n",
    )
    return base


def submit(passes, paris=None):
    with relay.lock("etat"):
        latest = relay.load()
    status = relay.online()
    print("Relais", status, "•", relay.describe(latest), flush=True)
    if status != "confirmé":
        raise ValueError("Relais non confirmé. Aucune nouvelle demande déposée.")
    if paris:
        if not latest or latest["id"] != paris["id"]:
            raise ValueError(
                "Une autre demande a suivi Paris. Utiliser --bilan avec les deux ID."
            )
        relay.check_sources(paris)
    elif (
        latest
        and latest["etat"] == "refusee"
        and latest.get("medium")
        and latest["sources"] == relay.source_id()
        and latest["sdl_sources"] == relay.sdl_source_id()
    ):
        raise ValueError("La demande précédente a été refusée. Aucune relance.")
    # Le relais déduplique les demandes actives et rejette tout autre profil concurrent.
    job = relay.request(passes, sdl_gpu=True, medium=True, mondes=bool(paris))
    key = job["id"]
    resume = f"--bilan {paris['id']} {key}" if paris else f"--reprendre {key}"
    print(f"Reprise possible avec python3 tools/campagne_780m.py {resume}", flush=True)
    return key


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument(
        "--passes", type=int, choices=(1, 3), default=3, help="3 par défaut"
    )
    group.add_argument(
        "--reprendre",
        metavar="ID_PARIS",
        help="Achever Paris puis demander Perth et le lac",
    )
    group.add_argument(
        "--bilan",
        nargs=2,
        metavar=("ID_PARIS", "ID_MONDES"),
        help="Attendre et relire sans nouvelle demande",
    )
    args = parser.parse_args(argv)
    if args.bilan:
        return publish(
            load_batch(args.bilan[0], mondes=False),
            load_batch(args.bilan[1], mondes=True),
        )
    with relay.lock("campagne", wait=False):
        key = submit(args.passes) if args.reprendre is None else args.reprendre
        paris = load_batch(key, mondes=False)
        first = paris[0]
        worlds = load_batch(submit(first["passes"], first), mondes=True)
        relay.check_sources(worlds[0])
        return publish(paris, worlds)


if __name__ == "__main__":
    try:
        main()
    except BlockingIOError:
        raise SystemExit("Une campagne est déjà en cours.")
    except (OSError, KeyError, TypeError, ValueError, csv.Error) as exc:
        raise SystemExit(f"Campagne interrompue • {exc}")
