"""Porches et rues hautes du 10e. Mesures et limites dans docs/v92/gares.md."""

import argparse
import csv
import itertools
import re
from hashlib import sha256
from pathlib import Path

import numpy as np
import shapely as sh
from paris_boulevards import cut
from paris_carrousel import CURB, GUTTER, ROAD
from paris_cite_letters import GLYPHS
from paris_foy89 import Paving, Strip
from paris_gares90 import vault
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import (
    CLOSE,
    FAR,
    IRON,
    IVORY,
    LIME,
    MID,
    SHADE,
    STONE,
    WARM,
    Mesh,
)

# OSM tunnel id: end nodes, IKAROS facade intercepts and obliquity,
# half-width, paving heights, ceiling, arch rise (zero for lintels), blocks.
ARCHES = {
    111755373: (
        (4708.33, -2141.69),
        (4707.17, -2131.73),
        -0.01,
        -0.02,
        10.04,
        0.02,
        1.63,
        20.23,
        20.44,
        23.99,
        0.53,
        [14229],
    ),
    112622679: (
        (5348.99, -1325.99),
        (5356.72, -1331.92),
        0.53,
        -0.13,
        10.30,
        0,
        1.54,
        8.29,
        8.09,
        12.12,
        0.76,
        [14355],
    ),
    111652417: (
        (4537.5, -1685.65),
        (4522.59, -1644.58),
        -0.93,
        -0.04,
        42.71,
        0.11,
        1.83,
        9.23,
        9.53,
        12.93,
        0,
        [15534, 15535],
    ),
    111652422: (
        (4711.36, -1677.58),
        (4707.74, -1679.09),
        0.36,
        0.01,
        4.26,
        0.02,
        1.56,
        7.59,
        7.64,
        11.02,
        0.37,
        [14232],
    ),
    475453509: (
        (5353.06, -2120.12),
        (5358.24, -2117.94),
        -0.93,
        0.01,
        4.70,
        0.06,
        1.81,
        16.13,
        15.78,
        19.87,
        0,
        [14349],
    ),
    112631446: (
        (5231.51, -1551.42),
        (5237.02, -1560.75),
        0.74,
        -0.32,
        11.64,
        -0.15,
        1.78,
        6.75,
        6.87,
        10.79,
        0.65,
        [14326],
    ),
    688719921: (
        (5773.20, -2210.79),
        (5777.83, -2218.06),
        0.03,
        -0.04,
        8.64,
        -0.02,
        1.94,
        22.41,
        22.47,
        26.51,
        0,
        [14449],
    ),
    112705279: (
        (5805.54, -2392.59),
        (5812.67, -2401.03),
        -0.01,
        0,
        11.06,
        -0.02,
        2.31,
        24.96,
        25.09,
        29.03,
        0,
        [14448],
    ),
    241759537: (
        (5769.24, -2309.17),
        (5768.25, -2321.71),
        0.17,
        0.02,
        12.58,
        -0.01,
        2.06,
        23.35,
        23.54,
        27.32,
        0,
        [14448],
    ),
    112713347: (
        (5411.16, -2138.52),
        (5404.17, -2126.24),
        0.48,
        0,
        14.61,
        -0.01,
        1.92,
        16.28,
        16.1,
        19.92,
        0,
        [14376],
    ),
    575284527: (
        (5437.74, -2085.91),
        (5425.54, -2092.94),
        0.87,
        0,
        14.97,
        0,
        1.92,
        14.53,
        14.73,
        18.55,
        0,
        [14376],
    ),
    111755374: (
        (4823.27, -2145.35),
        (4821.97, -2135.28),
        -0.01,
        -0.09,
        10.16,
        -0.04,
        1.47,
        18.41,
        18.31,
        21.98,
        0.49,
        [14251],
    ),
    111764033: (
        (4944.0, -1543.69),
        (4932.71, -1549.24),
        0.05,
        0.03,
        12.56,
        0.05,
        1.68,
        7.79,
        7.75,
        11.65,
        0.84,
        [14277],
    ),
    69236725: (
        (4288.08, -1808.99),
        (4275.85, -1810.19),
        -0.09,
        0.01,
        12.49,
        0.10,
        2.77,
        7.11,
        6.78,
        11.33,
        0.68,
        [14155],
    ),
    182573663: (
        (5069.57, -1321.66),
        (5065.03, -1307.47),
        -0.01,
        0.02,
        14.75,
        -0.15,
        2.92,
        11.84,
        11.96,
        16.12,
        0.86,
        [14304],
    ),
}

SHA = {
    14229: "3f6f1f52f428cd158c7965c49aa1d7e2e1b68fd6ed47947bfcc1f16fd5afad67",
    14355: "8b087532762b2bbc7c7eb0d05b4be04085539bb38b81ee6a13ac692e7c06b127",
    15534: "2a50d3e3bc0d4886193617ec256691e40b54caa2aa6af14feab410db221c72cb",
    15535: "7ce99a8ea538eed763c373c4a72f2c1e7bf6091925a1ee0d5236e52302ca0d10",
    14232: "06c97fa2b4f0c922de3d0cb2c386e5e97900bf6bbdabeb5833f436692fe99dbc",
    14349: "3345898f0dc86161b298d4140cd5778effa65f259a033803bb52b6a915a4d1c0",
    14326: "7197abac4e4f659ba268826ef4e9b5a005334141d2b5fc8696255d9c8c007f97",
    14449: "ddd130dcfb814927fb817b169aed91de12d08187bc7bffdd1b5c5e980b4dcbe6",
    14448: "534cb66e03af5821affb4f23c7098f20b6e7d15e47bed59995acddc1b846bdb6",
    14376: "7c034318820e0df4e52e511735bd9cb00b2d68dec985d5415bdb3af5111e978d",
    14251: "43839b421642d92208904c6304cc5d6ed26995caf7b060ddb3c3bb8396973178",
    14277: "2da95ca6f6ddc7f33f9ef86466e549da0c446baac2d9fcc24c944ead6d41d41e",
    14155: "649293907601e2a96a66d8e7696a74af744786c0ba3c271797fe757cf009a4b3",
    14304: "07c0089577f49677e5878c628dd967fd5fe60b8cc940ba6a39a7a98f6990519d",
}
# Paired canvas and valance crossing the Wauxhall entrance on the west.
AWNING = {
    9921: "9599474595f97307c0b85c0085dd57e2530add48dd587f3fb21676cf1e559f10",
    12083: "e899875d74ee561feacfbee092c29d3e72c74843bada688407ec2f8a7f475f36",
}
# Width of the blacktop between the two gutter channels.
CARRIAGE = {182573663: 1.75, 69236725: 1.65, 111652417: 1.42, 112631446: 1.48}
FRAMES = [(21, (144, 130, 114)), (21, (116, 127, 129)), (21, (171, 119, 96))]
RAINBOW = [
    (145, 68, 132),
    (66, 97, 163),
    (54, 145, 164),
    (47, 157, 94),
    (221, 184, 61),
    (218, 125, 49),
    (177, 67, 57),
]

NAMES = {
    111755373: "CITE DE CHABROL",
    111652417: "COUR DES PETITES ECURIES",
    111652422: "COUR DES PETITES ECURIES",
    475453509: "PASSAGE ROLAND TOPOR",
    112631446: "PASSAGE DES MARAIS",
    688719921: "RUE BOY ZELENSKI",
    112705279: "RUE FRANCIS JAMMES",
    241759537: "RUE FRANCIS JAMMES",
    575284527: "RUE DU CDT MORTENOL",
    111764033: "PASSAGE DU MARCHE",
    69236725: "RUE GABRIEL LAUMAIN",
    182573663: "RUE TAYLOR",
}
STROKES = dict(GLYPHS, J=("14 34 31 20 10 01",), K=("04 00", "34 02 30"))
ASPHALT = {111755373, 112622679, 475453509, 688719921, 112705279, 241759537, 111755374}


def enamel(m, key):
    """Small two-sided wayfinding plaques over the portal rings."""
    name = NAMES.get(key)
    if not name:
        return
    _, _, a, _, b, _, _, _, _, h, r, _ = ARCHES[key]
    size = 0.018
    half = 2.5 * size * len(name) + 0.056
    for u, sign in ((a, -1), (b, 1)):
        z = h + (0.145 if r else 0.175)
        outer = u + sign * 0.146
        left, right = sorted((u, outer))
        m.box(
            left,
            -half,
            right,
            half,
            z - 0.086,
            z + 0.086,
            (21, (22, 75, 60)),
            CLOSE,
            bottom=True,
        )

        def face(x, y, offset, outer=outer, sign=sign, z=z):
            return outer + sign * offset, -sign * x, z + y

        def tile(dx, dy, offset, mat):
            m.quad(
                face(-dx, -dy, offset),
                face(dx, -dy, offset),
                face(dx, dy, offset),
                face(-dx, dy, offset),
                mat,
                CLOSE,
            )

        tile(half - 0.012, 0.074, 0.006, IVORY)
        tile(half - 0.019, 0.067, 0.012, (21, (22, 46, 74)))
        # Painted strokes, two triangles per segment. No extrusion in distant detail.
        for i, letter in enumerate(name):
            for line in STROKES.get(letter, ()):
                xy = (
                    np.array(
                        [
                            (int(t[0]) + 5 * (i - len(name) * 0.5) + 1, int(t[1]) - 2)
                            for t in line.split()
                        ]
                    )
                    * size
                )
                for p, q in itertools.pairwise(xy):
                    dx, dy = q - p
                    d = np.array([-dy, dx]) * (size * 0.266 / np.hypot(dx, dy))
                    m.quad(
                        *(face(x, y, 0.021) for x, y in (p - d, q - d, q + d, p + d)),
                        IVORY,
                        CLOSE,
                    )


def opening(key):
    p, q, a, da, b, db, w, y, z, h, r, _ = ARCHES[key]
    margin = 2.0
    g = CARRIAGE.get(key, w - 0.36)
    s = Strip(
        p,
        q,
        (a - margin, -w - 0.04, b + margin, w + 0.04),
        [(a, y), (b, z)],
        gutters=(-g - 0.14, -g, g, g + 0.14),
    )

    def warp(uv):
        u, v = np.moveaxis(uv, -1, 0)
        return s.world(np.stack([u + v * (da + (db - da) * (u - a) / (b - a)), v], -1))

    if r:
        m = vault(s, a, b, w, h - r, r, False)
        # The older vault profile terminates at y=7. Both the Marais and
        # Laumain portals cross that datum. Bury only the foot of the wall.
        for reach, faces in m.batches.items():
            m.batches[reach] = [
                (
                    tuple(
                        (u, v, min(y, z) - 0.48 if t == 7 else t) for u, v, t in points
                    ),
                    *attrs,
                )
                for points, *attrs in faces
            ]
        m.to_world = warp
        return s, m
    m = Mesh(warp)
    # Continuous architraves, ceiling bays and a recessed stone base.
    mat = FRAMES[key % 3]
    bottom = min(y, z) - 0.48
    for side in (-1, 1):
        v = w * side
        m.wall((a, v), (b, v), bottom, h, STONE)
        m.beam((a, v, y + 0.17), (b, v, z + 0.17), 0.16, SHADE, FAR, 0.43, True)
        m.box(a, v - 0.11, b, v + 0.11, h - 0.22, h, mat)
        stations = np.linspace(a + 0.12, b - 0.12, max(3, round((b - a) / 3.35) + 1))
        for u in stations:
            m.box(u - 0.12, v - 0.14, u + 0.12, v + 0.14, bottom, h - 0.20, mat)
            m.box(u - 0.14, v - 0.18, u + 0.14, v + 0.18, h - 0.42, h - 0.26, LIME, MID)
        for u in (a, b):
            l, t = sorted((v, v + 0.33 * side))
            m.box(u - 0.08, l, u + 0.08, t, bottom, h + 0.31, mat)
    m.quad((a, w, h), (b, w, h), (b, -w, h), (a, -w, h), LIME)
    for u in (a, b):
        m.box(
            u - 0.115,
            -w - 0.36,
            u + 0.115,
            w + 0.36,
            h - 0.04,
            h + 0.37,
            mat,
            FAR,
            bottom=True,
        )
    for first, last in itertools.pairwise(stations):
        u = (first + last) / 2
        m.box(
            u - 0.13,
            -w + 0.09,
            u + 0.13,
            w - 0.09,
            h - 0.12,
            h + 0.01,
            WARM,
            FAR,
            bottom=True,
        )
        m.box(
            u - 0.11, -0.59, u + 0.11, 0.59, h - 0.175, h - 0.1, IRON, MID, bottom=True
        )
        m.box(
            u - 0.08,
            -0.52,
            u + 0.08,
            0.52,
            h - 0.186,
            h - 0.16,
            IVORY,
            CLOSE,
            bottom=True,
        )
    return s, m


def walkways():
    # 32 steps in total. The same count is attached to each split OSM way.
    boutron = Strip(
        (5357.38, -2176.75),
        (5331.82, -2196.53),
        (-1.6, -4.05, 29.35, 2.26),
        [
            (-1.6, 16.79),
            (0, 16.79),
            (4, 16.79),
            (8, 16.83),
            (13, 16.83),
            (21.7, 16.89),
            (26, 16.89),
            (29.35, 16.84),
        ],
    )
    boutron.flights = [
        (0.14, 0.30, 11, 0.16, -0.3, 2.23),
        (8.91, 0.307, 11, 0.16, -1.62, 2.0),
        (22.36, 0.317, 10, 0.157, -0.31, 1.92),
    ]
    martin = Strip(
        (4959.38, -1290.16),
        (5021.1, -1275.24),
        (-4.37, -2.16, 56, 2.16),
        [
            (-4.37, 11.56),
            (0.1, 11.56),
            (4, 11.68),
            (12, 11.9),
            (29, 12.18),
            (36, 12.40),
            (44, 12.53),
            (52, 12.74),
            (56, 12.81),
        ],
        gutters=(-1.89, -1.74, 1.74, 1.89),
    )
    martin.flights = [(-4.03, 0.272, 15, 0.14, 0, 1.93)]
    for s in (boutron, martin):
        s.steps = []
        for start, pitch, count, rise, center, width in s.flights:
            for j in range(count):
                x = start + j * pitch
                s.steps.append((x, rise, center, width, RAINBOW[j * 7 // count]))
                for u in (x, x + 0.012, x + 0.065):
                    s.edges.append(
                        sh.LineString(
                            s.world([(u, s.bounds[1] - 0.02), (u, s.bounds[3] + 0.02)])
                        )
                    )
            for v in (center - width, center + width):
                for side in (v - 0.065, v + 0.065):
                    s.edges.append(
                        sh.LineString(
                            s.world(
                                [(start - 0.03, side), (start + pitch * count, side)]
                            )
                        )
                    )
    # Rue d’Hauteville. Keep the road shader and the original lane boundaries.
    haute = Strip(
        (4396.6, -1508.3),
        (4403.34, -1546.3),
        (10, -3.45, 27, 3.55),
        [(10, 10.77), (15, 10.39), (19, 10.14), (24, 10.07), (27, 10.05)],
    )
    verdun = Strip(
        (5344.98, -2138.77),
        (5380.23, -2155.66),
        (-2.2, -2.72, 35, 2.75),
        [(-2.2, 16.55), (9, 16.46), (21, 16.46), (32, 16.52)],
        gutters=(-2.14, -2.01, 1.96, 2.09),
    )
    # Tree pits cut into the same pedestrian surface. Match existing tree
    # positions precisely, preserve the lamps and both side routes.
    verdun.pits = [(3.53, 0.46), (11.95, 0.32)]
    for x, z in verdun.pits:
        for r in (0.71, 0.85):
            verdun.edges.append(
                sh.transform(sh.box(x - r, z - r, x + r, z + r), verdun.world).boundary
            )
    return boutron, martin, haute, verdun


def height(s, u, v=None):
    y = s.floor(u)
    for start, pitch, count, rise, center, width in getattr(s, "flights", ()):
        lift = sum(np.clip((u - start - j * pitch) / 0.012, 0, 1) for j in range(count))
        if v is not None:
            # At the stair cheeks the treads stop under the stringers.
            # Continue the elevation change as a smooth shoulder outside.
            grade = count * np.clip((u - start) / ((count - 1) * pitch + 0.012), 0, 1)
            lift += np.clip((abs(v - center) - width + 0.064) / 0.128, 0, 1) * (
                grade - lift
            )
        y += rise * lift
    return y


class Pavements(Paving):
    def __init__(self, stairs, arches):
        self.boutron, self.martin, self.haute, self.verdun = stairs
        self.asphalt = [arches[k] for k in sorted(ASPHALT)]
        self.roads = {arches[k]: g for k, g in CARRIAGE.items()}
        super().__init__([*arches.values(), *stairs])

    def profile(self, coords, initial):
        pts = sh.points(coords.astype(np.float32).astype(float))
        for s in self.strips:
            d = sh.distance(s.area, pts)
            use = d < 0.72
            u, v = s.local(coords[use].astype(np.float32).astype(float)).T
            y = height(s, u, v)
            if s is self.martin:
                y -= np.clip(u / 4, 0, 1) * 0.025 * v
            if s in self.roads:
                g = self.roads[s]
                y += np.clip((abs(v) - g) / 0.14, 0, 1) * 0.085
            initial[use] += (y - initial[use]) * (1 - d[use] / 0.72)
        return initial

    def label(self, coords, mesh):
        center = coords.mean(1)
        keep = sh.contains_xy(self.haute.area, *center.T)
        old = mesh[keep].copy()
        super().label(coords, mesh)
        mesh[keep] = old
        for s in self.asphalt:
            inside = sh.contains_xy(s.area, *center.T)
            v = abs(s.local(center[inside])[:, 1])
            mesh["rgb"][np.flatnonzero(inside)[v < s.gutters[2]]] = (106, 107, 106)
        u, v = self.verdun.local(center).T
        for x, z in self.verdun.pits:
            radius = np.maximum(abs(u - x), abs(v - z))
            mesh["rgb"][radius < 0.85] = (92, 91, 87)
            mesh["rgb"][radius < 0.71] = (79, 68, 54)
        for s, g in self.roads.items():
            inside = sh.contains_xy(s.area, *center.T)
            v = abs(s.local(center[inside])[:, 1])
            road = mesh[inside]
            for mask, mat in [
                (v < g + 0.17, CURB),
                (v < g, GUTTER),
                (v < g - 0.15, ROAD),
            ]:
                road["id"][mask] = mat[0]
                road["rgb"][mask] = mat[1]
                road["tag"][mask] = mat[2] if len(mat) > 2 else 0
            mesh[inside] = road
        for s in (self.boutron, self.martin):
            inside = sh.contains_xy(s.area, *center.T)
            u, v = s.local(center[inside]).T
            steps = mesh[inside]
            for x, _, c, w, color in s.steps:
                side = (x < u) & (u < x + 0.012) & (abs(v - c) < w)
                edge = (x + 0.012 < u) & (u < x + 0.065) & (abs(v - c) < w)
                steps["rgb"][side] = color if s is self.boutron else (125, 118, 107)
                steps["rgb"][edge] = (211, 204, 186)
            mesh[inside] = steps


def rails(s, central):
    m = Mesh(s.world)
    for start, pitch, count, rise, center, width in s.flights:
        end = start + pitch * (count - 1) + 0.012
        y = height(s, start - 0.04)
        z = height(s, end + 0.04)
        for v in (
            [center - width, center, center + width] if central else [-width, width]
        ):
            m.beam(
                (start - 0.18, v, y + 0.93),
                (end + 0.18, v, z + 0.93),
                0.055,
                IRON,
                FAR,
                0.065,
                True,
            )
            for x in np.linspace(start + 0.05, end - 0.03, 4):
                t = (x - start + 0.18) / (end - start + 0.36)
                m.box(
                    x - 0.023,
                    v - 0.023,
                    x + 0.023,
                    v + 0.023,
                    height(s, x) - 0.10,
                    y + 0.92 + (z - y) * t,
                    IRON,
                )
            if abs(v - center) > 0.1:
                m.beam(
                    (start - 0.05, v, y + 0.03),
                    (end + 0.05, v, z + 0.03),
                    0.17,
                    WARM,
                    FAR,
                    0.44,
                    True,
                )
    return m


def survey(directory, dest):
    """Sample neighbourhoods on both sides of each measured section."""
    from paris_gares90_survey import points

    paths = {str(key): opening(key)[0] for key in ARCHES}
    paths.update(zip(("boutron", "martin", "haute", "verdun"), walkways(), strict=True))
    with dest.open("w", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["site", "axe_m", "travers_m", "echos", "p13_m", "p87_m"])
        for name, s in paths.items():
            first = int(np.floor(s.bounds[0])) - 4
            end = int(np.ceil(s.bounds[2])) + 5
            x, z = s.frame.center
            u, v, y = np.vstack(
                list(points(directory, x, z, max(abs(first), end) + 8))
            ).T
            a, b = s.local(np.column_stack((x + u, z + v))).T
            for i in range(first, end):
                along = abs(a - i) < 0.55
                for j in range(-5, 6):
                    selected = y[along & (abs(b - j) < 0.5)]
                    values = (
                        np.percentile(selected, [13, 87]).round(3)
                        if len(selected)
                        else ("", "")
                    )
                    writer.writerow([name, i, j, len(selected), *values])


def build(out):
    files = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, files[: files.index("follereau.ikh") + 1])
    if patch.base != 53887:
        raise ValueError("Check prior overlays")
    paths = {}
    works = []
    for key in ARCHES:
        s, m = opening(key)
        enamel(m, key)
        paths[key] = s
        works.append(m)
    for i, layer, detail, size, box, mesh in nearby(
        ROOT, (4260, -2420, 5845, -1250), include_relief=False
    ):
        if i in AWNING:
            if layer != 2 or sha256(mesh).hexdigest() != AWNING[i]:
                raise ValueError(f"Check awning {i}")
            # Shorten the original 9 m canopy to the western shop. Keep
            # the entire next awning, which begins at v=2.76 m.
            result = cut(mesh, paths[112622679], -1.6, 2.0, 2.65, None, offset=0.65)
            patch.replace(i, len(mesh), size, layer, detail, result)
            continue
        if i not in SHA:
            continue
        if i in patch.structures:
            mesh = patch.building(i)
        if layer != 1 or sha256(mesh).hexdigest() != SHA[i]:
            raise ValueError(f"Check facade {i}")
        result = mesh
        for key, (_, _, a, da, b, db, w, _, _, h, r, ids) in ARCHES.items():
            if i in ids:
                result = cut(
                    result,
                    paths[key],
                    a - 0.18 - w * abs(da),
                    b + 0.18 + w * abs(db),
                    w,
                    h + (0.26 if r else 0),
                )
        if i in patch.structures:
            patch.rebuild_structure(i, result)
        else:
            patch.replace(i, len(mesh), size, layer, detail, result)
    if patch.records.keys() != SHA.keys() | AWNING.keys():
        raise ValueError("Missing building")
    walks = walkways()
    recut(
        ROOT,
        patch,
        Pavements(walks, paths),
        np.asarray,
        np.asarray,
        "Gares",
        materials=(5, 20, 36),
    )
    for m in [*works, rails(walks[0], True), rails(walks[1], False)]:
        patch.add(m)
    print(sorted(k for k in patch.records if k < patch.base))
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    cli.add_argument(
        "--survey", type=Path, help="Dossier COPC IGN pour produire un CSV voisin"
    )
    args = cli.parse_args()
    build(args.out)
    if args.survey:
        survey(args.survey, args.out.with_suffix(".csv"))
