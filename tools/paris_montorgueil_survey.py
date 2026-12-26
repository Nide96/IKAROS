"""Reproduce the six Sentier axes and cross-sections from OSM and IGN LiDAR HD.

Horizontal coordinates are game X/Z in metres. Elevations are IGN69 - 26.9 m.
The calibrated street plan can be consumed without the survey dependencies.
"""

import argparse
import hashlib
import json
from pathlib import Path

import shapely as sh

DATA = Path(__file__).with_name("paris_montorgueil.json")
# Negative signs orient the way in increasing station order.
ROUTES = {
    "Rue Montorgueil": [173318400, -1285482948, -181676068, 171873401],
    "Rue des Petits Carreaux": [1154975206],
    "Rue Montmartre": [159099439, 1317151311, 18229684, -24351471, -41675737,
                       173278797, 34681800, 197515292, 654316647, 362033163],
    "Rue Bachaumont": [-4263256],
    "Rue des Petits Carreaux nord": [1154975202, 4574495, -4574503],
    "Rue Poissonnière": [-71122998, -71122996, -4574481, -1302279845],
}
TILES = {
    (651, 6863): "d6deddeea7bd065cdefb51bc77e44544884fa3abc60f151f73e4c5a16261260d",
    (651, 6864): "4060bcd8838f80bf581e1af60a4f4cc2893fcece85fa8b4dea76f9c99cdc24ee",
    (652, 6863): "bf4979640dd36f2cfcab89d81955326dcb23e5dc87c67c3eb6845ad4a198b3e1",
    (652, 6864): "389ffbc56a34b99f8bbf97d29826192de800638739313575315f882e240847ad",
}


def axes():
    data = json.loads(DATA.read_text())
    return tuple(sh.LineString(data[k]["axis"]) for k in list(ROUTES)[:3])


def check(path, expected):
    with path.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != expected:
            raise ValueError(f"Unexpected survey data in {path}")


def streets(pbf):
    import osmium
    import pyproj

    check(pbf, "aaae1985604d779a10a1df4229d91ee39643dfaaad2c6b8750d950abbb9af920")
    transform = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)
    wanted = {abs(i) for route in ROUTES.values() for i in route}
    ways = {}

    class Extract(osmium.SimpleHandler):
        def way(self, way):
            if way.id in wanted:
                p = [transform.transform(n.lon, n.lat) for n in way.nodes]
                ways[way.id] = [[round(e - 647900, 2), round(6862100 - n, 2)] for e, n in p]

    Extract().apply_file(str(pbf), locations=True)
    result = {}
    for key, route in ROUTES.items():
        axis = []
        for i in route:
            segment = ways[abs(i)][::1 if i > 0 else -1]
            if axis and axis[-1] != segment[0]:
                raise ValueError(f"Discontinuous axis {key} at {i}")
            axis.extend(segment[1:] if axis else segment)
        result[key] = sh.LineString(axis)
    return result


def survey(lines, lidar):
    import laspy
    import numpy as np
    from paris_maraisrues_survey import stations
    from scipy.spatial import cKDTree

    rows = list(stations(lines))
    tree = cKDTree([row[2] for row in rows])
    points = []
    for (east, north), digest in TILES.items():
        tile = lidar / f"LHD_FXX_{east:04}_{north}_PTS_LAMB93_IGN69.copc.laz"
        check(tile, digest)
        with laspy.open(tile) as f:
            for t in f.chunk_iterator(1000000):
                x, z = np.asarray(t.x) - 647900, 6862100 - np.asarray(t.y)
                kind = np.asarray(t.classification)
                mask = ((x >= 3860) & (x <= 4290) & (z >= -1620) & (z <= -650)
                        & ((kind == 2) | (kind == 6)))
                if not mask.any():
                    continue
                q = np.column_stack([x[mask], z[mask], np.asarray(t.z)[mask] - 26.9, kind[mask]])
                dist, _ = tree.query(q[:, :2], distance_upper_bound=16.)
                points.append(q[np.isfinite(dist)])
    cloud = np.concatenate(points)
    ground = cloud[cloud[:, 3] == 2]
    tree = cKDTree(ground[:, :2])
    roofs = cloud[cloud[:, 3] == 6, :2]
    facades = cKDTree(roofs)
    result = {k: {"ways": ROUTES[k], "axis": list(v.coords), "sections": []} for k, v in lines.items()}
    for key, s, center, u in rows:
        delta = roofs[facades.query_ball_point(center, 16.)] - center
        cross = delta[np.abs(delta @ u) < 1.] @ (u[::-1] * [-1, 1])
        sides = (-cross[cross < 0], cross[cross > 0])
        width = [round(float(np.percentile(v, 1)), 2) if len(v) >= 8 else None for v in sides]
        indices = tree.query_ball_point(center, .85)
        h = round(float(np.median(ground[indices, 2])), 3) if indices else None
        result[key]["sections"].append([s, h, len(indices), *width])
    return result


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("pbf", type=Path)
    cli.add_argument("lidar", type=Path)
    cli.add_argument("--out", type=Path, default=DATA)
    args = cli.parse_args()
    args.out.write_text(json.dumps(survey(streets(args.pbf), args.lidar), indent=1, ensure_ascii=False) + "\n")
