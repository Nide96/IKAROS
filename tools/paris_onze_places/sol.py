"""Terrain projection for graphic markings and two sealed stair excavations.

Intersections are computed in the exact packed IGN tiles. A skirt runs from
the pavement edge to each sealed foundation, hidden in the concrete risers.
The full XZ footprint must survive float32 reconstruction before packing.
"""

import numpy as np
import shapely as sh
from paris_halles_mesh import MID, pieces


class Sol:
    def __init__(self, patch):
        self.patch = patch
        self.tiles = {}
        self.cuts = {}
        source = []
        for i, (_, _, n, s, b) in patch.ground.items():
            x, _, z, u, _, v = b
            if u < 6528 or x > 7050 or z > 345 or v < -180:
                continue
            if not (
                (u >= 6528 and x <= 6700 and z < 15 and v >= -180)
                or (u >= 6940 and x <= 7050 and z < 360 and v >= 226)
            ):
                continue
            _, _, q = patch.terrain(i, s, b, None)
            self.tiles[i] = (q, s, b)
            source.append(q["p"])
        self.triangles = np.vstack(source).astype(float)
        self.faces = sh.polygons(self.triangles[:, :, ::2])
        self.index = sh.STRtree(self.faces)
        a = np.concatenate(
            (self.triangles[:, :, ::2], np.ones((*self.triangles.shape[:2], 1))), axis=2
        )
        self.coeffs = (np.linalg.inv(a) @ self.triangles[:, :, 1, None])[:, :, 0]

    def at(self, x, z):
        k = self.index.query(sh.Point(x, z), predicate="intersects")
        if not len(k):
            raise ValueError((x, z))
        return float(self.coeffs[k[0]] @ [x, z, 1.0])

    def pave(self, g, polygon, mat, lift=0.045, reach=MID, axes=None):
        # Crossing paint and flags are clipped on every original terrain
        # edge, even where an IGN strip has a change of camber.
        for k in sorted(self.index.query(polygon, predicate="intersects")):
            section = self.faces[k].intersection(polygon)
            if section.area < 1e-6:
                continue
            for tri in pieces(section):
                if sh.is_ccw(sh.LinearRing(tri)):
                    tri.reverse()
                f = np.c_[tri, np.ones(3)] @ self.coeffs[k] + lift
                uv = np.array(tri) - np.array((6500, -200))
                if axes is not None:
                    uv = uv @ axes.T
                g.tri(*[(*p, h) for p, h in zip(tri, f)], mat, reach, uv)

    def cut(self, shape, h):
        for i, (q, s, (x, _, z, u, _, v)) in self.tiles.items():
            if sh.box(x, z, u, v).contains(shape):
                self.cuts.setdefault(i, []).append((shape, h))
                return
        raise ValueError(f"Stairwell crosses tile edge {shape.bounds}")

    def finish(self):
        for i, holes in self.cuts.items():
            q, s, b = self.tiles[i]
            x, y, z, u, _, v = b
            assert y > 2 and u - x == v - z == 128
            polys = sh.polygons(q["p"][:, :, ::2].astype(float))
            outer = sh.union_all([p for p, h in holes])
            assert len(sh.get_parts(outer)) == len(holes)
            keep = ~sh.intersects(polys, outer)
            parts = [q[keep]]

            def append(poly, source, height=None, parts=parts):
                a = np.c_[source["p"][:, ::2], np.ones(3)]
                interp = np.linalg.solve(a, np.c_[source["p"][:, 1], source["uv"]])
                for tri in pieces(poly):
                    coords = np.asarray(tri)
                    vals = np.c_[coords, np.ones(3)] @ interp
                    t = source.copy()
                    t["p"][:, ::2] = coords
                    t["p"][:, 1] = (
                        vals[:, 0] if height is None else [height(*p) for p in tri]
                    )
                    t["uv"] = vals[:, 1:]
                    r = t["p"].astype(float)
                    n = np.cross(r[1] - r[0], r[2] - r[0])
                    if abs(n[1]) < 1e-9:
                        continue
                    if n[1] < 0:
                        t = t[::-1]
                        n = -n
                    t["n"] = np.rint(127 * n / np.linalg.norm(n))
                    parts.append(t[None, :])

            for j in np.flatnonzero(~keep):
                append(polys[j].difference(outer), q[j])
                for hole, bottom in holes:
                    if not polys[j].intersects(hole):
                        continue
                    inset = hole.buffer(-0.084, join_style="mitre")
                    inside = polys[j].intersection(hole)

                    def height(X, Z, bottom=bottom, hole=hole):
                        return (
                            bottom
                            if hole.exterior.distance(sh.Point(X, Z)) > 0.042
                            else self.at(X, Z)
                        )

                    append(inside.difference(inset), q[j], height)
                    append(polys[j].intersection(inset), q[j], height)
            out = np.concatenate(parts)
            faces = sh.polygons(out["p"][:, :, ::2].astype(float))
            err = sh.symmetric_difference(sh.box(x, z, u, v), sh.union_all(faces)).area
            print("recut", i, "holes", len(holes), "triangles", len(out), "gaps", err)
            assert err < 1e-6 and abs(sum(sh.area(faces)) - 128**2) < 1e-6
            self.patch.replace(i, len(q), s, 0, 0, out)


PAINT = (0, (186, 184, 175))
CURB = (36, (174, 170, 165))
GRANITE = (36, (151, 148, 142), 6)


def crossings(g, s, lines):
    """Keep 474 mm stripes on asphalt. Never connect across refuge islands."""
    for center, direction, width, lanes in lines:
        u = np.asarray(direction, dtype=float)
        u /= np.linalg.norm(u)
        v = np.array([-u[1], u[0]])
        for a, b in lanes:
            n = int((b - a - 0.474) / 0.96) + 1
            for i in range(n):
                station = (a + b) / 2 + (i - (n - 1) / 2) * 0.96
                origin = center + station * u
                corners = [
                    origin + u * x + v * y
                    for x, y in (
                        (-0.237, -width),
                        (0.237, -width),
                        (0.237, width),
                        (-0.237, width),
                    )
                ]
                s.pave(g, sh.Polygon(corners), PAINT, 0.016)
