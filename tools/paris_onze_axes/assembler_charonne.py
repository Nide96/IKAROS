"""Rebuild Paris XI on the distributed 0.70.0-rc.1 index. No network access."""

import argparse
import csv
import struct
import zlib
from pathlib import Path

import cent
import charonne
import etages_charonne
import numpy as np
from crossings import stripes
from paris_halles import VERTEX, encode, split
from shops import shops
from street_furniture import fittings
from tree_pits import pockets

from build import Catalog, Site


def pack(c, dest):
    # Keep the existing 885 streaming slots, so the IDs of all later districts
    # (including the metro) stay stable. Group by range, then spatially.
    groups = []
    for reach, meshes in sorted(c.by_reach.items()):
        q = np.concatenate(meshes)
        a, b, d = q["p"].astype(float).transpose(1, 0, 2)
        q = q[(np.cross(b - a, d - a) * q["n"][:, 0]).sum(1) > 1.0e-6]
        assert 32 <= reach <= 300
        tiles = np.floor(q["p"][:, :, ::2].mean(1) / 96).astype(int)
        code = tiles[:, 0] * 1000 + tiles[:, 1]
        order = np.argsort(code, kind="stable")
        for group in np.split(order, np.flatnonzero(np.diff(code[order])) + 1):
            for part in split(q[group], 5200):
                groups.append((reach, part))
        print("LOD", reach, len(q))

    # Combine only small neighbouring cells with identical visibility.
    def bounds(q):
        p = q["p"].reshape(-1, 3)[:, ::2]
        return p.min(0), p.max(0)

    boxes = np.array([bounds(q) for _, q in groups])
    count = len(groups)
    print("cells", count)
    while count > 885:
        sizes = np.array([len(q) for _, q in groups])
        lod = np.array([d for d, _ in groups])
        i, j = np.triu_indices(len(groups), 1)
        keep = (
            (lod[i] == lod[j])
            & (sizes[i] > 0)
            & (sizes[j] > 0)
            & (sizes[i] + sizes[j] < 4650)
        )
        i, j = i[keep], j[keep]
        spread = np.maximum(boxes[i, 1], boxes[j, 1]) - np.minimum(
            boxes[i, 0], boxes[j, 0]
        )
        score = (spread**2).sum(1) * (1.0 + (sizes[i] + sizes[j]) / 1200)
        best = np.argmin(score)
        assert np.linalg.norm(spread[best]) < 125
        a, b = i[best], j[best]
        groups[a] = (groups[a][0], np.concatenate([groups[a][1], groups[b][1]]))
        boxes[a] = bounds(groups[a][1])
        groups[b] = (0, [])
        count -= 1
    base = 56657
    header = bytearray(struct.pack("<4sII", b"IKH1", base, 885))
    data = bytearray()
    for reach, q in groups:
        if not len(q):
            continue
        info, raw = encode(2, reach, q)
        header += struct.pack("<3I", base, 0, 0) + info
        data += raw
        base += 1
    assert base == 57542
    dest.write_bytes(header + data)


def trim(source, dest):
    with open(source, "rb") as f:
        header = bytearray(f.read(12))
        magic, base, count = struct.unpack("<4sII", header)
        assert magic == b"IKH1" and base == 57542
        data = bytearray()
        marks = {57786: 1340, 58081: 96, 58374: 24}
        for rec in struct.iter_unpack("<7I6f", f.read(52 * count)):
            idx, a, b, k, d, _n, size, *_ = rec
            raw = f.read(size)
            if idx in marks:
                q = np.frombuffer(zlib.decompress(raw), VERTEX).reshape(-1, 3)
                remove = cent.trim(q)
                assert remove.sum() == marks.pop(idx)
                info, raw = encode(k, d, q[~remove])
                header += struct.pack("<3I", idx, a, b) + info
            else:
                header += struct.pack("<7I6f", *rec)
            data += raw
        assert not marks and not f.read(1)
    dest.write_bytes(header + data)


def finish(site, catalog, folder, chosen, original):
    charonne.extra(site, catalog, folder, chosen)
    charonne.sidewalk(site, catalog, chosen)
    etages_charonne.build(site, catalog, folder)
    cent.build(site, catalog, folder)
    pack(catalog, folder / "oberkampf.ikh")
    trim(original / "voltaire.ikh", folder / "voltaire.ikh")
    with (folder / "shops.csv").open("w", newline="") as f:
        wr = csv.writer(f)
        wr.writerow(["street", "osm", "kind", "title", "x", "z", "y", "width", "awning", "terrace"])
        wr.writerows(chosen)
    with (folder / "items.csv").open("w", newline="") as f:
        wr = csv.writer(f)
        wr.writerow(["street", "source", "type", "x", "z", "y"])
        wr.writerows(catalog.stations)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("folder", type=Path)
    parser.add_argument("original", type=Path)
    args = parser.parse_args()
    site = Site(Path("assets/paris"), args.folder)
    catalog = Catalog()
    chosen, taken = shops(site, args.folder, catalog, charonne)
    fittings(site, taken, catalog)
    stripes(site, catalog)
    pockets(site, catalog, args.folder)
    finish(site, catalog, args.folder, chosen, args.original)
