"""Reduce the municipal street plan and OSM fixtures to a local, offline survey.

Only the source refresh needs a PBF, the two GeoJSON extracts and the Paris
inventory. Rebuilding the district uses the small metric plan beside this file.
See docs/v77 for provenance. No photographs are packed into the game.
"""
import argparse
import json
from pathlib import Path

import numpy as np
import shapely as sh

ARC = np.array([392.22036, -1881.3108])
OBELISK = np.array([2297.910729, -941.399944])
AXIS = (OBELISK - ARC) / np.linalg.norm(OBELISK - ARC)
FRAME = np.array([AXIS, AXIS[::-1] * [-1, 1]])
PLAN = Path(__file__).with_name("paris_champs.json")
ROUND = (1228.35, -0.07)


def local(xz):
    """Metres from the Arc towards Concorde, then to the right (river side)."""
    return (np.asarray(xz) - ARC) @ FRAME.T


def world(st):
    return ARC + np.asarray(st) @ FRAME


def from_geo(p):
    from paris_pack import projection
    coords = np.array(projection.transform(*p.T)).T
    return local((coords - [647900, 6862100]) * [1, -1])


def shapes(path):
    for row in json.loads(path.read_bytes())["features"]:
        geometry = sh.transform(sh.force_2d(sh.geometry.shape(row["geometry"])), from_geo)
        if not geometry.is_valid:
            geometry = sh.make_valid(geometry)
        yield geometry


def extent():
    return sh.union_all([
        sh.box(94, -35, 1229, 35), sh.box(1229, -29, 2017, 29),
        sh.Point(ROUND).buffer(68), sh.box(1500, -36, 1622, 56),
    ])


def carriageway(lines):
    # The survey contains kerbs, grates, both lips of some gutters and
    # discontinuous markings. Close only three open chains, at the cycle
    # underpass and on the two south corners of place Clemenceau.
    closures = [
        [(178, -13.57), (269, -13.57), (324, -13.62), (354, -13.62), (363, -13.9)],
        [(1582.662, 30.735), (1582.800, 30.753)],
        [(1594.707, 30.408), (1594.735, 57)],
    ]
    edges = sh.union_all([extent().boundary, *lines, *map(sh.LineString, closures)], grid_size=.003)
    faces = sh.get_parts(sh.polygonize(sh.get_parts(edges)))
    street, = faces[sh.contains_xy(faces, 1800., 3.)]
    islands = [ring for ring in street.interiors if sh.Polygon(ring).area > 2.5
               and not (10 < ring.centroid.y < 12 and ring.centroid.x > 1240)]
    street = sh.Polygon(street.exterior, islands).simplify(.055)
    if not (53500 < street.area < 63000 and street.is_valid):
        raise ValueError(f"Check broken or adjoining municipal contours: {street.area}")
    for s, t in [(226, -21), (1580, 20), (1620, 18), (1010, 20), (1397, 0), (2010, 0)]:
        if street.contains(sh.Point(s, t)):
            raise ValueError(f"Lost a refuge at {s}, {t}")
    return street


def osm(path):
    import osmium

    class Fixtures(osmium.SimpleHandler):
        def __init__(self):
            super().__init__()
            self.features = {"basins": [], "stairs": []}

        def way(self, w):
            if w.tags.get("amenity") != "fountain" and w.tags.get("highway") != "steps":
                return
            p = np.array([(n.lon, n.lat) for n in w.nodes if n.location.valid()])
            if len(p) < 2:
                return
            p = from_geo(p)
            s, t = p.mean(0)
            if w.tags.get("amenity") == "fountain" and abs(s - ROUND[0]) < 40 and abs(t) < 44:
                x, z = (p.max(0) + p.min(0)) * .5
                self.features["basins"].append([x, z, np.ptp(p, axis=0).mean() * .5])
            # Pairs of adjacent stairs / escalators share one opening.
            if w.id in {69067506, 69067507, 69067511, 69067513, 69114044,
                        69119839, 69119881, 77441397}:
                self.features["stairs"].append([*p[0], *p[-1]])

    fixtures = Fixtures()
    fixtures.apply_file(str(path), locations=True)
    return {k: np.round(sorted(v), 3).tolist() for k, v in fixtures.features.items()}


def terraces():
    from paris_pack import inventory

    result = []
    for p, fields in inventory("terrasses-autorisations"):
        s, t = local(p)
        if 110 < s < 1150 and abs(t) < 23 and "CONTRE" in fields["typologie"]:
            result.append([s, t, float(fields["longueur"]), float(fields["largeur"])])
    return np.round(sorted(result), 3).tolist()


def extract(kerbs, crossings, pbf, output):
    street = carriageway(list(shapes(kerbs)))
    area = extent()
    paths = sorted([p.simplify(.04) for p in shapes(crossings)
                    if area.contains(p.centroid) and p.intersection(street).area > p.area * .68],
                   key=lambda p: (p.centroid.x, p.centroid.y))
    rows = {
        "credits": "Ville de Paris / Open Data Paris, OpenStreetMap contributors (ODbL), IGN",
        "road": [np.round(r.coords, 3).tolist() for r in [street.exterior, *street.interiors]],
        "crossings": [np.round(p.exterior.coords, 3).tolist() for p in paths],
        "terraces": terraces(), **osm(pbf),
    }
    if len(rows["basins"]) != 6 or len(rows["stairs"]) != 8:
        raise ValueError("Check OSM changes to the basins or métro accesses")
    print({k: len(v) for k, v in rows.items() if isinstance(v, list)})
    with output.open("w") as f:
        json.dump(rows, f, separators=(",", ":"), allow_nan=False)
        f.write("\n")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for entry in ("kerbs", "crossings", "pbf"):
        cli.add_argument(entry, type=Path)
    cli.add_argument("--out", type=Path, default=PLAN)
    cfg = cli.parse_args()
    extract(cfg.kerbs, cfg.crossings, cfg.pbf, cfg.out)
