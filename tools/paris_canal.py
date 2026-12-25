"""The Récollets lock flight and adjoining pound of the Canal Saint-Martin.

The BD TOPO survey supplies the bank geometry. Use returns on the two
towpaths and class 17 returns on crossing decks. Do not treat sparse
reflections on the water as an altimeter. The lock levels describe one
static state, not the operating schedule or a navigable water simulation.
"""

from math import ceil
from itertools import pairwise
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_rives import Square
from paris_halles_mesh import FAR, MID, STONE, WARM, LIME
from paris_ordres import SLATE
from paris_montmartre import windows
from paris_eglises import roof
from paris_industrial import lathe

BASIN = (29, (46, 96, 92), 3)
STAIR = (4, (150, 147, 135))
BANK = (36, (141, 138, 121))
STEEL = (43, (56, 84, 78))
CELADON = (43, (91, 127, 117))
DARK = (43, (44, 55, 54))
TICKET = (14, (244, 198, 122))
WOOD = (0, (70, 60, 47))
PANEL = (34, (53, 78, 83), 5)
WHITE = (0, (207, 211, 194))


class Pound(Square):
    ground_ids = (5, 20)

    def __init__(self, site):
        self.frame = Frame(*site["frame"])
        self.local, self.world = self.frame.local, self.frame.world
        self.rim = {}
        self.c = site["controls"]
        self.reach = sh.from_wkt(site["reach"])
        self.inside = self.reach.buffer(1.562, join_style="mitre")
        self.cutout = sh.transform(self.inside.buffer(0.973, join_style="mitre"), self.world)
        self.lower = self.c["court_lower"][1]
        self.upper = self.c["court_upstream"][1]
        self.center = self.c["court_gate"][1]
        self.depth = self.lower - 2.95

    def height(self, u, v):
        return self.depth

    def floors(self, g):
        self.transition(g, BANK)
        g.slab(self.inside, self.depth, BANK)

    def bank(self, z):
        # The apron slopes between chambers. Keep the lower embankment
        # horizontal across the entire flight path below the footbridge.
        r = self.c
        nodes = [
            (-230, self.upper + 0.1),
            (-149, self.upper),
            (-127, self.center),
            (-105, r["court_road"][1] + 0.31),
            (-84, r["court_road"][1]),
            (-76, self.lower + 0.28),
            (178, self.lower + 0.16),
        ]
        for (u, y), (v, t) in pairwise(nodes):
            if z <= v:
                return y + (t - y) * (z - u) / (v - u)
        return self.lower + 0.21

    def model(self, g):
        heights = (self.upper - 0.94, self.center - 1.42, self.lower - 0.98)
        xs = (-198.73, -142.17, -83.66)
        zs = (-224.0, *xs, 171.0)
        # Four independently clipped surfaces. The first chamber is full
        # upstream, the lower one is set at the intermediate level.
        for (a, b), h in zip(pairwise(zs), (heights[0], heights[0], heights[1], heights[2])):
            part = self.reach.intersection(sh.box(-28, a, 27, b))
            g.slab(part, h, BASIN, FAR)
        # Bank strips and real vertical masonry. Extra vertices at each
        # gradient change prevent a long slab cutting through the lock.
        loop = list(self.reach.exterior.coords)
        for (x, z), (u, v) in pairwise(loop):
            if abs(v - z) < 0.001 and (z < -222 or z > 169):
                continue
            if max(v, z) > 169 and abs(x - u) > 5.5:
                continue
            n = ceil(max(1, abs(v - z)) / 4.3)
            for i in range(n):
                a = x + (u - x) * i / n
                c = x + (u - x) * (i + 1) / n
                p = z + (v - z) * i / n
                q = z + (v - z) * (i + 1) / n
                h, t = self.bank(p), self.bank(q)
                edge = (1 if (a + c) > 0 else -1) * 2.65
                g.quad(
                    (a, p, self.depth - 0.14),
                    (c, q, self.depth - 0.14),
                    (c, q, t),
                    (a, p, h),
                    STONE,
                )
                g.quad((a, p, h), (c, q, t), (c + edge, q, t), (a + edge, p, h), STAIR)
                g.quad(
                    (a + edge, p, self.depth - 0.17),
                    (c + edge, q, self.depth - 0.17),
                    (c + edge, q, t),
                    (a + edge, p, h),
                    WARM,
                )
                g.beam((a, p, h - 0.12), (c, q, t - 0.12), 0.41, LIME, FAR, 0.33)
                if i % 2 == 0:
                    g.post((a + edge * 0.29, p), 0.11, h - 0.23, h + 0.3, DARK, MID, 6)
                    g.post((a + edge * 0.29, p), 0.162, h + 0.22, h + 0.33, DARK, MID, 6)
        for z in (-224.0, 170.94):
            g.box(
                -11.1 if z < 0 else -14.45,
                z - 0.26,
                20.45 if z < 0 else 13.14,
                z + 0.26,
                self.depth - 0.19,
                self.bank(z),
                STONE,
            )
        for i, z in enumerate(xs):
            gate(g, z, (4.32, 4.76, 4.21)[i], self.depth, self.bank(z) + 0.22)
        for j, key in enumerate(("deck_start", "deck_mid", "deck_end")):
            z = (-196.04, -103.16, 72.19)[j]
            y = self.c[key][1]
            footbridge(g, z, y, self.bank(z), 13.58 if j < 2 else 15.26)
        y = self.c["deck_swing"][1]
        g.box(-17.88, -95.12, 17.92, -84.23, y - 0.49, y, STEEL, FAR, STAIR, True)
        for z in (-95.09, -84.26):
            g.beam((-17.89, z, y + 1.01), (17.92, z, y + 1.01), 0.11, STEEL, FAR)
            for i in range(29):
                x = -17.53 + 1.25 * i
                g.beam((x, z, y), (x, z, y + 1.01), 0.086, CELADON, MID)
        # Lockkeeper's lodge on the eastern apron.
        top = self.c["roof_house"][1]
        g.box(8.13, -152.18, 16.58, -146.47, self.center - 1.38, top - 0.69, STONE, cap=SLATE)
        roof(g, True, 8.0, 16.71, 3.04, top - 0.69, top, -149.34, SLATE)
        windows(g, lambda u, y, d=0: (8.13 - d, u, y), 3, -151.82, -146.81, top - 2.44, top - 1.02)


def gate(g, z, r, d, b):
    # Mitred wooden gates, balance arms, safety rails and two drive drums.
    for s in (-1, 1):
        a, bx = r * s, 0.038 * s
        pts = ((a, z), (bx, z - 0.92), (bx, z - 0.49), (a, z + 0.5))
        g.solid(pts, d - 0.18, b, WOOD, FAR, STEEL)
        for v in (0, -0.96, -1.84):
            g.beam((a, z + 0.55, b + v), (bx, z - 0.46, b + v), 0.139, STEEL, MID)
        g.beam((a, z + 0.54, b), (bx, z - 0.45, b - 1.84), 0.197, CELADON, MID)
        for i in range(4):
            u = a * (i + 0.33) / 4
            w = z - 0.51 + (0.96 * (i + 0.33) / 4)
            g.beam((u, w, b), (u, w, b + 0.94), 0.062, STEEL, MID)
        g.beam((a, z + 0.39, b + 0.92), (bx, z - 0.55, b + 0.92), 0.078, STEEL, MID)
        g.box(a - 0.32, z - 0.37, a + 0.32, z + 0.39, b - 2, b + 0.23, CELADON)
        lathe(
            g,
            a + 0.71 * s,
            z + 0.31,
            [(b - 0.42, 0.28), (b + 0.43, 0.29), (b + 0.51, 0.45), (b + 0.61, 0.45)],
            DARK,
            MID,
            10,
            True,
        )


def footbridge(g, z, top, b, r):
    # An arch with two real stair runs. The underside is free of a box
    # collider. All girders use the same height curve as the pavement.
    def y(x):
        return top - 3.13 * (x / r) ** 2

    for j in range(32):
        a = r * (j / 16 - 1)
        c = r * ((j + 1) / 16 - 1)
        p, t = y(a), y(c)
        for k in (0, -0.29):
            g.quad(
                (a, z - 1.21, p + k),
                (c, z - 1.21, t + k),
                (c, z + 1.21, t + k),
                (a, z + 1.21, p + k),
                STAIR if not k else DARK,
            )
        for sign in (-1, 1):
            v = z + 1.18 * sign
            g.beam((a, v, p - 0.17), (c, v, t - 0.17), 0.23, STEEL, FAR, 0.451)
            g.beam((a, v, p + 0.99), (c, v, t + 0.99), 0.098, STEEL, FAR)
            g.beam((a, v, p), (a, v, p + 1.0), 0.064, CELADON, MID)
            g.beam((a, v, p + 0.14), (c, v, t + 0.91), 0.046, STEEL, MID)
            g.beam((a, v, p + 0.91), (c, v, t + 0.14), 0.046, STEEL, MID)
            if j % 2 == 0:
                g.beam((a, v, p - 0.34), (c, 2 * z - v, t - 0.34), 0.097, DARK, MID)
    for sign in (-1, 1):
        x = r * sign
        g.box(x - 0.36, z - 1.43, x + 0.36, z + 1.43, b - 2.0, y(x), STONE)
        for i in range(11):
            a, c = sorted([x + sign * (0.33 + 0.32 * i), x + sign * (0.645 + 0.32 * i)])
            t = b + (y(x) - b) * (10.5 - i) / 11
            g.box(a, z - 1.24, c, z + 1.24, b - 1.42, t, WARM, cap=STAIR)
        for v in (z - 1.17, z + 1.17):
            g.beam((x, v, y(x) + 0.99), (x + 3.89 * sign, v, b + 0.99), 0.09, STEEL, FAR)
            g.post((x, v), 0.099, y(x) - 0.21, y(x) + 1.08, STEEL, MID, 8)
        x *= 0.77
        g.post((x, z - 1.13), 0.082, y(x), y(x) + 2.73, STEEL, FAR, 6)
        g.box(
            x - 0.156, z - 1.29, x + 0.156, z - 0.974, y(x) + 2.45, y(x) + 2.94, TICKET, MID, STEEL
        )


def canal(g, h, site):
    Pound(site).model(g)
