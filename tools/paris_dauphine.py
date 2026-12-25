"""Two rows of river houses and the triangular pedestrian space on the island."""

import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, LIME
from paris_campus import perimeter, plans
from paris_plantes import Parterre
from paris_quais import band
from paris_ordres import LEAD, SLATE, PANE, WOOD, SHUTTER
from paris_paroisses import course
from paris_vosges import BRICK

CURB = (36, (182, 174, 157))
STRIP = (36, (156, 149, 137))
SAND = (36, (207, 183, 142), 5)
TERRACOTTA = (21, (169, 103, 77))
AWNINGS = ((4, (156, 61, 46)), (4, (214, 201, 170)), (4, (55, 81, 69)), (4, (95, 84, 66)))


class Triangle(Parterre):
    keep_bank = True

    def __init__(self, site):
        self.frame = Frame(*site["frame"])
        self.local, self.world = self.frame.local, self.frame.world
        self.rim = {}
        self.levels = site["controls"]
        # The western point ends before the two gatehouses. Never change
        # the carriageway, the quay or the retaining walls by the bridge.
        self.inside = sh.Polygon(
            [(-57.682, -22.831), (22.721, -30.261), (16.923, 24.521), (-57.82, -17.176)]
        )
        self.cutout = sh.transform(self.inside.buffer(1.13, join_style="mitre"), self.world)

    def height(self, u, v):
        c = self.levels
        return (
            c["court_centre"][1]
            + (c["court_sud"][1] - c["court_nord"][1]) * (v + 6) / 44
            - 0.00161 * (u + 12)
        )

    def floors(self, g):
        self.transition(g, CURB)
        outer = self.inside.buffer(-1.61, join_style="mitre")
        plaza = outer.buffer(-0.269, join_style="mitre")
        walk = sh.Polygon([(10, -26), (18, -26.769), (12.817, 19.454), (5.14, 15.29)])
        g.slab(self.inside.difference(outer), self.height, CURB)
        g.slab(outer.difference(plaza), self.height, STRIP)
        g.slab(plaza.difference(walk), self.height, SAND)
        g.slab(walk, self.height, CURB)


def bay(g, f, x, b, e, w, n, brick, style):
    r = min(0.784, w * 0.26)
    # Sills, lintels and ironwork belong to separate depth planes.
    for j in range(n):
        low = b + 4.686 + (e - b - 4.483) * j / n
        t = low + (e - b - 4.483) * 0.657 / n
        band(g, f, x - r - 0.128, x + r + 0.128, low - 0.159, t + 0.173, LIME, 0.128, MID)
        band(g, f, x - r, x + r, low, t, PANE, 0.176, FAR)
        g.beam(f(x, low, 0.218), f(x, t, 0.218), 0.071, LIME, CLOSE)
        g.beam(f(x - r, t - 0.72, 0.225), f(x + r, t - 0.72, 0.225), 0.062, LIME, CLOSE)
        if not brick and style % 3 == 0:
            for a in (-1, 1):
                u = x + (r + 0.316) * a
                band(g, f, u - 0.169, u + 0.169, low, t, SHUTTER, 0.18, MID)
        course(g, f, x - r - 0.191, x + r + 0.191, low - 0.14, 0.152, 0.338, LIME, MID)
        if j == 0 or j + 1 == n:
            g.beam(f(x - r, low + 0.812, 0.284), f(x + r, low + 0.812, 0.284), 0.074, SHUTTER, MID)
            for i in range(-3, 4):
                u = x + r * i * 0.31
                g.beam(f(u, low, 0.278), f(u, low + 0.837, 0.278), 0.055, SHUTTER, CLOSE)


def roof(g, poly, e, t, mat, style):
    # A setback on each cadastral lot generates a closed hip, including
    # the two steep pavilions opening on Pont Neuf. A second inset flattens
    # the upper pitch. All polygon edges are shared with the base.
    a = poly
    for d, ratio in ((1.317, 0.684), (1.72, 1.0)):
        b = a.buffer(-d, join_style="mitre")
        if b.is_empty or b.area < 0.21:
            b = a.buffer(-0.48, join_style="mitre")
        if b.is_empty:
            break
        band = a.difference(b)
        level = e + (t - e) * ratio if ratio < 1 else t

        def h(x, z):
            return level if b.boundary.distance(sh.Point(x, z)) < 0.00014 else e

        g.slab(band, h, mat)
        a, e = b, level
    g.slab(a, e, LEAD if style % 3 else mat)


def shop(g, f, x, b, r, k, shade):
    band(g, f, x - r, x + r, b - 0.48, b + 3.729, WOOD, 0.146, FAR)
    band(g, f, x - r + 0.132, x + r - 0.132, b + 0.352, b + 3.377, PANE, 0.189, FAR)
    g.beam(f(x, b + 0.17, 0.257), f(x, b + 3.512, 0.257), 0.139, SHUTTER, MID)
    if not shade:
        return
    fabric = AWNINGS[k % 4]
    # Bistro furniture is confined to the awning footprint. Keep both
    # carriageways and the narrow entrance between the pavilions open.
    if r > 0.91 and k % 2:
        u, v, _ = f(x, b, 1.121)
        g.post((u, v), 0.059, b - 0.361, b + 0.702, SHUTTER, MID, 7)
        g.post((u, v), 0.361, b + 0.686, b + 0.764, WARM, MID, 12)
        for side in (-1, 1):
            ux = x + side * 0.584
            l, rim = ux - 0.211, ux + 0.211
            g.beam(f(l, b + 0.432, 0.978), f(rim, b + 0.432, 0.978), 0.414, WOOD, MID, 0.094, True)
            for delta in (-0.163, 0.163):
                g.beam(
                    f(ux + delta, b - 0.29, 1.14),
                    f(ux + delta, b + 0.448, 0.816),
                    0.046,
                    SHUTTER,
                    CLOSE,
                )
                g.beam(
                    f(ux + delta, b - 0.29, 0.816),
                    f(ux + delta, b + 0.461, 1.14),
                    0.046,
                    SHUTTER,
                    CLOSE,
                )
            g.beam(
                f(ux + side * 0.187, b + 0.456, 0.78),
                f(ux + side * 0.187, b + 0.887, 0.78),
                0.053,
                SHUTTER,
                MID,
            )
            g.beam(
                f(ux + side * 0.187, b + 0.456, 1.172),
                f(ux + side * 0.187, b + 0.887, 1.172),
                0.053,
                SHUTTER,
                MID,
            )
            g.beam(
                f(ux + side * 0.187, b + 0.819, 0.744),
                f(ux + side * 0.187, b + 0.819, 1.207),
                0.049,
                WOOD,
                MID,
                0.143,
                True,
            )
    g.quad(
        f(x - r, b + 3.571, 0.166),
        f(x + r, b + 3.571, 0.166),
        f(x + r, b + 2.727, 1.77),
        f(x - r, b + 2.727, 1.77),
        fabric,
        MID,
    )
    band(g, f, x - r, x + r, b + 2.482, b + 2.74, fabric, 1.77, MID)
    for s in (-1, 1):
        u = x + r * s
        g.beam(f(u, b + 2.19, 0.18), f(u, b + 2.688, 1.76), 0.066, SHUTTER, CLOSE)


def dauphine(g, h, site):
    lots = plans(site)
    # Detect shared party walls before placing any windows or shop signs.
    block = (
        sh.union_all(list(lots.values()))
        .buffer(0.127, join_style="mitre")
        .buffer(-0.127, join_style="mitre")
    )
    for key, p in lots.items():
        i = int(key[-4:])
        center = p.centroid
        b = h["street"] if center.x < -57 else site["controls"]["court_centre"][1]
        top = h[("roof_" if "roof_" + key in h else "cover_") + key]
        gate = key in ("0245184839", "0245184847")
        brick = gate or i in (4838, 4846, 4852, 4857, 4835, 4831)
        wall = BRICK[i % 4] if brick else (STONE, LIME, WARM, STONE)[i % 4]
        e = top - (5.27 if gate else 3.579 + 0.253 * (i % 3))
        floors = max(2, min(6, round((e - b - 4.24) / 3.127)))
        shape = p.simplify(0.183)
        roof(g, shape, e, top, SLATE if i % 3 else LEAD, i)
        for a, c, f, w in perimeter(shape):
            # Nearby land parcels may share the same plane. Shorten only
            # the buried end of a wall in a deterministic way.
            g.wall(a, c, b - 1.621 - 0.008 * (i % 47), e, wall)
            if w < 1.53 or block.contains(sh.Point(f(w * 0.5, 0, 0.39)[:2])):
                continue
            n = max(1, round(w / (3.34 if gate else 2.894)))
            width = w / n
            public = sh.Polygon([(-80, -29), (35, -38), (26, 33), (-80, -22)]).contains(
                sh.Point(f(w * 0.5, 0, 0.91)[:2])
            )
            for y, r, tint in (
                (b + 4.13, 0.263, LIME),
                (e - 0.61, 0.207, WARM),
                (e - 0.121, 0.377, LIME),
            ):
                course(g, f, 0.07, w - 0.07, y, r, 0.325, tint)
            for s in (0.163, w - 0.163):
                g.beam(f(s, b - 0.312, 0.076), f(s, e - 0.021, 0.076), 0.18, LIME, FAR, 0.283)
            for j in range(n):
                x = width * (j + 0.5)
                shop(g, f, x, b, width * 0.452, i, public and i % 3 != 0 and not gate)
                bay(g, f, x, b, e, width, floors, brick, i)
                if brick:
                    u = width * j + 0.114
                    g.beam(f(u, b + 4.239, 0.091), f(u, e - 0.397, 0.091), 0.166, LIME, MID, 0.256)
                if n > 1 and (gate or j % 2 == 0):
                    # Dormer cheeks bridge the recess between glass and slate.
                    for sign in (-1, 1):
                        u = x + 0.697 * sign
                        g.quad(
                            f(u, e - 0.077, -0.243),
                            f(u, e + 1.96, -0.243),
                            f(u, e + 1.94, -1.84),
                            f(u, e - 0.084, -1.84),
                            LEAD,
                            MID,
                        )
                    band(g, f, x - 0.711, x + 0.711, e - 0.13, e + 1.958, LIME, -0.234, FAR)
                    band(g, f, x - 0.471, x + 0.471, e + 0.159, e + 1.624, PANE, -0.174, MID)
                    g.quad(
                        f(x - 0.772, e + 2.03, -0.143),
                        f(x + 0.772, e + 2.03, -0.143),
                        f(x + 0.774, e + 2.113, -1.87),
                        f(x - 0.774, e + 2.113, -1.87),
                        LEAD,
                        FAR,
                    )
            if w > 5.47 and i % 2 == 0:
                x, z, _ = f(1.83, e, -1.97)
                g.box(
                    x - 0.399,
                    z - 0.43,
                    x + 0.399,
                    z + 0.43,
                    e + 0.61,
                    top + 0.531,
                    TERRACOTTA,
                    cap=WARM,
                )
                g.box(x - 0.519, z - 0.552, x + 0.519, z + 0.552, top + 0.491, top + 0.719, LIME)
