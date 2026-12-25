"""Measure the hôtel de Sens and its garden in the local IGN and OSM extracts."""

import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from paris_beaubourg_frame import Frame

DATA = Path(__file__).with_name("paris_sens.json")
FRAME = Frame(5055.87, 410.57, 0)
TILE = "LHD_FXX_0652_6862_PTS_LAMB93_IGN69.copc.laz"
DIGEST = "c2d222a761de157bf312c2bcbeff7cf454c73c551c1c88206c2ace4124be0ccd"
OSM_DIGEST = "aaae1985604d779a10a1df4229d91ee39643dfaaad2c6b8750d950abbb9af920"


def check(path, expected):
    with path.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != expected:
            raise ValueError(f"Unexpected source {path}")


def returns(path):
    import laspy

    check(path, DIGEST)
    rows = []
    with laspy.open(path) as f:
        for c in f.chunk_iterator(1000000):
            x, z = np.asarray(c.x) - 647900, 6862100 - np.asarray(c.y)
            mask = (x > 4985) & (x < 5100) & (z > 348) & (z < 451)
            if mask.any():
                rows.append(
                    np.column_stack(
                        [
                            x[mask],
                            z[mask],
                            np.asarray(c.z)[mask] - 26.9,
                            np.asarray(c.classification)[mask],
                        ]
                    )
                )
    return np.concatenate(rows)


def controls(q):
    u, v = FRAME.local(q[:, :2]).T
    y, cls = q[:, 2:].T

    def disc(a, b, r):
        return (u - a) ** 2 + (v - b) ** 2 < r * r

    samples = {}
    for label, a, b, r in (
        ("street", 30, 12, 1.6),
        ("gate", 23.3, 12.3, 1.6),
        ("court", 3, 0, 1.6),
        ("north", 13, -9, 1.6),
        ("centre", -28, -12, 1.6),
        ("gravel", -21.7, -24.3, 1.2),
        ("stairs", -20, -28, 1.2),
        ("exit", -26, 12, 1.2),
    ):
        h = y[disc(a, b, r) & (cls == 2)]
        if len(h) < 12:
            raise ValueError(f"Too few ground returns at {label}")
        samples[label] = [len(h), round(float(np.median(h)), 3)]
    peaks = {}
    # IGN class 1 includes the slender cones and the upper part of the stair
    # tower. Retain the actual highest return and the number of nearby hits.
    for name, a, b, r in (
        ("tower", -6.6, 8.2, 2),
        ("satellite", -9.66, 10.06, 0.96),
        ("turret_w", -22.44, 14.01, 1.8),
        ("turret_se", 22.55, 20.33, 1.84),
        ("turret_e", 22.58, 7.42, 0.84),
        ("turret_n", 5, -12, 1.35),
        ("logis", -5.3, -6.2, 1.3),
        ("south", 12, 17, 1.2),
        ("porch", 20, 11.25, 1.2),
        ("north", 7, -16.3, 1.2),
        ("gable_w", -20.2, 10.8, 1),
        ("gable_se", 22.75, 17.4, 0.85),
        ("gable_e", 13.88, 0.8, 0.85),
        ("chimney_e", 19.4, 7.4, 1.1),
        ("chimney_s", 3, 18.75, 1.2),
        ("chimney_w", -13.8, 16, 1.3),
        ("screen", 16, -10, 2.1),
    ):
        hits = disc(a, b, r) & np.isin(cls, [1, 6])
        h = np.max(y[hits])
        i = np.flatnonzero(hits & (y == h))[0]
        peaks[name] = [
            round(float(u[i]), 2),
            round(float(v[i]), 2),
            round(float(h), 2),
            int(cls[i]),
            int((hits & (y > h - 0.5)).sum()),
        ]
    return {
        "tile": TILE,
        "sha256": DIGEST,
        "returns": len(q),
        "ground": samples,
        "peaks": peaks,
    }


def inventory(path):
    import osmium
    import pyproj

    check(path, OSM_DIGEST)
    tr = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)

    def project(p):
        a, b = tr.transform(p.lon, p.lat)
        return [round(a - 647900 - 5055.87, 2), round(6862100 - b - 410.57, 2)]

    beds = {55541100 + j for j in (10, 11, 12, 15, 16, 18, 19, 21, 23, 25, 28, 29)}
    plan = {}
    furniture = {}
    ways = {55541122, 55541117, 1076267490, 680895430, 680895432} | beds

    class Read(osmium.SimpleHandler):
        def node(self, n):
            if 6375890852 <= n.id <= 6375890871:
                if n.tags.get("amenity") != "bench":
                    raise ValueError(f"Unexpected bench {n.id}")
                furniture[f"n{n.id}"] = [*project(n.location), n.tags["material"]]

        def way(self, w):
            if w.id in ways:
                pts = [project(n.location) for n in w.nodes]
                plan[f"w{w.id}"] = pts[:-1] if pts[0] == pts[-1] else pts
                if w.id == 680895430 and w.tags["step_count"] != "7":
                    raise ValueError("Check the north stair")

    Read().apply_file(path, locations=True)
    if len(plan) != len(ways) or len(furniture) != 20:
        raise ValueError("Missing OSM elements")
    return {
        "source": "© OpenStreetMap contributors, ODbL 1.0",
        "sha256": OSM_DIGEST,
        "ways": plan,
        "benches": furniture,
    }


def compare_roof(path, points, outline, frame, low=19.35, high=38.0):
    """Compare the highest new surface above each high return.

    This includes dormers and antennas. Oblique façade returns and
    occasional overlapping roof edges stay in the reported distribution.
    """
    import struct
    import zlib

    import shapely as sh
    from paris_architecture import VERTEX

    new = []
    with path.open("rb") as stream:
        magic, base, count = struct.unpack("<4sII", stream.read(12))
        if magic != b"IKH1" or not 0 < count < 2048:
            raise ValueError(f"Bad district {path}")
        headers = list(struct.iter_unpack("<7I6f", stream.read(52 * count)))
        for index, _, _, layer, _, n, size, *_ in headers:
            packed = stream.read(size)
            if index >= base and layer in (1, 2):
                new.append(
                    np.frombuffer(zlib.decompress(packed), VERTEX).reshape(n, 3)["p"]
                )
    u, v = frame.local(points[:, :2]).T
    y, kind = points[:, 2:].T
    mask = (
        (y > low)
        & (y < high)
        & np.isin(kind, [1, 6])
        & sh.contains_xy(sh.Polygon(outline).buffer(-0.15), u, v)
    )
    u, v, y = u[mask], v[mask], y[mask]
    geometry = np.concatenate(new)
    pos = frame.local(geometry[:, :, ::2])
    polys = sh.polygons(pos)
    tree = sh.STRtree(polys)
    ix, j = tree.query(sh.points(np.column_stack([u, v])), predicate="intersects")
    ok = sh.area(polys[j]) > 1.0e-8
    ix, j = ix[ok], j[ok]
    mat = np.concatenate([pos[j], np.ones((len(j), 3, 1))], axis=2)
    a, b, c = np.linalg.solve(mat, geometry[j, :, 1, None]).squeeze(-1).T
    heights = np.full(len(y), -np.inf)
    np.maximum.at(heights, ix, a * u[ix] + b * v[ix] + c)
    diff = heights - y
    finite = np.isfinite(diff)
    if not finite.any():
        raise ValueError("No matching roof returns")
    median, p90 = np.quantile(abs(diff[finite]), [0.5, 0.9])
    print(
        f"{finite.sum()}/{len(diff)} high returns under new surfaces, median |dy| {median:.3f} m, 90th percentile {p90:.3f} m"
    )


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("lidar", type=Path)
    cli.add_argument("osm", type=Path)
    cli.add_argument("--output", type=Path, default=DATA)
    cli.add_argument("--compare", type=Path)
    args = cli.parse_args()
    points = returns(args.lidar / TILE)
    survey = controls(points)
    survey["osm"] = inventory(args.osm)
    args.output.write_text(json.dumps(survey, ensure_ascii=False, indent=2) + "\n")
    if args.compare:
        compare_roof(args.compare, points, survey["osm"]["ways"]["w55541122"], FRAME)
