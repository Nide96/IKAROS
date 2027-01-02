"""Fit pedestrian circuits in the 11th using the packed collision mesh and shop survey."""

import argparse
import csv
import struct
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
    # Bastille to line 9. Append to preserve the original residents' seeds.
    ("Charonne", 6148.30634, 590.98466, 6168.26221, 553.89183, 0.86, 9),
    ("Charonne", 6160.40949, 593.47661, 6181.83570, 547.88741, 0.86, 10),
    ("Charonne", 6173.27124, 546.34290, 6184.12887, 521.36602, 1.09, 6),
    ("Charonne", 6182.25417, 545.41821, 6213.96772, 482.93032, 1.29, 14),
    ("Charonne", 6187.20422, 518.42355, 6197.50303, 496.92207, 1.09, 5),
    ("Charonne", 6199.98442, 490.48234, 6208.03714, 479.32890, 0.84, 3),
    ("Charonne", 6208.46486, 476.17373, 6231.34967, 459.75554, 1.18, 6),
    ("Charonne", 6215.52544, 481.63336, 6247.33649, 457.71546, 1.28, 8),
    ("Charonne", 6245.54554, 450.08716, 6268.62432, 442.55783, 0.75, 5),
    ("Charonne", 6249.54550, 456.47397, 6262.90021, 451.84185, 0.81, 4),
    ("Charonne", 6270.86662, 440.17877, 6289.23023, 441.81468, 0.52, 3),
    ("Charonne", 6312.64395, 449.42185, 6339.37977, 451.70283, 0.51, 4),
    ("Charonne", 6345.57692, 452.54843, 6359.84769, 453.02724, 1.09, 4),
    ("Charonne", 6345.90469, 445.35590, 6374.55377, 445.28643, 0.86, 6),
    ("Charonne", 6366.72762, 452.60474, 6381.33777, 455.15141, 0.55, 3),
    ("Charonne", 6385.39132, 439.42890, 6404.91789, 439.74848, 1.12, 5),
    ("Charonne", 6409.75546, 459.43505, 6422.59857, 457.22442, 0.85, 3),
    ("Charonne", 6423.92976, 440.21088, 6439.46652, 443.69620, 1.09, 4),
    ("Charonne", 6441.87639, 443.26258, 6504.19139, 438.52367, 0.88, 12),
    ("Charonne", 6500.17620, 453.16333, 6514.37208, 451.16630, 0.54, 3),
    ("Charonne", 6514.43716, 441.33066, 6544.64570, 436.33944, 1.09, 7),
    ("Charonne", 6559.28607, 434.26755, 6585.04549, 428.79334, 0.69, 4),
    ("Charonne", 6569.27798, 440.46989, 6632.24304, 421.79202, 0.54, 9),
    ("Charonne", 6591.99490, 427.19769, 6632.26807, 415.92463, 0.54, 6),
    ("Charonne", 6638.31685, 411.12992, 6702.29215, 391.85826, 1.31, 13),
    ("Charonne", 6641.06096, 419.85874, 6659.94066, 413.92348, 0.72, 3),
    ("Charonne", 6662.24371, 413.24704, 6719.34722, 395.44041, 0.88, 12),
    ("Charonne", 6705.47754, 390.65223, 6750.09804, 376.73819, 1.09, 9),
    ("Charonne", 6727.23056, 393.69020, 6761.41480, 381.62199, 0.84, 8),
    ("Charonne", 6756.81033, 374.21872, 6796.09799, 361.02146, 0.87, 8),
    ("Charonne", 6795.12018, 371.54033, 6857.96295, 349.17097, 0.69, 9),
    ("Charonne", 6802.14871, 357.92907, 6817.72089, 353.60813, 0.54, 3),
    ("Charonne", 6837.25425, 346.45813, 6866.83622, 335.92880, 0.86, 7),
    ("Charonne", 6860.30783, 348.60171, 6909.65296, 331.03793, 0.60, 8),
    ("Charonne", 6874.09679, 333.66293, 6898.77983, 324.87731, 0.88, 6),
    ("Charonne", 6908.09635, 321.74718, 6929.62695, 314.22325, 1.02, 5),
    ("Charonne", 6912.54145, 330.84180, 6950.32423, 317.66965, 0.88, 8),
    ("Charonne", 6970.19000, 300.46820, 6982.70500, 296.12510, 0.81, 3),
    # Rue de Lappe is a shared street. Keep clear of the junctions.
    ("Lappe", 5989.45, 337.64, 6028.16, 367.12, 1.16, 12),
    ("Lappe", 6032.60, 370.17, 6061.39, 392.27, 1.30, 9),
    ("Lappe", 6071.25, 399.84, 6106.83, 426.07, 1.09, 9),
    ("Lappe", 6109.30, 428.20, 6139.25, 450.43, 1.22, 8),
    ("Lappe", 6141.81, 452.49, 6190.64, 489.33, 1.24, 11),
]


def check_shared_street(site, points):
    """Rue de Lappe has no continuous pavement wide enough for a circuit."""
    street = s.union_all(
        [
            way
            for way, name, category, *_ in site.ways
            if name == "Rue de Lappe" and category == "living_street"
        ]
    )
    if street.is_empty or s.distance(street, s.points(points)).max() > 2.0:
        raise ValueError("Walk outside the shared street")
    # The road mask also covers the pedestrian space on Rue de Lappe.
    # Require the entire street to be free of moving and parked cars.
    with (ROOT / "assets/paris/traffic.ikt").open("rb") as stream:
        magic, count, parked = struct.unpack("<4sII", stream.read(12))
        if magic != b"IKT1":
            raise ValueError("Unknown traffic data")
        lanes = []
        for _ in range(count):
            n, _, _ = struct.unpack("<III", stream.read(12))
            line = np.frombuffer(stream.read(12 * n), "<f4").reshape(n, 3)
            lanes.append(s.LineString(line[:, ::2]))
        fixed = np.frombuffer(stream.read(), "<f4").reshape(parked, 6)
    driving = s.distance(street, lanes).min()
    parking = s.distance(street, s.points(fixed[:, [0, 2]])).min(initial=np.inf)
    if min(driving, parking) < 6.0:
        raise ValueError("Traffic too close to the shared street")
    print(f"Rue de Lappe, traffic {driving:.2f} m, parked cars {parking:.2f} m")


def displays(site, folder):
    with (folder / "shops.csv").open() as f:
        for shop in csv.DictReader(f):
            p = np.array([float(shop[k]) for k in ("x", "z")])
            point = s.Point(p)
            i = site.frontage.nearest(point)
            if site.frontage.geometries[i].distance(point) < 0.4:
                yield p, site.faces[i][3]


def browsing_targets(start, axis, length, points, normals):
    # The browser faces the nearest display inside six metres. Overlapping
    # discs can turn a shopper abruptly as they stop between two windows.
    # Retain the best-aligned displays near the three stopping stations.
    delta = points - start
    station = np.clip(delta @ axis, 0, length)
    offset = axis * station[:, None] - delta
    dist = np.linalg.norm(offset, axis=1)
    valid = (dist < 6.6) & (np.sum(offset * normals, axis=1) > 0.84 * dist)
    stops = length * np.array([0.27, 0.50, 0.73])
    score = np.min(abs(station[:, None] - stops), axis=1) + dist
    selected = []
    for i in np.flatnonzero(valid)[np.argsort(score[valid])]:
        if all(np.linalg.norm(points[j] - points[i]) > 12.01 for j in selected):
            selected.append(i)
        if len(selected) == 5:
            break
    return windows(start, axis, length, points[selected], normals[selected])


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
    shared = np.concatenate(
        [np.full(len(sample), way == "Lappe") for sample, (way, *_) in zip(samples, strips)]
    )
    check_shared_street(site, cloud[shared])
    clearance = -site.distance(cloud[~shared]).max()
    if clearance < 0.3:
        raise ValueError(f"Too close to the roadway: {clearance} m")
    print(
        f"{len(samples)} circuits, {sum(w[-1] for w in ROUTES)} pedestrians, {len(cloud)} probes, {clearance:.3f} m kerb clearance on pavements"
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
        # Keep window selections on older streets stable for replays.
        select = browsing_targets if way in {"Lappe", "Charonne"} and start[0] < 7000 else windows
        targets = select(start, axis, length, fronts, normals)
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
