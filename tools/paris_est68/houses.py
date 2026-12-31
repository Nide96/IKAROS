"""Fit OSM roof outlines to first-surface returns, retaining party walls and yards."""

import json
import math
import re
from collections import Counter, defaultdict
from itertools import pairwise

import numpy as np
import shapely as s
from paris_est68.existing import EAST, WEST, ZONES
from paris_faubourg import emit
from paris_fronts import MODULE, WALL
from paris_halles_mesh import Mesh


def old_buildings(rows, clearance=0.02):
    roofs = []
    joins = defaultdict(set)
    for idx, kind, b, q, source in rows:
        if kind != 1:
            continue
        pos = q["p"].astype(float)
        for z in (-1024, 1792):
            mask = np.all(pos[:, :, 2] == z, axis=1) & (q["id"][:, 0] == 15)
            for tri in pos[mask]:
                x, h = tri[:, :2].T
                joins[z].add((x.min(), x.max(), h.max()))
        mask = np.any(
            (pos[:, :, 0] > WEST) & ((pos[:, :, 2] < -1024) | (pos[:, :, 2] > 1792)),
            axis=1,
        )
        if mask.any():
            pieces = s.polygons(pos[mask, :, ::2])
            roofs.extend(pieces[s.area(pieces) > 1e-6])
    old = s.union_all(roofs)
    if clearance:
        old = old.buffer(clearance, join_style="mitre")
    s.prepare(old)
    return old, {k: sorted(v) for k, v in joins.items()}


def outlines(folder, old, river):
    extent = s.union_all([s.box(WEST, a, EAST, b) for a, b in ZONES])
    omit = river.buffer(0.45)
    s.prepare(omit)
    plots = []
    for line in (folder / "plots.jsonl").open():
        data = json.loads(line)
        tags = data["tags"]
        if data["type"] == "water" or tags.get("building") in (
            "no",
            "roof",
            "boat",
            "ruins",
            "construction",
            "bridge",
            "carport",
        ):
            continue
        if tags.get("location") == "underground" or tags.get("layer", "").startswith(
            "-"
        ):
            continue
        g = s.from_wkt(data["wkt"])
        if not g.is_valid:
            g = s.make_valid(g)
        g = g.simplify(0.075) & extent
        if old.intersects(g):
            g -= old
        if omit.intersects(g):
            g -= omit
        for p in s.get_parts(s.set_precision(g, 0.005)):
            if p.geom_type == "Polygon" and p.area > 7:
                plots.append((p, data))
    # Node all shared edges in one projected grid before cutting roof slopes.
    # This avoids rendering coincident copropriété walls through adjacent roof volumes.
    geom = np.array([p for p, d in plots], dtype=object)
    tree = s.STRtree(geom)
    wire = s.node(
        s.MultiLineString([r.coords for p in geom for r in (p.exterior, *p.interiors)])
    )
    faces = s.get_parts(s.polygonize(s.get_parts(wire)))
    faces = faces[s.area(faces) > 7.0]
    i, j = tree.query(s.point_on_surface(faces), predicate="within")
    pairs = defaultdict(list)
    for row, col in zip(i, j):
        pairs[row].append(col)
    result = []
    for i, parts in sorted(pairs.items()):
        g = faces[i]
        j = min(parts, key=lambda k: (geom[k].area, k))
        if g.area < 14 and g.area / g.length < 0.45:
            continue
        result.append((s.orient_polygons(g, exterior_cw=True), plots[j][1]))
    print(
        "Outlines",
        len(plots),
        "faces",
        len(result),
        "area",
        round(sum(g.area for g, _ in result)),
        flush=True,
    )
    return result


def number(tags, key):
    val = tags.get(key, "")
    m = re.match(r"(\d+(?:[.,]\d+)?)", val)
    return float(m.group(1).replace(",", ".")) if m else 0.0


def style_of(tags, flat):
    yr = number(tags, "start_date")
    mat = tags.get("building:material")
    if mat in ("brick", "bricks"):
        return 3
    if mat in ("concrete", "glass", "steel") or yr >= 1980:
        return 6
    if yr >= 1960:
        return 5
    if yr >= 1946:
        return 4
    if yr >= 1850 or mat == "stone":
        return 1
    if yr > 0:
        return 2
    return 5 if flat and number(tags, "building:levels") >= 6 else 0


def fit(g, data, ground, stats):
    x, z, xx, zz = g.bounds
    h = ground.sample(*s.get_coordinates(g).T)
    base = float(np.median(h))
    low = float(h.min()) - 1.6
    tags = data["tags"]
    floor = int(number(tags, "building:levels"))
    if not 1 <= floor <= 45:
        floor = 0
    # Use only class 6 returns over the interior. Exclude neighbouring roof edges,
    # whose eaves can otherwise become spurious skyscrapers on small plots.
    a, b = np.floor([x, z]).astype(int)
    i, j = np.mgrid[b : math.ceil(zz), a : math.ceil(xx)]
    p = ground.roof[i - ground.top, j - WEST]
    yes = (p > base + 1.6) & (p < base + 150) & s.contains_xy(g, j + 0.5, i + 0.5)
    vals = p[yes]
    measured = len(vals) >= max(5, g.area * 0.18)
    if measured:
        p20, p55, p89 = np.percentile(vals, [20, 55, 89])
        if floor and p89 - base > max(16, 7 * floor + 8) and p55 - base < 5 * floor:
            p89 = p55 + 1.6
        top = float(min(p89, p55 + 4.5))
        rise = float(np.clip((top - p20) * 1.34, 0, 4.4))
        stats["lidar"] += 1
    else:
        height = number(tags, "height")
        if not 2.2 <= height <= 145:
            height = (
                floor * 3.13 + 1.45
                if floor
                else 4.1
                if g.area < 60
                else 11.6
                if g.area < 125
                else 17.65
            )
            stats["levels" if floor else "proxy"] += 1
        else:
            stats["height"] += 1
        top = base + height
        rise = min(2.6, 0.14 * height)
    top = max(top, float(h.max()) + 2.0)
    flat = (
        tags.get("roof:shape") == "flat"
        or rise < 1.1
        or top - base < 5.4
        or g.area < 32
    )
    rise = 0 if flat else min(rise, 0.28 * (top - base))
    upper = g.buffer(-min(2.45, 0.73 * rise), join_style="mitre") if rise else g
    if upper.is_empty or not upper.is_valid or upper.area < 3:
        rise = 0
        upper = g
    eave = max(top - rise, base + 1.4)
    if not floor or not 2.35 * floor <= eave - base <= 4.4 * floor:
        floor = max(1, round((eave - base) / 3.2))
    style = style_of(tags, not rise)
    rng = np.random.default_rng(data["id"])
    wall = np.array(WALL.get(style, [216, 204, 182])) + rng.integers(-12, 10)
    finish = tags.get("roof:material")
    color, mat = (
        ((158, 105, 82), 1)
        if finish in ("tile", "roof_tiles", "tiles")
        else (
            ((90, 100, 115), 2)
            if finish == "slate"
            else ((130, 135, 140), 0)
            if rise
            else ((127, 131, 134), 0)
        )
    )
    roof = (10, np.asarray(color) + rng.integers(-11, 10), mat)
    front = (
        15,
        wall,
        style + (16 if tags.get("building") in ("retail", "commercial") else 0) + 32,
    )
    return base, low, eave, top, floor, upper, roof, front, style


def roof_faces(m, g, upper, eave, top, roof):
    # Local metric coordinates prevent quantized half-float UV jumps at X=8192.
    origin = np.floor(np.array(g.bounds[:2]) / 32) * 32
    if top > eave:
        ramps = s.constrained_delaunay_triangles(g - upper)
        tri = s.get_coordinates(ramps).reshape(-1, 4, 2)[:, :3]
        high = s.distance(s.points(tri), g.boundary) > 0.001
        ys = np.where(high, top, eave)
        xyz = np.concatenate([tri, ys[:, :, None]], axis=2)
        for p in xyz:
            m.tri(*p, roof, uv=p[:, :2] - origin)
    flat = s.get_coordinates(s.constrained_delaunay_triangles(upper)).reshape(-1, 4, 2)[
        :, :3
    ]
    for tri in flat:
        m.tri(*[(*p, top) for p in tri], roof, uv=tri - origin)


def wall_parts(a, b, low, eave, neighbour, joins):
    if neighbour is not None:
        if neighbour < eave - 0.001:
            yield a, b, max(low, neighbour)
        return
    if a[1] != b[1] or a[1] not in joins:
        yield a, b, low
        return
    # Split the shared plane at the endpoints of every original IKH1 wall.
    z = a[1]
    l, r = sorted([a[0], b[0]])
    prev = [(x, y, h) for x, y, h in joins[z] if x < r and y > l]
    cuts = {l, r}
    for x, y, h in prev:
        cuts.update((max(l, x), min(r, y)))
    for x, y in pairwise(sorted(cuts, reverse=a[0] > b[0])):
        h = max([low] + [h for u, v, h in prev if u < 0.5 * (x + y) < v])
        if h < eave - 0.001 and abs(y - x) > 0.001:
            yield (x, z), (y, z), h


def build_houses(folder, patch, rows, ground):
    old, joins = old_buildings(rows)
    plots = outlines(folder, old, ground[0].water)
    stats = Counter()
    parties = defaultdict(dict)
    fitted = []
    for idx, (g, data) in enumerate(plots):
        params = fit(g, data, ground[int(g.bounds[1] > 0)], stats)
        fitted.append(params)
        for ring in [g.exterior, *g.interiors]:
            for a, b in pairwise(ring.coords):
                parties[tuple(sorted([a, b]))][idx] = params[2]
    print("Roof sources", stats, flush=True)
    print("Shared walls", sum(len(p) == 2 for p in parties.values()), flush=True)
    batches = defaultdict(list)
    for idx, ((g, data), params) in enumerate(zip(plots, fitted)):
        base, low, eave, top, floor, upper, roof, front, style = params
        terrain = ground[int(g.bounds[1] > 0)]
        m = Mesh(lambda p: p)
        for ring in [g.exterior, *g.interiors]:
            for a, b in pairwise(ring.coords):
                neighbours = parties[tuple(sorted([a, b]))]
                other = next((v for k, v in neighbours.items() if k != idx), None)
                for u, v, y in wall_parts(a, b, low, eave, other, joins):
                    n = max(1, round(math.dist(u, v) / MODULE[style]))
                    # The door is the first bay, not the median ground
                    # height of the whole parcel. Keep the lintels level
                    # and fit a solid plinth under the downhill end.
                    datum = base
                    levels = floor
                    if y <= base and eave > base + 2.3:
                        x0 = u[0] + (v[0] - u[0]) * .5 / n
                        z0 = u[1] + (v[1] - u[1]) * .5 / n
                        h = float(terrain.sample(round(x0), round(z0)))
                        if abs(h - base) > .20:
                            datum = min(eave - 2.3, max(low, h - .13))
                            levels = max(1, round((eave - datum) * floor / (eave - base)))
                    v0 = (y - datum) * levels / (eave - datum)
                    m.quad(
                        (*u, y),
                        (*v, y),
                        (*v, eave),
                        (*u, eave),
                        front,
                        uv=((0, v0), (n, v0), (n, levels), (0, levels)),
                    )
        roof_faces(m, g, upper, eave, top, roof)
        x, z = g.centroid.coords[0]
        for _, _, q in m.emit():
            batches[int(x // 128), int(z // 128)].append(q)
    for key in sorted(batches):
        emit(patch, 1, np.concatenate(batches[key]))
    print("House blocks", len(batches), flush=True)
    return [g for g, data in plots] + [old]
