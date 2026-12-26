"""Place Raoul-Follereau et promenade haute du quai de Valmy. Voir docs/v91/raoul.md."""

import argparse
import re
from hashlib import sha256
from itertools import pairwise
from math import cos, dist, pi, sin
from pathlib import Path

import numpy as np
import shapely as sh
from paris_boulevards import cut
from paris_foy89 import Paving, Strip
from paris_gares90 import vault
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import (
    CLOSE,
    FAR,
    GLASS,
    IRON,
    LAWN,
    LIME,
    MID,
    SHADE,
    STONE,
    ZINC,
    Mesh,
    circle,
    sides,
)

SHA = {
    13548: "2f48d9f8a15cebcdc237d2f1ac52a54557286e1d37db29692d41d02def8b353d",
    14376: "39fe45b82c76805963a23ba8b3f8a9a9656ec5f8880e2bd8ca6dc448bbb408fd",
    14375: "5df416320ccfedc81281f1b747a574262be996a4e0e6e8d4f430e0d690aea76a",
}
GREEN = (32, (42, 78, 66))
DARK = (0, (46, 49, 46))
GREY = (21, (179, 175, 169))
BAY = (5456.14, -2126.92), (5471.25, -2153.21)
FRONT = ((5420.8, -2185.1), (5436.0, -2176.5))
BACK = ((5438.2, -2195.2), (5444.8, -2191.4))


def strip(a, b, start, end, half, profile, flight=None):
    return Strip(
        a,
        b,
        (start, -half, end, half),
        profile,
        flight,
        (-half + 0.12, -half + 0.25, half - 0.25, half - 0.12),
    )


class Stairs(Strip):
    """Two flights per path. The profile only contains the remaining ramp slopes."""

    def __init__(self, a, b, levels, rise, width):
        super().__init__(
            a, b, (1.33, -width, 8.35, width), levels, (2.51, 0.342, 3, -rise)
        )
        self.risers = np.r_[self.risers, 6.34 + 0.342 * np.arange(3)]
        for u in self.risers[3:]:
            for offset in (0, 0.008, 0.055):
                self.edges.append(
                    sh.LineString(
                        self.world(
                            [(u + offset, -width - 0.05), (u + offset, width + 0.05)]
                        )
                    )
                )


def rail(g, nodes, width=0.05):
    for x, z, h in nodes:
        g.box(x - 0.028, z - 0.028, x + 0.028, z + 0.028, h - 0.26, h + 0.96, GREEN)
    for h in (0.46, 0.98):
        g.strips([(x, z, y + h) for x, z, y in nodes], width, GREEN, FAR)


def stair_rails(s):
    g = Mesh(s.world)
    a, v, b, _ = s.bounds
    flights = np.split(s.risers, 2) if len(s.risers) == 6 else [s.risers]
    for side in (-1, 1):
        pp = [a + 0.08]
        for group in flights:
            pp.extend((group[0] - 0.05, group[-1] + 0.05))
        pp.append(b - 0.08)
        rail(g, [(u, side * (-v - 0.068), s.floor(u)) for u in pp])
        # Solid cheeks hide the exposed risers at the sides of each flight.
        for x, z in pairwise(pp):
            y0, y1 = s.floor(x) + 0.125, s.floor(z) + 0.125

            def rim(t, y):
                return [
                    (t, k, h)
                    for k, h in (
                        (-v - 0.15, 14.68),
                        (-v + 0.12, 14.68),
                        (-v + 0.12, y),
                        (-v - 0.15, y),
                    )
                ]

            aa, bb = [
                [(u, side * k, y) for u, k, y in rim(t, h)]
                for t, h in [(x, y0), (z, y1)]
            ]
            for i in range(1, 4):
                g.quad(
                    aa[i],
                    aa[(i + 1) % 4],
                    bb[(i + 1) % 4],
                    bb[i],
                    LIME if i == 2 else GREY,
                )
            if x == pp[0]:
                g.quad(*aa, GREY)
            if z == pp[-1]:
                g.quad(*bb, GREY)
    return g


class Place(Paving):
    def __init__(self, arcade, quay, path, north, metal, corner, flights, basin, gate):
        self.steps = steps = flights[-1]
        for u in [
            *steps.risers,
            *(steps.risers + 0.008),
            *(steps.risers + 0.055),
            -0.95,
            2.95,
        ]:
            steps.edges.append(sh.LineString(steps.world([(u, 1.98), (u, 2.80)])))
        steps.edges.append(sh.LineString(steps.world([(-1.37, 2.08), (3.36, 2.08)])))
        self.quay = quay
        quay.edges.extend(
            sh.LineString(quay.world([(-2.42, v), (14.78, v)]))
            for v in (2.104, 2.152, 2.38, 4.32, 4.49)
        )
        quay.edges.extend(
            sh.LineString(quay.world([(u, 1.9), (u, 5.75)]))
            for u in (-2.21, -1.94, 0, 4, 10, 13.55, 13.74, 14.3)
        )
        super().__init__(
            [arcade, quay, path, north, metal, corner, *flights, basin, gate]
        )
        self.bands = sh.union_all(
            [
                sh.transform(sh.box(u - 0.14, -2.16, u + 0.14, 2.16), arcade.world)
                for u in np.linspace(2.25, 45.57, 13)
            ]
        )
        self.edges = sh.union_all([self.edges, self.bands.boundary])

    def profile(self, coords, initial):
        # Drop behind the concrete wall rather than spreading the 1.2 m drop
        # under the lower pavement. Leave the existing pavement edge untouched.
        coords = coords.astype(np.float32).astype(float)
        u, v = self.quay.local(coords).T
        edge = np.interp(
            u, [-2.0, 0, 4, 10, 14.61], [14.93, 14.97, 15.03, 15.14, 15.21]
        )
        d = sh.distance(self.quay.area, sh.points(coords))
        y = super().profile(coords, initial)
        # Reapply only the vertical offset of the quay to the blended surface.
        y += (
            np.clip((v - 2.104) / 0.048, 0, 1)
            * np.clip(1 - d / 0.72, 0, 1)
            * (edge - self.quay.floor(u))
        )
        x, z = self.steps.local(coords).T
        blend = np.clip((z - 2.024) / 0.056, 0, 1) * np.clip((2.74 - z) / 0.41, 0, 1)
        blend *= np.clip((x + 1.4) / 0.45, 0, 1) * np.clip((3.5 - x) / 0.8, 0, 1)
        return y + blend * (15.20 - y)

    def label(self, coords, mesh):
        super().label(coords, mesh)
        u, v = self.quay.local(coords.mean(1)).T
        foot = (v > 2.152) & (v < 5.65) & (u < 13.74) & (u > -2.21)
        mesh["rgb"][foot] = (170, 164, 154)
        mesh["rgb"][foot & (v > 4.32) & (v < 4.49)] = (108, 108, 102)
        mesh["rgb"][sh.contains_xy(self.bands, *coords.mean(1).T)] = (104, 98, 90)


def bridge(s):
    g = Mesh(s.world)
    # A shallow set-down in the pavement receives the open metal deck.
    for sign in (-1, 1):
        v = 0.89 * sign
        rail(g, [(u, v, 16.33) for u in (0.28, 2.23, 4.14)])
        g.box(0.15, v - 0.064, 4.36, v + 0.064, 15.92, 16.385, IRON)
    for u in np.linspace(0.20, 4.19, 21):
        g.box(
            u - 0.087, -0.87, u + 0.087, 0.87, 16.16, 16.27 + min(0.065, u * 0.08), ZINC
        )
    return g


def intercept(s, line):
    (u, v), (x, z) = s.local(line)
    return lambda t: u + (t - v) * (x - u) / (z - v)


def tunnel(s, finish, w, h, r, front=FRONT, back=BACK):
    # The portal planes follow the existing mesh, including the slight skew.
    first = intercept(s, front)
    last = intercept(s, back) if finish else lambda v: 7.89
    g = vault(s, 0, 10, w, h, r, False)

    def warp(uv):
        u, v = np.moveaxis(uv, -1, 0)
        return s.world(np.stack([first(v) + u * (last(v) - first(v)) / 10, v], -1))

    g.to_world = warp
    if not finish:
        # Private vestibule. Do not pierce the apartment block behind it.
        g.box(9.71, -w - 0.04, 10.05, w + 0.04, 15.75, h + r + 0.27, DARK)
        for v in np.linspace(-w, w, 15):
            g.box(9.57, v - 0.026, 9.73, v + 0.026, 16.28, h + r + 0.02, IRON)
        g.box(9.46, -w, 9.61, w, 17.26, 17.34, GREEN)
    return g


def arcades(s):
    # Ground floor of the J building. Recess each grille between the piers.
    def position(uv):
        u, v = np.moveaxis(uv, -1, 0)
        return s.world(np.stack([u + 2.25, -v - 0.00267 * u], -1))

    g = Mesh(position)
    for i in range(12):
        c = (i + 0.5) * 3.61
        lo, hi = c - 1.805, c + 1.805
        w = 1.38
        spring = 18.23
        g.box(lo, 1.842, hi, 2.14, 15.8, 20.07, DARK)
        g.box(lo, 1.53, c - w, 2.04, 15.82, 20.1, STONE)
        g.box(c + w, 1.53, hi, 2.04, 15.82, 20.1, STONE)

        def arc(t, v, c=c, w=w, spring=spring):
            return c + w * cos(t), v, spring + w * sin(t)

        for t, j in pairwise(np.linspace(0, pi, 15)):
            a, b = arc(t, 1.53), arc(j, 1.53)
            g.quad(a, b, (b[0], 1.53, 20.1), (a[0], 1.53, 20.1), STONE)
            g.quad(a, b, arc(j, 1.99), arc(t, 1.99), SHADE)
        for x in np.linspace(-1.28, 1.28, 17):
            top = spring + (w * w - x * x) ** 0.5
            g.box(
                c + x - 0.022, 1.72, c + x + 0.022, 1.76, 16.22, top + 0.035, IRON, MID
            )
        g.box(c - w, 1.68, c + w, 1.73, 17.27, 17.32, GREEN)
    g.box(-0.03, 1.48, 43.36, 2.17, 20.1, 20.27, LIME)
    return g


def quay_rail(s):
    g = Mesh(s.world)
    posts = np.linspace(-2.16, 13.69, 8)
    rail(g, [(u, 2.04, s.floor(u)) for u in posts])
    g.box(-2.28, 1.98, 13.81, 2.19, 14.4, 16.43, GREY, cap=LIME)
    for u in np.linspace(-2.1, 13.63, 103):
        g.box(
            u - 0.011, 2.026, u + 0.011, 2.056, 16.42, s.floor(u) + 0.97, GREEN, CLOSE
        )
    return g


def kiosk(s):
    # Roof footprint in the frame of OSM way 624842123, LiDAR top 19.35 m.
    g = Mesh(s.world)
    g.box(23.5, 1.46, 30.23, 6.87, 14.4, 19.13, GREY)
    g.box(23.35, 1.27, 30.44, 7.045, 19.12, 19.355, LIME, cap=ZINC, bottom=True)
    for side in (1.42, 6.91):
        g.box(23.49, side - 0.057, 30.24, side + 0.057, 14.65, 16.43, SHADE)
        g.box(23.56, side - 0.06, 30.17, side + 0.06, 17.64, 18.86, DARK)
        for u in np.linspace(23.61, 30.12, 23):
            g.box(
                u - 0.047,
                side - 0.084,
                u + 0.047,
                side + 0.084,
                17.65,
                18.85,
                IRON,
                MID,
            )
    g.box(23.38, 3.54, 23.51, 5.49, 15.41, 17.96, IRON)
    for v in (3.62, 4.56):
        g.box(23.34, v, 23.39, v + 0.84, 16.31, 17.85, GLASS)
    return g


# OSM 575245059–63 and 575245066–67 in the local frame of the eastern path.
# Carve no new volume under the gardens. Seat the coping on their outer edge.
BEDS = [
    (
        16.30,
        [(8.21, -40.95), (8.07, -33.3), (7.39, -32.66), (2.76, -32.84), (2.8, -41.0)],
    ),
    (
        16.45,
        [
            (27.68, -40.86),
            (27.54, -32.43),
            (22.66, -32.63),
            (22.03, -35.35),
            (19.09, -40.38),
            (18.57, -40.97),
        ],
    ),
    (
        16.38,
        [
            (12.29, -40.06),
            (12.39, -33.49),
            (13.08, -32.64),
            (17.32, -32.70),
            (16.44, -35.11),
            (15.1, -37.6),
            (13.66, -39.22),
        ],
    ),
    (
        16.52,
        [
            (12.23, -13.12),
            (25.54, -13.17),
            (23.48, -16.12),
            (21.22, -19.76),
            (19.82, -23.59),
            (19.04, -27.09),
            (13.89, -27.43),
            (12.41, -26.91),
            (12.23, -26.39),
        ],
    ),
    (
        16.45,
        [
            (24.53, -27.26),
            (27.58, -27.27),
            (27.65, -19.30),
            (26.59, -20.4),
            (25.76, -22.01),
            (24.77, -25.26),
        ],
    ),
    (15.82, [(15.91, 2.48), (21.17, 2.46), (21.18, 7.25), (15.92, 7.23)]),
    (15.51, [(12.67, 2.35), (12.72, 7.21), (2.67, 7.19), (2.63, 2.40)]),
]


def gardens(s):
    g = Mesh(s.world)
    for h, perimeter in BEDS:
        g.solid(perimeter, h - 1.08, h, GREY, cap=LAWN)
        for a, b in sides(perimeter):
            g.beam((*a, h + 0.022), (*b, h + 0.022), 0.156, LIME, FAR, 0.073, True)
            n = int(dist(a, b) / 1.9) + 1
            g.beam((*a, h + 0.48), (*b, h + 0.48), 0.043, GREEN, FAR)
            for x, z in np.linspace(a, b, n, endpoint=False):
                g.box(
                    x - 0.026,
                    z - 0.026,
                    x + 0.026,
                    z + 0.026,
                    h + 0.04,
                    h + 0.52,
                    GREEN,
                )
    return g


def fountain(s):
    g = Mesh(s.world)
    g.post((0, 0), 2.27, 15.56, 16.06, GREY, FAR, 32)
    g.post((0, 0), 2.01, 16.06, 16.14, (19, (79, 115, 117)), FAR, 32)
    for i, (a, b) in enumerate(sides(circle((0, 0), 2.27, 32, pi / 32))):
        g.solid(
            [a, b, tuple(0.86 * np.array(b)), tuple(0.86 * np.array(a))],
            16.055,
            16.30,
            LIME if i % 2 else STONE,
        )
    return g


def generate(out):
    files = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, files[: files.index("marais.ikh") + 1])
    if patch.base != 53806:
        raise ValueError("Unexpected base for Follereau")
    north = strip(
        (5434.25, -2178.05),
        (5442.44, -2193.33),
        -6,
        19.5,
        1.94,
        [(-6, 16.29), (0, 16.33), (5, 16.36), (16, 16.32), (19.5, 16.25)],
    )
    metal = strip(
        (5424.38, -2178.09),
        (5426.57, -2182.47),
        -0.5,
        8,
        1.08,
        [
            (-0.5, 16.26),
            (0.04, 16.26),
            (0.13, 16.14),
            (4.26, 16.14),
            (4.33, 16.34),
            (8, 16.36),
        ],
    )
    arcade = strip(
        (5432.7, -2175.39),
        (5471.25, -2153.21),
        -0.52,
        45.58,
        2.24,
        [(-0.52, 16.32), (44.55, 16.29)],
    )
    path = strip(
        *BAY,
        9,
        30.5,
        1.69,
        [(9, 15.46), (14.52, 15.56), (22.37, 15.90), (29.94, 16.29)],
    )
    # Stairs descend in two separate flights of three on each side.
    steps = [
        Stairs(
            (5467.29, -2146.31),
            (5474.49, -2142.18),
            [(1.33, 15.90), (5.5, 15.90), (8.35, 15.83)],
            0.153,
            1.09,
        ),
        Stairs(
            (5463.38, -2139.52),
            (5470.51, -2135.35),
            [(1.33, 15.56), (8.35, 15.55)],
            0.12,
            1.12,
        ),
        strip(
            (5484.55, -2166.04),
            (5485.96, -2168.44),
            -1.43,
            3.55,
            2.02,
            [(-1.43, 16.27), (0, 16.27), (3.55, 16.27)],
            (0.16, 0.388, 7, -0.16),
        ),
    ]
    quay = Strip(
        (5476.63, -2152.91),
        (5484.55, -2166.04),
        (-2.37, -2.16, 14.64, 5.65),
        [(-2.37, 16.29), (14.64, 16.27)],
        gutters=(-2.04, -1.91, 1.91, 2.04),
    )
    corner = strip(
        (5471.25, -2153.21),
        (5476.63, -2152.91),
        -0.5,
        5.67,
        1.22,
        [(-0.5, 16.29), (5.67, 16.29)],
    )
    basin = strip(
        (5435.24, -2150.67),
        (5440.24, -2150.67),
        -2.85,
        2.85,
        2.85,
        [(-2.85, 16), (2.85, 16)],
    )
    # OSM tunnel 100053139, below the raised apartment wing 63199417.
    gate = strip(
        (5478.15, -2178.84),
        (5484.41, -2175.11),
        -6,
        11.44,
        2.68,
        [(-6, 16.05), (-1, 15.92), (6.51, 15.63), (11.44, 15.4)],
    )
    gatefront = ((5474.5, -2174.4), (5479.2, -2182.3))
    gateback = ((5480.9, -2170.7), (5485.5, -2178.6))
    walls = []
    for i, layer, _, size, _, mesh in nearby(
        ROOT, (5418, -2195, 5480, -2135), include_relief=False
    ):
        if i not in SHA:
            continue
        if layer != 1 or sha256(mesh).hexdigest() != SHA[i]:
            raise ValueError(f"Check building {i}")
        if i == 13548:
            batches = list(kiosk(path).emit())
            changed = batches[0][2]
            walls.extend(batches[1:])
        else:
            changed = cut(mesh, gate, -1.16, 6.78, 2.45, 20.05)
            if i == 14375:
                changed = cut(changed, north, -0.85, 17.3, 1.71, 20.09)
                changed = cut(changed, metal, 4, 8, 1.095, 19.78)
        patch.replace(i, len(mesh), size, layer, 0, changed)
    if patch.records.keys() != SHA.keys():
        raise ValueError("Missing Follereau block")
    for layer, detail, m in walls:
        patch.replace(patch.next, 0, 0, layer, detail, m)
        patch.next += 1
    recut(
        ROOT,
        patch,
        Place(arcade, quay, path, north, metal, corner, steps, basin, gate),
        np.asarray,
        np.asarray,
        "Follereau",
        materials=(5, 20),
    )
    for g in [
        arcades(arcade),
        tunnel(north, True, 1.71, 18.48, 1.35),
        tunnel(metal, False, 1.095, 18.45, 1.07),
        bridge(metal),
        quay_rail(quay),
        tunnel(gate, True, 2.45, 18.42, 1.37, gatefront, gateback),
        gardens(path),
        fountain(basin),
        *[stair_rails(s) for s in steps],
    ]:
        patch.add(g)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    generate(cli.parse_args().out)
