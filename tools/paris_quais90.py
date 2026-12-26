"""Restitue les profils transversaux des Tuileries et du Louvre. Voir docs/v90/quais.md."""

import argparse
from pathlib import Path
import re
import struct
import zlib

import numpy as np
import shapely as sh

from paris_guichets_sol import recut
from paris_halles import Overlay, ROOT, VERTEX, nearby
from paris_halles_mesh import Mesh, IRON, FAR, CLOSE


class Section:
    """Station le long de la corde, déport corrigé des inflexions OSM."""

    def __init__(self, path, observations, kind):
        self.origin = np.array(path[0])
        u = np.subtract(path[-1], path[0])
        u = u / np.linalg.norm(u)
        self.axes = np.array([u, (-u[1], u[0])])
        self.station, self.offset = ((path - self.origin) @ self.axes.T).T
        self.samples = np.array(observations).T
        self.kind = kind
        self.start, self.end = self.samples[0, [0, -1]]
        knots = self.station[(self.station > self.start) & (self.station < self.end)]
        self.steps = np.unique(np.r_[self.samples[0], knots])
        v, _, self.finishes = self.profile(self.steps)
        self.cross = np.stack([self.to_world(self.steps, t) for t in v])
        self.area = sh.Polygon(np.vstack((self.cross[0], self.cross[-1, ::-1])))
        self.edges = [sh.LineString(s) for s in self.cross]
        self.edges.extend(sh.LineString(s) for s in self.cross.transpose(1, 0, 2))

    def to_world(self, u, v):
        return np.stack((u, v + np.interp(u, self.station, self.offset)), -1) @ self.axes + self.origin

    def local(self, xy):
        uv = (xy - self.origin) @ self.axes.T
        uv[..., 1] -= np.interp(uv[..., 0], self.station, self.offset)
        return uv

    def at(self, u, i):
        return np.interp(u, self.samples[0], self.samples[i])

    def profile(self, u):
        # Chaque intervalle reçoit sa finition, les deux derniers raccords
        # latéraux gardent la texture d'origine aux limites de l'emprise.
        foot, top = self.at(u, 1), self.at(u, 2)
        wall = self.at(u, 3)
        if self.kind == "tremie":
            return (
                [2.94, 3.9, wall - 0.26, wall, wall + 0.1, wall + 0.55, wall + 2.45],
                [foot, foot, foot + 0.06, foot + 0.2, top + 0.09, top, top],
                [None, None, "socle", "mur", "pierre", None],
            )
        if self.kind == "jardin":
            return (
                [-2.8, -1.6, wall - 0.1, wall, wall + 0.07, wall + 0.45, wall + 2.2],
                [foot, foot, foot + 0.04, foot + 0.12, top + 0.09, top, top],
                [None, "sable", "socle", "mur", "pierre", None],
            )
        if self.kind == "rampe":
            landing, edge = self.at(u, 4), self.at(u, 5)
            return (
                [
                    edge - 2.45,
                    edge - 0.54,
                    edge - 0.09,
                    edge,
                    wall - 0.35,
                    wall - 0.08,
                    wall,
                    wall + 0.10,
                    -0.25,
                    1.4,
                ],
                [
                    top,
                    top,
                    top + 0.04,
                    landing + 0.06,
                    landing,
                    landing + 0.05,
                    foot + 0.2,
                    foot + 0.1,
                    foot,
                    foot - 0.07,
                ],
                [None, "pierre", "mur", "pave", "pierre", "mur", "socle", "pave", None],
            )
        if self.kind == "port":
            return (
                [wall - 2.6, wall - 1.5, wall - 0.45, wall - 0.08, wall, wall + 0.16, -0.25, 2.08, 2.65],
                [top, top, top, top + 0.07, foot + 0.25, foot + 0.13, foot, foot - 0.14, foot - 0.15],
                [None, None, "pierre", "mur", "socle", "pave", "pave", None],
            )
        curb, road = self.at(u, 4), self.at(u, 5)
        return (
            [wall - 2, wall - 0.52, wall - 0.1, wall, wall + 0.18, curb - 0.17, curb, curb + 0.07, 1.95, 2.9],
            [
                top,
                top,
                top + 0.08,
                foot + 0.19,
                foot + 0.085,
                foot - 0.036,
                foot - 0.04,
                road + 0.04,
                road,
                road,
            ],
            [None, "pierre", "mur", "socle", "dalle", "pierre", "mur", None, None],
        )

    def adjust(self, xy, y):
        u, v = self.local(xy).T
        lines, levels, _ = self.profile(u)
        blend = np.minimum.reduce(
            [
                (u - self.start) / 3,
                (self.end - u) / 3,
                (v - lines[0]) / (lines[1] - lines[0]),
                (lines[-1] - v) / (lines[-1] - lines[-2]),
            ]
        ).clip(0, 1)
        out = levels[0].copy()
        for a, b, low, high in zip(lines, lines[1:], levels, levels[1:]):
            out += (high - low) * np.clip((v - a) / (b - a), 0, 1)
        return y + (out - y) * blend


def sections():
    # OSM 179123285, 468885444 et 444342115. Distance, trottoir, terrasse,
    # pied de mur, bordure, niveau de la chaussée. Interruption à la grille.
    west = Section(
        [(2333.28, -750.04), (2375.75, -728.38), (2432.13, -699.62), (2590.29, -619.39)],
        [
            (2, 6.09, 8.55, -2.22, 1.31, 6.02),
            (12, 5.95, 8.56, -2.22, 1.31, 5.82),
            (36, 5.62, 8.62, -2.25, 1.32, 5.47),
            (60, 5.27, 8.66, -2.25, 1.32, 5.10),
            (72, 5.24, 8.64, -2.25, 1.32, 5.09),
            (96, 5.39, 8.58, -2.25, 1.32, 5.24),
            (120, 5.52, 8.61, -2.25, 1.32, 5.39),
            (156, 5.69, 8.49, -2.25, 1.32, 5.55),
            (192, 5.85, 8.46, -2.32, 1.32, 5.72),
            (216, 5.91, 8.51, -2.33, 1.32, 5.80),
            (252, 6.08, 8.59, -2.25, 1.32, 5.96),
            (276, 6.15, 8.65, -2.25, 1.32, 6.07),
            (283, 6.15, 8.65, -2.25, 1.32, 6.11),
        ],
        "quai",
    )
    east = Section(
        [(2604.49, -612.19), (2782.12, -522.89), (2941.11, -441.63)],
        [
            (6, 6.27, 8.66, -2.22, 1.4, 6.16),
            (12, 6.30, 8.71, -2.22, 1.4, 6.23),
            (36, 6.46, 8.79, -2.22, 1.4, 6.36),
            (60, 6.51, 8.93, -2.22, 1.4, 6.44),
            (84, 6.63, 9.00, -2.17, 1.4, 6.49),
            (108, 6.79, 9.07, -2.13, 1.4, 6.60),
            (132, 6.91, 9.20, -2.10, 1.4, 6.76),
            (156, 7.03, 9.30, -2.10, 1.4, 6.87),
            (180, 7.07, 9.36, -2.09, 1.4, 6.98),
            (199, 7.23, 9.45, -2.08, 1.4, 7.07),
            (211, 7.28, 9.51, -2.07, 1.21, 6.97),
            (235, 7.39, 9.61, -2.05, 1.12, 6.12),
            (247, 7.40, 9.66, -2.05, 0.9, 5.65),
            (259, 7.48, 9.69, -2.07, 0.88, 5.17),
            (271, 7.60, 9.71, -2.1, 0.88, 4.62),
            (295, 7.89, 9.76, -2.1, 0.88, 3.54),
            (301, 7.96, 9.75, -2.1, 0.88, 3.28),
            (305, 8.02, 9.74, -2.1, 0.88, 8.02),
            (319, 8.11, 9.73, -2.1, 1.35, 8.05),
            (331, 7.98, 9.43, -2.16, 1.35, 7.92),
            (343, 7.97, 9.02, -2.3, 1.35, 7.88),
            (355, 8.04, 8.49, -2.4, 1.35, 7.91),
            (364, 8.06, 8.25, -2.4, 1.35, 7.96),
        ],
        "quai",
    )
    # OSM 964866607, la terrasse est cette fois du côté droit.
    garden = Section(
        [(2837.42, -533.55), (2845.58, -529.54), (2859.04, -517.71), (2900.5, -495.99), (2945.08, -474.72)],
        [
            (12, 6.49, 9.71, 2.34),
            (24, 6.61, 9.71, 3.35),
            (36, 6.82, 9.75, 2.30),
            (48, 7.02, 9.76, 2.24),
            (60, 7.18, 9.77, 2.16),
            (72, 7.43, 9.74, 2.04),
            (84, 7.50, 9.66, 2.22),
            (96, 7.64, 9.32, 2.65),
            (108, 7.79, 8.70, 2.7),
            (118, 7.89, 8.27, 2.7),
        ],
        "jardin",
    )
    # Port du Louvre, OSM 54201721 puis 54201553. Les rampes aux abords
    # des piles et les tronçons à géométrie superposée restent entiers.
    port1 = Section(
        [(3088.68, -347.33), (3152.39, -326.63)],
        [
            (5, 1.99, 8.08, -5.35),
            (17, 1.95, 8.03, -5.05),
            (29, 1.90, 7.98, -4.85),
            (41, 1.88, 7.9, -4.55),
            (53, 1.85, 7.91, -4.35),
            (63, 1.83, 7.89, -4.1),
        ],
        "port",
    )
    port2 = Section(
        [(3209.11, -305.87), (3284.47, -278.29), (3367.91, -250.57)],
        [
            (10, 1.94, 7.79, -3.08),
            (24, 1.93, 7.57, -3.45),
            (48, 1.87, 7.19, -3.48),
            (72, 1.86, 6.84, -3.41),
            (96, 1.86, 6.39, -3.05),
            (108, 1.78, 6.15, -2.95),
            (120, 1.86, 5.99, -2.53),
            (130, 1.82, 5.75, -2.3),
        ],
        "port",
    )
    # La rive de chaussée opposée reste indépendante des niveaux du jardin.
    trench = Section(
        [(2604.49, -612.19), (2782.12, -522.89), (2941.11, -441.63)],
        [
            (206, 7.07, 7.19, 9.3),
            (211, 6.96, 7.26, 9.35),
            (235, 6.10, 7.38, 9.35),
            (247, 5.63, 7.45, 9.35),
            (259, 5.15, 7.58, 9.35),
            (271, 4.60, 7.64, 9.28),
            (295, 3.53, 7.84, 9.12),
            (301, 3.27, 7.87, 9.04),
            (305, 8.00, 7.95, 9.04),
            (309, 8.01, 7.97, 9.04),
        ],
        "tremie",
    )
    port3 = Section(
        [(3391.35, -243.69), (3422.63, -236.14), (3444.66, -231.52), (3459.5, -229.54), (3516.03, -222.04)],
        [
            (4, 1.81, 6.12, -4.35),
            (16, 1.82, 6.11, -3.64),
            (28, 1.82, 6.13, -2.72),
            (34, 1.85, 6.12, -2.46),
            (46, 1.87, 6.23, -2.62),
            (58, 1.84, 6.42, -3.05),
            (64, 1.96, 6.52, -3.14),
            (70, 2.12, 6.62, -3.28),
            (82, 2.15, 6.80, -2.53),
            (88, 2.17, 6.85, -3.12),
            (100, 2.30, 7.01, -3.62),
            (112, 2.26, 7.14, -3.68),
            (120, 2.23, 7.24, -3.6),
        ],
        "port",
    )
    # La rampe piétonne suit un troisième niveau IGN entre les deux quais.
    ramp = Section(
        [(3284.47, -278.29), (3367.91, -250.57)],
        [
            (50.5, 1.82, 5.84, -2.13, 5.79, -5.63),
            (57, 1.87, 6.05, -1.78, 5.34, -5.58),
            (63, 1.86, 6.17, -1.73, 4.69, -5.56),
            (69, 1.88, 6.19, -1.67, 4.06, -5.54),
            (75, 1.79, 6.19, -1.60, 3.46, -5.56),
            (81, 1.85, 6.16, -1.54, 2.81, -5.59),
            (87, 1.82, 6.13, -1.50, 2.16, -5.55),
        ],
        "rampe",
    )
    return west, east, garden, port1, port2, trench, port3, ramp


FINISH = {
    "mur": (21, (167, 156, 137)),
    "socle": (21, (141, 130, 113)),
    "pierre": (21, (201, 191, 170)),
    "dalle": (36, (171, 164, 151)),
    "sable": (5, (194, 179, 147)),
    "pave": (36, (144, 136, 122)),
}


class Surface:
    def __init__(self, strips, patch):
        self.strips = strips
        self.extent = sh.union_all([s.area for s in strips])
        # Détourer les triangles riverains en leur conservant une marge sèche.
        # La pente vers la ligne d'eau ne commence plus au milieu du chemin.
        borders = []
        for i, layer, _, size, bounds, mesh in nearby(ROOT, self.extent.bounds, include_relief=False):
            if layer:
                continue
            _, _, mesh = patch.terrain(i, size, bounds, mesh)
            wet = mesh["p"][:, :, 1].min(1) <= 0.01
            triangles = sh.polygons(mesh["p"][wet, :, ::2].astype(float))
            borders.extend(triangles[sh.dwithin(triangles, self.extent, 0.5)])
        self.bank = sh.union_all(borders).buffer(0.04, join_style="bevel")
        self.extent = self.extent.difference(self.bank)
        lines = sh.union_all([e for s in strips for e in s.edges])
        self.edges = sh.union_all([self.extent.boundary, lines.difference(self.bank)])

    def profile(self, xy, y):
        xy = xy.astype(np.float32).astype(float)
        for s in self.strips:
            use = sh.contains_xy(s.area.buffer(-0.0004), *xy.T)
            y0 = y[use]
            target = s.adjust(xy[use], y0)
            if s.kind == "port" and not self.bank.is_empty:
                dist = sh.distance(self.bank, sh.points(xy[use]))
                target = y0 + (target - y0) * np.clip((dist - 0.001) / 0.32, 0, 1)
            y[use] = target
        return y

    def label(self, xy, mesh):
        for s in self.strips:
            idx = np.flatnonzero(sh.contains_xy(s.area.difference(self.bank), *xy.mean(1).T))
            uv = s.local(xy[idx])
            u, v = uv.mean(1).T
            lines, _, colors = s.profile(u)
            for a, b, color in zip(lines, lines[1:], colors):
                if not color:
                    continue
                use = (a <= v) & (v < b)
                k = idx[use]
                mesh["id"][k], mesh["rgb"][k] = FINISH[color]
                mesh["tag"][k] = 0
                mesh["uv"][k] = uv[use]
                if color in ("mur", "socle"):
                    mesh["uv"][k, :, 1] = mesh["p"][k, :, 1]


def parapet(s, spans, trench=False):
    """Lisses et montants sur les trois tronçons OSM ou au bord de la trémie."""
    g = Mesh(np.asarray)
    for start, end, va, vb in spans:

        def at(u, h):
            v = s.at(u, 4) - 0.093 if trench else np.interp(u, [start, end], [va, vb])
            return (*s.to_world(u, v), s.at(u, 1) + h)

        u = np.linspace(start, end, int(np.ceil((end - start) / 2.0)) + 1)
        for x in u:
            g.beam(at(x, -0.12), at(x, 1.0), 0.067, IRON, FAR)
        for a, b in zip(u, u[1:]):
            g.beam(at(a, 1.0), at(b, 1.0), 0.089, IRON, FAR, ends=a == start or b == end)
            g.beam(at(a, 0.63), at(b, 0.63), 0.044, IRON, FAR)
            g.beam(at(a, 0.18), at(b, 0.18), 0.044, IRON, CLOSE)
            if trench:
                for x in np.linspace(a, b, 11)[1:-1]:
                    g.beam(at(x, 0.18), at(x, 1.0), 0.023, IRON, CLOSE)
            else:
                g.beam(at(a, 0.18), at(b, 0.63), 0.032, IRON, CLOSE)
                g.beam(at(b, 0.18), at(a, 0.63), 0.032, IRON, CLOSE)
    return g


def build(out):
    files = (ROOT.parent.parent / "src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0]
    names = re.findall(r'"([a-z]+\.ikh)"', files)
    patch = Overlay(ROOT, names[: names.index("templecour.ikh") + 1])
    if patch.base != 53672:
        raise ValueError(f"Vérifier la base du chantier {patch.base}")
    strips = sections()
    plan = Surface(strips, patch)
    recut(ROOT, patch, plan, np.asarray, np.asarray, "Tuileries", materials=(5, 20))

    def wet(m):
        return m[m["p"][:, :, 1].min(1) <= 0.01].tobytes()

    for i, layer, _, size, bounds, old in nearby(ROOT, plan.extent.bounds, include_relief=False):
        if layer or i not in patch.records:
            continue
        _, bounds, old = patch.terrain(i, size, bounds, old)
        _, _, info, data = patch.records[i]
        m = np.frombuffer(zlib.decompress(data), dtype=VERTEX).reshape(-1, 3)
        box = struct.unpack("<4I6f", info)[4:]
        axes = [0, 1, 2, 3, 5] + ([4] if i in patch.ground and bounds[1] <= 0.01 else [])
        if wet(m) != wet(old) or any(box[j] != bounds[j] for j in axes):
            raise ValueError(f"Emprise ou lit de la Seine altéré en {i}")
        print(i, len(old), len(m))
    # OSM 1319135688-90. Deux interruptions de 2,28 m et 3,17 m.
    patch.add(
        parapet(
            strips[0], [(5.1, 140.90, 1.28, 0.89), (143.18, 230.29, 0.85, 0.91), (233.46, 249.64, 0.89, 0.85)]
        )
    )
    patch.add(parapet(strips[1], [(211, 305, 0, 0)], trench=True))
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
