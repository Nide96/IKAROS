"""Album autonome. Les 49 premières vues reprennent les caméras de l'inspection."""

import base64
import csv
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

here = Path(__file__).parent
before = here.parent / "v97"
old = {}
for n, t in [
    ("vues", "1798286397426"),
    ("retour", "1798286529421"),
]:
    for row in (before / f"{n}-5.txt").read_text().splitlines():
        old[row] = "quartiers-paris-" + t
with (before / "reperes.txt").open() as f:
    repere = list(csv.DictReader(f, delimiter="|"))[:28]
    labels = [r["lieu"] for r in repere]
labels += [
    "Port-Royal · Boulevard",
    "Pascal · Vue aérienne",
    "Broca · Vue aérienne",
    "Broca · Vers le nord",
    "Rollin · Deux volées",
    "Rollin · Palier supérieur",
    "Mangin · Côté haut",
    "Jaillot · Accès",
    "Mouffetard · Devantures",
    "Jean-Calvin · Côté est",
    "Clos-Bruneau · Depuis la rue",
    "Bœufs · Retour",
    "Muséum · Entrée",
    "Sainte-Geneviève · Parvis",
    "Jardin des Plantes · Allées",
    "Jardin des Plantes · Vue aérienne",
    "Montebello · Depuis la Seine",
    "Tournelle · Depuis la Seine",
    "Saint-Julien · Square",
    "Cluny · Thermes",
    "Haut-Pas · Côté rue",
    "Pascal · Sous le boulevard",
    "Broca · Sous le boulevard",
    "Postes · Sous le porche",
    "Patriarches · Retour vers Mouffetard",
    "Rue Rollin · Depuis la place",
    "Allée Mangin · Vers la serre",
    "Clos-Bruneau · Escalier couvert",
    "Jean-Calvin · Sous le porche",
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
# Le recadrage haut de Mangin montre le nouveau niveau depuis la surface.
stills[3], stills[34] = stills[34], stills[3]
labels[34] = "Mangin · Ancienne caméra désormais sous le sol"
stills[7], stills[38] = stills[38], stills[7]
labels[38] = "Clos-Bruneau · Rue adjacente"
stills[27], stills[43] = stills[43], stills[27]
labels[43] = "Jardin des Plantes · Sous les arbres"
for i, (row, label) in enumerate(zip(stills, labels, strict=True)):
    name = row.split()[0]
    group = [
        "01 à 12 · Priorités",
        "13 à 28 · Autres sites",
        "Contrechamps",
        "Nouvelles vues",
    ][sum(i >= j for j in (12, 28, 49))]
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

    if row in old:
        site["old"] = add(old[row])
    site["gpu"] = add(sys.argv[1])
    data.append(site)
tpl = (
    (here.parent / "v94/vues.html")
    .read_text()
    .replace("Paris en vol rasant", "Paris 5ᵉ · Autour de la montagne Sainte-Geneviève")
    .replace("&nbsp; 94", "&nbsp; 98")
)
tpl = tpl.replace(
    "'Même cadrage avant et après le travail sur la lumière et le verre. Le portail du Bouloi a également reçu une correction de lettrage.'",
    "'Déplacez le curseur pour comparer au même endroit. À gauche, le relevé initial. À droite, la reprise du 5ᵉ.'"
    " + (d.initial ? '  ·  Sur la vue de gauche, ' + d.initial[0].toLowerCase() + d.initial.slice(1) : '')",
).replace(
    "Les vues de géométrie sur CPU servent à examiner les formes. Images réduites pour cet album. Les mesures utilisent les PNG en pleine définition.",
    "49 comparaisons et 8 vues supplémentaires. © contributeurs OpenStreetMap · ODbL 1.0 / LiDAR HD IGN · Licence Ouverte 2.0.",
)
with ThreadPoolExecutor(4) as pool:
    page = tpl.replace("/*DATA*/", json.dumps(data, ensure_ascii=False)).replace(
        "/*IMAGES*/", json.dumps(list(pool.map(encode, files)))
    )
dest = Path("captures/paris98/Paris-5-avant-apres.html")
dest.parent.mkdir(parents=True, exist_ok=True)
dest.write_text(page)
