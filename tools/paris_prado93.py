"""Passage du Prado. Calque IKH après garesnouveau, relevé dans docs/v93/prado.md."""

import argparse
import hashlib
import re
from copy import copy
from itertools import pairwise
from math import cos, dist, pi, sin, tan
from pathlib import Path

import numpy as np
import shapely as sh
from paris_boulevards import Flashing, cut
from paris_boulevards_boutiques import Front, _bay
from paris_boulevards_detail import place
from paris_boulevards_haut import _roof
from paris_brady import Aisle, Walk
from paris_galeries import trim
from paris_guichets_sol import recut
from paris_halles import ROOT, VERTEX, Overlay, nearby
from paris_halles_mesh import CLOSE, FAR, GLASS, IRON, LIME, STONE, TRIM, Mesh
from paris_industrial import CLEAR, disc
from paris_montorgueil_marche import _letters
from paris_seuils_prado93 import AXIS

ORIGINAL = {
    14234: "c99d347e7ea19d5f362c2d4e9b8f8f56d287e042c3a940f076bcb3c377bd557c",
    14235: "53dcff0583e43d7f74b415f5d8f7603707fecc9a0d681cf5e590b1c4e230ee3a",
    15573: "6f80f2b24bc1358e61b1db4e4c3b72d6f8fc27b8c5b5cd8b5980035338a97f2c",
    9708: "3325105f585ebfe785d5aa588edb98dfe89a20a5b1aa1b9bf88294d5a210eb54",
    11870: "a08a338ebd536bb2e4fdf858aab98e9b8bcf0b75465badea6b2f8db6508b4d66",
    9707: "260d6663aa8eda0afeebcbb47e00e800288e9ccd0682d13790f4ef10013dc564",
    11869: "3a8507ab8d5ceb0ba92c08168937bde824f30075746975584854b92883a3c6d3",
}
R = 4.80
W = R * tan(pi / 8)
L = dist(*AXIS[:2])
K = dist(*AXIS[1:])
# Le polygone et les deux bras se partagent exactement le même côté.
NORMALS = np.array([(cos(i * pi / 4), sin(i * pi / 4)) for i in range(8)])
PEARL = (0, (231, 220, 200))
BLUE = (32, (47, 76, 105))
RUBY = (32, (184, 40, 56))
JADE = (32, (63, 152, 108))
SKY = (32, (98, 167, 193))
HONEY = (32, (212, 145, 39))
BULB = (14, (246, 232, 199))


def aisles():
    south = Aisle(
        *AXIS[:2],
        -3.50,
        L - R,
        W,
        ([-3.50, 0.94, 34, 44, L - R], [9.13, 9.30, 9.23, 9.10, 8.95]),
        {0: (0.943, -0.028)},
    )
    west = Aisle(
        *AXIS[1:],
        R,
        K + 3.1,
        W,
        ([R, 14, 28, 44, 63.56, K + 3.1], [8.95, 8.83, 8.66, 8.50, 8.16, 8.10]),
        {1: (63.559, 0.006)},
    )
    # Station, égout, faîtage et nombre de travées. Une imposte ferme le
    # ressaut entre l'arrière du 18-20 et la plus haute des verrières.
    south.roofs = ((10.84, 18.83, 13.61, 14.55, 2), (18.83, L - R, 15.30, 16.40, 8))
    west.roofs = ((R, 53.35, 12.84, 13.84, 12),)
    return south, west


def octagon(m, f, height, extra, lining=None):
    rel = f.frame.local(m["p"][:, :, ::2]) - [L, 0]
    fields = np.moveaxis((R + extra) - rel @ NORMALS.T, -1, 0)
    if height is not None:
        fields = np.concatenate((fields, [height - m["p"][:, :, 1]]))
    keys = np.flatnonzero(np.all(np.max(fields, axis=2) >= 0, axis=0))
    if not len(keys):
        return m
    parts = [
        piece for k in keys for piece in trim(m[k], [d[k] for d in fields], lining)
    ]
    return np.concatenate([np.delete(m, keys, axis=0), np.array(parts, dtype=VERTEX)])


def open_walls(patch, arcs):
    zinc = Flashing(np.asarray)
    for i, layer, detail, size, _, m in nearby(ROOT, (4636, -1460, 4714, -1374)):
        if i not in ORIGINAL:
            continue
        if hashlib.sha256(m).hexdigest() != ORIGINAL[i]:
            raise ValueError(f"Vérifier le bloc {i}")
        if layer == 2:
            # Couper uniquement le morceau de store recouvrant les piédroits.
            result = (
                cut(m, arcs[0], -2, 1.4, 2.44, 13.45)
                if i in (9708, 11870)
                else cut(m, arcs[1], 63.2, 65.6, 2.44, 12.21)
            )
        else:
            result = octagon(m, arcs[0], None, 0, (zinc, 12.84))
            result = octagon(result, arcs[0], 12.39, 0.51)
            for k, f in enumerate(arcs):
                for a, b, y, _, _ in f.roofs:
                    result = cut(result, f, a, b, W, None, (zinc, y))
                a, b = (R, 63.89) if k else (0.66, L - R)
                result = cut(result, f, a, b, W + 0.04, 12.37 if k else 13.42)
                result = cut(
                    result, f, a + 0.07, b - 0.07, W + 0.51, 12.37 if k else 13.02
                )
        patch.replace(i, len(m), size, layer, detail, result)
    if patch.records.keys() != ORIGINAL.keys():
        raise ValueError("Empreinte du Prado incomplète")
    patch.add(zinc)


class Pavement(Walk):
    def __init__(self, arcs):
        self.arcs = arcs
        rotunda = sh.Polygon(
            arcs[0].frame.world(
                [[L, 0] + R * d + W * np.roll(d, 1) * [-1, 1] for d in NORMALS]
            )
        )
        edges = [rotunda.boundary]
        for f in arcs:
            a, b, w = f.start, f.end, W + 0.04
            f.walk = sh.Polygon(f.frame.world([(a, -w), (a, w), (b, w), (b, -w)]))
            edges.append(f.walk.boundary)
            for t in np.unique(np.r_[f.stations[0], np.arange(a + 0.9, b, 4)]):
                if a < t < b:
                    edges.append(sh.LineString(f.frame.world([(t, -w), (t, w)])))
            for v in (-1.68, -1.56, 1.56, 1.68):
                edges.append(sh.LineString(f.frame.world([(a, v), (b, v)])))
        self.walk = sh.union_all([rotunda, *[f.walk for f in arcs]])
        self.extent = self.walk.buffer(0.95, join_style="mitre")
        self.edges = sh.union_all([*edges, self.extent.boundary])

    def label(self, coords, mesh):
        sel = sh.contains_xy(self.walk, *coords.mean(1).T)
        uv = self.arcs[0].frame.local(coords[sel])
        west = sh.contains_xy(self.arcs[1].walk, *coords[sel].mean(1).T)
        uv[west] = self.arcs[1].frame.local(coords[sel][west])
        u, v = uv.mean(1).T
        edge = (abs(v) > 1.56) & (abs(v) < 1.68) & np.where(west, u > R, u < L - R)
        mesh["id"][sel] = 36
        mesh["tag"][sel] = 0
        mesh["uv"][sel] = uv
        mesh["rgb"][sel] = np.where(edge[:, None], (125, 115, 106), (210, 201, 181))[
            :, None, :
        ]


def portal(g, f, end, h):
    origin, slope = f.fronts[end]
    sign = 2 * end - 1
    gate = Mesh(np.asarray)
    for s in (-1, 1):
        v = s * (W + 0.184)
        gate.box(-0.11, v - 0.207, 0.185, v + 0.207, -0.15, h + 0.21, STONE)
        gate.box(-0.09, v - 0.227, 0.23, v + 0.227, -0.06, 0.53, IRON)
        gate.box(-0.05, v - 0.239, 0.211, v + 0.239, h - 0.12, h + 0.06, LIME)
        for t in np.arange(0.10, 1.26, 0.105):
            gate.beam(
                (-t, s * (W - 0.11), 0.04),
                (-t, s * (W - 0.11), h - 0.05),
                0.036,
                IRON,
                CLOSE,
            )
        for y in (0.16, 0.97, 2.57, h - 0.11):
            gate.beam(
                (-0.09, s * (W - 0.11), y), (-1.32, s * (W - 0.11), y), 0.067, IRON, FAR
            )
    gate.box(-0.17, -W - 0.44, 0.237, W + 0.44, h - 0.06, h + 0.61, BLUE, bottom=True)
    gate.box(-0.12, -W - 0.47, 0.29, W + 0.47, h + 0.59, h + 0.69, IRON, bottom=True)
    _letters(gate, "PASSAGE DU PRADO", 0.246, 0, h + 0.269, 4.35, 0.065, CLOSE, PEARL)
    for v in (-0.39, 0.39):
        gate.beam((0.13, v, h - 0.02), (0.13, v, h - 0.35), 0.034, IRON, CLOSE)
    gate.box(0.08, -0.52, 0.17, 0.52, h - 0.456, h - 0.14, BLUE, bottom=True)
    _letters(
        gate, "12" if end else "18-20", 0.178, 0, h - 0.30, 0.93, 0.039, CLOSE, PEARL
    )

    def orient(p):
        p[:, :, 1] *= sign
        p[:, :, 0] = origin + p[:, :, 1] * slope + sign * p[:, :, 0]

    place(g, gate, orient)


def truss(g, u, y):
    # Deux consoles à ressauts et une couronne octogonale ajourée, selon
    # les motifs peints de la galerie. Les couleurs varient par registre.
    for s in (-1, 1):

        def p(v, h, s=s):
            return u, s * v, y + h

        for sign in (-1, 1):
            points = (
                [p(0.03, 0.93), p(0.74, 0.57), p(W, 0.33)]
                if sign > 0
                else [p(0, -0.22), p(0.76, 0.12), p(W, 0.03)]
            )
            g.strips(points, 0.088, JADE if sign > 0 else HONEY, FAR, depth=0.121)
        for j in range(3):
            v = 0.74 + 0.152 * (j - 1)
            g.beam(
                p(v, 0.07), p(v + 0.065 * (j - 1), 0.68 - 0.054 * j), 0.137, RUBY, CLOSE
            )
        g.beam(p(0.481, 0.557), p(1.0, 0.557), 0.144, SKY, FAR)
        g.beam(p(0.559, 0.143), p(0.945, 0.143), 0.158, RUBY, FAR)
        g.beam(p(1.1, 0.307), p(W, 0.19), 0.068, SKY, CLOSE)
    g.beam((u, 0, y + 0.61), (u, 0, y + 0.97), 0.178, JADE, FAR)
    g.beam((u, -0.28, y + 0.694), (u, 0.28, y + 0.694), 0.124, RUBY, FAR)
    g.beam((u, -0.22, y - 0.212), (u, 0.22, y - 0.212), 0.147, HONEY, FAR)
    g.box(
        u - 0.089,
        -0.152,
        u + 0.089,
        0.152,
        y - 0.31,
        y - 0.24,
        BULB,
        CLOSE,
        bottom=True,
    )


# Les quatre titres localisés suivent les commerces du relevé. Les autres
# intitulés désignent le contenu de la vitrine, sans enseigne inventée.
SHOPS = {
    (0, -1): {9: ("LE FILAO", "cafe")},
    (0, 1): {6: ("ANGA", "cafe")},
    (1, -1): {7: ("PRADOWASH", "laundry")},
    (1, 1): {1: ("L’ÎLE AUX CERFS", "cafe")},
}
DISPLAY = (
    ("COIFFURE", "mirrors"),
    ("", "cloth"),
    ("", "pots"),
    ("RETOUCHES", "cloth"),
    ("", "art"),
    ("", "mirrors"),
    ("CAFÉ", "cafe"),
    ("", "cakes"),
)


def laundry(g, half):
    # Le hublot et son cerclage restent derrière une seule vitre. L'alignement
    # des trois colonnes laisse la porte à droite dans le sens de lecture.
    g.wall((-0.444, -half), (-0.444, half), 0, 3.32, PEARL)
    g.wall((0, -half), (0, half), 0.07, 2.7, CLEAR)
    g.box(-0.443, -half, 0.048, half, -0.05, 0.14, BLUE)
    g.box(-0.443, -half, 0.048, half, 2.61, 3.35, BLUE, bottom=True)
    _letters(g, "PRADOWASH", 0.058, 0, 2.97, 3.38, 0.071, CLOSE, PEARL)
    for z in (-half + 0.05, -half + 1.01, half - 0.05):
        g.box(-0.441, z - 0.044, 0.06, z + 0.044, 0.1, 2.67, SKY)
    g.box(0.05, -half + 0.83, 0.086, -half + 0.865, 0.91, 1.52, IRON, CLOSE)
    for z in (-0.48, 0.5, 1.48):
        for y in (0.22, 1.31):
            g.box(-0.439, z - 0.465, -0.11, z + 0.465, y, y + 1.061, PEARL)
            g.box(-0.123, z - 0.43, -0.095, z + 0.43, y + 0.849, y + 1.015, SKY, CLOSE)
            g.box(-0.098, z + 0.12, -0.08, z + 0.39, y + 0.884, y + 0.981, IRON, TRIM)
            for x, r, mat in (
                (-0.103, 0.376, IRON),
                (-0.087, 0.325, SKY),
                (-0.068, 0.27, GLASS),
            ):
                disc(g, (x, z, y + 0.426), (1, 0, 0), r, mat, CLOSE, 14)


def gallery(f, end):
    g = Mesh(np.asarray)
    h = 3.93 if end else 4.00
    portal(g, f, end, h)
    sill = f.fronts[end][0]
    a, b = (53.35, sill + 0.04) if end else (sill - 0.04, 10.84)
    g.quad((a, -W, h), (b, -W, h), (b, W, h), (a, W, h), PEARL)
    for t in np.linspace(a, b, 6)[1:-1]:
        g.beam((t, -W, h - 0.065), (t, W, h - 0.065), 0.112, BLUE, FAR)
        g.box(
            t - 0.12,
            -0.46,
            t + 0.12,
            0.46,
            h - 0.18,
            h - 0.107,
            BULB,
            CLOSE,
            bottom=True,
        )
    for s in (-1, 1):
        g.wall((a, W * s), (b, W * s), -0.12, h, LIME)
        g.wall((a, (W - 0.024) * s), (b, (W - 0.024) * s), -0.09, 0.52, STONE)
        for t in np.linspace(a, b, 7)[1:-1]:
            g.beam((t, W * s, 0), (t, W * s, h), 0.13, STONE, FAR)
    # Frontons. Le décalage intérieur évite les joues de toiture des
    # blocs d'origine au-dessus de chaque linteau.
    for a, b, eave, ridge, n in f.roofs:
        span = copy(f)
        span.glass = a, b
        grid = np.linspace(a, b, n + 1)
        _roof(g, span, [(-W, eave), (0, ridge), (W, eave)], grid)
        for t in grid[1:-1]:
            truss(g, t, eave - f.floor(t))
        for t, d in [(a, 1), (b, -1)]:
            if t == 18.83 and d < 0:
                continue
            u = t + 0.022 * d
            for s in (-1, 1):
                low, mid = (
                    (h, h) if t in (10.84, 53.35) else (12.84 - 8.95, 12.84 - 8.95)
                )
                if t == 18.83:
                    low, mid = 13.61 - f.floor(u), 14.55 - f.floor(u)
                g.quad(
                    (u, W * s, low),
                    (u, 0, mid),
                    (u, 0, ridge - f.floor(u)),
                    (u, W * s, eave - f.floor(u)),
                    PEARL,
                )
            g.beam((u, -W, low), (u, W, low), 0.113, IRON, FAR)
        for side in (-1, 1):
            v = W * side
            for i, (l, r) in enumerate(pairwise(grid)):
                j = i + (2 if a == 18.83 else 0)
                name, kind = SHOPS[end, side].get(
                    j, DISPLAY[(j + 3 * side + end) % len(DISPLAY)]
                )
                bay = Front(g, (l + r) * 0.5, side, W)
                if kind == "laundry":
                    laundry(bay, (r - l) * 0.5)
                else:
                    paint = "verdeau" if (j + 2 * side + end) % 5 < 2 else "prado"
                    _bay(bay, (r - l) * 0.5, name, kind, j + side, paint)
                g.quad(
                    (l, v, 3.32),
                    (r, v, 3.32),
                    (r, v, eave - f.floor(r)),
                    (l, v, eave - f.floor(l)),
                    PEARL,
                )
                bay.box(
                    0.043,
                    -(r - l) / 2,
                    0.149,
                    (r - l) / 2,
                    3.33,
                    3.455,
                    STONE,
                    CLOSE,
                    bottom=True,
                )
                if eave > 15:
                    bay.wall((0.042, -0.58), (0.042, 0.58), 3.81, 5.51, GLASS)
                    for z in (-0.59, 0, 0.59):
                        bay.beam((0.068, z, 3.77), (0.068, z, 5.54), 0.069, PEARL, FAR)
                    for y in (3.81, 4.99, 5.51):
                        bay.beam((0.068, -0.61, y), (0.068, 0.61, y), 0.077, PEARL, FAR)
                    bay.box(
                        0.016, -0.69, 0.234, 0.69, 3.72, 3.81, STONE, FAR, bottom=True
                    )
    return f.mesh(g)


def rotunda(f):
    g = Mesh(f.frame.world)
    for i, d in enumerate(NORMALS):
        tangent = np.roll(d, 1) * [-1, 1]

        def p(v, h, scale=1, d=d, tangent=tangent):
            return (*([L, 0] + scale * (d * R + v * tangent)), 8.95 + h)

        # Huit pans, quatre chevrons intermédiaires par pan et lanterneau.
        g.quad(p(-W, 3.89), p(W, 3.89), p(W, 5.98, 0.197), p(-W, 5.98, 0.197), CLEAR)
        g.quad(
            p(-W, 5.98, 0.197),
            p(W, 5.98, 0.197),
            p(W, 6.23, 0.197),
            p(-W, 6.23, 0.197),
            CLEAR,
        )
        g.tri(p(-W, 6.23, 0.197), p(W, 6.23, 0.197), (L, 0, 15.46), CLEAR)
        for v in np.linspace(-W, W, 6)[:-1]:
            g.beam(
                p(v, 3.89), p(v, 5.98, 0.197), 0.076 if v == -W else 0.041, IRON, FAR
            )
        g.beam(p(-W, 5.98, 0.197), p(-W, 6.23, 0.197), 0.082, IRON, FAR)
        g.beam(p(-W, 6.23, 0.197), (L, 0, 15.46), 0.065, IRON, FAR)
        for scale, h in ((1, 3.89), (0.197, 5.98), (0.197, 6.23)):
            g.beam(p(-W, h, scale), p(W, h, scale), 0.101, IRON, FAR)
        # Couronne suspendue et étoile intérieure. La dernière traverse
        # reste au-dessus du volume de vol dans les deux sens.
        g.beam(p(-W, 4.1, 0.382), p(-W, 5.42, 0.382), 0.046, IRON, FAR)
        g.beam(
            p(-W, 4.1, 0.382),
            p(W, 4.1, 0.382),
            0.115,
            (JADE, SKY, RUBY, HONEY)[i % 4],
            FAR,
            depth=0.194,
        )
        g.beam(p(-W, 4.1, 0.382), p(0, 4.46, 0.14), 0.101, JADE, CLOSE)
        g.beam(p(W, 4.1, 0.382), p(0, 4.46, 0.14), 0.101, JADE, CLOSE)
        g.beam(p(0, 4.46, 0.14), (L, 0, 13.43), 0.083, IRON, CLOSE)
        g.beam(p(-0.27, 4, 0.382), p(0.27, 4, 0.382), 0.121, BULB, CLOSE)
        if i in (4, 6):
            continue
        shop = Mesh(np.asarray)
        name, kind = {
            0: ("HÔTEL", "mirrors"),
            2: ("COIFFURE", "mirrors"),
            7: ("TRAITEUR", "cafe"),
        }.get(i, DISPLAY[i])
        _bay(shop, W, name, kind, i, "verdeau")
        shop.wall((0, -W), (0, W), 3.32, 3.89, LIME)
        shop.box(0.03, -W, 0.21, W, 3.37, 3.49, STONE, FAR, bottom=True)

        def orient(a, d=d, tangent=tangent):
            a[:, :, :2] = [L, 0] + (R - a[:, :, 0:1]) * d - a[:, :, 1:2] * tangent
            a[:, :, 2] += 8.95

        place(g, shop, orient)
    return g


def build(out):
    spec = Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0]
    names = re.findall(r'"([a-z]+\.ikh)"', spec)
    patch = Overlay(ROOT, names[: names.index("garesnouveau.ikh") + 1])
    arcs = aisles()
    open_walls(patch, arcs)
    recut(
        ROOT, patch, Pavement(arcs), np.asarray, np.asarray, "Prado", materials=(5, 36)
    )
    for k, f in enumerate(arcs):
        patch.add(gallery(f, k), limit=2440)
    patch.add(rotunda(arcs[0]), limit=2400)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    build(cli.parse_args().out)
