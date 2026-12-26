"""Rejoin the two low towpaths under Pont Royal and the Pont des Arts."""

import argparse
from pathlib import Path
import re
import struct
import zlib

import numpy as np
import shapely as sh
from paris_guichets_sol import boundary, recut
from paris_halles import nearby, encode, Overlay, ROOT, VERTEX
from paris_halles_mesh import Mesh, STONE, WARM, SHADE, IRON, FAR, CLOSE
from paris_quais90 import Section, Surface


class Towpath(Section):
    """The wall, cap, cobbles, and bank share the cut edges of the ground."""

    def profile(self, u):
        low, top, wall, edge = (self.at(u, k) for k in range(1, 5))
        # Ease the upper street into the lower historical deck of Pont Royal.
        reach = 16.0 if self.kind == "royal" else 2.4
        inset = 0.52 if self.kind == "royal" else 1.55
        return (
            [
                wall - reach,
                wall - inset,
                wall - 0.42,
                wall - 0.08,
                wall,
                wall + 0.16,
                edge - 0.36,
                edge,
                edge + 0.095 if self.kind == "royal" else edge + 0.8,
            ],
            [top, top, top, top + 0.045, low + 0.17, low + 0.095, low - 0.06, low - 0.075, low - 0.085],
            [None, "dalle", "pierre", "mur", "socle", "pave", "pierre", None],
        )


def sections():
    # OSM 54201721, 54201553. Station, lower and upper grades, wall,
    # river edge. Overhead returns have been excluded from the low grades.
    royal = Towpath(
        [(2950.877, -405.022), (2980.007, -389.774)],
        [
            (-3.8, 1.39, 8.79, -3.55, 3.04),
            (0.0, 1.41, 8.20, -3.03, 3.13),
            (2.0, 1.42, 7.94, -2.24, 3.13),
            (5.0, 1.44, 7.52, -2.24, 3.24),
            (8.0, 1.45, 7.30, -2.24, 3.30),
            (12.0, 1.47, 7.29, -2.30, 3.32),
            (18.0, 1.50, 7.30, -2.40, 3.27),
            (24.0, 1.53, 7.34, -2.49, 3.45),
            (26.0, 1.54, 7.41, -2.52, 3.47),
            (30.0, 1.56, 7.86, -2.60, 3.46),
            (34.0, 1.59, 8.49, -3.25, 3.46),
            (38.0, 1.65, 8.90, -3.53, 3.54),
            (42.0, 1.69, 9.03, -3.95, 3.55),
        ],
        "royal",
    )
    arts = Towpath(
        [(3516.027, -222.036), (3527.889, -218.289)],
        [
            (-7.5, 2.30, 7.19, -3.04, 2.85),
            (-4.5, 2.30, 7.24, -2.93, 2.85),
            (-2.0, 2.30, 7.30, -2.50, 2.52),
            (0.0, 2.30, 7.35, -2.18, 2.42),
            (1.0, 2.30, 7.55, -2.17, 2.32),
            (4.0, 2.29, 7.68, -2.15, 2.22),
            (8.0, 2.28, 7.68, -2.12, 1.55),
            (11.0, 2.27, 7.55, -2.10, 1.28),
            (14.0, 2.27, 7.31, -1.99, 1.21),
            (18.0, 2.27, 7.30, -2.25, 1.24),
            (22.0, 2.27, 7.31, -2.52, 1.33),
            (28.0, 2.28, 7.38, -3.09, 1.48),
            (36.0, 2.29, 7.52, -3.892, 1.65),
            (40.0, 2.29, 7.54, -4.35, 1.68),
            (44.0, 2.27, 7.56, -4.98, 1.65),
        ],
        "port",
    )
    return royal, arts


def waterline(mesh):
    """Intersection of the triangulated bank with y=0 after float32 packing."""
    p = mesh["p"].astype(float)
    q = np.roll(p, 1, axis=1)
    crossed = (p[:, :, 1] < 0) != (q[:, :, 1] < 0)
    a, b = p[crossed], q[crossed]
    points = a[:, ::2] + (b[:, ::2] - a[:, ::2]) * a[:, 1:2] / (a[:, 1:2] - b[:, 1:2])
    return sh.union_all(sh.linestrings(points.reshape(-1, 2, 2)))


def flatten_lip(mesh, section):
    """Level the dry lip on the outer edge under the first arch.

    The old bridge hump extends to dry vertices shared with the river bank.
    Where an affected edge runs to the bed, retain its waterline by inserting
    a vertex 16 cm above water, identically on the two incident triangles.
    """
    points = mesh["p"]
    u, v = section.local(points[:, :, ::2]).transpose(2, 0, 1)
    h = points[:, :, 1]
    start, stop = (1.0, 32.0) if section.kind == "royal" else (-3.0, 41.0)
    weight = np.minimum.reduce(
        [(u - start) / 2.0, (stop - u) / 2.0, (v - section.at(u, 4) + 0.36) / 0.36, 7.0 - v]
    ).clip(0, 1)
    change = (weight > 0) & (h > 0.3)
    edge = np.maximum(0.0, v - section.at(u, 4))
    apron = 0.18 if section.kind == "royal" else 0.85
    slope = np.maximum(0.25, section.at(u, 1) - 0.075 - 0.155 * edge - 2.45 * np.maximum(0.0, edge - apron))
    target = np.where(change, h + weight * (slope - h), h)
    split = change.any(1) & (h.min(1) < 0.16)
    output = mesh.copy()
    output["p"][:, :, 1] = target
    # Cut the shore using the original heights. Never interpolate in the
    # new frame, as this would retract the Seine under the bridge.
    new = []
    for i in np.flatnonzero(split):
        verts = list(output[i])
        faces = [(0, 1, 2)]
        for a in range(3):
            if not change[i, a]:
                continue
            for b in range(3):
                if h[i, b] >= 0.16:
                    continue
                t = (0.16 - h[i, b]) / (h[i, a] - h[i, b])
                mid = mesh[i, a].copy()
                for key in ("p", "uv"):
                    v0, v1 = (mesh[key][i, k].astype(float) for k in (b, a))
                    mid[key] = v0 + (v1 - v0) * t
                # Split the triangle incident to this particular edge.
                for j, face in enumerate(faces):
                    if a in face and b in face:
                        faces[j : j + 1] = [
                            tuple(len(verts) if k == end else k for k in face) for end in (a, b)
                        ]
                        verts.append(mid)
                        break
                else:
                    raise ValueError("Missing edge in shoreline")
        new.extend([[verts[k] for k in face] for face in faces])
    result = np.concatenate([output[~split], np.asarray(new, dtype=VERTEX)])
    fix = np.r_[change.any(1)[~split], np.ones(len(new), bool)]
    a, b, c = result["p"][fix].astype(float).transpose(1, 0, 2)
    normal = np.cross(b - a, c - a)
    flip = normal[:, 1] < 0
    idx = np.flatnonzero(fix)[flip]
    result[idx] = result[idx, ::-1]
    normal[flip] *= -1
    if np.any(normal[:, 1] <= 0):
        raise ValueError("Degenerate shoreline")
    result["n"][fix] = np.rint(normal * 127 / np.linalg.norm(normal, axis=1)[:, None])[:, None]
    if not np.array_equal(boundary(result), boundary(mesh)):
        raise ValueError("Open bank edge")
    return result


def adjust_ribs(patch, arts):
    # The first five feet used to disappear in the raised ground. Carry
    # their flanges and web together to the abutment, below the deck beams.
    for i, record in [(4131, patch.structures[4131]), (50131, patch.accessories[50131])]:
        path, offset, n, size, _, *details = record
        if path.name != "arts.ikh":
            raise ValueError(f"Unexpected Pont des Arts source for {i}")
        with path.open("rb") as f:
            f.seek(offset)
            m = np.frombuffer(zlib.decompress(f.read(size)), dtype=VERTEX).reshape(n, 3).copy()
        p = m["p"]
        v = arts.local(p[:, :, ::2])[:, :, 1]
        k = np.clip((7.1 - p[:, :, 1]) / 3.2, 0, 1) * np.clip((6.0 - v) / 4.0, 0, 1)
        p[:, :, ::2] -= 1.05 * k[:, :, None] * arts.axes[1]
        use = np.any(k > 0, axis=1)
        a, b, c = p[use].astype(float).transpose(1, 0, 2)
        normal = np.cross(b - a, c - a)
        m["n"][use] = np.rint(normal * 127 / np.linalg.norm(normal, axis=1)[:, None])[:, None]
        if i == 4131:
            patch.rebuild_structure(i, m)
        else:
            patch.records[i] = n, size, *encode(258, details[0], m)


def supports(arts):
    # Five end bearings of the existing iron ribs on a common abutment.
    g = Mesh(lambda uv: arts.to_world(uv[..., 0], uv[..., 1]))
    for x in (0.865, 3.354, 5.966, 8.578, 11.068):
        v = -1.56 + (x - 0.865) * 0.029
        g.box(x - 0.46, v - 1.60, x + 0.46, v - 0.11, 2.23, 3.17, WARM)
        g.box(x - 0.50, v - 1.63, x + 0.50, v - 0.06, 3.17, 3.29, SHADE)
        g.box(x - 0.53, v - 1.64, x + 0.53, v + 0.01, 3.29, 3.46, STONE)
        g.box(x - 0.28, v - 0.52, x + 0.28, v + 0.035, 3.46, 3.62, IRON)
    # Quai François-Mitterrand. Two runs of crossed iron panels on the
    # stone coping. The stairs and both ends of the deck remain clear.
    for start, end in [(-4.3, 0.25), (11.64, 40.7)]:

        def at(x, h):
            return x, arts.at(x, 3) - 0.24, arts.at(x, 2) + h

        xx = np.linspace(start, end, int(np.ceil((end - start) / 1.82)) + 1)
        for x in xx:
            g.beam(at(x, -0.1), at(x, 1.03), 0.074, IRON, FAR, ends=True)
            g.beam(at(x, 0.05), at(x, 0.17), 0.12, IRON, CLOSE, ends=True)
        for a, b in zip(xx, xx[1:]):
            g.beam(at(a, 1.0), at(b, 1.0), 0.092, IRON, FAR)
            g.beam(at(a, 0.16), at(b, 0.16), 0.053, IRON, CLOSE)
            for y, z in [(0.16, 1.0), (1.0, 0.16)]:
                g.beam(at(a, y), at(b, z), 0.041, IRON, CLOSE)
    return g


def build(out):
    files = (ROOT.parent.parent / "src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0]
    names = re.findall(r'"([\w-]+\.ikh)"', files)
    patch = Overlay(ROOT, names[: names.index("marais.ikh") + 1])
    if patch.base != 53806:
        raise ValueError("Expected Paris after the four v90 districts")
    royal, arts = sections()
    plan = Surface([royal, arts], patch)
    recut(ROOT, patch, plan, np.asarray, np.asarray, "Port du Louvre", materials=(5, 20, 21, 36))
    if set(patch.records) != {1831, 1895, 1963}:
        raise ValueError("Check extent of river tiles")
    for i, layer, detail, size, bounds, old in nearby(ROOT, plan.extent.bounds, include_relief=False):
        if i == 45321:
            # One bollard was standing on the hump. Keep its XZ and sink
            # its base to the same depth as its neighbours on the quay.
            uv = arts.local(old["p"][:, :, ::2]).mean(1)
            use = np.linalg.norm(uv - [1.72, 1.11], axis=1) < 0.35
            if use.sum() != 12:
                raise ValueError("Unexpected mooring bollard")
            new = old.copy()
            new["p"][use, :, 1] -= 1.46
            patch.replace(i, len(old), size, layer, detail, new)
        if layer or i not in patch.records:
            continue
        _, bounds, old = patch.terrain(i, size, bounds, old)
        n, size, info, data = patch.records[i]
        m = np.frombuffer(zlib.decompress(data), dtype=VERTEX).reshape(-1, 3)
        if i in (1831, 1963):
            m = flatten_lip(m, royal if i == 1831 else arts)
            info, data = encode(256 if i in patch.ground else 0, 0, m)
            patch.records[i] = n, size, info, data
        box = struct.unpack("<4I6f", info)[4:]
        if any(bounds[k] != box[k] for k in range(6) if k != 4 or i in patch.ground):
            raise ValueError(f"Check extent {i}: {box} / {bounds}")

        # No submerged vertex may move or disappear when the dry rim is
        # resampled. New vertices only subdivide edges above the water.
        def bed(mesh):
            p = mesh["p"].reshape(-1, 3)
            return np.unique(p[p[:, 1] <= 0], axis=0)

        error = sh.hausdorff_distance(waterline(old), waterline(m))
        if not np.array_equal(bed(old), bed(m)) or not error <= 0.0002:
            raise ValueError(f"Seine bed or shoreline changed in tile {i}")
        print(i, len(old), len(m), f"shoreline {error * 1000:.3f} mm")
    adjust_ribs(patch, arts)
    patch.add(supports(arts))
    if 45321 not in patch.records:
        raise ValueError("Missing relocated mooring bollard")
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
