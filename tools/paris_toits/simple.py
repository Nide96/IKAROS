"""Conservative fit of a terrace or one/two slopes when a full reconstruction fails."""

import numpy as np
import shapely as sh
import shapely.ops
from paris_pack import quad

from .match import outline


def solve(a, z):
    # IRLS. Avoid pulling the ridge up towards chimney pots or down through
    # a glazed skylight. There must still be a substantial set of inliers.
    use = np.ones(len(z), bool)
    for it in range(3):
        q, _, rank, _ = np.linalg.lstsq(a[use], z[use], rcond=None)
        if rank < len(q) or not np.isfinite(q).all():
            return
        d = np.abs(a @ q - z)
        use = d <= max(0.26, 2.7 * np.median(d))
        if use.sum() < 0.7 * len(z):
            return
        if use.all():
            break
    return q, d


def surface(params, points):
    x, z, y, sx, sz, l, m, cut, fold = params
    u = points[:, 0] - x
    v = points[:, 1] - z
    return y + sx * u + sz * v + fold * np.abs(l * u + m * v - cut)


def propose(g, xy, h):
    n = len(xy)
    if n < 9:
        return
    # The validation cells are interlaced but not used in least squares.
    test = (np.floor(xy[:, 0]) + 2 * np.floor(xy[:, 1])) % 5 == 1
    if n < 22 or min(test.sum(), (~test).sum()) < 3:
        test = np.arange(n) % 4 == 0
    z = h[~test]
    c = xy[~test].mean(0)
    x, y = c
    d = xy - c
    flat = np.median(z)
    constant = [x, y, flat, 0, 0, 0, 0, 0, 0]
    options = []

    def evaluate(kind, p, penalty):
        pred = surface(p, xy)
        err = np.abs(pred - h)
        if (
            np.quantile(err, 0.90) > 0.76
            or np.mean(err) > 0.34
            or err[test].mean() > 0.44
        ):
            return
        if np.count_nonzero(err > 1.3) > 0.042 * len(h):
            return
        options.append((np.mean(err) + 0.5 * err[test].mean() + penalty, kind, p))

    if np.ptp(np.percentile(z, [10, 90])) < 0.68:
        evaluate("terrace", constant, 0)
    if n >= 14 and np.ptp(np.percentile(z, [10, 90])) > 0.38:
        a = np.column_stack([np.ones(n), d])
        ans = solve(a[~test], z)
        if ans:
            q, _err = ans
            if 0.055 < np.linalg.norm(q[1:]) < 1.46:
                evaluate("plane", [x, y, *q, 0, 0, 0, 0], 0.035)
        if n >= 28 and (not options or options[-1][0] > 0.24):
            p = np.asarray(sh.oriented_envelope(g).exterior.coords)
            for vec in np.diff(p[:3], axis=0):
                axis = vec / np.linalg.norm(vec)
                u = d @ axis
                left, right = np.percentile(u[~test], [3, 97])
                if right - left < 3:
                    continue
                for cut in np.linspace(left, right, 9)[2:-2]:
                    if min((u < cut).sum(), (u > cut).sum()) < 6:
                        continue
                    trial = solve(np.column_stack((a, np.abs(u - cut)))[~test], z)
                    if not trial:
                        continue
                    q, _err = trial
                    if not 0.12 < abs(q[3]) < 1.65:
                        continue
                    # A shallow valley is allowed if both sides are observed.
                    if (
                        max(
                            np.linalg.norm(q[1:3] + sign * axis * q[3])
                            for sign in (-1, 1)
                        )
                        > 1.75
                    ):
                        continue
                    if abs(q[1:3] @ axis) > 0.84 * abs(q[3]):
                        continue
                    evaluate(
                        "ridge" if q[3] < 0 else "valley",
                        [x, y, *q[:3], *axis, cut, q[3]],
                        0.084,
                    )
    if options:
        _, kind, coeffs = min(options, key=lambda row: row[0])
        return kind, [float(t) for t in coeffs]


def build(g, params):
    """Split courtyard rings at the fold, including any interrupted spans."""
    x, y, _, _, _, l, m, cut, fold = params
    p, adj = outline(g)
    a0 = p
    z0 = p[adj]
    parts = [g]
    ids = np.arange(len(p))
    if fold:
        axis = np.array([l, m])
        center = np.array([x, y]) + cut * axis
        line = sh.LineString(
            center + np.array([-1.0, 1.0])[:, None] * [m, -l] * max(g.length, 10)
        )
        parts = list(shapely.ops.split(g, line).geoms)
        if len(parts) < 2:
            return
        d = (p - center) @ axis
        cross = (d * d[adj]) < -1e-10
        t = d[cross] / (d[cross] - d[adj][cross])
        at = a0[cross] + t[:, None] * (z0 - a0)[cross]
        ids = np.r_[ids, ids[cross]]
        a0 = np.vstack([a0, at])
        end = z0[cross]
        z0[cross] = at
        z0 = np.vstack([z0, end])
    faces = []
    pitches = []
    for part in parts:
        group = sh.get_parts(sh.constrained_delaunay_triangles(part))
        if not len(group):
            return
        faces.append(sh.get_coordinates(group).reshape(-1, 4, 2)[:, :3].reshape(-1, 2))
        pitches.append(len(group))

    def lift(xz):
        return np.column_stack([xz[:, 0], surface(params, xz), xz[:, 1]])

    roof = lift(np.vstack(faces)).reshape(-1, 3, 3)
    left, right = lift(a0), lift(z0)
    tops = np.full(len(p), np.inf)
    np.minimum.at(tops, ids, np.minimum(left[:, 1], right[:, 1]))
    la, lb = left.copy(), right.copy()
    la[:, 1] = lb[:, 1] = tops[ids]
    gables = np.stack([la, lb, right, left], axis=1)[:, quad].reshape(-1, 3, 3)
    return (tops, roof, gables, [2] * len(ids)), pitches
