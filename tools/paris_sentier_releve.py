"""Public street segments and shops between Les Halles and the Grands Boulevards.

© OpenStreetMap contributors, ODbL 1.0. Layer, access and level are important
here: the area's many private courts and covered passages are not market sites.
"""

import argparse
import hashlib
import json
from pathlib import Path

import osmium
import pyproj
import shapely as sh
from paris_nord import PBF

# One block beyond either spine. Follow the two boulevards on the north.
AREA = sh.Polygon(
    [
        (4060, -667),
        (4236, -667),
        (4342, -916),
        (4372, -1190),
        (4410, -1467),
        (4267, -1519),
        (3912, -1596),
        (3785, -1619),
        (3788, -1320),
        (3894, -1068),
        (3997, -833),
    ]
)
MAIN = (
    "Rue Montorgueil",
    "Rue des Petits Carreaux",
    "Rue Poissonnière",
    "Rue Montmartre",
    "Rue Bachaumont",
)
PATH = Path(__file__).with_name("paris_sentier.json")
OPEN = (
    "pedestrian",
    "living_street",
    "residential",
    "unclassified",
    "tertiary",
    "secondary",
    "primary",
    "service",
)
CATEGORIES = {
    "greengrocer": "primeur",
    "fruit": "primeur",
    "florist": "fleurs",
    "seafood": "poisson",
    "cheese": "fromage",
    "deli": "fromage",
    "bakery": "boulangerie",
    "pastry": "patisserie",
    "confectionery": "patisserie",
    "chocolate": "patisserie",
    "cafe": "bistrot",
    "restaurant": "bistrot",
    "bar": "bistrot",
    "pub": "bistrot",
    "fast_food": "bistrot",
}


class Extract(osmium.SimpleHandler):
    def __init__(self):
        super().__init__()
        self.proj = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)
        self.ways = []
        self.pois = []

    def xy(self, p):
        x, y = self.proj.transform(p.lon, p.lat)
        return [round(x - 647900, 2), round(6862100 - y, 2)]

    def node(self, n):
        if not (2.332 < n.location.lon < 2.355 and 48.861 < n.location.lat < 48.875):
            return
        t = n.tags
        kind = CATEGORIES.get(t.get("shop") or t.get("amenity"))
        if (
            not kind
            or t.get("access") == "private"
            or t.get("level", "0") not in ("0", "0;1")
        ):
            return
        x, z = self.xy(n.location)
        if AREA.buffer(14).contains(sh.Point(x, z)):
            self.pois.append([n.id, x, z, kind])

    def way(self, n):
        t = n.tags
        kind = t.get("highway")
        name = t.get("name")
        if (
            not name
            or kind not in OPEN
            or t.get("area") == "yes"
            or t.get("tunnel") == "yes"
            or t.get("indoor") == "yes"
        ):
            return
        if (
            t.get("access") in ("private", "customers", "no", "permit", "delivery")
            or t.get("covered") == "yes"
            or t.get("layer", "0") != "0"
        ):
            return
        if len(n.nodes) < 2 or not all(p.location.valid() for p in n.nodes):
            return
        if not (2.30 < n.nodes[0].lon < 2.38 and 48.85 < n.nodes[0].lat < 48.89):
            return
        line = sh.LineString([self.xy(p.location) for p in n.nodes])
        if name in MAIN:
            parts = [line] if line.intersects(AREA.buffer(70)) else []
        else:
            parts = sh.get_parts(line.intersection(AREA))
        for part in parts:
            if part.length < 1:
                continue
            self.ways.append(
                [n.id, name, kind, [[round(x, 2), round(z, 2)] for x, z in part.coords]]
            )


def lanes(records):
    # Cut the new pedestrian finish back from the kerb of through streets.
    crossing = sh.union_all(
        [
            sh.LineString(points).buffer(
                4.0 if kind in ("secondary", "primary") else 2.45
            )
            for _, _, kind, points in records
            if kind not in ("pedestrian", "service")
        ]
    )
    for _, name, kind, points in records:
        if (
            kind != "pedestrian"
            or name in MAIN
            or not name.startswith(("Rue ", "Rue d", "Cour ", "Place ", "Allée "))
        ):
            continue
        for line in sh.get_parts(sh.LineString(points) - crossing):
            if line.length >= 5:
                yield line


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("pbf", type=Path)
    cli.add_argument("--out", type=Path, default=PATH)
    args = cli.parse_args()
    if hashlib.sha256(args.pbf.read_bytes()).hexdigest() != PBF:
        raise ValueError("Check the Paris OSM snapshot")
    dataset = Extract()
    dataset.apply_file(str(args.pbf), locations=True)
    data = {"roads": sorted(dataset.ways), "shops": sorted(dataset.pois)}
    args.out.write_text(
        json.dumps(data, ensure_ascii=False, separators=(",", ":")) + "\n"
    )
    print(len(dataset.ways), len(dataset.pois), len(list(lanes(dataset.ways))))
