"""Fit pedestrian circuits in the 11th using the packed collision mesh and shop survey."""

import argparse
import csv
from pathlib import Path

import numpy as np
import shapely as s
from paris_montorgueil_walks import simplify, survey, windows
from terrain import Site
from verify import load

ROOT = Path(__file__).resolve().parents[2]
# Ends including both U-turns, radius in metres and number of walkers.
# Pavement strips surveyed alongside the local OSM axes.
ROUTES = [
    ("Oberkampf", 6450.41164, -940.76668, 6477.75857, -950.41787, 0.64, 7),
    ("Oberkampf", 6479.61129, -951.17777, 6523.93218, -966.81935, 0.9, 10),
    ("Oberkampf", 6476.65896, -941.51440, 6508.72088, -952.82959, 0.78, 9),
    ("Oberkampf", 6516.33808, -955.28452, 6542.74201, -964.60291, 0.81, 5),
    ("Roquette", 5994.71365, 316.59183, 6028.11396, 298.46947, 0.64, 9),
    ("Roquette", 6029.89571, 297.55961, 6062.41706, 279.91416, 0.55, 6),
    ("Roquette", 6024.62094, 308.80655, 6038.68423, 301.17609, 0.49, 6),
    ("Roquette", 6044.35379, 299.04419, 6065.44872, 287.59849, 0.63, 6),
    ("Voltaire", 6421.86817, -249.40589, 6473.33935, -201.96417, 1.08, 13),
    ("Voltaire", 6409.00108, -228.06846, 6455.32514, -185.37091, 1.04, 13),
    ("Antoine", 6204.02522, 616.36894, 6221.72767, 623.26989, 0.95, 6),
    ("Antoine", 6228.00170, 625.07172, 6244.30659, 631.42787, 0.86, 5),
    ("Antoine", 6250.86124, 633.88647, 6265.76856, 639.69780, 0.81, 4),
    ("Charonne", 7062.55141, 269.10036, 7113.64426, 251.62123, 0.65, 9),
    ("Charonne", 7058.33326, 278.39618, 7113.21077, 259.62229, 0.56, 10),
    ("Lenoir", 5863.70934, -869.13368, 5883.17600, -829.67422, 0.95, 9),
    ("Lenoir", 5888.48509, -822.25776, 5902.20025, -794.45678, 0.78, 6),
]


def displays(site, folder):
    with (folder / "shops.csv").open() as f:
        for shop in csv.DictReader(f):
            p = np.array([float(shop[k]) for k in ("x", "z")])
            point = s.Point(p)
            i = site.frontage.nearest(point)
            if site.frontage.geometries[i].distance(point) < 0.4:
                yield p, site.faces[i][3]


def routes():
    for way, x, z, endx, endz, radius, count in ROUTES:
        delta = np.array([endx - x, endz - z])
        axis = delta / np.linalg.norm(delta)
        length = round(np.linalg.norm(delta) - 2 * radius, 2)
        start = np.array([x, z]) + radius * axis
        yield way, start, axis, length, radius, count


def check_furniture(site):
    # Fine detail may be omitted by the runtime collision mesh. Check shop
    # windows, displays, railings and all terrace furniture separately.
    triangles = np.concatenate(list(load(ROOT / "assets/paris/oberkampf.ikh")))[
        "p"
    ].astype(float)
    centroids = triangles[:, :, ::2].mean(axis=1)
    margin = np.inf
    for way, start, axis, length, r, _ in routes():
        axis_z = np.array([-axis[1], axis[0]])
        offsets = centroids - start
        along = offsets @ axis
        across = offsets @ axis_z
        nearby = (along > -8) & (along < length + 8) & (abs(across) < r + 8)
        tri = triangles[nearby]
        heights = np.array([site.ground.height(*p) for p in centroids[nearby]])
        body = (tri[:, :, 1].max(1) > heights + 0.14) & (
            tri[:, :, 1].min(1) < heights + 2.10
        )
        if not np.any(body):
            continue
        shape = s.LineString([start, start + axis * length])
        vertices = tri[body][:, :, ::2]
        edges = s.linestrings(np.concatenate((vertices, vertices[:, :1]), axis=1))
        gap = s.distance(edges, shape).min() - r
        if gap < 0.50:
            raise ValueError(
                f"{way}: only {gap:.3f} m between walkers and street details"
            )
        margin = min(margin, gap)
    print(f"Furniture clearance: {margin:.3f} m")


def generate(executable, folder, output):
    site = Site(ROOT / "assets/paris", folder)
    check_furniture(site)
    strips, samples = [], []
    for way, start, axis, length, r, count in routes():
        stations = np.rint(
            np.linspace(-100 * r, 100 * (length + r), round(10 * (length + 2 * r)) + 1)
        ).astype(int)
        normal = np.array([-axis[1], axis[0]])
        points = (
            start
            + stations[:, None, None] * axis * 0.01
            + np.linspace(-r, r, 7)[None, :, None] * normal
        )
        strips.append((way, start, axis, length, r, count, stations))
        samples.append(points.reshape(-1, 2))

    cloud = np.vstack(samples)
    clearance = -site.distance(cloud).max()
    if clearance < 0.3:
        raise ValueError(f"Too close to the roadway: {clearance} m")
    print(
        f"{len(samples)} circuits, {sum(w[-1] for w in ROUTES)} pedestrians, {len(cloud)} probes, {clearance:.3f} m kerb clearance"
    )
    data = survey(executable, cloud)
    fronts, normals = map(np.array, zip(*displays(site, folder)))
    ways, grades = [], []
    for way, start, axis, length, r, count, stations in strips:
        n = len(stations) * 7
        batch, data = data[:n], data[n:]
        if not (batch[:, 4] > 0).all() or batch[:, 5:].any():
            raise ValueError(f"Unclear pedestrian lane on {way} at {start}")
        cuts = simplify(stations, batch[:, 2].reshape(-1, 7))
        targets = windows(start, axis, length, fronts, normals)
        ways.append(
            f"    way({{{start[0]:.5f}f, {start[1]:.5f}f}}, {{{axis[0]:.9f}f, {axis[1]:.9f}f}}, "
            f"{length:.2f}f, {r:.2f}f, {count}, {len(grades)}, {len(cuts)}, {targets}), // {way}"
        )
        for station, row in cuts:
            grades.append(f"    {{{station}, {{{', '.join(map(str, row))}}}}},")
    lines = [
        "// Generated by tools/paris_onze_axes/walks.py. OSM ways and shop anchors",
        "// © OpenStreetMap contributors, ODbL 1.0. Pavement heights in millimetres.",
        "// clang-format off",
        "inline constexpr cadet_walks::Way ways[]{",
        *ways,
        "};",
        "inline constexpr city_walks::Level grades[]{",
        *grades,
        "};",
        "// clang-format on",
    ]
    output.write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("test", type=Path)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "src/onze_walks.inc")
    args = parser.parse_args()
    generate(args.test.resolve(), args.folder, args.output)
