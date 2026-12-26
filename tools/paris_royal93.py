"""Palais-Royal, raccords transversaux sur les galeries de courroyale.ikh."""

import zlib

import numpy as np
import shapely as sh
from paris_alsace import stepped
from paris_boulevards import cut
from paris_boulevards_detail import place
from paris_brady import Aisle
from paris_guichets_sol import recut
from paris_halles import ROOT, VERTEX, encode
from paris_halles_mesh import CLOSE, FAR, GLASS, GOLD, IRON, LIME, STONE, WARM, Mesh
from paris_montorgueil_marche import _letters
from paris_royal import shaft
from paris_royal89 import lantern


class Stair:
    def __init__(self, f, limits, marks, levels):
        self.marks = marks
        self.levels = levels
        a, b, w = limits
        self.walk = sh.box(a, -w, b, w)
        self.extent = self.walk.buffer(0.97, join_style="mitre")
        cuts = [self.walk.boundary, self.extent.boundary]
        for x in [*marks, *list(marks[:-1] + 0.008), *levels[0]]:
            if a < x < b:
                cuts.append(sh.LineString([(x, -w), (x, w)]))
        for v in [-w + 0.13, -w + 0.21, w - 0.13, w - 0.21]:
            cuts.append(sh.LineString([(a, v), (b, v)]))
        self.edges = sh.union_all(cuts)
        self.w = w

    def profile(self, c, base):
        d = sh.distance(self.walk, sh.points(c))
        u = c[:, 0]
        y = np.interp(u, *self.levels[:2])
        y += stepped(u, self.marks) * self.levels[2]
        return base + (y - base) * np.clip(1 - d / 0.97, 0, 1)

    def label(self, c, m):
        u, v = c.mean(1).T
        sel = sh.contains_xy(self.walk, u, v)
        border = (abs(v) > self.w - 0.21) & (abs(v) < self.w - 0.13)
        step = (u >= self.marks[0]) & (u <= self.marks[-1])
        m["id"][sel] = 36
        m["tag"][sel] = 0
        m["uv"][sel] = c[sel]
        m["rgb"][sel] = (196, 186, 166)
        m["rgb"][sel & border] = (107, 97, 82)
        m["rgb"][sel & step] = (
            (122, 122, 116) if len(self.marks) == 12 else (174, 162, 143)
        )
        m["rgb"][sel & step & (np.ptp(c[:, :, 0], axis=1) < 0.009)] = (87, 81, 73)


def title(g, x, d, h, w, label):
    board = Mesh(lambda p: p)
    board.box(-0.07, -w, 0.13, w, h - 0.04, h + 0.46, STONE, bottom=True)
    board.box(-0.08, -w - 0.13, 0.19, w + 0.13, h + 0.43, h + 0.56, LIME, bottom=True)
    board.wall(
        (0.154, -w + 0.08), (0.154, w - 0.08), h + 0.024, h + 0.388, (0, (31, 56, 63))
    )
    _letters(board, label, 0.166, 0, h + 0.207, 2 * w - 0.33, 0.052, CLOSE, GOLD)

    def turn(p):
        p[:, :, 0] = x + d * p[:, :, 0]
        p[:, :, 1] *= d

    place(g, board, turn)


def recoupe(patch, i, f, *args):
    if i in patch.structures:
        if patch.structures[i][0].name != "courroyale.ikh":
            raise ValueError(i)
        patch.rebuild_structure(i, cut(patch.building(i), f, *args))
    else:
        path, off, n, size, _, lod = patch.accessories[i]
        if path.name != "courroyale.ikh":
            raise ValueError(i)
        with path.open("rb") as fp:
            fp.seek(off)
            m = np.frombuffer(zlib.decompress(fp.read(size)), VERTEX).reshape(n, 3)
        patch.records[i] = (n, size, *encode(258, lod, cut(m, f, *args)))


def stairs(patch, potier):
    if potier:
        a, b = (3440.98, -884.34), (3446.58, -882.38)
        start, end, w = -7.73, 10.07, 1.12
        marks = np.linspace(6.23, 9.98, 12)
        levels = ([-8, -0.25, 5.9, 10.1], [8.7, 8.99, 9.12, 9.12], -1.96)
        spans = ((start, 0.396, 12.41), (6.21, end, 12.28))
        name = "PASSAGE POTIER"
    else:
        a, b = (3577.94, -1000.33), (3578.71, -1002.53)
        start, end, w = -17.6, -2.05, 1.24
        marks = np.linspace(-1.36, 0.41, 7)
        levels = ([-17, -2.1, 0.47, 1.63], [7.16, 7.16, 7.16, 7.19], 1.0)
        spans = ((start, end, 11.38),)
        name = "PASSAGE DU PERRON"
    f = Aisle(a, b, start, end, w, (), {})
    plan = Stair(f, (start - 0.38, 10.49 if potier else 1.68, w + 0.05), marks, levels)
    recut(ROOT, patch, plan, f.frame.local, f.frame.world, name, materials=(5, 36))
    if potier:
        recoupe(patch, 13955, f, start - 0.12, end + 0.13, w + 0.025, 12.45)
    else:
        for i in (13985, 53607, 53616, 53626):
            recoupe(patch, i, f, start - 0.58, end + 0.14, w + 0.025, 11.49)
    g = Mesh(f.frame.world)
    for left, right, h in spans:
        g.box(left, -w - 0.04, right, w + 0.04, h, h + 0.21, LIME, bottom=True)
        for v in (-w, w):
            g.wall((left, v), (right, v), 6.94, h, STONE)
            g.beam((left, v, h - 0.23), (right, v, h - 0.23), 0.152, LIME, FAR)
            for x in np.linspace(
                left + 0.03, right - 0.03, round((right - left) / 3) + 1
            ):
                g.box(x - 0.102, v - 0.087, x + 0.102, v + 0.087, 7.03, h, WARM)
        for u in np.linspace(
            left + 0.9, right - 0.9, max(1, round((right - left) / 3))
        ):
            g.box(
                u - 0.29, -0.16, u + 0.29, 0.16, h - 0.095, h + 0.028, IRON, bottom=True
            )
            g.box(
                u - 0.26,
                -0.13,
                u + 0.26,
                0.13,
                h - 0.12,
                h - 0.089,
                (14, (235, 218, 168)),
                bottom=True,
            )
    if potier:
        # The return of the courtyard is oblique. Retain the open sky.
        g.wall((0.36, -w), (6.23, -w), 7.04, 15.38, LIME)
        for x in (1.42, 3.3, 5.19):
            g.wall((x - 0.51, -w + 0.026), (x + 0.51, -w + 0.026), 9.78, 11.96, GLASS)
            g.beam((x, -w + 0.06, 9.78), (x, -w + 0.06, 11.96), 0.072, IRON)
            g.box(x - 0.62, -w, x + 0.62, -w + 0.16, 9.69, 9.79, STONE)
        title(g, start, -1, 12.41, w + 0.17, name)
        title(g, end, 1, 11.82, w + 0.16, name)
    else:
        title(g, start, -1, 11.38, w + 0.12, name)
        title(g, end, 1, 11.38, w + 0.12, name)
    low, high = (9.12, 7.16) if potier else (7.16, 8.16)
    for v in (-w + 0.147, w - 0.147):
        for t in (0, 0.5, 1):
            u = marks[0] + t * (marks[-1] - marks[0])
            y = low + t * (high - low)
            g.beam((u, v, y - 0.23), (u, v, y + 0.92), 0.044, IRON, FAR)
        g.beam((marks[0], v, low + 0.92), (marks[-1], v, high + 0.92), 0.061, IRON, FAR)
    patch.add(g)


def colonnades(patch):
    # The two original lateral walls of Chartres closed the east-west
    # crossing. Retain the square terminal piers at the street end.
    f = Aisle((3418.18, -693.15), (3428.79, -689.61), 0, 11, 1.4, (), {})
    recoupe(patch, 49579, f, -2.53, 2.4, 1.17, 11.58)
    g = Mesh(f.frame.world)
    for x in (-1.88, 1.56):
        g.box(x - 0.25, -1.29, x + 0.25, 1.29, 11.52, 11.75, LIME, bottom=True)
        for v in (-1.24, 1.24):
            g.box(x - 0.2, v - 0.13, x + 0.2, v + 0.13, 7.09, 11.58, STONE)
    for a, b in [(-8.97, -2.31), (2.14, 10.01)]:
        g.box(a, -1.83, b, 1.82, 12.61, 12.82, STONE, bottom=True)
        for x in np.linspace(a + 0.42, b - 0.42, 3):
            shaft(g, x, 1.69, 7.15, 12.62)
        lantern(g, (a + b) * 0.5, 0)
    patch.add(g)
    f = Aisle((3384.86, -746.45), (3371.36, -708.83), 0, 40, 1.51, (), {})
    recoupe(patch, 15108, f, -0.61, 0.62, 1.535, 12.75)
    g = Mesh(f.frame.world)
    title(g, -0.095, -1, 12.56, 1.83, "THÉÂTRE FRANÇAIS")
    g.box(-0.1, -1.91, 39.6, 1.75, 12.62, 12.92, STONE, bottom=True)
    for i, x in enumerate(np.linspace(0.24, 39.36, 13)):
        shaft(g, x, 1.71, 7.13, 12.62)
        if i % 2:
            lantern(g, x, 0)
        if i < 12:
            g.wall((x + 0.48, -1.74), (x + 2.78, -1.74), 7.88, 11.42, GLASS)
            for v in (0.48, 1.63, 2.78):
                g.beam((x + v, -1.67, 7.83), (x + v, -1.67, 11.45), 0.096, IRON)
            g.box(x + 0.32, -1.88, x + 2.94, -1.51, 7.75, 7.91, LIME)
    patch.add(g)


def build(patch):
    for potier in (True, False):
        stairs(patch, potier)
    colonnades(patch)


class Bouloi:
    """Replace the two abnormally low ground returns on the pedestrian axis."""

    def __init__(self):
        self.walk = sh.box(6, -2.36, 51, 2.36)
        self.extent = self.walk.buffer(1.35, join_style="mitre")
        cuts = [self.walk.boundary, self.extent.boundary]
        for x in np.arange(7, 51, 2):
            cuts.append(sh.LineString([(x, -2.36), (x, 2.36)]))
        for v in (-1.88, -1.69, 1.69, 1.88):
            cuts.append(sh.LineString([(6, v), (51, v)]))
        self.edges = sh.union_all(cuts)

    def profile(self, c, base):
        d = sh.distance(self.walk, sh.points(c))
        y = np.interp(
            c[:, 0],
            [6, 15, 25, 30, 35, 45, 51],
            [8.30, 8.41, 8.45, 8.52, 8.58, 8.71, 8.77],
        )
        return base + (y - base) * np.clip(1 - d / 1.35, 0, 1)

    def label(self, c, m):
        u, v = c.mean(1).T
        sel = sh.contains_xy(self.walk, u, v)
        m["id"][sel] = 36
        m["tag"][sel] = 0
        m["uv"][sel] = c[sel]
        m["rgb"][sel] = (178, 169, 153)
        m["rgb"][sel & (abs(v) > 1.69) & (abs(v) < 1.88)] = (115, 107, 99)
