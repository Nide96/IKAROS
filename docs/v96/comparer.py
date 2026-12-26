"""Album autonome. Les 40 premières vues reprennent les caméras de l'inspection."""

import base64
import csv
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

here = Path(__file__).parent
before = here.parent / "v95"
old = {}
for n, t in [
    ("vues", "1798284148721"),
    ("contrechamps", "1798284324779"),
    ("relief", "1798284465046"),
]:
    for row in (before / f"{n}-9.txt").read_text().splitlines():
        old[row] = "quartiers-paris-" + t
with (before / "reperes.txt").open() as f:
    repere = list(csv.DictReader(f, delimiter="|"))[:29]
    labels = [r["lieu"] for r in repere]
labels += [
    "Garnier · Rampe sud",
    "Pierre-Semard · Marches",
    "Bellefond · Tablier",
    "Pierre-Semard · Sous le pont",
    "Charras · Chaussée",
    "Square Louis-Jouvet",
    "Passage du Havre · Nord",
    "La Cigale · Survol",
    "Jouffroy · Entrée",
    "Collin · Retour",
    "Briare · Retour",
    "Havre · Vers Saint-Lazare",
    "Havre · Rosace",
    "Havre · Boutiques",
    "Havre · Côté Caumartin",
    "Jouvet · Coude",
    "Collin · Entrée",
    "Briare · Entrée ouest",
    "Printemps · Couronnements",
    "Place Saint-Georges · Gavarni",
    "Clichy · Moncey",
    "Pigalle · Bassin",
    "Édouard VII · Cavalier",
]


def encode(path):
    frame = subprocess.check_output(
        ["magick", path, "-resize", "1200x750", "-quality", "86", "webp:-"],
        env={**os.environ, "MAGICK_THREAD_LIMIT": "1"},
    )
    return "data:image/webp;base64," + base64.b64encode(frame).decode()


data = []
files = []
# La rotation sous verrière est réservée au contrôle du relais.
rows = (here / "vues.txt").read_text().splitlines()
stills = [row for row in rows if not row.startswith("verre-")]
for i, (row, label) in enumerate(zip(stills, labels, strict=True)):
    name = row.split()[0]
    group = [
        "01 à 12 · Priorités",
        "13 à 29 · Autres sites",
        "Contrechamps",
        "Nouvelles vues",
    ][sum(i >= j for j in (12, 29, 40))]
    site = {"name": name, "title": label, "group": group}

    if i < len(repere):
        site["initial"] = repere[i]["constat"]

    def add(stamp, name=name):
        report = Path("runs", stamp + ".txt").read_text()
        assert all(
            t in report
            for t in (
                "AMD Radeon 780M Graphics",
                "API = vulkan",
                "Internal = 2112x1320",
                "TAA = 1",
                "MSAA = 4",
            )
        )
        files.append(Path("captures", stamp, name + ".png"))
        return len(files) - 1

    if i < 40:
        site["old"] = add(old[row])
    site["gpu"] = add(sys.argv[1])
    data.append(site)
tpl = (
    (here.parent / "v94/vues.html")
    .read_text()
    .replace("Paris en vol rasant", "Paris 9ᵉ · Du trottoir aux toits")
    .replace("&nbsp; 94", "&nbsp; 96")
)
tpl = tpl.replace(
    "'Même cadrage avant et après le travail sur la lumière et le verre. Le portail du Bouloi a également reçu une correction de lettrage.'",
    "'Déplacez le curseur pour comparer au même endroit. À gauche, le relevé initial. À droite, la reprise du 9ᵉ.'"
    " + (d.initial ? '  ·  Sur la vue de gauche, ' + d.initial[0].toLowerCase() + d.initial.slice(1) : '')",
).replace(
    "Les vues de géométrie sur CPU servent à examiner les formes. Images réduites pour cet album. Les mesures utilisent les PNG en pleine définition.",
    "40 comparaisons et 12 vues supplémentaires. © contributeurs OpenStreetMap · ODbL 1.0 / LiDAR HD IGN · Licence Ouverte 2.0.",
)
with ThreadPoolExecutor(4) as pool:
    page = tpl.replace("/*DATA*/", json.dumps(data, ensure_ascii=False)).replace(
        "/*IMAGES*/", json.dumps(list(pool.map(encode, files)))
    )
dest = Path("captures/paris96/Paris-9-avant-apres.html")
dest.parent.mkdir(parents=True, exist_ok=True)
dest.write_text(page)
