"""Build the exact roof, UVs and contact triangles for each accepted lot."""

import json
import time
from collections import Counter

import numpy as np
import paris_fronts as facade
import paris_pack as pack
import shapely as sh
from scipy.spatial import cKDTree

from .blocks import VERTEX, Blocks, index
from .choose import ground
from .daylight import lights
from .fit import fitted
from .inspect_roofs import checked as selected
from .inspect_roofs import reconstruct
from .match import plots
from .quality import elevation, load, walls
from .settings import base


def destination(code):
    return base / "delivery" / f"{code}.npz"


def pigments(b, roof, w, prop, model):
    entries = roof[b.ids[roof] == 10]
    tint = b.q["rgb"][w[0, 0], 0]
    color = b.q["rgb"][entries[0] if len(entries) else roof[0], 0]
    finish = prop["finish"].split(",")
    slope = color
    if "2" in finish or "1" in finish:
        slope = facade.SLATE if "2" in finish else facade.TILE
        if "3" not in finish:
            color = slope
    elif "4" in finish and np.ptp(model[1][:, :, 1]) < 0.8:
        color = facade.TERRACE
    return color, slope, tint


def allocation(b, indices, roof):
    # Reuse the exact sector IDs, even if a large courtyard straddles the
    # edge of a previous district. No second roof exists underneath it.
    home = b.blocks(indices)
    if np.min(home) == np.max(home):
        return np.full(len(roof), home[0], dtype="i4")
    center = b.uv[indices].mean(1)
    target = roof["p"].mean(1)[:, [0, 2]]
    _d, idx = cKDTree(center).query(target)
    result = home[idx].copy()
    unique, counts = np.unique(result, return_counts=True)
    for i in np.setdiff1d(home, unique):
        # Even a tiny remnant must have a valid ID in IKS3. Put the nearest
        # new triangle there if it has no representative after subdivision.
        free = np.where(np.isin(result, unique[counts > 1]))[0]
        if len(free) == 0:
            break
        ref = target[free] - center[home == i].mean(0)
        t = free[np.argmin((ref * ref).sum(1))]
        counts[unique == result[t]] -= 1
        result[t] = i
    return result.astype("i4")


class Cornices:
    def __init__(self):
        a = np.load(index / "balconies.npy", mmap_mode="r")
        self.rows = a[:, 0].astype(int)
        self.walls = a[:, 1].astype(int)
        self.level = a[:, 2].astype(int)
        self.origin = a[:, 3]
        self.first = np.bincount(self.walls, minlength=int(self.walls.max()) + 1)
        self.first = np.r_[0, np.cumsum(self.first)]

    def translate(self, b, w, base_y, high, floors):
        # A pair may be stored in opposite order on either side of a tile.
        owner = w[np.arange(len(w)), (b.y[w[:, 0], 0] != b.y[w[:, 0], 1]).astype(int)]
        a = self.first[np.minimum(owner, len(self.first) - 1)]
        z = self.first[np.minimum(owner + 1, len(self.first) - 1)]
        if not (z > a).any():
            return ()
        strips = np.flatnonzero(z > a)
        tall = strips[high[strips] - base_y >= 6.59]
        floors[tall] = np.maximum(floors[tall], 3)
        face = np.repeat(strips, (z - a)[strips])
        k = np.concatenate([np.arange(a[t], z[t]) for t in strips])
        n = floors[face]
        rise = (high[face] - base_y) / n
        # On a newly measured three-storey building distinguish the two
        # balcony rows. The cornice is an independent, rigid stone beam.
        level = self.level[k]
        amount = np.where(
            level == 0,
            high[face] - 0.15,
            base_y + rise * np.where(level == 2, np.clip(n - 2, 1, 2), n - 1),
        )
        # A dropped rear wing may now have fewer storeys. Retire only rows
        # without an upper storey and their rails. Keep the cornice.
        supported = (
            (level == 0) | ((n >= 2) & (level == 2)) | ((n >= 3) & (level == -1))
        )
        return (
            self.rows[k[supported]],
            (amount - self.origin[k])[supported],
            self.rows[k[~supported]],
        )


class Chimneys:
    def __init__(self):
        a = np.load(index / "chimneys.npz")
        self.rows = a["indices"]
        self.start = a["offset"]
        self.mid = a["centers"]
        self.east = a["east"]
        self.broken = a["broken"]
        self.where = cKDTree(self.mid[:, [0, 2]])

    def mount(self, b, g, peak, roof, band):
        if band == 2 or g.area < 90:
            return []
        box = np.array(g.bounds).reshape(2, 2)
        candidates = np.asarray(
            self.where.query_ball_point(
                box.mean(0), np.linalg.norm(box[1] - box[0]) * 0.501
            ),
            int,
        )
        if not len(candidates):
            return []
        candidates = candidates[
            (abs(self.mid[candidates, 1] - peak) < 0.006)
            & (self.east[candidates] == bool(band))
            & ~self.broken[candidates]
        ]
        if not len(candidates):
            return []
        out = []
        for k in candidates:
            x, _, z = self.mid[k]
            if not sh.contains_xy(g, x, z):
                continue
            rows = self.rows[self.start[k] : self.start[k + 1]]
            source = b.q[rows]
            y = source["p"][:, :, 1]
            bottom = float(y.min())
            crown = peak + (0.93 if band else 1.195)
            feet = source["p"][abs(y - bottom) < 0.001][:, [0, 2]]
            feet = np.unique(feet, axis=0)
            hits = elevation(roof, np.vstack([[x, z], feet]))
            if not np.isfinite(hits[0]):
                continue
            support = hits[0]
            # Extend the brickwork into the roof. Never stretch the clay pots
            # or extend a chimney down an entire flight on a stepped roof.
            hits = hits[np.isfinite(hits) & (abs(hits - support) < 1.9)]
            low = min(support - 0.23, hits.min() - 0.08)
            top = max(support + (1.02 if band else 1.18), hits.max() + 0.49)
            target = source.copy()
            target["p"][:, :, 1] = np.where(
                abs(y - bottom) < 0.003, low, y.astype(float) + (top - crown)
            )
            out.append((rows, target, support - peak))
        return out


class Assign:
    def __init__(self):
        self.b = Blocks()
        self.c = Cornices()
        self.h = Chimneys()

    def bake(self, code):
        b = self.b
        start = time.monotonic()
        current = load(index / f"{code}.matched.gz")
        roofs = load(fitted(code))
        choices = load(selected(code))
        colors = json.loads((index / (code + ".rgb.json")).read_text())
        result = {
            key: []
            for key in ("id", "overwrite", "erase", "area", "mesh", "bar", "shift")
        }
        applied = {}
        issues = Counter()
        for key, prop, g, geo in plots(code):
            if key not in choices:
                continue
            rec = current[key]
            w, r, peak, eave, bottom = walls(rec)
            model, pitches = reconstruct(
                g, geo, roofs.get(key), rec, prop, choices[key]
            )
            tops, roof, _gables, _ = model
            floor = ground(b, rec)
            v = b.q["uv"][w[:, 0], 2, 1].astype(float)
            rise = (tops - floor) / np.maximum(1, v)
            floors = np.where(
                (rise >= 2.33) & (rise <= 4.65),
                v,
                np.maximum(1, np.rint((tops - floor) / 3.17)),
            )
            attachments = self.c.translate(b, w, floor, tops, floors)
            if np.min(tops) - floor < 1.17:
                issues["bad eave"] += 1
                continue
            # Preserve the width, number of bays, material, window seed and
            # original ground penetration of every existing facade.
            walls_out = b.q[w].copy()
            mask = walls_out["p"][:, :, :, 1] == eave
            assert np.all(mask.sum((1, 2)) == 3)
            walls_out["p"][:, :, :, 1] = np.where(mask, tops[:, None, None], bottom)
            sub = (bottom - floor) * floors / (tops - floor)
            walls_out["uv"][:, :, :, 1] = np.where(
                mask, floors[:, None, None], sub[:, None, None]
            )
            color, slope, tint = pigments(b, r, w, prop, model)
            new = (
                pack.surveyed_mesh(
                    model,
                    pitches,
                    color,
                    slope,
                    tint,
                    detailing=lights(colors.get(key), prop, peak - floor),
                )
                .view(VERTEX)
                .reshape(-1, 3)
            )
            if (
                not len(new)
                or not np.isfinite(new["p"]).all()
                or not np.isfinite(new["uv"]).all()
                or not (new["id"][:, 0] == 10).any()
            ):
                issues["invalid mesh"] += 1
                continue
            if not np.isfinite(walls_out["uv"]).all():
                raise ValueError(key)
            homes = allocation(b, r, new)
            mounts = self.h.mount(b, g, peak, roof, prop["band"])
            if len(mounts) > 1:
                issues["uncertain stack"] += 1
                continue
            if attachments:
                result["bar"].append(attachments[0])
                result["shift"].append(attachments[1])
                result["erase"].append(attachments[2])
                issues["unsupported trim faces"] += len(attachments[2])
            for indices, target, change in mounts:
                result["id"].append(indices)
                result["overwrite"].append(target)
            result["id"].append(w.reshape(-1))
            result["overwrite"].append(walls_out.reshape(-1, 3))
            result["erase"].append(r)
            result["area"].append(homes)
            result["mesh"].append(new)
            applied[key] = (
                len(r),
                len(new),
                len(mounts),
                len(attachments[0]) if attachments else 0,
                float(mounts[0][2]) if mounts else None,
            )
        arrays = {}
        for label, rows in result.items():
            arrays[label] = (
                np.concatenate(rows)
                if rows
                else np.array([], dtype=float if label == "shift" else int)
            )
        assert len(np.unique(arrays["id"])) == len(arrays["id"])
        assert len(np.unique(arrays["bar"])) == len(arrays["bar"])
        dest = destination(code)
        tmp = dest.with_suffix(".tmp.npz")
        np.savez(tmp, **arrays)
        dest.with_suffix(".json").write_text(
            json.dumps(applied, separators=(",", ":"), sort_keys=True)
        )
        tmp.replace(dest)
        print(
            code,
            round(time.monotonic() - start, 1),
            len(applied),
            "of",
            len(choices),
            "roofs",
            len(arrays["erase"]),
            len(arrays["mesh"]),
            "mounts",
            sum(row[2] for row in applied.values()),
            "edits",
            len(arrays["bar"]),
            dict(issues),
            flush=True,
        )
