"""Rebuild Gare de Lyon from the common Paris 0.68.1 base, respecting visible neighbours."""

import argparse
import re
import struct
import zlib
from pathlib import Path

import numpy as np
from paris_douze_lyon.clock import clocktower
from paris_douze_lyon.parvis import square
from paris_douze_lyon.station import OPENINGS, station
from paris_halles import ROOT, VERTEX, Overlay, nearby
from paris_halles_mesh import Mesh
from paris_onze_eglises.build import check, components

# Centre of the lantern (IGN LHD). u to Bercy, v out across the forecourt.
O = np.array([6078.30, 1401.69])
R = np.array([[-0.646, 0.763], [-0.763, -0.646]]) / np.hypot(0.646, 0.763)


def world(xz):
    return xz @ R + O


def audit(patch):
    """Check final packed triangles, including the reused roof accessory slot."""
    blocks = []
    for idx, (_, _, info, packed) in patch.records.items():
        if struct.unpack_from("<I", info)[0] == 3:
            continue
        if idx >= patch.base or idx in (7958, 44441):
            blocks.append(np.frombuffer(zlib.decompress(packed), VERTEX).reshape(-1, 3))
    faces = np.concatenate(blocks)
    p = faces["p"].astype(float)
    a, b, c = p.transpose(1, 0, 2)
    normals = np.cross(b - a, c - a)
    if np.any(np.linalg.norm(normals, axis=1) < 1.0e-6) or np.any(
        np.einsum("ij,ij->i", normals, faces["n"][:, 0]) <= 0
    ):
        raise ValueError("Degenerate face or invalid normal")
    # Order-independent match, without rounding away fine clock relief.
    _, inverse = np.unique(p.reshape(-1, 3), axis=0, return_inverse=True)
    keys = np.sort(inverse.reshape(-1, 3), axis=1)
    if len(np.unique(keys, axis=0)) != len(faces):
        raise ValueError("Duplicate triangle")
    print(
        f"{len(faces)} new triangles, no duplicated or degenerate faces or inverted normals"
    )
    plan = (p[:, :, ::2] - O) @ R.T
    low, high = plan.min(1), plan.max(1)
    # Reject even a partial AABB overlap in the protected volume of a doorway.
    for u in OPENINGS:
        m = (
            (high[:, 0] > u - 2.59)
            & (low[:, 0] < u + 2.59)
            & (high[:, 1] > -28)
            & (low[:, 1] < 17)
            & (p[:, :, 1].max(1) > 12.51)
            & (p[:, :, 1].min(1) < 15.36)
        )
        if m.any():
            raise ValueError(f"{m.sum()} faces obstruct the entrance at {u}")
        print(f"Clear in lyon.ikh: u={u:g} +/- 2.59 m, v=[-28,17] m, y=[12.51,15.36] m")
    # Every dial must be legible from the same height on all four sides.
    glass = (faces["id"][:, 0] == 0) & (faces["tag"][:, 0] == 229)
    mean = plan[glass].mean(1)
    for i in range(2):
        for sign in (-1, 1):
            sector = sign * mean[:, i] > 5
            h = p[glass][sector, :, 1]
            if len(h) != 52 or abs(h.mean() - 48.91) > 1.0e-4:
                raise ValueError("Incomplete clock face")
    print("Four dials centred at 48.91 m")


def build():
    meta = (ROOT.parents[1] / "src/metro.hpp").read_text()
    layers = re.findall(
        r'"([^"]+\.ikh)"',
        meta[
            meta.index("districtFiles") : meta.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    patch = Overlay(ROOT, layers[: layers.index("voltaire.ikh") + 1])
    counts = {
        7958: 12,
        16082: 450,
        16083: 74,
        21739: 12,
        25325: 4,
        28910: 12,
        32494: 4,
        42558: 3,
        44441: 11,
    }
    for idx, kind, detail, size, _, q in nearby(ROOT, (6066, 1330, 6145, 1460)):
        if idx not in counts:
            continue
        if kind == 3:
            # Vegetation detection sometimes mistaken for columns under the glass.
            # Remove only instances strictly inside the shed. Preserve the rest byte-for-byte.
            x, v = ((q[:, [0, 2]] - O) @ R.T).T
            mask = (x > -83.03) & (x < 4.13) & (v < -14.32) & (v > -214.23)
            if mask.sum() != counts.pop(idx):
                raise ValueError(f"Unexpected tree count in {idx}")
            print(
                f"{idx}: {mask.sum()} indoor trees removed, {len(q) - mask.sum()} retained"
            )
            patch.replace(idx, len(q), size, kind, detail, q[~mask])
            continue
        pos = (q["p"][:, :, ::2].mean(1) - O) @ R.T
        x, v = pos.T
        # The clock, two parts of the historic range and a roof accessory.
        # Keep the independent hotel to the west and the block across the square.
        if kind == 1:
            labels = components(q)
            mask = np.isin(labels, (1, 3) if idx == 16082 else (2,))
            if not np.all(
                (x[mask] > -84) & (x[mask] < 4.5) & (v[mask] > -15) & (v[mask] < 6)
            ):
                raise ValueError(f"Outside the intended footprint in {idx}")
        elif idx == 7958:
            mask = (abs(x + 40) < 2) & (abs(v + 12) < 1.5)
        else:
            mask = (x > -85) & (x < -73) & (v > -14) & (v < 4)
        if mask.sum() != counts.pop(idx):
            raise ValueError(f"Unexpected face count in {idx}")
        print(f"{idx}: {mask.sum()} removed, {len(q) - mask.sum()} kept")
        patch.replace(idx, len(q), size, kind, detail, q[~mask])
    if counts:
        raise ValueError(f"Missing original blocks {list(counts)}")
    for part in (clocktower, station):
        g = Mesh(world)
        part(g)
        print(part.__name__)
        patch.add(g, limit=3300)
    print("place Louis-Armand")
    parvis, trees = square(patch, world, O, R)
    patch.add(parvis, limit=3300)
    patch.replace(patch.next, 0, 0, 3, 0, trees)
    patch.next += 1
    print(f"{len(trees)} young plane trees on the square")
    audit(patch)
    return patch


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--output", type=Path, default=ROOT / "lyon.ikh")
    args = parser.parse_args()
    layer = build()
    if args.check:
        check(layer, args.output)
    else:
        layer.save(args.output)
