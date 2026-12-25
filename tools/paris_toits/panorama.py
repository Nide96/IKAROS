"""Low-detail, independent silhouettes for long-distance Paris views.

Uses the validated roof series and Lambert-93 footprints from the Paris
roof build. The output is digital scenery only. No near mesh is edited.
"""

import argparse
import csv
import gzip
import json
import math
import struct
from collections import Counter, defaultdict
from pathlib import Path

import mapbox_earcut as earcut
import numpy as np
import shapely as sh
from scipy.spatial import cKDTree

if __package__:
    from . import landmarks
    from .skyline import Grid, Roof, Survey, reduce_roof
else:
    import landmarks
    from skyline import Grid, Roof, Survey, reduce_roof

# File units: quarter metres from (3072, 0), decimetres in height.
POINT = struct.Struct("<hhhBBBB")
TILE = struct.Struct("<II")
ORIGIN = np.array([647900, 6862100])


def outline(record, tolerance):
    rings = record["geometry"]["coordinates"]
    if record["geometry"]["type"] != "Polygon" or not rings:
        raise ValueError("Emprise de bâtiment invalide")
    # Keep courtyards that are still resolvable in the far field.
    holes = [hole for hole in rings[1:] if sh.Polygon(hole).area > 9 * tolerance**2]
    base = sh.Polygon(rings[0], holes)
    poly = sh.simplify(base, tolerance)
    if not poly.is_valid or poly.area < 0.65 * base.area:
        poly = base
    if not poly.is_valid:
        return None
    poly = sh.set_precision(poly, 0.25)
    if poly.geom_type != "Polygon" or poly.is_empty or poly.area < 10:
        return None
    poly = sh.orient_polygons(poly, exterior_cw=True)
    loops = [poly.exterior, *poly.interiors]
    ends = np.cumsum([len(r.coords) - 1 for r in loops], dtype=np.uint32)
    points = np.vstack([np.asarray(r.coords)[:-1] for r in loops])
    return (points - ORIGIN) * (1, -1), ends


def coarse_roof(features, low, top):
    points, ends = features
    n = len(points)
    raised = False
    if n == 4 and top - low > 1.4:
        # Only infer a ridge for a nearly rectangular, elongated roof.
        edges = np.roll(points, -1, axis=0) - points
        lens = np.linalg.norm(edges, axis=1)
        if lens[1] > lens[0]:
            points = np.roll(points, -1, axis=0)
            edges = np.roll(edges, -1, axis=0)
            lens = np.roll(lens, -1)
        raised = (
            min(lens[0], lens[2]) > max(lens[1], lens[3]) * 1.27
            and min(lens) > 4
            and np.linalg.norm(edges[0] + edges[2]) < 0.2 * min(lens)
            and abs(edges[0] @ edges[1]) < 0.24 * lens[0] * lens[1]
        )
    eave = (
        top - min(3.8, 0.70 * (top - low), 0.3 * min(lens))
        if raised
        else top - min(1.7, 0.28 * (top - low))
    )
    heights = np.full(n, round(eave * 10.0) * 0.1)
    if raised:
        ridge = (points[[0, 1]] + points[[3, 2]]) * 0.5
        points = np.vstack((points, np.rint(4.0 * ridge) * 0.25))
        heights = np.append(heights, [round(top * 10.0) * 0.1] * 2)
        faces = np.array(
            [[0, 4, 1], [1, 4, 5], [1, 5, 2], [2, 5, 3], [3, 5, 4], [3, 4, 0]]
        )
    else:
        faces = earcut.triangulate_float64(points, ends)[::-1].reshape(-1, 3)
    return Roof(points, heights, faces)


def add(tile, ends, model, base, top, colour, tone):
    nodes, idx, tones = tile
    i0 = len(nodes)
    lift = min(255, math.ceil(top - base + 5))

    def vertex(xz, y):
        x, z = xz
        nodes.append(
            POINT.pack(
                round((x - 3072) * 4), round(z * 4), round(y * 10), *colour, lift
            )
        )
        tones.extend(tone)

    # Anchor walls below the sampled ground across sloping blocks.
    n = int(ends[-1])
    for p in model.xz[:n]:
        vertex(p, base - 4.5)
    for p, h in zip(model.xz, model.heights, strict=True):
        vertex(p, h)
    start = 0
    for end in map(int, ends):
        for i in range(start, end):
            a = i0 + i
            b = i0 + (i + 1 if i + 1 < end else start)
            idx.extend((a, a + n, b, b, a + n, b + n))
        start = end
    idx.extend((model.faces.ravel() + i0 + n).tolist())


# Coarse roofs no longer present in the close scene. Match by inventory key
# and check that each replacement actually survived the far reduction.
REBUILT = {
    "0_153092_0": (3887.99, -3170.91, 94.0),
    "0_153631_0": (3895.56, -3064.68, 59.0),
    "0_245181605_0": (3856.20, -3300.70, 108.0),
    "0_245181606_0": (3852.63, -3286.40, 118.0),
    "0_245180583_0": (3749.33, -3439.25, 103.4),
}


def covered(xyz, faces, x, z, top):
    # Long roof pitches can span several dozen metres without a vertex
    # above the old parcel centre. Check triangle interiors in XZ instead.
    a, b, c = xyz[faces].transpose(1, 0, 2)
    u, v = b - a, c - a
    det = u[:, 0] * v[:, 2] - v[:, 0] * u[:, 2]
    dx, dz = x - a[:, 0], z - a[:, 2]
    with np.errstate(divide="ignore", invalid="ignore"):
        s = (dx * v[:, 2] - dz * v[:, 0]) / det
        t = (dz * u[:, 0] - dx * u[:, 2]) / det
        hit = (det != 0) & (s >= 0) & (t >= 0) & (s + t <= 1)
        return np.any(hit & (a[:, 1] + s * u[:, 1] + t * v[:, 1] >= top))


def special(folder, terrain, report, replacements):
    for name, mesh in landmarks.districts(folder):
        body = landmarks.silhouette(mesh, terrain)
        if body is None:
            continue
        xyz, colour, faces = body
        if name.startswith("montmartre-"):
            for key in tuple(replacements):
                x, z, top = REBUILT[key]
                if covered(xyz, faces, x, z, top):
                    replacements.remove(key)
        # All parts of one landmark must rise together. Leave its highest
        # point below the river when the near mesh is in range.
        lift = math.ceil(xyz[:, 1].max()) + 6
        if not 1 <= lift <= 255:
            raise ValueError(f"{name}: hauteur hors limites")
        for indices, triangles in landmarks.split(xyz, faces):
            packed = [
                POINT.pack(
                    round((x - 3072) * 4), round(z * 4), round(y * 10), *rgb, lift
                )
                for (x, y, z), rgb in zip(xyz[indices], colour[indices], strict=True)
            ]
            yield packed, triangles.ravel().tolist(), bytes(2 * len(indices))
        report["districts"] += 1
        report["district_faces"] += len(faces)


def build(root, catalog, ground, output, folder=Path("assets/paris"), audit=None):
    with catalog.open(encoding="utf-8") as entries:
        sites = list(csv.DictReader(entries, delimiter=";"))
    if len(sites) != 200:
        raise ValueError("Registre incomplet")
    radius = np.array([int(p["rayon_m"]) for p in sites])
    tree = cKDTree([(float(p["x"]), float(p["z"])) for p in sites])
    terrain = np.fromfile(ground, "<i2").reshape(4096, 5120)
    tiles = defaultdict(lambda: ([], [], bytearray()))
    survey = Survey(root)
    benchmark = Grid(root / "source")
    report = Counter()
    seen = set()
    replacements = set()
    for path in sorted((root / "verified").glob("*.csv")):
        data = root / "source" / "footprints" / (path.stem + ".geojson")
        # A feature on the edge of a survey tile can have its centroid in
        # the neighbouring one. Match the inventory identifier exactly.
        buildings = {
            f["properties"]["key"]: f for f in json.loads(data.read_bytes())["features"]
        }
        with path.open() as src:
            rows = list(csv.DictReader(src))
        coords = np.array([(float(r["x"]), float(r["z"])) for r in rows])
        neighbours = tree.query_ball_point(coords, int(radius.max()) + 95)
        parcels = survey.tile(path.stem, rows)
        for r, (x, z), close, parcel in zip(
            rows, coords, neighbours, parcels, strict=True
        ):
            gaps = [
                math.hypot(x - tree.data[i, 0], z - tree.data[i, 1]) - radius[i]
                for i in close
            ]
            gap = min(gaps, default=math.inf)
            near = gap <= 45
            key = r["key"]
            if key in seen:
                raise ValueError("Emprise en double")
            seen.add(key)
            if key in REBUILT:
                cx, cz, _ = REBUILT[key]
                if math.hypot(x - cx, z - cz) >= 0.1:
                    raise ValueError(f"{key}: emprise parisienne déplacée")
                replacements.add(key)
                continue
            top, low, area = (float(r[k]) for k in ("top", "low", "area"))
            ix, iz = math.floor((x + 2048) / 2), math.floor((z + 4096) / 2)
            if not (0 <= ix < 5120 and 0 <= iz < 4096):
                continue
            base = int(terrain[iz, ix])
            if base == -32000:
                local = terrain[max(0, iz - 6) : iz + 7, max(0, ix - 6) : ix + 7]
                valid = local[local != -32000]
                if not valid.size:
                    continue
                base = float(np.median(valid))
            base *= 0.1
            if top < base + 4 or area < (
                42 if near else 135 if top - base >= 17 else 210
            ):
                continue
            shape = outline(buildings[key], 1.0 if near else 2.45)
            if shape is None:
                report["degenerate"] += 1
                continue
            p, ends = shape
            if np.any(np.abs(p - (x, z)) > 400):
                raise ValueError("Emprise incohérente " + key)
            tile = tiles[math.floor(x / 256), math.floor(z / 256)]
            colour, tone, photo, source = parcel
            model = coarse_roof(shape, max(low, base + 3.0), top)
            if gap <= 95 and low > base + 1 and top - low > 0.75:
                refined = reduce_roof(model, ends, source, area)
                if refined is not None and benchmark.measure(key, model, ends, refined):
                    model = refined
                    report["surveyed"] += 1
            add(tile, ends, model, base, top, colour, tone)
            report["buildings"] += 1
            report["photo"] += int(photo)
            report["near_sites"] += int(near)
    if len(seen) != 91124 or not tiles:
        raise ValueError("Série de toitures vérifiées incomplète")
    layers = [tiles[key] for key in sorted(tiles)]
    if replacements != REBUILT.keys():
        raise ValueError("Série incomplète à Montmartre")
    layers.extend(special(folder, terrain, report, replacements))
    if replacements:
        raise ValueError(f"Silhouettes manquantes à Montmartre {sorted(replacements)}")
    if not report["districts"] or not report["surveyed"]:
        raise ValueError("Archives des quartiers ou cellules LiDAR absentes")
    if (
        len(layers) > 1400
        or sum(len(a) for a, _, _ in layers) > 900000
        or sum(len(b) for _, b, _ in layers) > 3800000
    ):
        raise ValueError("Budget du panorama dépassé")
    with (
        output.open("wb") as file,
        gzip.GzipFile("", "wb", fileobj=file, mtime=0) as out,
    ):
        out.write(struct.pack("<4sI", b"IKB2", len(layers)))
        for vertices, ids, tones in layers:
            if (
                not 6 <= len(vertices) <= 4096
                or len(tones) != 2 * len(vertices)
                or len(ids) > 16384
                or not ids
                or len(ids) % 3
                or max(ids) >= len(vertices)
            ):
                raise ValueError("Tuile de fond invalide")
            out.write(TILE.pack(len(vertices), len(ids)))
            out.write(b"".join(vertices))
            out.write(tones)
            out.write(np.asarray(ids, "<u2").tobytes())
            report["vertices"] += len(vertices)
            report["triangles"] += len(ids) // 3
    report["tiles"] = len(layers)
    if audit:
        benchmark.write(audit)
    print(dict(report))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ground", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--root", type=Path, default=Path(".work/toits-paris"))
    parser.add_argument("--catalog", type=Path, default=Path("tools/paris-200.csv"))
    parser.add_argument("--districts", type=Path, default=Path("assets/paris"))
    parser.add_argument(
        "--audit", type=Path, help="CSV des écarts sur les cellules LiDAR"
    )
    args = parser.parse_args()
    build(args.root, args.catalog, args.ground, args.output, args.districts, args.audit)
