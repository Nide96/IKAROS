"""Rebuild the Rivoli survey with the external Roofer 1.0.0 CLI (offline at play time)."""

import argparse
import gzip
import hashlib
import json
import os
import shutil
import subprocess
from collections import Counter
from pathlib import Path

import mapbox_earcut
import numpy as np
import shapely as sh
from paris_fetch import DATA, ROOT, E, N, fetch
from shapely.geometry import mapping, shape

ARCHIVE = ROOT / "assets/paris/roofs.json.gz"

# IGN, flight 22LHDKE, 3 March 2023, published 6 June 2025.
BASE = "https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/"
TILES = {
    "0650_6863": "979c5aeec48dca1b1782cf475d6c91e76369992ae27105530425d7e707d0e0dd",
    "0650_6864": "1826795b852b5b4430f5b5ea617b848999036b70b7a504e4b43fd8a5b083ea11",
    "0651_6863": "d6deddeea7bd065cdefb51bc77e44544884fa3abc60f151f73e4c5a16261260d",
    "0651_6864": "4060bcd8838f80bf581e1af60a4f4cc2893fcece85fa8b4dea76f9c99cdc24ee",
    "0652_6863": "bf4979640dd36f2cfcab89d81955326dcb23e5dc87c67c3eb6845ad4a198b3e1",
}


def footprints():
    from paris_pack import vec

    for geom, props in vec("batiment"):
        if props["etat_de_l_objet"] != "En service" or props["construction_legere"]:
            continue
        for part, g in enumerate(sh.get_parts(geom)):
            # Only take whole polygons within the five tiles. The western four
            # cover the Louvre and the eastern extension follows Rivoli.
            west, north, east, south = g.bounds
            if not (
                west > 2225
                and east < 4510
                and north > -1800
                and south < 65
                and (east < 4090 or north > -890)
            ):
                continue
            if g.geom_type != "Polygon" or not 31 <= g.area <= 12500 or not g.is_valid:
                continue
            poly = sh.transform(
                g.simplify(0.33), lambda p: np.round(p * [1, -1] + [E, N], 3)
            )
            yield {
                "type": "Feature",
                "properties": {"key": f"{props['cleabs']}_{part}"},
                "geometry": mapping(poly),
            }


def reconstruct(binary, work):
    work.mkdir(parents=True, exist_ok=True)
    source = work / "footprints.geojson"
    items = list(footprints())
    if not items:
        raise ValueError("Missing BD TOPO polygons. Run tools/paris_fetch.py first.")
    source.write_text(
        json.dumps(
            {
                "type": "FeatureCollection",
                "crs": {"type": "name", "properties": {"name": "EPSG:2154"}},
                "features": items,
            }
        )
    )
    tiles = []
    for tile, digest in TILES.items():
        name = f"LHD_FXX_{tile}_PTS_LAMB93_IGN69.copc.laz"
        tiles.append(
            fetch(
                work / name,
                BASE + name,
                {},
                lambda b, d=digest: hashlib.sha256(b).hexdigest() == d,
            )
        )
    share = binary.parents[1] / "share"
    env = os.environ.copy()
    for var, name in (("PROJ_DATA", "proj"), ("GDAL_DATA", "gdal")):
        if (share / name).is_dir():
            env[var] = str(share / name)
    target = work / "city"
    # Keep the outline including courtyard rings, as used for arcade collisions.
    subprocess.run(
        [
            binary,
            "--id-attribute",
            "key",
            "--no-clip-terrain",
            "--no-simplify",
            "--lod22",
            "-j",
            "10",
            *tiles,
            source,
            target,
        ],
        env=env,
        cwd=work,
        check=True,
    )
    files = list(target.glob("*.city.jsonl"))
    if len(files) != 1:
        raise ValueError(f"{target}: expected one untiled CityJSON sequence")
    return source, files[0]


def signature(p):
    """Reject stale BD TOPO polygons, including changes in wall order."""
    return hashlib.sha256(np.rint(p * 1000).astype("<i4").tobytes()).hexdigest()[:20]


def triangulate(points, rings, vertical):
    indices = np.concatenate(rings)
    ends = np.cumsum([len(r) for r in rings], dtype=np.uint32)
    axes = [0, 2]
    if vertical:
        # A step between two roof planes is vertical. Project it on the
        # dominant horizontal axis and elevation, not on the street plane.
        span = np.ptp(points[indices], axis=0)
        axes = [0 if span[0] > span[2] else 2, 1]
    xy = points[indices][:, axes]
    return indices[mapbox_earcut.triangulate_float64(xy, ends)].reshape(-1, 3)


def convert(feature, transform, g, rejected, *, max_rmse=4, edge_tolerance=0.012):
    """Preserve the Rivoli limits unless a second surface check is available."""
    objects = feature["CityObjects"]
    building = objects[feature["id"]]
    attr = building["attributes"]
    if (
        attr["rf_extrusion_mode"] != "standard"
        or not attr["rf_success"]
        or len(building.get("children", [])) != 1
    ):
        rejected["no model"] += 1
        return
    if (
        attr["rf_nodata_frac"] > 0.4
        or attr["rf_pt_density"] < 5
        or attr["rf_rmse_lod22"] is None
        or attr["rf_rmse_lod22"] > max_rmse
    ):
        rejected["low confidence"] += 1
        return
    model = objects[building["children"][0]]["geometry"][0]
    if (
        model["type"] != "Solid"
        or model["lod"] != "2.2"
        or len(model["boundaries"]) != 1
    ):
        raise ValueError("Unexpected Roofer output")
    # Local east, IGN69 altitude, south. Remove the river datum only in the packer.
    raw = np.array(feature["vertices"]) * transform["scale"] + transform["translate"]
    points = (raw[:, [0, 2, 1]] - [E, 0, N]) * [1, 1, -1]
    sem = model["semantics"]
    covers, steps, walls = [], [], []
    for kind, rings in zip(sem["values"][0], model["boundaries"][0], strict=True):
        surface = sem["surfaces"][kind]
        if surface["type"] == "GroundSurface":
            ground = set(np.concatenate(rings))
        elif surface["type"] == "RoofSurface":
            covers.append(triangulate(points, rings, False))
        elif surface["on_footprint_edge"]:
            walls.append(rings[0])
        else:
            steps.append(triangulate(points, rings, True))
    if not covers or not walls:
        rejected["missing faces"] += 1
        return

    # Each outer wall is a vertical strip, sometimes with extra vertices
    # where a neighbouring plane steps down. Keep both top corners. A single
    # cornice for the whole lot would flatten the low wings around courtyards.
    ends = []
    for wall in walls:
        top = {}
        for i in wall:
            if i not in ground:
                pos = (points[i, 0], points[i, 2])
                if pos not in top or points[i, 1] > points[top[pos], 1]:
                    top[pos] = i
        if len(top) != 2:
            rejected["non-linear wall"] += 1
            return
        ends.append(list(top.values()))

    # Match each strip to a single BD TOPO edge (including interior rings).
    rings = [np.asarray(r.coords)[:-1] for r in (g.exterior, *g.interiors)]
    p = np.vstack(rings)
    axis = np.vstack([np.roll(r, -1, axis=0) - r for r in rings])
    length = np.linalg.norm(axis, axis=1)
    q = points[ends][:, :, [0, 2]]
    delta = q[:, :, None, :] - p
    t = np.clip((delta * axis).sum(-1) / (length * length), 0, 1)
    err = np.linalg.norm(delta - t[..., None] * axis, axis=-1).max(axis=1)
    edges = err.argmin(axis=1)
    intervals = np.sort(t[np.arange(len(ends)), :, edges], axis=1)
    # Check every edge is fully covered, with no gaps or duplicate strips.
    order = np.lexsort((intervals[:, 0], edges))
    left, right = intervals[order].T
    change = np.r_[True, np.diff(edges[order]) != 0]
    gaps = left - np.where(change, 0, np.roll(right, 1))
    if (
        err.min(axis=1).max() > edge_tolerance
        or change.sum() != len(p)
        or np.max(np.abs(gaps) * length[edges[order]]) > edge_tolerance
        or np.max(((1 - right) * length[edges[order]])[np.roll(change, -1)]) > edge_tolerance
    ):
        rejected["outline"] += 1
        return

    cover = np.vstack(covers)
    projected = sh.polygons(points[cover][:, :, [0, 2]])
    union = sh.union_all(projected)
    # Prevent sealed courtyards, missing pitches and overlapping top faces.
    if (
        g.symmetric_difference(union).area > g.length * 0.005
        or sh.area(projected).sum() - union.area > 0.02
    ):
        rejected["coverage"] += 1
        return
    return {
        "outline": signature(p),
        "xyz": np.rint(points * 1000).astype(int).tolist(),
        "roof": cover.tolist(),
        "pitches": [len(face) for face in covers if len(face)],
        "steps": np.vstack(steps).tolist() if steps else [],
        "risers": [len(face) for face in steps if len(face)],
        "eaves": np.column_stack((edges, ends)).tolist(),
    }


def bake(source, city):
    footprints = json.loads(source.read_bytes())["features"]
    polygons = {item["properties"]["key"]: item["geometry"] for item in footprints}
    accepted, rejected = {}, Counter()
    with city.open() as stream:
        header = json.loads(next(stream))
        if not header["metadata"]["referenceSystem"].endswith("/2154"):
            raise ValueError("Expected Lambert-93")
        for line in stream:
            feature = json.loads(line)
            key = feature["id"]
            poly = shape(polygons.pop(key))
            g = sh.transform(poly, lambda p: (p - [E, N]) * [1, -1])
            output = convert(feature, header["transform"], g, rejected)
            if output:
                accepted[key] = output
    print("Rivoli roofs", len(accepted), "excluded", dict(rejected))
    if polygons or not accepted:
        raise ValueError("Incomplete Roofer survey")
    tmp = ARCHIVE.with_suffix(".tmp")
    with gzip.GzipFile(tmp, "wb", mtime=0) as f:
        f.write(json.dumps(accepted, separators=(",", ":"), sort_keys=True).encode())
    tmp.replace(ARCHIVE)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--roofer", default="roofer", help="Path to Roofer 1.0.0")
    args = cli.parse_args()
    binary = shutil.which(args.roofer)
    if not binary:
        cli.error("Use --roofer /path/to/roofer")
    bake(*reconstruct(Path(binary).resolve(), DATA / "lidar"))
