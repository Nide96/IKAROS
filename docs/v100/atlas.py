"""Plan de la campagne des 385 points, à partir de la sonde, sans reclassement manuel des résultats."""

import csv
import json
import subprocess
import sys
from pathlib import Path

from pyproj import Transformer

here = Path(__file__).parent
base = here.parent / "v99"
sys.path.insert(0, str(base))
from planche import draw


def read(path):
    with path.open() as stream:
        return list(csv.DictReader(stream))


def reason(r):
    name = r["rue"]
    if r["signal"] == "levé":
        if r["nature_avant"] == "arbre":
            return (
                "Arbre retiré du passage"
                if name == "Allée Marcellin Boule"
                else "Branches basses relevées et tronc conservé"
            )
        if r["nature_avant"] == "détail":
            return "Fût du candélabre décalé, lanterne en place"
        if name in ("Rue du Chat Qui Pêche", "Impasse Bouvart"):
            return "Recul local de façade et reprise du pavage"
        if name == "Port de Montebello" and r["contact_avant"] == "1":
            return "Chemin dégagé au pied du pont au Double"
        if name == "Rue Rambuteau":
            return "Joint de dalles ressoudé"
        if name == "Promenade Marceline Loridan-Ivens":
            return "Promenade élargie côté mur, arbres en conflit retirés"
        return "Profil du sol raccordé aux niveaux voisins"
    for streets, note in [
        (
            ["Passage de la Canopée"],
            "Ancien axe à travers les vitrines. Suivre les galeries latérales",
        ),
        (
            [
                "Place Marguerite de Navarre",
                "Allée Saint-John Perse",
                "Allée Blaise-Cendrars",
            ],
            "Vérifier les étages de la rampe et les trémies du Forum",
        ),
        (
            ["Quai Aimé Césaire"],
            "Profil transversal au bord de la trémie, garde-corps conservé",
        ),
        (
            ["Port du Louvre", "Pont Royal"],
            "Soutènement ou obstacle de rive. Contrôler le chemin côté Seine",
        ),
        (["Rue des Innocents"], "Mobilier conservé. Approche au sud des grilles"),
        (
            [
                "Avenue de Verdun",
                "Impasse Boutron",
                "Place Raoul Follereau",
                "Square de Verdun",
            ],
            "Mobilier et abords des marches conservés. Suivre le chemin de côté",
        ),
        (
            ["Pont Alexandre III"],
            "Pylônes et culée conservés. Deux trajets sur le tablier et un en bas contrôlés",
        ),
        (
            [
                "Pont d'Iéna",
                "Boulevard de Port-Royal",
                "Rue Marie-Éléonore de Bellefond",
            ],
            "Deux niveaux à distinguer. Sonde placée sur la rue basse",
        ),
        (
            ["Passage E/9", "Ruelle de la Roche", "Passage F/7"],
            "Accès à confirmer sur place avant de modifier le bâti",
        ),
        (
            ["Port de la Bourdonnais", "Esplanade Habib Bourguiba"],
            "Bord de quai et raccord aux garde-corps à contrôler",
        ),
        (
            [
                "Port de la Tournelle",
                "Port de Montebello",
                "Promenade Marceline Loridan-Ivens",
            ],
            "Revoir le raccord entre la rive basse et le chemin, sans modifier la ligne d’eau",
        ),
        (["Allée Elsa Triolet"], "Vérifier le tronc et la largeur libre du passage"),
        (
            ["Corridor de Metz", "Corridor de Nîmes", "Corridor de Valenciennes"],
            "Invalides, accès intérieurs à confirmer avant toute ouverture",
        ),
        (["Place Maurice Quentin"], "Pente confirmée par le LiDAR, conservée"),
    ]:
        if name in streets:
            return note
    return (
        "Profil de pente ou seuil à contrôler en vol"
        if r["contact_apres"] == "0"
        else "Obstacle à contrôler sur le terrain"
    )


def main(work):
    out = Path("captures/paris100")
    out.mkdir(exist_ok=True, parents=True)
    subprocess.run(
        [sys.executable, here.parent / "v93/vol.py", work, "--v100"], check=True
    )
    geo = out / "Paris-urbanisation.geojson"
    doc = json.loads(geo.read_text())
    tr = Transformer.from_crs(2154, 4326, always_xy=True)
    pts = []
    rows = read(here / "bilan.csv")
    assert len(rows) == 385 and sum(r["signal"] == "levé" for r in rows) == 169
    for r in rows:
        a, x, z, osm = int(r["arr"]), float(r["x"]), float(r["z"]), int(r["osm"])
        k = 0 if r["signal"] == "levé" else 1 + int(r["contact_apres"])
        info = reason(r)
        offset = r["decalage_m_apres"]
        focus = ""
        if k == 2:
            if offset == "-":
                focus = "serre"
                info += " · Aucun segment libre testé jusqu’à 1,50 m de chaque côté"
            else:
                focus = "decale"
                info += (
                    " · Segment libre à "
                    + str(abs(float(offset))).replace(".", ",")
                    + " m sur le côté"
                )
        elif k == 1:
            focus = "axe" if float(r["axe_2m_apres"]) >= 0.30 else "lateral"
        pts.append(
            [
                x,
                z,
                a,
                r["rue"],
                k,
                osm,
                False,
                float(r["axe_2m_apres"]),
                float(r["travers_2m_apres"]),
                info,
                focus,
            ]
        )
        doc["features"].append(
            {
                "type": "Feature",
                "geometry": {
                    "type": "Point",
                    "coordinates": [
                        round(t, 7) for t in tr.transform(647900 + x, 6862100 - z)
                    ],
                },
                "properties": {
                    "name": r["rue"],
                    "arr": a,
                    "osm": osm,
                    "statut": ["Levé", "Relief", "Contact"][k],
                    "note": info,
                    "filtre": focus,
                },
            }
        )
    data = {
        s: json.loads((work / (s + ".json")).read_text())
        for s in ("base", "vol", "cover")
    }
    data.update(
        pts=pts,
        focus=5,
        caption=[
            "BILAN DES 385 POINTS",
            "169 alertes levées sur sept secteurs",
            "216 points restent au registre,",
            "dont 69 contacts et 147 dénivelés.",
        ],
    )
    page = (
        (base / "carte.html")
        .read_text()
        .replace("130 calques", "131 calques")
        .replace(
            "Les points comparent les premières inspections au dernier relevé.",
            "Sur les 385 points de la campagne, 169 alertes ont disparu. Les 216 restantes sont annotées sur la carte.",
        )
        .replace("Paris à hauteur de drone", "Paris · Suivi des 385 points")
    )

    def compact(o):
        return json.dumps(o, ensure_ascii=False, separators=(",", ":"))

    geo.write_text(compact(doc))
    (out / "Paris-urbanisation.html").write_text(
        page.replace("IKAROS_DATA_PLACEHOLDER", compact(data).replace("</", "<\\/"))
    )
    draw(data, out)


if __name__ == "__main__":
    main(Path(sys.argv[1]))
