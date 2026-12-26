"""Album autonome du 7e. Les 32 premières vues reprennent les caméras initiales."""

import base64
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

here = Path(__file__).parent
old = {
    row: "quartiers-paris-1798289394918"
    for row in (here / "avant.txt").read_text().splitlines()
}
labels = """Pont d’Iéna · Aval
Pont d’Iéna · Amont
Pont d’Iéna · Vue aérienne
Pont d’Iéna · Tour Eiffel
Quai Jacques-Chirac · Aval
Quai Jacques-Chirac · Amont
Promenade Marie de Roumanie
Habib-Bourguiba · Ouest
Habib-Bourguiba · Centre
Habib-Bourguiba · Est
Habib-Bourguiba · Depuis la Seine
Beaupassage · Rue du Bac
Beaupassage · Porches ouest
Beaupassage · Patio
Beaupassage · Boulevard Raspail
Rue de Grenelle · Vue masquée par la façade
Beaupassage · Vue aérienne
Rue Récamier
Rue Récamier · Retour
Place de Fontenoy · Nord
Place de Fontenoy · Sud
Place de Fontenoy · Vue aérienne
Place Vauban
Avenue de Breteuil
Souvenir
Chaban-Delmas
Menthon
Invalides
Pont Alexandre III
Promenade Gisèle-Halimi
Promenade Marceline Loridan-Ivens
Musée d’Orsay
Iéna · Sous le tablier
Iéna · Cheminement piéton
Rue du Bac · Intérieur
Rue de Grenelle · Intérieur
Boulevard Raspail · Intérieur
Beaupassage · Cour
Habib-Bourguiba · Garde-corps
Marceline Loridan-Ivens · Berge basse""".splitlines()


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
extra = (here / "complement.txt").read_text().splitlines()
rows.extend(extra)
labels.extend(
    [
        "Grenelle · Depuis la rue",
        "Grenelle · Depuis la cour",
        "Récamier · Axe de vol",
        "Raspail · Vitrines",
    ]
)
stills = [row for row in rows if not row.startswith("verre-")]
for i, (row, label) in enumerate(zip(stills, labels, strict=True)):
    name = row.split()[0]
    group = [
        "Iéna et les quais",
        "Beaupassage",
        "Trottoirs et places",
        "Monuments et rives",
        "Vues complémentaires",
    ][sum(i >= j for j in (11, 17, 27, 32))]
    site = {"name": name, "title": label, "group": group}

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
    site["gpu"] = add(sys.argv[2] if row in extra else sys.argv[1])
    data.append(site)
tpl = (
    (here.parent / "v94/vues.html")
    .read_text()
    .replace("Paris en vol rasant", "Paris 7ᵉ · De la tour Eiffel à Beaupassage")
    .replace("&nbsp; 94", "&nbsp; 99")
)
tpl = tpl.replace(
    "'Même cadrage avant et après le travail sur la lumière et le verre. Le portail du Bouloi a également reçu une correction de lettrage.'",
    "'Déplacez le curseur pour comparer au même endroit. À gauche, le relevé initial. À droite, la reprise du 7ᵉ.'"
    " + (d.initial ? '  ·  Sur la vue de gauche, ' + d.initial[0].toLowerCase() + d.initial.slice(1) : '')",
).replace(
    "Les vues de géométrie sur CPU servent à examiner les formes. Images réduites pour cet album. Les mesures utilisent les PNG en pleine définition.",
    "32 comparaisons et 12 vues supplémentaires. © contributeurs OpenStreetMap · ODbL 1.0 / LiDAR HD IGN · Licence Ouverte 2.0.",
)
with ThreadPoolExecutor(4) as pool:
    page = tpl.replace("/*DATA*/", json.dumps(data, ensure_ascii=False)).replace(
        "/*IMAGES*/", json.dumps(list(pool.map(encode, files)))
    )
dest = Path("captures/paris99/Paris-7-avant-apres.html")
dest.parent.mkdir(parents=True, exist_ok=True)
dest.write_text(page)
