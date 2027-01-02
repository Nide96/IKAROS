"""Rebuild the ODbL street furniture layer from local OSM extracts.

Offline only. No raw OSM metadata, Java code or third-party models in the game.
See docs/v66/mobilier.md for the two sources and coordinate systems.
"""

import argparse
import json
import math
import re
import subprocess
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CITIES = ("paris", "perth")
# Local x, z, half-width, half-depth. Keep connected streets around each stop.
AREAS = {
    "paris": {
        # Avenue frame, from Étoile to Concorde, rotated by zone().
        "champs": (1056, 0, 953, 39),
        "halles": (4105, -549, 315, 277),
        "haussmann": (3015, -1815, 544, 285),
        "est": (5070, -2150, 360, 321),
        "bastille": (5780, 455, 345, 360),
    },
    "perth": {
        "quay": (106, -200, 307, 222),
        "murray": (165, -809, 706, 419),
        "riverside": (980, -70, 574, 353),
    },
}
FEATURES = {
    ("shop", "kiosk"): "Kiosk",
    ("amenity", "shelter"): "Shelter",
    ("highway", "bus_stop"): "Shelter",
    ("public_transport", "platform"): "Shelter",
    ("amenity", "bicycle_parking"): "Rack",
    ("amenity", "bench"): "Bench",
    ("amenity", "waste_basket"): "Bin",
    ("barrier", "bollard"): "Bollard",
}
ROADS = {
    "primary",
    "secondary",
    "tertiary",
    "unclassified",
    "living_street",
    "residential",
    "busway",
    "service",
}
PATHS = {"pedestrian", "footway", "path", "cycleway"}
FIELDS = {
    "direction",
    "material",
    "height",
    "width",
    "length",
    "seats",
    "capacity",
    "backrest",
    "shelter_type",
    "shelter",
    "area",
    "bicycle_parking",
}


def project(city):
    if city == "paris":
        from pyproj import Transformer

        lambert = Transformer.from_crs(4326, 2154, always_xy=True)

        def coords(lon, lat):
            e, n = lambert.transform(lon, lat)
            return e - 647900, 6862100 - n

        return coords
    return lambda lon, lat: ((lon - 115.855) * 94500, (-31.96 - lat) * 110890)


def zone(city, x, z, pad=0):
    for label, (u, v, w, h) in AREAS[city].items():
        a, b = x, z
        if label == "champs":
            dx, dz = x - 392.22036, z + 1881.3108
            a = .89684878 * dx + .44233728 * dz
            b = .89684878 * dz - .44233728 * dx
        if abs(a - u) <= w + pad and abs(b - v) <= h + pad:
            return label
    return None


def classify(tags):
    if (
        tags.get("access") in {"no", "private", "customers"}
        or tags.get("indoor", "no") != "no"
        or tags.get("location") in {"indoor", "underground"}
        or tags.get("level", "0") != "0"
        or tags.get("layer", "0") != "0"
        or "tunnel" in tags
        or tags.get("bollard") == "removable"
    ):
        return
    for (field, value), kind in FEATURES.items():
        if tags.get(field) != value:
            continue
        if kind == "Shelter":
            if field == "amenity":
                if tags.get("shelter_type") != "public_transport":
                    continue
            elif tags.get("shelter") != "yes" or (
                field != "highway" and tags.get("bus") != "yes"
            ):
                continue
        if kind == "Rack" and tags.get("bicycle_parking") in {
            "lockers",
            "building",
            "shed",
        }:
            continue
        return kind


def sign(city, tags):
    """Keep only the short public stop name and the first listed lines or stand ID."""
    name = tags.get("name", "").upper()
    for old, new in [
        ("ADÉLAÏDE", "ADELAIDE"),
        ("ST GEORGES TERRACE", "ST GEORGES TCE"),
        ("ADELAIDE TERRACE", "ADELAIDE TCE"),
        ("GARE SAINT-LAZARE", "ST-LAZARE"),
        ("BOURSE DE COMMERCE", "BOURSE"),
        ("CHAMPS-ÉLYSÉES - CLEMENCEAU", "CLEMENCEAU"),
        ("ROND-POINT DES CHAMPS-ÉLYSÉES", "ROND-POINT"),
        ("BASTILLE - HENRI IV", "BASTILLE"),
    ]:
        name = name.replace(old, new)
    name = re.split(" BEFORE | AFTER | STAND | - ", name)[0]
    if not re.fullmatch(r"[A-ZÉ0-9' -]{1,18}", name):
        name = city.upper()
    ref = tags.get("ref" if city == "perth" else "route_ref", "")
    return name, " ".join(
        s for s in ref.split(";")[:3] if re.fullmatch("[N0-9]{1,5}", s)
    )


def extract(folder, city):
    """Reduce a city PBF to an anonymous local area XML and bearings of the public ways."""
    import osmium
    import shapely as sh

    forward = project(city)
    keys = list(FEATURES) + [("highway", t) for t in sorted(ROADS | PATHS)]
    source = folder / (city + ".osm.pbf")
    stream = (
        osmium.FileProcessor(str(source), osmium.osm.NODE | osmium.osm.WAY)
        .with_locations()
        .with_filter(osmium.filter.TagFilter(*keys))
    )
    nodes, ways, features = {}, {}, {}
    roads, paths = [], []
    avenue_roads, avenue_paths = [], []
    for obj in stream:
        group = obj.tags.get("highway")
        kind = classify(obj.tags)
        if not kind and group not in ROADS | PATHS:
            continue
        raw = [obj] if obj.is_node() else list(obj.nodes)
        if not raw or any(not p.location.valid() for p in raw):
            continue
        xy = [(p.lon, p.lat) for p in raw]
        vicinity = zone(city, *forward(*xy[0]), pad=170)
        if not vicinity:
            continue
        if not kind:
            if (
                len(raw) < 2
                or obj.tags.get("layer", "0") != "0"
                or "tunnel" in obj.tags
                or obj.tags.get("indoor", "no") != "no"
                or obj.tags.get("area") == "yes"
            ):
                continue
            # Keep the original spatial index and tie breaks outside the avenue.
            if vicinity == "champs":
                lines = avenue_roads if group in ROADS else avenue_paths
            else:
                lines = roads if group in ROADS else paths
            line = sh.LineString([forward(*q) for q in xy])
            if line.length > 0.1:
                lines.append(line)
            continue
        if obj.is_node():
            lon, lat = xy[0]
            nodes[obj.id] = xy[0]
        else:
            if len(xy) < 2:
                continue
            center = (
                sh.Polygon(xy).centroid
                if xy[0] == xy[-1] and len(xy) >= 4
                else sh.LineString(xy).centroid
            )
            lon, lat = center.x, center.y
            ways[obj.id] = [p.ref for p in raw]
            nodes.update(zip(ways[obj.id], xy))
        x, z = forward(lon, lat)
        area = zone(city, x, z)
        if not area:
            continue
        tags = {t.k: t.v for t in obj.tags if t.k in FIELDS or (t.k, t.v) in FEATURES}
        features[obj.type_str() + str(obj.id)] = {
            "area": area,
            "kind": kind,
            "lon": lon,
            "lat": lat,
            "x": x,
            "z": z,
            "tags": tags,
            "sign": sign(city, obj.tags) if kind == "Shelter" else None,
        }
    xml = ET.Element("osm", version="0.6", generator="IKAROS")
    refs = {p for key in features if key[0] == "w" for p in ways[int(key[1:])]}
    for label, data in [("node", nodes), ("way", ways)]:
        for i, body in sorted(data.items()):
            key = label[0] + str(i)
            if key not in features and not (label == "node" and i in refs):
                continue
            elem = ET.SubElement(xml, label, id=str(i), version="1")
            if label == "node":
                elem.set("lon", str(body[0]))
                elem.set("lat", str(body[1]))
            else:
                for p in body:
                    ET.SubElement(elem, "nd", ref=str(p))
            for k, v in features.get(key, {}).get("tags", {}).items():
                ET.SubElement(elem, "tag", k=k, v=v)
    ET.ElementTree(xml).write(
        folder / (city + ".osm"), encoding="UTF-8", xml_declaration=True
    )
    # A shelter outline rarely has its own public name. Pair it only
    # with a nearby, unambiguous platform on the same pavement.
    platforms = [row for key, row in features.items() if key.startswith("n")
                 and row["area"] == "champs" and row["sign"] and row["sign"][0] != "PARIS"]
    for row in features.values():
        if row["area"] == "champs" and row["sign"] == ("PARIS", ""):
            matches = {p["sign"] for p in platforms
                       if math.hypot(p["x"] - row["x"], p["z"] - row["z"]) < 17}
            if len(matches) == 1:
                row["sign"] = matches.pop()
    for field, geom, avenue in [("road", roads, False), ("path", paths, False),
                                ("road", avenue_roads, True), ("path", avenue_paths, True)]:
        tree = sh.STRtree(geom)
        for row in features.values():
            if (row["area"] == "champs") != avenue or not geom:
                continue
            point = sh.Point(row["x"], row["z"])
            way = geom[tree.nearest(point)]
            a = way.project(point)
            u = way.interpolate(max(0, a - 1))
            v = way.interpolate(a + 1)
            if u.distance(v) < 0.01:
                continue
            ax, az = (u.y - v.y) / u.distance(v), (v.x - u.x) / u.distance(v)
            if (point.x - u.x) * ax + (point.y - u.y) * az > 0:
                ax, az = -ax, -az
            row[field] = [way.distance(point), ax, az]
    (folder / (city + ".json")).write_text(json.dumps(features, indent=1) + "\n")
    print(city, len(features), "repères et", len(roads) + len(paths), "chemins")


def convert(folder, city, jar):
    # Disable generic terrain and style. Never generate an image or use an OpenGL context.
    config = folder / "furniture.properties"
    config.write_text("createTerrain = false\n")
    subprocess.run(
        [
            "java",
            "-Djava.awt.headless=true",
            "-Xmx1G",
            "-jar",
            str(jar),
            "--config",
            str(config),
            "--input",
            str(folder / (city + ".osm")),
            "--output",
            str(folder / (city + ".obj")),
            "--lod",
            "4",
        ],
        check=True,
    )


def o2w_shapes(path):
    """Read only the bounds of OBJ objects, including references to earlier vertices."""
    origin, points, models = None, [None], []
    with path.open() as file:
        for line in file:
            if line.startswith("# Coordinate origin "):
                m = re.search(r"lat ([-.0-9]+), lon ([-.0-9]+)", line)
                origin = tuple(map(math.radians, map(float, m.groups())))
            elif line.startswith("o "):
                models.append((re.sub(r"\d+$", "", line.split()[1]), set()))
            elif line.startswith("v "):
                points.append(tuple(map(float, line.split()[1:4])))
            elif line.startswith("f ") and models:
                models[-1][1].update(int(v.split("/")[0]) for v in line.split()[1:])
    if not origin:
        raise ValueError(f"Missing OSM2World coordinate origin in {path}")
    for kind, indices in models:
        if not indices:
            continue
        x, y, z = zip(*(points[i] for i in indices))
        mid_x = (max(x) + min(x)) * 0.5
        mid_z = (max(z) + min(z)) * 0.5
        yield (
            origin,
            kind,
            mid_x,
            mid_z,
            max(x) - min(x),
            max(y) - min(y),
            max(z) - min(z),
        )


def join_shapes(folder, city):
    # The OBJ exporter in 0.4.0 does not preserve OSM IDs. Match by *both*
    # semantic class and centre in its local metric Mercator projection.
    features = json.loads((folder / (city + ".json")).read_text())
    classes = {
        "Bench": "Bench",
        "BusStop": "Shelter",
        "WasteBasket": "Bin",
        "NodeModelInstance": "Bollard",
        "BicycleStandsArea": "Rack",
    }
    positions = {}
    for origin, obj, x, z, width, height, length in o2w_shapes(
        folder / (city + ".obj")
    ):
        kind = classes.get(obj)
        if not kind:
            continue
        if not positions:
            lat, lon = origin
            scale = 6378137 * math.cos(lat)
            for key, row in features.items():
                u, v = map(math.radians, (row["lon"], row["lat"]))
                a = scale * (u - lon)
                b = scale * (math.asinh(math.tan(lat)) - math.asinh(math.tan(v)))
                positions.setdefault(row["kind"], []).append((key, a, b))
        candidates = [
            key
            for key, a, b in positions.get(kind, [])
            if math.hypot(x - a, z - b) <= {"Rack": 0.45, "Bin": 0.22}.get(kind, 0.18)
        ]
        if len(candidates) == 1:
            item = features[candidates[0]]
            item["o2w"] = tuple(round(n, 3) for n in (width, height, length))
    return features


MODELS = [
    "Bench",
    "QuayBench",
    "Short",
    "Seat",
    "Shelter",
    "Stop",
    "Kiosk",
    "Bin",
    "Recycle",
    "Bollard",
    "Steel",
    "Rack",
    "Cycle",
]
CEILING = {
    "champs": 33,
    "halles": 17,
    "haussmann": 27,
    "est": 33,
    "bastille": 16,
    "quay": 6,
    "murray": 43,
    "riverside": 16,
}


RAMBUTEAU_BIKES = {"n6886286574", "n6886286578"}


def models(city, key, row):
    """Derive the prop variant and physical clearance from the measured O2W object."""
    kind, tags = row["kind"], row["tags"]
    paris = city == "paris"
    shape = row.get("o2w")
    if kind == "Bench":
        if (shape and shape[1] < 0.73) or tags.get("backrest") == "no":
            return ["Seat"]
        if shape and max(shape[0], shape[2]) < 1.65:
            return ["Short"]
        return ["Bench" if paris else "QuayBench"]
    if kind == "Rack":
        # A parked bicycle is scenery, not part of the OpenStreetMap survey.
        if paris and key in RAMBUTEAU_BIKES:
            return ["Cycle", "Rack"]
        return ["Cycle", "Rack"] if int(key[1:]) % 5 < 3 else ["Rack"]
    if paris:
        return [kind]
    return [{"Bin": "Recycle", "Bollard": "Steel", "Shelter": "Stop"}.get(kind, kind)]


def direction(row):
    """OSM direction clockwise from north, else the nearest road or path normal."""
    tagged = row["tags"].get("direction", "")
    if re.fullmatch(r"[0-9]+(?:\.[0-9]+)?", tagged):
        a = math.radians(float(tagged))
        return math.sin(a), -math.cos(a)
    if row["kind"] == "Shelter":
        return tuple(row["road"][1:])
    route = min(row["path"], row["road"])
    return tuple(route[1:])


def candidates(path, city, rows):
    # Prefer the surveyed centre. Only if the IKAROS kerb, tree or walker
    # would overlap, try a tightly bounded offset on that same footway.
    priority = ["Kiosk", "Shelter", "Bench", "Rack", "Bin", "Bollard"]
    with path.open("w") as out:
        for key in sorted(rows, key=lambda k: (priority.index(rows[k]["kind"]), k)):
            row = rows[key]
            if row["kind"] == "Bollard" and key.startswith("w"):
                continue  # never collapse an entire row of posts to one object
            ax, az = direction(row)
            offsets = [(0.0, 0.0)]
            if row["kind"] == "Shelter":
                offsets += [
                    (0.0, -0.6),
                    (0.0, -1.2),
                    (0.0, -1.8),
                    (0.62, -0.8),
                    (-0.62, -0.8),
                ]
            elif row["kind"] != "Bollard":
                offsets += [(0.0, -0.45), (0.0, 0.45), (-0.45, 0.0), (0.45, 0.0)]
                if row["kind"] == "Kiosk":
                    offsets += [(0.0, -1.2), (-0.55, -1.2), (0.55, -1.2)]
            for dx, dz in offsets:
                x = row["x"] + az * dx + ax * dz
                z = row["z"] - ax * dx + az * dz
                for model in models(city, key, row):
                    print(
                        key,
                        MODELS.index(model),
                        x,
                        z,
                        ax,
                        az,
                        CEILING[row["area"]],
                        file=out,
                    )


def sites(folder, city, probe):
    rows = join_shapes(folder, city)
    trial = folder / (city + "-candidates.txt")
    passed = folder / (city + "-accepted.txt")
    candidates(trial, city, rows)
    subprocess.run([probe, city, trial, passed], check=True)
    return rows


# Four former platform bins fall inside the new train clearance at Gare de l'Est.
EST_TRACKS = {"n3132034720", "n3132034725", "n3132034710", "n3132034715"}
# Pierre-Lescot has two surveyed rows of stone stops in parvis.ikh.
# The older generic posts would overlap or fill the gaps in the first row.
LESCOT_STOPS = {f"n{i}" for i in range(5951333731, 5951333746)}


def emit_city(out, folder, city, rows):
    groups = {}
    labels = []
    source = folder / (city + "-accepted.txt")
    for line in source.read_text().splitlines():
        key, model, x, y, z, ax, az = line.split()
        if city == "paris" and key in LESCOT_STOPS | EST_TRACKS:
            continue
        cell = (math.floor(float(x) / 96), math.floor(float(z) / 96))
        groups.setdefault(cell, []).append(
            (key, int(model), *map(float, [x, y, z, ax, az]))
        )
    print(f"inline constexpr Item {city}Items[]{{", file=out)
    cells, start = [], 0
    for (col, row), items in sorted(groups.items()):
        cells.append((start, len(items), 96 * col + 48, 96 * row + 48))
        for key, model, x, y, z, ax, az in sorted(items):
            item = rows[key]
            stamp = "O2W" if "o2w" in item else "OSM"
            index = ""
            if item.get("sign"):
                labels.append(item["sign"])
                index = f",{len(labels)}"
            elif city == "paris" and key in RAMBUTEAU_BIKES and MODELS[model] == "Cycle":
                index = ",0,Finish::Courier"
            elif city == "paris" and key == "n9664315449" and MODELS[model] == "Bin":
                index = ",0,Finish::Tulipe"
            print(
                f"    {{{{{x:.5f}f,{y:.5f}f,{z:.5f}f}},{{{ax:.8f}f,0,{az:.8f}f}},Kind::{MODELS[model]}{index}}},"
                f" // {key} {item['area']} {stamp} {item['lon']:.7f} {item['lat']:.7f}",
                file=out,
            )
        start += len(items)
    print("};", file=out)
    print(f"inline constexpr Cell {city}Cells[]{{", file=out)
    for cell in cells:
        print("    {" + ",".join(map(str, cell)) + "},", file=out)
    print("};", file=out)
    print(f"inline constexpr Destination {city}Stops[]{{", file=out)
    for name, ref in labels:
        print(f'    {{U"{name}",U"{ref}"}},', file=out)
    print("};", file=out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "folder",
        type=Path,
        help="Local scratch folder containing {paris,perth}.osm.pbf",
    )
    parser.add_argument("--jar", type=Path, help="OSM2World 0.4.0 jar with lib/")
    parser.add_argument(
        "--probe", type=Path, required=True, help="Compiled tools/furniture_probe.cpp"
    )
    parser.add_argument(
        "--out", type=Path, required=True, help="Output furniture_data.inc"
    )
    parser.add_argument(
        "--reuse-obj",
        action="store_true",
        help="Reuse local JSON and OBJ for map checks",
    )
    args = parser.parse_args()
    if not args.reuse_obj and not args.jar:
        parser.error("--jar is required unless using --reuse-obj")
    import io

    file = io.StringIO()
    print(
        "// Derived database © OpenStreetMap contributors, ODbL 1.0. See docs/v66/mobilier.md.",
        file=file,
    )
    print(
        "// Generated by tools/furniture.py. Source ID, area, shape reference, longitude, latitude.",
        file=file,
    )
    print("// clang-format off", file=file)
    for city in CITIES:
        if not args.reuse_obj:
            extract(args.folder, city)
            convert(args.folder, city, args.jar)
        rows = sites(args.folder, city, args.probe)
        emit_city(file, args.folder, city, rows)
    print("// clang-format on", file=file)
    args.out.write_text(file.getvalue())


if __name__ == "__main__":
    main()
