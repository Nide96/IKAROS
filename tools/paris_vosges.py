"""Place des Vosges. Continuous arcades, brick pavilions and square Louis-XIII."""

import json
from itertools import pairwise
from math import cos, pi, sin

import numpy as np
import shapely as sh
from paris_campus import perimeter, plans
from paris_eustache import arc
from paris_halles_mesh import CLOSE, FAR, LAWN, LIME, MID, STONE, TRIM, WARM
from paris_industrial import lathe, pipe
from paris_ordres import PANE, SLATE, tympanum, vault
from paris_paroisses import course
from paris_plantes import SAND, Parterre
from paris_quais import STEEL, band, glass_grid, pitch
from paris_statues import bulb, head
from paris_vosges_survey import DATA, DIGEST, TILE

BRICK = [(4, c) for c in ((172, 94, 67), (184, 104, 72), (168, 89, 61), (181, 97, 67))]
CHIMNEY = (21, (179, 156, 132))
MARBLE = (21, (198, 191, 174))
SHADOW = (21, (161, 151, 134))
GATE = (0, (114, 41, 38))
WATER = (34, (70, 117, 127), 4)


class Royal(Parterre):
    def __init__(self, site):
        grid = json.loads(DATA.read_text())
        if (
            grid["frame"] != site["frame"]
            or grid["sha256"] != DIGEST
            or grid["tile"] != TILE
        ):
            raise ValueError("Unexpected square Louis-XIII survey")
        self.setup(site, grid["x"], grid["z"])
        self.beds = np.asarray(grid["mm"], dtype=float) / 1000.0
        if (
            self.beds.shape != (len(self.zz), len(self.xx))
            or np.min(grid["count"]) < 60
        ):
            raise ValueError("Incomplete square Louis-XIII ground sections")

    def height(self, u, v):
        if self.xx[0] <= u <= self.xx[-1] and self.zz[0] <= v <= self.zz[-1]:
            return float(
                np.interp(v, self.zz, [np.interp(u, self.xx, row) for row in self.beds])
            )
        # Keep the existing arcade and carriage-entrance levels. The garden
        # rises towards the statue, independently of the surrounding street.
        c = self.levels
        return (
            c["court_w"][1]
            + (c["court_e"][1] - c["court_w"][1]) * (u + 51) / 106
            + (c["court_s"][1] - c["street"][1]) * (v + 1.5) / 111
        )

    def floors(self, g):
        self.transition(g, SAND)
        for l, r in pairwise(self.xx):
            for a, b in pairwise(self.zz):
                walk = -6.14 <= l < 8.52 or -10.51 <= a < 4.24
                g.slab(sh.box(l, a, r, b), self.height, SAND if walk else LAWN)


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
    rod(
        [(0, 1.32, 0), (-0.13, 1.51, 0.59), (-0.33, 1.77, 0.63)],
        [0.31, 0.21, 0.128],
        SHADOW,
    )
    rod(
        [(0, 0.71, 1.71), (0, 1.05, 2.43), (0, 1.33, 2.66), (0, 1.82, 2.23)],
        [0.47, 0.38, 0.27, 0.15],
    )
    rod(
        [
            (0, -1.12, 1.78),
            (0.11, -1.52, 1.21),
            (0.25, -1.62, 0.49),
            (0.28, -1.88, 0.18),
        ],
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


def pavilion(g, f, c, w, b, eave, t, brick, portal, *, single=False):
    lo, hi = c - w * 0.5, c + w * 0.5
    spring = b + 3.01
    floor = b + 6.01
    deep = 11.77
    step = w if single else w / 3
    r = step / 2 - 0.47
    # Separate return walls leave one continuous passage below each row.
    g.solid(
        [
            f(u, 0, d)[:2]
            for u, d in (
                (lo + 0.009, 0),
                (hi - 0.009, 0),
                (hi - 0.009, -deep),
                (lo + 0.009, -deep),
            )
        ],
        floor,
        eave,
        brick,
        cap=SLATE,
        bottom=True,
    )
    for i in (0,) if single else (-1, 0, 1):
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
            g.solid(
                [f(u, 0, d)[:2] for u, d in ((a, m), (z, m), (z, n), (a, n))], y, h, mat
            )

        block(w0 + 0.012, w0 + 0.47, 0.01, -0.824, b - 1, spring, WARM)
        block(w1 - 0.47, w1 - 0.012, 0.01, -0.824, b - 1, spring, WARM)
        for edge in (w0, w1):
            sign = 1 if edge == w0 else -1
            course(g, f, edge, edge + 0.56 * sign, spring - 0.08, 0.215, 0.165)
            center = edge + 0.235 * sign
            block(
                center - 0.233,
                center + 0.233,
                0.007,
                -0.819,
                spring - 0.024,
                floor - 0.01,
                WARM,
            )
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
    for s in (0,) if single else (-1, 1):
        x = c + s * step * 0.84
        front = lambda u, y, d=0, x=x: f(x + u, y, d - 1.53)
        block(x - 0.99, x + 0.99, -1.55, -4.64, eave, eave + 2.62, CHIMNEY)
        glass_grid(g, front, -0.67, 0.67, eave + 0.49, eave + 2.41, 2, 2, PANE, STONE)
        tympanum(g, front, eave + 2.63, 1.07, 0.75, 0.24)
    u = lo + 1.33
    block(u - 0.57, u + 0.57, -4.52, -6.72, eave, t + 0.41, CHIMNEY)
    block(u - 0.69, u + 0.69, -4.43, -6.83, t + 0.33, t + 0.78, LIME)


def side_end(g, edge, side, front, b, eave):
    """Stone returns facing the transverse street, with the gallery open."""

    def face(u, y, d=0):
        return edge + side * u, front - d, y

    floor = b + 6.01
    spring = b + 3.01
    # The covered walk runs between the 82 cm pier and the back wall,
    # not behind a continuous shopfront.
    vault(g, face, 2.67, spring, 1.86, 2.03, floor, 0.47, WARM, 12)
    for a, c in ((0, 0.81), (4.53, 4.77)):
        band(g, face, a, c, b - 0.6, floor, WARM, 0.012, FAR)
        course(g, face, a, c, spring - 0.12, 0.21, 0.14)
    band(g, face, 0, 11.77, floor, eave, STONE, 0.018, FAR)
    for a in (0.03, 4.68, 11.22):
        band(g, face, a, a + 0.49, floor, eave, LIME, 0.08)
        for y in np.arange(floor + 0.2, eave - 0.35, 0.59):
            band(g, face, a - 0.05, a + 0.54, y, y + 0.31, WARM, 0.12, CLOSE)
    for y in (floor, (floor + eave) / 2, eave - 0.15):
        course(g, face, 0, 11.77, y, 0.30, 0.27)
    for j in range(2):
        y = floor + 0.62 + j * (eave - floor) / 2
        top = y + (eave - floor) * 0.37
        for x in (2.65, 6.64, 9.66):
            band(g, face, x - 0.92, x + 0.92, y - 0.13, top + 0.14, LIME, 0.12)
            glass_grid(g, face, x - 0.72, x + 0.72, y, top, 2, 4, PANE, WARM, 0.17)
            if not j:
                course(g, face, x - 0.85, x + 0.85, y + 0.48, 0.06, 0.43, STEEL, MID)
                for a in np.linspace(x - 0.78, x + 0.78, 9):
                    g.beam(
                        face(a, y, 0.38), face(a, y + 0.48, 0.38), 0.026, STEEL, CLOSE
                    )
    trim = (0, (44, 63, 53) if side > 0 else (72, 51, 40))
    for x in (6.51, 9.88):
        band(g, face, x - 1.65, x + 1.65, b - 0.13, b + 3.77, trim, 0.07, FAR)
        glass_grid(
            g, face, x - 1.44, x + 1.44, b + 0.35, b + 3.14, 3, 2, PANE, trim, 0.11
        )
    g.quad(
        face(4.79, b + 3.92),
        face(11.62, b + 3.92),
        face(11.62, b + 3.45, 0.95),
        face(4.79, b + 3.45, 0.95),
        trim,
        MID,
    )
    band(g, face, 4.79, 11.62, b + 3.28, b + 3.45, trim, 0.95)


def corner_shops(g, f, width, b, east):
    """Individual punched windows and shop bays on the two newly exposed ends."""
    trim = (0, (37, 51, 65) if east else (46, 42, 38))
    count = max(2, round(width / 3.64))
    step = width / count
    for y in (b + 4.26, b + 8.15, b + 11.59, 23.13):
        course(g, f, 0, width, y, 0.21, 0.24)
    for i in range(count):
        x = (i + 0.5) * step
        if not east and i == 1:
            pitch(g, f, x, b - 0.1, 1.41, b + 2.82, 0.92, (0, (29, 68, 51)), trim, n=5)
        else:
            band(
                g, f, x - step * 0.47, x + step * 0.47, b - 0.15, b + 3.88, trim, 0.065
            )
            glass_grid(
                g,
                f,
                x - step * 0.42,
                x + step * 0.42,
                b + 0.22,
                b + 3.05,
                3,
                2,
                PANE,
                trim,
                0.12,
            )
            course(
                g, f, x - step * 0.48, x + step * 0.48, b + 3.86, 0.13, 0.37, trim, MID
            )
        for sill, height in ((b + 4.8, 2.78), (b + 8.76, 2.27), (b + 12.06, 1.68)):
            band(
                g, f, x - 0.88, x + 0.88, sill - 0.12, sill + height + 0.14, LIME, 0.067
            )
            glass_grid(
                g, f, x - 0.7, x + 0.7, sill, sill + height, 2, 3, PANE, WARM, 0.13
            )
            course(g, f, x - 0.84, x + 0.84, sill, 0.12, 0.34, LIME, MID)
            for h in (0.18, 0.6):
                g.beam(
                    f(x - 0.79, sill + h, 0.32),
                    f(x + 0.79, sill + h, 0.32),
                    0.055,
                    STEEL,
                    MID,
                )
            for k in range(-4, 5):
                a = x + k * 0.19
                g.beam(f(a, sill, 0.32), f(a, sill + 0.6, 0.32), 0.035, STEEL, TRIM)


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
    plots = plans(site)
    # One last arcade on each side connects the northern gallery to the
    # street. Beyond each arch the shops follow the original plot line.
    north_half = 4.5 * 15.61
    end_bay = 4.94
    outer = sh.union_all(
        [
            sh.box(-80.73, -71, 83.5, 79.48),
            sh.box(x - north_half - end_bay, -85.91, x + north_half + end_bay, -70),
        ]
    )
    sides = (
        sh.union_all(list(plots.values()))
        .difference(outer)
        .difference(sh.box(-1.32, -111, 3.98, 107))
    )
    sides = (
        sides.buffer(0.12, join_style="mitre")
        .buffer(-0.12, join_style="mitre")
        .simplify(0.32)
    )
    g.slab(sides, 23.28, SLATE)
    for a, c, f, w in perimeter(sides):
        g.wall(a, c, 5.3, 23.28, STONE)
        north_front = -76 < a[1] < -72 and -76 < c[1] < -72
        laffemas = -65 < a[1] < -64 and -65 < c[1] < -64 and min(a[0], c[0]) > 83
        if (north_front or laffemas) and w > 4:
            corner_shops(g, f, w, garden.height(*a), a[0] > 0)
        elif w > 3 and not (
            abs(a[1] - c[1]) > 1 and abs(abs(a[0] - x) - north_half - end_bay) < 0.1
        ):
            glass_grid(
                g, f, 0.43, w - 0.43, 10.43, 21.14, round(w / 2.84), 3, PANE, STONE
            )
    for k, (key, f) in enumerate(
        (
            ("north", lambda u, y, d=0: (x + u, -74.12 + d, y)),
            ("south", lambda u, y, d=0: (x - u, 67.63 - d, y)),
            ("east", lambda u, y, d=0: (71.72 - d, z + u, y)),
            ("west", lambda u, y, d=0: (-69.02 + d, z - u, y)),
        )
    ):
        w, shift = 15.61, 0.0
        if k == 0:
            for side in (-1, 1):
                center = side * (north_half + end_bay / 2)
                u, v, _ = f(center, 0)
                pavilion(
                    g,
                    f,
                    center,
                    end_bay,
                    garden.height(u, v),
                    h["eaves"],
                    h["north"],
                    BRICK[1],
                    False,
                    single=True,
                )
        if k >= 2:
            # The street lies INSIDE the northern extent of the square.
            # Fit the nine bays between the surveyed southern corner and
            # the end wall of Laffemas (E) or Montbrun (W), independently.
            side = 1 if k == 2 else -1
            edge = f(0, 0)[0]
            transect = sh.LineString([(edge + 4 * side, v) for v in (-70, -50)])
            end = plots["0245197745" if side > 0 else "0245197732"].intersection(
                transect
            )
            if end.is_empty or not -65 < end.bounds[1] < -62:
                raise ValueError("Missing street frontage at Place des Vosges")
            front = end.bounds[1]
            w = (67.63 - front) / 9
            shift = side * ((67.63 + front) / 2 - z)
            side_end(
                g, edge, side, front, garden.height(edge, front + w / 2), h["eaves"]
            )
        for i in range(-4, 5):
            portal = k < 2 and i == 0
            crest = (
                h["pav_n" if k == 0 else "pav_s"]
                if portal
                else h[key] + 0.23 * ((i + 2 * k) % 3 - 1)
            )
            eave = h["eaves"] + (1.51 if portal else 0)
            center = shift + i * w
            u, v, _ = f(center, 0)
            b = garden.height(u, v)
            pavilion(g, f, center, w, b, eave, crest, BRICK[(i + k) % 4], portal)


def rebuild(source, output):
    """Regenerate just this site with the same predecessors as paris_reperes."""
    from paris_halles import Overlay
    from paris_industrial import Industrial
    from paris_reperes import AREAS, PREVIOUS, controls, cut

    prior = (*PREVIOUS, *AREAS[: AREAS.index("vosges")])
    patch = Overlay(source, after=[name + ".ikh" for name in prior])
    site = controls()["vosges"]
    cut(source, patch, "vosges", site)
    garden = Royal(site)
    garden.pack(source, patch)
    garden.plant(source, patch)
    model = Industrial(garden.world)
    h = {key: values[3] for key, values in site["controls"].items()}
    vosges(model, h, site)
    patch.add(model)
    patch.save(output)


if __name__ == "__main__":
    import argparse
    from pathlib import Path

    from paris_architecture import ROOT

    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--output", type=Path, required=True)
    args = cli.parse_args()
    rebuild(args.source, args.output)
