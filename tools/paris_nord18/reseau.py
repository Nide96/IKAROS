"""Lambert 93 road axes and markings. OSM contributors, ODbL 1.0."""

import json

import numpy as np
import shapely as s

WIDTH = {
    "residential": 4.7,
    "tertiary": 6.8,
    "secondary": 8.5,
    "primary": 10.2,
    "trunk": 10.2,
    "service": 3.55,
    "living_street": 4.05,
    "unclassified": 4.55,
    "pedestrian": 3.1,
}
# Native material 0 is a landing deck, including when outside the atlas.
# Tag 1 asphalt, 2 sidewalk, 3 bevel, 4 lawn, 5 markings. Keep in shader sync.
TINT = np.array(
    [
        [0, 0, 0],
        [64, 66, 71],
        [135, 132, 126],
        [176, 169, 159],
        [97, 120, 75],
        [192, 191, 180],
    ]
)
PLAY = s.box(2570, -4755, 5310, -4096)
s.prepare(PLAY)


def road_width(kind, lanes, name, meta):
    try:
        count = int(lanes)
    except (ValueError, TypeError):
        count = 0
    if meta[0]:
        try:
            return np.clip(float(meta[0].split()[0].replace(",", ".")), 3, 18)
        except (ValueError, IndexError):
            pass
    if 1 < count < 6:
        return count * 3.1 + 0.3
    return WIDTH[kind]


class Streets:
    def __init__(self, path, folder):
        roads, self.entries, self.crossings = json.loads(path.read_text())
        extra = json.loads((folder / "voies.json").read_text())
        bounds = s.box(1536, -4864, 6144, -4096)
        self.ways = []
        self.width = []
        asphalt = []
        for points, name, kind, lanes, key in roads:
            if (
                kind not in WIDTH
                or len(points) < 2
                or min(p[1] for p in points) > -4087
            ):
                continue
            line = s.LineString(points)
            m = extra.get(str(key), [None, None, None])
            if (
                not line.intersects(bounds)
                or line.length < 0.5
                or m[1] in ("driveway", "parking_aisle")
            ):
                continue
            width = road_width(kind, lanes, name, m) / 2
            self.width.append(width)
            self.ways.append((line, name, kind, lanes, key))
            asphalt.append(line.buffer(width, quad_segs=3))
        self.road_tree = s.STRtree([w[0] for w in self.ways])
        self.asphalt = s.union_all(asphalt).simplify(0.034)
        self.edge = self.asphalt.boundary
        self.edges = s.STRtree(s.get_parts(self.edge))
        self.pave = self.asphalt.buffer(
            0.205, quad_segs=2, join_style="mitre", mitre_limit=1.5
        )
        gardens = []
        for row in (folder / "jardins.jsonl").read_text().splitlines():
            p = s.from_wkt(json.loads(row)["wkt"])
            if p.area > 22 and p.intersects(bounds):
                gardens.append(p.buffer(-0.63))
        self.green = s.union_all(gardens) - self.pave.buffer(0.98, quad_segs=2)
        s.prepare(self.asphalt)
        self.paint = markings(self)
        self.regions = [self.asphalt, self.pave, self.green, self.paint]
        for geom in self.regions:
            s.prepare(geom)
        print("Roads", len(asphalt), "parks", len(gardens), flush=True)

    def distances(self, points):
        p = s.points(points)
        return s.distance(p, self.edges.geometries[self.edges.nearest(p)])

    def signed(self, points):
        return self.distances(points) * np.where(
            s.contains_xy(self.asphalt, *np.asarray(points).T), 1, -1
        )


def markings(roads):
    # Paint is part of the ground, not a transparent decal above it.
    reserved = []
    lines = []
    n = 0
    for p, _ in roads.crossings:
        center = s.Point(p)
        if not PLAY.covers(center):
            continue
        idx = roads.road_tree.nearest(center)
        way, name, kind, *_ = roads.ways[idx]
        if way.distance(center) > 1.3 or kind in ("service", "pedestrian"):
            continue
        k = way.project(center)
        t = (
            np.array(way.interpolate(k + 1).coords[0])
            - way.interpolate(max(k - 1, 0)).coords[0]
        )
        if np.linalg.norm(t) < 0.05:
            continue
        t /= np.linalg.norm(t)
        u = t[::-1] * [-1, 1]
        a = np.array(way.interpolate(k).coords[0])
        half = 1.61 if roads.width[idx] > 3.1 else 1.34
        count = int((2 * roads.width[idx] - 0.29) / 0.96)
        if count < 3:
            continue

        def interval(i, j, t=t, u=u, a=a, half=half):
            return s.Polygon(
                [
                    a + t * x + u * z
                    for x, z in [(-half, i), (half, i), (half, j), (-half, j)]
                ]
            )

        end = (count - 1) * 0.48
        shape = interval(-end - 0.245, end + 0.245)
        if not roads.asphalt.covers(shape) or any(
            r.distance(shape) < 0.92 for r in reserved
        ):
            continue
        reserved.append(shape)
        lines.extend(
            interval(i - 0.232, i + 0.232) for i in np.linspace(-end, end, count)
        )
        n += 1
    print("Crossings", n, "stripes", len(lines), flush=True)
    exclusions = s.union_all(reserved).buffer(1.48, quad_segs=2)
    s.prepare(exclusions)
    for i, (road, name, kind, lanes, key) in enumerate(roads.ways):
        if (
            roads.width[i] < 3.22
            or road.length < 15
            or kind == "service"
            or not road.intersects(PLAY)
        ):
            continue
        for station in np.arange(6.5, road.length - 5, 8):
            line = s.LineString(
                [road.interpolate(station - 1.42), road.interpolate(station + 1.42)]
            ).buffer(0.067, cap_style="flat")
            if not exclusions.intersects(line) and roads.asphalt.covers(line):
                lines.append(line)
    return s.union_all(lines)


def cut(xyz, mask):
    """Split only intersected triangles, retaining each original height plane."""
    if not len(xyz) or mask.is_empty:
        return xyz[:0], xyz
    polys = s.polygons(xyz[:, :, ::2])
    s.prepare(mask)
    touch = s.intersects(mask, polys)
    whole = s.covers(mask, polys)
    ids = np.flatnonzero(touch & ~whole)
    if not len(ids):
        return xyz[whole], xyz[~whole]

    def side(fn, keep):
        parts = fn(polys[ids], mask)
        pieces, parents = s.get_parts(
            s.constrained_delaunay_triangles(parts), return_index=True
        )
        if not len(pieces):
            return xyz[keep]
        uv = s.get_coordinates(pieces).reshape(-1, 4, 2)[:, :3]
        base = xyz[ids[parents]]
        normal = np.cross(base[:, 1] - base[:, 0], base[:, 2] - base[:, 0])
        h = (
            base[:, 0, 1:2]
            - np.sum((uv - base[:, :1, ::2]) * normal[:, None, ::2], axis=-1)
            / normal[:, 1:2]
        )
        return np.concatenate(
            [xyz[keep], np.stack([uv[:, :, 0], h, uv[:, :, 1]], axis=2)]
        )

    return side(s.intersection, whole), side(s.difference, ~touch)


def surface(xyz, tile, roads):
    asphalt, kerb, green, marks = [s.intersection(r, tile) for r in roads.regions]
    road, walk = cut(xyz, asphalt)
    curb, walk = cut(walk, kerb)
    garden, walk = cut(walk, green)
    paint, road = cut(road, marks)
    # Vertical offset fades at the seam. The chamfer climbs to the sidewalk
    # level and shares every boundary vertex with adjoining asphalt.
    for q in (road, paint):
        q[:, :, 1] -= 0.083 * np.clip((-4096 - q[:, :, 2]) * 0.25, 0, 1)
    if len(curb):
        uv = curb[:, :, ::2].reshape(-1, 2)
        dist = s.distance(s.points(uv), asphalt.boundary)
        # Tile edges are artificial boundaries of the clipped road.
        boundary = (
            (uv[:, 0] % 128 < 0.25)
            | (uv[:, 1] % 128 < 0.25)
            | (uv[:, 0] % 128 > 127.75)
            | (uv[:, 1] % 128 > 127.75)
        )
        dist[boundary] = roads.distances(uv[boundary])
        lift = np.clip(1 - dist / 0.17, 0, 1)
        curb[:, :, 1] -= (
            0.083 * lift.reshape(-1, 3) * np.clip((-4096 - curb[:, :, 2]) * 0.25, 0, 1)
        )
    parts = (road, walk, curb, garden, paint)
    tags = np.repeat(np.arange(1, 6), list(map(len, parts)))
    q = np.concatenate(parts)
    a, b, c = q.transpose(1, 0, 2)
    area = abs(np.cross(b - a, c - a)[:, 1])
    assert abs(area.sum() * 0.5 - 128 * 128) < 0.001
    return q[area > 1e-10], tags[area > 1e-10]


def pack(xyz, tags):
    # A polygon intersection and a tile diagonal can meet within one ULP
    # at Paris scale. Weld sub-millimetre pairs before converting to float.
    from paris_architecture import VERTEX
    from paris_pack import mesh
    from scipy.spatial import cKDTree

    pts = xyz.reshape(-1, 3)
    v = pts[:, ::2].astype("f").copy()
    _unique, idx, inverse = np.unique(
        v.view("V8").ravel(), return_index=True, return_inverse=True
    )
    raw = pts.copy()
    pts[:] = raw[idx[inverse]]
    for tolerance in (0, 0.0005, 0.0012, 0.002):
        p = xyz.astype("f").astype(float)
        area = abs(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0])[:, 1])
        keep = area > 1e-8
        residual = abs(area[keep].sum() * 0.5 - 128 * 128)
        if residual < 1e-7:
            break
        links = cKDTree(v[idx]).query_pairs(tolerance + 0.00001, output_type="ndarray")
        for a, b in links:
            if np.any(v[idx[b]] % 128 == 0):
                a, b = b, a
            if not np.any(v[idx[b]] % 128 == 0):
                idx[b] = idx[a]
        pts[:] = raw[idx[inverse]]
    assert residual < 1e-6
    return (
        mesh(xyz[keep], 0, TINT[tags[keep], None, :], params=tags[keep, None], up=True)
        .view(VERTEX)
        .reshape(-1, 3)
    )
