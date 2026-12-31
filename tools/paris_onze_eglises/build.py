"""Generate three churches from their Lambert-93 plans and IGN roof profiles."""

import argparse
import json
import re
import struct
import zlib
from pathlib import Path

import numpy as np
import shapely as sh
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import Mesh
from paris_onze_eglises.churches import ambroise, joseph, marguerite
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components

SITES = (
    # local x follows the ridge, +z is to the right of someone facing the portal
    (ambroise, 63638108, (6289.8, -421.83), -34.7, {50677: 1088}),
    (
        joseph,
        113740328,
        (6171.1, -1322.9),
        146.4,
        {7937: 12, 14518: 365, 14519: 236, 14548: 376, 54820: 87},
    ),
    (marguerite, 115804138, (6680.49, 499.47), -21.9, {50755: 652}),
)


def components(a):
    # The roof retile can split a building into independent pieces. Never cut
    # a triangle off an adjacent block on the strength of its centroid alone.
    _, v = np.unique(a["p"].reshape(-1, 3), axis=0, return_inverse=True)
    v = v.reshape(-1, 3)
    m = coo_matrix(
        (np.ones(v.size), (v.ravel(), np.roll(v, 1, 1).ravel())),
        shape=(v.max() + 1,) * 2,
    )
    return connected_components(m, directed=False)[1][v[:, 0]]


def remove(block, ring, n, idx):
    match = sh.contains_xy(ring.buffer(0.65), *block["p"][:, :, ::2].mean(1).T)
    labels = components(block)
    portion = np.bincount(labels, weights=match) / np.bincount(labels)
    mask = portion[labels] > 0.8
    if mask.sum() != n:
        raise ValueError(f"Block {idx}: expected {n}, found {mask.sum()}")
    print(f"{idx}: {n} triangles replaced, {len(block) - n} preserved")
    return block[~mask]


def build():
    txt = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        txt[
            txt.index("districtFiles") : txt.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    patch = Overlay(ROOT, names[: names.index("lointain.ikh") + 1])
    plans = json.loads(Path(__file__).with_name("plans.json").read_text())
    for site, osm, origin, angle, ids in SITES:
        print(site.__name__)
        a = np.radians(angle)
        mat = np.array([[np.cos(a), np.sin(a)], [-np.sin(a), np.cos(a)]])
        ring = sh.Polygon(plans[str(osm)])
        for i, k, d, size, _, m in nearby(ROOT, ring.bounds):
            if i in ids and i not in patch.claimed:
                patch.replace(i, len(m), size, k, d, remove(m, ring, ids[i], i))
        for i, n in ids.items():
            if i in patch.structures:
                patch.rebuild_structure(i, remove(patch.building(i), ring, n, i))
            if i not in patch.records:
                raise ValueError(f"Missing replacement block {i}")
        g = Mesh(lambda p, mat=mat, origin=origin: p @ mat + origin)
        site(g)
        patch.add(g, limit=3300)
    return patch


def check(patch, path):
    """Compare every triangle and header, including the seven existing city blocks.

    Sibling overlays can be inserted between lointain and this layer. In that case
    only the new IDs are offset from the new insertion point. Keep the references
    to existing buildings fixed. Compare inflated bytes to ignore zlib versions.
    """
    with path.open("rb") as stream:
        magic, base, records = struct.unpack("<4sII", stream.read(12))
        if magic != b"IKH1" or records != len(patch.records) or base < patch.base:
            raise ValueError(f"Unexpected header in {path}")
        header = stream.read(52 * records)
        for offset, (index, (n, size, info, data)) in enumerate(
            sorted(patch.records.items())
        ):
            expected = index if index < patch.base else base + index - patch.base
            row = header[offset * 52 : (offset + 1) * 52]
            if (
                row[:12] != struct.pack("<3I", expected, n, size)
                or row[12:24] != info[:12]
                or row[28:] != info[16:]
            ):
                raise ValueError(f"Unexpected header for block {expected}")
            count = struct.unpack_from("<I", row, 24)[0]
            raw = stream.read(count)
            if len(raw) != count or zlib.decompress(raw) != zlib.decompress(data):
                raise ValueError(f"Unexpected geometry for block {expected}")
        if stream.read(1):
            raise ValueError(f"Unexpected trailing data in {path}")
    print(f"{path.name}: {records} records match, first new ID {base}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--check", action="store_true", help="Verify the packed file without writing it"
    )
    parser.add_argument("--output", type=Path, default=ROOT / "ambroise.ikh")
    args = parser.parse_args()
    layer = build()
    if args.check:
        check(layer, args.output)
    else:
        layer.save(args.output)
