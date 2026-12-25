"""Cut the municipal plan into the existing Paris terrain, once, offline.

A road, refuge, kerb, or crosswalk owns its triangles. No decals float above
the sloping road and no second, hidden pavement participates in collisions.
"""
import json

import numpy as np
import shapely as sh
from paris_architecture import VERTEX
from paris_champs_plan import PLAN, ROUND, extent, local, world
from shapely import affinity
from paris_halles import nearby

# Material 5 remains drivable terrain. The fragment program only needs
# a small integer and metric UVs. No map sampler or draw pass is added.
SETT, STRIPES, GRANITE, GRAVEL, GRASS, KERB, DIVIDER, RAMP, SUBWAY = range(201, 210)


def clamp(x):
    return np.clip(x, 0., 1.)


def shell(g, r):
    return g.buffer(r, quad_segs=2, join_style="mitre", mitre_limit=1.6)


def crossings(rows):
    for line in rows:
        p = sh.Polygon(line)
        s, t = p.centroid.coords[0]
        if abs(t) < 12:
            axis = [0., 1.]
        elif abs(s - ROUND[0]) > 75:
            axis = [1., 0.]
        else:
            axis = np.array([t, ROUND[0] - s])
            axis /= np.linalg.norm(axis)
        yield p, axis


def garden_lawns():
    # Keep the concentric path behind each lawn and the paved strip
    # immediately around each island. The south exit is a fork.
    r = sh.Point(ROUND).buffer(56.9, quad_segs=32)
    return r - sh.box(1223, -75, 1233, -54)


def separators(road, crossings):
    # Gaps at crossings, bus boardings, the approaches to the Etoile,
    # and intersections. Recess the kerbs at the ends of each run.
    spans = []
    for side in (-1, 1):
        for start, end in [(194 if side == 1 else 302, 1141), (1265, 1948)]:
            t = side * (11.32 if side == 1 else 11.46)
            axis = sh.LineString([(start, t), (end, t)])
            # Side roads cut through the outer lip. Project those gaps
            # inward along the cycle track as well.
            outside = affinity.translate(axis, yoff=side * 4.8)
            opening = affinity.translate(outside.intersection(road), yoff=-side * 4.8)
            parts = axis - shell(opening, 4.) - shell(crossings, 2.4)
            for span in sh.get_parts(parts):
                x0, _, x1, _ = span.bounds
                if x1 - x0 < 5:
                    continue
                count = int(np.ceil((x1 - x0) / 34))
                nodes = np.linspace(x0, x1, count + 1)
                for a, b in zip(nodes, nodes[1:]):
                    spans.append(sh.box(a + .86, t - .16, b - .86, t + .16))
    return sh.union_all(spans)


def entrances(steps):
    for a, b, c, d in steps:
        # s points down the stairs. The second passage at Roosevelt
        # and the escalator at George V share their adjacent opening.
        if 437 < a < 458 or a < 200:
            a, c = c, a
        t = .5 * (b + d)
        width = 2.38
        if 450 < a < 460:
            t += .84
            width = 3.64
        elif 970 < a < 990 and t < 0:
            t -= .6
            width = 3.36
        yield a, c, t, width * .5


# IGN HD ground returns through the open cut of the cycle underpass.
# Station, elevation in game metres. The roof starts at station 194.8.
GRADE = np.array([
    [194.8, 23.66], [199, 23.73], [205, 23.91], [215, 24.38],
    [225, 24.94], [235, 25.34], [245, 25.56], [255, 25.53],
    [265, 25.31], [275, 25.10], [285, 24.85],
])


WEST_GRADE = np.array([
    [-254, 27.1], [-245, 27.19], [-235, 27.23], [-225, 26.92], [-215, 26.5],
    [-205, 25.9], [-195, 25.34], [-185, 25.02], [-181.44, 24.97],
])


class Avenue:
    def __init__(self, path=PLAN):
        self.data = d = json.loads(path.read_bytes())
        self.extent = extent().union(sh.box(-260, -28, -176, -15.6))
        self.road = road = sh.Polygon(d["road"][0], d["road"][1:])
        self.walks = list(crossings(d["crossings"]))
        zebra = sh.union_all([p for p, _ in self.walks])
        self.dividers = separators(road, zebra)
        self.stairs = list(entrances(d["stairs"]))
        self.islands = garden_lawns()
        # Opening of the cycle tunnel, cut into the northern promenade.
        east = sh.Polygon([(193., -24.24), (249.8, -24.19), (262, -23.22),
                              (276, -18.86), (288, -13.69), (270, -13.62),
                              (249.6, -17.87), (193., -17.98)])
        west = sh.Polygon([(-179., -24.54), (-242., -24.5), (-254., -23.3),
                           (-254., -17.3), (-244., -16.81), (-179., -16.81)])
        # Keep a transverse seam at each portal. A vertical closure
        # across the cycleway would otherwise be an invisible collision.
        self.aprons = east.union(west)
        self.ramp = self.aprons - sh.box(-181.44, -30, 194.8, -12)
        self.pits = [sh.box(min(a, c), t - r, max(a, c), t + r) for a, c, t, r in self.stairs]
        self.refuges = sh.union_all([sh.Polygon(ring) for ring in road.interiors
                                     if abs(ring.centroid.y) < 1.6])
        self.recess = shell(zebra, .43)
        self.kerb = shell(road, .32)
        self.lawns = self.islands - shell(road, 2.12)
        # A vertical lip is ill-conditioned for heightfield queries. Use
        # short bevels, including at the retaining walls of the cut.
        boundaries = [self.extent, road, shell(road, .049), self.kerb, self.lawns,
                      self.dividers, shell(self.dividers, -.041), self.recess,
                      shell(zebra, 1.23), self.ramp, shell(self.aprons, -.14),
                      *self.pits, *(shell(p, -.11) for p in self.pits), *[p for p, _ in self.walks]]
        lines = [g.boundary for g in boundaries]
        for s in np.r_[GRADE[1:-1, 0], WEST_GRADE[1:-1, 0]]:
            lines.append(sh.LineString([(s, -26), (s, -12)]).intersection(self.ramp))
        self.edges = sh.union_all(lines).intersection(self.extent)
        for g in [self.road, self.extent, self.dividers, self.lawns, self.kerb,
                  self.refuges, self.ramp, *self.pits]:
            sh.prepare(g)

    def labels(self, triangles, result):
        mid = triangles.mean(axis=1)
        s, t = mid.T

        def inside(g):
            return sh.contains_xy(g, s, t)

        main = inside(self.extent)
        road = inside(self.road)
        tag = np.where((s > 1229) & (abs(t) > 14.5), GRAVEL, GRANITE)
        tag[inside(self.lawns)] = GRASS
        tag[inside(self.kerb)] = KERB
        tag[inside(self.refuges)] = GRANITE
        tag[road] = SETT
        tag[inside(self.dividers)] = DIVIDER
        tag[inside(self.ramp)] = RAMP
        for g in self.pits:
            tag[inside(g)] = SUBWAY
        for crossing, axis in self.walks:
            x0, z0, x1, z1 = crossing.bounds
            mask = road & (s >= x0) & (s <= x1) & (t >= z0) & (t <= z1)
            where = np.flatnonzero(mask)
            sel = where[sh.contains_xy(crossing, s[where], t[where])]
            tag[sel] = STRIPES
            q = triangles[sel] - crossing.centroid.coords[0]
            result["uv"][sel, :, 0] = q @ axis
        # The road and soffit on the inside share XZ but not elevation.
        # Grade each open face at the lip from its lateral retaining walls.
        mouth = (tag == RAMP) & ((triangles[:, :, 0].min(1) <= 194.801) &
                                 (triangles[:, :, 0].max(1) >= -181.441))
        v = triangles[mouth]
        width = sh.distance(sh.points(v), self.aprons.boundary)
        height = result["p"][mouth, :, 1].astype(float)
        drop = np.where(v[:, :, 0] > 0, GRADE[0, 1], WEST_GRADE[-1, 1])
        edge = (abs(v[:, :, 0] - GRADE[0, 0]) < .0005) | (abs(v[:, :, 0] - WEST_GRADE[-1, 0]) < .0005)
        height += edge * clamp(width / .138) * (drop - height)
        result["p"][mouth, :, 1] = height
        result["id"][main] = 5
        result["tag"][main] = tag[main, None]

    def profile(self, coords, heights):
        s, t = coords.T
        pts = sh.points(coords)
        # Taper the few centimetres of relief at the extent. Never shift
        # an exterior edge, even if an old face spans the whole street.
        gain = clamp(sh.distance(pts, self.extent.boundary) / 1.7) * sh.contains(self.extent, pts)
        y = heights.copy()
        road_dist = sh.distance(pts, self.road)
        drop = .18 + .82 * clamp(sh.distance(pts, self.recess) / .77)
        step = .105 * clamp(road_dist / .048) * drop
        step += .095 * clamp(sh.distance(pts, self.dividers.boundary) / .04) * sh.contains(self.dividers, pts)
        y += gain * step * (s > 0)
        # The coarse pre-existing triangulation samples both the bottom
        # of the ramp and the sidewalk. Restore a level lip independently.
        w = clamp((s - 184) * .17) * clamp((282 - s) * .1)
        w *= clamp((t + 31) / 4) * clamp((-t - 13.6) / 3)
        y += w * (27.39 - (s - 195) * .0298 + step - y)
        w = clamp((s + 257) / 9) * clamp((-s - 176) / 4) * gain
        y += w * (28.52 + (s + 182) * .019 - y)
        depth = clamp(sh.distance(pts, self.aprons.boundary) / .138) * sh.contains(self.ramp, pts)
        floor = np.where(s > 0, np.interp(s, *GRADE.T), np.interp(s, *WEST_GRADE.T))
        y += depth * (floor - y)
        for (start, end, t0, r), pit in zip(self.stairs, self.pits):
            down = (s - start) * np.sign(end - start)
            wall = np.minimum(r - abs(t - t0), abs(end - start) - down)
            y -= clamp(wall / .109) * np.clip(.55 * down, 0, 3.16) * sh.contains(pit, pts)
        return y


def planes(coords, heights):
    p, q, r = np.moveaxis(coords, 1, 0)
    column = np.stack((q - p, r - p), axis=1)
    grade = np.linalg.solve(column, (heights[:, 1:] - heights[:, :1])[..., None])[..., 0]
    return np.c_[grade, heights[:, 0] - (grade * p).sum(1)]


def area(mesh):
    a, b, c = np.moveaxis(mesh["p"].astype(float), 1, 0)
    return abs(np.cross(b - a, c - a)[:, 1]).sum() * .5


class Floor:
    """Exact heights on the final, quantised triangles, including small lips."""
    def __init__(self, blocks):
        m = np.concatenate(blocks)
        coords = local(m["p"][:, :, ::2])
        self.tree = sh.STRtree(sh.polygons(coords))
        self.abc = planes(coords, m["p"][:, :, 1].astype(float))

    def __call__(self, s, t):
        p = sh.Point(s, t)
        idx = self.tree.query(p, predicate="intersects")
        if not len(idx):
            raise ValueError(f"No street surface under {s}, {t}")
        return float(self.abc[idx[0]] @ [s, t, 1.])


def pave(source, patch, plan):
    tiles, pieces, owners = [], [], []
    for i, layer, _, size, bounds, m in nearby(
        source, (110, -2062, 2240, -900), include_relief=False
    ):
        if layer:
            continue
        x, _, z, xx, _, zz = bounds
        rect = sh.Polygon(local([(x, z), (x, zz), (xx, zz), (xx, z)]))
        if not plan.extent.intersects(rect):
            continue
        size, bounds, m = patch.terrain(i, size, bounds, m)
        coords = local(m["p"][:, :, ::2])
        hit = sh.intersects(plan.extent, sh.polygons(coords))
        if not hit.any():
            continue
        if not np.isin(m["id"][hit], [5, 20]).all():
            raise ValueError(f"Overlap with a built monument in tile {i}")
        tiles.append((i, m, size, hit))
        pieces.append(m[hit])
        owners.append(np.full(hit.sum(), i))
    # Node all tile boundaries together. Splitting each 128 m tile
    # separately creates mismatched edge vertices on long oblique kerbs.
    original = np.concatenate(pieces)
    owners = np.concatenate(owners)
    xy = local(original["p"][:, :, ::2])
    tris = sh.polygons(xy)
    lines = sh.union_all([plan.edges, *sh.boundary(tris)])
    parts = sh.get_parts(sh.polygonize(sh.get_parts(lines)))
    faces = sh.get_parts(sh.constrained_delaunay_triangles(parts))
    coords = sh.get_coordinates(faces).reshape(-1, 4, 2)[:, :3]
    face, base = sh.STRtree(tris).query(sh.points(coords.mean(1)), predicate="within")
    coords = coords[face]
    target = owners[base]
    abc = planes(xy, original["p"][:, :, 1].astype(float))
    h = (coords * abc[base, None, :2]).sum(2) + abc[base, 2:3]
    unique, inv = np.unique(coords.reshape(-1, 2), axis=0, return_inverse=True)
    inv = inv.ravel()
    height = np.empty(len(unique))
    height[inv] = h.ravel()
    y = plan.profile(unique, height)
    out = original[base].copy()
    out["p"][:, :, ::2] = world(unique)[inv].reshape(coords.shape)
    out["p"][:, :, 1] = y[inv].reshape(h.shape)
    plan.labels(coords, out)
    # After packing, almost coincident survey points can round to
    # one vertex. Remove only zero-area faces and test the projected area.
    a, b, c = np.moveaxis(out["p"].astype(float), 1, 0)
    n = np.cross(b - a, c - a)
    length = np.linalg.norm(n, axis=1)
    valid = (length > 1e-7) & (abs(n[:, 1]) > 1e-9)
    flip = n[:, 1] < 0
    n[flip] *= -1
    out[flip] = out[flip, ::-1]
    out["n"] = np.rint(n * 127 / np.maximum(length[:, None], 1e-7))[:, None]
    blocks = []
    error = 0.
    for i, m, size, hit in tiles:
        new = np.concatenate([m[~hit], out[valid & (target == i)]])
        change = abs(area(new) - area(m))
        if change > .045 or len(new) > 50000:
            raise ValueError(f"Check area or triangle count in tile {i}: {change}, {len(new)}")
        error = max(error, change)
        patch.replace(i, len(m), size, 0, 0, new)
        blocks.append(new)
    print(f"{len(tiles)} tiles. {len(original)} to {valid.sum()} faces, max area change {error:.6f} m².")
    return Floor(blocks)
