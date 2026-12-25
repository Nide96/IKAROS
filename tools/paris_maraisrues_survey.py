"""Refresh the metric Marais street plan from OSM and IGN LiDAR HD."""
import argparse
import hashlib
import json
from pathlib import Path

import laspy
import numpy as np
import osmium
import pyproj
import shapely as sh
from scipy.spatial import cKDTree

PBF_SHA256 = "aaae1985604d779a10a1df4229d91ee39643dfaaad2c6b8750d950abbb9af920"

# Negative identifiers reverse the OSM sequence, not the traffic direction.
ROUTES = {
    "Rosiers": [-220442418, 220442415, -23071694, -995241575, -576429487, -576429486,
                -576429484, -576429483, -576429481, -23071686],
    "Francs": [4574429, 390298282, 948652818, 45828501],
    "Temple": [999225039, 28681308, -999225052, 60208514, 805421195, 390298284],
    "Pavee": [4574410, 1356985635, 306392296, 576429485, 576429482, 34322453, 466690491, 390298283],
    "Bretagne": [389273446, 22940912],
    "Debelleyme": [28681324],
    "Cycle": [1223408708],
}
TILES = {
    (652, 6862): "c2d222a761de157bf312c2bcbeff7cf454c73c551c1c88206c2ace4124be0ccd",
    (652, 6863): "bf4979640dd36f2cfcab89d81955326dcb23e5dc87c67c3eb6845ad4a198b3e1",
    (653, 6863): "2bc06b1c134de300747cfc6eeeefe33bf5ea8ea3de63ffed6608f82061e0004a",
    (653, 6862): "8c6a9fd5374c6ae451cd253efce29e7fc9ee332e2ff727df917ca6c8e94e5f43",
}


def street_axes(pbf):
    with pbf.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != PBF_SHA256:
            raise ValueError(f"Unexpected SHA-256 for {pbf}")
    transform = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)
    wanted = {abs(k) for route in ROUTES.values() for k in route}
    ways = {}

    class Extract(osmium.SimpleHandler):
        def way(self, way):
            if way.id in wanted:
                p = [transform.transform(n.lon, n.lat) for n in way.nodes]
                ways[way.id] = [[round(e - 647900, 2), round(6862100 - n, 2)] for e, n in p]

    Extract().apply_file(str(pbf), locations=True)
    if ways.keys() != wanted:
        raise ValueError(f"Missing OSM ways: {wanted - ways.keys()}")
    axes = {}
    for key, route in ROUTES.items():
        axis = []
        for i in route:
            segment = ways[abs(i)][::1 if i > 0 else -1]
            if axis and axis[-1] != segment[0]:
                raise ValueError(f"Discontinuous axis {key} at {i}")
            axis.extend(segment[1:] if axis else segment)
        axes[key] = sh.LineString(axis)
    return axes


def stations(axes):
    for name, line in axes.items():
        if name != "Cycle":
            for s in range(6, int(line.length), 12):
                center = np.array(line.interpolate(s).coords[0])
                u = center - line.interpolate(s - 1).coords[0]
                yield name, s, center, u / np.linalg.norm(u)


def cloud(lidar, centers):
    # Reject points outside the surveyed streets before assembling a large
    # cloud. Keep both sides of each section, including the widest junctions.
    tree = cKDTree(centers)
    for (east, north), digest in TILES.items():
        tile = lidar / f"LHD_FXX_{east:04}_{north}_PTS_LAMB93_IGN69.copc.laz"
        with tile.open("rb") as f:
            if hashlib.file_digest(f, "sha256").hexdigest() != digest:
                raise ValueError(f"Unexpected SHA-256 for {tile}")
        with laspy.open(tile) as f:
            for t in f.chunk_iterator(1000000):
                x, z = np.asarray(t.x) - 647900, 6862100 - np.asarray(t.y)
                kind = np.asarray(t.classification)
                mask = ((x >= 4870) & (x <= 5525) & (z >= -850) & (z <= 220)
                        & ((kind == 2) | (kind == 6)))
                if not mask.any():
                    continue
                q = np.column_stack([x[mask], z[mask], np.asarray(t.z)[mask] - 26.9, kind[mask]])
                dist, _ = tree.query(q[:, :2], distance_upper_bound=16.)
                if np.isfinite(dist).any():
                    yield q[np.isfinite(dist)]


def survey(axes, lidar):
    rows = list(stations(axes))
    points = np.concatenate(list(cloud(lidar, [row[2] for row in rows])))
    ground = points[points[:, 3] == 2]
    tree = cKDTree(ground[:, :2])
    roofs = points[points[:, 3] == 6, :2]
    facades = cKDTree(roofs)
    records = {k: {"ways": ROUTES[k], "axis": list(v.coords), "sections": []} for k, v in axes.items()}
    for key, s, center, u in rows:
        delta = roofs[facades.query_ball_point(center, 16.)] - center
        cross = delta[np.abs(delta @ u) < 1.] @ (u[::-1] * [-1, 1])
        sides = (-cross[cross < 0], cross[cross > 0])
        width = [round(float(np.percentile(v, 1)), 2) if len(v) >= 8 else None for v in sides]
        indices = tree.query_ball_point(center, .85)
        h = round(float(np.median(ground[indices, 2])), 3) if indices else None
        records[key]["sections"].append([s, h, len(indices), *width])
    return records


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("pbf", type=Path)
    cli.add_argument("lidar", type=Path)
    cli.add_argument("--out", type=Path, default=Path(__file__).with_name("paris_maraisrues.json"))
    args = cli.parse_args()
    records = survey(street_axes(args.pbf), args.lidar)
    args.out.write_text(json.dumps(records, indent=1) + "\n")
