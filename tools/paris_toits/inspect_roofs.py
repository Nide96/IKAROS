"""Inspect the actual float32 pitches against the median return in half-metre cells."""

import csv
import gzip
import json
import time
from collections import Counter

import numpy as np

from . import choose, refine, simple
from .blocks import index
from .fit import fitted
from .match import plots
from .quality import assess, direct, load
from .returns import probes
from .settings import base


def checked(code):
    return base / "verified" / f"{code}.json.gz"


def reconstruct(g, geo, source, r, prop, rule):
    kind, args = rule
    if kind in ("survey", "bounded", "rechecked"):
        shape = refine.bounded(source, args)
        model = direct(g, geo, shape, r, prop["band"])
        if model is not None:
            return model, shape["pitches"]
        return
    return simple.build(g, args)


def check(b, r, g, info, model, method):
    points, level = probes(g)
    if len(points) < 10:
        return "sparse", None
    step = max(0.48, np.sqrt(g.area / 960))
    coverage = min(len(points) * step * step / g.area, 1.0)
    if coverage < 0.22:
        return "sparse", None
    roof = np.asarray(model[1], dtype=np.float32)
    a0, b0, c0 = roof.transpose(1, 0, 2)
    projected = np.abs(np.cross(b0 - a0, c0 - a0)[:, 1]).sum(dtype=float) * 0.5
    if abs(projected - g.area) > max(0.025, g.length * 0.002):
        return "outline", None
    m = assess(b.xyz[r[1]], roof, points, level)
    if m is None:
        return "coverage", None
    if m["a"] < m["b"]:
        return "not improved", None
    if m["b"] > 0.83 or m["b90"] > 1.82 or m["b3"] > max(1, 0.073 * m["samples"]):
        return "mismatch", None
    if m["b3"] > m["a3"] + 0.02 * m["samples"]:
        return "surface loss", None
    if m["pz"] < 0.45 and m["pb"] > 1.05:
        return "terrace", None
    if m["pz"] > 2.2 and m["pb"] < 0.50:
        return "lost slope", None
    if float(info["b"]) > float(info["a"]):
        return "grid", None
    m["coverage"] = coverage
    return "kept", m


def inspect(code, b):
    start = time.monotonic()
    keys = load(choose.path(code))
    extra = load(refine.selected(code))
    assert set(keys).isdisjoint(extra)
    keys.update(extra)
    info = {}
    for folder in ("proof", "recheck"):
        with (base / folder / f"{code}.csv").open() as f:
            info.update({r["key"]: r for r in csv.DictReader(f)})
    current = load(index / f"{code}.matched.gz")
    roofs = load(fitted(code))
    passed = {}
    lost = {}
    counts = Counter()
    stats = Counter()
    with (base / "verified" / f"{code}.csv").open("w") as stream:
        writer = csv.DictWriter(
            stream,
            fieldnames=[
                "key",
                "band",
                "x",
                "z",
                "method",
                "area",
                "samples",
                "coverage",
                "a",
                "b",
                "pa",
                "pb",
                "pz",
                "a3",
                "b3",
                "a90",
                "b90",
                "old",
                "pitched",
                "before_height",
                "top",
                "low",
            ],
        )
        writer.writeheader()
        for key, prop, g, geo in plots(code):
            if key not in keys:
                continue
            rule = keys[key]
            r = current[key]
            result = reconstruct(g, geo, roofs.get(key), r, prop, rule)
            if result is None:
                raise ValueError(f"Bad profile {key}")
            model, _pitches = result
            label, m = check(b, r, g, info[key], model, rule[0])
            counts[label] += 1
            if label != "kept":
                lost[key] = label
                continue
            passed[key] = rule
            roof = model[1]
            y = roof[:, :, 1]
            ab = roof[:, 1] - roof[:, 0]
            ac = roof[:, 2] - roof[:, 0]
            n = np.cross(ab, ac)
            projected = 0.5 * np.abs(n[:, 1])
            slope = np.abs(n[:, 1]) < 0.98058 * np.linalg.norm(n, axis=1)
            area = projected[slope].sum()
            record = dict(
                m,
                key=key,
                band=prop["band"],
                method=rule[0],
                x=g.centroid.x,
                z=g.centroid.y,
                area=g.area,
                old=int(r[2] == r[3]),
                before_height=r[2],
                top=y.max(),
                low=y.min(),
                pitched=area / g.area,
            )
            writer.writerow(
                {
                    k: round(float(v), 6) if isinstance(v, float) else v
                    for k, v in record.items()
                }
            )
            stats["a"] += m["samples"] * m["a"]
            stats["b"] += m["samples"] * m["b"]
            stats["samples"] += m["samples"]
    (base / "verified" / f"{code}.excluded.json").write_text(json.dumps(lost))
    dest = checked(code)
    tmp = dest.with_suffix(".tmp")
    tmp.write_bytes(
        gzip.compress(
            json.dumps(passed, sort_keys=True, separators=(",", ":")).encode(),
            compresslevel=2,
            mtime=0,
        )
    )
    tmp.replace(dest)
    print(
        code,
        round(time.monotonic() - start, 1),
        len(passed),
        "of",
        len(keys),
        dict(counts),
        [round(stats[x] / max(1, stats["samples"]), 3) for x in "ab"],
        flush=True,
    )
