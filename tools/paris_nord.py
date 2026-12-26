"""Street axes shared by the Centre-Nord diagnostic and the storefront probes."""

import osmium
import pyproj
from shapely import LineString, box, get_parts

PBF = "aaae1985604d779a10a1df4229d91ee39643dfaaad2c6b8750d950abbb9af920"
LOTS = [
    [
        "Rue Montmartre",
        "Rue du Jour",
        "Rue Mandar",
        "Rue Bachaumont",
        "Rue Léopold-Bellan",
        "Rue du Mail",
        "Rue de Cléry",
        "Rue du Sentier",
        "Rue des Jeûneurs",
        "Rue Saint-Marc",
        "Rue d'Aboukir",
        "Rue Saint-Fiacre",
    ],
    [
        "Rue Montorgueil",
        "Rue des Petits Carreaux",
        "Rue Poissonnière",
        "Rue Tiquetonne",
        "Rue Saint-Sauveur",
        "Rue Marie Stuart",
        "Rue Dussoubs",
        "Rue du Nil",
        "Passage du Grand-Cerf",
        "Passage du Bourg l'Abbé",
        "Rue de Palestro",
    ],
    [
        "Rue Étienne Marcel",
        "Rue Greneta",
        "Rue Réaumur",
        "Boulevard de Sébastopol",
        "Rue de Turbigo",
        "Rue du Temple",
        "Rue Saint-Denis",
        "Rue Saint-Martin",
        "Rue Notre-Dame-de-Nazareth",
        "Rue du Caire",
    ],
    [
        "Galerie Montmartre",
        "Passage des Panoramas",
        "Boulevard Montmartre",
        "Passage Jouffroy",
        "Rue de la Grange Batelière",
        "Passage Verdeau",
        "Rue du Faubourg Montmartre",
        "Rue Cadet",
        "Rue Richer",
        "Boulevard Poissonnière",
        "Rue du Faubourg Poissonnière",
    ],
    [
        "Boulevard de Bonne Nouvelle",
        "Boulevard Saint-Denis",
        "Boulevard Saint-Martin",
        "Rue du Faubourg Saint-Denis",
        "Rue du Faubourg Saint-Martin",
        "Passage Brady",
        "Boulevard de Strasbourg",
        "Rue du Château d'Eau",
        "Boulevard de Magenta",
        "Rue d'Enghien",
        "Rue de Paradis",
        "Rue de la Fidélité",
    ],
]
# Boundary at Rue de Paradis in the west and Gare de l'Est in the east.
NORTH = {
    "Rue du Faubourg Poissonnière": -2071.28,
    "Boulevard de Magenta": -1350,
    "Rue du Faubourg Saint-Martin": -2110,
    "Rue du Faubourg Saint-Denis": -2110,
    "Boulevard de Strasbourg": -2110,
}
SOUTH = {"Rue du Temple": -829.23}
WINDOW = box(3500, -2200, 5580, -500)
ROADS = {
    "primary",
    "secondary",
    "tertiary",
    "unclassified",
    "living_street",
    "residential",
    "pedestrian",
    "footway",
    "steps",
    "primary_link",
    "secondary_link",
    "tertiary_link",
}


class Roads(osmium.SimpleHandler):
    def __init__(self):
        super().__init__()
        self.lines = {name: [] for lot in LOTS for name in lot}
        self.backdrop = []
        self.proj = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)

    def xy(self, p):
        x, y = self.proj.transform(p.lon, p.lat)
        return round(x - 647900, 2), round(6862100 - y, 2)

    def way(self, way):
        tags = way.tags
        kind = tags.get("highway")
        if kind not in ROADS or len(way.nodes) < 2 or not way.nodes[0].location.valid():
            return
        p = way.nodes[0].location
        if not (2.31 < p.lon < 2.39 and 48.85 < p.lat < 48.90):
            return
        if (
            tags.get("area") == "yes"
            or tags.get("indoor") == "yes"
            or tags.get("access")
            in ("private", "no", "customers", "delivery", "permit")
            or tags.get("footway") == "sidewalk"
            or tags.get("layer", "").startswith("-")
            or (tags.get("tunnel") == "yes" and way.id != 111652423)
        ):
            return
        if not all(n.location.valid() for n in way.nodes):
            return
        name = tags.get("name")
        chosen = name in self.lines
        if not chosen and kind in ("steps", "footway"):
            return
        line = LineString([self.xy(n.location) for n in way.nodes])
        if not WINDOW.intersects(line):
            return
        if chosen:
            bounds = box(3500, NORTH.get(name, -2200), 5580, SOUTH.get(name, -600))
            for part in get_parts(line.intersection(bounds)):
                if part.length > 0.01:
                    self.lines[name].append((way.id, part))
        for part in get_parts(line.intersection(WINDOW)):
            if part.length > 1:
                self.backdrop.append(
                    [[round(x), round(z)] for x, z in part.simplify(0.8).coords]
                )
