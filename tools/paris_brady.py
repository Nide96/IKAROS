"""Brady, deux parties distinctes et un porche. Voir docs/v89/brady.md."""

import argparse
import hashlib
import re
from itertools import pairwise
from math import atan2, cos, sin, tau
from pathlib import Path

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_boulevards import Flashing, cut
from paris_boulevards_boutiques import Front, _bay
from paris_boulevards_detail import entrance, place
from paris_boulevards_haut import _roof
from paris_guichets_sol import recut
from paris_halles import Overlay, ROOT, nearby
from paris_halles_mesh import (
    Mesh,
    FAR,
    CLOSE,
    TRIM,
    LIME,
    STONE,
    IRON,
    GLASS,
    WOOD,
    GOLD,
)
from paris_montorgueil_marche import _letters
from paris_vivienne_detail import lantern

# OSM 111652425, 1194238628 et 111652423. Ne pas prolonger la verrière
# au-dessus du boulevard ni décaler le passage piéton 111652428.
WEST = ((4697.74, -1602.17), (4796.76, -1562.88))
EAST = (
    (4822.8, -1554.58),
    (4877.69, -1532.72),
    (4893.45, -1524.13),
    (4899.20, -1520.99),
)
WALLS = {
    14233: "c4136c11cf4ac1342fe2a8afe3d7bc14be3723540d4fbef556912e5bc5f0c281",
    14255: "941d11ea2c1721cc100bc34705d062765595f085e180c01d700277408d0a2b8f",
    14278: "6321cb35959ca11dc931ab712ec34c9a48f2b747fec47ec0677a9cc03362ad8c",
}
TEAL = (48, (26, 100, 98))
RUBY = (48, (154, 39, 42))
JADE = (48, (44, 118, 82))
MANGO = (0, (241, 160, 40))
MILK = (0, (240, 227, 201))
INDIGO = (0, (44, 93, 136))


class Aisle:
    name = "brady"
    title = "PASSAGE BRADY"
    index = 3
    soffit = 4.47
    ridge = 15.43
    glass = (12.36, 105.45)

    def __init__(self, a, b, start, end, width, stations, fronts):
        self.frame = Frame(*a, atan2(b[1] - a[1], b[0] - a[0]))
        self.start, self.end, self.width = start, end, width
        self.fronts = fronts
        self.stations = stations

    def floor(self, u):
        return np.interp(u, *self.stations)

    def mesh(self, local):
        out = Mesh(self.frame.world)

        def lift(p):
            p[:, :, 2] += self.floor(p[:, :, 0])

        place(out, local, lift)
        return out


def aisles():
    return [
        Aisle(
            *WEST,
            -0.90,
            105.92,
            1.96,
            ([-2, 21, 54, 93, 107], [7.72, 7.85, 7.94, 7.79, 8.15]),
            {0: (-0.91, -0.017), 1: (105.73, 0.022)},
        ),
        Aisle(
            *EAST[:2],
            0,
            59.15,
            1.82,
            ([0, 3, 15, 24, 59.15], [8.07, 8.05, 7.35, 7.38, 7.8]),
            {},
        ),
        Aisle(
            EAST[1],
            EAST[3],
            0,
            24.78,
            1.85,
            ([0, 12, 24.78], [7.8, 8, 7.98]),
            {0: (17.99, 0.117), 1: (24.62, 0.12)},
        ),
    ]


def open_walls(patch, arcs):
    west, _, east = arcs
    zinc = Flashing(lambda p: p)
    for i, layer, _, size, _, m in nearby(
        ROOT, (4690, -1610, 4910, -1510), include_relief=False
    ):
        if i not in WALLS:
            continue
        if layer != 1 or hashlib.sha256(m).hexdigest() != WALLS[i]:
            raise ValueError(f"Géométrie à contrôler, bloc {i}")
        if i == 14278:
            # Only the last six metres pass under a building in the eastern arm.
            mesh = cut(m, east, 17.42, 25.19, east.width + 0.02, 12.56)
        else:
            mesh = cut(m, west, *west.glass, west.width, None, (zinc, 14.01))
            mesh = cut(mesh, west, -1.15, 106.10, west.width + 0.02, 12.74)
            mesh = cut(mesh, west, -0.36, 105.31, west.width + 0.49, 11.59)
        patch.replace(i, len(m), size, 1, 0, mesh)
    if patch.records.keys() != WALLS.keys():
        raise ValueError("Missing Brady wall")
    patch.add(zinc)


class Walk:
    def __init__(self, arcs):
        self.arcs = arcs
        edges = []
        for i, f in enumerate(arcs):
            a, b, w = f.start - 0.2, f.end + 0.2, f.width + 0.045
            f.walk = sh.Polygon(f.frame.world([(a, -w), (a, w), (b, w), (b, -w)]))
            edges.append(f.walk.boundary)
            for s in (-1, 1):
                for v in (1.22, 1.29, 1.47, 1.51):
                    edges.append(sh.LineString(f.frame.world([(a, s * v), (b, s * v)])))
            for t in np.unique(np.r_[f.stations[0], np.arange(a + 0.4, b, 3.8)]):
                if a < t < b:
                    edges.append(sh.LineString(f.frame.world([(t, -w), (t, w)])))
            if i == 0:
                for t in np.arange(6, 104, 4.52):
                    for radius in (0.18, 0.29):
                        edges.append(
                            sh.Polygon(
                                f.frame.world(
                                    [
                                        (
                                            t + radius * cos(j * tau / 4),
                                            radius * sin(j * tau / 4),
                                        )
                                        for j in range(4)
                                    ]
                                )
                            ).boundary
                        )
        # Letter strokes are cuts in the walking surface, never floating decals.
        letters = Mesh(lambda p: p)
        _letters(letters, "PASSAGE BRADY", 0, 0, 0, 2.81, 0.044, CLOSE, INDIGO)
        strokes = np.array([face[0] for face in letters.batches[CLOSE]])[:, :, 2:0:-1]
        self.inscriptions = sh.union_all(
            [
                sh.union_all(sh.polygons(arcs[0].frame.world(strokes * sign + [u, 0])))
                for u, sign in [(1.57, 1), (103.6, -1)]
            ]
        )
        edges.append(self.inscriptions.boundary)
        self.walk = sh.union_all([f.walk for f in arcs])
        self.extent = self.walk.buffer(0.95, join_style="mitre")
        self.edges = sh.union_all([*edges, self.extent.boundary])

    def profile(self, coords, base):
        coords = coords.astype("f").astype(float)
        ds, ys = [], []
        for f in self.arcs:
            u, v = f.frame.local(coords).T
            ds.append(np.hypot(u - np.clip(u, f.start, f.end), v))
            ys.append(f.floor(u))
        dist = sh.distance(self.walk, sh.points(coords))
        y = np.take_along_axis(np.array(ys), np.argmin(ds, axis=0)[None], axis=0)[0]
        return base + (y - base) * np.clip(1 - dist / 0.95, 0, 1)

    def label(self, coords, mesh):
        for i, f in enumerate(self.arcs):
            sel = sh.contains_xy(f.walk, *coords.mean(1).T)
            uv = f.frame.local(coords[sel])
            u, v = uv.mean(1).T
            v = abs(v)
            stripe = ((v > 1.22) & (v < 1.29)) | ((v > 1.47) & (v < 1.51))
            if i == 0:
                d = abs((u - 6 + 2.26) % 4.52 - 2.26) + v
                stripe |= (u > 5) & (u < 104) & (d > 0.18) & (d < 0.29)
                stripe |= sh.contains_xy(self.inscriptions, *coords[sel].mean(1).T)
            mesh["id"][sel] = 0 if i == 0 else 36
            mesh["tag"][sel] = 0
            mesh["uv"][sel] = uv
            mesh["rgb"][sel] = np.where(
                stripe[:, None],
                (51, 109, 143) if not i else (122, 114, 106),
                (223, 209, 182) if not i else (186, 176, 160),
            )[:, None, :]


# Nodes from the local OSM extract. Unnamed windows extend the neighbouring
# shop. No attribution of an invented address to a real merchant.
SHOPS = {
    -1: [
        (18.4, "LE JARDIN DE L’INDE", "cafe"),
        (29.6, "OLD SHALIMAR", "cafe"),
        (44.4, "PASSAGE DE PONDICHERY", "cafe"),
        (52.4, "LA REINE DU KASHMIR", "cafe"),
        (63.7, "BAKSHI", "mirrors"),
        (80.2, "PALAIS DES RAJPOUT", "cafe"),
        (104, "CONFIDENCES", "mirrors"),
    ],
    1: [
        (29.4, "POOJA", "cafe"),
        (43.8, "VELAN", "pots"),
        (66.6, "YASMIN", "cafe"),
        (104, "G PRESTIGE", "mirrors"),
    ],
}


def spices(h):
    # Open bins of turmeric, chilli, lentils and cardamom under the shop sign.
    h.box(0.059, -1.28, 0.49, 1.28, 0, 0.72, WOOD)
    for i in range(7):
        z = -1.05 + i * 0.35
        h.box(0.076, z - 0.167, 0.48, z + 0.167, 0.718, 0.827, (48, (122, 67, 35)))
        colour = (MANGO, (0, (175, 58, 27)), (0, (220, 129, 56)), (0, (128, 145, 67)))[
            i % 4
        ]
        ring = [
            (0.28 + 0.186 * cos(t), z + 0.146 * sin(t), 0.836)
            for t in np.linspace(0, tau, 11)
        ]
        for a, b in pairwise(ring):
            h.tri(a, b, (0.28, z, 0.98), colour, CLOSE)
    _letters(h, "ÉPICES", 0.502, 0, 0.46, 1.82, 0.05, CLOSE, MILK)


def plant(h, z):
    h.post((0.33, z), 0.17, 0.0, 0.36, (0, (156, 80, 54)), CLOSE, 9)
    h.post((0.33, z), 0.19, 0.33, 0.41, (0, (196, 115, 74)), CLOSE, 9)
    for j in range(9):
        x = 0.32 + 0.22 * cos(j * 2.4)
        v = z + 0.26 * sin(j * 2.4)
        y = 0.83 + 0.24 * (j % 3)
        h.tri(
            (0.33, z, 0.39),
            (x - 0.05, v - 0.048, y - 0.12),
            (x + 0.03, v + 0.062, y),
            (0, (52, 104 + j * 4, 56)),
            TRIM,
        )


def arcade(f):
    g = Mesh(lambda p: p)
    w = f.width
    for end in f.fronts:
        entrance(g, f, end)
    a, b = f.glass
    grid = np.linspace(a, b, 23)
    section = [(-w, 14.01), (0, 15.43), (w, 14.01)]
    _roof(g, f, section, grid)
    for x, s in [(a + 0.024, 1), (b - 0.024, -1)]:
        for (v, y), (z, t) in pairwise(section):
            g.quad(
                (x, v, f.soffit),
                (x, z, f.soffit),
                (x, z, t - f.floor(x)),
                (x, v, y - f.floor(x)),
                LIME,
            )
        g.beam((x, -w, f.soffit), (x, w, f.soffit), 0.12, TEAL, FAR)
    for x, y in [(f.start - 0.04, a + 0.024), (b - 0.024, f.end)]:
        g.quad(
            (x, -w, f.soffit),
            (y, -w, f.soffit),
            (y, w, f.soffit),
            (x, w, f.soffit),
            MILK,
        )
    for j, t in enumerate(grid[1:-1], 1):
        e = 14.01 - f.floor(t)
        g.beam((t, -w, e - 0.08), (t, w, e - 0.08), 0.049, IRON, FAR)
        for side in (-1, 1):
            g.beam(
                (t, 0, e + 1.32), (t, side * (w - 0.12), e - 0.07), 0.038, IRON, CLOSE
            )
        if j % 2:
            g.beam((t, 0, e + 1.33), (t, 0, 4.91), 0.023, IRON, CLOSE)
            lantern(g, t, 0, 4.66, 0.25)
    cuts = np.r_[-0.25, 4.3, 8.52, grid[:-1], 105.21]
    for side in (-1, 1):
        v = w * side
        for l, r in [(f.start - 0.06, cuts[0]), (cuts[-1], f.end)]:
            g.wall((l, v), (r, v), -0.18, 3.34, STONE)
        g.wall((f.start - 0.06, v), (f.end, v), 3.34, f.soffit, MILK)
        for i, (l, r) in enumerate(pairwise(cuts)):
            mid = (l + r) / 2
            name, kind = next(
                ((name, k) for t, name, k in SHOPS[side] if l <= t < r),
                ("", ("pots", "cloth", "cakes", "cafe")[(i + side) % 4]),
            )
            h = Front(g, mid, side, w)
            _bay(h, (r - l) * 0.5, name, kind, i + side, "brady")
            paint = (TEAL, RUBY, JADE, INDIGO)[(i + 2 * side + i // 3) % 4]
            h.box(
                0.069,
                -(r - l) / 2,
                0.137,
                (r - l) / 2,
                3.335,
                3.464,
                paint,
                CLOSE,
                bottom=True,
            )
            if name == "VELAN":
                spices(h)
            elif i % 3 == 1:
                plant(h, 1.34 * side)
            if name and kind == "cafe":
                h.box(0.085, -1.1, 0.42, -0.57, 0.02, 0.78, paint, CLOSE)
                _letters(h, "MENU", 0.427, -0.835, 0.58, 0.45, 0.022, CLOSE, MILK)
                for j in range(4):
                    h.box(
                        0.421,
                        -1.016,
                        0.428,
                        -0.663,
                        0.2 + 0.06 * j,
                        0.213 + 0.06 * j,
                        GOLD,
                        TRIM,
                    )
            if l < a - 0.01:
                continue
            g.quad(
                (l, v, f.soffit),
                (r, v, f.soffit),
                (r, v, 14.01 - f.floor(r)),
                (l, v, 14.01 - f.floor(l)),
                MILK,
            )
            h.wall((0.052, 1.61), (0.052, -1.61), 3.74, 5.48, GLASS)
            for z in np.linspace(-1.61, 1.61, 7):
                h.beam((0.065, z, 3.72), (0.065, z, 5.5), 0.078, paint, FAR)
            for y in (3.74, 4.34, 5.48):
                h.beam((0.068, -1.65, y), (0.068, 1.65, y), 0.082, paint, FAR)
            h.box(0.02, -1.71, 0.19, 1.71, 3.64, 3.727, STONE, FAR, bottom=True)
        g.beam((a, v, 14.01 - f.floor(a)), (b, v, 14.01 - f.floor(b)), 0.129, IRON, FAR)
        g.wall((cuts[-1], v), (b, v), f.soffit, 14.01 - f.floor(b), MILK)
    return f.mesh(g)


def workshops(f):
    # The open street is asymmetric. Keep the existing houses and project
    # shallow wooden shopfronts only on the two long, continuous wall runs.
    g = Mesh(lambda p: p)
    for side, stations, shop in [
        (1, [24.4, 28.28, 32.42, 36.57, 40.83], "SOMMIER"),
        (-1, [35.9, 40.21, 44.47, 48.73, 52.95], "NEW DELHI"),
    ]:
        w = 1.86 if side == 1 else 2.12
        for i, (l, r) in enumerate(pairwise(stations)):
            h = Front(g, (l + r) / 2, side, w)
            a = (r - l) / 2
            _bay(
                h,
                a,
                shop if i == 2 else "",
                "cloth" if side == 1 else "cafe",
                i // 2 + 2,
                "brady",
            )
            paint = INDIGO if side == 1 else RUBY
            h.box(-1.01, -a, 0.098, a, 3.319, 3.436, paint, FAR, bottom=True)
            h.box(-1.01, -a, 0.048, a, -0.31, 0.089, STONE, FAR)
            if i in (0, 3):
                t = (-1 if i == 0 else 1) * side * (a - 0.05)
                h.box(-1.01, t - 0.043, 0.103, t + 0.043, 0.074, 3.32, paint, FAR)
            h.quad(
                (0.09, -a, 2.77),
                (0.09, a, 2.77),
                (0.581, a, 2.49),
                (0.581, -a, 2.49),
                paint,
            )
            h.wall((0.581, a), (0.581, -a), 2.39, 2.49, paint)
    return f.mesh(g)


def eastern(f):
    g = Mesh(lambda p: p)
    for end in f.fronts:
        entrance(g, f, end)
    w = f.width
    for side in (-1, 1):
        v = w * side
        g.wall((17.76 + v * 0.117, v), (24.8 + v * 0.12, v), -0.1, f.soffit, STONE)
        for x in (18.35, 21.21, 24.12):
            g.box(x - 0.102, v - 0.13, x + 0.102, v + 0.13, -0.08, f.soffit, LIME)
        for y in (0.4, 3.26):
            g.beam((18.02, v, y), (24.56, v, y), 0.143, IRON, FAR)
    g.quad(
        (17.93 - w * 0.117, -w, f.soffit),
        (24.73 - w * 0.12, -w, f.soffit),
        (24.73 + w * 0.12, w, f.soffit),
        (17.93 + w * 0.117, w, f.soffit),
        MILK,
    )
    for x in (19.5, 23):
        lantern(g, x, 0, 4.2, 0.19)
    return f.mesh(g)


def build(out):
    names = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, names[: names.index("vivienne.ikh") + 1])
    arcs = aisles()
    open_walls(patch, arcs)
    recut(ROOT, patch, Walk(arcs), np.asarray, np.asarray, "Brady", materials=(5, 36))
    patch.add(arcade(arcs[0]), limit=2400)
    patch.add(workshops(arcs[1]))
    patch.add(eastern(arcs[2]))
    from paris_alsace import build as stairs

    stairs(patch)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    build(cli.parse_args().out)
