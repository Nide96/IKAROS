"""Generate distant terrain only outside the playable bands. Old seams remain exact."""

import json

import numpy as np
import shapely as s
from old import X0, X1, Z0, Z1, D, shape, tiles
from paris_architecture import VERTEX
from paris_est68.ground import relief
from paris_faubourg import emit
from paris_pack import mesh
from scipy import ndimage as ndi
from scipy.interpolate import RBFInterpolator
from scipy.spatial import Delaunay


def inputs():
    parks = []
    lots = []
    for row in (D / "plots.jsonl").open():
        d = json.loads(row)
        t = d["tags"]
        p = s.from_wkt(d["wkt"])
        if not p.is_valid:
            p = s.make_valid(p)
        if "building" in t:
            if t["building"] in (
                "no",
                "roof",
                "bridge",
                "carport",
                "ruins",
                "construction",
                "boat",
            ):
                continue
            if t.get("location") == "underground" or t.get("layer", "").startswith("-"):
                continue
            if shape.intersects(p) and p.area > 30:
                lots.append((p, d))
        elif p.area > 300 and (
            t.get("natural") in ("grassland", "wood", "scrub")
            or t.get("landuse")
            in ("meadow", "grass", "cemetery", "forest", "recreation_ground")
            or t.get("leisure") in ("park", "garden")
        ):
            parks.append(p)
    green = s.union_all(parks) & shape
    s.prepare(green)
    print("OSM", len(lots), "lots", len(parks), "parks", round(green.area), flush=True)
    return lots, green


class Terrain:
    def __init__(self, pins, river, green):
        self.pins = pins
        self.river = river
        self.green = green
        self.lidar = {}
        for sign, js in [(-1, [6867, 6866, 6865]), (1, [6860, 6859, 6858])]:
            root = [
                (D.parent / "terrain" if j in (6865, 6860) else D)
                / f"points-654-{j}.npz"
                for j in js
            ]
            z0 = 6862100 - js[0] * 1000
            for key in ("ground", "roof", "plants"):
                a = np.vstack([np.load(f)[key] for f in root])
                if key == "ground":
                    a = relief(a)
                else:
                    a = a.astype("f") * 0.01 - 26.9
                self.lidar[sign, key] = (z0, a)
        # Sparse control values guide the inferred terrain outside the western kilometre.
        # These are scenery heights, never surveyed or used for new spawn points.
        fringe = [
            (7100, -4100, 24),
            (7100, -3470, 35),
            (7100, -3020, 47),
            (7100, -2650, 62),
            (7710, -4100, 26),
            (7700, -3480, 35),
            (7940, -2950, 60),
            (8120, -2640, 84),
            (8320, -4020, 34),
            (8500, -3470, 45),
            (8850, -3060, 71),
            (9000, -2460, 92),
            (9150, -1470, 55),
            (9600, -1930, 74),
            (10240, -2300, 78),
            (10240, -3900, 54),
            (7040, 2560, 10),
            (7330, 3160, 7),
            (7730, 3530, 9),
            (7650, 4050, 11),
            (8230, 3700, 15),
            (9590, 4020, 19),
            (9890, 2580, 22),
            (10240, 3030, 22),
            (8350, 2570, 15),
            (8580, 3160, 16),
            (7040, 4020, 18),
        ]
        anchors = {(x, z): h for x, z, h in fringe}
        for (x, z), h in pins.items():
            if h > 0 and (x % 128 == 0 and z % 128 == 0):
                anchors[int(x), int(z)] = float(h)
        for z in [*range(-4096, -2304, 128), *range(2304, 4097, 128)]:
            z0, a = self.lidar[(1 if z > 0 else -1), "ground"]
            anchors[7080, z] = float(np.median(a[z - z0 - 10 : z - z0 + 11, 950:990]))
        xy = np.array(list(anchors.keys()))
        self.profile = RBFInterpolator(
            xy, np.array(list(anchors.values())), smoothing=7500.0
        )
        j, i = np.mgrid[Z0 : Z1 + 1 : 32, X0 : X1 + 1 : 32]
        self.raster = self.profile(np.column_stack((i.ravel(), j.ravel()))).reshape(
            i.shape
        )
        self.bank = np.vstack(
            [
                s.get_coordinates(
                    s.segmentize(
                        river.buffer(d).boundary & s.box(X0 - 12, 2280, X1, Z1 + 12),
                        4.0,
                    )
                )
                for d in (-0.43, 0.43)
            ]
        )

    def survey(self, x, z, key):
        x, z = np.broadcast_arrays(np.asarray(x), np.asarray(z))
        out = np.zeros(x.shape, "f")
        for k in (-1, 1):
            z0, a = self.lidar[k, key]
            ok = (x >= 6100) & (x < 7100) & (z >= z0) & (z < z0 + len(a))
            out[ok] = a[z[ok].astype(int) - z0, x[ok].astype(int) - 6100]
        return out

    def heights(self, x, z):
        x = np.asarray(x)
        z = np.asarray(z)
        h = ndi.map_coordinates(
            self.raster, [(z - Z0) / 32, (x - X0) / 32], order=1, mode="nearest"
        )
        weight = np.clip((7100.0 - x) / 60, 0, 1)
        if np.any(weight > 0):
            h += weight * (self.survey(x, z, "ground") - h)
        return np.maximum(h, 1.0)

    def tile(self, x, z):
        # A regular 32 m boundary is replaced by the exact neighbouring packed vertices.
        def line(a, b, swap=False):
            def pt(t):
                return (t, a) if swap else (a, t)

            on = (
                (
                    a in (X0, 8704)
                    and (
                        (a == X0 and (b < -2304 or b >= 2304))
                        or (a == 8704 and -2304 <= b < 2304)
                    )
                )
                if not swap
                else (
                    (abs(a) == 2304 and b < 8704) or (a in (-1024, 1792) and b >= 8704)
                )
            )
            if on:
                edge = [pt(t) for t in range(b, b + 129) if pt(t) in self.pins]
                for t in range(b, b + 129, 16):
                    if pt(t) not in self.pins and self.river.contains(s.Point(pt(t))):
                        edge.append(pt(t))
                assert pt(b) in edge and pt(b + 128) in edge, (x, z, a, b, swap, edge)
                return edge
            step = (
                8
                if ((a <= 8192 and b >= 2304) if not swap else (b < 8192 and a >= 2304))
                else 32
            )
            return [pt(t) for t in range(b, b + 129, step)]

        # Shared regular edges must select resolution from their own coordinates.
        # Both regions of the river-mask boundary use the same sampling level.
        edge = line(x, z) + line(x + 128, z) + line(z, x, True) + line(z + 128, x, True)
        step = 16 if (x < 7168 or -2816 <= z < -2304) else 32
        a = np.array(sorted(set(edge)), float)
        i, j = np.mgrid[x + step : x + 128 : step, z + step : z + 128 : step]
        a = np.vstack([a, np.column_stack([i.ravel(), j.ravel()])])
        if z >= 2304:
            b = self.bank
            pick = (
                (b[:, 0] > x + 0.015)
                & (b[:, 0] < x + 127.985)
                & (b[:, 1] > z + 0.015)
                & (b[:, 1] < z + 127.985)
            )
            if pick.any():
                a = np.unique(np.vstack([a, b[pick]]).astype("f"), axis=0).astype(float)
        u, v = a.T
        h = self.heights(u, v)
        if z >= 2304:
            h[s.contains_xy(self.river, u, v)] = -2.6
        for i, p in enumerate(map(tuple, a)):
            if p in self.pins:
                h[i] = self.pins[p]
        tint = 6 * np.sin(u * 0.047) * np.cos(v * 0.051)
        color = (
            np.where(
                s.contains_xy(self.green, u, v)[:, None], [88, 111, 66], [132, 128, 121]
            )
            + tint[:, None]
        )
        color[h < 0] = [53, 70, 78]
        tri = Delaunay(a).simplices
        xyz = np.column_stack([u, h, v])[tri]
        q = mesh(xyz, 0, color[tri], up=True).view(VERTEX).reshape(-1, 3)
        assert len(tri) == len(q)
        steep = (q["p"][:, :, 1].min(axis=1) <= 0) & (q["n"][:, 0, 1] < 78)
        q["id"][steep] = 20
        return q[q["p"][:, :, 1].max(axis=1) > 0]

    def emit(self, patch):
        n = 0
        for x, z in tiles:
            q = self.tile(x, z)
            if len(q):
                emit(patch, 0, q)
                n += len(q)
        print("Terrain", len(patch.records), "tiles", n, "faces", flush=True)
