"""Album autonome de contrôle des 385 points de la campagne."""

import base64
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

here = Path(__file__).parent
old = {
    row: "quartiers-paris-1798290528530"
    for row in (here / "vues.txt").read_text().splitlines()
}
labels = """Port de la Bourdonnais · Promenade
Passerelle Debilly · Raccord du quai
Passerelle Debilly · Vue aérienne
Avenue du Docteur-Brouardel
Avenue du Général-Ferrié
Place de Fontenoy · UNESCO
Alexandre III · Pylône est
Alexandre III · Pylône ouest
Alexandre III · Berge basse
Esplanade Habib-Bourguiba
Loridan-Ivens · Aval
Loridan-Ivens · Retour
Quai Jacques-Chirac
Square de Luynes
Place du Marché Saint-Honoré
Terrasse des Feuillants
Allée Elsa-Triolet
Rue du Chat-qui-Pêche
Impasse Bouvart
Allée Marcellin-Boule
Rue Chaptal
Rue Choron
Avenue de Verdun
Place Raoul-Follereau
Impasse Boutron
Rue Scribe
Port de la Tournelle · Au sol
Montebello · Sur le quai
Montebello · Depuis la Seine
Port de la Tournelle · Depuis la Seine
Allée Jules-Supervielle
Rue Rambuteau
Rue Albert-Camus
Rue de Dunkerque
Rue du Grenier-Saint-Lazare
Passage Brady
Rue du Chat-qui-Pêche · Retour
Impasse Bouvart · Retour
Montebello · Sous la culée
Montebello · Retour
Port Saint-Bernard
La Tournelle · Retour""".splitlines()


def encode(path):
    frame = subprocess.check_output(
        ["magick", path, "-resize", "1200x750", "-quality", "86", "webp:-"],
        env={**os.environ, "MAGICK_THREAD_LIMIT": "1"},
    )
    return "data:image/webp;base64," + base64.b64encode(frame).decode()


data = []
files = []
# La rotation sous verrière est réservée au contrôle du relais.
rows = (here / "apres.txt").read_text().splitlines()
notes = dict(line.split(" ", 1) for line in (here / "legendes.txt").read_text().splitlines())
stills = [row for row in rows if not row.startswith("verre-")]
for i, (row, label) in enumerate(zip(stills, labels, strict=True)):
    name = row.split()[0]
    group = [
        "7ᵉ · Tour Eiffel et quais",
        "1ᵉʳ · Halles et Feuillants",
        "5ᵉ · Rues et jardin",
        "9ᵉ et 10ᵉ · Trottoirs",
        "5ᵉ · Ports",
        "Vues après travaux",
    ][sum(i >= j for j in (14, 17, 20, 26, 30))]
    site = {"name": name, "title": label, "group": group, "note": notes[name]}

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
    .replace("Paris en vol rasant", "Paris · Les rues en vol rasant")
    .replace("&nbsp; 94", "&nbsp; 100")
)
# Les images témoins (ponts, trémies, mobilier conservé) ont aussi leur légende.
start = tpl.index(" el('info').textContent=")
end = tpl.index(" showFrame();", start)
tpl = (
    tpl[:start]
    + " el('info').textContent=(compare?'Glissez pour comparer. ':'')+d.note;\n"
    + tpl[end:]
).replace(
    "Les vues de géométrie sur CPU servent à examiner les formes. Images réduites pour cet album. Les mesures utilisent les PNG en pleine définition.",
    "30 comparaisons et 12 vues supplémentaires. © contributeurs OpenStreetMap · ODbL 1.0 / LiDAR HD IGN · Licence Ouverte 2.0.",
)
with ThreadPoolExecutor(4) as pool:
    page = tpl.replace("/*DATA*/", json.dumps(data, ensure_ascii=False)).replace(
        "/*IMAGES*/", json.dumps(list(pool.map(encode, files)))
    )
dest = Path("captures/paris100/Paris-rues-avant-apres.html")
dest.parent.mkdir(parents=True, exist_ok=True)
dest.write_text(page)
