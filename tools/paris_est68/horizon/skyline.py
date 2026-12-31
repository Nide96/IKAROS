"""Coarse urban silhouettes. Keep actual OSM courtyards, surveyed towers and distant trees."""

import math
from collections import Counter, defaultdict
from itertools import pairwise

import numpy as np
import shapely as s
from landscape import Terrain, inputs
from old import D, data, shape
from paris_est68.houses import number, style_of
from paris_faubourg import emit
from paris_fronts import MODULE, WALL
from paris_halles_mesh import Mesh
from verify import check


def footprint(lots, green, old, river):
    ground = shape - river.buffer(1.0)
    s.prepare(ground)
    raw = []
    for g, d in lots:
        t = d["tags"]
        x, z = g.centroid.coords[0]
        if not ground.intersects(g):
            continue
        far = min(abs(z) - 2304 if x < 8704 else abs(z) - 1350, 1700)
        levels = number(t, "building:levels")
        tall = levels >= 10 or number(t, "height") >= 36
        if not tall and g.area < (92 if far >= 800 else 54):
            continue
        p = g.simplify(0.6 if tall else (1.7 if far > 720 else 1.03))
        if not p.is_valid:
            p = s.make_valid(p)
        if not ground.covers(p):
            p = p & ground
        if old.intersects(p):
            p -= old
        for r in s.get_parts(p):
            if r.geom_type == "Polygon" and r.area > 30 and r.area / r.length > 1.16:
                raw.append((r, d, tall))
    # Resolve overlaps in order of importance. Preserve tall buildings over low podiums.
    raw.sort(key=lambda t: (not t[2], -t[0].area, t[1]["id"]))
    tree = s.STRtree([p[0] for p in raw])
    shapes = []
    for i, (r, d, tall) in enumerate(raw):
        neighbors = tree.query(r, predicate="intersects")
        for j in sorted(neighbors[neighbors < i]):
            other = raw[j][0]
            if not r.touches(other):
                r -= other
        for p in s.get_parts(r):
            if p.geom_type == "Polygon" and p.area > 30 and p.area / p.length > 1.12:
                shapes.append((s.orient_polygons(p, exterior_cw=True), d, tall))
    print("Usable plots", len(shapes), flush=True)
    return shapes


def height(terrain, g, d):
    t = d["tags"]
    floor = int(number(t, "building:levels"))
    if not 1 <= floor <= 54:
        floor = 0
    tagged = number(t, "height")
    name = t.get("name", "")
    x, z = g.centroid.coords[0]
    h = terrain.heights(*s.get_coordinates(g).T)
    base = float(np.median(h))
    low = float(h.min()) - 3.5
    survey = 0
    if 6100 < x < 7100 and abs(z) > 2304:
        a, b, c, e = g.bounds
        u, v = np.mgrid[int(a) : int(c) + 1 : 2, int(b) : int(e) + 1 : 2]
        vals = terrain.survey(u, v, "roof")
        mask = (vals >= base + 2) & s.contains_xy(g, u + 0.5, v + 0.5)
        if mask.sum() > max(4, g.area * 0.04):
            survey = np.quantile(vals[mask], 0.80) - base
    if name.startswith("Tour Duo"):
        # The local OSM extract repeats one height on both polygons. Keep the two distinct silhouettes.
        tagged = 122.0 if x < 6780 else 180.0
        floor = 27 if x < 6780 else 39
    if 3 <= tagged <= 185:
        hgt = tagged
        source = "adjusted" if name.startswith("Tour Duo") else "OSM-height"
    elif 3 <= survey <= 143:
        hgt = survey
        source = "LiDAR"
    elif floor:
        hgt = 3.12 * floor + 1.6
        source = "OSM-levels"
    else:
        rng = np.random.default_rng(d["id"])
        if t["building"] in (
            "house",
            "detached",
            "semidetached_house",
            "service",
            "garages",
            "garage",
            "shed",
        ):
            hgt = rng.uniform(4.5, 9.5)
        elif t["building"] in ("industrial", "school", "warehouse", "sport_hall"):
            hgt = rng.uniform(8.5, 14.5)
        elif g.area < 125:
            hgt = rng.uniform(6.0, 12.0)
        else:
            hgt = rng.uniform(12.0, 22.0)
        source = "estimate"
    top = max(float(h.max()) + 2.6, base + hgt)
    if not floor or not 2.15 * floor < hgt < 5.2 * floor:
        floor = max(1, round(hgt / 3.2))
    return base, low, top, floor, source


def block(x, z):
    return int(x // 256), int(z // 256)


def add_houses(terrain, shapes, groups):
    stats = Counter()
    for g, d, tall in shapes:
        x, z = g.centroid.coords[0]
        base, low, top, floors, kind = height(terrain, g, d)
        stats[kind] += 1
        tag = d["tags"]
        name = tag.get("name", "")
        special = any(
            p in name for p in ["Tour des ", "Tour Duo", "Mercuriales", "Tour Essor"]
        )
        rng = np.random.default_rng(d["id"])
        style = 6 if special else style_of(tag, True)
        color = np.array(WALL.get(style, [211, 201, 183])) + rng.integers(-17, 9)
        if special:
            color = np.array(
                [123, 148, 160] if "Tour des " in name else [101, 124, 145]
            )
        wall = (15, color, style)
        roof = (10, np.array([124, 132, 142]) + rng.integers(-15, 12), 0)
        brown = tag.get("roof:material") in ("roof_tiles", "tiles", "tile")
        if brown:
            roof = (10, (150, 98, 74), 1)
        m = groups[block(x, z)]
        # Keep a lean silhouette on far blocks, add folded metal roofs only to the nearest housing.
        slope = (
            not tall
            and abs(z) < 2760
            and x < 8300
            and g.area > 85
            and floors >= 3
            and tag.get("roof:shape") != "flat"
            and len(g.exterior.coords) <= 14
            and not g.interiors
        )
        eave = top
        upper = g
        if slope:
            inner = g.buffer(-1.9, join_style="mitre")
            if inner.geom_type == "Polygon" and not inner.is_empty and inner.area > 24:
                upper = inner
                eave = top - 2.25
        for ring in [g.exterior, *g.interiors]:
            for a, b in pairwise(ring.coords):
                length = math.dist(a, b)
                if length < 0.03:
                    continue
                # Preserve the shared plane at the near apron without duplicating its wall triangles.
                onjoin = (a[1] == b[1] and a[1] in (-2304, 2304, -1024, 1792)) or (
                    a[0] == b[0] and a[0] in (6144, 8704)
                )
                u, v = a, b
                if onjoin:
                    inward = np.array([b[1] - a[1], a[0] - b[0]]) * (0.025 / length)
                    u, v = a + inward, b + inward
                n = max(1, round(length / MODULE[style]))
                uv0 = (low - base) * floors / (eave - base)
                m.quad(
                    (*u, low),
                    (*v, low),
                    (*v, eave),
                    (*u, eave),
                    wall,
                    uv=((0, uv0), (n, uv0), (n, floors), (0, floors)),
                )
                if special and length > 7 and min(a[0], b[0]) > 6144.5:
                    m.beam(
                        (*a, top - 0.4), (*b, top - 0.4), 0.84, (0, (175, 188, 198)), 0
                    )
        origin = np.floor(np.array(g.bounds[:2]) / 32) * 32
        if eave < top:
            sl = s.get_coordinates(s.constrained_delaunay_triangles(g - upper)).reshape(
                -1, 4, 2
            )[:, :3]
            y = np.where(s.distance(s.points(sl), g.boundary) > 0.001, top, eave)
            for tri in np.concatenate([sl, y[:, :, None]], axis=2):
                m.tri(*tri, roof, uv=tri[:, :2] - origin)
        for tri in s.get_coordinates(s.constrained_delaunay_triangles(upper)).reshape(
            -1, 4, 2
        )[:, :3]:
            m.tri(*[(*p, top) for p in tri], roof, uv=tri - origin)
        if tall and g.area > 170:
            p = upper.representative_point()
            w = min(4.0, p.distance(upper.boundary) * 0.56)
            if w > 1.3:
                m.box(
                    p.x - w,
                    p.y - w,
                    p.x + w,
                    p.y + w,
                    top - 0.2,
                    top + 2.2,
                    (0, (142, 143, 141)),
                )
        if "Mercuriales" in name:
            m.post(
                (x, z),
                0.7,
                top - 0.25,
                top + (22 if x < 9200 else 15),
                (0, (172, 174, 181)),
                0,
                n=4,
            )
        if (top - base) > 75:
            print("Tower", name, round(x), round(z), round(top - base), kind)
    print("Building sources", stats, flush=True)


def add_canopies(terrain, green, groups, shapes):
    rng = np.random.default_rng(6860)
    # Sparse crowns sampled only in mapped public parks. In the surveyed strips prefer actual class 5 returns.
    occupancy = s.STRtree([p for p, _, _ in shapes])
    u, v = np.mgrid[6157:10229:18, -4084:4082:18]
    x = u.ravel() + rng.uniform(-5, 5, u.size)
    z = v.ravel() + rng.uniform(-5, 5, u.size)
    mask = (
        s.contains_xy(green, x, z)
        & s.contains_xy(shape.buffer(-12), x, z)
        & ~s.contains_xy(terrain.river, x, z)
    )
    x = x[mask]
    z = z[mask]
    # Reduce the most distant forest to darker ground tint.
    p = (x < 8750) & (abs(z) < 3650)
    x = x[p]
    z = z[p]
    hit, _ = occupancy.query(s.points(x, z), predicate="dwithin", distance=7)
    keep = np.ones(len(x), bool)
    keep[hit] = False
    x = x[keep]
    z = z[keep]
    h = terrain.heights(x, z)
    y = terrain.survey(x, z, "plants")
    count = 0
    for i, (a, b, base, top) in enumerate(zip(x, z, h, y)):
        sampled = a < 7100
        if sampled and not 5 < top - base < 31:
            continue
        height = top - base if sampled else rng.uniform(8.3, 17.0)
        radius = np.clip(height * 0.47, 3.8, 8.0)
        m = groups[block(a, b)]
        color = (0, np.array([68, 97, 51]) + rng.integers(-14, 14))
        phi = rng.uniform(0, math.tau)
        pts = [
            (
                a + radius * math.cos(phi + k * math.tau / 6),
                b + radius * math.sin(phi + k * math.tau / 6),
                base + height * 0.58,
            )
            for k in range(6)
        ]
        for k, r in enumerate(pts):
            q = pts[k - 1]
            m.tri(r, q, (a, b, base + height), color)
            m.tri(q, r, (a, b, base - 1), color)
        count += 1
    print("Distant park canopy clumps", count)


def make():
    patch, pins, old, river = data()
    lots, green = inputs()
    terrain = Terrain(pins, river, green)
    terrain.emit(patch)
    shapes = footprint(lots, green, old, river)
    groups = defaultdict(lambda: Mesh(lambda p: p))
    add_houses(terrain, shapes, groups)
    add_canopies(terrain, green, groups, shapes)
    for key in sorted(groups):
        for kind, detail, q in groups[key].emit():
            assert kind == 1 and not detail
            emit(patch, 1, q)
    assert len(patch.records) <= 2048
    patch.save(D / "lointain.ikh")
    check("lointain.ikh")


if __name__ == "__main__":
    make()
