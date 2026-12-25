"""Place des Vosges. Continuous arcades, brick pavilions and square Louis-XIII."""

from itertools import pairwise
from math import cos, sin, pi
import shapely as sh
from paris_halles_mesh import FAR, MID, CLOSE, STONE, LIME, WARM, LAWN
from paris_ordres import SLATE, PANE, vault, tympanum
from paris_paroisses import course
from paris_campus import perimeter, plans
from paris_plantes import Parterre, SAND
from paris_quais import band, glass_grid, STEEL
from paris_industrial import lathe, pipe
from paris_statues import bulb, head
from paris_eustache import arc

BRICK = [(4, c) for c in ((172, 94, 67), (184, 104, 72), (168, 89, 61), (181, 97, 67))]
CHIMNEY = (21, (179, 156, 132))
MARBLE = (21, (198, 191, 174))
SHADOW = (21, (161, 151, 134))
GATE = (0, (114, 41, 38))
WATER = (34, (70, 117, 127), 4)


class Royal(Parterre):
    def __init__(self, site):
        self.setup(site, (-39.52, -6.14, 8.52, 42.57), (-44.15, -10.51, 4.24, 37.93))

    def height(self, u, v):
        c = self.levels
        return (
            c["court_w"][1]
            + (c["court_e"][1] - c["court_w"][1]) * (u + 51) / 106
            + (c["court_s"][1] - c["street"][1]) * (v + 1.5) / 111
        )

    def floors(self, g):
        self.transition(g, SAND)
        for i, (l, r) in enumerate(pairwise(self.xx)):
            for j, (a, b) in enumerate(pairwise(self.zz)):
                g.slab(sh.box(l, a, r, b), self.height, SAND if i == 1 or j == 1 else LAWN)


def louis(g, x, z, b):
    # Marble equestrian monument. The tree stump supports the raised
    # foreleg. The Inscription, tack and individual curls stay simplified.
    for i, (l, w, y, t) in enumerate(
        (
            (1.53, 2.38, -0.3, 0.46),
            (1.32, 2.17, 0.45, 0.71),
            (1.17, 2.01, 0.71, 3.54),
            (1.31, 2.16, 3.49, 3.79),
            (1.43, 2.25, 3.76, 3.96),
            (1.22, 2.03, 3.95, 4.27),
        )
    ):
        g.box(x - l, z - w, x + l, z + w, b + y, b + t, SHADOW if i % 2 else MARBLE)

    def p(i, j, y):
        return x + i, z + j, b + 4.27 + y

    def rod(seq, r, mat=MARBLE):
        pipe(g, [p(*a) for a in seq], r, mat, MID, 7, True)

    bulb(g, p, (0, 0, 1.56), (0.51, 1.31, 0.53), MARBLE, FAR, 12, 7)
    for s in (-1, 1):
        rod(
            [
                (0.27 * s, -0.89, 1.64),
                (0.32 * s, -0.69, 1.11),
                (0.34 * s, -1.06, 0.65),
                (0.35 * s, -1.15 + 0.18 * s, 0.02),
            ],
            [0.24, 0.19, 0.115, 0.098],
        )
        rod(
            [
                (0.29 * s, 0.74, 1.46),
                (0.3 * s, 0.96, 1.08),
                (0.31 * s, 1.31, 0.62 if s > 0 else 1.07),
                (0.33 * s, 1.17 if s > 0 else 1.77, 0.04 if s > 0 else 0.65),
            ],
            [0.2, 0.156, 0.093, 0.092],
        )
        rod(
            [
                (0.23 * s, -0.04, 2.18),
                (0.54 * s, 0.39, 1.84),
                (0.62 * s, 0.14, 1.15),
                (0.64 * s, 0.44, 1.1),
            ],
            [0.19, 0.16, 0.098, 0.104],
            SHADOW,
        )
        rod(
            [(0.28 * s, 1.27, 2.63), (0.41 * s, 0.64, 2.20), (0.29 * s, 0.19, 2.45)],
            [0.024, 0.031, 0.023],
            SHADOW,
        )
    rod([(0, 1.32, 0), (-0.13, 1.51, 0.59), (-0.33, 1.77, 0.63)], [0.31, 0.21, 0.128], SHADOW)
    rod(
        [(0, 0.71, 1.71), (0, 1.05, 2.43), (0, 1.33, 2.66), (0, 1.82, 2.23)],
        [0.47, 0.38, 0.27, 0.15],
    )
    rod(
        [(0, -1.12, 1.78), (0.11, -1.52, 1.21), (0.25, -1.62, 0.49), (0.28, -1.88, 0.18)],
        [0.19, 0.24, 0.18, 0.048],
        SHADOW,
    )
    rod([(0, -0.17, 2), (0.01, -0.23, 2.64), (0, -0.21, 2.93)], [0.29, 0.37, 0.24])
    head(g, p, 0, -0.2, 3.12, 0.191, MARBLE, SHADOW, MID)
    for s in (-1, 1):
        rod(
            [(0.28 * s, -0.2, 2.71), (0.46 * s, 0.02, 2.4), (0.28 * s, 0.44, 2.39)],
            [0.13, 0.115, 0.086],
        )
        rod([(0.13 * s, 1.27, 2.84), (0.14 * s, 1.33, 3.05)], [0.052, 0.012])
    rod(
        [(-0.18, -0.34, 2.82), (-0.34, -0.67, 2.21), (-0.43, -1.19, 1.62)],
        [0.17, 0.33, 0.23],
        SHADOW,
    )
    for a, c, f, w in perimeter(sh.box(x - 2.1, z - 2.72, x + 2.1, z + 2.72)):
        course(g, f, 0, w, b + 0.91, 0.074, 0.081, STEEL, MID)
        n = round(w / 0.205)
        for j in range(n):
            g.beam(f(w * j / n, b - 0.17), f(w * j / n, b + 1.06), 0.042, STEEL, CLOSE)


def jets(g, x, z, b):
    lathe(
        g,
        x,
        z,
        [
            (b - 0.14, 4.1),
            (b + 0.35, 4.1),
            (b + 0.45, 4.21),
            (b + 0.53, 4.12),
            (b + 0.53, 3.79),
            (b + 0.26, 3.67),
        ],
        LIME,
        FAR,
        28,
    )
    g.post((x, z), 3.72, b + 0.21, b + 0.38, WATER, FAR, 28)
    lathe(
        g,
        x,
        z,
        [
            (b + 0.27, 0.83),
            (b + 0.57, 0.71),
            (b + 1.04, 0.43),
            (b + 1.33, 1.16),
            (b + 1.44, 1.16),
            (b + 1.44, 0.32),
            (b + 1.78, 0.22),
            (b + 1.91, 0.54),
            (b + 1.99, 0.53),
        ],
        STONE,
        MID,
        20,
        True,
    )
    for j in range(8):
        a = j * pi / 4
        g.strips(
            [
                (
                    x + cos(a) * (1.13 + 0.2 * k),
                    z + sin(a) * (1.13 + 0.2 * k),
                    b + 1.42 + 0.069 * k - 0.026 * k * k,
                )
                for k in range(9)
            ],
            0.041,
            WATER,
            CLOSE,
        )


def pavilion(g, f, c, w, b, eave, t, brick, portal):
    lo, hi = c - w * 0.5, c + w * 0.5
    spring = b + 3.01
    floor = b + 6.01
    deep = 11.77
    step = w / 3
    r = step / 2 - 0.47
    # Separate return walls leave one continuous passage below each row.
    g.solid(
        [
            f(u, 0, d)[:2]
            for u, d in ((lo + 0.009, 0), (hi - 0.009, 0), (hi - 0.009, -deep), (lo + 0.009, -deep))
        ],
        floor,
        eave,
        brick,
        cap=SLATE,
        bottom=True,
    )
    for i in range(-1, 2):
        x = c + step * i
        w0, w1 = x - step / 2, x + step / 2
        through = portal and i == 0
        vault(g, f, x, spring, r, 2.13, floor, 0.82, WARM, 10)
        # Intersecting ribs with a warm brick vault in the soffit.
        for k in (-1, 1):
            g.strips(
                [
                    f(
                        x - r * cos(a * pi / 8),
                        spring + 2.27 * sin(a * pi / 8),
                        -2.66 + k * 1.86 * cos(a * pi / 8),
                    )
                    for a in range(9)
                ],
                0.164,
                LIME,
                MID,
            )

        def block(a, z, m, n, y, h, mat):
            g.solid([f(u, 0, d)[:2] for u, d in ((a, m), (z, m), (z, n), (a, n))], y, h, mat)

        block(w0 + 0.012, w0 + 0.47, 0.01, -0.824, b - 1, spring, WARM)
        block(w1 - 0.47, w1 - 0.012, 0.01, -0.824, b - 1, spring, WARM)
        for edge in (w0, w1):
            sign = 1 if edge == w0 else -1
            course(g, f, edge, edge + 0.56 * sign, spring - 0.08, 0.215, 0.165)
            center = edge + 0.235 * sign
            block(center - 0.233, center + 0.233, 0.007, -0.819, spring - 0.024, floor - 0.01, WARM)
        if through:
            gate = lambda u, y, d=0: f(u, y, d - 4.57)
            vault(g, gate, x, spring, r, 2.13, floor, deep - 4.57, STONE, 12)
            for s in (-1, 1):
                u = x + s * r
                g.quad(
                    f(u, b - 0.76, -4.57),
                    f(u, b - 0.76, -deep),
                    f(u, spring, -deep),
                    f(u, spring, -4.57),
                    STONE,
                )
        else:
            block(w0 + 0.017, w1 - 0.017, -4.61, -deep, b - 1, floor - 0.075, STONE)
            inner = lambda u, y, d=0: f(u, y, d - 4.61)
            glass_grid(
                g,
                inner,
                x - r + 0.12,
                x + r - 0.12,
                b + 0.3,
                b + 3.97,
                4,
                3,
                GATE if not i else PANE,
                STEEL,
            )
            arc(g, inner, x, spring, r - 0.08, 0.25, 0.23, LIME, MID, 9, rise=1.94)
        for j in range(2):
            y = floor + 0.61 + j * (eave - floor) / 2
            top = y + (eave - floor) * 0.387
            band(g, f, x - 1.11, x + 1.11, y - 0.19, top + 0.19, LIME, 0.094, FAR)
            glass_grid(g, f, x - 0.821, x + 0.821, y, top, 3, 4, PANE, WARM, 0.146)
            for side in (-1, 1):
                for k in range(4):
                    u = x + side * 1.16
                    h = y + k * (top - y) / 4
                    band(g, f, u - 0.186, u + 0.186, h, h + 0.37, LIME, 0.175, CLOSE)
            if j == 0:
                band(g, f, x - 0.95, x + 0.95, y + 0.18, y + 0.47, STEEL, 0.245, MID)
    for y in (floor, floor + (eave - floor) / 2, eave - 0.15):
        course(g, f, lo + 0.009, hi - 0.009, y, 0.31, 0.36)
    for x in (lo + 0.33, hi - 0.33):
        band(g, f, x - 0.29, x + 0.29, floor, eave, LIME, 0.106, FAR)
    # Pitched slate with two dormers and stone capped chimney stacks.
    a, c1 = f(lo + w * 0.23, t, -5.9), f(hi - w * 0.23, t, -5.9)
    for d in (0.16, -deep - 0.11):
        g.quad(f(lo, eave, d), f(hi, eave, d), c1, a, SLATE)
    for x, q in ((lo, a), (hi, c1)):
        g.tri(f(x, eave, 0.16), f(x, eave, -deep - 0.11), q, SLATE)
        for d in (0.16, -deep - 0.11):
            g.beam(f(x, eave, d), q, 0.107, STEEL, MID)
    g.beam(a, c1, 0.211, STEEL, FAR)
    for s in (-1, 1):
        x = c + s * step * 0.84
        front = lambda u, y, d=0: f(x + u, y, d - 1.53)
        block(x - 0.99, x + 0.99, -1.55, -4.64, eave, eave + 2.62, CHIMNEY)
        glass_grid(g, front, -0.67, 0.67, eave + 0.49, eave + 2.41, 2, 2, PANE, STONE)
        tympanum(g, front, eave + 2.63, 1.07, 0.75, 0.24)
    u = lo + 1.33
    block(u - 0.57, u + 0.57, -4.52, -6.72, eave, t + 0.41, CHIMNEY)
    block(u - 0.69, u + 0.69, -4.43, -6.83, t + 0.33, t + 0.78, LIME)


def vosges(g, h, site):
    garden = Royal(site)
    # Centre of the square and entrances of the king and queen's pavilions.
    x, z = 1.38, -3.18
    louis(g, x, z, garden.height(x, z))
    for a in (-1, 1):
        for v in (-1, 1):
            u = x + 27.4 * a
            d = z + 27.56 * v
            jets(g, u, d, garden.height(u, d))
    # Survey the back courts separately. Neither old plot boundaries nor
    # rear wings are allowed to close either axial carriage entrance.
    outer = sh.box(-80.73, -85.91, 83.5, 79.48)
    sides = (
        sh.union_all(list(plans(site).values()))
        .difference(outer)
        .difference(sh.box(-1.32, -111, 3.98, 107))
    )
    sides = sides.buffer(0.12, join_style="mitre").buffer(-0.12, join_style="mitre").simplify(0.32)
    g.slab(sides, 23.28, SLATE)
    for a, c, f, w in perimeter(sides):
        g.wall(a, c, 5.3, 23.28, STONE)
        if w > 3:
            glass_grid(g, f, 0.43, w - 0.43, 10.43, 21.14, round(w / 2.84), 3, PANE, STONE)
    for k, (key, f) in enumerate(
        (
            ("north", lambda u, y, d=0: (x + u, -74.12 + d, y)),
            ("south", lambda u, y, d=0: (x - u, 67.63 - d, y)),
            ("east", lambda u, y, d=0: (71.72 - d, z + u, y)),
            ("west", lambda u, y, d=0: (-69.02 + d, z - u, y)),
        )
    ):
        w = 15.61 if k < 2 else 15.74
        for i in range(-4, 5):
            portal = k < 2 and i == 0
            crest = (
                h["pav_n" if k == 0 else "pav_s"]
                if portal
                else h[key] + 0.23 * ((i + 2 * k) % 3 - 1)
            )
            eave = h["eaves"] + (1.51 if portal else 0)
            u, v, _ = f(i * w, 0)
            b = garden.height(u, v)
            pavilion(g, f, i * w, w, b, eave, crest, BRICK[(i + k) % 4], portal)
