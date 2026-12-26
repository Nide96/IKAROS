"""Promenades du 10e, abords de Saint-Vincent-de-Paul et passages. Voir docs/v90/gares.md."""

import argparse
from hashlib import sha256
from math import pi, sin, cos
from pathlib import Path
import re
import numpy as np
import shapely as sh

from paris_foy89 import Paving, Strip
from paris_boulevards import cut
from paris_guichets_sol import recut
from paris_halles import Overlay, ROOT, nearby
from paris_halles_mesh import (
    Mesh,
    FAR,
    MID,
    CLOSE,
    LIME,
    STONE,
    WARM,
    SHADE,
    IRON,
    BRONZE,
    IVORY,
)

SHA = {
    14301: "eef079365cd0c159b52e40b58a518d78820081e719282ab40f57cf7cf5a472c8",
    14233: "90a601be2e1c24c293a1d0f4b793c46bf9a56c4b1164fe2313701c33743216df",
    14278: "260ac917ed5abd94c5e7a249409955dfe38bfb81eb9c4aaaec5039bc52f35193",
    14300: "367114c0d0faca8766066c4fd3136985644899c259a65280e8a733a2a436f922",
}


class Terraces(Paving):
    def profile(self, coords, initial):
        coords = coords.astype(np.float32).astype(float)
        for s in self.strips:
            d = sh.distance(s.area, sh.points(coords))
            use = d < 0.72
            u, v = s.local(coords[use]).T
            y = s.floor(u)
            # Haendel crosses a second level. The narrow riser is part of the
            # collision terrain, not a second pavement over the old slope.
            if s is self.strips[0]:
                y += (
                    (16.31 - y)
                    * np.clip((v - 2.20) / 0.07, 0, 1)
                    * np.clip(np.minimum(u - 2, 60 - u) / 3, 0, 1)
                )
            initial[use] += (y - initial[use]) * (1 - d[use] / 0.72)
        return initial

    def label(self, coords, mesh):
        super().label(coords, mesh)
        s = self.strips[0]
        u, v = s.local(coords.mean(1)).T
        face = (v > 2.20) & (v < 2.27) & (u > 2) & (u < 60)
        mesh["id"][face] = 21
        mesh["rgb"][face] = (165, 153, 132)
        mesh["uv"][face, :, 1] = mesh["p"][face, :, 1]


def street(a, b, start, end, left, right, levels):
    return Strip(
        a,
        b,
        (start, left, end, right),
        levels,
        gutters=(left + 0.14, left + 0.27, right - 0.27, right - 0.14),
    )


def terraces():
    h = Strip(
        (5659.15, -2262.82),
        (5716.96, -2275.01),
        (2, -2.36, 60, 4.7),
        [
            (2, 20.28),
            (5, 20.36),
            (16, 20.51),
            (30, 20.77),
            (42, 20.9),
            (52, 21.04),
            (57, 21.05),
            (60, 21.08),
        ],
        gutters=(-2.07, -1.92, 1.82, 1.97),
    )
    for v in (2.20, 2.27):
        h.edges.append(sh.LineString(h.world([(1.9, v), (60.1, v)])))
    return [
        h,
        street(
            (4690.15, -2018.5),
            (4707.72, -2012.53),
            -0.35,
            24,
            -3.62,
            2.15,
            [(0, 17.33), (6, 17.18), (15, 17.0), (24, 16.79)],
        ),
        street(
            (4517.34, -2345.45),
            (4519.62, -2355.52),
            -4,
            24,
            -2.58,
            2.55,
            [(-4, 18.86), (0, 19.1), (6, 19.5), (12, 20.0), (18, 20.52), (24, 21.10)],
        ),
        street(
            (4589.35, -2332.14),
            (4590.41, -2344.94),
            -3,
            17,
            -2.6,
            2.51,
            [(-3, 19.62), (0, 19.74), (4, 19.91), (10, 20.24), (17, 20.73)],
        ),
    ]


def parapet(s):
    g = Mesh(s.world)
    for start, end, v in [(4.8, 57.1, 2.12)]:
        for i, u in enumerate(np.linspace(start, end, 21)):
            y = s.floor(u)
            g.box(u - 0.065, v - 0.065, u + 0.065, v + 0.065, y - 0.14, y + 1.12, IRON)
            if i == 0:
                last = u
                continue
            for z, w, d, mat in [
                (0.15, 0.31, 0.32, WARM),
                (0.34, 0.36, 0.075, LIME),
                (0.52, 0.05, 0.05, IRON),
                (1.1, 0.07, 0.07, IRON),
            ]:
                g.beam(
                    (last, v, s.floor(last) + z), (u, v, y + z), w, mat, FAR, d, True
                )
            for x in np.linspace(last, u, 13)[1:-1]:
                a = s.floor(x)
                g.box(
                    x - 0.015,
                    v - 0.015,
                    x + 0.015,
                    v + 0.015,
                    a + 0.37,
                    a + 1.09,
                    IRON,
                    CLOSE,
                )
            last = u
    return g


def wall(s, start, end, side, top):
    g = Mesh(s.world)
    v = side * 2.08
    base = min(s.floor(start), s.floor(end)) - 1.1
    g.box(start, v - 0.19, end, v + 0.19, base, top, STONE)
    g.box(start - 0.04, v - 0.235, end + 0.04, v + 0.235, top, top + 0.13, LIME)
    for u in np.linspace(start + 0.16, end - 0.16, 7):
        g.box(u - 0.15, v - 0.255, u + 0.15, v + 0.255, base + 0.1, top + 0.16, WARM)
        g.box(u - 0.19, v - 0.29, u + 0.19, v + 0.29, top + 0.16, top + 0.26, LIME)
    # A stone plinth following the rising path, divided at each slope change.
    steps = [start, *[u for u, y in s.profile if start < u < end], end]
    for a, b in zip(steps, steps[1:]):
        g.beam(
            (a, v, s.floor(a) + 0.11), (b, v, s.floor(b) + 0.11), 0.46, SHADE, FAR, 0.33
        )
    return g


# OSM endpoints, wall intercepts in the current blocks, half opening, spring
# level, rise and block id. Portals face both ways even on the short spans.
PORCHES = [
    ((4891.94, -1502.7), (4881.36, -1506.92), -0.035, 11.38, 2.36, 11.36, 2.12, 14278),
    ((4699.95, -1577.83), (4688.96, -1581.99), 0.88, 12.78, 1.87, 10.96, 0.6, 14233),
    (
        (4699.95, -1577.83),
        (4688.96, -1581.99),
        -27.08,
        -20.47,
        1.49,
        11.22,
        0.33,
        14233,
    ),
    ((5065.59, -1878.58), (5058.72, -1882.57), -0.17, 8.17, 1.69, 13.50, 0.64, 14300),
]


def vault(s, a, b, w, h, r, columns):
    g = Mesh(s.world)
    crown = h + r + 0.26
    for side in (-1, 1):
        v = w * side
        g.wall((a, v), (b, v), 7, h, STONE)
        g.beam((a, v, h - 0.085), (b, v, h - 0.085), 0.20, WARM, FAR, 0.16, True)
        g.beam(
            (a, v, s.floor(a) + 0.18),
            (b, v, s.floor(b) + 0.18),
            0.18,
            SHADE,
            FAR,
            0.50,
            True,
        )
        for u in np.linspace(a + 0.12, b - 0.12, 4):
            if columns:
                p = (u, v - side * 0.29)
                g.post(p, 0.175, 7, h - 0.26, WARM, FAR, 12)
                for radius, z, k, mat in [
                    (0.247, h - 0.26, 0.14, LIME),
                    (0.218, h - 0.34, 0.075, STONE),
                    (0.254, s.floor(u) - 0.14, 0.46, SHADE),
                ]:
                    g.post(p, radius, z, z + k, mat, MID, 12)
            else:
                g.box(u - 0.11, v - 0.12, u + 0.11, v + 0.12, 7, h - 0.12, WARM)
        for u, sign in [(a, -1), (b, 1)]:
            v0, v1 = sorted((v, v + side * 0.27))
            g.box(u - 0.11, v0, u + 0.11, v1, 7, h, LIME)
            g.box(u - 0.135, v0 - 0.045, u + 0.135, v1 + 0.045, h - 0.18, h, STONE)

    def point(u, t, e=0):
        return u, (w + e) * cos(t), h + (r + e) * sin(t)

    for i in range(18):
        t, j = i * pi / 18, (i + 1) * pi / 18
        g.quad(point(a, t), point(b, t), point(b, j), point(a, j), LIME)
        for u, sign in [(a, -1), (b, 1)]:
            # Close the spandrel where the original facade was clipped.
            x, y = point(u, t), point(u, j)
            g.quad(x, y, (u, y[1], crown), (u, x[1], crown), STONE)
            f = u + 0.09 * sign
            g.quad(x, y, point(f, j), point(f, t), SHADE)
            g.quad(
                point(f, t),
                point(f, j),
                point(f, j, 0.23),
                point(f, t, 0.23),
                LIME if i % 2 else WARM,
            )
            g.quad(
                point(f, t, 0.23),
                point(f, j, 0.23),
                point(u, j, 0.23),
                point(u, t, 0.23),
                STONE,
            )
    for u in np.linspace(a, b, 5)[1:-1]:
        g.box(
            u - 0.26,
            -0.16,
            u + 0.26,
            0.16,
            h + r - 0.16,
            h + r + 0.01,
            BRONZE,
            MID,
            bottom=True,
        )
        g.box(
            u - 0.19,
            -0.11,
            u + 0.19,
            0.11,
            h + r - 0.19,
            h + r - 0.15,
            IVORY,
            MID,
            bottom=True,
        )
    return g


def magenta(s, offset):
    # The Boulevard de Magenta and the courtyard intersect at an angle.
    # Preserve the oblique inner facade of each bay, including the arch ring.
    g = vault(s, 0, 13, 1.26, 12.92, 1.55, False)

    def warp(uv):
        u, v = np.moveaxis(uv, -1, 0)
        v = v + offset
        start = 0.028 + 0.186 * v
        end = 13.12 - 1.054 * v
        return s.world(np.stack([start + u * (end - start) / 13, v], -1))

    g.to_world = warp
    return g


def build(out):
    order = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, order[: order.index("templecour.ikh") + 1])
    walks = terraces()
    decorations = [
        parapet(walks[0]),
        wall(walks[1], 1.2, 22.45, 1, 22.75),
        wall(walks[2], 0.6, 12.45, 1, 22.47),
        wall(walks[3], 0.3, 12.3, -1, 22.54),
    ]
    # One continuous pavement through the two spans of the Industrie.
    paths = [
        street(
            *PORCHES[0][:2],
            -4,
            21,
            -2.48,
            2.48,
            [(-4, 7.94), (0, 8), (12, 8.13), (21, 8.14)],
        ),
        street(
            *PORCHES[1][:2],
            -32,
            15,
            -1.87,
            1.87,
            [(-32, 8.23), (-21, 8.25), (0, 8.11), (12, 7.85), (15, 7.72)],
        ),
        street(
            *PORCHES[3][:2],
            -4,
            11,
            -1.75,
            1.75,
            [(-4, 10.52), (0, 10.46), (8, 10.52), (11, 10.55)],
        ),
        street(
            (5083.22, -1788.64),
            (5086.58, -1801.29),
            -3,
            19,
            -2.62,
            3.74,
            [(-3, 9.12), (0, 9.16), (13, 9.41), (19, 9.43)],
        ),
        street(
            (5390.13, -2184.13),
            (5398.12, -2187.66),
            -4.9,
            12.6,
            -2.87,
            2.52,
            [(-4.9, 15.98), (0, 15.66), (6, 15.48), (10, 15.56), (12.6, 15.69)],
        ),
    ]
    bays = (-0.99, 2.12)
    for offset in bays:
        decorations.append(magenta(paths[3], offset))
    for i, layer, _, size, _, mesh in nearby(
        ROOT, (4660, -1890, 5110, -1490), include_relief=False
    ):
        if i not in SHA:
            continue
        if i in patch.claimed:
            mesh = patch.building(i)
        if layer != 1 or sha256(mesh).hexdigest() != SHA[i]:
            raise ValueError(f"Check building {i}")
        result = mesh
        if i in (14300, 14301):
            for offset in bays:
                result = cut(result, paths[3], -1, 16.3, 1.26, 14.73, offset=offset)
        for s, (_, _, a, b, w, h, r, block) in zip(
            [paths[0], paths[1], paths[1], paths[2]], PORCHES, strict=True
        ):
            if i != block:
                continue
            result = cut(result, s, a - 0.3, b + 0.30, w, h + r + 0.26)
            decorations.append(vault(s, a, b, w, h, r, i == 14278))
        if i in patch.claimed:
            patch.rebuild_structure(i, result)
        else:
            patch.replace(i, len(mesh), size, layer, 0, result)
    if patch.records.keys() != SHA.keys():
        raise ValueError("Missing porch")
    recut(
        ROOT,
        patch,
        Terraces(walks + paths),
        np.asarray,
        np.asarray,
        "Gares",
        materials=(5, 20),
    )
    for g in decorations:
        patch.add(g)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    build(cli.parse_args().out)
