"""Quartier latin. Axes OSM, profils et limites dans docs/v97 et docs/v98."""

import argparse
import re
from itertools import pairwise
from math import dist
from pathlib import Path

import numpy as np
import shapely as sh
from paris_boulevards_detail import BULB
from paris_carrousel import CURB, GRANITE, ROAD
from paris_cinq98_detail import monuments
from paris_foy89 import Paving, Strip
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import CLOSE, FAR, IRON, LIME, SHADE, STONE, Mesh
from paris_marais90_detail import portal
from paris_sentier90 import cut

# Ends on the current facades, slopes of the planes in the local frame,
# half-width, ceiling, and blocks crossed. Elevations relative to the Seine.
PORCHES = [
    (
        "CALVIN",
        (4350.34, 1749.10),
        (4362.77, 1748.88),
        18.94,
        18.73,
        (-0.01, -0.058),
        (12.47, -0.074),
        1.38,
        22.72,
        (15476, 15514),
    ),
    (
        "POSTES",
        (4351.28, 1787.45),
        (4361.81, 1786.83),
        16.97,
        16.53,
        (0.16, 0.017),
        (10.55, -0.031),
        1.12,
        20.44,
        (15476, 15514),
    ),
    (
        "PATRIARCHES",
        (4372.12, 1786.25),
        (4379.65, 1785.53),
        16.61,
        16.60,
        (0.03, -0.076),
        (7.56, -0.144),
        0.91,
        20.12,
        (15514,),
    ),
    (
        "CLOS BRUNEAU",
        (4250.22, 951.76),
        (4252.35, 945.04),
        16.23,
        14.72,
        (-0.06, -0.019),
        (7.05, -0.087),
        1.05,
        19.77,
        (17222,),
    ),
    (
        "BOEUFS",
        (4197.08, 1002.32),
        (4206.67, 999.76),
        22.69,
        22.91,
        (-0.01, -0.007),
        (9.95, -0.010),
        1.29,
        26.55,
        (17192,),
    ),
    (
        "MUSEUM",
        (4852.26, 1429.63),
        (4856.26, 1435.56),
        10.84,
        11,
        (0.23, 0.029),
        (7.18, 0.035),
        1.72,
        14.98,
        (15631,),
    ),
]
ROYAL = [
    ("pascal", (4321.38, 2213.73), (4308.94, 2252.46), 8.22, 8.43, 13.67),
    ("broca", (4184.30, 2188.20), (4171.34, 2226.82), 9.32, 9.94, 15.46),
]
# Two return flights, high landing to the west, lower street to the east.
ROLLIN = ((4547.18, 1406.13), (4549.21, 1406.62))


def survey():
    paths = {}

    def put(key, a, b, w, profile, flight=None, margin=0, road=None):
        length = dist(a, b)
        if road:
            gutters = (-road - 0.15, -road, road, road + 0.15)
        else:
            gutters = (-w + 0.26, -w + 0.37, w - 0.37, w - 0.26)
        s = Strip(a, b, (-margin, -w, length + margin, w), profile, flight, gutters)
        s.road = road
        paths[key] = s

    for name, a, b, y, z, *rest in PORCHES:
        w = rest[2]
        flight = (1.61, 0.36, 11, (z - y) / 11) if name == "CLOS BRUNEAU" else None
        put(
            name,
            a,
            b,
            w + 0.19,
            [(0, y), (dist(a, b), y if flight else z)],
            flight,
            1.12,
        )
    for name, a, b, y, z, _ in ROYAL:
        put(name, a, b, 4.34, [(0, y), (dist(a, b), z)], margin=7, road=2.91)
    put("rollin", *ROLLIN, 5.86, [(-5, 27), (0, 27), (4, 21.05), (7, 20.75)], margin=5)
    put(
        "jaillot",
        (4459.54, 1518.72),
        (4459.43, 1528.96),
        1.68,
        [(0, 25.32), (10.24, 25.32)],
        (1.63, 0.465, 15, -0.155),
        1.4,
    )
    put(
        "jaillot-bas",
        (4459.43, 1529),
        (4459.76, 1551),
        2.16,
        [(0, 23), (9, 22.82), (22, 22.97)],
        margin=0.35,
    )
    put(
        "mangin",
        (4922.65, 1606.28),
        (4906.15, 1563.44),
        2.27,
        [(0, 10.86), (10, 11.53), (24, 13.50), (30, 14.05), (46, 14.18)],
    )
    put(
        "vacquer",
        (4622, 1379.84),
        (4638.06, 1415.75),
        2.18,
        [(0, 19.12), (11, 19.93), (19, 20.66), (30, 21.18), (39, 21.36)],
    )
    put(
        "malebranche",
        (3807, 1173.4),
        (3852, 1191),
        2.4,
        [(0, 27.23), (9, 27.85), (21, 28.76), (33, 29.52), (46, 30.69), (49, 30.78)],
        road=1.6,
    )
    put(
        "montagne",
        (4302.5, 889.89),
        (4294.11, 923.69),
        2.35,
        [(0, 8.81), (6, 9.13), (13, 9.57), (24, 10.05), (35, 10.82)],
        margin=0.8,
    )
    put(
        "lhomond",
        (4226.24, 1669),
        (4238.87, 1691.79),
        3.7,
        [(0, 26.55), (12, 25.74), (21, 25.1), (26, 24.94)],
        road=1.94,
    )
    put(
        "mouffe",
        (4367.6, 1562.16),
        (4373.94, 1620.12),
        4.08,
        [(0, 25.19), (16, 24.65), (34, 24.23), (46, 23.93), (58, 23.46)],
    )
    put(
        "bernard",
        (5149.9, 1022.9),
        (5169, 1041),
        2.32,
        [(0, 3.54), (12, 3.78), (26, 3.56)],
    )
    put(
        "vacquer-nord",
        (4596.02, 1320.88),
        (4593.64, 1301.56),
        2.04,
        [(0, 18.05), (10, 19.37), (19.46, 20.07)],
    )
    put(
        "tournelle",
        (4761.4, 766.76),
        (4789.1, 782.14),
        1.62,
        [(0, 2.32), (6, 2.65), (19, 2.68), (31.7, 2.40)],
    )
    put(
        "montebello",
        (4268.55, 512.54),
        (4293.45, 529.21),
        1.23,
        [(0, 3.01), (7, 2.93), (24, 2.96), (29.9, 3.12)],
    )
    return paths


def flight(v):
    return sum(np.clip((v - 0.43 - i * 0.284) / 0.018, 0, 1) for i in range(15))


def rollin(u, v):
    # 15 + 15 steps on either side, five shared steps at the bottom.
    low = 21.9 - sum(
        0.17 * np.clip((u - 3.19 - i * 0.345) / 0.018, 0, 1) for i in range(5)
    )
    a = 27 - 0.17 * flight(abs(v))
    b = 21.9 + 0.17 * flight(abs(v))

    def mix(y, t, c):
        return y + np.clip((u - c) / 0.045, 0, 1) * (t - y)

    y = mix(27, a, -0.93)
    y = mix(y, b, 0.94)
    y = mix(y, low, 3.04)
    return y - 0.3 * np.clip((u - 5) / 2, 0, 1)


class Plan(Paving):
    def __init__(self, paths):
        super().__init__(list(paths.values()))
        self.paths = paths
        edges = [self.edges]
        shapes = [self.extent]
        s = paths["rollin"]

        def line(s, a, b):
            edges.append(sh.LineString(s.world([a, b])))

        for t in [-0.93, 0.94, 3.04]:
            for u in (t, t + 0.045):
                line(s, (u, -5.9), (u, 5.9))
        for t in np.arange(5) * 0.345 + 3.19:
            for u in (t, t + 0.018):
                line(s, (u, -5.9), (u, 5.9))
        for t in np.arange(15) * 0.284 + 0.43:
            for v in (t, t + 0.018):
                for sign in (-1, 1):
                    line(s, (-0.97, v * sign), (3.10, v * sign))
        for name, _, _, _, _, _ in ROYAL:
            s = paths[name]
            for width in (5.06, 6.6):
                shape = sh.transform(sh.box(0, -width, 40, width), s.world)
                edges.append(shape.boundary)
                shapes.append(shape.buffer(0.78))
        self.parterres = []
        # The garden paths adopt the existing ground, including the transverse slope.
        for a, b, w in [
            ((4905.43, 1526.7), (4994, 1508.08), 2.1),
            ((4994, 1508.08), (5346.09, 1373.87), 3.7),
            ((5019.16, 1578.99), (5402.17, 1433.09), 3.7),
            ((4936.36, 1430.92), (4994, 1508.08), 2.2),
            ((4994, 1508.08), (5045.54, 1647.24), 2.9),
            ((5210.37, 1575.42), (5042.46, 1639.24), 2.8),
            ((5186.63, 1515.19), (5210.37, 1575.42), 2.4),
            ((5159.8, 1444.6), (5186.63, 1515.19), 2.6),
            ((5346.09, 1373.87), (5402.17, 1433.09), 2.0),
        ]:
            path = sh.LineString([a, b])
            self.parterres.append(path.buffer(w, cap_style="flat"))
        self.walk = sh.union_all(self.parterres)
        self.border = self.walk.buffer(0.24, join_style="mitre")
        shapes.append(self.border.buffer(0.32))
        edges.extend([self.walk.boundary, self.border.boundary])
        s = paths["montagne"]
        for v in (-2.44, -2.36):
            line(s, (-0.84, v), (35.65, v))
        self.extent = sh.union_all(shapes)
        self.edges = sh.union_all(edges + [self.extent.boundary])

    def profile(self, coords, initial):
        q = coords.astype("f").astype(float)
        for key, _, _, _, _, level in ROYAL:
            s = self.paths[key]
            u, v = s.local(q).T
            mask = (abs(v) < 6.6) & (u > -0.75) & (u < 40.75)
            gain = np.clip(
                np.minimum.reduce(
                    [
                        (6.6 - abs(v[mask])) / 1.53,
                        (u[mask] + 0.75) / 0.74,
                        (40.75 - u[mask]) / 0.74,
                    ]
                ),
                0,
                1,
            )
            initial[mask] += gain * (level - initial[mask])
        for key, s in self.paths.items():
            u, v = s.local(q).T
            x, _, x1, z1 = s.bounds
            gain = (
                1
                - np.hypot(
                    np.maximum(0, np.maximum(x - u, u - x1)), np.maximum(0, abs(v) - z1)
                )
                / 0.72
            )
            m = gain > 0
            goal = rollin(u[m], v[m]) if key == "rollin" else s.floor(u[m])
            if key == "montagne":
                # The upper road runs less than five metres from the pedestrian centreline.
                gain[m] = np.minimum(gain[m], np.clip((v[m] + 2.44) / 0.08, 0, 1))
            initial[m] += gain[m] * (goal - initial[m])
        return initial

    def label(self, coords, mesh):
        super().label(coords, mesh)
        for shape, col in [(self.border, (119, 111, 92)), (self.walk, (198, 182, 155))]:
            q = sh.contains_xy(shape, *coords.mean(1).T)
            mesh["id"][q] = 36
            mesh["rgb"][q] = col
            mesh["tag"][q] = 0
            mesh["uv"][q] = coords[q] - (5100, 1500)
        for s in self.strips:
            if not s.road:
                continue
            uv = s.local(coords.mean(1))
            use = sh.contains_xy(s.area, *coords.mean(1).T)
            for w, mat in [(10, GRANITE), (s.road + 0.15, CURB), (s.road, ROAD)]:
                sel = use & (abs(uv[:, 1]) < w)
                mesh["id"][sel] = mat[0]
                mesh["rgb"][sel] = mat[1]
                mesh["tag"][sel] = mat[2] if len(mat) > 2 else 0


def rail(g, a, b, h=0.98, skip_start=False):
    p, q = np.asarray(a), np.asarray(b)
    delta = np.array([0, 0, h])
    g.beam(p + delta, q + delta, 0.066, IRON, FAR)
    g.beam(p + delta * 0.22, q + delta * 0.22, 0.042, IRON, CLOSE)
    for t in np.linspace(0, 1, max(2, round(dist(a, b) / 0.92) + 1))[int(skip_start) :]:
        x, z, y = p + t * (q - p)
        g.post((x, z), 0.038, y - 0.16, y + h, IRON, CLOSE)


def deck(s, level):
    g = Mesh(s.world)
    soffit = level - 0.74
    # The boulevard is the upper surface. Split the lanes from both sidewalks
    # and keep the lower street in the continuous collision terrain.
    edges = [0, 5.25, 5.45, 15.10, 15.29, 24.71, 24.9, 34.55, 34.75, 40]
    mats = [GRANITE, CURB, ROAD, CURB, GRANITE, CURB, ROAD, CURB, GRANITE]
    for (a, b), m in zip(pairwise(edges), mats):
        g.quad(
            (a, -5.06, level),
            (a, 5.06, level),
            (b, 5.06, level),
            (b, -5.06, level),
            m,
            uv=((a, -5), (a, 5), (b, 5), (b, -5)),
        )
    g.quad(
        (0, -4.23, soffit),
        (40, -4.23, soffit),
        (40, 4.23, soffit),
        (0, 4.23, soffit),
        SHADE,
        uv=((0, 0), (40, 0), (40, 8), (0, 8)),
    )
    for side in (-1, 1):
        v = side * 4.18
        g.box(-0.25, v - 0.14, 40.25, v + 0.14, s.floor(0) - 0.36, level - 0.14, STONE)
        g.beam(
            (0, v, s.floor(0) + 0.24),
            (40, v, s.floor(40) + 0.24),
            0.4,
            SHADE,
            FAR,
            0.19,
        )
        for u in np.arange(0.3, 40, 4):
            g.box(
                u - 0.14,
                v - 0.23,
                u + 0.14,
                v + 0.23,
                s.floor(u) - 0.09,
                soffit + 0.08,
                LIME,
            )
    for u in (0, 40):
        g.wall((u, -5.06), (u, 5.06), soffit, level, STONE)
        g.box(u - 0.16, -5.12, u + 0.16, 5.12, level - 0.13, level + 0.25, LIME)
        rail(g, (u, -5.04, level + 0.22), (u, 5.04, level + 0.22), 0.87)
    for u in np.arange(0.82, 40, 2.4):
        g.box(
            u - 0.085,
            -4.14,
            u + 0.085,
            4.14,
            soffit - 0.17,
            soffit + 0.03,
            IRON,
            bottom=True,
        )
        for side in (-1, 1):
            v = 2.86 * side
            g.box(
                u - 0.11,
                v - 0.37,
                u + 0.11,
                v + 0.37,
                soffit - 0.22,
                soffit - 0.15,
                BULB,
                CLOSE,
                bottom=True,
            )
    return g


def stairs(paths):
    s = paths["rollin"]
    g = Mesh(s.world)
    for side in (-1, 1):
        # Central return wall separates the two flights. Both are open on the outside landing.
        for u, low, top in [
            (-0.91, 24, 27.16),
            (0.96, 21.5, 27.05),
            (3.06, 20.8, 24.5),
        ]:
            if u < 0:
                g.box(
                    u - 0.10,
                    min(0, side * 5.64),
                    u + 0.10,
                    max(0, side * 5.64),
                    low,
                    top,
                    STONE,
                )
            else:
                bottom, high = (27.08, 24.53) if u < 1 else (22.0, 24.55)
                g.quad(
                    (u - 0.09, 0, low),
                    (u - 0.09, side * 4.82, low),
                    (u - 0.09, side * 4.82, high),
                    (u - 0.09, 0, bottom),
                    STONE,
                )
                g.quad(
                    (u + 0.09, 0, low),
                    (u + 0.09, side * 4.82, low),
                    (u + 0.09, side * 4.82, high),
                    (u + 0.09, 0, bottom),
                    STONE,
                )
                g.beam((u, 0, bottom), (u, side * 4.82, high), 0.24, LIME, FAR, 0.24)
                rail(g, (u, 0, bottom), (u, 4.68 * side, high), skip_start=side > 0)
        rail(g, (-0.91, 0.54 * side, 27.13), (-0.91, 5.56 * side, 27.13))
        rail(g, (3.18, side * 2.35, 21.92), (4.92, side * 2.35, 21.08))
    return g


def streets(patch, paths):
    for name, _, _, _, _, level in ROYAL:
        patch.add(deck(paths[name], level))
    patch.add(stairs(paths))
    for key in ("malebranche", "montagne", "lhomond", "vacquer", "jaillot"):
        s = paths[key]
        g = Mesh(s.world)
        if key == "jaillot":
            for v in [-1.46, 1.46]:
                rail(g, (1.52, v, 25.32), (8.64, v, 23))
        else:
            length = s.bounds[2]
            for side in (
                (-1, 1) if key == "vacquer" else (1,) if key == "malebranche" else (-1,)
            ):
                v = side * (s.bounds[3] + 0.025)
                stations = np.linspace(0, length, 12)
                high = {
                    "malebranche": [27.38, 29.88, 30.73, 31.12, 31.22],
                    "montagne": [10.38, 10.82, 11.38, 11.89],
                    "lhomond": [27.84, 28, 27.72, 24.98],
                }.get(key)

                def wall(u, s=s, length=length, high=high):
                    h = s.floor(u)
                    return (
                        max(
                            h + 0.19,
                            np.interp(u, np.linspace(0, length, len(high)), high),
                        )
                        if high
                        else h + 0.42
                    )

                for a, b in pairwise(stations):
                    p, q = (a, v, wall(a)), (b, v, wall(b))
                    g.quad(
                        (a, v, s.floor(a) - 0.11),
                        (b, v, s.floor(b) - 0.11),
                        q,
                        p,
                        STONE,
                        uv=((a, 0), (b, 0), (b, 2), (a, 2)),
                    )
                    g.beam(p, q, 0.24, LIME, FAR, 0.16)
                    if high:
                        rail(g, p, q, 0.84, a > 0)
        patch.add(g)


def passages(patch, paths):
    cuts = {}
    for name, _, _, _, _, a, b, w, cap, ids in PORCHES:
        s = paths[name]
        for i in ids:
            cuts.setdefault(i, []).append(
                (s, a[0] - 0.48, b[0] + 0.48, w + 0.021, cap + 0.023)
            )
        g = portal(s, s, name, 0, a, b, w, cap, name, -1)
        if name == "CLOS BRUNEAU":
            for v in (-0.88, 0.88):
                rail(g, (1.55, v, 16.23), (5.5, v, 14.72))
        patch.add(g)
    for i, l, detail, size, _, m in nearby(
        ROOT, (4100, 900, 4900, 1810), include_relief=False
    ):
        if i not in cuts:
            continue
        new = patch.building(i) if i in patch.structures else m
        for args in cuts.pop(i):
            new = cut(new, *args)
        if i in patch.structures:
            patch.rebuild_structure(i, new)
        else:
            patch.replace(i, len(m), size, l, detail, new)
    if cuts:
        raise ValueError(cuts)


def trees(patch, paths):
    from paris_verdun94 import grille

    def beside(name, u, v):
        s = paths[name]
        x, z = s.world([[u, v]])[0]
        return x, s.floor(u), z

    moves = {
        42248: [
            ((4373.82, 1605.87), beside("mouffe", 44, -2.88)),
            ((4372.94, 1596.82), beside("mouffe", 35, -2.88)),
        ],
        40061: [
            ((5157.84, 1028.22), (5155.1, 3.69, 1032.57)),
            ((5153.11, 1024.33), (5150.62, 3.60, 1028.36)),
        ],
        38650: [((4921.50, 883.5), (4920.2, 7.61, 886.2))],
        44430: [((5259.5, 1406.5), (5260.5, 7.29, 1403.2))],
        44464: [((5357.5, 1513.5), (5359.6, 7.53, 1515.1))],
    }
    for i, l, detail, size, _, m in nearby(
        ROOT, (4300, 850, 5400, 1620), include_relief=False
    ):
        if i not in moves:
            continue
        new = m.copy()
        for old, (x, y, z) in moves.pop(i):
            (idx,) = np.flatnonzero(np.linalg.norm(m[:, [0, 2]] - old, axis=1) < 0.05)
            new[idx, :3] = (x, y - 0.38, z)
            if i == 42248:
                g = Mesh(np.asarray)
                s = paths["mouffe"]
                grille(
                    g, lambda x, z, s=s: s.floor(s.local([[x, z]])[0, 0]), (x, z), 0.32
                )
                patch.add(g)
        patch.replace(i, len(m), size, l, detail, new)
    if moves:
        raise ValueError(moves)


def build(out):
    names = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, names[: names.index("neuf.ikh") + 1])
    if patch.base != 54178:
        raise ValueError("Check survey against current city")
    paths = survey()
    recut(
        ROOT,
        patch,
        Plan(paths),
        np.asarray,
        np.asarray,
        "5e",
        materials=(5, 20, 36, 31, 41),
    )
    streets(patch, paths)
    passages(patch, paths)
    trees(patch, paths)
    monuments(patch)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
