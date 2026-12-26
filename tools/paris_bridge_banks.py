"""Recover the low quays beneath four outer spans and clear conflicting fixtures.

All edits are offline. Survey stations are measured along the crossing, v
along the bank. IGN ground returns disappear directly under the bridge.
Continue the grades observed at its two portals rather than interpolating
from the upper street to the river. Keep the existing dry/wet footprint.
"""

import hashlib
import struct
import zlib
from dataclasses import dataclass
from itertools import pairwise

import numpy as np
from paris_architecture import VERTEX
from paris_bridge_mesh import BASE, BED, FACING
from paris_halles import nearby
from paris_halles_mesh import FAR, MID, WARM

# IDs in the original lamp inventory, with measured XZ for the four parts
# of each standard in the *unmodified* geometry tiles. The light positions
# and the collision/render mesh must both lose exactly these standards.
LIGHTS = {
    3536: (5719.126, 1684.341),
    5335: (5730.198, 1675.692),
    18633: (5633.433, 1610.949),
    18919: (4637.211, 487.746),
    19195: (-712.282, 720.607),
    20382: (5741.084, 1666.917),
    20383: (5731.247, 1699.677),
    20954: (5207.879, 719.490),
    26852: (5874.130, 1586.884),
    31469: (5775.604, 1382.317),
    32158: (4636.051, 477.081),
    32908: (5861.884, 1571.547),
    33911: (5223.940, 727.047),
    34196: (4927.694, 860.941),
    34801: (4771.781, 761.918),
    34802: (4795.530, 775.235),
    34880: (4177.009, 7.531),
}
ORIGINAL = "7f4c8e5a8c61e1d0c61950a0dfb319cb84b31b7dedd3c9a32eb6b730481690b3"
REVISED = "68e6a0798ba49acc7ac4d8de6b6918a4d70f193a4260714c0cb5e4b75f9a018a"
ARLETTY = "1085d8e072dedf6a503543a865f6feb172c4c476b7d19ed7fa7d99c5d2fd6335"


def ordered(points):
    return np.lexsort((points[:, 1], points[:, 2], points[:, 0]))


def light_inventory(source):
    raw = (source / "lamps.ikl").read_bytes()
    fixtures = (source / "hiver.ikx").read_bytes()
    magic, crc, count = struct.unpack_from("<4sII", fixtures)
    points = np.frombuffer(raw, "<f4", offset=8).reshape(-1, 3)
    index = ordered(points)
    if (
        magic != b"IKX1"
        or zlib.crc32(points[index]) != crc
        or len(fixtures) != 12 + 8 * count
    ):
        raise ValueError("Mismatched Paris lamp and winter inventories")
    signature = hashlib.sha256(raw).hexdigest()
    if signature in (REVISED, ARLETTY):
        return raw, fixtures
    if signature != ORIGINAL:
        raise ValueError("Unrecognised Paris lighting inventory")
    if not np.allclose(
        points[list(LIGHTS), ::2], list(LIGHTS.values()), rtol=0, atol=0.002
    ):
        raise ValueError("Bridge lamp positions have changed")
    kept = np.delete(points, list(LIGHTS), axis=0)
    data = struct.pack("<4sI", b"IKL1", len(kept)) + kept.tobytes()
    if hashlib.sha256(data).hexdigest() != REVISED:
        raise ValueError("Incomplete lamp inventory")
    # IKX1 addresses *sorted* positions. Preserve every surviving pair
    # in its original order, including the direction of each garland.
    pairs = np.frombuffer(fixtures, dtype="<u4", offset=12).reshape(-1, 2)
    removed = np.isin(index, list(LIGHTS))
    drop = removed[pairs].any(axis=1)
    if drop.sum() != 3 or np.any(pairs[drop, 0] != pairs[drop, 1]):
        raise ValueError("Expected three single crowns and no broken cable")
    remap = (~removed).cumsum() - 1
    out = remap[pairs[~drop]].astype("<u4")
    lights = kept[ordered(kept)]
    if not np.array_equal(lights[out], points[index[pairs[~drop]]]):
        raise ValueError("Winter anchor moved")
    return data, struct.pack(
        "<4sII", magic, zlib.crc32(lights), len(out)
    ) + out.tobytes()


def clear_lamps(patch, source):
    points = np.array(list(LIGHTS.values()))
    removed = np.zeros(len(points), dtype=int)
    # A standard consists of four boxes. Sector boundaries can split it.
    for i, layer, detail, size, box, mesh in nearby(
        source, (-725, -5, 5900, 1710), include_relief=False
    ):
        if layer != 2 or detail:
            continue
        lo, hi = np.asarray(box).reshape(2, 3)[:, ::2]
        candidates = np.flatnonzero(
            ((lo - 0.3 < points) & (points < hi + 0.3)).all(axis=1)
        )
        if not len(candidates):
            continue
        xy = mesh["p"][:, :, [0, 2]]
        mask = np.zeros(len(mesh), dtype=bool)
        for k in candidates:
            hits = (abs(xy - points[k]) < 0.263).all(axis=(1, 2))
            if hits.any() and not np.isin(mesh["id"][hits], (7, 8)).all():
                raise ValueError("Overlapping mesh at a lamp")
            removed[k] += hits.sum()
            mask |= hits
        if mask.any():
            patch.replace(i, len(mesh), size, layer, detail, mesh[~mask])
    if not (removed == 48).all():
        raise ValueError(f"Incomplete lamp removal: {removed}")


def split(poly, axis, t):
    """Split a convex polygon by a station or portal, carrying height and dry fraction."""
    a, b = [], []
    for p, q in pairwise([*poly, poly[0]]):
        u, v = p[axis] - t, q[axis] - t
        if u <= 0:
            a.append(p)
        if u >= 0:
            b.append(p)
        if u * v < 0:
            # Interpolate from the same endpoint on both sides of a triangle.
            x, y = (p, q) if u < 0 else (q, p)
            r = x + (y - x) * ((t - x[axis]) / (y[axis] - x[axis]))
            a.append(r)
            b.append(r)
    return [side for side in (a, b) if len(side) >= 3]


@dataclass(frozen=True)
class Quay:
    # Centre station and slope of the retaining wall and of the coping.
    wall: float
    skew: float
    water: float
    bend: float
    h: float
    grade: float
    tilt: float
    street: float

    @property
    def sign(self):
        return 1 if self.water > self.wall else -1

    def level(self, s, v):
        return self.h + self.grade * (s - self.water) + self.tilt * v

    def terrain(self, g, mesh):
        origin, u, v = g.to_world(np.array([[0, 0], [1, 0], [0, 1.0]]))
        frame = np.array([u - origin, v - origin]).T
        p = mesh["p"].astype(float)
        st = (p[:, :, [0, 2]] - origin) @ frame
        s, z = st[..., 0], st[..., 1]
        r = self.sign * (s - self.wall - z * self.skew)
        width = abs(self.water - self.wall)
        inner, outer = g.w + 1.6, g.w + 6.6
        selected = (
            (r.max(1) > -3.5)
            & (r.min(1) < width + 2.5)
            & (z.min(1) < outer)
            & (z.max(1) > -outer)
        )
        if not selected.any():
            return mesh
        rows = np.dstack((r, z, p, (p[:, :, 1] > -2.59).astype(float)))
        cuts = [(0, t) for t in [-3.5, -0.13, 0.13, 1.45, width + 1.25, width + 2.5]]
        cuts.extend((1, t) for t in [-outer, -inner, inner, outer])
        faces = []
        for row in rows[selected]:
            pieces = [list(row)]
            for axis, t in cuts:
                if row[:, axis].min() < t < row[:, axis].max():
                    pieces = [part for poly in pieces for part in split(poly, axis, t)]
            for poly in pieces:
                faces.extend((poly[0], x, y) for x, y in pairwise(poly[1:]))
        values = np.asarray(faces)
        r, z = values[:, :, 0], values[:, :, 1]
        s = self.wall + z * self.skew + self.sign * r
        low = self.level(s, z)
        weight = np.clip((outer - abs(z)) / (outer - inner), 0, 1) * np.clip(
            (r + 3.5) / 3.37, 0, 1
        )
        weight *= np.clip((width + 2.5 - r) / 1.25, 0, 1)
        goal = low + (self.street - low) * np.clip((0.13 - r) / 0.26, 0, 1)
        target = (goal + 2.6) * values[:, :, 5] - 2.6
        pos = values[:, :, 2:5].copy()
        pos[:, :, 1] += weight * (target - pos[:, :, 1])
        new = np.zeros(pos.shape[:2], dtype=VERTEX)
        new["p"] = pos
        a, b, c = np.moveaxis(new["p"].astype(float), 1, 0)
        n = np.cross(b - a, c - a)
        n *= np.where(n[:, 1] < 0, -1.0, 1.0)[:, None]
        length = np.linalg.norm(n, axis=1)
        live = length > 1.0e-7
        n /= np.maximum(length, 1.0e-7)[:, None]
        new["n"] = np.rint(n * 127)[:, None]
        new["id"] = 5
        new["rgb"] = (175, 170, 155)
        # Retain the continuous service lane on the right bank. The
        # narrower pedestrian ports receive a cut-stone pavement.
        if self.sign < 0 or g.name == "senghor":
            path = (abs(z.mean(1)) <= inner) & (r.mean(1) > 0.07) & (n[:, 1] > 0.8)
            new["id"][path] = 21
            new["rgb"][path] = (183, 173, 153)
        stone = n[:, 1] < 0.66
        new["id"][stone] = 21
        new["rgb"][stone] = BED[1]
        out = np.concatenate((mesh[~selected], new[live]))

        # No missing terrain, even when a split passes through an old vertex.
        def area(m):
            a, b, c = np.moveaxis(m["p"].astype(float), 1, 0)
            return np.abs(np.cross(b - a, c - a)[:, 1]).sum() * 0.5

        if abs(area(out) - area(mesh)) > 0.05:
            raise ValueError("Quay footprint changed")
        return out

    def masonry(self, g):
        extent = g.w + 2.6
        for a, b in pairwise(np.linspace(-extent, extent, int(extent) + 1)):

            def course(edge, skew, back, front, bottom, top, finish, reach, a=a, b=b):
                def corners(v):
                    s = edge + skew * v
                    return [
                        (s + self.sign * t, v, self.level(s + self.sign * t, v) + y)
                        for t, y in (
                            (back, bottom),
                            (front, bottom),
                            (front, top),
                            (back, top),
                        )
                    ]

                p, q = corners(a), corners(b)
                for j in range(4):
                    i = (j + 1) % 4
                    g.quad(p[j], p[i], q[i], q[j], finish, reach)
                if a == -extent:
                    g.quad(*p, finish, reach)
                if b == extent:
                    g.quad(*q, finish, reach)

            # Courses along the edge hide only the terrain's waterline.
            course(self.water, self.bend, -2.36, 0.08, -4.1, -0.147, BASE, FAR)
            course(self.water, self.bend, -2.21, -0.57, -0.44, -0.018, BED, FAR)
            course(self.water, self.bend, -0.62, 0.14, -0.27, 0.064, FACING, FAR)
            course(self.water, self.bend, -0.19, 0.161, -0.49, -0.246, BED, MID)
            course(self.wall, self.skew, -0.03, 0.22, -0.19, 0.43, WARM, MID)


QUAYS = {
    "change": Quay(8.76, -0.044, 21.59, -0.036, 2.411, -0.028, -0.0017, 8.94),
    "notre-dame": Quay(2.84, -0.019, 15.11, -0.074, 3.015, -0.017, -0.0052, 9.72),
    "marie": Quay(95.36, -0.036, 88.02, 0.021, 2.81, 0.041, -0.001, 9.79),
    "archeveche": Quay(60.32, 0.0, 49.75, -0.035, 1.79, 0.027, 0.005, 7.64),
    "senghor": Quay(0.45, 0.01, 7.14, 0.009, 1.47, -0.032, -0.003, 6.46),
}


def low_quay(patch, source, g):
    if g.name not in QUAYS:
        return
    q = QUAYS[g.name]
    x, z = g.to_world(np.array([q.wall, 0.0]))
    radius = g.w + 26
    for i, layer, detail, size, _, mesh in nearby(
        source, (x - radius, z - radius, x + radius, z + radius), include_relief=False
    ):
        if layer:
            continue
        out = q.terrain(g, mesh)
        if out is not mesh:
            patch.replace(i, len(mesh), size, 0, detail, out)
    q.masonry(g)
