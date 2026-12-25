"""Existing crossing and gate replacements. Coordinates are in metres."""

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles import nearby


def replace_passage(source, patch, place, study):
    w, d, expected = {
        "arts": (78.55, 5.87, {8: 5364, 21: 588}),
        "denis": (13.69, 8.4, {18: 504, 21: 1272}),
        "martin": (10.68, 4.76, {18: 504, 21: 1272}),
        "quadrige": (12.37, 5.15, {8: 1296, 18: 504, 21: 1380}),
    }[place]
    frame = Frame(*study["frame"])
    bounds = sh.transform(sh.box(-w, -d, w, d), frame.world).bounds
    removed = {k: 0 for k in expected}
    for i, layer, detail, size, _, mesh in nearby(source, bounds):
        if layer != 1:
            continue
        if i in patch.structures:
            mesh = patch.building(i)
        x, z = frame.local(mesh["p"].astype(float).reshape(-1, 3)[:, ::2]).T
        mats = mesh["id"][:, 0]
        inside = ((abs(x) < w) & (abs(z) < d)).reshape(-1, 3).all(axis=1) & np.isin(
            mats, list(expected)
        )
        if not inside.any():
            continue
        for k in expected:
            removed[k] += int(np.sum(inside & (mats == k)))
        if i in patch.structures:
            patch.rebuild_structure(i, mesh[~inside])
        else:
            patch.replace(i, len(mesh), size, layer, detail, mesh[~inside])
    if removed != expected:
        raise ValueError(f"{place}: different passage mesh {removed}, expected {expected}")


def clear_abutment(source, patch, study):
    """Two monument footprints classified as apartment blocks by the old packer."""
    frame = Frame(*study["frame"])
    # The extents are disjoint from the four pylons and contain only the
    # two survey footprints. Leave the lamps and both quays unchanged.
    bounds = sh.transform(sh.box(-28, 60, 28, 75), frame.world).bounds
    found = {10: 0, 15: 0, 27: 0}
    for i, layer, detail, size, _, mesh in nearby(source, bounds):
        if layer != 1:
            continue
        if i in patch.structures:
            mesh = patch.building(i)
        x, z = frame.local(mesh["p"].astype(float).reshape(-1, 3)[:, ::2]).T
        east = (x > 20.92) & (x < 27.05) & (z > 60.08) & (z < 69.12)
        west = (x > -27.72) & (x < -21.34) & (z > 65.79) & (z < 74.71)
        mats = mesh["id"][:, 0]
        remove = (east | west).reshape(-1, 3).all(axis=1) & np.isin(mats, list(found))
        if not remove.any():
            continue
        for mat in found:
            found[mat] += int((remove & (mats == mat)).sum())
        if i in patch.structures:
            patch.rebuild_structure(i, mesh[~remove])
        else:
            patch.replace(i, len(mesh), size, layer, detail, mesh[~remove])
    if found != {10: 8, 15: 22, 27: 2}:
        raise ValueError(f"Unexpected Pont Alexandre III abutment {found}")
