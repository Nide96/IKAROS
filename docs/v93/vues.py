"""Album autonome. Captures Vulkan et comparaison de géométrie à cadrage constant."""

import base64
import csv
import json
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

cpu, gpu = map(Path, sys.argv[1:])
views = {
    "54 · Galerie Véro-Dodat": {
        "vero-damier": "Au ras du damier",
        "vero-portail": "Le portail du Bouloi",
        "vero-bouloi": "Les lanternes du seuil",
        "vero-luthier": "La vitrine du luthier",
        "vero-plafond": "Caissons et verrière",
        "vero-arts": "Les marchands d’art",
        "vero-rousseau": "Rue Jean-Jacques-Rousseau",
        "vero-reverse": "Retour vers le Bouloi",
        "vero-verre": "La verrière centrale",
        "vero-toits": "Les trois cours vues du ciel",
        "bouloi-rue": "Rue du Bouloi",
    },
    "55 · Passage du Prado": {
        "prado-galerie": "Depuis le boulevard Saint-Denis",
        "prado-boulevard": "Le porche du 18-20",
        "prado-consoles": "Les consoles polychromes",
        "prado-imposte": "La jonction des verrières",
        "prado-filao": "Devantures sous la verrière",
        "prado-rotonde": "Le coude de la rotonde",
        "prado-coupole": "La couronne à huit pans",
        "prado-ouest": "Vers la rue du Faubourg-Saint-Denis",
        "prado-laverie": "La laverie",
        "prado-faubourg": "Le porche du 12",
        "prado-retour": "Retour par la galerie ouest",
        "prado-sud": "Retour vers le boulevard",
        "prado-toits": "L’équerre vue du ciel",
    },
    "Défis · Sport FPV": {
        f"{code}-v1-{i}": f"{title} · {stage}"
        for code, title in [("vero", "Damier"), ("prado", "L’Équerre")]
        for i, stage in enumerate(("Départ", "Fantôme", "Arrivée"))
    },
    "Palais-Royal": {
        "palais-potier": "Passage Potier, côté Montpensier",
        "palais-potiercour": "La cour haute",
        "palais-potierjardin": "Les onze marches de Potier",
        "palais-perron": "L’escalier du Perron",
        "palais-nemours": "À la croisée des galeries",
        "palais-theatre": "La sortie du Théâtre-Français",
        "palais-theatred": "La colonnade",
    },
    "Marché Saint-Honoré": {
        "jacobins-sud": "Passage des Jacobins, entrée sud",
        "jacobins-axe": "Sous les passerelles",
        "jacobins-verre": "La couverture de verre",
        "jacobins-nord": "Entrée nord",
        "jacobins-retour": "Retour vers la place",
        "jacobins-toits": "L’atrium vu du ciel",
        "jacobins-front": "Le front du marché",
    },
    "Pont Neuf et Halles": {
        "dauphine-henri": "Rue Henri-Robert",
        "dauphine-sud": "Place Dauphine, branche sud",
        "dauphine-nord": "Place Dauphine, branche nord",
        "dauphine-haut": "La pointe de l’île de la Cité",
        "opportune-distant": "Le fronton de Sainte-Opportune",
        "opportune-arches": "Sous les trois arches",
        "opportune-nord": "Retour par les Innocents",
        "village-devant": "Le 91 rue Saint-Honoré",
        "village-entree": "Le porche du Village",
        "village-cour": "Le fond de la cour",
        "hongrie-est": "Le passage de la Reine-de-Hongrie",
        "hongrie-cour": "La liaison entre les cours",
        "quentin": "La rampe de Maurice-Quentin",
    },
    "Saint-Vincent, Chapelle et Jaurès": {
        "nordx-liszt": "Place Franz-Liszt",
        "nordx-bossuetbas": "Les marches de Bossuet",
        "nordx-fenelonbas": "Les marches de Fénelon",
        "nordx-maubeuge": "Le mur de Lariboisière",
        "nordx-nordhaut": "Boulevard de la Chapelle, voies du Nord",
        "nordx-norddessous": "Sous le tablier du Nord",
        "nordx-est": "Le viaduc de l’Est",
        "nordx-esthaut": "Les voies de l’Est",
        "nordx-jaures": "Station Jaurès",
        "nordx-canal": "Quai de Jemmapes",
    },
}


def encode(picture):
    raw = subprocess.check_output(
        ["magick", str(picture), "-resize", "1440x900>", "-quality", "87", "webp:-"]
    )
    return "data:image/webp;base64," + base64.b64encode(raw).decode("ascii")


def view(job):
    sector, key, label = job
    name = key + ".png"
    pair = (
        [encode(cpu / stage / name) for stage in ("old", "new")]
        if "-v1-" not in key
        else [None, None]
    )
    return [sector, label, *pair, encode(gpu / name)]


jobs = [
    (area, key, title) for area, group in views.items() for key, title in group.items()
]
with ThreadPoolExecutor(max_workers=5) as pool:
    entries = list(pool.map(view, jobs))
assert len(entries) == 67 and sum(bool(r[2]) for r in entries) == 61
flights = []
for route, seconds in [("vero", 48), ("prado", 64)]:
    rows = list(csv.reader((cpu.parent / (route + ".csv")).open()))
    assert len(rows) == 60 * seconds
    flights.append(
        [
            [round(float(line[i]), 3) for i in (4, 5, 6)]
            for line in [rows[0], *rows[5::6]]
        ]
    )
html = Path(__file__).with_name("vues.html").read_text()
Path("captures/paris93/Paris-au-ras-des-rues.html").write_text(
    html.replace("IKAROS_SCREENSHOTS", json.dumps(entries, ensure_ascii=False)).replace(
        "IKAROS_FLIGHTS", json.dumps(flights)
    )
)
