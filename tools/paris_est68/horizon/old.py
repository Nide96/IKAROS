"""Last effective geometry adjacent to the background strips."""

import struct
import zlib
from pathlib import Path

import numpy as np
import shapely as s
from paris_architecture import ROOT, VERTEX
from paris_est68.check import load
from paris_est68.existing import active
from paris_est68.ground import basin
from paris_halles import nearby

D = Path(".work/phase16/horizon").resolve()
X0 = 6144
X1 = 10240
Z0 = -4096
Z1 = 4096
tiles = [
    (x, z)
    for z in range(Z0, Z1, 128)
    for x in range(X0, X1, 128)
    if not (-2304 <= z < 2304 and x < 8704) and not (-1024 <= z < 1792)
]
shape = s.box(X0, Z0, X1, Z1) - (
    s.box(X0, -2304, 8704, 2304) | s.box(8704, -1024, X1, 1792)
)
assert len(tiles) == 1064


def selected():
    patch, alive = active()
    for i, k, d, size, b, q in nearby(
        ROOT, (6143.99, -4096, 6144, 4096), include_relief=False
    ):
        if i not in alive and k in (0, 1) and (b[2] <= -2304 or b[5] >= 2304):
            yield k, q
    for i, (path, offset, kind, n, size, b) in alive.items():
        if kind not in (0, 1) or b[3] < 6144 or (b[2] > -1024 and b[5] < 1792):
            continue
        with path.open("rb") as f:
            f.seek(offset)
            q = np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(n, 3)
        yield kind, q
    for k, q in load(ROOT / "belleville.ikh", patch.base):
        if k in (0, 1):
            yield k, q


def data():
    pins = {}
    roofs = []
    for k, q in selected():
        p = q["p"].reshape(-1, 3)
        x, _y, z = p.T
        if k == 0:
            ok = (
                ((x == 6144) & (abs(z) >= 2304))
                | ((x == 8704) & ((z <= -1024) | (z >= 1792)))
                | ((x <= 8704) & (x >= 6144) & (abs(z) == 2304))
                | ((x >= 8704) & ((z == -1024) | (z == 1792)))
            )
            for u, h, v in p[ok]:
                assert pins.setdefault((u, v), h) == h, (u, v, h)
        else:
            ok = ((x > 6144) & (abs(z) > 2304)) | (
                (x > 8704) & ((z < -1024) | (z > 1792))
            )
            if np.any(ok):
                f = s.polygons(
                    q["p"][ok.reshape(-1, 3).any(axis=1), :, ::2].astype(float)
                )
                roofs.extend(f[s.area(f) > 1e-6])
    patch, _ = active()
    with (ROOT / "belleville.ikh").open("rb") as f:
        m, a, b = struct.unpack("<4sII", f.read(12))
        assert m == b"IKH1" and patch.base == a
        patch.base = patch.next = a + b
    old = s.union_all(roofs).buffer(0.015, join_style="mitre")
    s.prepare(old)
    return patch, pins, old, basin(Path(".work/paris/data"))
