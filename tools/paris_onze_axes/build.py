"""Pack the Paris XI street overlay as a bounded sequence of local detail blocks."""

import argparse
import csv
import hashlib
from collections import Counter, defaultdict
from pathlib import Path

import numpy as np
from fronts import prior
from paris_halles import split
from shops import shops
from terrain import Site


class Catalog:
    def __init__(self):
        self.by_reach = defaultdict(list)
        self.types = Counter()
        self.stations = []

    def add(self, g, p, u, v, y, street, source, title, seat=False):
        for layer, reach, q in g.emit():
            # Mesh.emit also computes local frame normals. Rotate with the
            # same direct basis as positions and quantise only once.
            basis = np.array([u, v])
            assert abs(np.linalg.det(basis) - 1.0) < 1e-6
            q["p"][:, :, ::2] = q["p"][:, :, ::2].astype(float) @ basis + p
            if reach == 58:
                reach = 52
            if reach == 85:
                reach = 95
            if seat:
                q["p"][:, :, 1][q["p"][:, :, 1] == 0] = -0.105
                if reach == 0:
                    reach = 95
            q["p"][:, :, 1] += y
            n = q["n"][:, :, ::2].astype(float) @ basis
            q["n"][:, :, ::2] = np.rint(n).clip(-127, 127).astype(np.int8)
            self.by_reach[reach].append(q)
        self.stations.append([street, source, title, *p, y])
        self.types[title] += 1

    def save(self, root, dest, folder):
        p = prior(root)
        for reach, meshes in sorted(self.by_reach.items()):
            q = np.concatenate(meshes)
            # A clipped corner can collapse during world float packing.
            a, b, d = q["p"].astype(float).transpose(1, 0, 2)
            q = q[(np.cross(b - a, d - a) * q["n"][:, 0]).sum(axis=1) > 1.0e-6]
            assert 32 <= reach <= 300
            assert np.isfinite(q["p"]).all()
            assert np.isfinite(q["uv"]).all()
            assert np.min(np.linalg.norm(q["n"].astype(float), axis=2)) > 124
            print("LOD", reach, len(q))
            # A single large triangle soup distorts proximity tests elsewhere
            # in Paris. Group on a regular 96m grid before any binary split.
            tiles = np.floor(q["p"][:, :, ::2].mean(axis=1) / 96).astype(int)
            addr = 1000 * tiles[:, 0] + tiles[:, 1]
            order = np.argsort(addr, kind="stable")
            for group in np.split(order, np.flatnonzero(np.diff(addr[order])) + 1):
                for part in split(q[group], 5200):
                    p.replace(p.next, 0, 0, 2, reach, part)
                    p.next += 1
        assert len(p.records) <= 2048
        p.save(dest)
        print(hashlib.sha256(dest.read_bytes()).hexdigest())
        with (folder / "items.csv").open("w", newline="") as fp:
            wr = csv.writer(fp)
            wr.writerow(["street", "source", "type", "x", "z", "y"])
            wr.writerows(self.stations)


def build(root, folder, dest, subset=False):
    m = Site(root, folder)
    c = Catalog()
    chosen, taken = shops(m, folder, c)
    print(
        "shops",
        len(chosen),
        "terraces",
        sum(i[-1] for i in chosen),
        "awnings",
        sum(i[-2] > 0 for i in chosen),
        "tables",
        c.types["table"],
    )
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
    if not subset:
        from crossings import stripes
        from street_furniture import fittings

        fittings(m, taken, c)
        stripes(m, c)
        from tree_pits import pockets

        pockets(m, c, folder)
    c.save(root, dest, folder)


if __name__ == "__main__":
    args = argparse.ArgumentParser()
    args.add_argument("folder", type=Path)
    args.add_argument("--root", type=Path, default=Path("assets/paris"))
    args.add_argument("--out", type=Path, default=Path("assets/paris/oberkampf.ikh"))
    args.add_argument("--only-shops", action="store_true")
    a = args.parse_args()
    build(a.root, a.folder, a.out, a.only_shops)
