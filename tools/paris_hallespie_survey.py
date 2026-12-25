"""Refresh the Halles surface controls from a local OSM extract and two IGN tiles."""
import argparse
import hashlib
import json
from pathlib import Path

import laspy
import numpy as np
import osmium
import pyproj
from scipy.spatial import cKDTree
import shapely as sh

ROUTES = {
    "Lescot": [4263250],
    "Denis": [4262941, 352839552, 352839554, 23703970, 1571039310],
    "Parvis": [53585862],
    "Ferronnerie": [53672214],
    "Opportune": [53671140, 1219890897],
}
BORDER = 1536877401
TILES = {
    651: "d6deddeea7bd065cdefb51bc77e44544884fa3abc60f151f73e4c5a16261260d",
    652: "bf4979640dd36f2cfcab89d81955326dcb23e5dc87c67c3eb6845ad4a198b3e1",
}


def street_axes(pbf):
    transform = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)
    wanted = {k for route in ROUTES.values() for k in route} | {BORDER}
    ways = {}

    class Extract(osmium.SimpleHandler):
        def way(self, way):
            if way.id in wanted:
                p = [transform.transform(n.lon, n.lat) for n in way.nodes]
                ways[way.id] = [[round(e - 647900, 2), round(6862100 - n, 2)] for e, n in p]

    Extract().apply_file(str(pbf), locations=True)
    if ways.keys() != wanted:
        raise ValueError(f"Missing OSM ways: {wanted - ways.keys()}")
    return ways


def cloud(folder):
    for k, expected in TILES.items():
        tile = folder / f"LHD_FXX_{k:04}_6863_PTS_LAMB93_IGN69.copc.laz"
        with tile.open("rb") as f:
            if hashlib.file_digest(f, "sha256").hexdigest() != expected:
                raise ValueError(f"Unexpected SHA-256 for {tile}")
        with laspy.open(tile) as f:
            for t in f.chunk_iterator(1000000):
                x, z = np.asarray(t.x) - 647900, 6862100 - np.asarray(t.y)
                kind = np.asarray(t.classification)
                mask = ((x >= 4100) & (x <= 4360) & (z >= -645) & (z <= 8)
                        & ((kind == 2) | (kind == 6)))
                if mask.any():
                    yield np.column_stack([x[mask], z[mask], np.asarray(t.z)[mask] - 26.9, kind[mask]])


def survey(ways, points):
    ground = points[points[:, 3] == 2]
    tree = cKDTree(ground[:, :2])
    roofs = points[points[:, 3] == 6, :2]
    records = {}
    for name, ids in ROUTES.items():
        axis = ways[ids[0]].copy()
        for i in ids[1:]:
            segment = ways[i]
            if axis[-1] != segment[0]:
                segment = segment[::-1]
            if axis[-1] != segment[0]:
                raise ValueError(f"Disconnected axis at way {i}")
            axis.extend(segment[1:])
        line = sh.LineString(axis)
        rows = []
        for station in range(6, int(np.ceil(line.length)), 17):
            center = np.array(line.interpolate(station).coords[0])
            along = center - line.interpolate(station - 1).coords[0]
            delta = roofs - center
            cross = delta[np.abs(delta @ along) < 1.] @ (along[::-1] * [-1, 1])
            width = [round(float(np.percentile(side, .7)), 2) if len(side) else None
                     for side in (-cross[cross < 0], cross[cross > 0])]
            ids_local = tree.query_ball_point(center, .85)
            h = round(float(np.median(ground[ids_local, 2])), 3) if ids_local else None
            rows.append([station, h, len(ids_local), *width])
        records[name] = dict(ways=ids, axis=axis, sections=rows)
    records["Ferronnerie"]["border"] = ways[BORDER]
    return records


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("pbf", type=Path)
    cli.add_argument("lidar", type=Path)
    cli.add_argument("--out", type=Path, default=Path(__file__).with_name("paris_hallespie.json"))
    args = cli.parse_args()
    records = survey(street_axes(args.pbf), np.concatenate(list(cloud(args.lidar))))
    args.out.write_text(json.dumps(records, indent=1) + "\n")
