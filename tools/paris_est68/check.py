"""Audit packed IKH1 geometry against the delivered 0.67 ground edges."""

import hashlib
import struct
import sys
import zlib
from collections import Counter
from pathlib import Path

import numpy as np
import shapely as s
from paris_architecture import VERTEX
from paris_est68.existing import BANDS, EAST, WEST, active, adjacent
from paris_est68.ground import basin, old_edges
from paris_est68.houses import old_buildings
from paris_est68.trees import GroundQuery


def load(file, base):
    with file.open("rb") as f:
        magic, b, n = struct.unpack("<4sII", f.read(12))
        assert magic == b"IKH1" and b == base and 1 <= n <= 2048
        for expected, record in enumerate(
            struct.iter_unpack("<7I6f", f.read(52 * n)), b
        ):
            idx, old, prior, kind, detail, count, size, *bounds = record
            assert idx == expected and old == prior == detail == 0 and kind in (0, 1, 3)
            assert 0 < size <= 4000000 and 0 < count <= (512 if kind == 3 else 50000)
            raw = zlib.decompress(f.read(size))
            if kind == 3:
                q = np.frombuffer(raw, "<f4").reshape(count, 9)
                assert np.isfinite(q).all() and np.isin(q[:, 8], [5, 6, 7]).all()
                assert np.all((q[:, 3] > 0.1) & (q[:, 3] < 3.3))
                p = q[:, :3]
            else:
                q = np.frombuffer(raw, VERTEX).reshape(count, 3)
                assert np.isfinite(q["p"]).all() and np.isfinite(q["uv"]).all()
                assert np.min(np.linalg.norm(q["n"].astype(float), axis=2)) > 125.0
                p = q["p"].reshape(-1, 3)
            assert np.min(p[:, 0]) >= WEST and np.max(p[:, 0]) <= EAST
            assert (p >= bounds[:3]).all() and (p <= bounds[3:]).all()
            assert bounds[0] >= 6100 and bounds[3] <= 10240
            yield kind, q
        assert not f.read(1)


def check(path, work):
    patch, old = active()
    rows = list(adjacent(old))
    pins = old_edges(rows)
    river = basin(work / "paris/data")
    blocks = list(load(path, patch.base))
    print(
        path.name,
        len(blocks),
        path.stat().st_size,
        hashlib.sha256(path.read_bytes()).hexdigest(),
    )
    print("Blocks", Counter(k for k, q in blocks))
    print("Counts", {k: sum(len(q) for l, q in blocks if l == k) for k in (0, 1, 3)})
    assert sum(k == 0 for k, _ in blocks) == len(BANDS)
    tiles = {}
    shared = 0
    dry = 0.0
    for (x, z), (layer, q) in zip(BANDS, blocks):
        assert layer == 0
        p = q["p"].reshape(-1, 3).astype(float)
        assert (
            np.all(p[:, 0] >= x)
            and np.all(p[:, 0] <= x + 128)
            and np.all(p[:, 2] >= z)
            and np.all(p[:, 2] <= z + 128)
        )
        polys = s.polygons(p.reshape(-1, 3, 3)[:, :, ::2])
        assert s.coverage_is_valid(polys)
        area = s.area(polys).sum()
        wet = river.intersection(s.box(x, z, x + 128, z + 128))
        if wet.is_empty:
            assert abs(area - 16384) < 1.0e-6
        else:
            assert (
                s.box(x, z, x + 128, z + 128) - s.coverage_union_all(polys) - river
            ).area < 1.0
        dry += area
        edges = {}
        for axis, start in ((0, x), (2, z)):
            for val in (start, start + 128):
                v = np.unique(p[p[:, axis] == val], axis=0)
                c = {tuple(a) for a in v}
                assert len(c) == len({(a[0], a[2]) for a in v})
                edges[axis, val] = c
                key = (x - 128, z) if axis == 0 else (x, z - 128)
                if val == start and key in tiles:
                    other = tiles[key][axis, val]
                    assert other == c, (key, val, c - other, other - c)
                    shared += len(c)
                if (axis == 0 and val == WEST) or (axis == 2 and val in (-1024, 1792)):
                    prior = {
                        (u, h, w)
                        for (u, w), h in pins.items()
                        if x <= u <= x + 128
                        and z <= w <= z + 128
                        and (u, w)[axis // 2] == val
                    }
                    assert not any(h > 0 for u, h, w in prior ^ c), (
                        x,
                        z,
                        axis,
                        val,
                        prior ^ c,
                    )
                    shared += len(prior & c)
        tiles[x, z] = edges
    print("Checked edge pairs", shared, "surface", round(dry, 2))
    query = GroundQuery([q for k, q in blocks if k == 0])
    roots = np.concatenate([q for k, q in blocks if k == 3])
    diff = np.array([query.height(float(x), float(z)) - y for x, y, z in roots[:, :3]])
    print("Tree roots", len(roots), "burial range", float(min(diff)), float(max(diff)))
    assert np.max(abs(diff - 0.26)) < 0.00005
    # Reject any overlap with buildings projecting east from the original map.
    layer = np.concatenate([q for k, q in blocks if k == 1])
    roofs = layer[layer["id"][:, 0] == 10]
    assert np.all(roofs["n"][:, :, 1] >= 0)
    faces = s.polygons(roofs["p"][:, :, ::2].astype(float))
    faces = faces[s.area(faces) > 1.0e-7]
    tree = s.STRtree(faces)
    prior, _ = old_buildings(rows, clearance=0.0)
    adjacent_faces = faces[tree.query(prior, predicate="intersects")]
    old_overlap = s.area(s.intersection(prior, adjacent_faces)).sum()
    print("0.67 roof overlap m²", old_overlap)
    assert old_overlap < 1e-6
    area = s.area(faces).sum()
    print("Packed roof triangles", len(faces), "area", area)
    a, b = tree.query(faces, predicate="intersects")
    pick = a < b
    a, b = a[pick], b[pick]
    # Only non-edge contacts can overlap, equivalent to DE-9IM interior intersection.
    inside = s.relate_pattern(faces[a], faces[b], "2********")
    overlap = s.area(s.intersection(faces[a[inside]], faces[b[inside]]))
    print("Roof pair overlap m²", overlap.sum(), "max", overlap.max(initial=0))
    assert overlap.sum() < 0.1
    print("All checks passed")


if __name__ == "__main__":
    check(*map(Path, sys.argv[1:3]))
