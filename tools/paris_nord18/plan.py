"""North-up 1 m launcher chart for the 18 × 3 tile extension.

python -m paris_nord18.plan osm.pbf survey_folder les-arbres.csv
Run after paris_nord18.sources. Sources are the same as the terrain's
building outlines, gardens and road widths. Map data © OpenStreetMap
contributors, ODbL 1.0; tree inventory © Ville de Paris, ODbL 1.0.
"""

import argparse
import csv
import json
from pathlib import Path

import numpy as np
import osmium
import pyproj
import rasterio
import shapely as sh
from paris_nord18.reseau import WIDTH, road_width
from rasterio.features import rasterize
from scipy import ndimage as ndi

WEST, NORTH, WIDTH_M, HEIGHT_M = 1536, -4864, 4608, 768
BOX = sh.box(WEST - 14, NORTH - 14, WEST + WIDTH_M + 14, NORTH + HEIGHT_M + 14)
PROJECT = pyproj.Transformer.from_crs(4326, 2154, always_xy=True).transform


def point(lon, lat):
    x, y = PROJECT(lon, lat)
    return x - 647900, 6862100 - y


def areas(path):
    for line in path.read_text().splitlines():
        obj = json.loads(line)
        yield sh.from_wkt(obj["wkt"]), obj["tags"]


def roads(path):
    reader = osmium.FileProcessor(
        str(path), osmium.osm.NODE | osmium.osm.WAY
    ).with_locations()
    reader = reader.with_filter(osmium.filter.KeyFilter("highway", "railway"))
    for way in reader:
        if not way.is_way() or len(way.nodes) < 2:
            continue
        t = way.tags
        kind = t.get("highway", "")
        rail = t.get("railway") in ("rail", "tram", "disused")
        if (
            not rail
            and kind not in WIDTH
            and kind not in ("footway", "cycleway", "path")
        ):
            continue
        if (
            t.get("tunnel") == "yes"
            or t.get("area") == "yes"
            or t.get("access") == "private"
        ):
            continue
        first = way.nodes[0].location
        if not first.valid() or not (
            2.286 < first.lon < 2.408 and 48.88 < first.lat < 48.92
        ):
            continue
        if not all(n.location.valid() for n in way.nodes):
            continue
        line = sh.LineString([point(n.lon, n.lat) for n in way.nodes])
        if not line.intersects(BOX) or line.length < 0.6:
            continue
        width = (
            road_width(kind, t.get("lanes"), t.get("name"), (t.get("width"),))
            if kind in WIDTH
            else 1.6
        )
        yield (
            line.buffer(width * 0.5, quad_segs=3),
            1 if rail else 2 if width < 3.8 else 3,
        )


def trees(path):
    with path.open(encoding="utf-8-sig") as f:
        for row in csv.DictReader(f, delimiter=";"):
            if not row["geo_point_2d"]:
                continue
            lat, lon = map(float, row["geo_point_2d"].split(","))
            if not (48.891 < lat < 48.904 and 2.30 < lon < 2.38):
                continue
            p = sh.Point(*point(lon, lat))
            if p.intersects(BOX):
                yield (
                    p.buffer(
                        np.clip(float(row["hauteurenm"] or 0) * 0.24, 1.35, 5),
                        quad_segs=4,
                    ),
                    1,
                )


def grid(features):
    return rasterize(
        features,
        out_shape=(HEIGHT_M, WIDTH_M),
        transform=rasterio.Affine.translation(WEST, NORTH),
        dtype="uint8",
    )


def build(path, folder, inventory, out):
    base = np.array(
        [
            [24, 42, 59],
            [36, 61, 72],
            [35, 72, 78],
            [30, 82, 75],
            [38, 94, 83],
            [38, 57, 79],
            [46, 68, 92],
            [51, 73, 97],
            [59, 82, 103],
            [26, 47, 63],
            [57, 77, 92],
            [63, 84, 102],
            [84, 108, 129],
            [28, 50, 62],
        ],
        dtype="u1",
    )
    parks = grid((p, 1) for p, _ in areas(folder / "jardins.jsonl"))
    ways = grid(sorted(roads(path), key=lambda p: p[1]))

    def roofs():
        for p, t in areas(folder / "plots.jsonl"):
            levels = t.get("building:levels", "5")
            floors = int(levels) if levels.isdigit() else 5
            yield p, 5 + int(floors >= 3) + int(floors >= 7)

    wall = grid(roofs())
    tree = grid(trees(inventory))
    print(
        "Covered pixels",
        np.count_nonzero(wall),
        np.bincount(ways.ravel()),
        tree.sum(),
        parks.sum(),
    )
    assert wall.any() and ways.any() and parks.any() and tree.any()
    chart = np.where(parks, 3, 0)
    chart[ndi.binary_dilation(tree, iterations=3)] = 2
    chart[tree > 0] = 4
    chart[ndi.binary_dilation(ways, iterations=1)] = 13
    chart[ways > 0] = 9 + ways[ways > 0]
    chart[wall > 0] = wall[wall > 0]
    chart[(wall > 0) & ~ndi.binary_erosion(wall)] = 8
    shade = ndi.shift(wall, (2, 1), order=0) > 0
    chart[shade & (wall == 0) & (ways == 0)] = 9
    # Categorical palette, no external photographs or downloaded images.
    with rasterio.open(
        out,
        "w",
        driver="PNG",
        width=WIDTH_M,
        height=HEIGHT_M,
        count=1,
        dtype="uint8",
        zlevel=9,
    ) as f:
        f.write(chart.astype("u1"), 1)
        f.write_colormap(1, dict(enumerate(map(tuple, base))))


if __name__ == "__main__":
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("pbf", type=Path)
    args.add_argument("survey", type=Path)
    args.add_argument("trees", type=Path)
    args.add_argument(
        "--out",
        type=Path,
        default=Path(__file__).resolve().parents[2] / "assets/paris/ney.png",
    )
    a = args.parse_args()
    build(a.pbf, a.survey, a.trees, a.out)
