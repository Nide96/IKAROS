"""Second opinion from individual class-6 returns for unresolved lots."""

import csv
import gzip
import json
import time
from collections import Counter

import numpy as np
import shapely as sh

from . import simple
from .blocks import index
from .choose import ground, lawful
from .fit import fitted
from .match import plots
from .quality import assess, direct, load, samples
from .returns import probes
from .settings import base


def selected(code):
    return base / "recheck" / f"{code}.json.gz"


def bounded(data, clip):
    if not clip:
        return data
    v = np.array(data["xyz"])
    v[:, 1] = np.clip(v[:, 1], *clip)
    return dict(data, xyz=v.tolist())


def reconsider(data, g, rec, floor, levels):
    # Reject large or unsupported changes. At most ten percent of a roof
    # (and never more than 95 square metres) may have a bad extremity.
    p = np.asarray(data["xyz"])[data["roof"]] * 0.001
    y = p[:, :, 1] - 26.9
    lo = max(floor + 1.24, rec[-1] + 2.84)
    hi = floor + max(75.6, rec[2] - floor + 8.94)
    ref = np.quantile(levels, [0.002, 0.998])
    if y.min() < ref[0] - 7.5:
        lo = max(lo, ref[0] - 0.75)
    if y.max() > ref[1] + 7.5:
        hi = min(hi, ref[1] + 0.86)
    if lo > hi or (y.min() >= lo and y.max() <= hi):
        return None
    clipped = np.any((y < lo) | (y > hi), axis=1)
    cr = abs(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0])[:, 1]) * 0.5
    if cr[clipped].sum() > min(0.10 * g.area, 95):
        return None
    return [int(np.ceil((lo + 26.9) * 1000)), int(np.floor((hi + 26.9) * 1000))]


def test(g, rec, floor, b, model, xy, h, dense):
    if model is None:
        return
    if lawful(g, model, rec, floor, h):
        return
    m = assess(b.xyz[rec[1]], model[1], xy, h)
    if not m:
        return
    if m["a"] - m["b"] < 0.16:
        return
    if (
        m["b"] > 0.43
        or m["b90"] > 0.80
        or m["b3"] > 0.038 * m["samples"]
        or m["b3"] > m["a3"] + 0.009 * m["samples"]
    ):
        return
    if m["pz"] < 0.54 and m["pb"] > 1.05:
        return
    if m["pz"] > 1.60 and m["pb"] < 0.50:
        return
    if m["pa"] < 0.2 and m["pb"] < 0.25 and m["a"] < 0.28:
        return
    # The raw observations must also agree with the original metre survey,
    # where enough well-supported comparison cells exist.
    pts, levels, _total = dense
    if len(pts) >= 9:
        common = assess(b.xyz[rec[1]], model[1], pts, levels)
        if common and (
            common["b"] > 0.95
            or common["b"] > common["a"] + 0.01
            or common["b90"] > 1.8
        ):
            return
    return m


def more(code, b, field):
    started = time.monotonic()
    with (base / "proof" / f"{code}.csv").open(newline="") as stream:
        table = csv.DictReader(stream)
        cols = table.fieldnames
        rejects = {
            row["key"]: row
            for row in table
            if not row["a"]
            and row["reason"] not in ("gallery", "already accurate", "coverage")
        }
    current = load(index / f"{code}.matched.gz")
    roofs = load(fitted(code))
    out = {}
    extras = []
    hist = Counter()
    for key, prop, g, geo in plots(code):
        if key not in rejects:
            continue
        rec = current[key]
        xy, h = probes(g)
        step = max(0.48, np.sqrt(g.area / 960))
        coverage = min(1.0, len(h) * step * step / g.area)
        if len(h) < 15 or coverage < 0.32 or np.ptp(h) > 140:
            continue
        floor = ground(b, rec)
        grid = samples(g, field)
        valid = None
        if key in roofs:
            data = roofs[key]
            clip = reconsider(data, g, rec, floor, h)
            try:
                model = direct(g, geo, bounded(data, clip), rec, prop["band"])
            except (TypeError, ValueError, FloatingPointError):
                model = None
            valid = test(g, rec, floor, b, model, xy, h, grid)
            if valid:
                row = ["bounded" if clip else "rechecked", clip]
        if valid is None and coverage >= 0.45:
            trial = simple.propose(g, xy, h)
            if trial:
                kind, params = trial
                try:
                    payload = simple.build(g, params)
                except (ValueError, sh.GEOSException):
                    payload = None
                if payload is not None:
                    model, _pitches = payload
                    valid = test(g, rec, floor, b, model, xy, h, grid)
                    if valid:
                        row = [kind, params]
        if valid:
            out[key] = row
            record = rejects[key].copy()
            hist[record["reason"]] += 1
            record.update(valid)
            record.update(
                reason=row[0],
                initial=rejects[key]["reason"],
                coverage=coverage,
                faces=len(model[1]),
                min_top=model[0].min(),
                top=model[1][:, :, 1].max(),
                low=model[1][:, :, 1].min(),
            )
            extras.append(record)
    p = base / "recheck" / f"{code}.csv"
    with p.open("w") as stream:
        writer = csv.DictWriter(stream, fieldnames=cols)
        writer.writeheader()
        for row in extras:
            writer.writerow(row)
    dest = selected(code)
    tmp = dest.with_suffix(".tmp")
    tmp.write_bytes(
        gzip.compress(
            json.dumps(out, sort_keys=True, separators=(",", ":")).encode(),
            compresslevel=2,
            mtime=0,
        )
    )
    tmp.replace(dest)
    print(
        code,
        round(time.monotonic() - started, 1),
        len(out),
        "of",
        len(rejects),
        dict(hist),
        dict(Counter(q[0] for q in out.values())),
        flush=True,
    )
