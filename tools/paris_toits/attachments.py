"""Bind only the existing accessories to their supporting walls/surfaces."""

from collections import Counter

import numpy as np
import paris_faubourg as fg
import scipy.sparse as sp
from scipy.sparse.csgraph import connected_components
from scipy.spatial import cKDTree

from .blocks import Blocks, index


def parts(b, src, rounding=None):
    v = b.xyz[src]
    if rounding:
        v = np.rint(v * rounding).astype("i4")
    # One shared packed vertex is sufficient. Indices can come from two
    # different sectors (especially for the transparent balcony railings).
    key = np.ascontiguousarray(v).view("V12").ravel()
    _, first, reverse = np.unique(key, return_index=True, return_inverse=True)
    links = first[reverse.ravel()] // 3
    starts = np.repeat(np.arange(len(src), dtype="i4"), 3)
    shared = links != starts
    edges = sp.coo_matrix(
        (np.ones(int(shared.sum()), "u1"), (starts[shared], links[shared])),
        shape=(len(src),) * 2,
    )
    n, labels = connected_components(edges, directed=False)
    return n, labels


def shade(b, src, c):
    return src[(b.q["rgb"][src, 0] == c).all(1)]


def stacks(b):
    west = np.flatnonzero((b.layers == 2) & (b.bands != 1) & (b.ids == 0))
    west = shade(b, west, [171, 131, 99])
    east = np.flatnonzero(b.bands == 1)
    shafts = shade(b, east[b.ids[east] == 21], [190, 169, 141])
    pots = shade(b, east[b.ids[east] == 0], [146, 78, 56])
    n, classes = parts(b, shafts)
    tops = shafts[np.ptp(b.y[shafts], axis=1) == 0]
    assert len(tops) == 2 * n
    centers = np.vstack(
        [
            np.bincount(classes, axis) / np.bincount(classes)
            for axis in b.xyz[shafts].mean(1).T
        ]
    ).T
    # The smaller earthenware pots sit on the block rather than sharing its
    # vertices. Associate them before any vertical displacement is applied.
    dist, idx = cKDTree(centers).query(b.xyz[pots].mean(1))
    assert dist.max() < 1.45 and np.all(np.bincount(idx) == 66)
    nw, labels = parts(b, west)
    src = np.r_[west, shafts, pots]
    gid = np.r_[labels, classes + nw, idx + nw]
    cnt = np.bincount(gid)
    print("chimneys", nw, n, Counter(cnt.tolist()), flush=True)
    low = np.full((n + nw, 3), np.inf)
    hi = np.full((n + nw, 3), -np.inf)
    np.minimum.at(low, gid, b.xyz[src].min(1))
    np.maximum.at(hi, gid, b.xyz[src].max(1))
    mid = (hi + low) * 0.5
    mid[:, 1] = low[:, 1] + np.where(np.arange(len(mid)) >= nw, 0.12, 0.155)
    broken = (
        abs(hi[:, 1] - low[:, 1] - np.where(np.arange(len(mid)) >= nw, 1.51, 1.35))
        > 0.003
    ) | (cnt < 6)
    print("incomplete stacks", broken.sum())
    sort = np.argsort(gid, kind="stable")
    np.savez(
        index / "chimneys.npz",
        indices=src[sort],
        offset=np.r_[0, np.cumsum(cnt)],
        centers=mid,
        east=np.arange(len(mid)) >= nw,
        broken=broken,
    )


def eligible(b):
    w = np.flatnonzero((b.layers == 1) & (b.bands != 1) & (b.ids == 15))
    w = w[
        (b.y[w, 0] == b.y[w, 1]) & (b.y[w, 0] < b.y[w, 2]) & (b.q["uv"][w, 2, 1] >= 4)
    ]
    span = np.linalg.norm(b.uv[w, 0] - b.uv[w, 1], axis=1)
    return w[(span > 8.49) & (span < 80.01)]


def property_at(b, i):
    a = b.uv[i, 0].astype(float)
    z = b.uv[i, 1].astype(float)
    vec = z - a
    normal = vec[:, ::-1] * [1, -1] / np.linalg.norm(vec, axis=1)[:, None]
    low = b.y[i, 0].astype(float)
    high = b.y[i, 2].astype(float)
    down = b.q["uv"][i, 0, 1].astype(float)
    floors = b.q["uv"][i, 2, 1].astype(float)
    base_y = low - (high - low) * down / (floors - down)
    return a, z, normal, base_y, high, floors


def balconies(b):
    w = eligible(b)
    a, z, n, y0, y1, f = property_at(b, w)
    mid = (a + z) * 0.5
    kind = (b.layers == 2) & ((b.bands == 0) | (b.bands == 3))
    ledge = np.flatnonzero(kind & (b.ids == 8))
    # Filter out the short triangles of street furniture.
    ledge = ledge[np.linalg.norm(np.ptp(b.uv[ledge], axis=1), axis=1) > 7.51]
    rail = shade(b, np.flatnonzero(kind & (b.ids == 24)), [44, 47, 49])
    src = np.r_[rail, ledge]
    print("blocks", len(w), len(rail), len(ledge), flush=True)
    size, label = parts(b, src)
    cnt = np.bincount(label)
    print("ledges", size, Counter(cnt.tolist()).most_common(10), flush=True)
    first, rank = np.unique(label[: len(rail)], return_index=True)
    face = b.xyz[rail[rank]]
    center = (face.min(1) + face.max(1)) * 0.5
    center[:, 1] = face[:, :, 1].min(1)
    tree = cKDTree(center)
    closest = np.full(size, np.inf)
    wall = np.full(size, -1, "i4")
    level = np.zeros(size, "i4")
    anchor = np.zeros(size, "f")
    for s in (-1, 1):
        for k, rise, extent in ((2, 2, 0.81), (-1, f - 1, 0.59)):
            h = y0 + (y1 - y0) * rise / f
            xz = mid + s * n * extent
            d, j = tree.query(
                np.column_stack([xz[:, 0], h, xz[:, 1]]), distance_upper_bound=0.016
            )
            rows = np.flatnonzero(np.isfinite(d))
            groups = first[j[rows]]
            keep = d[rows] < closest[groups]
            rows = rows[keep]
            groups = groups[keep]
            wall[groups] = w[rows]
            closest[groups] = d[rows]
            level[groups] = k
            anchor[groups] = center[j[rows], 1]
    good = wall >= 0
    print(
        "bound balconies",
        int(good.sum()),
        "of",
        len(first),
        "orphan faces",
        int((~good[label]).sum()),
        "max err",
        closest[good].max(),
        flush=True,
    )
    valid = good[label]
    return np.column_stack(
        [src[valid], wall[label[valid]], level[label[valid]], anchor[label[valid]]]
    )


def eastern(b):
    candidates = np.flatnonzero((b.bands == 1) & (b.layers == 2))
    match = np.r_[
        shade(b, candidates, [200, 187, 162]),
        shade(b, candidates, [221, 208, 185]),
        shade(b, candidates, [58, 68, 68]),
    ]
    center = b.xyz[match].mean(1)
    tree = cKDTree(center)
    w = np.flatnonzero(
        (b.layers == 1) & (b.bands == 1) & (b.ids == 15) & ((b.q["tag"][:, 0] & 16) > 0)
    )
    w = w[
        (b.y[w, 0] == b.y[w, 1]) & (b.y[w, 0] < b.y[w, 2]) & (b.q["uv"][w, 2, 1] >= 3)
    ]
    d = np.linalg.norm((b.uv[w, 0] + b.uv[w, 1]) * 0.5 - fg.NATION, axis=1)
    w = w[d < 235]
    a, z, _n, y0, y1, f = property_at(b, w)
    out = []
    missed = 0
    for i, edge in enumerate(w):
        trim = fg.Mesh(lambda p: p)
        fg.facade(trim, a[i], z[i], y0[i], y1[i], int(f[i]))
        for _, _, q in trim.emit():
            pts = q["p"].reshape(-1, 3, 3).mean(1)
            dist, j = tree.query(pts, distance_upper_bound=0.011)
            ok = np.isfinite(dist)
            if not ok.any():
                continue
            if not ok.all():
                missed += 1
            r = pts[ok]
            anchors = np.array(
                [
                    y1[i] - 0.15,
                    y0[i] + (y1[i] - y0[i]) * 2 / f[i],
                    y0[i] + (y1[i] - y0[i]) * (f[i] - 1) / f[i],
                ]
            )
            code = np.argmin(abs(anchors - r[:, 1, None]), axis=1)
            out.append(
                np.column_stack(
                    [
                        match[j[ok]],
                        np.full(len(r), edge),
                        np.array([0, 2, -1])[code],
                        anchors[code],
                    ]
                )
            )
    rows = np.vstack(out)
    _, keep = np.unique(rows[:, 0], return_index=True)
    print("nation trim", len(keep), "of", len(match), "partial", missed, flush=True)
    return rows[keep]


def bind():
    b = Blocks()
    stacks(b)
    west = balconies(b)
    east = eastern(b)
    data = np.vstack([west, east])
    ix = np.argsort(data[:, 1], kind="stable")
    np.save(index / "balconies.npy", data[ix])
