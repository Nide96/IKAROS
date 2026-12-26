"""Louvre et Tuileries, raccords de voirie et port sous le pont du Carrousel."""

import argparse
import itertools
import re
import struct
import zlib
from pathlib import Path

import numpy as np
import shapely as sh
from paris_guichets_sol import recut
from paris_halles import ROOT, VERTEX, Overlay, encode, nearby
from paris_halles_mesh import CLOSE, FAR, IRON, STONE, WARM, Mesh
from paris_port91 import Towpath, flatten_lip, waterline
from paris_quais90 import Section, Surface


def girths():
    data = np.frombuffer(
        (ROOT / "essences.ike").read_bytes()[12:],
        dtype=[("x", "f"), ("z", "f"), ("sp", "H"), ("cm", "H")],
    )
    return {(r["x"], r["z"]): int(r["cm"]) for r in data}


def lift_crown(g, row, grade, height, inventory, clearance=2.52):
    """Keep the original root, type and tint. Support the raised model with a solid trunk."""
    x, old, z = row[:3]
    bottom, top = ((3.476, 10.099), (2.816, 9.894), (2.395, 9.829))[int(row[8]) - 5]
    # Match the surveyed treetop, allowing for the low leaves of the coarsest model.
    scale = min((height - 1.12) / top, (height - clearance) / (top - bottom))
    if not 0.32 < scale < 1.5:
        raise ValueError(f"Check height for tree at {x}, {z}")
    row[1] = grade + height - top * scale
    row[3] = scale
    ref = 0.22 * scale
    cm = inventory.get((x, z))
    radius = np.clip(cm / (200 * np.pi), 0.48 * ref, 1.58 * ref) if cm else ref
    g.post(
        (float(x), float(z)),
        radius,
        min(old, grade) - 0.16,
        row[1] + 0.15,
        (0, (92, 75, 58)),
        FAR,
    )


class Paving(Surface):
    def profile(self, xy, y):
        # The previous cuts can have two intersections a few microns apart.
        # Share one height when their plan coordinates pack to the same float.
        _, first, inv = np.unique(
            xy.astype(np.float32), axis=0, return_index=True, return_inverse=True
        )
        return super().profile(xy[first], y[first])[inv.ravel()]

    def label(self, xy, mesh):
        super().label(xy, mesh)
        for s in self.strips:
            if s.kind != "avenue":
                continue
            uv = s.local(xy)
            u, v = uv.mean(1).T
            use = (u > s.start + 2) & (u < s.end - 2) & (v > -4.18) & (v < 8.73)
            mesh["id"][use] = 41
            mesh["rgb"][use] = (80, 77, 74)
            mesh["tag"][use] = 2
            mesh["uv"][use] = uv[use]
            # Lane markings share the asphalt triangles, including on the ramps.
            stripe = use & (v > 5.13) & (v < 5.27)
            broken = ((v > -1.14) & (v < -1.01)) | ((v > 2.01) & (v < 2.14))
            stripe |= use & broken & (u % 5.4 < 2.65)
            mesh["id"][stripe] = 0
            mesh["rgb"][stripe] = (196, 190, 166)
            mesh["tag"][stripe] = 0


class Road(Section):
    def __init__(self, path, observations):
        super().__init__(path, observations, "avenue")
        for u in np.arange(-8, 42) * 5.4:
            for t in (u, u + 2.65):
                if self.start < t < self.end:
                    for low, high in ((-1.14, -1.01), (2.01, 2.14)):
                        self.edges.append(
                            sh.LineString(
                                [
                                    self.to_world(t, low - 0.02),
                                    self.to_world(t, high + 0.02),
                                ]
                            )
                        )

    def profile(self, u):
        h, a, b = (self.at(u, k) for k in range(1, 4))
        return (
            [
                -8.3,
                -6.21,
                -4.58,
                -4.51,
                -4.25,
                -4.18,
                -1.14,
                -1.01,
                0,
                2.01,
                2.14,
                5.13,
                5.27,
                8.73,
                8.8,
                9.16,
                9.23,
                10.96,
                13.41,
            ],
            [
                a,
                a,
                a + 0.04,
                h + 0.14,
                h + 0.11,
                h - 0.06,
                h - 0.016,
                h - 0.014,
                h,
                h - 0.012,
                h - 0.013,
                h - 0.03,
                h - 0.03,
                h - 0.04,
                h + 0.10,
                h + 0.15,
                b + 0.04,
                b,
                b,
            ],
            [
                None,
                "pierre",
                "mur",
                "pierre",
                "socle",
                None,
                None,
                None,
                None,
                None,
                None,
                None,
                None,
                "socle",
                "pierre",
                "mur",
                "pierre",
                None,
            ],
        )

    def roof(self):
        # The terrace follows its own surveyed grade above the road.
        # Both portals are anchored to OSM. Through the covered length
        # only the roof returns are reliable, the soffit is interpolated.
        g = Mesh(lambda p: self.to_world(p[..., 0], p[..., 1]))
        left, right = -4.585, 9.235
        end = self.station[2]
        points = self.steps[(self.steps >= 0) & (self.steps <= end)]

        def top(u, v):
            return (
                self.at(u, 2)
                + 0.04
                + (v - left) / (right - left) * (self.at(u, 3) - self.at(u, 2))
            )

        def soffit(u):
            return min(top(u, left), top(u, right)) - 0.63

        for u, t in itertools.pairwise(points):
            corners = [(u, left), (u, right), (t, right), (t, left)]
            g.quad(*[(*p, top(*p)) for p in corners], (5, (194, 179, 147)), uv=corners)
            g.quad(
                *[(a, b, soffit(a)) for a, b in reversed(corners)], (21, (102, 98, 91))
            )
            for v in (left, right):
                g.quad(
                    (u, v, top(u, v)),
                    (u, v, soffit(u)),
                    (t, v, soffit(t)),
                    (t, v, top(t, v)),
                    WARM,
                )
            for v in (-3.82, 4.68, 8.47):
                g.beam(
                    (u, v, soffit(u) - 0.14), (t, v, soffit(t) - 0.14), 0.16, IRON, FAR
                )
        for u, direction in [(0, -1), (end, 1)]:
            # Front cornice and parapet on each of the two terrace edges.
            q = u + 0.10 * direction
            g.quad(
                (u, left, top(u, left)),
                (u, right, top(u, right)),
                (u, right, soffit(u)),
                (u, left, soffit(u)),
                WARM,
            )
            g.beam(
                (q, left, soffit(u) + 0.12),
                (q, right, soffit(u) + 0.12),
                0.28,
                STONE,
                FAR,
                ends=True,
            )
            v0, v1 = left - 0.2, right + 0.2
            for v in np.linspace(v0, v1, 10):
                h = top(u, v)
                g.beam((u, v, h - 0.14), (u, v, h + 1.05), 0.086, IRON, FAR, ends=True)
            for h in (0.18, 0.64, 1.04):
                g.beam(
                    (u, v0, top(u, v0) + h),
                    (u, v1, top(u, v1) + h),
                    0.072,
                    IRON,
                    FAR,
                    ends=True,
                )
        for u in np.arange(2, end, 6):
            for v in (-3.82, 4.68, 8.47):
                h = soffit(u)
                g.box(
                    u - 0.63,
                    v - 0.11,
                    u + 0.63,
                    v + 0.11,
                    h - 0.29,
                    h - 0.17,
                    (0, (237, 211, 159)),
                    FAR,
                    bottom=True,
                )
        # Rows at the parking junction only. The 2025 photographs show
        # an uninterrupted width at the portals, then cylindrical supports.
        for u in (43.0, 53.5, 64.0, 74.5, 85.0):
            g.post(
                (u, 5.66),
                0.43,
                self.at(u, 1) - 0.21,
                soffit(u) + 0.27,
                (21, (115, 111, 97)),
                FAR,
                n=14,
            )
        # High iron fences follow the four sloping retaining walls.
        for start, stop in ((-38, 0), (end, end + 45)):
            for v, column in ((-4.8, 2), (9.46, 3)):

                def at(u, h, v=v, column=column):
                    return (u, v, self.at(u, column) + h)

                nodes = np.linspace(start, stop, round((stop - start) / 2.34) + 1)
                for u in nodes:
                    g.beam(at(u, -0.18), at(u, 1.25), 0.083, IRON, FAR, ends=True)
                for u, t in itertools.pairwise(nodes):
                    g.beam(at(u, 1.24), at(t, 1.24), 0.075, IRON, FAR)
                    g.beam(at(u, 0.16), at(t, 0.16), 0.057, IRON, FAR)
                    for x in np.linspace(u, t, 11)[1:-1]:
                        g.beam(at(x, 0.16), at(x, 1.24), 0.032, IRON, CLOSE)
        # Three extractors at the southern end. Project only 33 cm
        # below the channels, with a dark opening and a centred rotor.
        for v in (-2.4, 0.58, 3.58):
            h = soffit(4.0) - 0.37
            for radius, color, x in (
                (0.35, IRON, 4.1),
                (0.29, (0, (27, 29, 30)), 4.12),
                (0.073, IRON, 4.14),
            ):
                ring = [
                    (x, v + radius * np.cos(a), h + radius * np.sin(a))
                    for a in np.linspace(0, 2 * np.pi, 17)
                ]
                for a, b in itertools.pairwise(ring):
                    g.tri((x, v, h), b, a, color)
                    if radius == 0.35:
                        g.quad(a, b, (3.3, *b[1:]), (3.3, *a[1:]), IRON)
                        g.tri((3.3, v, h), (3.3, *a[1:]), (3.3, *b[1:]), color)
        # The northern entrance has the blue parking board on the
        # service side, and three no-entry discs over the outbound lanes.
        white, blue, red = (0, (233, 226, 205)), (0, (28, 72, 131)), (0, (168, 36, 34))
        for v in (-2.55, 0.50, 3.6, 7.13):
            h = top(end, v) + 0.15
            g.box(end + 0.13, v - 0.49, end + 0.25, v + 0.49, h - 0.46, h + 0.46, white)
            if v < 5:
                ring = [
                    (end + 0.27, v + 0.40 * np.cos(a), h + 0.40 * np.sin(a))
                    for a in np.linspace(0, 2 * np.pi, 25)
                ]
                for a, b in itertools.pairwise(ring):
                    g.tri((end + 0.27, v, h), b, a, red)
                g.box(
                    end + 0.28,
                    v - 0.29,
                    end + 0.30,
                    v + 0.29,
                    h - 0.064,
                    h + 0.064,
                    white,
                )
            else:
                g.box(
                    end + 0.26, v - 0.42, end + 0.29, v + 0.42, h - 0.41, h + 0.41, blue
                )
                for x0, x1, y0, y1 in (
                    (0.09, 0.2, -0.29, 0.29),
                    (-0.18, 0.09, 0.19, 0.29),
                    (-0.18, 0.09, -0.04, 0.06),
                    (-0.18, -0.07, 0.06, 0.19),
                ):
                    g.box(end + 0.30, v + x0, end + 0.32, v + x1, h + y0, h + y1, white)
        return g


class Parvis(Section):
    def profile(self, u):
        h = self.at(u, 1)
        return (
            [-4.3, -2.6, -2.24, -0.35, -0.15, 1.32, 1.6, 1.68, 3.2, 4.65],
            [
                h + 0.04,
                h + 0.04,
                h + 0.02,
                h,
                h,
                h - 0.036,
                h - 0.04,
                h - 0.18,
                h - 0.21,
                h - 0.22,
            ],
            [None, "dalle", "sable", "pierre", "dalle", "pierre", "socle", None, None],
        )


class Promenade(Section):
    def profile(self, u):
        h = self.at(u, 1)
        return (
            [-3.1, -2.13, -1.65, 1.84, 2.25, 3.1],
            [h + 0.11, h + 0.11, h + 0.1, h - 0.115, h - 0.13, h - 0.14],
            [None, "pierre", "pave", "pierre", None],
        )


def sections():
    # OSM 54201555. The towpath continues under the existing bridge.
    # The upper deck must remain independent of the lower ground.
    bridge = Towpath(
        [(3152.394, -326.633), (3209.111, -305.871)],
        [
            (-8, 1.87, 7.89, -4.20, 2.40),
            (-4, 1.97, 7.89, -3.95, 2.6),
            (0, 2.1, 7.92, -3.65, 2.85),
            (4, 2.1, 7.89, -3.4, 3.2),
            (9, 2.12, 7.85, -3.0, 4.35),
            (13, 2.12, 7.8, -2.5, 4.95),
            (15, 2.12, 7.1, -2.42, 4.99),
            (46, 2.12, 7.1, -2.3, 5.28),
            (48, 2.12, 7.83, -2.2, 5.26),
            (53, 2.12, 7.9, -2.88, 4.75),
            (60.4, 2.12, 7.89, -3.28, 3.65),
            (65, 2.02, 7.85, -3.25, 3.1),
            (74, 1.92, 7.75, -3.1, 2.6),
        ],
        "port",
    )
    west = Promenade(
        [(3043.83, -358.31), (3081.422, -345.67)],
        [(6, 2.06), (11, 2.08), (20, 2.09), (32, 2.06), (41, 2.05), (44, 2.04)],
        "port",
    )
    tuileries = Section(
        [(2333.28, -750.04), (2375.75, -728.38)],
        [
            (-5, 6.15, 6.30, -4.8, 1.35, 6.13),
            (-2.2, 6.12, 8.48, -4.2, 1.35, 6.09),
            (0, 6.10, 8.53, -2.36, 1.35, 6.08),
            (3, 6.09, 8.55, -2.26, 1.35, 6.02),
            (7, 6.02, 8.56, -2.26, 1.35, 5.96),
        ],
        "quai",
    )
    cesaire = Section(
        [(2604.49, -612.19), (2782.12, -522.89)],
        [
            (0, 6.25, 6.35, -2.33, 1.43, 6.16),
            (4, 6.27, 6.35, -2.33, 1.43, 6.17),
            (4.4, 6.27, 8.65, -2.33, 1.43, 6.17),
            (8, 6.28, 8.65, -2.33, 1.43, 6.19),
            (11, 6.30, 8.65, -2.33, 1.43, 6.20),
        ],
        "quai",
    )
    garden = Section(
        [
            (2825.843, -538.456),
            (2837.416, -533.554),
            (2845.577, -529.537),
            (2851.258, -524.552),
            (2859.043, -517.713),
        ],
        [
            (-6, 6.49, 6.62, 3.13),
            (-2.5, 6.49, 6.68, 3.13),
            (0, 6.51, 9.67, 3.1),
            (4, 6.52, 9.71, 2.98),
            (10, 6.51, 7.4, 2.74),
            (14, 6.50, 7.3, 2.58),
            (21, 6.49, 9.68, 2.74),
            (25, 6.50, 9.71, 2.87),
            (30, 6.56, 9.71, 3.22),
        ],
        "jardin",
    )
    # Avenue du Général Lemonnier. OSM 318380798, 14882405,
    # 655981043, 14882406. Positive offset is the parallel service lane.
    axis = np.array(
        [
            (2985.272, -507.112),
            (3012.210, -564.719),
            (3059.342, -660.084),
            (3082.427, -707.227),
            (3091.863, -726.485),
        ]
    )
    unit = axis[-1] - axis[0]
    stations = (axis - axis[0]) @ (unit / np.linalg.norm(unit))
    north = stations[2]
    road = Road(
        axis,
        [
            (-43, 6.85, 7.73, 7.78),
            (-38, 6.40, 7.70, 7.78),
            (-30, 5.70, 7.77, 7.78),
            (-22, 4.96, 7.82, 7.84),
            (-14, 4.22, 7.86, 7.88),
            (-6, 3.48, 7.91, 7.97),
            (-2, 3.08, 7.96, 8.02),
            (0, 2.98, 7.99, 8.05),
            (7, 2.53, 8.00, 8.20),
            (21, 2.41, 8.10, 8.29),
            (40, 2.4, 8.21, 8.39),
            (81, 2.4, 8.17, 8.47),
            (118, 2.4, 8.19, 8.46),
            (147, 2.41, 8.16, 8.38),
            (162, 2.53, 8.08, 8.21),
            (north, 2.92, 7.88, 8.12),
        ]
        + [
            (north + u, h, a, b)
            for u, h, a, b in [
                (2, 3.1, 7.8, 8.1),
                (8, 3.6, 7.8, 8),
                (14, 4.2, 7.8, 7.9),
                (20, 4.75, 7.8, 7.8),
                (26, 5.3, 7.8, 7.6),
                (32, 5.85, 7.8, 7.5),
                (38, 6.35, 7.8, 7.3),
                (44, 6.67, 7.78, 7.20),
                (48, 6.84, 7.05, 7.08),
                (50, 6.87, 7.02, 7.05),
                (56, 6.87, 7, 7.08),
            ]
        ],
    )
    place = Parvis(
        [
            (3720.045, -263.074),
            (3727.141, -282.497),
            (3729.66, -292.461),
            (3732.528, -301.211),
            (3737.482, -315.403),
            (3741.312, -323.244),
            (3749.498, -346.772),
        ],
        [
            (-3, 7.94),
            (0, 7.94),
            (12, 7.97),
            (28, 7.97),
            (38, 7.99),
            (52, 7.99),
            (62, 8.02),
            (75, 8.03),
            (88, 8.03),
            (91, 8.03),
        ],
        "place",
    )
    return bridge, west, tuileries, cesaire, garden, road, place


def plant(patch, place):
    inventory = girths()
    # X of the surveyed plants, then canopy height above local ground.
    # Sparse or mixed returns on the quay: use the low crown of its own row.
    heights = {
        38817: [
            (3718.78, 5.42),
            (3720.83, 5.63),
            (3723.07, 6.89),
            (3725.06, 6.87),
            (3727.29, 6.94),
        ],
        42924: [(3737.42, 7.24), (3739.78, 7.48), (3741.96, 7.16)],
        41460: [(3744.13, 7.23), (3746.25, 5.79), (3748.36, 5.38)],
        41801: [
            (3310.73, 6.1),
            (3316.58, 5.6),
            (3321.98, 5.7),
            (3327.88, 5.34),
            (3333.60, 5.2),
            (3339.06, 5.6),
            (3344.83, 5.72),
            (3350.60, 5.2),
        ],
        40951: [(3422.31, 5.5), (3428.23, 5.5), (3433.95, 5.5), (3439.78, 5.34)],
    }
    for i, layer, detail, size, _, old in nearby(
        ROOT, (3290, -350, 3760, -220), include_relief=False
    ):
        if i not in heights:
            continue
        new = old.copy()
        g = Mesh(np.asarray)
        for x, height in heights[i]:
            (idx,) = np.flatnonzero(abs(new[:, 0] - x) < 0.02)
            row = new[idx]
            if layer != 3 or not 0.48 < row[3] < 0.51:
                raise ValueError(f"Check tree {x}")
            if x > 3700:
                u, _ = place.local(row[[0, 2]])
                grade = place.at(u, 1)
            else:
                grade = row[1] + 0.34
            lift_crown(g, row, grade, height, inventory)
        patch.replace(i, len(old), size, layer, detail, new)
        patch.add(g)


def build(out):
    files = (
        (ROOT.parent.parent / "src/metro.hpp")
        .read_text()
        .split("districtFiles{")[1]
        .split("};")[0]
    )
    names = re.findall(r'"([\w-]+\.ikh)"', files)
    patch = Overlay(ROOT, names[: names.index("follereau.ikh") + 1])
    if patch.base != 53887:
        raise ValueError("Expected Paris after the four v91 districts")
    sites = sections()
    bridge = sites[0]
    plan = Paving(sites, patch)
    recut(
        ROOT,
        patch,
        plan,
        np.asarray,
        np.asarray,
        "Berges du Louvre",
        materials=(5, 20, 21, 36, 41),
    )
    ground = {1698, 1703, 1704, 1764, 1766, 1767, 1831, 1895, 1896, 1897, 1901}
    if set(patch.records) != ground:
        raise ValueError("Check extent of the eleven ground tiles")
    for i, layer, detail, size, bounds, old in nearby(
        ROOT, plan.extent.bounds, include_relief=False
    ):
        if i == 45313:
            uv = bridge.local(old["p"][:, :, ::2]).mean(1)
            use = np.linalg.norm(uv - [42.68, 4.22], axis=1) < 0.35
            if use.sum() != 12:
                raise ValueError("Unexpected mooring bollard")
            new = old.copy()
            new["p"][use, :, 1] -= 1.48
            patch.replace(i, len(old), size, layer, detail, new)
        if layer or i not in patch.records:
            continue
        size, bounds, old = patch.terrain(i, size, bounds, old)
        _, _, info, data = patch.records[i]
        m = np.frombuffer(zlib.decompress(data), dtype=VERTEX).reshape(-1, 3)
        if i == 1896:
            # Only the dry rim under the central arch. Keep the 44 m strip
            # within tile 1896, clear of the seam at the eastern pier.
            lip = Towpath(
                [bridge.to_world(10, 0), bridge.to_world(51, 0)],
                [(u - 10, *sample) for u, *sample in bridge.samples.T],
                "port",
            )
            m = flatten_lip(m, lip)
            info, data = encode(256, 0, m)
            patch.records[i] = len(old), size, info, data

            def bed(mesh):
                p = mesh["p"].reshape(-1, 3)
                return np.unique(p[p[:, 1] <= 0], axis=0)

            error = sh.hausdorff_distance(waterline(old), waterline(m))
            print(f"{i} shoreline {error * 1000:.3f} mm")
            if not np.array_equal(bed(old), bed(m)) or not error <= 0.0002:
                raise ValueError(f"Seine bed or shoreline changed in tile {i}")
        if bounds[1] <= 0:
            box = struct.unpack("<4I6f", info)[4:]
            if tuple(bounds) != box:
                raise ValueError(f"Bounds changed in {i}: {box} / {bounds}")

            def wet(mesh):
                return mesh[mesh["p"][:, :, 1].min(1) <= 0.01]

            if i != 1896 and not np.array_equal(wet(old), wet(m)):
                raise ValueError(f"Seine bed or shoreline changed in tile {i}")
    plant(patch, sites[-1])
    patch.add(sites[-2].roof())
    targets = {38817, 40951, 41460, 41801, 42924, 45313}
    if set(patch.records) != ground | targets | set(range(patch.base, patch.base + 9)):
        raise ValueError("Unexpected tree, bollard or construction block")
    print("Berges", sorted(patch.records))
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
