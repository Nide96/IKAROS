"""Screen a detailed IKP2 mesh for large, almost coplanar faces.

The test includes hidden faces. The area threshold is in the projection
normal to the dominant local axis of the first triangle. Count pairs, not
unique patches or pixels. Requires the source metadata used by frame().
"""

import argparse
from itertools import islice
from pathlib import Path

import numpy as np
import shapely as sh
from paris_monument_check import meshes
from paris_monuments import NAMES, SHIFT, frame


def overlaps(triangles, distance=0.0008, area=0.03):
    p = np.asarray(triangles, dtype=float)
    a, b, c = p.transpose(1, 0, 2)
    normal = np.cross(b - a, c - a)
    lengths = np.linalg.norm(normal, axis=1)
    valid = lengths > 2 * area  # A projection cannot enlarge the triangle.
    p = p[valid]
    if not len(p):
        return 0
    n = normal[valid] / lengths[valid, None]
    # Pad the broad phase in all three axes. Two close vertical walls can
    # project to parallel line segments with disjoint ground envelopes.
    lo, hi = p.min(axis=1) - distance, p.max(axis=1) + distance
    boxes = sh.box(lo[:, 0], lo[:, 2], hi[:, 0], hi[:, 2])
    tree = sh.STRtree(boxes)

    def close(i, j):
        delta = p[i] - p[j, :1]
        return (abs(np.einsum("ijk,ik->ij", delta, n[j])) < distance).all(axis=1)

    count = 0
    for start in range(0, len(p), 1024):
        i, j = tree.query(boxes[start : start + 1024])
        i += start
        keep = (i < j) & (hi[i, 1] >= lo[j, 1]) & (hi[j, 1] >= lo[i, 1])
        i, j = i[keep], j[keep]
        both = close(i, j) & close(j, i)
        i, j = i[both], j[both]
        axes = abs(n[i]).argmax(axis=1)
        for axis in range(3):
            mask = axes == axis
            if not mask.any():
                continue
            left = sh.polygons(np.delete(p[i[mask]], axis, axis=2))
            right = sh.polygons(np.delete(p[j[mask]], axis, axis=2))
            count += int(np.count_nonzero(sh.area(sh.intersection(left, right)) > area))
    return count


def check(path, name):
    index = NAMES.index(name)
    centre, axes = frame(name)
    with_mesh = islice(meshes(path), index, index + 1)
    p = next(with_mesh).astype(float)
    p[:, :, [0, 2]] = (p[:, :, [0, 2]] - centre - SHIFT.get(index, (0, 0))) @ axes
    return overlaps(p)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("maps", type=Path, nargs="+")
    parser.add_argument("--site", choices=NAMES, default="paris-pantheon")
    args = parser.parse_args()
    for path in args.maps:
        print(path, args.site, check(path, args.site))
