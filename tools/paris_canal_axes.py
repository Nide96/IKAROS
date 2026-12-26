"""Public street and canal axes in the IKAROS Paris frame, in metres.

The survey includes the scenery north of the original flight boundary.
Source: © OpenStreetMap contributors, ODbL 1.0, https://www.openstreetmap.org/copyright
"""

import paris_nord
from paris_nord import NORTH as PREVIOUS_NORTH
from paris_nord import ROADS
from paris_nord import Roads as CentreRoads
from shapely import LineString, Polygon, box, get_parts

PBF = paris_nord.PBF
WINDOW = box(3200, -3050, 6080, -970)
SECTORS = (
    "Cadet et Martyrs",
    "Magenta et gare de l’Est",
    "République et faubourg du Temple",
    "Canal et passerelles",
    "Louis-Blanc et Stalingrad",
)
LOTS = [
    [
        "Rue Lamartine",
        "Rue de Châteaudun",
        "Rue Notre-Dame-de-Lorette",
        "Rue des Martyrs",
        "Rue de Maubeuge",
        "Rue Marguerite de Rochechouart",
        "Rue Louise-Émilie de La Tour d'Auvergne",
        "Rue Condorcet",
        "Avenue Trudaine",
        "Boulevard Marguerite de Rochechouart",
        "Rue du Faubourg Poissonnière",
    ],
    [
        "Boulevard de Magenta",
        "Rue du Faubourg Saint-Denis",
        "Rue de Chabrol",
        "Rue du 8 Mai 1945",
        "Rue de Dunkerque",
        "Rue Saint-Laurent",
        "Rue des Récollets",
        "Avenue de Verdun",
        "Rue La Fayette",
    ],
    [
        "Place de la République",
        "Rue du Faubourg du Temple",
        "Rue Beaurepaire",
        "Rue de Lancry",
        "Rue Lucien Sampaix",
        "Rue Dieu",
        "Rue de Marseille",
        "Rue Bichat",
        "Rue Alibert",
        "Rue des Vinaigriers",
        "Rue de la Grange aux Belles",
    ],
    [
        "Quai de Valmy",
        "Quai de Jemmapes",
        "Passerelle Jane Birkin",
        "Passerelle Maria Schneider",
        "Pont Bernadette Lafont",
        "Passerelle Emmanuelle Riva",
        "Pont Hélène Duc",
        "Passerelle Arletty",
        "Passerelle Michèle Morgan",
        "Pont Maria Casarès",
        "Pont Maria Pacôme",
    ],
    [
        "Rue du Faubourg Saint-Martin",
        "Rue Louis Blanc",
        "Rue du Château Landon",
        "Rue Eugène Varlin",
        "Rue des Écluses Saint-Martin",
        "Rue Alexandre Parodi",
        "Rue de l'Hôpital Saint-Louis",
        "Place de la Bataille de Stalingrad",
    ],
]
# Do not project shops onto these axes or place shop fixtures near their ends.
EXCLUDE_SHOPS = frozenset(["Place de la République", *LOTS[3][2:]])

# Only the two public swing bridges use highway=service. Their decks and
# the pedestrian bridge steps are useful probes, not car routes.
SWING = {"Pont Hélène Duc", "Pont Bernadette Lafont"}
# Unnamed stair flights sharing a node with the named deck in the pinned PBF.
STAIRS = {
    1169122610: "Passerelle Jane Birkin",
    76910076: "Passerelle Jane Birkin",
    236740414: "Passerelle Maria Schneider",
    76910107: "Passerelle Maria Schneider",
    1015975090: "Passerelle Emmanuelle Riva",
    1011327443: "Passerelle Emmanuelle Riva",
    35548583: "Passerelle Arletty",
    929360774: "Passerelle Arletty",
}

# Resume the four northbound approaches at the Centre-Nord cuts. Cadet
# was already surveyed. Rue La Fayette starts here at its Cadet junction.
# Stop Martyrs at the southern carriageway of the boulevard, before the 18th.
_CLIPS = {
    name: box(3200, -3050, 6080, z)
    for name, z in PREVIOUS_NORTH.items()
    if name != "Boulevard de Strasbourg"
}
_CLIPS.update(
    {
        "Rue La Fayette": box(3963.02, -3050, 6080, -970),
        "Rue des Martyrs": box(3200, -2756.66, 6080, -970),
        "Rue de Maubeuge": box(3200, -3050, 4393.78, -970),
    }
)


class Roads(CentreRoads):
    """Same site interface as Centre-Nord, with surface water in map coordinates."""

    def __init__(self):
        super().__init__()
        self.lines = {name: [] for lot in LOTS for name in lot}
        self.water = []
        # Also keep elevated segments on mixed streets out of shop projections.
        self.elevated = set()

    def way(self, way):
        tags = way.tags
        kind = tags.get("highway")
        water = tags.get("water") == "canal" and tags.get("natural") == "water"
        name = tags.get("name") or STAIRS.get(way.id)
        if not (water or kind in ROADS or (kind == "service" and name in SWING)):
            return
        if len(way.nodes) < 2 or not way.nodes[0].location.valid():
            return
        p = way.nodes[0].location
        if not (2.31 < p.lon < 2.40 and 48.856 < p.lat < 48.901):
            return
        if (
            tags.get("layer", "").startswith("-")
            or tags.get("tunnel") == "yes"
            or tags.get("location") == "underground"
            or not all(n.location.valid() for n in way.nodes)
        ):
            return
        if water:
            if len(way.nodes) < 4 or way.nodes[0].ref != way.nodes[-1].ref:
                return
            basin = Polygon([self.xy(n.location) for n in way.nodes])
            for part in get_parts(basin.intersection(WINDOW)):
                if part.geom_type == "Polygon" and part.area > 1:
                    self.water.append([[round(x, 2), round(z, 2)] for x, z in part.exterior.coords])
            return
        chosen = name in self.lines
        if (
            tags.get("area") == "yes"
            or tags.get("indoor") == "yes"
            or tags.get("access") in ("private", "no", "customers", "delivery", "permit")
            or tags.get("footway") == "sidewalk"
            or (not chosen and kind in ("steps", "footway"))
        ):
            return
        line = LineString([self.xy(n.location) for n in way.nodes])
        if not WINDOW.intersects(line):
            return
        if chosen:
            for part in get_parts(line.intersection(_CLIPS.get(name, WINDOW))):
                if part.length > 0.01:
                    self.lines[name].append((way.id, part))
                    if tags.get("bridge", "no") != "no" or kind == "steps" or tags.get("layer", "0") != "0":
                        self.elevated.add(way.id)
        for part in get_parts(line.intersection(WINDOW)):
            if part.length > 1:
                self.backdrop.append(
                    [[round(x), round(z)] for x, z in part.simplify(0.8).coords]
                )
