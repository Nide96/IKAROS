"""Album autonome. Trois racines en entrée, géométrie CPU, captures v93 puis v94."""

import base64
import csv
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

cpu, old, gpu = map(Path, sys.argv[1:])
here = Path(__file__).parent
names = [
    line.split()[0]
    for line in Path("src/gpu/quarter_views.txt").read_text().splitlines()
    if line.strip()
]
groups = [
    (
        "Verrières en mouvement",
        26,
        """Galerie Vivienne|Galerie Colbert|Grand-Cerf|Véro-Dodat|Passage du Prado|Passage du Caire|Bourg-l’Abbé""",
    ),
    (
        "Lumière des passages",
        0,
        """Véro-Dodat · Damier|Portail du Bouloi|Lanternes du seuil|Caissons peints|Le luthier|Retour au Bouloi|Véro-Dodat · Toiture|Prado · Galerie|Prado · Imposte|Prado · Rotonde|Prado · Coupole|Prado · Retour|Vivienne · Nef|Vivienne · Marches|Colbert · Nef|Colbert · Rotonde|Grand-Cerf|Bourg-l’Abbé|Panoramas|Jouffroy|Verdeau|Brady|Vendôme|Caire · Bifurcation|Caire · Verrière|Jacobins""",
    ),
    (
        "Forum des Halles",
        33,
        """Aile nord · 12 s|Aile nord · 21 s|Aile sud|Porte Lescot|Jonction des allées""",
    ),
    (
        "Louvre et Tuileries",
        38,
        """Pont des Arts|Escalier amont|Escalier aval|Palier haut|Pont du Carrousel|Pied des marches|Depuis le quai haut|Rampe du port|Quai Aimé-Césaire|Entrée de la trémie""",
    ),
    (
        "Innocents et Châtelet",
        48,
        """Pieds d’arbre|Arcades|Fontaine|Bancs plantés|Approche nord|Théâtre|Avenue Victoria|Arceaux vélo|Place du Châtelet""",
    ),
    (
        "Du canal à Fabien",
        57,
        """Boutron|Contre-plongée|Avenue de Verdun|Socle du lampadaire|Square|Raoul-Follereau|Colonel-Fabien""",
    ),
]
frames = []
data = []
metrics = {}
with (here / "verre.csv").open() as f:
    for row in csv.DictReader(f):
        metrics.setdefault(row["lieu"], []).append(float(row["residu_moyen"]))


def ref(p, crop=False):
    frames.append((p, crop))
    return len(frames) - 1


for category, start, titles in groups:
    for j, title in enumerate(titles.split("|"), start):
        name = names[j]
        item = {
            "group": category,
            "title": title,
            "name": name,
            "gpu": ref(gpu / (name + ".png")),
        }
        if start == 26:
            for view in ("series", "crop"):
                item[view] = [
                    [
                        ref(gpu / f"{name}-{m}-{i}.png", view == "crop")
                        for i in range(16)
                    ]
                    for m in ["mask", "blend"]
                ]
            item["res"] = metrics[name]
        elif start == 0:
            item["old"] = ref(old / (name + ".png"))
        elif start >= 38:
            item["cpu"] = [ref(cpu / m / (name + ".png")) for m in ["old", "new"]]
        data.append(item)

assert len(data) == len({i["name"] for i in data}) == len(names)


def encode(frame):
    p, crop = frame
    # Les mesures dans verre.csv portent sur les PNG originaux.
    size = "1152x720>" if "-mask-" in p.name or "-blend-" in p.name else "1440x900>"
    options = (
        ["-crop", "384x240+768+150", "+repage", "-define", "webp:lossless=true"]
        if crop
        else ["-resize", size, "-quality", "87"]
    )
    webp = subprocess.check_output(
        ["magick", p, *options, "webp:-"],
        env=dict(os.environ, MAGICK_THREAD_LIMIT="1"),
    )
    return "data:image/webp;base64," + base64.b64encode(webp).decode("ascii")


with ThreadPoolExecutor(5) as pool:
    html = (
        (here / "vues.html")
        .read_text()
        .replace("/*DATA*/", json.dumps(data, ensure_ascii=False))
    )
    result = html.replace("/*IMAGES*/", json.dumps(list(pool.map(encode, frames))))
    Path("captures/paris94/Paris-en-vol-rasant.html").write_text(result)
