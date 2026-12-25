"""Bake and check the spatial half of the 2 CV tour, without a graphics context.

The compact IGN extract is in travel order. This step deliberately does not
write the game archive. A separate timetable solver checks moving traffic.
"""

import argparse
import itertools
import json
import subprocess
import tempfile
from pathlib import Path

import numpy as np
import paris_traffic as roads
import traffic_controls as controls
from scipy import ndimage, spatial

SOURCE = Path(__file__).with_suffix(".json")
START = (3334.94, -732.58)  # avenue de l'Opéra, upstream of rue de Rohan
SPACING = 0.5
SUBDIVISIONS = 4
WHEELBASE = 2.40
TRACK = 1.26


def length(vectors):
    return np.linalg.norm(vectors, axis=-1)


def perpendicular(vectors):
    return np.column_stack((-vectors[:, 1], vectors[:, 0]))


def select(check_ign=False):
    """Match the selected, directed links by endpoint, never by file order."""
    data = json.loads(SOURCE.read_text(encoding="utf-8"))
    if data["crs"] != "EPSG:2154":
        raise ValueError("Expected Lambert-93 road data")
    path = []
    for name, width, split, survey in data["segments"]:
        points = (np.asarray(survey, dtype=float) - roads.ORIGIN) * (1, -1)
        if not np.isfinite(points).all() or len(points) < 2:
            raise ValueError(f"Invalid road coordinates on {name}")
        path.append(roads.Edge(points, width, split, False, name, False))
    for a, b in itertools.pairwise(path + path[:1]):
        if not np.array_equal(a.p[-1], b.p[0]):
            raise ValueError(f"Gap between {a.name} and {b.name}")
    if not check_ign:
        return path
    chosen = {(e.a, e.b): e for e in path}
    for edge in roads.survey():
        key = edge.a, edge.b
        e = chosen.get(key)
        if e is not None and (
            (edge.name, edge.width, edge.two_way) == (e.name, e.width, e.two_way)
            and np.array_equal(edge.p, e.p)
        ):
            del chosen[key]
    if chosen:
        raise ValueError(f"Missing or changed IGN links: {list(chosen)[:3]}")
    return path


def centerline(path):
    # Filter by distance, not by the number of vertices in the source.
    # Both filters wrap around the end of the circuit.
    points = roads.resample(roads.lane_points(path), 0.40)
    points = ndimage.gaussian_filter1d(points, 7.8 / 0.40, axis=0, mode="wrap")
    points = roads.resample(roads.resample(points, 0.40), SPACING)
    start = length(points - START).argmin()
    return np.roll(points, -start, axis=0)


def sample(points, stations):
    """Periodic cubic Hermite, with the tangents used by deuche::Tour."""
    left = np.floor(stations).astype(int)
    f = (stations - left)[:, None]
    a, b, c, d = (points[(left + k) % len(points)] for k in (-1, 0, 1, 2))
    chord = c - b
    u, v = 0.5 * (chord - (b - a)), 0.5 * (d - c - chord)
    return b + f * (chord - (1 - f) * (u + f * (v - u)))


def nearby(a, b, radius):
    pairs = spatial.cKDTree(a).sparse_distance_matrix(
        spatial.cKDTree(b), radius, output_type="ndarray"
    )
    return pairs["i"], pairs["j"]


def projection(v, axis):
    return np.abs(np.sum(v * axis, axis=1))


def static_traffic(xz, axes):
    # Test all neighbours in range, including the second car or sign
    # at a close junction. Use the same padding as traffic_clearance.cpp.
    net = controls.Network("paris")
    _, _, parked = controls.load(net.path / "traffic.ikt")
    centers = parked[:, [0, 2]]
    i, j = nearby(xz, centers, 6.0)
    delta = xz[i] - centers[j]
    a, b = axes[i], parked[j][:, [3, 5]]
    c, s = projection(a, b), projection(a, perpendicular(b))
    longitudinal = 2.34 * (1 + c) + 1.08 * s
    lateral = 1.08 * (1 + c) + 2.34 * s
    overlap = (
        (projection(delta, a) < longitudinal)
        & (projection(delta, b) < longitudinal)
        & (projection(delta, perpendicular(a)) < lateral)
        & (projection(delta, perpendicular(b)) < lateral)
    )
    if overlap.any():
        raise ValueError(f"Parked vehicle near pose {i[overlap][0]}")

    with (net.path / "junctions.ikj").open() as f:
        magic, count, total = f.readline().split()
        if magic != "IKJ1" or int(count) != len(net.routes):
            raise ValueError("Roads and junctions do not match")
        signs = []
        for _ in range(int(total)):
            rule, r1, stop1, k1, r2, stop2, k2 = map(int, f.readline().split()[:7])
            signs.append(net.post((r1, stop1, k1)))
            if rule != 1 and r2 != controls.NONE[0]:
                signs.append(net.post((r2, stop2, k2)))
    posts = np.asarray(signs)
    i, j = nearby(xz, posts, 3.2)
    delta = xz[i] - posts[j]
    hit = (projection(delta, axes[i]) < 2.80) & (
        projection(delta, perpendicular(axes[i])) < 1.46
    )
    if hit.any():
        raise ValueError(f"Road sign near pose {i[hit][0]}")
    print(f"Clear of {len(parked)} parked vehicles and {len(posts)} signs")


def validate(points, probe):
    # Re-read the precision of the CSV and the packed float triplets.
    path = points.round(6).astype("<f4").astype(float)
    stations = np.arange(len(path) * SUBDIVISIONS) / SUBDIVISIONS
    middle = sample(path, stations)
    offset = 0.5 * WHEELBASE / SPACING
    front = sample(path, stations + offset)
    rear = sample(path, stations - offset)
    xz = middle[:, [0, 2]]
    axes = (front - rear)[:, [0, 2]]
    span = length(axes)
    grade = (front[:, 1] - rear[:, 1]) / span
    axes /= span[:, None]
    static_traffic(xz, axes)

    # Cover the full length plus a margin, including corners. Each sample
    # queries the terrain and rejects objects within the probe's 1.10 m box.
    cuts = np.linspace(-2.28, 2.28, 13)
    tests = xz[:, None, :] + cuts[None, :, None] * axes[:, None, :]
    heights = roads.measure(probe, tests.reshape(-1, 2)).reshape(
        len(path) * SUBDIVISIONS, -1
    )
    if not np.isfinite(heights).all():
        raise ValueError(
            f"Static obstacle near pose {np.where(~np.isfinite(heights))[0][0]}"
        )
    error = np.max(np.abs(middle[:, 1] - 0.8 - heights[:, len(cuts) // 2]))
    if error > 0.085:
        raise ValueError(f"Ground mismatch {error:.4f} m")
    print(f"{len(xz)} poses, {heights.size} clear probes, ground error {error:.4f} m")

    # The chassis pitches between the two axle centres. Terrain can slope
    # sideways as well. Report that residual separately from the path height.
    axles = np.array([1, 1, -1, -1]) * WHEELBASE * 0.5
    wheels = np.array([1, -1, 1, -1]) * TRACK * 0.5
    xz_wheels = (
        xz[:, None, :]
        + axes[:, None, :] * axles[None, :, None]
        + perpendicular(axes)[:, None, :] * wheels[None, :, None]
    )
    floor = roads.measure(probe, xz_wheels.reshape(-1, 2)).reshape(-1, 4)
    if not np.isfinite(floor).all():
        raise ValueError("Obstacle or missing floor at tyre contact")
    # Tour::pose lowers the pivot 13 mm before applying the 470 mm hub
    # offset and 317 mm tyre. worldPosition() applies grade to local z.
    hub_plane = 0.5 * (front[:, 1] + rear[:, 1]) - 0.013
    predicted = hub_plane[:, None] - 0.470 - 0.317 + grade[:, None] * axles[None, :]
    errors = abs(floor - predicted)
    p95, p99, peak = np.percentile(errors, [95, 99, 100])
    if peak > 0.10:
        raise ValueError(f"Tyre gap exceeds 10 cm: {peak:.4f} m")
    print(
        f"{floor.size} tyre heights, P95/P99/max error {p95:.4f}/{p99:.4f}/{peak:.4f} m"
    )


def bake(probe, output, check_ign=False):
    xz = centerline(select(check_ign))
    y = roads.measure(probe, xz)
    if not np.isfinite(y).all():
        raise ValueError("No unobstructed surface under route")
    points = np.column_stack((xz[:, 0], y + 0.8, xz[:, 1]))
    validate(points, probe)
    np.savetxt(output, points, delimiter=",", fmt="%.6f")
    total = length(np.roll(xz, -1, axis=0) - xz).sum()
    print(f"{output}: {len(points)} positions, {total:.3f} m")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", type=Path, help="Precompiled paris_traffic_probe")
    parser.add_argument(
        "--check-ign", action="store_true", help="Also compare the full IGN road cache"
    )
    parser.add_argument(
        "--output", type=Path, required=True, help="Output CSV for the schedule solver"
    )
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        probe = args.probe or Path(work) / "probe"
        if args.probe is None:
            subprocess.run(
                [
                    "c++",
                    "-std=c++20",
                    "-O3",
                    "-I",
                    roads.ROOT / "src",
                    roads.ROOT / "tools/paris_traffic_probe.cpp",
                    "-lz",
                    "-pthread",
                    "-o",
                    probe,
                ],
                check=True,
            )
        bake(probe.resolve(), args.output, args.check_ign)


if __name__ == "__main__":
    main()
