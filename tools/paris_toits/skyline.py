"""Conservative roof reduction for the Paris distance mesh.

Fit only the validated near roof. Never fit a plane through the interior of a
courtyard or use a roof raster as the ground height. Distances are in metres.
"""

import csv
import gzip
import json
from typing import NamedTuple

import mapbox_earcut as earcut
import numpy as np


class Roof(NamedTuple):
    # The first N points are exactly the simplified wall outline, including
    # every hole. Faces wind clockwise in X/Z, i.e. upwards in game space.
    xz: np.ndarray
    heights: np.ndarray
    faces: np.ndarray


class Survey:
    """Read the colours and relief from the same delivered parcels as near FPV."""

    def __init__(self, root):
        self.root = root
        # The source archive stores three packed QuayVertices per triangle.
        colour = np.dtype([("geometry", "V16"), ("rgb", "3u1"), ("other", "V5")])
        self.walls = np.memmap(
            root / "source" / "triangles.bin", dtype=colour, mode="r"
        ).reshape(-1, 3)

    def tile(self, code, rows):
        path = self.root / "source"
        matched = json.loads(
            gzip.decompress((path / (code + ".matched.gz")).read_bytes())
        )
        photos = json.loads((path / (code + ".rgb.json")).read_bytes())
        delivery = self.root / "delivery" / code
        sizes = json.loads(delivery.with_suffix(".json").read_bytes())
        with np.load(delivery.with_suffix(".npz")) as data:
            mesh, erase = data["mesh"], data["erase"]
        # install.py and the verified CSV follow the same footprint order.
        # Check it with the original arc of triangle indices, not just row count.
        slots = {row["key"]: i for i, row in enumerate(rows)}
        if slots.keys() != sizes.keys():
            raise ValueError(f"{code}: the delivered and verified inventory differ")
        n = len(slots)
        first = np.empty(n, dtype=int)
        wall = np.empty(n, dtype=int)
        photo = np.zeros(n, bool)
        start = 0
        original = {matched[k][1][0]: k for k in slots}
        order = [original[v] for v in erase if v in original]
        if order != list(slots) or len(set(erase)) != len(erase):
            raise ValueError(f"{code}: wrong remapping of the source parcels")
        for key, i in slots.items():
            first[i] = start
            start += sizes[key][1]
            wall[i] = matched[key][0][0][0]
            stats = photos.get(key)
            if stats and stats[1] >= 20 and 77 <= sum(stats[2:5]) / 3 <= 213:
                photo[i] = True
        if start != len(mesh):
            raise ValueError(f"{code}: incomplete delivery")
        # No specular highlight, glass or smaller edge trim should determine
        # the colour of the entire roof. Weight pitches by their plan area.
        roof = mesh["id"][:, 0] == 10
        x, y, z = np.swapaxes(mesh["p"].astype(float), 0, 2)
        projected = abs((x[1] - x[0]) * (z[2] - z[0]) - (x[2] - x[0]) * (z[1] - z[0]))
        projected[~roof] = 0.0
        surface = np.add.reduceat(projected, first)
        if np.any(surface <= 0):
            raise ValueError(f"{code}: parcel without a roof")
        pigment = mesh["rgb"][:, 0] * projected[:, None]
        rgb = np.add.reduceat(pigment, first) / surface[:, None]
        tones = np.column_stack(
            (
                np.clip(np.rint(rgb.mean(axis=1)), 40, 216),
                np.clip(np.rint(rgb[:, 0] - rgb[:, 2]) + 128, 32, 224),
            )
        ).astype("u1")
        # Validate the vertical datum before a block can enter the skyline.
        for key, sign in (("top", 1), ("low", -1)):
            heights = np.where(roof, np.max(sign * y, axis=0), -np.inf)
            expected = np.array([float(r[key]) for r in rows])
            measured = sign * np.maximum.reduceat(heights, first)
            if np.any(abs(measured - expected) > 0.003):
                raise ValueError(f"{code}: wrong roof altitude")
        colours = self.walls["rgb"][wall, 0].tolist()
        samples = mesh["p"][roof]
        cuts = np.cumsum(np.add.reduceat(roof.astype(int), first))
        for i, stop in enumerate(cuts):
            begin = cuts[i - 1] if i else 0
            yield colours[i], bytes(tones[i]), bool(photo[i]), samples[begin:stop]


def interpolate(model, samples):
    """Return height, containing triangle and barycentric margin, in plan."""
    a, b, c = model.xz[model.faces].transpose(1, 0, 2)
    u, v = b - a, c - a
    det = u[:, 0] * v[:, 1] - v[:, 0] * u[:, 1]
    if np.any(det >= 0.0):
        raise ValueError("Degenerate or inverted pitch")
    x, z = samples[:, 0, None] - a[:, 0], samples[:, 1, None] - a[:, 1]
    s = (x * v[:, 1] - z * v[:, 0]) / det
    t = (z * u[:, 0] - x * u[:, 1]) / det
    bary = np.minimum(np.minimum(s, t), 1.0 - s - t)
    # The most interior hit wins ties along a shared edge.
    hit = np.argmax(bary, axis=1)
    select = np.arange(len(hit)), hit
    h0, h1, h2 = model.heights[model.faces[hit]].T
    return h0 + s[select] * (h1 - h0) + t[select] * (h2 - h0), hit, bary[select]


def reduce_roof(coarse, ends, source, area):
    """Use actual eaves and a bounded subset of measured creases.

    Inserting a point inside one triangle preserves the complete footprint
    including existing courtyards. Do not triangulate the *convex hull* of
    disconnected pitches. A mismatched roof keeps the old conservative LOD.
    """
    rim = coarse.xz[: ends[-1]]
    if len(rim) > 160 or len(source) > 1400:
        return
    xyz = source.reshape(-1, 3).astype(float)
    if np.ptp(xyz[:, 1]) < 0.75:
        return
    # At vertical steps both surfaces share one horizontal coordinate.
    # Preserve the higher silhouette after snapping to the quarter-metre grid.
    points, back = np.unique(
        np.rint(xyz[:, [0, 2]] * 4.0) * 0.25, axis=0, return_inverse=True
    )
    heights = np.full(len(points), -np.inf)
    np.maximum.at(heights, back.ravel(), np.rint(xyz[:, 1] * 10.0) * 0.1)
    d2 = ((rim[:, None] - points) ** 2).sum(axis=2)
    if d2.min(axis=1).max() > 2.25:
        return
    eaves = heights[np.argmin(d2, axis=1)]
    faces = earcut.triangulate_float64(rim, ends)[::-1].reshape(-1, 3).astype(int)
    if not len(faces):
        return
    seed = Roof(rim, eaves, faces)
    # Original pitch centres, in addition to the ridges themselves, penalise
    # overly steep interpolations that would hide the true fall of a roof.
    centres = source.astype(float).mean(axis=1)
    probes = np.vstack((points, centres[:, [0, 2]]))
    expected = np.concatenate((heights, centres[:, 1]))
    # Give a large pitch more weight than a collection of narrow eaves.
    # Otherwise a level silhouette may beat the roof that fits its area.
    a, b, c = source.astype(float).transpose(1, 0, 2)
    area_weight = abs(np.cross(b - a, c - a)[:, 1])
    weights = np.concatenate(
        (
            np.full(len(points), 0.35 / len(points)),
            0.65 * area_weight / area_weight.sum(),
        )
    )
    coarse = upward(coarse, ends)
    old, _, inside = interpolate(coarse, probes)
    ok = inside >= -1.0e-7
    if ok.sum() < 5 or weights[ok].sum() <= 0.0:
        return
    weights = weights[ok] / weights[ok].sum()
    error = weights @ abs(old[ok] - expected[ok])
    if error < 0.22:
        return
    choice, score = None, error
    model = seed
    limit = min(16, 2 + int(np.sqrt(area) * 0.55))
    for added in range(limit + 1):
        fit, cell, edge = interpolate(model, probes)
        cost = weights @ abs(fit[ok] - expected[ok]) + 0.022 * added
        if cost < score:
            choice, score = model, cost
        if added == limit or cost < 0.12:
            break
        # The eave is fixed. Keep points strictly inside a face to avoid
        # T-junctions and subpixel slivers on either side of a shared edge.
        n = len(points)
        residual = abs(fit[:n] - heights)
        quality = residual * np.clip(edge[:n] * 8.0, 0.0, 1.0)
        quality[edge[:n] < 0.025] = 0.0
        point = int(quality.argmax())
        if quality[point] < 0.38:
            break
        i = cell[point]
        a, b, c = model.faces[i]
        j = len(model.xz)
        tri = np.vstack((model.faces, [b, c, j], [c, a, j]))
        tri[i] = [a, b, j]
        model = Roof(
            np.vstack((model.xz, points[point])),
            np.append(model.heights, heights[point]),
            tri,
        )
    if choice is not None and score < min(error - 0.09, 0.88 * error, 1.35):
        return choice


def upward(model, ends):
    # A legacy gable has four pitches plus two vertical end triangles.
    # Only the pitches contribute to vertical samples.
    if len(model.xz) > ends[-1]:
        return model._replace(faces=model.faces[[0, 1, 3, 4]])
    return model


class Grid:
    """Screen the two LODs against class-6 grid cells without fitting them."""

    def __init__(self, source):
        self.source = source
        self.grids = {}
        self.rows = []

    def measure(self, key, coarse, ends, model):
        low = np.floor(model.xz.min(axis=0)).astype(int)
        high = np.ceil(model.xz.max(axis=0)).astype(int)
        stride = max(1, int(np.ceil(np.sqrt(np.prod(high - low) / 800.0))))
        x, z = np.mgrid[low[0] : high[0] : stride, low[1] : high[1] : stride]
        probes = np.column_stack((x.ravel(), z.ravel())) + 0.5
        old, _, original = interpolate(upward(coarse, ends), probes)
        new, _, reduced = interpolate(model, probes)
        # Median and 19/81 percentiles in classified building cells of
        # at least three returns. Reject mixed elevations at the edges.
        xy = probes * (1.0, -1.0) + (647900.0, 6862100.0)
        tile = np.floor(xy / 1000.0).astype(int)
        data = np.zeros((len(probes), 3), dtype=int)
        for i, j in np.unique(tile, axis=0):
            code = f"{i}_{j + 1}"
            if code not in self.grids:
                path = self.source / (code + ".npy")
                if not path.exists():
                    continue
                self.grids[code] = np.load(path, mmap_mode="r")
            hit = (tile[:, 0] == i) & (tile[:, 1] == j)
            a, b = np.floor(xy[hit] % 1000.0).astype(int).T
            data[hit] = self.grids[code][999 - b, a]
        valid = (
            (original >= -1.0e-7)
            & (reduced >= -1.0e-7)
            & (data[:, 1] > 0)
            & (data[:, 2] - data[:, 0] < 215)
        )
        if valid.sum() < 12:
            return False
        reference = data[valid, 1] * 0.01 - 26.9
        before = abs(old[valid] - reference)
        after = abs(new[valid] - reference)
        # This is a quality gate on the same survey, not an independent
        # accuracy claim. Keep the previous model on any parcel that regresses.
        keep = (
            after.mean() + 0.04 < before.mean()
            and np.percentile(after, 90) <= np.percentile(before, 90) + 0.25
        )
        self.rows.append((key, len(reference), before.mean(), after.mean(), bool(keep)))
        return keep

    def write(self, path):
        with path.open("w", encoding="utf-8", newline="") as stream:
            writer = csv.writer(stream, lineterminator="\n")
            writer.writerow(("key", "cells", "coarse_mae_m", "reduced_mae_m", "kept"))
            writer.writerows(self.rows)
        n, a, b = np.asarray([row[1:4] for row in self.rows if row[-1]]).T
        print(
            f"LiDAR: {len(n)} toits, {int(n.sum())} cellules, "
            f"erreur absolue moyenne {np.average(a, weights=n):.3f} m -> "
            f"{np.average(b, weights=n):.3f} m, {int((b < a).sum())} améliorés"
        )
