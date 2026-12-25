"""Estimate a restrained material tint and place complete rows of rooflights on measured pitches."""

from functools import partial

import numpy as np
import shapely as sh


def paint(tints, params, colour, finish):
    if not colour:
        return
    # The 50 cm photos are a cross-check for the dominant hue. Keep slate,
    # tiling and sheet metal distinct. Never bake direct light or shadows.
    _, n, r, g, b, warm, chroma = colour
    if n < 20:
        return
    mean = (r + g + b) / 3
    if mean < 77 or mean > 213:
        return
    material = params & 7
    gain = np.clip((mean - 146) * 0.29, -15, 14)
    rgb = np.array([r, g, b])
    tint = np.clip((rgb - mean) * 0.38, -9, 9)
    if warm > 0.66 and chroma > 0.195 and "4" not in finish:
        # Only strong red coverage can overrule unclassified blue-grey zinc.
        tile = (material == 0) | (material == 1)
        tints[tile] = [149, 104, 86] + 0.44 * gain + 0.45 * tint
        params[tile] = 129
    elif warm < 0.08 and chroma < 0.04 and mean > 128 and "1" in finish:
        # BD TOPO sometimes records both zinc and tile for one building.
        zinc = material == 1
        tints[zinc] = [121, 130, 138] + gain + 0.5 * tint
        params[zinc] = 128
    tints[:] = np.clip(tints.astype(float) + gain * 0.66 + tint * 0.54, 46, 192)


def place(uv, pitches, span, cosine, fill, tints, params, *, colour, finish, inhabited):
    paint(tints, params, colour, finish)
    if not inhabited:
        return
    sizes = np.array(pitches, dtype=int)
    start = np.cumsum(sizes) - sizes
    w, h = span[start].T
    slope = cosine[start]
    # The lower bound excludes narrow gables and the upper bound excludes
    # concrete terraces. Width and distance are measured on the slope itself.
    steep = slope < 0.745
    spacing = np.where(steep, 3.26, 5.06)
    possible = (
        (slope > 0.15)
        & (slope < 0.947)
        & (w > np.where(steep, 3.52, 4.35))
        & (h > np.where(steep, 2.38, 2.12))
        & (fill[start] > 0.39)
        & ((params[start] & 7) != 4)
    )
    for i in np.flatnonzero(possible):
        a, b = start[i], start[i] + sizes[i]
        module = spacing[i]
        nb = max(1, min(7, int(w[i] // module)))
        y = min(h[i] * 0.48, 1.76 if steep[i] else 2.64)
        # Keep the entire flashing clear of hips, valleys, notches and
        # courtyard holes. Only encode one contiguous row per original plane.
        region = sh.union_all(sh.polygons(uv[a:b]))
        if region.is_empty or not region.is_valid:
            continue
        x = w[i] * 0.5 + (np.arange(nb) - 0.5 * (nb - 1)) * module
        height = 0.94 if steep[i] else 0.71
        width = 0.65 if steep[i] else 0.59
        ok = sh.covers(region, sh.box(x - width, y - height, x + width, y + height))
        if not ok.any():
            continue
        edges = np.flatnonzero(np.diff(np.r_[False, ok, False])).reshape(-1, 2)
        left, right = max(edges, key=lambda run: run[1] - run[0])
        count = right - left
        uv[a:b, :, 0] -= x[left] - 0.5 * module
        uv[a:b, :, 1] -= y - 1.76
        params[a:b] += int(count) * 16 + int(steep[i]) * 8


def lights(colour, prop, height):
    return partial(
        place,
        colour=colour,
        finish=prop["finish"],
        inhabited=(not prop["light"] and 6.8 < height < 47),
    )
