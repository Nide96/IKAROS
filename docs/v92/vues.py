"""Album autonome des vues de contrôle. Fournir les deux dossiers d'aperçus de Paris."""

import base64
import json
import subprocess
import sys
from pathlib import Path

before, after = map(Path, sys.argv[1:])
views = {
    "Étienne-Marcel × Montmartre": {
        "marcel-angle": "Vers le pan coupé",
        "marcel-fork": "En approche de la fourche",
        "marcel-haut": "Les quatre traversées vues du ciel",
        "marcel-retour": "Sens inverse sur Étienne-Marcel",
        "marcel-nord": "Débouché de la rue piétonne",
        "marcel-traversee": "Remontée de la rue Montmartre",
    },
    "Halles et Palais-Royal": {
        "centre-navarre": "La descente de Navarre",
        "centre-navnord": "Accès au RER depuis le nord",
        "centre-innocents": "Rue des Innocents",
        "centre-fontaine": "Retour vers la place",
        "pavillons-entree": "Entrée des Deux Pavillons",
        "pavillons-sortie": "Retour par les Deux Pavillons",
        "beaujolais-entree": "Entrée de Beaujolais",
        "beaujolais-sortie": "Retour par Beaujolais",
    },
    "Louvre et Tuileries": {
        "rive-nord": "Lemonnier côté nord",
        "rive-sud": "Lemonnier côté sud",
        "rive-tunnel": "Dans le tunnel",
        "rive-aerial": "La trémie depuis le ciel",
        "rive-carrousel": "Sous le pont du Carrousel",
        "rive-culee": "Le long de la culée",
        "rive-marche": "Place du Louvre",
        "rive-jardin": "Allée du Bord de l’Eau",
    },
    "Sentier et Marais": {
        "tissu-ponceau-portail": "Ponceau · le portail",
        "tissu-ponceau-jour": "Ponceau · les vitrines",
        "tissu-ponceau-haut": "Ponceau · sous le verre",
        "tissu-ponceau-aerien": "Ponceau · les toits",
        "tissu-ponceau-est": "Ponceau · accès est",
        "tissu-montmartre": "Cité Montmartre",
        "tissu-lemoine": "Passage Lemoine",
        "tissu-maure": "Passage du Maure",
        "tissu-archives": "Seuil des Archives",
        "tissu-trinite": "Passage de la Trinité",
        "tissu-impasse": "Impasse Saint-Denis",
        "tissu-cour": "Retour vers la cour",
    },
    "10ᵉ arrondissement": {
        "garex-wauxhall": "Cité du Wauxhall",
        "garex-ecuries": "Cour des Petites Écuries",
        "garex-jammes": "Rue Francis-Jammes",
        "garex-taylor": "Rue Taylor",
        "garex-boutron": "Impasse Boutron",
        "garex-martin": "Boulevard Saint-Martin",
    },
}


def encode(folder, key):
    picture = folder / (key + ".png")
    raw = subprocess.check_output(
        ["magick", str(picture), "-resize", "1440x900>", "-quality", "88", "webp:-"]
    )
    return "data:image/webp;base64," + base64.b64encode(raw).decode("ascii")


entries = []
for sector, jobs in views.items():
    for key, label in jobs.items():
        prev = encode(before, key) if key.startswith(("marcel-", "centre-")) else None
        entries.append([sector, label, prev, encode(after, key)])
assert len(entries) == 40 and sum(bool(r[2]) for r in entries) == 10
dest = Path("captures/paris92/Avant-apres.html")
dest.write_text(
    Path(__file__)
    .with_name("vues.html")
    .read_text()
    .replace("IKAROS_SCREENSHOTS", json.dumps(entries, ensure_ascii=False))
)
