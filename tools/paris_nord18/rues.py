"""Street-level details on measured, exposed portions of the new cadastral lots."""

import csv
import sys
import zlib
from pathlib import Path
from unittest.mock import patch as bind

import numpy as np
import shapely as s
from paris_architecture import VERTEX
from paris_halles import split
from paris_onze import upper
from scipy.spatial import cKDTree

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "paris_onze_axes"))
import shops
import street_furniture
import terrain
from paris_poteau.boutiques import configure

from build import Catalog


def within(p):
    x, z = p
    return 2650 < x < 5260 and -4680 < z < -4096.25


class District(terrain.Site):
    def __init__(self, blocks, roads, ground, trees, wells, folder):
        self.entries = roads.entries
        self.crossings = roads.crossings
        self.ways = roads.ways
        self.roads = roads.road_tree
        self.distance = roads.signed
        self.ground = ground
        self.trees = s.STRtree(s.points(trees[:, ::2]))
        self.prior = self.items = s.STRtree([])
        self.traffic = s.STRtree([wells])
        self.faces = []
        q = np.concatenate(blocks)
        w = q[(q["id"][:, 0] == 15) & (q["p"][:, 0, 1] == q["p"][:, 1, 1])]
        a, b = w["p"][:, 0, ::2].astype(float), w["p"][:, 1, ::2].astype(float)
        self.walls = s.STRtree(s.linestrings(np.stack([a, b], axis=1)))
        fields = [
            "x0",
            "z0",
            "x1",
            "z1",
            "nx",
            "nz",
            "h0",
            "h1",
            "haut",
            "nom",
            "style",
            "etages",
            "baies",
            "base",
            "distance",
            "compatible",
        ]
        with (folder / "faces.csv").open("w", newline="") as fp:
            wr = csv.writer(fp)
            wr.writerow(fields)
            for x, y, row in zip(a, b, w):
                center = (x + y) / 2
                L = np.linalg.norm(y - x)
                if not within(center) or not 4.2 < L < 63:
                    continue
                t = (y - x) / L
                u = t[::-1] * [-1, 1]
                pos, _, name, _kind, _ = self.road(center)
                d = (pos - center) @ u
                if (
                    not 2.71 < d < 19
                    or " " not in name
                    or d < 0.94 * np.linalg.norm(pos - center)
                ):
                    continue
                if any(
                    self.near(
                        self.walls, s.LineString([p + u * 0.026, p + u * d]), 0.005
                    )
                    for p in (center, x + t * 0.56, y - t * 0.56)
                ):
                    continue
                lo, hi = row["p"][(0, 2), 1].astype(float)
                uv = row["uv"].astype(float)
                floors = uv[2, 1]
                if floors <= 0 or uv[0, 1] >= floors:
                    continue
                base = hi - floors * (hi - lo) / (floors - uv[0, 1])
                h0, h1 = (ground.height(*(p + u * 0.42)) for p in (x, y))
                if min(h0, h1) < 0 or hi - max(h0, h1) < 4.2:
                    continue
                eligible = (
                    abs(h1 - h0) < 1.9
                    and abs((h0 + h1) / 2 - base) < 1.6
                    and floors >= 2
                )
                vals = [
                    *x,
                    *y,
                    *u,
                    h0,
                    h1,
                    hi,
                    name,
                    row["tag"][0],
                    floors,
                    uv[1, 0],
                    base,
                    d,
                    int(eligible),
                ]
                self.faces.append((x, y, t, u, dict(zip(fields, vals))))
                wr.writerow(vals)
        self.frontage = s.STRtree([s.LineString([a, b]) for a, b, *_ in self.faces])
        print("Exposed facades", len(self.faces))


def livery():
    configure()
    shops.TYPE["/"] = ("00 34",)
    shops.PRIMARY.update(
        [
            "Rue Championnet",
            "Rue du Poteau",
            "Boulevard Ornano",
            "Rue Leibniz",
            "Rue Belliard",
            "Rue du Mont Cenis",
            "Rue Damrémont",
            "Avenue de Saint-Ouen",
            "Rue Vauvenargues",
            "Rue Duhesme",
            "Rue Clignancourt",
            "Rue Letort",
        ]
    )
    for name, title, paint, canvas in [
        ("Le Championnet", "LE CHAMPIONNET", (50, 60, 54), (124, 41, 33)),
        ("Le Cardinal", "LE CARDINAL", (71, 53, 52), (141, 48, 37)),
        ("La Renaissance", "LA RENAISSANCE", (53, 62, 54), (144, 63, 38)),
        ("Point Bar", "POINT BAR", (61, 62, 63), (55, 68, 76)),
        ("Le Stéphanois", "LE STÉPHANOIS", (64, 59, 48), (129, 53, 52)),
        ("Le Clignancourt", "CLIGNANCOURT", (48, 66, 55), (143, 49, 46)),
        ("Le Fournil d'Ornano", "FOURNIL D’ORNANO", (127, 75, 47), (184, 140, 75)),
        ("Le Diplomate", "LE DIPLOMATE", (49, 58, 50), (141, 41, 44)),
        ("Jade", "JADE", (56, 80, 74), (53, 119, 107)),
        ("L'Humeur Vagabonde", "HUMEUR VAGABONDE", (54, 78, 79), (69, 94, 83)),
        ("Primeur Du Poteau", "PRIMEUR DU POTEAU", (56, 83, 60), (123, 136, 68)),
        ("Le Fontenoy", "LE FONTENOY", (72, 54, 49), (137, 44, 40)),
        ("Le Périgord", "LE PÉRIGORD", (94, 51, 43), (174, 102, 57)),
        ("Maison Marquet", "MAISON MARQUET", (100, 67, 48), (170, 121, 67)),
    ]:
        shops.SIGNATURE[name] = (title, paint, canvas)


class Trim:
    """Collect the XI facade generator buckets before the final spatial split."""

    def __init__(self, groups):
        self.groups = groups
        self.records = {}
        self.next = 0

    def replace(self, i, n, size, layer, d, q):
        self.groups[{57: 52, 133: 95, 189: 164}[d]].append(q)

    def save(self, path):
        pass


def details(folder, roads, patch, first, last, query, trees, wells):
    blocks = [
        np.frombuffer(zlib.decompress(patch.records[i][3]), VERTEX).reshape(-1, 3)
        for i in range(first, last)
    ]
    site = District(blocks, roads, query, trees, wells, folder)
    np.save(folder / "trees.npy", trees)
    livery()
    cat = Catalog()
    with (
        bind.object(shops, "within", within),
        bind.object(street_furniture, "within", within),
    ):
        chosen, taken = shops.shops(site, folder, cat)
        street_furniture.fittings(site, taken, cat)
    print(
        "Shops",
        len(chosen),
        "awnings",
        sum(bool(i[-2]) for i in chosen),
        "terraces",
        sum(i[-1] for i in chosen),
        "tables",
        cat.types["table"],
    )
    with (folder / "items.csv").open("w", newline="") as fp:
        wr = csv.writer(fp)
        wr.writerow(["street", "source", "type", "x", "z", "y"])
        wr.writerows(cat.stations)
    with (folder / "shops.csv").open("w", newline="") as fp:
        wr = csv.writer(fp)
        wr.writerow(
            [
                "street",
                "osm",
                "kind",
                "title",
                "x",
                "z",
                "y",
                "width",
                "awning",
                "terrace",
            ]
        )
        wr.writerows(chosen)
    lamps = [
        (x, y + 4.24, z)
        for _, _, kind, x, z, y in cat.stations
        if kind == "street_lamp"
    ]
    (folder / "cloys_lamps.inc").write_text(
        "".join(
            "            {{{:.3f}f, {:.3f}f, {:.3f}f}},\n".format(*p) for p in lamps
        )
    )
    # No pre-existing cornices in the new strip. Reuse the XI profiles,
    # packed into the same three detail distances as the shop fronts.
    with bind.object(
        upper,
        "existing",
        lambda _: (cKDTree(np.empty((0, 2))), cKDTree(np.empty((0, 3)))),
    ):
        upper.generate(
            folder,
            Trim(cat.by_reach),
            (),
            lambda *_: ((1, q) for q in blocks),
            within,
            folder / "trim",
        )
    for reach, meshes in sorted(cat.by_reach.items()):
        q = np.concatenate(meshes)
        a, b, d = q["p"].astype(float).transpose(1, 0, 2)
        q = q[(np.cross(b - a, d - a) * q["n"][:, 0]).sum(1) > 1.0e-6]
        print("Details", reach, len(q))
        tiles = np.floor(q["p"][:, :, ::2].mean(1) / 112).astype(int)
        addr = 1000 * tiles[:, 0] + tiles[:, 1]
        order = np.argsort(addr, kind="stable")
        for group in np.split(order, np.flatnonzero(np.diff(addr[order])) + 1):
            for part in split(q[group], 5200):
                patch.replace(patch.next, 0, 0, 2, reach, part)
                patch.next += 1
