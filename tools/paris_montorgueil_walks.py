"""Generate Montorgueil street profiles from the CPU test's --survey mode.

Use --csv walks.csv first to reserve space for these circuits when fitting
the displays in paris_sentier_etals.py. Once the area has been exported,
pass the path to the compiled walks test to resample the final pavement.
"""

import argparse
import csv
import io
import json
import re
import subprocess
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
# Manually selected, clear sections of OSM ways © OpenStreetMap contributors.
# Way, x/z extremities (including both turns), radius, number of walkers.
ROUTES = [
    # Rue Montorgueil
    (146715473, 4141.816, -631.737, 4138.141, -639.212, 0.98, 4),
    (173318400, 4144.647, -691.478, 4153.544, -733.549, 1.27, 19),
    (173318400, 4154.816, -739.821, 4162.647, -774.551, 1.23, 17),
    (173318400, 4163.23, -777.033, 4168.529, -799.414, 1.18, 11),
    (1285482948, 4171.745, -813.014, 4179.184, -844.137, 1.25, 16),
    (181676068, 4179.884, -847.313, 4187.667, -888.079, 1.25, 20),
    (181676068, 4188.052, -890.55, 4194.647, -929.498, 1.18, 18),
    (181676068, 4195.103, -933.042, 4200.144, -965.25, 1.25, 16),
    (171873401, 4200.779, -969.003, 4207.498, -1020.366, 1.24, 20),
    # Rue des Petits Carreaux
    (1154975206, 4207.925, -1023.745, 4213.428, -1068.407, 1.3, 19),
    (1154975206, 4213.795, -1071.385, 4219.2, -1115.253, 1.3, 18),
    (1154975204, 4219.871, -1120.975, 4220.881, -1129.818, 0.89, 4),
    (4574495, 4218.43, -1147.02, 4221.497, -1187.103, 0.58, 8),
    (4574495, 4226.982, -1146.065, 4228.165, -1161.52, 1.0, 5),
    (4574503, 4228.958, -1200.708, 4245.994, -1249.839, 1.24, 18),
    (54916774, 4243.245, -1206.913, 4238.426, -1219.003, 0.98, 5),
    # Rue Montmartre
    (159099439, 4111.413, -692.433, 4093.336, -739.051, 0.85, 13),
    (159099439, 4121.718, -687.849, 4114.848, -705.563, 0.9, 7),
    (159099439, 4112.658, -710.077, 4099.281, -744.574, 0.66, 9),
    (1317151311, 4090.21, -746.901, 4081.002, -771.216, 0.93, 8),
    (1317151311, 4098.186, -748.852, 4087.208, -777.843, 0.94, 9),
    (18229684, 4077.644, -780.405, 4053.521, -847.713, 0.92, 15),
    (18229684, 4085.775, -781.726, 4063.676, -843.386, 1.01, 16),
    (24351471, 4054.654, -857.645, 4038.809, -913.959, 1.23, 20),
    (24351471, 4038.303, -917.033, 4026.817, -960.544, 1.2, 16),
    (24351471, 4025.766, -962.849, 4013.469, -1007.176, 1.25, 16),
    (24351471, 4010.063, -1016.451, 3997.332, -1061.178, 0.99, 15),
    (41675737, 3996.272, -1065.035, 3991.472, -1081.552, 1.15, 8),
    (173278797, 3987.947, -1099.039, 3981.772, -1124.09, 0.9, 10),
    (34681800, 3977.939, -1140.367, 3963.393, -1193.409, 0.95, 14),
    (34681800, 3960.215, -1202.388, 3956.777, -1214.925, 0.81, 5),
    (197515292, 3952.099, -1234.417, 3937.897, -1290.136, 0.74, 12),
    (197515292, 3934.826, -1298.838, 3925.965, -1327.499, 0.75, 7),
    (197515292, 3922.439, -1338.969, 3916.532, -1358.077, 0.76, 6),
    (197515292, 3916.068, -1363.167, 3899.526, -1416.668, 0.79, 12),
    (197515292, 3893.523, -1434.041, 3890.579, -1447.728, 0.68, 4),
    (362033163, 3889.0, -1463.621, 3901.475, -1521.287, 0.8, 14),
    (362033163, 3903.802, -1528.968, 3905.732, -1537.892, 0.81, 4),
    (362033163, 3908.34, -1549.473, 3914.894, -1579.772, 0.93, 8),
    # Rue Mandar
    (4263257, 4190.39, -932.504, 4138.982, -942.121, 1.14, 14),
    (4263257, 4136.027, -942.641, 4087.894, -951.818, 1.2, 14),
    (4263257, 4084.951, -952.4, 4029.463, -963.049, 1.17, 14),
    # Rue Bachaumont
    (4263256, 4017.006, -1007.583, 4046.227, -1000.782, 1.12, 9),
    (4263256, 4154.51, -976.372, 4177.543, -971.69, 0.9, 7),
    # Rue Léopold-Bellan
    (4263255, 4184.479, -1028.18, 4166.111, -1033.263, 0.77, 6),
    (4263255, 4016.968, -1062.598, 4001.708, -1062.701, 0.81, 6),
    # Rue Marie Stuart
    (4263266, 4301.138, -867.756, 4256.116, -874.068, 1.08, 10),
    (4263266, 4219.979, -879.546, 4191.544, -885.366, 1.0, 8),
    # Rue Saint-Sauveur
    (54967586, 4211.968, -1020.395, 4258.183, -1005.683, 1.16, 13),
    # Rue Tiquetonne
    (172641377, 4174.599, -845.987, 4130.588, -847.284, 1.07, 11),
    (172641377, 4105.581, -848.13, 4086.579, -848.332, 1.0, 6),
    (173326986, 4193.667, -847.139, 4205.661, -846.729, 0.84, 5),
    (173326986, 4213.648, -846.254, 4247.549, -843.196, 1.08, 9),
    # Rue Saint-Marc
    (4574500, 3804.336, -1467.062, 3859.584, -1457.876, 1.08, 11),
    # Rue des Jeûneurs
    (24697917, 3932.919, -1403.62, 3908.424, -1412.337, 0.58, 5),
    # Rue du Mail
    (4263227, 3921.001, -1098.973, 3965.345, -1124.164, 0.69, 9),
    # Rue Poissonnière
    (71122998, 4252.535, -1261.699, 4256.138, -1298.523, 0.58, 8),
    (71122998, 4245.481, -1279.973, 4246.747, -1292.911, 0.97, 5),
    (71122998, 4247.526, -1300.873, 4248.402, -1309.83, 0.96, 4),
    (71122998, 4249.907, -1327.267, 4250.735, -1335.726, 0.96, 4),
    (71122996, 4262.016, -1368.206, 4266.873, -1433.526, 0.57, 13),
    (71122996, 4253.437, -1353.301, 4255.072, -1375.291, 0.99, 7),
    (71122996, 4258.628, -1423.109, 4259.666, -1437.07, 0.99, 5),
    (4574481, 4263.866, -1442.323, 4265.73, -1464.245, 1.2, 8),
    (4574481, 4266.412, -1472.717, 4268.294, -1492.633, 1.2, 7),
    # Rue Notre-Dame-de-Recouvrance
    (19520912, 4292.715, -1485.893, 4290.441, -1434.933, 0.94, 10),
    # Rue de Damiette
    (29972791, 4309.861, -1166.969, 4291.543, -1215.638, 1.15, 10),
    # Rue des Forges
    (29974709, 4340.016, -1175.221, 4340.513, -1163.965, 0.88, 4),
    # Rue Notre-Dame de Bonne Nouvelle
    (29991865, 4399.189, -1407.094, 4400.283, -1422.054, 1.05, 5),
    # Rue de la Lune
    (859449918, 4345.064, -1418.278, 4322.972, -1424.677, 0.58, 5),
    # Rue de Mulhouse
    (29712415, 4188.375, -1298.794, 4217.798, -1246.503, 0.77, 11),
    # Rue Beauregard
    (19520819, 4326.81, -1351.153, 4339.681, -1352.983, 0.91, 4),
    # Rue Notre-Dame-de-Recouvrance
    (697837934, 4294.062, -1422.087, 4292.913, -1410.142, 0.98, 4),
    # Rue du Sentier
    (71122994, 4120.355, -1340.319, 4133.543, -1377.022, 0.95, 8),
    (71122994, 4141.529, -1429.408, 4148.293, -1448.229, 0.95, 5),
    (1387040285, 4077.305, -1192.212, 4084.321, -1223.433, 0.57, 6),
    (1387040285, 4108.426, -1288.737, 4113.469, -1311.177, 0.92, 6),
    # Rue Saint-Joseph
    (23157672, 4073.127, -1236.803, 4049.717, -1245.575, 1.0, 6),
    # Rue de la Ville Neuve
    (19520930, 4314.755, -1428.333, 4317.561, -1455.519, 0.98, 6),
]


def routes():
    for way, x, z, endx, endz, radius, count in ROUTES:
        delta = np.array([endx - x, endz - z])
        axis = delta / np.linalg.norm(delta)
        length = round(np.linalg.norm(delta) - 2 * radius, 2)
        start = np.array([x, z]) + radius * axis
        yield way, start, axis, length, radius, count


def write_csv(path):
    names = {
        i: name for i, name, *_ in json.loads((ROOT / "tools/paris_sentier.json").read_text())["roads"]
    }
    # The short link at Réaumur is an OSM footway, outside the shop survey.
    names[1154975204] = "Rue des Petits Carreaux"
    with path.open("w", newline="") as out:
        writer = csv.writer(out)
        writer.writerow(["street", "id", "x0", "z0", "x1", "z1", "radius", "n"])
        for way, start, axis, length, radius, count in routes():
            writer.writerow([names[way], way, *start, *(start + length * axis), radius, count])


def displays():
    for shop in json.loads((ROOT / "tools/paris_sentier_etals.json").read_text()):
        normal = np.array(shop["normal"])
        yield shop["at"] + normal * shop["depth"], normal
    for line in (ROOT / "src/storefront_data.inc").read_text().split("Front perth")[0].splitlines():
        if "Type::" in line:
            x, _, z, nx, _, nz = map(float, re.findall(r"([-0-9.]+)f", line.split("Type::")[0]))
            yield np.array([x, z]), np.array([nx, nz])


def windows(start, axis, length, points, normals):
    delta = points - start
    s = np.clip(delta @ axis, 0, length)
    offset = axis * s[:, None] - delta
    dist = np.linalg.norm(offset, axis=1)
    valid = (dist < 6.6) & (np.sum(offset * normals, axis=1) > 0.84 * dist)
    # Favour places near one of the three possible stops on each leg.
    score = np.min(abs(s[:, None] - length * np.array([0.27, 0.50, 0.73])), axis=1) + dist
    chosen = points[valid][np.argsort(score[valid])[:5]]
    return "{{" + ", ".join(f"{{{x:.4f}f, {z:.4f}f}}" for x, z in chosen) + "}}"


def survey(executable, samples):
    lines = io.StringIO()
    np.savetxt(lines, samples, fmt="%.5f")
    output = subprocess.run(
        [executable, "--survey"], input=lines.getvalue(), text=True, capture_output=True, check=True
    ).stdout
    return np.loadtxt(line[2:] for line in output.splitlines() if line.startswith("g "))


def simplify(stations, height):
    # Bound the interpolation error in all seven lanes including both turns.
    cuts = [0, len(stations) - 1]
    mm = np.rint(height * 1000).astype(int)
    while True:
        interp = np.column_stack([np.interp(stations, stations[cuts], h[cuts]) for h in mm.T])
        error = np.max(abs(interp - 1000 * height), axis=1)
        if error.max() <= 4:
            return [(stations[k], mm[k]) for k in cuts]
        cuts.append(int(np.argmax(error)))
        cuts.sort()


def generate(executable):
    strips, samples = [], []
    for way, start, axis, length, r, count in routes():
        stations = np.rint(
            np.linspace(-100 * r, 100 * (length + r), round(10 * (length + 2 * r)) + 1)
        ).astype(int)
        normal = np.array([-axis[1], axis[0]])
        points = (
            start + stations[:, None, None] * axis * 0.01 + np.linspace(-r, r, 7)[None, :, None] * normal
        )
        strips.append((way, start, axis, length, r, count, stations))
        samples.append(points.reshape(-1, 2))

    data = survey(executable, np.vstack(samples))
    fronts, normals = map(np.array, zip(*displays()))
    ways, grades = [], []
    for way, start, axis, length, r, count, stations in strips:
        n = len(stations) * 7
        batch, data = data[:n], data[n:]
        if not (batch[:, 4] > 0).all() or batch[:, 5:].any():
            raise ValueError(f"Unclear pedestrian lane on OSM way {way} at {start}")
        cuts = simplify(stations, batch[:, 2].reshape(-1, 7))
        targets = windows(start, axis, length, fronts, normals)
        ways.append(
            f"    way({{{start[0]:.5f}f, {start[1]:.5f}f}}, {{{axis[0]:.9f}f, {axis[1]:.9f}f}}, "
            f"{length:.2f}f, {r:.2f}f, {count}, {len(grades)}, {len(cuts)}, {targets}), // {way}"
        )
        for station, row in cuts:
            grades.append(f"    {{{station}, {{{', '.join(map(str, row))}}}}},")
    lines = [
        "// Generated by tools/paris_montorgueil_walks.py. OSM ways and shop anchors",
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
    (ROOT / "src/montorgueil_walks.inc").write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("test", type=Path, nargs="?")
    parser.add_argument("--csv", type=Path)
    args = parser.parse_args()
    if args.csv:
        write_csv(args.csv)
    if args.test:
        generate(args.test.resolve())
    elif not args.csv:
        parser.error("Provide the CPU walks test or --csv.")
