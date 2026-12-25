"""Functional CPU probes. No frame rates are inferred here."""

import gzip
import json

import numpy as np
import paris_pack as pack
import shapely as sh

from .match import outline


def elevation(roof, probes):
    """Highest vertical hit. Face indices are never sorted by altitude."""
    if len(roof) * len(probes) > 500000 and len(probes) > 1:
        return np.concatenate([elevation(roof, p) for p in np.array_split(probes, 2)])
    a, b, c = np.array(roof, float).transpose(1, 0, 2)
    u = b - a
    v = c - a
    det = u[:, 0] * v[:, 2] - v[:, 0] * u[:, 2]
    inv = 1.0 / np.where(abs(det) < 1.0e-10, np.inf, det)
    x = probes[:, 0, None] - a[:, 0]
    z = probes[:, 1, None] - a[:, 2]
    t = (x * v[:, 2] - z * v[:, 0]) * inv
    s = (z * u[:, 0] - x * u[:, 2]) * inv
    valid = (t >= -1.0e-6) & (s >= -1.0e-6) & (t + s <= 1.000001) & (inv != 0)
    return np.max(np.where(valid, a[:, 1] + t * u[:, 1] + s * v[:, 1], -np.inf), axis=1)


def samples(g, field, rim=0.68):
    l, t, w, b = g.bounds
    gap = max(1, int(np.ceil(np.sqrt(g.area / 365))))
    x, z = np.meshgrid(
        np.arange(np.floor(l) + 0.5, w, gap), np.arange(np.floor(t) + 0.5, b, gap)
    )
    ok = sh.contains_xy(g.buffer(-rim, quad_segs=1), x, z)
    a = np.stack([x[ok], z[ok]], 1)
    if not len(a):
        return a, np.array([]), 0
    grid = field.ground(*a.T)
    good = (grid[:, 1] > 0) & (grid[:, 2] - grid[:, 0] < 2.15)
    return a[good], grid[good, 1], len(a)


def relative(z):
    p = np.percentile(z, [10, 90])
    return p[1] - p[0]


def assess(old, new, points, level):
    a = elevation(old, points)
    b = elevation(new, points)
    common = np.isfinite(a) & np.isfinite(b)
    if common.sum() < 5 or common.mean() < 0.985:
        return
    ah = a[common]
    bh = b[common]
    z = level[common]
    da = abs(ah - z)
    db = abs(bh - z)
    return {
        "samples": len(z),
        "a": da.mean(),
        "b": db.mean(),
        "a3": int((da > 3).sum()),
        "b3": int((db > 3).sum()),
        "pa": relative(ah),
        "pb": relative(bh),
        "pz": relative(z),
        "a90": np.quantile(da, 0.9),
        "b90": np.quantile(db, 0.9),
    }


def reason(m, prop, fit):
    if m is None:
        return "no probes"
    if m["b"] > 1.3 or m["b90"] > 4.5:
        return "high residual"
    if m["b"] > m["a"] + 0.025 or m["b3"] > m["a3"] + 0.025 * m["samples"]:
        return "not improved"
    if m["pz"] < 0.45 and m["pb"] > 1.1:
        return "terrace"
    if m["pz"] > 2.2 and m["pb"] < 0.50 and m["pa"] > 1.2:
        return "lost slope"
    if fit.get("error", 0) > 2.1 or fit.get("nodata", 0) > 0.27:
        strict = fit.get("error", 0) > 4.0
        if (
            m["samples"] < (18 if strict else 10)
            or m["b"] > (0.35 if strict else 0.58)
            or m["b90"] > (0.75 if strict else 1.18)
            or m["b3"] > 0.035 * m["samples"]
            or m.get("coverage", 1) < (0.66 if strict else 0.48)
        ):
            return "confidence"
    if m["pa"] < 0.25 and m["pb"] < 0.25 and m["a"] < 0.22 and m["a"] - m["b"] < 0.16:
        return "already accurate"
    return "accepted"


def walls(record):
    w, r, peak, eave, bottom = record
    return np.asarray(w), np.asarray(r), peak, eave, bottom


def direct(g, geo, data, record, band):
    """Apply a measured shell to the actual packed outline at millimetre tolerance."""
    p, adj = outline(g)
    gp, ind = outline(geo)
    if (
        len(p) != len(gp)
        or np.max(abs(p - gp)) > 0.00055
        or not np.array_equal(adj, ind)
    ):
        return
    floor = record[-1] + (1.42 if band else 1.6)
    return pack.surveyed_roof(
        data,
        p,
        adj,
        floor,
        {},
        max_height=max(76, record[-3] - floor + 9),
        weld_corners=True,
    )


def load(path):
    return json.loads(gzip.decompress(path.read_bytes()))
