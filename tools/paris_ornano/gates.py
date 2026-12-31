"""OSM stair axes in IKAROS coordinates. Areas to reserve before planting trees."""

import numpy as np
import shapely as sh
from paris_halles_mesh import pieces
from paris_joffrin.station import local

# Opening, closed end, clear half-width, depth datum, steps
GATES = [
    ((4262.18, -4090.46), (4264.36, -4086.03), 1.01, 25.30, 22),
    ((4285.63, -4094.78), (4288.10, -4090.10), 1.04, 25.20, 22),
    ((4026.91, -4496.47), (4028.16, -4491.13), 1.57, 25.10, 21),
    ((4074.83, -4508.59), (4077.34, -4503.84), 1.33, 25.00, 21),
    ((4073.70, -4485.30), (4076.53, -4490.87), 1.43, 24.20, 22),
    ((4052.28, -4472.86), (4047.40, -4472.96), 1.38, 24.60, 22),
    ((4086.97, -4462.22), (4089.49, -4457.19), 1.22, 23.80, 20),
]


def open_stairs(q):
    """Split only intersected faces, preserving their source UV and slope.
    Walls and stairs overlap each cut in plan.
    A dark backplate terminates the descent.
    """
    wells = []
    for pt, end, w, h, count in GATES:
        vec = np.subtract(end, pt)
        length = np.linalg.norm(vec)
        f = local(pt, vec)
        wells.append(
            (
                sh.Polygon(f(np.array([[-w, 0], [w, 0], [w, -length], [-w, -length]]))),
                h - 3.61,
            )
        )
    cut = sh.union_all([p for p, h in wells])
    triangles = sh.polygons(q["p"][:, :, ::2].astype(float))
    active = sh.intersects(triangles, cut)
    if not active.any():
        return q
    new = []
    for face, poly in zip(q[active], triangles[active]):
        p = face["p"].astype(float)
        basis = np.column_stack((p[:, ::2], np.ones(3)))
        values = np.column_stack((p[:, 1], face["uv"]))
        proj = np.linalg.solve(basis, values)
        for area, y in [
            (poly.difference(cut), None),
            *((poly.intersection(r), h) for r, h in wells),
        ]:
            for coords in pieces(area):
                r = face.copy()
                r["p"][:, ::2] = coords
                interp = np.column_stack((coords, np.ones(3))) @ proj
                r["p"][:, 1] = interp[:, 0] if y is None else y
                r["uv"] = interp[:, 1:]
                a, b, c = r["p"].astype(float)
                up = np.cross(b - a, c - a)[1]
                if abs(up) > 1e-8:
                    new.append(r if up > 0 else r[::-1])
    out = np.concatenate((q[~active], np.array(new, dtype=q.dtype)))
    rings = sh.polygons(out["p"][:, :, ::2].astype(float))
    assert abs(sh.union_all(rings).area - 128**2) < 1e-5
    assert abs(sh.area(rings).sum() - 128**2) < 1e-5
    return out
