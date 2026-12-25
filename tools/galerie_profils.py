"""Assemble the paired, original 780M images and local results without rendering the game."""

import argparse
import csv
import json
import math
import re
from pathlib import Path

if __package__:
    from . import codex_780m as bridge
    from . import mesurer_780m as bench
    from . import mesurer_profils as reader
else:
    import codex_780m as bridge
    import mesurer_780m as bench
    import mesurer_profils as reader

ROOT = Path(__file__).resolve().parents[1]
LABELS = {
    "seine": "Paris · Seine",
    "quay": "Perth · Elizabeth Quay",
    "chalet": "Val d’Or · chalet",
    "butte": "Paris · parvis",
}
VIEWS = {
    "parvis": "Depuis les marches",
    "panorama": "La ligne des toits",
    "tertre": "La place du Tertre",
    "terrasse": "À la terrasse",
    "catherine": "La Mère Catherine",
    "peintres": "Entre les chevalets",
    "sacre": "Le Sacré-Cœur",
    "rivoli": "Rue de Rivoli",
    "eiffel": "Tour Eiffel · 4,72 km",
    "maine": "Montparnasse · 5,13 km",
}
WEATHER = {
    "clair": "Soleil",
    "pluie": "Pluie",
    "bleu": "Heure bleue",
    "inverse": "Tonneau à l’heure bleue",
}
CAMS = ["Poursuite", "FPV", "Cinéma", "Verticale"]


def series(key):
    job = bridge.load(key)
    if not job or job["etat"] != "terminee" or not job.get("profiles"):
        raise ValueError("Mesure complète et vérifiable requise")
    report = bench.verified_summary(job)
    stems = re.findall(r"^profils-[a-z]+-[0-9]+$", report, re.MULTILINE)
    flags = {k: job.get(k, False) for k in ("extremes", "extremes110")}
    profiles = reader.pair(**flags)
    prefix = "fpv-" if profiles == reader.PROFILES else profiles[0] + "-"
    pairs, metrics, totals, cameras = [], [], [], []
    for route, stem in zip(reader.ROUTES, stems, strict=True):
        src = ROOT / "runs" / (stem + ".csv")
        rows = reader.samples(src, route, **flags)
        counters = reader.counters(ROOT / "runs" / (stem + "-charge.csv"), rows)

        def img(label, stem=stem):
            return "../" + stem + "-" + label + ".png"

        if route == "seine":
            for label, title in VIEWS.items():
                pairs.append(
                    [
                        "Montmartre"
                        if label
                        in (
                            "parvis",
                            "tertre",
                            "terrasse",
                            "sacre",
                            "panorama",
                            "peintres",
                            "catherine",
                        )
                        else "Paris",
                        title,
                        img(prefix + label),
                        img(label),
                    ]
                )
        for label, title in WEATHER.items():
            pairs.append(
                [
                    LABELS[route],
                    title,
                    img(profiles[0] + "-" + label),
                    img(profiles[1] + "-" + label),
                ]
            )
        for label in sorted({k[0] for k in rows}):
            for rate in profiles:
                group = [
                    v
                    for k, items in rows.items()
                    if k[:2] == (label, rate)
                    for v in items
                ]
                loads = counters.get((label, rate))
                busy = None
                if loads:
                    used, elapsed = map(sum, zip(*loads, strict=True))
                    busy = 100 * used / elapsed
                totals.append([LABELS[label], rate, *reader.stats(group, rate), busy])
                for camera in (1, 2):
                    view = [v for v in group if int(v["camera"]) == camera]
                    if view:
                        cameras.append(
                            [
                                LABELS[label] + " · " + CAMS[camera],
                                rate,
                                *reader.stats(view, rate),
                            ]
                        )
        for scenario, rate, w, c in sorted(
            rows, key=lambda k: (k[0], k[2], k[3], profiles.index(k[1]))
        ):
            group = rows[scenario, rate, w, c]
            metrics.append(
                [
                    LABELS[scenario],
                    list(WEATHER.values())[w],
                    CAMS[c],
                    rate,
                    *reader.stats(group, rate),
                ]
            )
    return {
        "pairs": pairs,
        "cameras": cameras,
        "totals": totals,
        "metrics": metrics,
        "run": key,
        "stem": stems[0],
        "baseline": profiles[0],
        "target": profiles[1],
    }, report


def places(control=None):
    with (ROOT / "tools/paris-200.csv").open(encoding="utf-8") as source:
        catalog = list(csv.DictReader(source, delimiter=";"))
    keys = {place["id"] for place in catalog}
    if len(catalog) != 200 or len(keys) != 200:
        raise ValueError("Répertoire parisien incomplet")
    if control is None:
        return catalog
    with control.open(encoding="utf-8") as source:
        rows = list(csv.DictReader(source, delimiter=";"))
    samples = {row["id"]: row for row in rows}
    if len(rows) != len(catalog) or samples.keys() != keys:
        raise ValueError("Relevé et répertoire parisien incompatibles")
    for place in catalog:
        row = samples[place["id"]]
        points, vertices = int(row["echantillons_2m"]), int(row["resident_sommets"])
        peaks = [float(row[k]) for k in ("haut_m", "resident_haut_m") if row[k]]
        ground = float(row["sol_m"]) if row["sol_m"] else None
        if (
            min(points, vertices) < 0
            or not peaks
            or bool(row["haut_m"]) != bool(points)
            or bool(row["resident_haut_m"]) != bool(vertices)
            or not all(map(math.isfinite, peaks))
            or (ground is not None and not math.isfinite(ground))
        ):
            raise ValueError(f"Relevé incohérent pour {place['id']}")
        place["zone"] = {
            "points": points,
            "vertices": vertices,
            "ground": ground,
            "peak": max(peaks),
        }
    return catalog


def create(key, dest, reference=None, control=None):
    catalog = places(control)
    main, report = series(key)
    comparisons = [main]
    if isinstance(reference, str):
        reference = [reference]
    for identifier in reference or []:
        other, old = series(identifier)
        if any(s["baseline"] == other["baseline"] for s in comparisons):
            raise ValueError("Deux comparatifs du même type")
        comparisons.append(other)
        report += "\n\n" + old
    # Keep the original data and shots separate. No embedded user paths.
    dest.mkdir(parents=True, exist_ok=True)
    if dest.parent.resolve() != (ROOT / "captures").resolve():
        raise ValueError("La galerie doit se trouver dans captures/")
    with (dest / "profils.csv").open("w") as out:
        writer = csv.writer(out, lineterminator="\n")
        writer.writerow(
            [
                "mesure",
                "trajet",
                "meteo",
                "camera",
                "profil",
                "images",
                "fps",
                "p99_ms",
                "max_ms",
                "hors_borne",
                "au_dela_reference",
                "plus_20_83",
                "scene_min",
                "reflet_min",
            ]
        )
        for result in comparisons:
            writer.writerows([result["run"], *row] for row in result["metrics"])
    dataset = {"series": comparisons, "places": catalog}
    template = Path(__file__).with_suffix(".html").read_text()
    html = template.replace(
        "/*IKAROS_DATA*/null",
        json.dumps(dataset, ensure_ascii=False).replace("</", "<\\/"),
    )
    (dest / "index.html").write_text(html)
    (dest / "bilan.txt").write_text(report + "\n")
    print(dest / "index.html")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("id")
    cli.add_argument(
        "--reference", action="append", help="Autre comparaison, option répétable"
    )
    cli.add_argument(
        "--controle", type=Path, help="Relevé CSV produit par ikaros_panorama"
    )
    cli.add_argument("--out", type=Path, default=ROOT / "captures/phase7-023")
    args = cli.parse_args()
    create(args.id, args.out, args.reference, args.controle)
