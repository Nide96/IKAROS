"""OSM roads and storefront uses in the 11th district in the local Lambert frame."""

import json
from pathlib import Path

import osmium
import pyproj
import shapely as s

STREETS = """Rue Oberkampf
Rue de la Roquette
Rue de Charonne
Rue du Faubourg Saint-Antoine
Boulevard Voltaire
Boulevard Richard-Lenoir
Avenue Parmentier
Avenue Ledru-Rollin
Rue Jean-Pierre Timbaud
Rue Saint-Maur
Rue de Lappe
Rue de la Folie-Méricourt
Rue Saint-Sébastien
Avenue de la République
Boulevard Beaumarchais
Rue Amelot
Rue du Chemin Vert
Rue de Montreuil
Rue du Faubourg du Temple
Rue de la Fontaine au Roi
Rue de la Folie Regnault
Rue des Boulets
Boulevard de Ménilmontant
Boulevard de Belleville
Boulevard des Filles du Calvaire
Boulevard de Charonne
Rue Popincourt""".splitlines()


class Survey(osmium.SimpleHandler):
    def __init__(self):
        super().__init__()
        self.proj = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)
        self.roads, self.entries, self.crossings = [], [], []

    def xz(self, p):
        x, z = self.proj.transform(p.lon, p.lat)
        return round(x - 647900, 2), round(6862100 - z, 2)

    @staticmethod
    def in_zone(p):
        return 2.355 < p.lon < 2.405 and 48.843 < p.lat < 48.878

    def node(self, n):
        if not self.in_zone(n.location):
            return
        t = n.tags
        kind = t.get("shop") or t.get("amenity") or t.get("craft") or t.get("tourism")
        if t.get("highway") == "street_lamp":
            kind = "street_lamp"
        if kind:
            self.entries.append(
                [self.xz(n.location), kind, t.get("name", ""), int(n.id)]
            )
        if t.get("highway") == "crossing" and t.get("crossing:markings") != "no":
            self.crossings.append([self.xz(n.location), int(n.id)])

    def way(self, w):
        t = w.tags
        kind = t.get("highway")
        if (
            kind
            not in (
                "primary",
                "secondary",
                "tertiary",
                "unclassified",
                "residential",
                "living_street",
                "pedestrian",
                "cycleway",
                "service",
            )
            or t.get("area") == "yes"
            or t.get("tunnel") == "yes"
            or not all(n.location.valid() for n in w.nodes)
            or len(w.nodes) < 2
            or not self.in_zone(w.nodes[0].location)
        ):
            return
        name = t.get("name", "")
        coords = [self.xz(n.location) for n in w.nodes]
        self.roads.append([coords, name, kind, t.get("lanes"), int(w.id)])


if __name__ == "__main__":
    import sys

    d = Survey()
    d.apply_file(sys.argv[1], locations=True)
    Path(sys.argv[2]).write_text(
        json.dumps((d.roads, d.entries, d.crossings), ensure_ascii=False)
    )
    print(len(d.roads), len(d.entries), len(d.crossings))
    for name in STREETS:
        parts = [
            s.LineString(r)
            for r, n, t, *_ in d.roads
            if n == name and t not in ("cycleway", "service")
        ]
        print(
            name,
            len(parts),
            round(sum(p.length for p in parts)),
            s.MultiLineString(parts).bounds,
        )
