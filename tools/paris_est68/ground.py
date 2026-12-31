"""Generate native 128 m ground tiles. Reuse packed neighbours at the three joins."""

import json

import numpy as np
import shapely as s
from paris_architecture import VERTEX
from paris_est68.existing import BANDS, EAST, WEST, ZONES
from paris_faubourg import emit
from paris_pack import DATUM, mesh
from PIL import Image
from scipy import ndimage as ndi
from scipy.spatial import Delaunay


def old_edges(rows):
    pins = {}
    for idx, kind, b, q, path in rows:
        if kind:
            continue
        for x, y, z in q["p"].reshape(-1, 3):
            if WEST <= x <= EAST and (x == WEST or z in (-1024, 1792)):
                assert pins.setdefault((int(x), int(z)), y) == y
                assert int(x) == x and int(z) == z
    return pins


def basin(folder):
    # Same BD TOPO polygons as paris_pack. A feature continues across the WFS query bounds.
    water = []
    for f in sorted(folder.glob("surface_hydro*.geojson")):
        for p in json.loads(f.read_text())["features"]:
            if p["properties"]["nature"] == "Ecoulement naturel":
                geo = s.force_2d(s.geometry.shape(p["geometry"]))
                water.append(
                    s.transform(geo, lambda v: (v - [647900, 6862100]) * [1, -1])
                )
    river = s.union_all(water)
    assert 35000 < (river & s.box(WEST, 1792, EAST, 2304)).area < 100000
    s.prepare(river)
    return river


def pixels(temp, field, band):
    north = band < 0
    j = 6865 if north else 6861
    grid = np.zeros((2000, 3000), np.uint16)
    for i in range(3):
        for k in range(2):
            f = temp / f"points-{654 + i}-{j - k}.npz"
            if f.exists():
                with np.load(f) as a:
                    grid[k * 1000 : (k + 1) * 1000, i * 1000 : (i + 1) * 1000] = a[
                        field
                    ]
    return grid


def relief(raw):
    """Filter isolated ground returns and interpolate between neighbouring road samples."""
    obs = raw > 0
    z = raw.astype("f") * 0.01 - DATUM
    z = np.where(obs, np.clip(z, 0.92, 135), 0)
    # Nearest-filled ground first prevents smoothers from fitting false hollows in courtyards.
    dist, near = ndi.distance_transform_edt(~obs, return_indices=True)
    tight = z[tuple(near)]
    med = ndi.median_filter(tight, 3)
    tight = np.where(abs(tight - med) > 1.3, med, tight)
    ground = ndi.gaussian_filter(tight, 1.35)
    for radius in (4, 10, 30):
        fac = np.clip((dist - radius * 0.38) / (radius * 1.1), 0, 1).astype("f")
        if not np.any(fac):
            break
        soft = ndi.gaussian_filter(ground, radius)
        ground += fac * (soft - ground)
    return ground.astype("f")


class Surface:
    def __init__(self, top, bottom, temp, east, pins, river, albedo):
        z0 = -2900 if top < 0 else 1100
        self.top, self.bottom = top, bottom
        self.water = river
        self.pins = pins
        section = np.s_[top - z0 : bottom - z0 + 1, WEST - 6100 : EAST - 6100 + 1]
        self.h = relief(pixels(temp, "ground", top))[section].copy()
        self.roof = pixels(temp, "roof", top)[section].astype("f") * 0.01 - DATUM
        self.plants = pixels(temp, "plants", top)[section].astype("f") * 0.01 - DATUM
        if top > 0:
            # Sourced 1 m MNT already exists for the strip under the last imagery row.
            m = np.hstack(
                [
                    np.fromfile(east / f"MNT-{i}-3", "<f4").reshape(1024, 1024)
                    for i in (8, 9, 10)
                ]
            )
            h = ndi.gaussian_filter(np.clip(m - DATUM, 1, 135), 1.2)[
                768:, : self.h.shape[1]
            ]
            weight = np.clip((256.0 - np.arange(256)) / 24, 0, 1).astype("f")[:, None]
            self.h[:256] += weight * (h - self.h[:256])
        # Blend toward actual edge heights. The packed vertices themselves are restored exactly below.
        for axis in (0, 1):
            bound = (-1024 if top < 0 else 1792) if axis == 0 else WEST
            pts = sorted((p[axis], y) for p, y in pins.items() if p[1 - axis] == bound)
            a, b = zip(*pts)
            heights = self.h if axis == 0 else self.h.T
            offset = WEST if axis == 0 else top
            ref = np.interp(np.arange(heights.shape[1]) + offset, a, b)
            if bound == -1024:
                heights = heights[::-1]
            bias = np.clip(ref - heights[0], -2.0, 2.0)
            bias[ref <= 0] = 0
            for i in range(10):
                heights[i] += bias * (1 - i / 10) ** 2
        for (x, z), y in pins.items():
            if top <= z <= bottom and y > 0.01:
                self.h[z - top, x - WEST] = y
        self.dz, self.dx = np.gradient(ndi.gaussian_filter(self.h, 1.2))
        self.color = ndi.gaussian_filter(
            albedo[top + 2304 : bottom + 2304].astype("f"), sigma=(3, 3, 0)
        )
        self.bank = np.empty((0, 2))
        if top > 0:
            margin = s.box(WEST - 4, 1788, EAST + 4, bottom + 4)
            self.bank = np.vstack(
                [
                    s.get_coordinates(
                        s.segmentize(river.buffer(delta).boundary & margin, 1.5)
                    )
                    for delta in (-0.22, 0.22)
                ]
            )

    def index(self, x, z):
        return np.clip(
            np.asarray(z, dtype=int) - self.top, 0, self.h.shape[0] - 1
        ), np.clip(np.asarray(x, dtype=int) - WEST, 0, EAST - WEST)

    def sample(self, x, z):
        return self.h[self.index(x, z)]

    def tile(self, x, z):
        quay = z >= 1792 and x < 6528
        edge = set()
        # The western IKS3 border has variable spacing including 1 m samples at the Seine.
        if x == WEST:
            edge.update((x, t) for t in range(z, z + 129) if (x, t) in self.pins)
            if quay:
                edge.update(
                    (x, t)
                    for t in range(z, z + 129, 4)
                    if (x, t) not in self.pins and self.water.contains(s.Point(x, t))
                )
            assert (x, z) in edge and (x, z + 128) in edge
        else:
            edge.update((x, t) for t in range(z, z + 129, 4))
        edge.update((x + 128, t) for t in range(z, z + 129, 4))
        edge.update((u, v) for u in range(x + 4, x + 128, 4) for v in (z, z + 128))
        # Standard 4 m terrain. Refine steep changes and the park terracing without changing tile boundaries.
        v, u = np.mgrid[z + 2 : z + 128 : 2, x + 2 : x + 128 : 2]
        ix = self.index(u, v)
        keep = ((u % 4 == 0) & (v % 4 == 0)) | (
            np.hypot(self.dx[ix], self.dz[ix]) > 0.155
        )
        if 6784 <= x < 7168 and -1792 <= z < -1408:
            keep[:] = True
        a = np.vstack(
            [np.asarray(sorted(edge)), np.column_stack((u[keep], v[keep]))]
        ).astype(float)
        if quay:
            bank = self.bank
            inside = (
                (bank[:, 0] > x + 0.025)
                & (bank[:, 0] < x + 127.975)
                & (bank[:, 1] > z + 0.025)
                & (bank[:, 1] < z + 127.975)
            )
            if inside.any():
                # Keep two dense lines on either side of the waterline, with a 1 m tie to the road.
                shore = bank[inside]
                near = np.rint(shore).astype(int)
                add = set()
                for dd in range(-2, 3):
                    for ee in range(-2, 3):
                        add.update(map(tuple, near + [dd, ee]))
                dense = [
                    (u, v)
                    for u, v in sorted(add)
                    if x < u < x + 128 and z < v < z + 128
                ]
                a = np.unique(np.vstack([a, shore, dense]).astype("f"), axis=0).astype(
                    float
                )
        # Quantize before triangulation. Shared XYZ values survive the archive round trip bit for bit.
        tri = Delaunay(a).simplices
        ix = self.index(*a.T)
        h = self.h[ix]
        if quay:
            h[s.contains_xy(self.water, *a.T)] = -2.6
        for i, (u, v) in enumerate(a):
            if (u, v) in self.pins:
                h[i] = self.pins[u, v]
        pos = np.column_stack([a[:, 0], h, a[:, 1]])
        rgb = self.color[
            np.minimum(ix[0], self.color.shape[0] - 1),
            np.minimum(ix[1], self.color.shape[1] - 1),
        ]
        rgb[h <= 0] = [64, 72, 78]
        q = mesh(pos[tri], 5, rgb[tri], up=True).view(VERTEX).reshape(-1, 3)
        assert len(q) == len(tri)
        # Smooth normals for broad slopes. Keep the hard masonry lip at the quays.
        slope = np.column_stack((-self.dx[ix], np.ones(len(h)), -self.dz[ix]))
        soft = np.rint(127 * slope / np.linalg.norm(slope, axis=1)[:, None])
        hard = (q["n"][:, 0, 1] < 82) & (q["p"][:, :, 1].min(axis=1) <= 0)
        q["id"][hard] = 20
        q["n"][~hard] = soft[tri[~hard]]
        area = s.area(s.polygons(q["p"][:, :, ::2].astype(float))).sum()
        assert abs(area - 128**2) < 1e-5, (x, z, area)
        # The base map omits faces entirely under the river. Keep its convention.
        return q[q["p"][:, :, 1].max(axis=1) > 0]

    def emit(self, patch):
        for x, z in BANDS:
            if self.top <= z < self.bottom:
                q = self.tile(x, z)
                if len(q):
                    emit(patch, 0, q)


def build(work, patch, rows, folder):
    pins = old_edges(rows)
    river = basin(work / "paris/data")
    f = folder.parent / "data/albedo.png"
    with Image.open(f) as img:
        albedo = np.asarray(img.convert("RGB"))
    assert albedo.shape == (4608, 2560, 3)
    surfaces = []
    for top, bottom in ZONES:
        ground = Surface(
            top, bottom, folder, work / "paris-est/data", pins, river, albedo
        )
        ground.emit(patch)
        surfaces.append(ground)
        print(
            "Ground",
            top,
            bottom,
            len(patch.records),
            ground.h.min(),
            ground.h.max(),
            flush=True,
        )
    return surfaces
