"""Galerie de l'Évolution, glasshouses and the long Jardin des Plantes parterre."""

from itertools import pairwise
import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles import nearby
from paris_halles_mesh import FAR, MID, CLOSE, WARM, STONE, LIME, LAWN
from paris_campus import perimeter, plans
from paris_rives import Square
from paris_ordres import LEAD, SKY, RIB, PANE, longroof, drum, tympanum, panel_door
from paris_paroisses import course, bays
from paris_montmartre import lettering
from paris_quais import glass_grid, STEEL, TEAL, GIRDER, PANEL

SAND = (36, (208, 193, 166))
TURF = (31, (92, 131, 62), 22)
ZINC = (4, (72, 90, 109))
PETALS = [
    (0, c)
    for c in ((166, 52, 71), (235, 184, 78), (221, 113, 144), (230, 213, 181), (149, 99, 167))
]
LEAF = (0, (70, 111, 55))


class Parterre(Square):
    """Shared mesh perimeter. Split each side at every internal subdivision."""

    def setup(self, site, xx, zz):
        self.frame = Frame(*site["frame"])
        self.local, self.world = self.frame.local, self.frame.world
        self.rim = {}
        self.levels = site["controls"]
        self.xx = xx
        self.zz = zz
        self.inside = sh.Polygon(
            [(a, zz[0]) for a in xx]
            + [(xx[-1], t) for t in zz[1:]]
            + [(a, zz[-1]) for a in xx[-2::-1]]
            + [(xx[0], t) for t in zz[-2:0:-1]]
        )
        self.cutout = sh.transform(self.inside.buffer(1.13, join_style="mitre"), self.world)

    def plant(self, source, patch):
        for i, layer, detail, size, box, mesh in nearby(source, self.cutout.bounds):
            if layer != 3:
                continue
            u, v = self.local(mesh[:, ::2][:, :2]).T
            keep = sh.contains_xy(self.inside, u, v)
            if not keep.any():
                continue
            new = mesh.copy()
            for j in np.flatnonzero(keep):
                new[j, 1] = self.height(u[j], v[j]) - 0.10
            patch.replace(i, len(mesh), size, layer, detail, new)


class Forecourt(Parterre):
    """Reconnect the measured slopes without the roof points at the entrances."""

    ground_ids = (5, 20)

    def __init__(self, site, key):
        self.key = key
        if key == "hall":
            self.setup(
                site,
                (33.2, 38.41, 47.91, 61.33, 80.34),
                (-36.27, -31.92, -18.48, 5.87, 32.96, 45.12, 49.57),
            )
        elif key == "serres":
            self.setup(
                site,
                (36.34, 67.31, 85.26, 102.44, 123.91, 151.53, 182.27),
                (-63.13, -59.13, -55.42, -50.21, -41.41),
            )
        else:
            self.setup(
                site,
                (-89.11, -82.76, -46.58, -16.37, 20.05, 27.23),
                (81.23, 88.62, 111.61, 146.47, 165.97, 172.01),
            )

    def height(self, u, v):
        if self.key == "hall":
            return self.levels["street"][1] - 0.016 * (u - 51) - 0.0058 * (v - 1)
        if self.key == "serres":
            return float(
                np.interp(
                    u, self.xx, [11.8, 11.3, 11.21, 10.15, self.levels["court_serre"][1], 9.5, 9.12]
                )
            ) + 0.013 * (-48 - v)
        return self.levels["court_plaza"][1]

    def floors(self, g):
        self.transition(g, SAND if self.key != "campus" else (36, (167, 163, 156)))
        for i, (l, r) in enumerate(pairwise(self.xx)):
            for j, (a, b) in enumerate(pairwise(self.zz)):
                if self.key == "hall":
                    mat = SAND if j not in (0, 5) else LAWN
                elif self.key == "serres":
                    mat = LAWN if j == 3 and i != 3 else SAND
                else:
                    mat = (36, (176, 172, 166)) if (i + j) % 2 else (36, (165, 162, 154))
                g.slab(sh.box(l, a, r, b), self.height, mat)


class Esplanade(Parterre):
    def __init__(self, site):
        self.setup(
            site,
            (
                84.1,
                94.33,
                128.68,
                132.09,
                149.11,
                153.18,
                183.17,
                194.54,
                243.21,
                249.73,
                303.64,
                317.15,
                350.38,
            ),
            (-8.91, -8.13, -2.36, -1.47, 3.54, 4.41, 8.48, 9.3, 14.31, 15.2, 20.18, 21.04),
        )
        self.base = [self.levels["court_" + k][1] for k in ("walk", "center", "east", "end")]

    def height(self, u, v):
        return float(np.interp(u, (109, 167, 248, 343), self.base))

    def floors(self, g):
        self.transition(g, SAND)
        for i, (a, c) in enumerate(pairwise(self.xx)):
            for j, (p, q) in enumerate(pairwise(self.zz)):
                mat = SAND
                if i % 2 == 1 or i == len(self.xx) - 2:
                    if j != 5:
                        mat = LAWN if i < 6 or j in (1, 9) else TURF
                        if i >= 6 and j in (2, 8):
                            mat = SAND
                g.slab(sh.box(a, p, c, q), self.height, mat)

    def blooms(self, g):
        # Interrupted mixed borders. The central 4 m walk stays clear.
        for i, (a, c) in enumerate(pairwise(self.xx)):
            if not i % 2 and i != len(self.xx) - 2:
                continue
            n = max(1, round((c - a) / 3.3))
            for j in range(n):
                x = a + 0.62 + (c - a - 1.24) * j / n
                xr = a + 0.62 + (c - a - 1.24) * (j + 1) / n
                for m, z in enumerate((-7.55, 3.16, 9.53, 19.65)):
                    u, v = self.height(x, z), self.height(xr, z)
                    g.beam((x, z, u + 0.13), (xr, z, v + 0.13), 0.79, LEAF, MID, 0.35)
                    color = PETALS[(m + i + j // 3) % len(PETALS)]
                    for k in range(9):
                        t = (k + 0.5) / 9
                        xc = x + (xr - x) * t
                        q = z + 0.21 * (-1) ** k
                        y = u + (v - u) * t + 0.31 + 0.037 * ((i + j + k) % 4)
                        for s in (-1, 1):
                            g.tri(
                                (xc - 0.17, q, y - 0.13),
                                (xc + 0.17, q, y - 0.13),
                                (xc + s * 0.09, q + s * 0.17, y + 0.079),
                                color,
                                MID,
                            )
                            g.tri(
                                (xc, q - 0.21, y - 0.18),
                                (xc, q + 0.21, y - 0.17),
                                (xc + s * 0.12, q, y + 0.059),
                                color,
                                CLOSE,
                            )


def greenhouse(g, a, c, z, r, b, t):
    # Sloped glass flanks with a raised ridge, metal ribs and stone base.
    spring = b + 0.63 * (t - b)
    profile = [
        (-r, b + 1.3),
        (-r, spring),
        (-0.61 * r, t - 1.58),
        (-0.43 * r, t - 0.19),
        (0, t),
        (0.43 * r, t - 0.19),
        (0.61 * r, t - 1.58),
        (r, spring),
        (r, b + 1.3),
    ]
    g.box(a, z - r - 0.12, c, z + r + 0.12, b - 5, b + 1.32, WARM)
    for (x, y), (u, v) in pairwise(profile):
        g.quad(
            (a, z + x, y),
            (c, z + x, y),
            (c, z + u, v),
            (a, z + u, v),
            SKY if y >= spring and v >= spring else PANEL,
        )
        g.beam((a, z + x, y), (c, z + x, y), 0.182, TEAL, FAR)
    for x in (a, c):
        for (u, y), (v, h) in pairwise(profile[1:-1]):
            g.quad((x, z + u, b + 1.27), (x, z + v, b + 1.27), (x, z + v, h), (x, z + u, y), PANEL)
    n = round((c - a) / 2.21)
    for i in range(n + 1):
        x = a + (c - a) * i / n
        g.strips([(x, z + 1.007 * u, y + 0.043) for u, y in profile], 0.15, TEAL, MID)
    for sign in (-1, 1):
        for j in range(1, 4):
            h = b + 1.3 + (spring - b - 1.3) * j / 4
            g.beam((a, z + sign * (r + 0.09), h), (c, z + sign * (r + 0.09), h), 0.068, GIRDER, MID)


def plantes(g, h, site):
    b = h["street"]
    p = plans(site)["0241932253"]
    # Preserve the asymmetric service wing and the west street line.
    plan = sh.union_all(
        [
            p.intersection(sh.box(-80, -85, 26, 65)),
            sh.box(25.5, -39.62, 34.98, 51.57),
            sh.box(26, -29.89, 36.73, 42.01),
        ]
    )
    g.slab(plan, h["side"], LEAD)
    for a, c, f, w in perimeter(plan):
        g.wall(a, c, b - 3.63, h["side"], WARM)
        if max(a[0], c[0]) > 34.5 or w < 2:
            continue
        n = max(1, round(w / 4.2))
        bays(g, f, 0.12, w - 0.12, n, b + 12, h["side"] - 1.89, min(w / 4, 1.05))
        glass_grid(g, f, 0.39, w - 0.39, b + 2.38, b + 9.32, n * 2, 3, PANE, STONE)
    f = lambda u, y, d=0: (36.73 + d, 6.15 - u, y)
    for d in (-30.92, 30.92):
        x = 30.97
        z = 6.15 - d
        g.box(25.73, z - 5.06, 37.42, z + 5.06, h["side"] - 0.12, h["cornice"] - 1.31, STONE)
        drum(
            g,
            x,
            z,
            5.08,
            h["cornice"] - 1.31,
            h["dome_a" if d > 0 else "dome_b"] - h["cornice"] + 1.31,
            ZINC,
            12,
            True,
        )
        g.post((x, z), 0.075, h["dome_a"] - 1.1, h["dome_a"] + 2.28, STEEL, MID)
        front = lambda u, y, k=0: f(u + d, y, k + 0.72)
        tympanum(g, front, h["cornice"] - 1.28, 5.31, 2.38)
        bays(g, f, d - 4.1, d + 4.1, 1, b + 10.98, h["side"] - 1.55, 2.46)
        panel_door(g, f, d, b + 0.12, b + 5.1, 2.37)
    bays(g, f, -25.72, 25.72, 11, b + 11.77, h["side"] - 2.15, 1.42)
    for i in range(-5, 6):
        x = i * 51.44 / 11
        if abs(i) < 2:
            panel_door(g, f, x, b, b + 5.32, 1.49)
        else:
            glass_grid(g, f, x - 1.28, x + 1.28, b + 2.06, b + 7.61, 3, 4, PANE, RIB)
    for y in (b + 8.64, b + 9.16, h["side"] - 0.86, h["side"]):
        course(g, f, -36, 36, y, 0.36, 0.78)
    g.box(36.53, -19.58, 37.88, 31.89, b + 9.28, b + 11.41, LIME)
    lettering(g, f, "MUSEUM NATIONAL", b + 9.56, 0.31, 1.24, STEEL)
    g.box(18, -22.53, 34.28, 34.91, h["side"] - 0.11, h["cornice"] - 2.68, LIME)
    longroof(g, 26.11, -22.48, 34.91, 8.24, h["cornice"] - 2.67, h["cornice"], ZINC)
    g.box(-18.9, -34.9, 14.64, 46.6, h["side"] - 0.16, h["nave"] - 3.72, STONE)
    longroof(g, -2.12, -34.92, 46.71, 16.98, h["nave"] - 3.76, h["nave"])
    for a, c, z, r, height, label in [
        (12, 65.2, -70.5, 4.58, 15.13, "roof_w"),
        (65.48, 85.71, -67.12, 6.52, 12.88, "roof_w"),
        (100.48, 124.88, -66.95, 6.62, 11.44, "entrance"),
        (125.06, 180.22, -66.81, 11.61, 10.22, "roof_e"),
    ]:
        greenhouse(g, a, c, z, r, height, h[label])
    # Rhythm of the end bays and the two orders around the gallery.
    for sign in (-1, 1):
        rear = lambda u, y, d=0: (35.0 + d, 6.15 - u, y)
        for i in range(2):
            c = sign * (38.36 + i * 4.28)
            for y in (b + 1.91, b + 12.02):
                glass_grid(g, rear, c - 1.08, c + 1.08, y, y + 6.6, 3, 4, PANE, RIB)
        for j in (-1, 1):
            u = sign * 30.92 + j * 3.71
            course(g, f, u - 1.1, u + 1.1, h["side"] + 0.19, 0.51, 1.11)
            for lo, hi, m in ((b + 1, b + 8.41, 0.63), (b + 9.34, h["side"] - 0.5, 0.56)):
                g.post((37.29, 6.15 - u), m, lo, hi, LIME, FAR, 12)
                for y in (lo, hi - 0.41):
                    g.post((37.29, 6.15 - u), m * 1.3, y, y + 0.44, STONE, FAR, 12)
    for i in range(-5, 5):
        u = (i + 0.5) * 51.44 / 11
        g.post((37.21, 6.15 - u), 0.48, b + 11.39, h["side"] - 0.7, LIME, FAR, 10)
        g.post((37.21, 6.15 - u), 0.61, h["side"] - 1.52, h["side"] - 0.54, STONE, MID, 10)
        for j in range(3):
            g.beam(
                f(u - 0.24 + j * 0.24, b + 11.58, 0.964),
                f(u - 0.24 + j * 0.24, h["side"] - 1.58, 0.964),
                0.069,
                WARM,
                CLOSE,
            )
    # Monumental fanlights and the central steel-framed portal.
    face = lambda u, y, d=0: (112.69 + u, -60.26 + d, y)
    for sign in (-1, 1):
        g.box(
            112.69 + sign * 3.35 - 0.4, -61.1, 112.69 + sign * 3.35 + 0.4, -58.63, 9.26, 20.54, TEAL
        )
    glass_grid(g, face, -3.22, 3.22, 10, 19.71, 4, 4, SKY, TEAL, 1.19)
    course(g, face, -3.98, 3.98, 20.16, 0.65, 1.64, TEAL)
    Esplanade(site).blooms(g)
