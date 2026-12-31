"""Refit the existing Paris roof pipeline to the northern Lambert 93 strip."""

import csv
import math
from collections import Counter, defaultdict
from types import SimpleNamespace
from unittest.mock import patch as bind

import numpy as np
import shapely as s
from paris_essences import MODELS
from paris_est68 import houses
from paris_faubourg import emit
from paris_pack import projection
from scipy import ndimage as ndi
from scipy.spatial import cKDTree


def buildings(folder, patch, heights, roof, overlap):
    surface = SimpleNamespace(sample=heights, roof=roof, top=-4864, water=s.Polygon())
    with bind.multiple(
        houses,
        WEST=1536,
        EAST=6144,
        ZONES=((-4864, -4096),),
        old_buildings=lambda _: (overlap, {}),
    ):
        return houses.build_houses(folder, patch, (), [surface])


def inventory(file):
    with file.open(encoding="utf-8-sig") as f:
        rows = []
        for row in csv.DictReader(f, delimiter=";"):
            if not row["geo_point_2d"]:
                continue
            lat, lon = map(float, row["geo_point_2d"].split(","))
            if 48.88 < lat < 48.92 and 2.296 < lon < 2.402:
                rows.append((lon, lat, row))
    east, north = projection.transform(*np.array([a[:2] for a in rows]).T)
    for x, z, (_, _, row) in zip(east - 647900, 6862100 - north, rows):
        yield x, z, float(row["hauteurenm"] or 0), MODELS.get(row["genre"])


def lidar(canopy):
    h = ndi.gaussian_filter(np.where((canopy > 3.5) & (canopy < 31), canopy, 0), 1.55)
    for i, j in np.argwhere((h > 5) & (h == ndi.maximum_filter(h, 11))):
        yield 1536 + j + 0.5, i - 4864 + 0.5, min(26, h[i, j] * 1.18), None


def forest(patch, file, canopy, query, prior, occupied, roads, wells):
    old = cKDTree(np.array(prior).reshape(-1, 2))
    walls = s.STRtree(occupied)
    planted = defaultdict(list)
    groups = defaultdict(list)
    rng = np.random.default_rng(1805)
    stats = Counter()
    for source, sites in [("inventory", inventory(file)), ("lidar", lidar(canopy))]:
        for x, z, h, model in sites:
            if not (1536 < x < 6144 and -4864 < z < -4096):
                continue
            x, z = map(float, np.float32([x, z]))
            point = s.Point(x, z)
            if roads.asphalt.covers(point) or wells.intersects(point):
                continue
            measured = source == "inventory"
            r = 1.84 if measured else 6.7
            if old.query_ball_point((x, z), r):
                continue
            k, l = int(x // 8), int(z // 8)
            if any(
                (u - x) ** 2 + (v - z) ** 2 < r * r
                for a in range(k - 1, k + 2)
                for b in range(l - 1, l + 2)
                for u, v in planted.get((a, b), ())
            ):
                continue
            y = query.height(x, z)
            if y < 1:
                continue
            if not 2.5 <= h <= 30:
                i, j = int(z + 4864), int(x - 1536)
                values = canopy[max(0, i - 2) : i + 3, max(0, j - 2) : j + 3]
                values = values[(values > 3) & (values < 28)]
                h = np.quantile(values, 0.88) if len(values) else 5.2
            clearance = max(1.0, h * 0.125) if measured else max(2.2, h * 0.2)
            if len(walls.query(point, predicate="dwithin", distance=clearance)):
                continue
            planted[k, l].append((x, z))
            groups[int(x // 128), int(z // 128)].append(
                [
                    x,
                    y - 0.26,
                    z,
                    h * 0.098,
                    rng.uniform(0, math.tau),
                    *rng.uniform(0.88, 1.10, 3),
                    model or int(rng.integers(5, 8)),
                ]
            )
            stats[source] += 1
    for key in sorted(groups):
        emit(patch, 3, np.array(groups[key], "<f4"))
    print("Tree blocks", len(groups), stats, flush=True)
    return np.array([row[:3] for group in groups.values() for row in group])
