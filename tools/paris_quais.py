"""Rail floors, platforms and bonded ironwork for the Paris termini.

Track centres are idealised inside the surveyed halls. Supports stand on
the islands, leaving clear lanes above the tracks and the platform edges.
"""

from math import sqrt, cos, pi
from itertools import pairwise
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_rives import Square
from paris_halles_mesh import FAR, MID, CLOSE, TRIM, WARM, plane
from paris_ordres import LEAD, SKY, RIB
from paris_montmartre import wall_panel

STEEL = (43, (64, 81, 87))
RUST = (43, (90, 72, 61))
PANEL = (34, (61, 95, 111), 5)
TEAL = (43, (35, 73, 76))
GIRDER = (43, (112, 125, 124))
PAPER = (0, (228, 218, 191))
CONCRETE = (4, (174, 170, 160))
TRACK = (36, (96, 92, 87))
PAVE = (36, (158, 155, 147))
SOOT = (0, (42, 49, 54))
TICKET = (14, (244, 196, 115))


# The ground classifier occasionally followed the upper skin or a deck.
# Keep the outline inside the rail property and avoid flattening streets.
class RailBed(Square):
    # paris_pack uses 20 for the steep edges of the roof misclassified
    # as terrain. The entire affected area still passes the dry-tile check.
    ground_ids = (5, 20)

    def __init__(self, key, site):
        self.frame = Frame(*site["frame"])
        self.local, self.world = self.frame.local, self.frame.world
        self.rim = {}
        ctrl = site["controls"]
        if key == "nord":
            self.inside = sh.box(-67.4, -142.22, 67.17, 87.36)
            self.level = ctrl["court_rail"][1] + 0.14
        elif key == "est":
            self.inside = sh.box(-91.52, -89.61, 93.31, 141.62)
            self.level = ctrl["court_quay"][1] + 0.16
        elif key == "lazare":
            self.inside = sh.Polygon(
                [(-134.83, -135.52), (25.82, -194.92), (102.06, -6.67), (-102.63, -6.67)]
            )
            self.level = ctrl["court_rail"][1]
        elif key == "montpar":
            self.inside = sh.box(-72.68, 6.13, 82.01, 253.29)
            self.level = ctrl["court_garden"][1] - 12.41
        else:
            raise ValueError(key)
        self.cutout = sh.transform(self.inside.buffer(3.043, join_style="mitre"), self.world)

    def height(self, u, v):
        return self.level

    def floors(self, g):
        self.transition(g, PAVE)
        g.slab(self.inside, self.level, TRACK)


def band(g, f, a, b, h, t, mat, out=0.10, lod=MID):
    wall_panel(g, f, a, b, h, t, mat, out, lod)


def glass_grid(g, f, x0, x1, b, t, n, rows, mat=PANEL, trim=STEEL, d=0.1):
    band(g, f, x0, x1, b, t, mat, d, FAR)
    for i in range(1, n):
        x = x0 + (x1 - x0) * i / n
        band(g, f, x - 0.067, x + 0.067, b, t, trim, d + 0.064, MID)
    for i in range(1, rows):
        y = b + (t - b) * i / rows
        band(g, f, x0, x1, y - 0.064, y + 0.064, trim, d + 0.106, MID)


def pitch(g, f, u, b, w, h, rise, material=PANEL, trim=STEEL, n=9, depth=0.12, lod=FAR):
    """Segmental fan window with vertical glazing bars following the arch."""
    curve = lambda x: h + rise * sqrt(max(0, 1.0 - (x / w) ** 2))
    bounds = [-w * cos(i * pi / (2 * n)) for i in range(2 * n + 1)]
    for i, (a, c) in enumerate(pairwise(bounds)):
        g.quad(
            f(u + a, b, depth),
            f(u + c, b, depth),
            f(u + c, curve(c), depth),
            f(u + a, curve(a), depth),
            material,
            lod,
        )
        if i and i % 2 == 0:
            band(g, f, u + a - 0.058, u + a + 0.058, b, curve(a), trim, depth + 0.07, MID)
    band(g, f, u - w, u + w, h - 0.09, h + 0.09, trim, depth + 0.11, MID)
    g.strips([f(u + x, curve(x), depth + 0.16) for x in bounds], min(0.43, w * 0.075), trim, MID)
    for x in (-w, w):
        g.beam(
            f(u + x, b, depth + 0.16), f(u + x, h, depth + 0.16), min(0.43, w * 0.075), trim, MID
        )


def bed(g, origin, direction, length, width, b, rail=True, train=False):
    """Extruded curb, or ballasted twin rails with a terminal stop."""
    x0, z0 = origin
    f, _ = plane(origin, (x0 + direction[0], z0 + direction[1]))

    def p(u, v, h):
        return f(v, b + h, u)

    def part(a, c, d, e, t, s, mat, lod=FAR, cap=None):
        g.solid(
            [p(a, d, 0)[:2], p(a, e, 0)[:2], p(c, e, 0)[:2], p(c, d, 0)[:2]],
            b + t,
            b + s,
            mat,
            lod,
            cap,
        )

    if not rail:
        part(-width, width, 0, length, -0.11, 0.82, WARM, FAR, CONCRETE)
        for side in (-1, 1):
            u = side * (width - 0.32)
            g.quad(
                p(u - 0.085, 0, 0.837),
                p(u - 0.085, length, 0.837),
                p(u + 0.085, length, 0.837),
                p(u + 0.085, 0, 0.837),
                PAPER,
                MID,
            )
        return
    for u in (-0.7175, 0.7175):
        g.beam(p(u, 0, 0.165), p(u, length, 0.165), 0.087, GIRDER, MID, 0.13)
    for j in range(0, int(length), 2):
        a = j + 0.3
        g.quad(
            p(-1.23, a, 0.081),
            p(-1.23, a + 0.29, 0.081),
            p(1.23, a + 0.29, 0.081),
            p(1.23, a, 0.081),
            RUST,
            TRIM,
        )
    part(-1.21, 1.21, 0.36, 0.91, 0.01, 1.04, STEEL, MID)
    if not train:
        return
    # Short static rakes. Restrict the box to the hall and leave both exits clear.
    for j in range(min(5, int((length - 8) / 21))):
        a = 6 + j * 21
        c = a + 20.42
        part(-1.42, 1.42, a, c, 0.45, 3.54, (43, (185, 191, 191)), FAR, LEAD)
        part(-1.08, 1.08, a + 0.43, c - 0.43, 3.56, 3.79, RIB, MID)
        for side in (-1, 1):
            u = 1.44 * side
            g.quad(
                p(u, a + 0.36, 1.75),
                p(u, c - 0.36, 1.75),
                p(u, c - 0.36, 2.96),
                p(u, a + 0.36, 2.96),
                PANEL,
                MID,
            )
            g.quad(
                p(u, a, 1.47), p(u, c, 1.47), p(u, c, 1.71), p(u, a, 1.71), (43, (143, 42, 76)), MID
            )
            for i in range(8):
                v = a + 1.23 + i * 2.52
                g.quad(
                    p(u * 1.013, v, 1.73),
                    p(u * 1.013, v + 0.181, 1.73),
                    p(u * 1.013, v + 0.181, 2.99),
                    p(u * 1.013, v, 2.99),
                    RIB,
                    CLOSE,
                )
        if j == 0:
            g.quad(
                p(-1.16, a - 0.04, 2),
                p(1.16, a - 0.04, 2),
                p(1.16, a - 0.04, 3.3),
                p(-1.16, a - 0.04, 3.3),
                PANEL,
                MID,
            )


def tracks(g, a, z, length, b, n, pitch=13.0, parked=(), swap=False):
    for i in range(n):
        for j in (-1, 0, 1):
            u = a + pitch * (i + 0.315 * j)
            bed(
                g,
                (z, u) if swap else (u, z),
                (1, 0) if swap else (0, -1),
                length,
                pitch * 0.146,
                b,
                bool(j),
                j == 1 and i in parked,
            )


def span(g, a, b, width, low, top, color=STEEL, glazing=SKY, side=LEAD, steps=None, feet=None):
    """A two-slope train shed. Width is the full clear span in metres."""
    f, length = plane(a, b)
    count = steps or max(2, round(length / 13.6))

    def p(u, v, y):
        return f(v, y, u)

    r = width * 0.5

    def h(u):
        return top - abs(u / r) * (top - low)

    for sign in (-1, 1):
        for a1, b1, mat in ((0, 0.12, side), (0.12, 0.62, glazing), (0.62, 1.0, side)):
            u, v = a1 * r * sign, b1 * r * sign
            g.quad(
                p(u, 0, h(u)),
                p(u, length, h(u)),
                p(v, length, h(v)),
                p(v, 0, h(v)),
                mat,
                FAR,
                ((u, 0), (u, length), (v, length), (v, 0)),
            )
        for j in range(1, max(2, int(r / 2.1))):
            u = r * sign * j / max(2, int(r / 2.1))
            g.beam(p(u, 0, h(u) + 0.09), p(u, length, h(u) + 0.09), 0.147, color, MID)
        u = sign * (r - 0.16)
        g.beam(p(u, 0, low), p(u, length, low), 0.32, color, FAR, 0.43)
    g.beam(p(0, 0, top + 0.07), p(0, length, top + 0.07), 0.27, color, FAR)
    for k in range(count + 1):
        v = 0.19 + (length - 0.38) * k / count
        t = low - 0.83
        g.beam(p(-r, v, t), p(r, v, t), 0.20, color, MID)
        for sign in (-1, 1):
            g.beam(p(sign * r, v, low), p(0, v, top), 0.29, color, FAR)
            if feet is not None:
                x, z, _ = p(sign * (r - 0.44), v, low)
                g.post((x, z), 0.247, feet - 0.36, low, color, FAR, 6)
            for j in range(4):
                x = r * sign * j / 4
                x2 = x + sign * r / 4
                g.beam(p(x, v, h(x)), p(x2, v, t), 0.11, color, MID)
                if j or sign == 1:
                    g.beam(p(x, v, t), p(x, v, h(x)), 0.09, color, MID)
        if k == count:
            continue
        for sign in (-1, 1):
            for j in (1, 2, 3):
                w = v + (length - 0.38) / count * j / 4
                g.beam(p(0, w, top + 0.05), p(sign * r, w, low + 0.05), 0.10, color, MID)
