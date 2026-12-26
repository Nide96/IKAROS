"""Reproduce the Centre-Nord road survey in local game metres, without a renderer."""

import argparse
import csv
import hashlib
import json
import math
import re
import subprocess
from pathlib import Path

import paris_nord
from shapely import MultiLineString, Point

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SECTORS = ("montmartre", "montorgueil", "republique", "boulevards", "portes")
NORTH = ("cadet", "magenta", "temple", "canal", "stalingrad")


def walks(stem, sector):
    """Centre lines of the walking circuits, excluding their turning radii."""
    header = (ROOT / "src" / f"{stem}_walks.hpp").read_text()
    table = header.split("inline constexpr Way ways[]{", 1)[1].split("};", 1)[0]
    lanes = []
    for line in table.splitlines():
        if "way({" not in line:
            continue
        x, z, dx, dz, length, radius, count = [
            float(n) for n in re.findall(r"-?\d+(?:\.\d+)?", line)[:7]
        ]
        if abs(math.hypot(dx, dz) - 1) > 0.0001 or not 0 < radius < length:
            raise ValueError(f"Unknown walk table layout in {stem}")
        lanes.append([sector, int(count), [[round(x, 2), round(z, 2)],
                      [round(x + length * dx, 2), round(z + length * dz, 2)]]])
    if not lanes or len(lanes) != table.count("way("):
        raise ValueError("Incomplete walking circuit export")
    return lanes


def items(stem, sectors=SECTORS):
    src = (ROOT / "src" / (stem + "_data.inc")).read_text().split("};", 1)[0]
    matches = re.findall(r"\{\{(-?[\d.]+)f,[^,]+,(-?[\d.]+)f\}", src)
    if not matches or len(matches) != src.count("{{"):
        raise ValueError(f"Unknown asset layout in {stem} table")
    points = [Point(float(x), float(z)) for x, z in matches]
    if stem == "furniture":
        return points
    rows = [s for s in src.splitlines() if "{{" in s]
    new = []
    for p, row in zip(points, rows, strict=True):
        node, area, _, _ = row.split("// ")[1].split()
        if area in sectors:
            new.append([sectors.index(area) + 1, round(p.x, 2), round(p.y, 2), node])
    return points, new


def survey(roads, probe, output, area):
    canal = area is not paris_nord
    decks = {}
    if canal:
        import paris_pacome

        measured = json.loads((ROOT / "tools/paris_reperes.json").read_text())["canal"]["controls"]
        decks = {
            "Passerelle Arletty": measured["deck_mid"][1],
            "Pont Maria Pacôme": paris_pacome.crown(0),
        }
    shops, new = items("storefront", NORTH if canal else SECTORS)
    furniture = items("furniture")
    print(
        f"Paris, tables spécialisées • {len(shops)} vitrines et {len(furniture)} objets"
    )
    axes, segments = [], []
    for lot, names in enumerate(area.LOTS, 1):
        for name in names:
            parts = roads.lines[name]
            if not parts:
                raise ValueError("Missing axis " + name)
            line = MultiLineString([p for _, p in parts])
            axis = {
                "lot": lot,
                "nom": name,
                "m": round(line.length, 2),
                "n": 0,
                "forts": 0,
                "partiels": [],
                "vitrines": sum(line.distance(p) <= 20 for p in shops),
                "nouvelles": sum(
                    line.distance(Point(x, z)) <= 20 for _, x, z, _ in new
                ),
                "mobilier": sum(line.distance(p) <= 20 for p in furniture),
                "lignes": [
                    [[round(x, 2), round(z, 2)] for x, z in p.coords] for _, p in parts
                ],
                "alertes": [],
            }
            axes.append(axis)
            for osm_id, path in parts:
                for a, b in zip(path.coords, list(path.coords)[1:]):
                    n = math.ceil(math.dist(a, b) / 5.0)
                    for j in range(n):
                        xz = [
                            a[k] + (b[k] - a[k]) * t / n
                            for t in (j, j + 1)
                            for k in (0, 1)
                        ]
                        segments.append((axis, osm_id, xz))
                        axis["n"] += 1
    segments.sort(key=lambda i: (i[2][0] // 50, i[2][1] // 50))
    request = "".join(
        f"{i} {' '.join(map(str, v))} {decks.get(axis['nom'], 0)}\n"
        for i, (axis, _, v) in enumerate(segments)
    )
    run = subprocess.run(
        [probe.resolve()],
        input=request,
        capture_output=True,
        text=True,
        cwd=ROOT,
        check=False,
    )
    print(run.stderr, end="")
    run.check_returncode()
    rows = [s.split() for s in run.stdout.splitlines() if s.startswith("probe ")]
    if len(rows) != len(segments):
        raise ValueError("Incomplete static survey")
    suffix = "-canal" if canal else ""
    with (output / f"contacts{suffix}.csv").open("w", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        writer.writerow(
            ["lot", "voie", "way_osm", "x0", "z0", "x1", "z1", "y_sol", "masque"]
        )
        for i, (_, index, y, mask) in enumerate(rows):
            if i != int(index):
                raise ValueError("Out-of-order probe")
            axis, osm_id, p = segments[i]
            if int(mask):
                writer.writerow(
                    [
                        axis["lot"],
                        axis["nom"],
                        osm_id,
                        *(round(v, 3) for v in p),
                        y,
                        mask,
                    ]
                )
            if int(mask):
                full = int(mask) == 63
                axis["forts"] += int(full)
                axis["alertes" if full else "partiels"].append(
                    [round((p[k] + p[k + 2]) * 0.5, 2) for k in (0, 1)]
                )
    with (output / f"axes{suffix}.csv").open("w", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        cols = ["lot", "nom", "m", "n", "forts", "vitrines", "nouvelles", "mobilier"]
        writer.writerow(cols + ["ways_osm"])
        for axis in axes:
            ids = sorted({i for i, _ in roads.lines[axis["nom"]]})
            writer.writerow([axis[k] for k in cols] + [" ".join(map(str, ids))])
    result = {"fond": roads.backdrop, "axes": axes, "ajouts": new}
    if canal:
        x, z, end_x, end_z = area.WINDOW.bounds
        result.update(
            eau=roads.water,
            passage=(
                [[0, -24], [0, 24]] @ paris_pacome.FRAME + paris_pacome.CENTER
            ).round(3).tolist(),
            promenades=walks("cadet", 1) + walks("canal", 4),
            cadre=[x, z, end_x - x, end_z - z],
            secteurs=area.SECTORS,
            choix=["Quai de Valmy"] + [names[0] for names in area.LOTS],
            reperes=[
                [5454.35, -1764.35, "44 · Départ du canal", 1, 0],
                [5432, -1141, "République", 1, 1],
                [5833, -2858, "Stalingrad", 1, 1],
                [5107, -2172, "Gare de l’Est", 1, 1],
                [3614, -2149, "Notre-Dame-de-Lorette", 1, 0],
                [5440.6, -1772, "Passerelle Arletty", 0, 1],
                [5716.7, -2503.52, "Pont Maria Pacôme", 0, 1],
                [5757, -2470, "Rue Louis Blanc", 0, 0],
                [4559.73, -2378.55, "Saint-Vincent-de-Paul", 0, 0],
                [4617, -1402, "Porte Saint-Denis", 0, 0],
                [4834, -1328, "Porte Saint-Martin", 0, 0],
                [4214.87, -1800.42, "Saint-Eugène", 0, 0],
            ],
        )
    return result


def export(data, output):
    template = (HERE / "plan.template.html").read_text()
    filename = "Paris-Centre-Nord.html"
    if "eau" in data:
        filename = "Canal-Saint-Martin.html"
        template = template.replace("Des Halles à République", "De Cadet au canal Saint-Martin")
        template = template.replace("2080/1700", "2880/2080").replace("3500 -2200 2080 1700", "3200 -3050 2880 2080")
        template = template.replace("Les sept boutiques du patio sont comptées séparément.", "Le bleu clair suit les bassins relevés par OSM. Les points bleu foncé indiquent les ajouts de cette seconde étape.")
    if template.count("__PARIS__") != 1:
        raise ValueError("Missing data block")
    blob = json.dumps(data, ensure_ascii=False, separators=(",", ":")).replace(
        "<", "\\u003c"
    )
    (output / filename).write_text(template.replace("__PARIS__", blob))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("pbf", type=Path)
    cli.add_argument("probe", type=Path)
    cli.add_argument("output", type=Path)
    cli.add_argument("--canal", action="store_true")
    args = cli.parse_args()
    area = paris_nord
    if args.canal:
        import paris_canal_axes as area
    with args.pbf.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != area.PBF:
            raise ValueError("This snapshot uses a different OSM extract")
    roads = area.Roads()
    roads.apply_file(str(args.pbf), locations=True)
    args.output.mkdir(exist_ok=True, parents=True)
    export(survey(roads, args.probe, args.output, area), args.output)
