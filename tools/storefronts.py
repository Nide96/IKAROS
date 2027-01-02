"""Locate public shop entrances along existing walls in IKAROS.

The OSM category and original node coordinates are retained. The nearest public
ways only supply camera-side probes for the CPU survey, never new traffic lanes.
"""

import argparse
import subprocess
from pathlib import Path

from furniture import PATHS, ROADS, project, zone

KINDS = {
    ("amenity", "cafe"): "Cafe",
    ("amenity", "restaurant"): "Kitchen",
    ("shop", "bakery"): "Bakery",
    ("shop", "florist"): "Flowers",
    ("shop", "books"): "Books",
}


def extract(folder, work, city):
    import osmium
    import shapely as sh

    project_point = project(city)
    ways, stores = [], []
    tags = list(KINDS) + [("highway", name) for name in sorted(ROADS | PATHS)]
    for obj in (
        osmium.FileProcessor(
            str(folder / (city + ".osm.pbf")), osmium.osm.NODE | osmium.osm.WAY
        )
        .with_locations()
        .with_filter(osmium.filter.TagFilter(*tags))
    ):
        if (
            obj.tags.get("level", "0") != "0"
            or obj.tags.get("layer", "0") != "0"
            or obj.tags.get("indoor", "no") != "no"
            or obj.tags.get("access") in {"no", "private"}
            or "tunnel" in obj.tags
            or obj.tags.get("location") in {"underground", "indoor"}
        ):
            continue
        if obj.is_node():
            x, z = project_point(obj.lon, obj.lat)
            area = zone(city, x, z)
            # The Champs-Élysées have a separate, authored ground floor.
            if area and area != "champs":
                kind = next(
                    (
                        name
                        for (tag, val), name in KINDS.items()
                        if obj.tags.get(tag) == val
                    ),
                    None,
                )
                if kind:
                    stores.append((obj.id, kind, area, obj.lon, obj.lat, x, z))
        elif obj.tags.get("highway") in ROADS | PATHS:
            if len(obj.nodes) < 2 or not all(n.location.valid() for n in obj.nodes):
                continue
            if zone(city, *project_point(obj.nodes[0].lon, obj.nodes[0].lat), 350):
                ways.append(
                    sh.LineString([project_point(n.lon, n.lat) for n in obj.nodes])
                )
    tree = sh.STRtree(ways)
    with (work / (city + "-fronts.txt")).open("w") as out:
        for record in sorted(stores):
            p = sh.Point(record[-2:])
            probes = []
            for index in sorted(tree.query(p, "dwithin", distance=24.0)):
                line = ways[index]
                q = line.interpolate(line.project(p))
                if p.distance(q) > 2.0:
                    probes.append((p.distance(q), q.x, q.y))
            for _, x, z in sorted(probes)[:8]:
                print(*record, x, z, file=out)
    print(city, len(stores), "retail locations,", len(ways), "public paths")


def centre_nord(folder, work, canal=False):
    """Probe only the selected public street fronts, after all existing locations.

    Do not cast through covered passages or use their current blocking walls
    as shop facades. Projections are onto the selected road, never a back lane
    nearer to the shop node. Keep the original districts first for spacing.
    """
    import osmium
    import shapely as sh
    if canal:
        from paris_canal_axes import EXCLUDE_SHOPS, LOTS, Roads
        names = ("cadet", "magenta", "temple", "canal", "stalingrad")
    else:
        from paris_nord import LOTS, Roads
        names = ("montmartre", "montorgueil", "republique", "boulevards", "portes")
        EXCLUDE_SHOPS = {
            s for lot in LOTS for s in lot if s.startswith(("Passage ", "Galerie "))
        }

    pbf = folder / "paris.osm.pbf"
    roads = Roads()
    roads.apply_file(str(pbf), locations=True)
    elevated = getattr(roads, "elevated", set())
    sites = [
        (names[k], line)
        for k, lot in enumerate(LOTS)
        for name in lot
        if name not in EXCLUDE_SHOPS
        for way_id, line in roads.lines[name]
        if way_id not in elevated
    ]
    tree = sh.STRtree([line for _, line in sites])
    # Reserve both ends of each gallery for structural work. The probe may
    # move a point by 8.5 m and each sign projects 2.28 m on either side.
    portals = sh.STRtree(
        [
            line
            for name, rows in roads.lines.items()
            for way_id, line in rows
            if name in EXCLUDE_SHOPS or way_id in elevated
        ]
    )
    filename = work / "paris-fronts.txt"
    original = {int(row.split()[0]) for row in filename.read_text().splitlines()}
    candidates = []
    project_point = project("paris")
    for node in osmium.FileProcessor(str(pbf), osmium.osm.NODE).with_filter(
        osmium.filter.TagFilter(*KINDS)
    ):
        tags = node.tags
        if (
            node.id in original
            or tags.get("level", "0") != "0"
            or tags.get("layer", "0") != "0"
            or tags.get("indoor", "no") != "no"
            or tags.get("access") in {"no", "private"}
            or "tunnel" in tags
            or tags.get("location") in {"underground", "indoor"}
        ):
            continue
        x, z = project_point(node.lon, node.lat)
        point = sh.Point(x, z)
        if len(portals.query(point, "dwithin", distance=15)):
            continue
        kind = next(name for (tag, val), name in KINDS.items() if tags.get(tag) == val)
        for index in tree.query(point, "dwithin", distance=17):
            area, line = sites[index]
            d = line.project(point)
            if not 0.01 < d < line.length - 0.01:
                continue
            q = line.interpolate(d)
            if point.distance(q) > 2.0:
                candidates.append(
                    (
                        node.id,
                        point.distance(q),
                        kind,
                        area,
                        node.lon,
                        node.lat,
                        x,
                        z,
                        q.x,
                        q.y,
                    )
                )
    with filename.open("a") as out:
        for ident, _, *row in sorted(candidates):
            print(ident, *row, file=out)
    print("Canal" if canal else "Centre-Nord", len({c[0] for c in candidates}), "OSM points")


def resolve_front(city, row):
    # The Panoramas, Ancre and Caire openings shorten three previously continuous
    # walls. Keep the OSM nodes on their original facade planes, and sort
    # on the shifted coordinates before choosing the local sign variants.
    fields = row.split()
    if city == "paris":
        placements = {
            "12816253712": (4349.988799, 11.193755, -1203.733099),
            "8983913417": (3817.416353, 9.546, -1469.211118),
            "6959636228": (4634.394633, 7.060, -793.452390),
        }
        if fields[0] in placements:
            fields[5:8] = map(str, placements[fields[0]])
    return fields


# The rue de Lappe archive already includes the joinery at these four
# addresses. Do not layer old generic signs and colliders over it.
LAPPE_FRONTS = {"3058148645", "3058148644", "4581757989", "6219386239"}


def write_positions(work, north=False):
    with (work / "storefront_data.inc").open("w") as out:
        print(
            "// Adapted database © OpenStreetMap contributors, ODbL 1.0, see docs/v66/vitrines.md.",
            file=out,
        )
        print(
            "// Generated by tools/storefronts.py from shops with a continuous exterior wall.",
            file=out,
        )
        print("// clang-format off", file=out)
        for city in ("paris", "perth"):
            if north and city == "perth":
                # Keep the independent Australian inventory byte-for-byte.
                source = Path(__file__).resolve().parents[1] / "src/storefront_data.inc"
                marker = "inline constexpr Front perth[]{"
                out.write(marker + source.read_text().split(marker, 1)[1])
                return
            lines = (work / (city + "-placed.txt")).read_text().splitlines()
            print("inline constexpr Front " + city + "[]{", file=out)
            signs = []
            rows = (resolve_front(city, row) for row in lines)
            for row in sorted(rows, key=lambda x: float(x[5])):
                ident, kind, area, lon, lat, x, y, z, nx, nz, terrace = row
                if city == "paris" and ident in LAPPE_FRONTS:
                    continue
                p = ",".join(f"{float(a):.6f}f" for a in (x, y, z))
                n = ",".join(f"{float(a):.8f}f" for a in (nx, "0", nz))
                layout = int(ident) % 12
                # Prefer a name that cannot already be read from this stretch of street.
                # At equal distance rotate by node id, independently of paint colour.
                distance = [160.0**2] * 8
                for category, px, pz, previous in reversed(signs):
                    if float(x) - px > 160.0:
                        break
                    if category == kind:
                        d = (float(x) - px) ** 2 + (float(z) - pz) ** 2
                        distance[previous] = min(distance[previous], d)
                sign = max(
                    range(8), key=lambda k: (distance[k], (k + int(ident) // 12) % 8)
                )
                signs.append((kind, float(x), float(z), sign))
                print(
                    f"    {{{{{p}}},{{{n}}},Type::{kind},{layout},{sign},{'true' if terrace == '1' else 'false'}}},"
                    f" // n{ident} {area} {lon} {lat}",
                    file=out,
                )
            print("};", file=out)
        print("// clang-format on", file=out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--work", type=Path, required=True)
    parser.add_argument("--probe", type=Path)
    parser.add_argument(
        "--centre-nord",
        action="store_true",
        help="Extend Paris to the five Centre-Nord sectors",
    )
    parser.add_argument("--canal", action="store_true",
                        help="Also include the 9th arrondissement and Canal Saint-Martin")
    args = parser.parse_args()
    args.centre_nord |= args.canal
    args.work.mkdir(exist_ok=True, parents=True)
    cities = ("paris",) if args.centre_nord else ("paris", "perth")
    for city in cities:
        extract(args.source, args.work, city)
        if city == "paris" and args.centre_nord:
            centre_nord(args.source, args.work)
            if args.canal:
                centre_nord(args.source, args.work, canal=True)
        if args.probe:
            subprocess.run([args.probe, city, args.work], check=True)
    if args.probe:
        write_positions(args.work, args.centre_nord)


if __name__ == "__main__":
    main()
