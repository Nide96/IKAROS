import gzip
import json
import math
from collections import Counter, defaultdict

import numpy as np
import paris_faubourg as fg
import paris_fronts as facade
import paris_grenelle as grenelle
import shapely as sh
from paris_fetch import E, N
from paris_pack import vec
from shapely.geometry import mapping

from .settings import EAST_DATA, base, original


def central():
    for geom, props in vec("batiment"):
        if props["etat_de_l_objet"] != "En service":
            continue
        for part, g in enumerate(sh.get_parts(geom)):
            if g.geom_type != "Polygon" or g.area < 14 or not g.is_valid:
                continue
            x, z = g.centroid.coords[0]
            if max(abs(x - 2048), abs(z)) > 4108:
                continue
            if props["cleabs"] in grenelle.FRONTS:
                continue
            yield props["cleabs"] + "_" + str(part), g.simplify(0.33), props, 0


def eastern():
    for skyline in (False, True):
        west = fg.EAST if skyline else fg.WEST
        ext = sh.box(
            west if skyline else fg.WEST - 60, fg.NORTH, west + fg.W, fg.LAND_END
        )
        for outline, props in fg.sections(
            EAST_DATA, "batiment", "vincennes" if skyline else "nation"
        ):
            if (
                outline.geom_type != "Polygon"
                or not outline.is_valid
                or outline.area < 12
                or props["etat_de_l_objet"] != "En service"
                or props["cleabs"].endswith(fg.CUSTOM)
            ):
                continue
            x, z = outline.centroid.coords[0]
            if skyline:
                if outline.bounds[2] <= west:
                    continue
            elif x <= fg.WEST + 12:
                continue
            for part, g in enumerate(sh.get_parts(outline.intersection(ext))):
                if g.geom_type != "Polygon" or g.area < 14:
                    continue
                precise = (
                    not skyline and math.hypot(x - fg.NATION[0], z - fg.NATION[1]) < 305
                )
                g = sh.orient_polygons(
                    g.simplify(0.18 if precise else 0.36), exterior_cw=True
                )
                if g.is_empty or not g.is_valid:
                    continue
                yield props["cleabs"] + "_" + str(part), g, props, 2 if skyline else 1


def togeo(g):
    return sh.transform(g, lambda p: np.round(p * [1, -1] + [E, N], 3))


def tolocal(g):
    return sh.transform(g, lambda p: (p - [E, N]) * [1, -1])


def group(x, z):
    # 2 km x 2 km. Do not lose the smaller fringe plots.
    return f"{(x // 2000) * 2:03.0f}_{(z // 2000) * 2:04.0f}"


def run():
    old = json.loads(gzip.decompress((original / "roofs.json.gz").read_bytes()))
    surveys = defaultdict(list)
    totals = Counter()
    stats = Counter()
    taken = set()
    for source in (central, eastern):
        for name, g, props, band in source():
            if name in old and band == 0:
                totals["historical"] += 1
                continue
            if not (14 <= g.area < 90000) or g.is_empty or not g.is_valid:
                continue
            if props.get("construction_legere") and g.area < 34:
                continue
            id_ = f"{band}_{name[8:].lstrip('0')}"
            if id_ in taken:
                i = 1
                while f"{id_}_{i}" in taken:
                    i += 1
                id_ = f"{id_}_{i}"
            taken.add(id_)
            poly = togeo(g)
            if poly.is_empty or not poly.is_valid or poly.area < 13.9:
                continue
            x, z = poly.centroid.coords[0]
            code = group(x, z)
            style, finish = facade.profile(props, stats)
            props2 = {
                "key": id_,
                "band": band,
                "ref": name,
                "style": style,
                "finish": ",".join(sorted(finish)),
                "height": round(props.get("hauteur") or 0, 3),
                "floors": props.get("nombre_d_etages") or 0,
                "light": int(bool(props.get("construction_legere"))),
            }
            surveys[code].append((props2, g.wkb_hex, mapping(poly)))
            totals[str(band)] += 1
    print("Totals", totals, flush=True)
    for code, rows in sorted(surveys.items(), key=lambda i: -len(i[1])):
        out = base / "source/footprints" / code
        data = [
            {"type": "Feature", "properties": props, "geometry": shape}
            for props, wkb, shape in rows
        ]
        (out.with_suffix(".geojson")).write_text(
            json.dumps(
                {
                    "type": "FeatureCollection",
                    "crs": {"type": "name", "properties": {"name": "EPSG:2154"}},
                    "features": data,
                },
                separators=(",", ":"),
            )
        )
        (out.with_suffix(".json.gz")).write_bytes(
            gzip.compress(
                json.dumps({row[0]["key"]: row[1] for row in rows}).encode(),
                compresslevel=2,
                mtime=0,
            )
        )
        print(code, len(rows), flush=True)
