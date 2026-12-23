"""Small offline mesh builder for the Les Halles district. Points are (u, v, elevation)."""

import itertools
import math
from collections import defaultdict

import numpy as np
import shapely as sh
from paris_architecture import VERTEX

# Streaming distances. Silhouettes and true openings belong in the permanent
# layer. Close details use the existing architecture and furniture budgets.
FAR, MID, CLOSE, TRIM = 0, 1, 132, 58
STONE = (21, (200, 187, 162))
LIME = (21, (221, 208, 185))
WARM = (21, (183, 166, 139))
SHADE = (21, (136, 124, 108))
SLATE = (10, (83, 91, 104), 128)
ZINC = (10, (106, 113, 123), 128)
BRONZE = (32, (102, 91, 73))
IRON = (32, (58, 68, 68))
GLASS = (19, (64, 86, 93))
BALUSTRADE = (24, (140, 164, 170), 240)
GOLD = (0, (205, 178, 126))
IVORY = (0, (225, 209, 171))
WOOD = (0, (145, 98, 63))
PANE = (34, (173, 165, 133))
VITRAIL = (35, (55, 66, 74))
PAVING = (36, (189, 177, 154))
LAWN = (31, (113, 141, 69), 22)

UNIT = ((0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0))


def sides(loop):
    return zip(loop, list(loop[1:]) + [loop[0]])


def circle(center, radius, n=16, angle=0):
    x, z = center
    return [
        (x + radius * math.cos(angle + i * math.tau / n), z + radius * math.sin(angle + i * math.tau / n))
        for i in range(n)
    ]


def rectangle(x0, z0, x1, z1):
    return [(x0, z0), (x1, z0), (x1, z1), (x0, z1)]


def plane(a, b):
    """Metric facade coordinates. Positive depth to the left of the segment."""
    ax, az = a
    x, z = b[0] - ax, b[1] - az
    width = math.hypot(x, z)
    x, z = x / width, z / width

    def point(u, h, out=0.0):
        return ax + x * u - z * out, az + z * u + x * out, h

    return point, width


def pieces(shape):
    """Triangulate a polygon with arbitrary holes, keeping hard edges."""
    if shape.is_empty:
        return
    for tri in sh.get_parts(sh.constrained_delaunay_triangles(shape)):
        yield list(tri.exterior.coords)[:3]


class Mesh:
    def __init__(self, to_world):
        self.to_world = to_world
        self.batches = defaultdict(list)

    def tri(self, a, b, c, mat, reach=FAR, uv=UNIT):
        self.batches[reach].append(((a, b, c), mat[0], mat[1], mat[2] if len(mat) > 2 else 0, uv[:3]))

    def quad(self, a, b, c, d, mat, reach=FAR, uv=UNIT):
        self.tri(a, b, c, mat, reach, uv)
        self.tri(a, c, d, mat, reach, (uv[0], uv[2], uv[3]))

    def wall(self, a, b, low, high, mat, reach=FAR):
        self.quad((*a, low), (*b, low), (*b, high), (*a, high), mat, reach)

    def slab(self, shape, height, mat, reach=FAR, underside=False):
        for tri in pieces(shape):
            if bool(sh.is_ccw(sh.LinearRing(tri))) != underside:
                tri.reverse()
            points = [(*p, height(*p) if callable(height) else height) for p in tri]
            self.tri(*points, mat, reach, uv=tri)

    def solid(self, loop, low, top, mat, reach=FAR, cap=None, bottom=False):
        for a, b in sides(loop):
            self.wall(a, b, low, top, mat, reach)
        if len(loop) == 4:
            ordered = list(reversed(loop)) if sh.is_ccw(sh.LinearRing(loop)) else list(loop)
            self.quad(*[(*p, top) for p in ordered], cap or mat, reach, uv=ordered)
            if bottom:
                self.quad(*[(*p, low) for p in reversed(ordered)], mat, reach)
        else:
            poly = sh.Polygon(loop)
            self.slab(poly, top, cap or mat, reach)
            if bottom:
                self.slab(poly, low, mat, reach, underside=True)

    def box(self, x0, z0, x1, z1, low, top, mat, reach=FAR, cap=None, bottom=False):
        self.solid(rectangle(x0, z0, x1, z1), low, top, mat, reach, cap, bottom)

    def post(self, center, radius, low, top, mat, reach=MID, n=8):
        self.solid(circle(center, radius, n, math.pi / n), low, top, mat, reach)

    def beam(self, a, b, width, mat, reach=MID, depth=None, ends=False):
        """Four-sided strut. Orient the cross section, even on a steep diagonal."""
        x, z, y = (b[j] - a[j] for j in range(3))
        span = math.hypot(x, z)
        length = math.hypot(span, y)
        if length < 0.001:
            return
        ux, uz = (x / span, z / span) if span else (1.0, 0.0)
        dy, dx = y / length, span / length
        w, d = width * 0.5, (depth or width) * 0.5

        def rim(p):
            return [
                (p[0] - uz * i - dy * ux * j, p[1] + ux * i - dy * uz * j, p[2] + dx * j)
                for i, j in ((-w, -d), (w, -d), (w, d), (-w, d))
            ]

        first, last = rim(a), rim(b)
        for k in range(4):
            self.quad(first[k - 1], first[k], last[k], last[k - 1], mat, reach)
        if ends:
            self.quad(*first, mat, reach)
            self.quad(*last, mat, reach)

    def strips(self, chain, width, mat, reach=MID, depth=None):
        for a, b in itertools.pairwise(chain):
            self.beam(a, b, width, mat, reach, depth)

    def join_floors(self):
        """Insert shared edge vertices before quantising world positions.

        A path can finish halfway along the edge of a lawn. Rounding just
        that endpoint to float32 would open a sliver. Keep the two XZ
        edges identical even at a drop to a lower floor.
        """
        faces = self.batches.pop(FAR)
        p = np.asarray([point for corners, *_ in faces for point in corners], dtype=float)
        xy = p[:, :2]
        tree = sh.STRtree(sh.points(xy))
        for corners, kind, color, tag, _ in faces:
            outline = []
            for a, b in sides(np.asarray(corners)):
                outline.append(a)
                edge = sh.LineString((a[:2], b[:2]))
                if edge.length < 1.0e-7:
                    continue
                indices = tree.query(edge, predicate="dwithin", distance=1.0e-7)
                delta = b - a
                fraction = (xy[indices] - a[:2]) @ delta[:2] / edge.length**2
                last = 0.0
                for j in np.argsort(fraction):
                    t = fraction[j]
                    if min(t - last, 1.0 - t) * edge.length <= 1.0e-7:
                        continue
                    middle = a + t * delta
                    vertex = p[indices[j]]
                    if abs(vertex[2] - middle[2]) < 0.10:
                        middle[2] = vertex[2]
                    outline.append(middle)
                    last = t
            if len(outline) == 3:
                self.tri(*corners, (kind, color, tag), uv=np.asarray(corners)[:, :2])
            else:
                centre = np.mean(corners, axis=0)
                for a, b in sides(outline):
                    self.tri(a, b, centre, (kind, color, tag), uv=(a[:2], b[:2], centre[:2]))

    def emit(self):
        for reach, faces in sorted(self.batches.items()):
            positions, ids, colors, tags, coords = zip(*faces)
            p = np.asarray(positions)
            m = np.zeros((len(faces), 3), dtype=VERTEX)
            m["p"][:, :, ::2] = self.to_world(p[:, :, :2])
            m["p"][:, :, 1] = p[:, :, 2]
            m["id"] = np.asarray(ids)[:, None]
            m["tag"] = np.asarray(tags)[:, None]
            m["rgb"] = np.asarray(colors)[:, None]
            m["uv"] = np.asarray(coords)
            a, b, c = m["p"].astype(float).transpose(1, 0, 2)
            normals = np.cross(b - a, c - a)
            norm = np.linalg.norm(normals, axis=1)
            ok = norm > 1.0e-6
            if not np.all(np.isfinite(norm)) or not np.isfinite(m["uv"]).all():
                raise ValueError("Invalid vertex")
            # Terrain and roof materials use the geographic upward normal.
            flip = (normals[:, 1] < 0) & np.isin(ids, (5, 10, 31, 34, 36))
            m[flip] = m[flip, ::-1]
            normals[flip] *= -1
            m = m[ok]
            m["n"] = np.rint(127 * normals[ok] / norm[ok, None])[:, None]
            translucent = np.isin(m["id"][:, 0], (24, 30))
            for selection in (~translucent, translucent):
                if selection.any():
                    yield int(reach != FAR) + 1, reach if reach > 1 else 0, m[selection]
