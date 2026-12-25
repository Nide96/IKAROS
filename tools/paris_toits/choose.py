"""Recheck geometry against the delivered game and independent 1 m reductions of the same survey."""

import csv
import gzip
import json
import time
from collections import Counter

import numpy as np
import shapely as sh

from . import simple
from .blocks import index
from .fit import fitted
from .match import plots
from .quality import assess, direct, load, reason, samples
from .settings import base


def gullies():
    lines = (index / "galleries.txt").read_text().splitlines()
    assert lines[0].split() == ["Total", "52364"]
    return np.array([int(l.split()[0]) for l in lines[1:]], int)


def path(code):
    return base / "selected" / f"{code}.json.gz"


def ground(b, rec):
    rows, _, _, eave, base = rec
    low, _, high = b.q[rows[0][0]]["uv"][:, 1].astype(float)
    if low >= 0 or high <= 0 or not np.isfinite(low + high):
        return base + 1.6
    return base + (eave - base) * (-low / (high - low))


def lawful(g, model, rec, baseY, level):
    tops, roof, _gables, _ = model
    if not len(roof) or not np.all(np.isfinite(roof)) or not np.all(np.isfinite(tops)):
        return "nonfinite"
    a, b, c = roof.transpose(1, 0, 2)
    cr = np.cross(b - a, c - a)
    flat = np.abs(cr[:, 1])
    if abs(flat.sum() * 0.5 - g.area) > max(0.006, g.length * 0.0018):
        return "coverage"
    if np.min(tops) < baseY + 1.18 or roof[:, :, 1].min() < baseY + 1.18:
        return "floor"
    if roof[:, :, 1].max() - baseY > max(76, rec[2] - baseY + 9):
        return "too high"
    # A direct fit can contain a vertical outlier, often a wall return
    # incorrectly attributed to the next parcel. Require evidence in the
    # same footprint before accepting a high spire or depressed wing.
    if roof[:, :, 1].max() > level.max() + 9 or roof[:, :, 1].min() < level.min() - 9:
        return "spike"
    return ""


def validate(b, rec, g, model, pts, levels, total, prop, data):
    if len(pts) < 5 or len(pts) < 0.32 * total:
        return "no probes", None
    reject = lawful(g, model, rec, ground(b, rec), levels)
    if reject:
        return reject, None
    m = assess(b.xyz[rec[1]], model[1], pts, levels)
    if m:
        m["coverage"] = len(pts) / total
    return reason(m, prop, data), m


def choose(code, b, field):
    started = time.monotonic()
    roofs = load(fitted(code))
    current = load(index / f"{code}.matched.gz")
    reason0 = json.loads((base / "shapes" / f"{code}.rejected.json").read_text())
    out = []
    accepted = {}
    stats = Counter()
    excluded = np.zeros(len(b.q), bool)
    for i in gullies():
        start, n = b.table[i][:2]
        excluded[start : start + n] = True
    for key, prop, g, geo in plots(code):
        r = current.get(key)
        if r is None:
            continue
        pos = g.centroid
        record = {
            "key": key,
            "x": pos.x,
            "z": pos.y,
            "area": g.area,
            "band": prop["band"],
            "old": r[2],
            "eave": r[3],
        }
        choice = reason0.get(key, "other")
        if excluded[r[1]].any() or excluded[r[0]].any():
            record["reason"] = "gallery"
            out.append(record)
            stats["gallery"] += 1
            continue
        pts, levels, total = samples(g, field)
        if len(pts) < 12 or len(pts) < 0.5 * total:
            pts, levels, total = samples(g, field, 0.39)
        if len(pts) < 5 or len(pts) < 0.32 * total:
            record["reason"] = "no probes"
            out.append(record)
            stats["no probes"] += 1
            continue
        if key in roofs:
            data = roofs[key]
            try:
                model = direct(g, geo, data, r, prop["band"])
            except (ValueError, TypeError, FloatingPointError):
                model = None
            if model is not None:
                choice, m = validate(b, r, g, model, pts, levels, total, prop, data)
                if choice == "accepted":
                    choice = "survey"
                    accepted[key] = [choice, None]
            else:
                choice = "floor"
        record["initial"] = choice
        if (
            choice not in ("survey", "already accurate", "no probes")
            and len(pts) >= 9
            and len(pts) >= 0.58 * total
        ):
            fit = simple.propose(g, pts, levels)
            if fit is not None:
                method, params = fit
                try:
                    payload = simple.build(g, params)
                except (ValueError, sh.GEOSException):
                    payload = None
                if payload is not None:
                    model, _pitches = payload
                    verdict, m = validate(b, r, g, model, pts, levels, total, prop, {})
                    if verdict == "accepted" and m["a"] > m["b"] + 0.12:
                        choice = method
                        accepted[key] = fit
        record["reason"] = choice
        if key in accepted:
            record.update(m)
            record["faces"] = len(model[1])
            record["min_top"] = model[0].min()
            record["top"] = model[1][:, :, 1].max()
            record["low"] = model[1][:, :, 1].min()
        stats[choice] += 1
        out.append(record)
    save_qa(code, out)
    target = path(code)
    tmp = target.with_suffix(".tmp")
    tmp.write_bytes(
        gzip.compress(
            json.dumps(accepted, sort_keys=True, separators=(",", ":")).encode(),
            compresslevel=3,
            mtime=0,
        )
    )
    tmp.replace(target)
    print(
        code,
        round(time.monotonic() - started, 1),
        len(accepted),
        "of",
        len(out),
        dict(stats),
        flush=True,
    )


def save_qa(code, records):
    p = base / "proof" / f"{code}.csv"
    tmp = p.with_suffix(".tmp")
    with tmp.open("w") as f:
        cols = [
            "key",
            "x",
            "z",
            "area",
            "band",
            "reason",
            "initial",
            "samples",
            "coverage",
            "a",
            "b",
            "a3",
            "b3",
            "pa",
            "pb",
            "pz",
            "a90",
            "b90",
            "faces",
            "min_top",
            "old",
            "eave",
            "top",
            "low",
        ]
        w = csv.DictWriter(f, fieldnames=cols)
        w.writeheader()
        for row in records:
            w.writerow(
                {
                    k: round(float(v), 5) if isinstance(v, float) else v
                    for k, v in row.items()
                }
            )
    tmp.replace(p)
