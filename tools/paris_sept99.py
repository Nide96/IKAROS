"""Paris 7e. Profils et limites de la reprise dans docs/v99."""

import argparse
import re
from itertools import pairwise
from math import dist
from pathlib import Path

import numpy as np
import shapely as sh
from paris_carrousel import CURB, GRANITE, ROAD
from paris_cinq98 import rail
from paris_foy89 import Paving, Strip
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import CLOSE, FAR, IRON, LIME, SHADE, STONE, Mesh
from paris_marais90_detail import ALMOND, BLUE, BULB, OXIDE, portal, shop
from paris_sentier90 import cut
from paris_verdun94 import grille

# Lower road, independent of the Iéna deck. Survey coordinates along OSM 5211068.
L, R = -9.65, 2.63
TOP = 9.31
END = 80.44
# Section of facade in the local frame (station, skew), half opening and soffit.
GATES = {
    "bac": (
        16875,
        [
            ((5.94, -0.196), (13.08, -0.167), 1.37, 11.44),
            ((24.1, 0.011), (33.18, 0.01), 1.41, 11.78),
            ((41.54, 0.021), (53.08, 0.034), 1.54, 12.42),
        ],
    ),
    "grenelle": (16899, [((4.73, 0.05), (15.86, 0.019), 1.63, 12.84)]),
    "raspail": (14812, [((4.81, 0.012), (33.99, 0.005), 1.78, 13.43)]),
}


def survey():
    paths = {}

    def path(key, a, b, w, levels, gutters=True):
        paths[key] = Strip(
            a,
            b,
            (0, -w, dist(a, b), w),
            levels,
            None,
            (-w + 0.19, -w + 0.28, w - 0.28, w - 0.19) if gutters else (),
        )

    paths["iena"] = Strip(
        (213.74, -221.90),
        (269.53, -279.85),
        (-83, L, 169, R),
        [
            (-83, 7.61),
            (-66, 7.32),
            (-50, 6.65),
            (-32, 5.63),
            (-16, 4.60),
            (-7, 4.09),
            (0, 3.90),
            (35, 3.75),
            (55, 3.76),
            (END, 3.92),
            (89, 4.26),
            (100, 4.86),
            (119, 5.97),
            (141, 7.06),
            (160, 7.55),
            (169, 7.60),
        ],
        None,
        (-6.84, -6.74, -4.76, -4.58),
    )
    # Downstream continuation of the lower sidewalk, below Marie de Roumanie.
    paths["ouest"] = Strip(
        (213.74, -221.90),
        (269.53, -279.85),
        (-177, -10.65, -83, -5.85),
        [(-177, 7.01), (-150, 7.25), (-120, 7.48), (-98, 7.66), (-83, 7.61)],
        None,
        (-10.35, -10.23, -6.84, -6.74),
    )
    paths["marie"] = Strip(
        (213.74, -221.90),
        (269.53, -279.85),
        (-19, -28.61, 14, -23.05),
        [(-19, 9.43), (-9, 9.51), (0, 9.56), (14, 9.42)],
        None,
        (-28.36, -28.23, -23.41, -23.30),
    )
    # Keep the waterfront intact and widen only the landward edge.
    for k, a, b in [
        ("loridanouest", (2977, -253.12), (2999.67, -242.02)),
        ("loridancentre", (2999.67, -242.02), (3026.18, -230.20)),
        ("loridanest", (3026.18, -230.20), (3103.88, -198.53)),
    ]:
        paths[k] = Strip(
            a,
            b,
            (0, -0.52, dist(a, b), 2.52),
            [(0, 1.81), (dist(a, b), 1.85)],
            None,
            (-0.41, -0.32, 2.14, 2.27),
        )
    path(
        "bourguiba",
        (1059, -649.21),
        (1396, -657.05),
        2.39,
        [
            (0, 6.76),
            (52, 6.88),
            (105, 6.89),
            (145, 6.71),
            (211, 6.53),
            (245, 6.42),
            (286, 6.62),
            (337, 6.58),
        ],
    )
    path(
        "est",
        (1431.29, -659.06),
        (1499.6, -660.46),
        2.35,
        [(0, 7.06), (25, 7.26), (47, 7.42), (68, 7.22)],
    )
    path(
        "halimi",
        (852, -663.97),
        (904, -665.65),
        2.51,
        [(0, 2.77), (12, 2.91), (26, 2.85), (42, 2.78), (52, 2.65)],
    )
    path(
        "bac",
        (2496.52, 298.51),
        (2551.25, 316.16),
        1.66,
        [(0, 7.56), (13, 7.78), (33, 8.05), (41, 8.18), (53, 8.68), (58, 8.76)],
    )
    path(
        "grenelle", (2610.77, 271.48), (2597, 290.25), 1.79, [(0, 8.73), (23.28, 8.91)]
    )
    path(
        "raspail",
        (2600, 321.33),
        (2640.92, 314.08),
        1.89,
        [(0, 8.92), (34, 9.05), (41.56, 8.71)],
    )
    path(
        "recamier",
        (2781.6, 579.1),
        (2788.53, 518.8),
        3.93,
        [(0, 9.89), (28, 10.14), (61, 10.37)],
    )
    return paths


class Plan(Paving):
    def __init__(self, paths):
        super().__init__(list(paths.values()))
        self.paths = paths
        s = paths["iena"]
        self.cover = sh.transform(sh.box(0, L - 0.72, END, R + 0.72), s.world)
        self.extent = self.extent.union(self.cover.buffer(1.13))
        self.court = (
            sh.LineString(
                [
                    (2550, 315.69),
                    (2556.5, 317.39),
                    (2560.96, 312.18),
                    (2571.86, 315.37),
                    (2580.36, 316.30),
                    (2593.38, 322.51),
                    (2601, 321.18),
                ]
            )
            .union(sh.LineString([(2580.36, 316.30), (2598, 288.89)]))
            .buffer(1.92, join_style="bevel")
        )
        self.extent = self.extent.union(self.court.buffer(0.4))
        self.edges = sh.union_all(
            [self.edges, self.court.boundary, self.cover.boundary, self.extent.boundary]
        )

    def profile(self, coords, initial):
        # Preserve the surrounding high quay. The deck spans the whole lower cut.
        d = sh.distance(self.cover, sh.points(coords.astype("f").astype(float)))
        initial += np.clip(1 - d / 1.1, 0, 1) * (TOP - initial)
        return super().profile(coords, initial)

    def label(self, coords, mesh):
        super().label(coords, mesh)
        center = coords.mean(1)
        s = self.paths["iena"]
        _u, v = s.local(center).T
        sel = sh.contains_xy(s.area, *center.T)
        for limit, mat in [
            (L, GRANITE),
            (-6.84, CURB),
            (-6.74, (41, (118, 111, 98), 1)),
            (-4.76, CURB),
            (-4.58, ROAD),
        ]:
            use = sel & (v > limit)
            mesh["id"][use] = mat[0]
            mesh["rgb"][use] = mat[1]
            mesh["tag"][use] = mat[2] if len(mat) > 2 else 0
        use = sh.contains_xy(self.court, *center.T)
        mesh["id"][use] = 36
        mesh["rgb"][use] = (184, 173, 153)
        mesh["tag"][use] = 0
        mesh["uv"][use] = coords[use] - (2550, 310)


def iena(s):
    g = Mesh(s.world)
    soffit = TOP - 0.76
    # Upper plaza and the transverse roadway. No coincident second layer of ground.
    edges = [0, 5, 5.17, 23.5, 23.68, 56.76, 56.94, 75.27, 75.44, END]
    for (a, b), m in zip(
        pairwise(edges),
        [GRANITE, CURB, ROAD, CURB, GRANITE, CURB, ROAD, CURB, GRANITE],
        strict=True,
    ):
        g.quad(
            (a, L - 0.72, TOP),
            (a, R + 0.72, TOP),
            (b, R + 0.72, TOP),
            (b, L - 0.72, TOP),
            m,
            uv=((a, L), (a, R), (b, R), (b, L)),
        )
    g.quad(
        (0, L, soffit),
        (END, L, soffit),
        (END, R, soffit),
        (0, R, soffit),
        SHADE,
        uv=((0, 0), (END, 0), (END, 11), (0, 11)),
    )
    for u in (0, END):
        g.wall((u, L - 0.72), (u, R + 0.72), soffit, TOP, STONE)
        g.box(u - 0.17, L - 0.76, u + 0.17, R + 0.76, TOP - 0.14, TOP + 0.28, LIME)
        rail(g, (u, L - 0.7, TOP + 0.28), (u, R + 0.7, TOP + 0.28), 0.92)
    for u in np.linspace(0.62, END - 0.62, 25):
        g.box(u - 0.09, L, u + 0.09, R, soffit - 0.17, soffit + 0.05, IRON, bottom=True)
        for v in (-5.85, 0.35):
            g.box(
                u - 0.105,
                v - 0.52,
                u + 0.105,
                v + 0.52,
                soffit - 0.22,
                soffit - 0.16,
                BULB,
                CLOSE,
                bottom=True,
            )
    for v in (L, R):
        g.box(0, v - 0.12, END, v + 0.12, 3.48, TOP - 0.22, STONE)
        g.beam((0, v, 4.11), (END, v, 4.11), 0.38, SHADE, FAR, 0.19)
        for u in np.arange(2, END, 6.6):
            g.box(u - 0.19, v - 0.22, u + 0.19, v + 0.22, 3.62, soffit + 0.02, LIME)
        # Retaining walls descend towards the two ends of the cutting.
        for stations, heights in [
            ([-76, -60, -36, -15, 0], [7.82, 8.28, 8.69, 9.13, TOP + 0.23]),
            ([END, 99, 118, 140, 159], [TOP + 0.23, 8.98, 8.74, 8.26, 7.84]),
        ]:
            for i, (a, b) in enumerate(pairwise(stations)):
                p, q = (a, v, heights[i]), (b, v, heights[i + 1])
                g.quad(
                    (a, v, s.floor(a) - 0.41),
                    (b, v, s.floor(b) - 0.41),
                    q,
                    p,
                    STONE,
                    uv=((a, 0), (b, 0), (b, 4), (a, 4)),
                )
                g.beam(p, q, 0.32, LIME, FAR, 0.22)
                rail(g, p, q, 0.86, i > 0)
    return g


def embankment(s):
    g = Mesh(s.world)
    v = s.bounds[1] + 0.045
    ends = np.linspace(0, s.bounds[2], round(s.bounds[2] / 4) + 1)
    for i, (a, b) in enumerate(pairwise(ends)):
        p, q = (a, v, s.floor(a) + 0.21), (b, v, s.floor(b) + 0.21)
        g.quad(
            (a, v, s.floor(a) - 0.44),
            (b, v, s.floor(b) - 0.44),
            q,
            p,
            STONE,
            uv=((a, 0), (b, 0), (b, 0.65), (a, 0.65)),
        )
        g.beam(p, q, 0.34, LIME, FAR, 0.16)
        rail(g, p, q, 0.9, i > 0)
    return g


def beaupassage(patch, paths):
    targets = {i: key for key, (i, _) in GATES.items()}
    for i, layer, detail, size, _, m in nearby(
        ROOT, (2490, 260, 2650, 330), include_relief=False
    ):
        if i not in targets:
            continue
        name = targets.pop(i)
        s = paths[name]
        new = patch.building(i) if i in patch.structures else m
        for a, b, w, cap in GATES[name][1]:
            new = cut(new, s, a[0] - 0.52, b[0] + 0.52, w + 0.018, cap + 0.025)
            g = portal(s, s, name, 0, a, b, w, cap, "BEAUPASSAGE", -1)
            if name == "raspail":
                for k, u in enumerate([8.2, 14.4, 20.6, 26.8, 31.43]):
                    shop(
                        g,
                        s,
                        u,
                        w,
                        1.92 if k == 4 else 2.45,
                        [BLUE, ALMOND, OXIDE][k % 3],
                    )
            elif name == "bac" and a[0] > 40:
                shop(g, s, 47, -w, 2.44, ALMOND)
            patch.add(g)
        if i in patch.structures:
            patch.rebuild_structure(i, new)
        else:
            patch.replace(i, len(m), size, layer, detail, new)
    if targets:
        raise ValueError(targets)


# Original x,z and surveyed replacement x,z,ground. Keep model and scale.
MOVES = {
    40722: [[393.39, -414.0, 395.63, -413.16, 6.34]],
    39935: [
        [1168.95, 741.78, 1169.91, 738.94, 9.89],
        [1164.14, 734.12, 1167.72, 732.85, 9.92],
        [1234.84, 710.11, 1236.63, 713.46, 9.54],
    ],
    41401: [
        [1143.91, 723.98, 1147.66, 723.36, 9.77],
        [1139.74, 728.87, 1139.65, 725.87, 9.7],
    ],
    41319: [
        [1226.07, 630.36, 1228.97, 627.91, 9.79],
        [1230.46, 635.39, 1234.04, 634.11, 9.95],
        [1243.83, 666.59, 1247.12, 664.69, 10.12],
        [1242.69, 660.33, 1243.37, 655.78, 10.1],
    ],
    39736: [
        [1486.89, -663.27, 1486.89, -667.12, 2.04],
        [1479.81, -662.95, 1479.81, -666.8, 2.24],
        [1473.9, -662.61, 1473.9, -666.46, 2.25],
        [1458.65, -662.33, 1458.65, -666.18, 2.34],
        [1463.71, -662.63, 1463.71, -666.48, 2.38],
    ],
    39480: [[1493.52, -50.94, 1497.03, -53.92, 8.16]],
    39531: [[1593.48, 414.44, 1595.39, 412.13, 11.98]],
    39129: [[1582.02, 910.7, 1580.57, 907.18, 9.17]],
    39818: [
        [1617.88, 495.72, 1618.55, 491.17, 11.7],
        [1615.31, 525.77, 1617.48, 529.83, 11.51],
    ],
    39384: [[1645.72, 528.79, 1646.4, 524.24, 11.41]],
    40665: [[1622.08, 1033.59, 1619.37, 1034.87, 8.64]],
    41961: [
        [2781.35, 571.72, 2779.21, 571.38, 9.97],
        [2783.9, 554.66, 2781.16, 554.32, 10.1],
        [2783.91, 551.38, 2781.53, 551.04, 10.14],
    ],
    39543: [
        [2786.37, 532.22, 2783.71, 531.88, 10.28],
        [2786.66, 528.61, 2784.13, 528.27, 10.29],
        [2787.41, 523.54, 2784.7, 523.2, 10.33],
        [2787.52, 520.55, 2785.04, 520.21, 10.36],
    ],
}


def trees(patch, paths):
    moves = MOVES.copy()
    for i, layer, detail, size, _, m in nearby(
        ROOT, (350, -715, 2840, 1080), include_relief=False
    ):
        if i not in moves:
            continue
        new = m.copy()
        for x, z, a, b, h in moves.pop(i):
            (idx,) = np.flatnonzero(
                np.linalg.norm(m[:, [0, 2]] - (x, z), axis=1) < 0.04
            )
            if i in (39543, 41961):
                s = paths["recamier"]
                h = s.floor(s.local([[a, b]])[0, 0])
                g = Mesh(np.asarray)
                grille(
                    g, lambda x, z, s=s: s.floor(s.local([[x, z]])[0, 0]), (a, b), 0.33
                )
                patch.add(g)
            new[idx, :3] = (a, h - 0.38, b)
        patch.replace(i, len(m), size, layer, detail, new)
    if moves:
        raise ValueError(moves)


def build(out):
    names = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, names[: names.index("cinq.ikh") + 1])
    if patch.base != 54266:
        raise ValueError("Check original survey")
    paths = survey()
    recut(
        ROOT,
        patch,
        Plan(paths),
        np.asarray,
        np.asarray,
        "7e",
        materials=(5, 20, 36, 31, 41),
    )
    patch.add(iena(paths["iena"]))
    for k in ("bourguiba", "est", "marie"):
        patch.add(embankment(paths[k]))
    beaupassage(patch, paths)
    trees(patch, paths)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
