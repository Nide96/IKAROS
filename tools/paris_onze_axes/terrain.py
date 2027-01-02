"""Existing walls, roads and obstacles. All checks use metres in the packed game frame."""

import csv
import re
import struct
import zlib
from pathlib import Path

import numpy as np
import shapely as s
from fronts import roads
from paris_architecture import VERTEX
from paris_est68.trees import GroundQuery

# Handled by other overlays, or already occupied by landmark geometry.
EXCLUDE = [
    (6620, -72, 76),
    (6576, -153, 63),
    (6998, 295, 47),
    (5698, -677, 52),
    (5948, -646, 47),
    (6289.8, -421.83, 65),
    (6171, -1323, 53),
    (6680, 499, 52),
    (5488, -1109, 116),
    (5840, 446, 109),
    (7725, 995, 186),
]
DISTRICT = s.from_wkt(Path(__file__).with_name("district.wkt").read_text())
BOUND = DISTRICT.difference(
    s.union_all([s.Point(x, z).buffer(r) for x, z, r in EXCLUDE])
)
s.prepare(BOUND)


def within(p):
    return s.contains_xy(BOUND, *p)


def old_items(file):
    text = (Path("src") / file).read_text().split("perth")[0]
    return np.array(
        [
            list(map(float, r))
            for r in re.findall(r"\{\{([-0-9.]+)f,([-0-9.]+)f,([-0-9.]+)f\}", text)
        ]
    )[:, ::2]


def cars(root):
    paths = []
    with (root / "metro.iks").open("rb") as f:
        _, _, n, atlas = struct.unpack("<4sIII", f.read(16))
        f.seek(atlas, 1)
        for _ in range(3):
            f.seek(struct.unpack("<I", f.read(4))[0] * VERTEX.itemsize, 1)
        for _ in range(n):
            x, _y, z, dx, _dy, dz, a, p, speed = struct.unpack("<9f", f.read(36))
            f.seek(288 * VERTEX.itemsize, 1)
            if speed > 0:
                paths.append(
                    s.LineString([(x + (t - a) * dx, z + (t - a) * dz) for t in (0, p)])
                )
    return s.STRtree(paths)


def mask(root):
    # Read the game's IGN road field, signed distance to the kerb.
    sheet = np.zeros((3072, 2816), np.uint8)
    for name, pairs in [
        ("streets", [(x, z) for z in range(32) for x in range(32)]),
        ("faubourg", [(x, z) for z in range(12, 24) for x in range(32, 40)]),
        (
            "belleville",
            [
                (x, z)
                for z in range(7, 25)
                for x in range(32, 42)
                if not (x < 40 and 12 <= z < 24)
            ],
        ),
    ]:
        with (root / (name + ".iks")).open("rb") as f:
            assert f.read(3) == b"IKR"
            f.read(1)
            for (x, z), n in zip(
                pairs, struct.unpack(f"<{len(pairs)}I", f.read(4 * len(pairs)))
            ):
                i, j = (x - 29) * 256, (z - 9) * 256
                if 0 <= i < sheet.shape[1] and 0 <= j < sheet.shape[0]:
                    sheet[j : j + 256, i : i + 256] = np.frombuffer(
                        zlib.decompress(f.read(n)), np.uint8
                    ).reshape(256, 256, 4)[:, :, 0]
                else:
                    f.seek(n, 1)
    return (sheet.astype(float) - 64) / 16


def reload_ground(folder):
    g = GroundQuery([])
    with np.load(folder / "ground.npz") as data:
        for key in data.files:
            q = data[key]
            g.by_cell[tuple(map(int, key.split("_")))] = (
                q[:, :3].copy(),
                q[:, 3:6].copy(),
                q[:, 6:9].copy(),
                q[:, 9].copy(),
            )
    return g


class Site:
    def __init__(self, root, folder):
        self.ways, self.entries, self.crossings = roads(folder)
        self.roads = s.STRtree([w[0] for w in self.ways])
        self.ground = reload_ground(folder)
        self.kerb = mask(root)
        self.walls = s.STRtree(s.linestrings(np.load(folder / "walls.npy")))
        self.trees = s.STRtree(s.points(np.load(folder / "trees.npy")[:, ::2]))
        # Rebuild against the original reservations even after the generic
        # panels have been retired in favour of the rue de Lappe fronts.
        reserved = old_items("storefront_data.inc")
        lappe = [(6009.371647, 356.538269), (6012.212400, 351.316790),
                 (6035.237684, 368.679127), (6095.111570, 411.116811)]
        self.prior = s.STRtree(s.points(np.vstack((reserved, lappe))))
        self.items = s.STRtree(s.points(old_items("furniture_data.inc")))
        self.traffic = cars(root)
        self.faces = []
        with (folder / "faces.csv").open() as fp:
            for row in csv.DictReader(fp):
                r = {k: float(v) if k != "nom" else v for k, v in row.items()}
                a, b = np.array([r["x0"], r["z0"]]), np.array([r["x1"], r["z1"]])
                if not within((a + b) * 0.5):
                    continue
                axis = (b - a) / np.linalg.norm(b - a)
                self.faces.append((a, b, axis, np.array([r["nx"], r["nz"]]), r))
        self.frontage = s.STRtree([s.LineString([a, b]) for a, b, *_ in self.faces])

    def distance(self, p):
        x, z = np.moveaxis(np.asarray(p), -1, 0)
        x, z = x - 5376.5, z + 1791.5
        i, j = x.astype(int), z.astype(int)
        x, z = x - i, z - j
        f = self.kerb
        return (1 - z) * ((1 - x) * f[j, i] + x * f[j, i + 1]) + z * (
            (1 - x) * f[j + 1, i] + x * f[j + 1, i + 1]
        )

    def near(self, tree, shape, r):
        return len(tree.query(shape, predicate="dwithin", distance=r)) > 0

    def occupied(self, shape, front=False):
        return (
            self.near(self.walls, shape, 0.01 if front else 0.32)
            or self.near(self.traffic, shape, 1.35)
            or self.near(self.trees, shape, 0.50)
            or self.near(self.prior, shape, 2.77)
            or self.near(self.items, shape, 0.82)
        )

    def road(self, p):
        a = s.Point(p)
        k = self.roads.nearest(a)
        line, n, typ, lanes, _oid = self.ways[k]
        station = line.project(a)
        at = lambda q: np.asarray(
            line.interpolate(max(0, min(q, line.length))).coords[0]
        )
        t = at(station + 2) - at(station - 2)
        t /= max(0.001, np.linalg.norm(t))
        return at(station), t, n, typ, lanes
