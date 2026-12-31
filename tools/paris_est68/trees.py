"""Plant trees from the Paris inventory. Fill isolated canopy maxima with IGN class 5."""

import csv
import math
import zlib
from collections import Counter, defaultdict

import numpy as np
import shapely as s
from paris_architecture import VERTEX
from paris_essences import MODELS
from paris_est68.existing import BANDS, EAST, WEST, ZONES
from paris_faubourg import emit
from paris_pack import projection
from scipy import ndimage as ndi
from scipy.spatial import cKDTree


class GroundQuery:
    def __init__(self, triangles):
        self.by_cell = {}
        for q in triangles:
            p = q["p"].astype(float)
            x, z = np.floor(
                (p.min(axis=(0, 1)) + p.max(axis=(0, 1)))[::2] / 256
            ).astype(int)
            a, b, c = p.transpose(1, 0, 2)
            v = b - a
            w = c - a
            det = v[:, 0] * w[:, 2] - w[:, 0] * v[:, 2]
            self.by_cell[x, z] = (a, v, w, det)

    def height(self, x, z):
        cell = self.by_cell.get((math.floor(x / 128), math.floor(z / 128)))
        if cell is None:
            return -3.0
        a, v, w, det = cell
        i = x - a[:, 0]
        j = z - a[:, 2]
        t = (i * w[:, 2] - w[:, 0] * j) / det
        u = (v[:, 0] * j - i * v[:, 2]) / det
        found = np.flatnonzero((t >= -1.0e-7) & (u >= -1.0e-7) & (t + u <= 1.0000001))
        if not len(found):
            return -3.0
        k = found[0]
        return a[k, 1] + t[k] * v[k, 1] + u[k] * w[k, 1]


def municipal(data):
    with (data / "les-arbres.csv").open(encoding="utf-8-sig") as file:
        candidates = []
        for r in csv.DictReader(file, delimiter=";"):
            if not r["geo_point_2d"]:
                continue
            lat, lon = map(float, r["geo_point_2d"].split(","))
            if 2.36 < lon < 2.42 and 48.829 < lat < 48.887:
                candidates.append((lon, lat, r))
    east, north = projection.transform(*np.array([a[:2] for a in candidates]).T)
    for x, z, (_, _, row) in zip(east - 647900, 6862100 - north, candidates):
        if not WEST < x < EAST or not any(a < z < b for a, b in ZONES):
            continue
        yield x, z, float(row["hauteurenm"] or 0), MODELS.get(row["genre"])


def from_lidar(ground):
    for surface in ground:
        height = surface.plants - surface.h
        h = ndi.gaussian_filter(
            np.where((height > 3.5) & (height < 31), height, 0), 1.55
        )
        mask = (h > 5.0) & (ndi.maximum_filter(h, 11) == h)
        for i, j in zip(*np.where(mask)):
            x = WEST + j + 0.5
            z = surface.top + i + 0.5
            if WEST < x < EAST - 1 and surface.top < z < surface.bottom - 1:
                yield x, z, float(min(26, h[i, j] * 1.18)), None


def build_trees(data, patch, rows, ground, occupied):
    query = GroundQuery(
        [
            np.frombuffer(zlib.decompress(p[3]), VERTEX).reshape(-1, 3)
            for p in list(patch.records.values())[: len(BANDS)]
        ]
    )
    before = np.vstack([q[:, ::2][:, :2] for i, k, b, q, src in rows if k == 3])
    prior = cKDTree(before)
    houses = s.STRtree(occupied)
    stats = Counter()
    groups = defaultdict(list)
    planted = defaultdict(list)
    rng = np.random.default_rng(68011)
    for kind, sites in [("inventory", municipal(data)), ("lidar", from_lidar(ground))]:
        for x, z, h, model in sites:
            x, z = map(float, np.float32([x, z]))
            point = s.Point(x, z)
            if not WEST < x < EAST or not any(a < z < b for a, b in ZONES):
                continue
            surface = ground[int(z > 0)]
            if surface.water.covers(point):
                continue
            measured = kind == "inventory"
            r = 1.6 if measured else 6.7
            if prior.query_ball_point((x, z), r):
                continue
            k = int(x // 8)
            l = int(z // 8)
            if any(
                (u - x) ** 2 + (v - z) ** 2 < r * r
                for a in range(k - 1, k + 2)
                for b in range(l - 1, l + 2)
                for u, v in planted.get((a, b), ())
            ):
                continue
            h0 = query.height(x, z)
            if h0 < 1:
                continue
            if not 2.5 <= h <= 32:
                i, j = surface.index(x, z)
                local = (
                    surface.plants[max(0, i - 2) : i + 3, max(0, j - 2) : j + 3] - h0
                )
                valid = local[(local > 2.5) & (local <= 29)]
                h = np.quantile(valid, 0.88) if len(valid) else 5.2
            distance = max(0.82, h * 0.09) if measured else max(2.2, h * 0.19)
            if len(houses.query(point, predicate="dwithin", distance=distance)):
                continue
            planted[k, l].append((x, z))
            groups[int(x // 128), int(z // 128)].append(
                [
                    x,
                    h0 - 0.26,
                    z,
                    h * 0.098,
                    rng.uniform(0, math.tau),
                    *rng.uniform(0.88, 1.10, 3),
                    model or int(rng.integers(5, 8)),
                ]
            )
            stats[kind] += 1
    for key in sorted(groups):
        emit(patch, 3, np.array(groups[key], "<f4"))
    print("Tree blocks", len(groups), "sources", stats, flush=True)
