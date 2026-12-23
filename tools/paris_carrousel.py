"""Visible surface of the Place du Carrousel, including the two garden stairs.

Positions in local metres. The roof and stair origins are fitted independently.
The four road connections and the parterres are traced from the IGN ortho.
"""

from math import cos, hypot, pi, sin

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles import nearby, retile
from paris_halles_mesh import (
    CLOSE,
    FAR,
    LIME,
    MID,
    SHADE,
    STONE,
    WARM,
    circle,
    rectangle,
    sides,
)
from paris_industrial import Industrial, lathe
from paris_mandela import TerrainCut
from paris_statues import carrousel_figure

GRANITE = (41, (153, 145, 133), 1)
ROAD = (41, (80, 77, 74), 2)
GUTTER = (41, (70, 67, 63))
CURB = (36, (178, 169, 155))
ORIGINAL = (5, (175, 170, 155))
GLASS = (34, (106, 142, 152), 2)
MULLION = (43, (125, 141, 146))
RIM = (36, (138, 132, 119))
GARDEN = (31, (118, 146, 67), 22)
BOXWOOD = (31, (136, 155, 72), 22)
PRIVET = (6, (52, 72, 26))
BRONZE = (43, (55, 74, 70))
# Hand-modelled luminous glass. Material 7 belongs only to the 36-vertex
# bulb meshes indexed by the municipal point-light inventory in lamps.ikl.
LANTERN = (14, (255, 205, 127))
TRANSOM = (14, (236, 189, 124))


class Site(TerrainCut):
    def __init__(self, measure, inside, apron):
        self.s = measure
        frame = Frame(*measure["frame"])
        self.local, self.world = frame.local, frame.world
        self.rim = {}
        self.inside = inside
        self.cutout = sh.transform(inside.buffer(apron, join_style="mitre"), self.world)


def disc(radius):
    return sh.Polygon(circle((0, 0), radius, 112))


def road():
    # Kerbs flare into the junction. The two carriageways north of the
    # circle turn east. Those on the Seine side stay almost parallel.
    arms = []
    for sign, offsets in [
        (
            -1,
            [
                (-23.6, 30),
                (-17.8, 35.9),
                (-14.55, 39.6),
                (-12.66, 44.7),
                (-10.83, 50),
                (15.0, 50),
                (14.4, 44.8),
                (15.0, 40.3),
                (17.65, 36.4),
                (23.9, 30),
            ],
        ),
        (
            1,
            [
                (-24.0, 30),
                (-17.5, 36.75),
                (-14.45, 39.7),
                (-12.94, 43.2),
                (-12.15, 50),
                (13.1, 50),
                (13.4, 43.75),
                (15.0, 39.75),
                (18.2, 36.5),
                (24.0, 30),
            ],
        ),
    ]:
        arms.append(sh.Polygon([(x, z * sign) for x, z in offsets]))
    return sh.union_all([disc(39.62), *arms])


class Island(Site):
    def __init__(self, measure):
        self.road = road()
        # Keep the four endpoints of each kerb on the outer loop too.
        # Otherwise a triangle spanning the road would weld to the higher
        # footway at both ends instead of the two lower carriageway points.
        self.channel = self.road.buffer(-0.44, join_style="mitre")
        self.walk = self.road.buffer(3.12, join_style="mitre").difference(self.road)
        self.verge = self.road.difference(self.channel)
        inside = sh.union_all(
            [self.crop(p) for p in (self.walk, self.verge, self.channel)]
        )
        super().__init__(measure, inside, 2.38)

    @staticmethod
    def crop(p):
        return sh.clip_by_rect(p, -47, -49.35, 47, 49.35)

    def street(self, u, v):
        h, a, b = self.s["street"]
        return h + a * u + b * v

    def height(self, u, v):
        # No raised threshold where the approach roads leave the cut.
        if (
            abs(v) > 49
            and self.road.contains(sh.Point(u, v))
            and self.road.boundary.distance(sh.Point(u, v)) > 0.03
        ):
            return self.street(u, v)
        return self.street(u, v) + 0.134

    def crown(self, u, v):
        return self.s["roof"] - self.s["slope"] * max(abs(u), abs(v))

    def planting(self, u, v):
        # The four strips of turf sit behind the raised perimeter kerb.
        x = max(abs(u), abs(v))
        if x < 11.6:
            return self.crown(u, v) + 0.31
        return self.street(u, v) + 0.235 + 0.42 * min(1.0, (27.12 - hypot(u, v)) / 7.8)

    def floors(self, g):
        self.transition(g, ORIGINAL)
        # Keep the weather cover in the actual collision grid. Laser
        # echoes from the gallery below the glass are not street level.
        inner = rectangle(-7.52, -7.52, 7.52, 7.52)
        for a, b in sides(inner):
            g.slab(sh.Polygon([(0.0, 0.0), a, b]), self.crown, GLASS)
        lands = [(7.52, 0.0), (7.85, 0.07), (10.27, 0.115), (10.55, 0.15), (11.5, 0.31)]
        for (lo, lower), (hi, upper), mat in zip(
            lands[:-1], lands[1:], (MULLION, GRANITE, MULLION, RIM), strict=True
        ):
            # One terrain vertex on each joint so the shallow facets
            # have four distinct normals, even at grazing angles.
            def ledge(x, z, outer=hi, low=lower, high=upper):
                return self.crown(x, z) + (
                    low if max(abs(x), abs(z)) < outer - 0.01 else high
                )

            square = rectangle(-hi, -hi, hi, hi)
            for a, b in sides(square):
                p = sh.Polygon(
                    [a, b, tuple(np.array(b) * lo / hi), tuple(np.array(a) * lo / hi)]
                )
                g.slab(p, ledge, mat)
        outer = disc(27.12)
        g.slab(
            outer.difference(sh.box(-11.5, -11.5, 11.5, 11.5)), self.planting, GARDEN
        )
        kerb = disc(27.65)

        def lip(x, z):
            return self.street(x, z) + (0.235 if hypot(x, z) < 27.35 else 0.138)

        g.slab(kerb.difference(outer), lip, CURB)
        drain = disc(27.98)

        def gutter(x, z):
            return self.street(x, z) + (0.138 if hypot(x, z) < 27.8 else 0.0)

        g.slab(drain.difference(kerb), gutter, GUTTER)
        g.slab(self.crop(self.channel.difference(drain)), self.street, ROAD)

        def verge(x, z):
            return self.street(x, z) + (
                0.134 if self.road.boundary.distance(sh.Point(x, z)) < 0.03 else 0.0
            )

        g.slab(self.crop(self.verge), verge, CURB)
        g.slab(self.crop(self.walk), self.height, GRANITE)

    def hedge_height(self, x, z):
        r = hypot(x, z)
        return self.s["hedges"] - 0.062 * max(0.0, r - 14.0) - 0.007 * x

    def parterre(self, g):
        # The square and diamond hedges are taller than the triangular
        # fields beside them. Leave a narrow dark joint on both sides.
        box = sh.box(-11.56, -11.56, 11.56, 11.56)
        square = sh.box(-13.55, -13.55, 13.55, 13.55)
        diamond = sh.Polygon(circle((0, 0), 25.98, 4))
        frame = sh.union_all(
            [square, diamond.difference(diamond.buffer(-1.83, join_style="mitre"))]
        )
        outside = disc(26.87)
        border = outside.difference(disc(24.74))
        raised = frame.union(border).difference(box)
        fields = outside.difference(
            raised.buffer(0.115, join_style="mitre")
        ).difference(box)

        def hedge(shape, lower, mat):
            def top(x, z):
                return self.hedge_height(x, z) - lower

            for part in sh.get_parts(shape):
                if part.area < 0.1:
                    continue
                part = sh.orient_polygons(part)
                g.slab(part, top, mat)
                for loop in [part.exterior, *part.interiors]:
                    for a, b in sides(list(loop.coords)[:-1]):
                        g.quad(
                            (*a, self.planting(*a) - 0.21),
                            (*b, self.planting(*b) - 0.21),
                            (*b, top(*b)),
                            (*a, top(*a)),
                            PRIVET,
                        )

        hedge(raised, 0, PRIVET)
        hedge(fields, 0.174, BOXWOOD)

    def objects(self, g):
        self.parterre(g)
        # Slender dark rail immediately outside the clipped plants.
        for a, b in sides(circle((0, 0), 27.02, 80)):
            lo = self.street(*a) + 0.228
            g.post(a, 0.022, lo, lo + 0.589, BRONZE, CLOSE, 5)
            g.beam(
                (*a, lo + 0.569), (*b, self.street(*b) + 0.797), 0.031, BRONZE, CLOSE
            )
        # Rounded refuge islands continue the two native medians. Leave
        # the bus lanes clear all the way around both ends.
        for sign, offset, tip, edge in [(-1, 4.07, 1.3, 5.6), (1, 1.58, 1.3, 4.38)]:
            nose = [
                (tip + cos(a) * (edge - 0.55), sign * (42.52 - 1.94 * sin(a)))
                for a in np.linspace(0, pi, 17)
            ]
            loop = [*nose, (offset - edge, sign * 49.45), (offset + edge, sign * 49.45)]
            top = sh.Polygon(loop)

            def grade(x, z):
                return self.street(x, z) + 0.108

            g.slab(top, grade, CURB)
            for x, z in sides(loop):
                g.quad(
                    (*x, grade(*x) - 0.19),
                    (*z, grade(*z) - 0.19),
                    (*z, grade(*z)),
                    (*x, grade(*x)),
                    WARM,
                )
            for i in (-1, 1):
                x, z = tip + i * (edge - 1.41), sign * 43.9
                bottom = grade(x, z)
                g.post((x, z), 0.086, bottom, bottom + 1.49, BRONZE, FAR)
                g.post((x, z), 0.106, bottom + 1.31, bottom + 1.43, LIME, MID)
        # Cut stone studs mark the pedestrian crossings on both sides.
        for a in (0.345, 0.345 + pi):
            for along in (-2.46, 2.46):
                for r in np.linspace(28.7, 38.52, 10):
                    x, z = cos(a) * r - sin(a) * along, sin(a) * r + cos(a) * along
                    y = self.street(x, z)
                    g.solid(
                        rectangle_at(x, z, a, 0.23, 0.21),
                        y - 0.013,
                        y + 0.016,
                        STONE,
                        CLOSE,
                    )
        # Only the outer grille protrudes. The diagonal glazing bars are
        # flush with the four facets and are drawn in the glass material.
        for k in range(4):
            a = k * pi / 2

            def pos(i, d, h, a=a):
                return i * cos(a) - d * sin(a), d * cos(a) + i * sin(a), h

            for d in (7.84, 10.295, 11.37):
                h = self.crown(d, 0) + (0.10 if d < 8 else 0.159 if d < 11 else 0.345)
                g.beam(pos(-d, d, h), pos(d, d, h), 0.096, MULLION, MID, 0.074)
            for x in np.linspace(-9.85, 9.85, 29):
                g.beam(
                    pos(0.76 * x, 7.86, 8.179),
                    pos(x, 10.23, 8.109),
                    0.041,
                    MULLION,
                    CLOSE,
                    0.053,
                )
        # Low stone bollards follow the pedestrian side of the kerb.
        for side in (-1, 1):
            for a in np.linspace(-1.09, 1.09, 39):
                x, z = side * 41.42 * cos(a), 41.42 * sin(a)
                h = self.height(x, z)
                if self.road.distance(sh.Point(x, z)) < 0.64:
                    continue
                g.solid(
                    rectangle_at(x, z, a * side, 0.61, 0.61),
                    h - 0.058,
                    h + 0.643,
                    WARM,
                    cap=LIME,
                )
            for a in (-0.815, 0, 0.815):
                x, z = side * 42.04 * cos(a), 42.04 * sin(a)
                lantern(g, x, z, self.height(x, z))


def rectangle_at(x, z, a, w, d):
    return [
        (x + u * cos(a) - v * sin(a), z + u * sin(a) + v * cos(a))
        for u, v in rectangle(-w * 0.5, -d * 0.5, w * 0.5, d * 0.5)
    ]


def lantern(g, x, z, h):
    g.post((x, z), 0.115, h - 0.17, h + 5.43, BRONZE, FAR)
    lathe(
        g,
        x,
        z,
        [
            (h + dy, r)
            for dy, r in [
                (0, 0.255),
                (0.09, 0.26),
                (0.17, 0.198),
                (0.88, 0.169),
                (1, 0.19),
                (1.2, 0.116),
                (4.97, 0.104),
                (5.15, 0.21),
                (5.26, 0.105),
            ]
        ],
        BRONZE,
        MID,
    )
    g.post((x, z), 0.221, h + 5.29, h + 5.93, LANTERN, FAR, 6)
    lathe(
        g,
        x,
        z,
        [
            (h + dy, r)
            for dy, r in [
                (5.86, 0.303),
                (5.97, 0.33),
                (6.13, 0.14),
                (6.25, 0.078),
                (6.33, 0.102),
                (6.51, 0.017),
            ]
        ],
        BRONZE,
        FAR,
        8,
        True,
    )


class Stair(Site):
    """The west mouth opens at grade. No height-field cliff at the first step."""

    def __init__(self, measure, side):
        self.side = side
        self.w = measure["width"] * 0.5
        self.depth = measure["depth"]
        limit = (
            sh.box(-2.51, -6.18, 19.65, 7.42)
            if side == 1
            else sh.box(-2.51, -7.42, 19.65, 6.18)
        )
        super().__init__(measure, limit.buffer(0.89, quad_segs=3), 1.85)

    def height(self, u, v):
        return self.s["grade"]

    def floors(self, g):
        self.transition(g, ORIGINAL)
        h, foot, run = self.s["grade"], self.s["landing"], self.s["run"]
        w, end = self.w, self.depth
        outer = sh.box(0, -w - 0.22, end + 0.22, w + 0.22)
        g.slab(self.inside.difference(outer), h, ORIGINAL)
        # A continuous bed supports the flight. Its side and rear returns
        # meet the upper path under the stone retaining walls. Treads and
        # risers are part of the permanent collision geometry below.
        for a, b, lo, hi in [(0, run, h, foot), (run, end, foot, foot)]:

            def level(x, z, left=a, low=lo, high=hi):
                if abs(z) > w + 0.11:
                    return h
                return low if x == left else high

            g.slab(sh.box(a, -w, b, w), level, GRANITE)
            for sign in (-1, 1):
                g.slab(sh.box(a, sign * w, b, sign * (w + 0.22)), level, SHADE)
        for a, b in [(-w - 0.22, -w), (-w, w), (w, w + 0.22)]:
            g.slab(
                sh.box(end, a, end + 0.22, b),
                lambda x, z: h if x > end + 0.1 or abs(z) > w + 0.11 else foot,
                SHADE,
            )

    def objects(self, g):
        h, foot, run = self.s["grade"], self.s["landing"], self.s["run"]
        w, end = self.w, self.depth
        count = round((h - foot) / 0.163)
        for i in range(count):
            a, b = run * i / count, run * (i + 1) / count
            top = h - (h - foot) * i / count
            low = h - (h - foot) * (i + 1) / count
            g.slab(sh.box(a, -w, b, w), top, CURB)
            g.wall((b, -w), (b, w), low, top, WARM)
        for s in (-1, 1):
            z = s * (w + 0.201)
            g.box(-0.14, z - 0.23, end + 0.4, z + 0.23, foot - 0.09, h + 0.14, STONE)
            balustrade(g, (0, z), (end + 0.21, z), h)
            # Handrails below the parapets follow the pitch of each flight.
            z = s * (w - 0.174)
            g.strips(
                [
                    (-0.5, z, h + 0.89),
                    (0, z, h + 0.89),
                    (run, z, foot + 0.89),
                    (run + 0.5, z, foot + 0.89),
                ],
                0.054,
                BRONZE,
                FAR,
            )
            for t in (0, 0.25, 0.5, 0.75, 1):
                g.post(
                    (t * run, z),
                    0.028,
                    h + (foot - h) * t - 0.1,
                    h + (foot - h) * t + 0.9,
                    BRONZE,
                    MID,
                    6,
                )
        g.box(end, -w - 0.37, end + 0.42, w + 0.37, foot - 0.09, h + 0.14, STONE)
        balustrade(g, (end + 0.21, -w - 0.201), (end + 0.21, w + 0.201), h)
        # Dark recessed entrance at the surveyed lower landing. The
        # underground galleries themselves are outside the playable city.
        g.box(
            end - 0.031, -w + 0.14, end, w - 0.14, foot, foot + 2.67, (19, (25, 37, 43))
        )
        for z in (-0.175, 0.175):
            g.box(
                end - 0.196,
                z - 0.026,
                end - 0.152,
                z + 0.026,
                foot + 0.73,
                foot + 1.48,
                MULLION,
                CLOSE,
            )
            for y in (0.78, 1.43):
                g.box(
                    end - 0.163,
                    z - 0.022,
                    end - 0.031,
                    z + 0.022,
                    foot + y - 0.023,
                    foot + y + 0.023,
                    MULLION,
                    CLOSE,
                )
        g.box(
            end - 0.084,
            -w + 0.14,
            end - 0.038,
            w - 0.14,
            foot + 0.047,
            foot + 0.164,
            MULLION,
            MID,
        )
        for j in np.linspace(-w + 0.16, w - 0.16, 5):
            g.box(
                end - 0.106,
                j - 0.042,
                end - 0.033,
                j + 0.042,
                foot,
                foot + 2.72,
                BRONZE,
            )
        g.box(end - 0.19, -w + 0.04, end, w - 0.04, foot + 2.61, foot + 2.82, LIME)
        g.box(
            end - 0.119,
            -w + 0.25,
            end - 0.059,
            w - 0.25,
            foot + 2.414,
            foot + 2.47,
            TRANSOM,
            MID,
        )
        carrousel_figure(g, 16.44, 4.52 * self.side, h, self.side > 0)
        # The clipped hedge runs along the garden side of each flight.
        z = -self.side * (w + 1.61)
        g.box(-1.5, z - 0.93, end + 7.0, z + 0.93, h - 0.19, h + 1.16, PRIVET)


def balustrade(g, a, b, h):
    length = hypot(b[0] - a[0], b[1] - a[1])
    g.beam((*a, h + 0.15), (*b, h + 0.15), 0.53, STONE, FAR, 0.16, True)
    g.beam((*a, h + 1.019), (*b, h + 1.019), 0.526, LIME, FAR, 0.147, True)
    g.beam((*a, h + 0.908), (*b, h + 0.908), 0.438, WARM, MID, 0.082, True)
    for i, t in enumerate(np.linspace(0, 1, 1 + round(length / 0.41))):
        x, z = np.array(a) * (1 - t) + np.array(b) * t
        if t == 0 or t == 1 or i % 9 == 0:
            g.box(
                x - 0.239, z - 0.239, x + 0.239, z + 0.239, h + 0.121, h + 1.062, STONE
            )
        else:
            lathe(
                g,
                x,
                z,
                [
                    (h + dy, r)
                    for dy, r in [
                        (0.22, 0.131),
                        (0.31, 0.14),
                        (0.4, 0.094),
                        (0.63, 0.064),
                        (0.78, 0.117),
                        (0.88, 0.105),
                    ]
                ],
                LIME,
                MID,
                6,
            )


def carrousel(source, patch, study):
    sites = [Island(study), Stair(study["north"], 1), Stair(study["south"], -1)]
    footprint = sh.union_all([site.cutout for site in sites])
    tiles = []
    for i, layer, _, size, box, mesh in nearby(source, footprint.bounds):
        if layer != 0:
            continue
        size, box, mesh = patch.terrain(i, size, box, mesh)
        updated = mesh
        for site in sites:
            cut = site.cut(updated)
            if cut is not None:
                updated = cut
        if updated is not mesh:
            tiles.append((i, len(mesh), size, box, updated))
    if {t[0] for t in tiles} != {1768, 1769, 1832, 1833}:
        raise ValueError("Unexpected Carrousel tile footprint")
    paving = []
    for site in sites:
        floor = Industrial(site.world)
        site.floors(floor)
        paving.append(floor)
        g = Industrial(site.world)
        site.objects(g)
        patch.add(g)
    retile(paving[0], tiles, patch, *paving[1:])
