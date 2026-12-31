"""Audit roof intersections and bounds of the distant background."""

import numpy as np
import shapely as s
from old import X1, D, selected, shape
from paris_est68 import check as schema


def run():
    schema.EAST = X1
    blocks = list(schema.load(D / "lointain.ikh", 55324))
    previous = []
    for layer, q in selected():
        if layer != 1:
            continue
        pos = q["p"].astype(float)
        mask = np.any(
            ((pos[:, :, 0] > 6144) & (abs(pos[:, :, 2]) > 2304))
            | (
                (pos[:, :, 0] > 8704) & ((pos[:, :, 2] < -1024) | (pos[:, :, 2] > 1792))
            ),
            axis=1,
        )
        if mask.any():
            f = s.polygons(pos[mask, :, ::2])
            previous.extend(f[s.area(f) > 1e-6])
    old = s.union_all(previous)
    s.prepare(old)
    roofs = np.concatenate([q[q["id"][:, 0] == 10] for k, q in blocks if k == 1])
    faces = s.polygons(roofs["p"][:, :, ::2].astype(float))
    keep = s.area(faces) > 1e-6
    roofs = roofs[keep]
    faces = faces[keep]
    print("Roof area", s.area(faces).sum())
    overlap = s.area(s.intersection(faces[s.intersects(old, faces)], old)).sum()
    print("Overlap with existing structures", overlap)
    assert overlap < 0.001
    assert np.all([np.max(abs(q["p"][:, :, 2])) <= 4096 for k, q in blocks])
    q = np.concatenate([q for k, q in blocks if k == 1])
    pos = q["p"].reshape(-1, 3)
    print(
        "Outside position",
        np.count_nonzero(~s.intersects_xy(shape, pos[:, 0], pos[:, 2])),
    )
    print("Built bounds", pos.min(0), pos.max(0))
    tree = s.STRtree(faces)
    i, j = tree.query(faces, predicate="intersects")
    pick = i < j
    i, j = i[pick], j[pick]
    a = s.relate_pattern(faces[i], faces[j], "2********")
    overlap = s.area(s.intersection(faces[i[a]], faces[j[a]]))
    print("Pair overlap", overlap.sum(), "max", overlap.max(initial=0))
    first, second = i[a], j[a]
    both_flat = (np.ptp(roofs["p"][first, :, 1], axis=1) == 0) & (
        np.ptp(roofs["p"][second, :, 1], axis=1) == 0
    )
    coplanar = (
        abs(roofs["p"][first, 0, 1] - roofs["p"][second, 0, 1]) < 0.001
    ) & both_flat
    print(
        "Horizontal flat pairs sharing a plane",
        np.count_nonzero(coplanar),
        overlap[coplanar].sum(),
    )
    k = np.argmax(overlap)
    print("Largest overlap", roofs["p"][first[k]], roofs["p"][second[k]])
    print("Total relative overlap ppm", overlap.sum() * 1e6 / s.area(faces).sum())
    # Projecting all heights into XY flags even two roofs separated by storeys.
    # Bound the thickness of those slivers by the float32 spacing at this easting
    # and explicitly test surfaces that actually share the same plane.
    cut = s.intersection(faces[first], faces[second])
    widths = []
    overlaps_3d = []
    for f, g, region in zip(first, second, cut):
        if region.area <= 1e-10:
            continue
        tri = roofs["p"][[f, g]].astype(float)
        basis = np.stack([tri[:, :, 0], tri[:, :, 2], np.ones((2, 3))], axis=2)
        yplane = np.linalg.solve(basis, tri[:, :, 1, None])
        xy = s.get_coordinates(region)
        diff = (
            np.column_stack([xy, np.ones(len(xy))]) @ (yplane[0] - yplane[1])
        ).ravel()
        if np.max(abs(diff)) <= 0.001:
            overlaps_3d.append(region.area)
        rect = s.get_coordinates(s.minimum_rotated_rectangle(region))
        widths.append(np.linalg.norm(np.diff(rect, axis=0), axis=1).min())
    print("Maximum projected width, mm", 1000 * max(widths, default=0.0))
    print("Overlap in same physical plane, m²", sum(overlaps_3d))
    assert max(widths, default=0.0) <= 2 * np.spacing(np.float32(X1))
    assert sum(overlaps_3d) < 0.001


if __name__ == "__main__":
    run()
