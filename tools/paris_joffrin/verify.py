"""Geometric checks on the packed stairs and the tile, independent of the renderer."""

import struct
import zlib
from pathlib import Path

import numpy as np
import shapely as sh
from paris_architecture import ROOT, VERTEX
from paris_est68.trees import GroundQuery
from paris_joffrin.station import GATES, local


def geometry(path: Path):
    with path.open("rb") as f:
        magic, base, n = struct.unpack("<4sII", f.read(12))
        assert magic == b"IKH1" and n >= 4
        headers = list(struct.iter_unpack("<7I6f", f.read(n * 52)))
        shell = []
        for i, _, _, layer, _, count, size, *box in headers:
            data = zlib.decompress(f.read(size))
            if i >= base and layer == 1:
                shell.append(np.frombuffer(data, VERTEX).reshape(count, 3))
            if i == 111:
                assert (
                    layer == 0
                    and box[::3] == [3968, 4096]
                    and box[2::3] == [-3968, -3840]
                )
                floor = np.frombuffer(data, VERTEX).reshape(count, 3)
    footprint = sh.polygons(floor["p"][:, :, ::2].astype(float))
    assert abs(sh.union_all(footprint).area - 16384) < 1.0e-5
    assert abs(sh.area(footprint).sum() - 16384) < 1.0e-5
    return GroundQuery([floor]), np.concatenate(shell)["p"].astype(float)


def check_stairs(path=ROOT / "joffrin.ikh"):
    terrain, shell = geometry(path)
    horizontal = np.ptp(shell[:, :, 1], axis=1) < 1e-5
    horizontal_faces = sh.polygons(shell[horizontal][:, :, ::2])
    heights = shell[horizontal][:, 0, 1]
    tree = sh.STRtree(horizontal_faces)
    for (pt, vec, length, w, h), steps in zip(GATES, [19, 24]):
        f = local(pt, vec)
        probes = []
        for k in range(steps):
            for u in (-w + 0.238, -0.25, 0, 0.25, w - 0.238):
                for v in (0.11, 0.53, 0.9):
                    x, z = f(np.array([u, -(k + v) * (length - 0.56) / steps]))
                    y = h - (k + 1) * 3.21 / steps
                    floor = terrain.height(x, z)
                    assert abs(floor - h + 3.61) < 1e-4, (x, z, floor)
                    indices = tree.query(sh.Point(x, z), predicate="intersects")
                    assert len(indices) and abs(y - max(heights[indices])) < 1e-4, (
                        x,
                        z,
                        indices,
                    )
                    probes.append(y - floor)
        print(
            f"{steps} marches, {len(probes)} points contrôlés, garde sous les marches {min(probes):.3f} m."
        )
    print(
        "Sol de 128 m × 128 m, 16 384 m² couverts, aucune superposition de surface mesurable."
    )


if __name__ == "__main__":
    check_stairs()
