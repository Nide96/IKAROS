"""Cut crossing stripes to the actual packed ground triangles. No flat decals."""

import math
from collections import Counter

import numpy as np
import shapely as s
from paris_halles_mesh import Mesh
from shops import LO
from terrain import within

LIFT = 0.016


def clipped(m, paint):
    # For each source stripe, clip against the ground faces in all touched
    # tiles. At a join both pieces have exactly the same world coordinates.
    x, z, a, b = paint.bounds
    polygons = []
    area = 0
    for i in range(math.floor(x / 128), math.floor(a / 128) + 1):
        for j in range(math.floor(z / 128), math.floor(b / 128) + 1):
            if (i, j) not in m.ground.by_cell:
                return []
            o, v, w, d = m.ground.by_cell[i, j]
            tri = np.stack([o, o + v, o + w], axis=1)
            use = (
                (tri[:, :, 0].min(axis=1) <= a)
                & (tri[:, :, 0].max(axis=1) >= x)
                & (tri[:, :, 2].min(axis=1) <= b)
                & (tri[:, :, 2].max(axis=1) >= z)
                & (abs(d) > 1e-8)
            )
            ids = np.flatnonzero(use)
            sources = s.polygons(tri[ids][:, :, ::2])
            intersections = s.intersection(sources, paint)
            for k, face in zip(ids, intersections):
                if face.area < 1.0e-7:
                    continue
                if face.geom_type != "Polygon":
                    return []
                area += face.area
                xz = s.get_coordinates(face)[:-1]
                if face.exterior.is_ccw:
                    xz = xz[::-1]
                dx, dz = (xz - o[k, ::2]).T
                t = (dx * w[k, 2] - dz * w[k, 0]) / d[k]
                u = (dz * v[k, 0] - dx * v[k, 2]) / d[k]
                y = o[k, 1] + t * v[k, 1] + u * w[k, 1] + LIFT
                if np.ptp(y) > 0.165 or y.min() < 0.15:
                    return []
                polygons.append(np.column_stack((xz, y)))
    return polygons if abs(area - paint.area) < 1.0e-5 else []


def candidate(m, p):
    station, t, name, kind, _lanes = m.road(p)
    if np.linalg.norm(t) < 0.99 or math.dist(station, p) > 1.24 or kind == "pedestrian":
        return
    normal = t[::-1] * [-1, 1]
    # Require the centre and both longitudinal ends to be on actual asphalt.
    half = 1.65 if kind in ("primary", "secondary", "tertiary") else 1.29
    offsets = np.linspace(-10.0, 10.0, 201)
    scans = station + normal * offsets[:, None]
    profile = np.min([m.distance(scans + t * k) for k in (-half, 0, half)], axis=0)
    inside = profile > 0.095
    where = np.flatnonzero(inside)
    if not len(where):
        return
    k = where[np.argmin(abs(offsets[where]))]
    if abs(offsets[k]) > 1.18:
        return
    i, j = k, k
    while i > 0 and inside[i - 1]:
        i -= 1
    while j < len(inside) - 1 and inside[j + 1]:
        j += 1
    lo, hi = offsets[i], offsets[j]
    if lo < -9.4 or hi > 9.4 or hi - lo < 2.88 or hi - lo > 15.9:
        return
    n = int((hi - lo - 0.36) / 0.96)
    if n < 3:
        return
    shift = 0.5 * (lo + hi)
    center = station + normal * shift
    first = -(n - 1) * 0.48

    def box(a, b):
        return s.Polygon(
            [
                center + t * u + normal * v
                for u, v in ((-half, a), (-half, b), (half, b), (half, a))
            ]
        )

    shape = box(first - 0.25, -first + 0.25)
    if (
        m.near(m.walls, shape, 0.42)
        or m.near(m.trees, shape, 0.23)
        or m.near(m.items, shape, 0.31)
    ):
        return
    g = Mesh(lambda x: x)
    y = m.ground.height(*center)
    heights = []
    for f in range(n):
        pos = first + 0.96 * f
        strip = box(pos - 0.237, pos + 0.237)
        chunks = clipped(m, strip)
        if not chunks:
            return
        # Slight uneven wear of otherwise continuous pale paint.
        c = 179 + ((int(abs(p[0]) * 10) + f * 3) % 10)
        ink = (0, (c, c - 2, c - 11))
        for ring in chunks:
            heights.extend(ring[:, 2])
            for j in range(1, len(ring) - 1):
                g.tri(
                    *[
                        (*((r[:2] - center) @ np.column_stack([t, normal])), r[2] - y)
                        for r in ring[[0, j, j + 1]]
                    ],
                    ink,
                    LO,
                )
    if np.ptp(heights) > 0.525:
        return
    return shape, center, t, normal, y, g, name, n


def stripes(m, c):
    stats = Counter()
    bars = 0
    used = []
    for p, id in m.crossings:
        if not within(p):
            continue
        point = s.Point(p)
        if any(
            s.distance(obj, point) < 2
            for x, z, obj in used
            if abs(x - p[0]) < 20 and abs(z - p[1]) < 20
        ):
            continue
        ret = candidate(m, p)
        if ret is None:
            continue
        shape, center, t, normal, y, g, name, n = ret
        if any(
            s.distance(obj, shape) < 0.86
            for x, z, obj in used
            if abs(x - p[0]) < 20 and abs(z - p[1]) < 20
        ):
            continue
        c.add(g, center, t, normal, y, name, id, "crossing")
        stats[name] += 1
        bars += n
        used.append((*p, shape))
    print("Crossings", sum(stats.values()), "stripes", bars, stats)
