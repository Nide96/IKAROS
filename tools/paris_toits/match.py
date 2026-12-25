import gzip
import json
from collections import Counter, defaultdict

import numpy as np
import shapely as sh
from shapely.geometry import shape

from .blocks import Blocks, index
from .city import inputs
from .lots import tolocal


def outline(g, dtype="f8"):
    rings = [np.array(r.coords, dtype=dtype)[:-1] for r in (g.exterior, *g.interiors)]
    p = np.vstack(rings)
    ends = np.cumsum([len(r) for r in rings], dtype=np.uint32)
    adj = np.roll(np.arange(len(p)), -1)
    adj[ends - 1] = np.r_[0, ends[:-1]]
    return p, adj


def groups(seq, values):
    idx = seq[np.argsort(values[seq], kind="stable")]
    unique, offset = np.unique(values[idx], return_index=True)
    return {k: v for k, v in zip(unique, np.split(idx, offset[1:]))}


def plots(code):
    raw = json.loads(gzip.decompress((inputs / f"{code}.json.gz").read_bytes()))
    for f in json.loads((inputs / f"{code}.geojson").read_bytes())["features"]:
        props = f["properties"]
        key = props["key"]
        yield key, props, sh.from_wkb(raw[key]), tolocal(shape(f["geometry"]))


class Matcher:
    def __init__(self):
        b = self.blocks = Blocks()
        # The lower-left corner and the opposite corner occur in both
        # triangles of every wall. Every directed edge identifies one facade.
        low = np.flatnonzero((b.layers == 1) & np.isin(b.ids, [0, 3, 15, 27]))
        a = b.uv[low]
        y = b.y[low]
        ok = (y[:, 0] < y[:, 2]) & (
            ((a[:, 1] == a[:, 2]).all(1) & (y[:, 1] == y[:, 0]))
            | ((a[:, 0] == a[:, 2]).all(1) & (y[:, 1] == y[:, 2]))
        )
        self.lookup = {}
        self.extra = defaultdict(list)
        for i, k in zip(
            low[ok], np.ascontiguousarray(a[ok, :2]).reshape(-1, 4).view("V16").ravel()
        ):
            key = k.tobytes()
            if key in self.lookup:
                self.extra[key].append(i)
            else:
                self.lookup[key] = i
        self.roof = np.flatnonzero(
            (b.layers == 1) & np.isin(b.ids, [10, 16]) & (b.q["tag"][:, 0] < 128)
        )
        self.low = b.y.min(axis=1)
        self.high = b.y.max(axis=1)
        self.by_low = groups(self.roof, self.low)
        self.by_peak = groups(self.roof, self.high)
        self.used = np.zeros(len(b.q), bool)
        self.reason = Counter()
        self.matched = Counter()
        self.details = Counter()
        self.errors = []
        self.ref = []
        print(
            "edges",
            len(self.lookup),
            "additional",
            len(self.extra),
            "roof",
            len(self.roof),
            "altitudes",
            len(self.by_peak),
            flush=True,
        )

    def find(self, key, props, g):
        band = props["band"]
        b = self.blocks
        p, adj = outline(g, "f")
        if not len(p):
            return "outline"
        targets = np.stack([p, p[adj]], axis=1).reshape(-1, 4).view("V16").ravel()
        i0 = [self.lookup.get(k.tobytes(), -1) for k in targets]
        if -1 in i0:
            nf = i0.count(-1)
            if band == 0 and nf == len(targets) and (len(p) > 6 or g.area > 52):
                self.ref.append((key, *g.centroid.coords[0]))
            return "absent" if nf == len(targets) else "incomplete"
        groups_ = [[i, *self.extra.get(k.tobytes(), ())] for i, k in zip(i0, targets)]
        if any(len(entries) != 2 for entries in groups_):
            pair = next((e for e in groups_ if len(e) == 2), None)
            if pair is None:
                return "ambiguous"
            lo, hi = b.y[pair[0], 0], b.y[pair[0], 2]
            groups_ = [
                [i for i in rows if b.y[i, 0] == lo and b.y[i, 2] == hi]
                for rows in groups_
            ]
            if any(len(e) != 2 for e in groups_):
                return "ambiguous"
        rows = np.array(groups_)
        wall_y = b.y[rows]
        if np.ptp(wall_y[:, :, 0]) > 0.005 or np.ptp(wall_y[:, :, 2]) > 0.005:
            return "wall level"
        if np.any(self.used[rows]):
            return "occupied wall"
        wall = wall_y[0, 0, 2]
        starter = self.by_low.get(wall)
        if starter is None:
            return "missing top"
        if np.ptp(self.high[starter]) == 0:
            peak = self.high[starter[0]]
        else:
            if band:
                # The first corner can touch only horizontal triangles of the
                # lower ledge. Find the adjoining pitches anywhere in the lot.
                uv = b.uv[starter]
                close = ((uv >= p.min(0) - 0.001) & (uv <= p.max(0) + 0.001)).all(
                    (1, 2)
                )
                touch = close & sh.contains_xy(g, *uv.mean(1).T)
            else:
                touch = (b.uv[starter] == p[0]).all(2).any(1)
            if not np.any(touch):
                return "missed"
            peak = self.high[starter[touch]].max()
        roofs = self.by_peak[peak]
        if wall != peak:
            roofs = roofs[(self.low[roofs] == wall) | (self.low[roofs] == peak)]
        else:
            roofs = roofs[self.low[roofs] == peak]
        if band and wall != peak:
            roofs = np.r_[roofs, starter[self.high[starter] == wall]]
        if not len(roofs):
            return "empty"
        # Bound the face group; courtyard rings and steep mansard planes
        # may be concave and their centroids outside the footprint.
        pad = 0 if band else 3.2
        a = b.uv[roofs]
        take = ((a >= p.min(0) - pad - 0.001) & (a <= p.max(0) + pad + 0.001)).all(
            (1, 2)
        )
        roofs = roofs[take]
        a = a[take]
        if len(roofs) < 1:
            return "projection"
        # Compare actual packed edge positions, not approximate city-space samples.
        if not band:
            live = (
                ((b.ids[roofs] == 16) & (self.low[roofs] == wall))
                if wall < peak
                else np.ones(len(roofs), bool)
            )
            if wall < peak:
                edges = a[live][b.y[roofs[live], 1] == wall, :2]
                if len(edges) != len(p):
                    return "slope count"
                expected = set(map(bytes, targets))
                actual = set(
                    map(
                        bytes,
                        np.ascontiguousarray(edges).reshape(-1, 4).view("V16").ravel(),
                    )
                )
                if actual != expected:
                    return "slope boundary"
            elif len(a) == 0:
                return "no cap"
        # Projected area of both original eaves and replacement is checked.
        u = a.astype(float)
        e = u[:, 1] - u[:, 0]
        f = u[:, 2] - u[:, 0]
        area = np.abs(e[:, 0] * f[:, 1] - e[:, 1] * f[:, 0]) * 0.5
        lim = max(0.05, g.length * 0.00085)
        if abs(area.sum() - g.area) > lim:
            # The legacy cap is sometimes shifted homothetically toward a
            # centroid outside a concave lot. Verify its actual boundary.
            if band or wall == peak:
                return "area"
            rim = b.ids[roofs] == 16
            if rim.sum() != 2 * len(p):
                return "mixed"
            cap_area = area[~rim].sum()
            if cap_area > g.area + 0.1 or cap_area < g.area * 0.39:
                return "cap area"
            contour = u[rim][:, 2]
            vertices = set(
                map(bytes, np.ascontiguousarray(contour, "f").view("V8").ravel())
            )
            if (
                not set(map(bytes, a[~rim].reshape(-1, 2).copy().view("V8").ravel()))
                <= vertices
            ):
                return "extra cap"
        if self.used[roofs].any():
            return "occupied cap"
        # Avoid replacing a photo project or entrance with an anonymous facade.
        if band and (
            not np.all(b.bands[rows] == band) or not np.all(b.bands[roofs] == band)
        ):
            return "protected"
        self.used[rows] = True
        self.used[roofs] = True
        self.matched[(band, "sloping" if peak > wall else "flat")] += 1
        self.details[(band, "roof")] += len(roofs)
        return [
            rows.tolist(),
            roofs.tolist(),
            float(peak),
            float(wall),
            float(wall_y[0, 0, 0]),
        ]

    def run(self, groups):
        for code in groups:
            success = {}
            rejected = {}
            for key, props, g, _ in plots(code):
                r = self.find(key, props, g)
                if isinstance(r, str):
                    self.reason[(props["band"], r)] += 1
                    rejected[key] = r
                else:
                    success[key] = r
            (index / f"{code}.matched.gz").write_bytes(
                gzip.compress(
                    json.dumps(success, separators=(",", ":")).encode(),
                    compresslevel=2,
                    mtime=0,
                )
            )
            (index / f"{code}.other.json").write_text(json.dumps(rejected))
            print(code, len(success), len(rejected), flush=True)
        print("by lot", self.matched, "removed", self.details, flush=True)
        print(self.reason, flush=True)
        (index / "missing.json").write_text(json.dumps(self.ref))
