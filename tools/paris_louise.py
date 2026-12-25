"""Fountain, retaining wall and central stairs below the Sacré-Cœur parvis."""

from itertools import pairwise
from math import cos, pi, sin

import numpy as np
import shapely as sh
from paris_halles_mesh import CLOSE, FAR, LIME, MID, SHADE, STONE, WARM, plane
from paris_industrial import disc, lathe, pipe
from paris_plantes import Parterre
from paris_stravinsky import SPRAY, water_plane

FRAME = (3938.2468, -3168.68, -0.1343)
PATH = (36, (195, 184, 158))
SIDE = (36, (178, 170, 152))
GRASS = (31, (101, 141, 62), 22)
IRON = (43, (51, 72, 65))
WATER = (29, (54, 105, 117), 2)
MOSS = (21, (145, 132, 100))
MASONRY = (21, (207, 193, 166), 250)
TOP = 83.705
BASIN = 75.13
# Each measured flight is split in two by a level rest. Step counts use
# the mapped stairways. The bottom of a flight is also a terrain vertex.
PROFILE = (
    (-24.64, 88.583),
    (-23.13, 88.583),
    (-17.58, 86.283),
    (-15.84, 86.283),
    (-10.33, 83.814),
    (-8.14, TOP),
    (-6.224, TOP),
    (-4.99, BASIN),
    (7.0, BASIN),
    (15.77, BASIN),
    (27.92, 71.125),
    (29.54, 71.125),
    (41.55, 66.795),
    (46.96, 66.56),
    (58.92, 62.64),
    (60.59, 62.64),
    (72.5, 58.534),
    (76.0, 58.46),
)


class Louise(Parterre):
    ground_ids = (5, 20)

    def __init__(self):
        self.setup(
            {"frame": FRAME, "controls": {}},
            [
                -19.49,
                -14.92,
                -12.1,
                -11.83,
                -7.39,
                -7.15,
                -7.0,
                -4.1,
                -0.61,
                3.8,
                5.77,
                6.14,
                7.15,
                7.39,
                11.83,
                12.1,
                14.92,
                19.49,
            ],
            [z for z, _ in PROFILE],
        )

    def height(self, u, v):
        zz, yy = zip(*PROFILE, strict=True)
        height = float(np.interp(v, zz, yy))
        # Taper the outer planted shoulders into the existing tree bases.
        return height + 0.724 * float(np.clip((abs(u) - 7) / 9, 0, 1)) * max(
            0.0, 1.0 - abs(v + 17.58) / 6.0
        )

    def floors(self, g):
        self.transition(g, PATH)
        for l, r in pairwise(self.xx):
            x = (l + r) / 2
            for z, t in pairwise(self.zz):
                mat = PATH
                if z >= 15.77 and not (z >= 41.55 and t <= 46.96) and t <= 72.5:
                    mat = GRASS if abs(x) < 7.15 or abs(x) > 12.1 else SIDE
                elif -23.13 <= z and t <= -10.33 and abs(x + 0.61) > 6.38:
                    mat = GRASS
                g.slab(sh.box(l, z, r, t), self.height, mat)


def steps(g, x, z, t, half, n, y, low):
    def p(i):
        return z + (t - z) * i / n, y + (low - y) * i / n + 0.032

    for i in range(n):
        a, b = p(i)
        c, d = p(i + 1)
        g.quad(
            (x - half, a, b),
            (x - half, c, b),
            (x + half, c, b),
            (x + half, a, b),
            LIME if i % 7 else STONE,
            FAR,
        )
        g.wall((x - half, c), (x + half, c), d - 0.033, b, WARM, FAR)
    for edge in (x - half - 0.104, x + half + 0.104):
        g.beam(
            (edge, z, y + 0.184), (edge, t, low + 0.184), 0.19, STONE, FAR, 0.39, True
        )
        g.beam((edge, z, y + 0.352), (edge, t, low + 0.352), 0.247, LIME, MID, 0.084)
        g.beam((edge, z, y + 1.084), (edge, t, low + 1.084), 0.055, IRON, MID)
        for i in np.linspace(0, n, 1 + round(n / 4)):
            a, b = p(i)
            g.beam((edge, a, b + 0.261), (edge, a, b + 1.076), 0.039, IRON, CLOSE)


def apse(g, f):
    """Recessed shell. The opening has no flat glass or backing wall."""
    r = 2.53
    spring = 79.456
    crown = 82.983
    for a, b in pairwise(np.linspace(0.0, pi, 17)):

        def hollow(alpha, beta):
            return f(
                -r * cos(alpha) * cos(beta),
                spring + r * sin(beta),
                -1.837 * sin(alpha) * cos(beta),
            )

        # Horizontal semicircle, diminishing towards the crown.
        for j in range(7):
            lo, hi = j * pi / 14, (j + 1) * pi / 14
            g.quad(
                hollow(a, lo),
                hollow(b, lo),
                hollow(b, hi),
                hollow(a, hi),
                (WARM, STONE, SHADE, STONE)[j % 4],
                FAR,
            )
        for j in range(6):

            def lower(q, h):
                return f(-r * cos(q), h, -1.837 * sin(q))

            h = BASIN + (spring - BASIN) * j / 6
            top = BASIN + (spring - BASIN) * (j + 1) / 6
            g.quad(
                lower(a, h),
                lower(b, h),
                lower(b, top),
                lower(a, top),
                STONE if j % 2 else WARM,
                FAR,
            )

        def arc(q, radius, d=0.0):
            return f(-radius * cos(q), spring + radius * sin(q), d)

        def lintel(q):
            return f(-3.014 * cos(q), crown)

        g.quad(arc(a, r), arc(b, r), arc(b, 3.014), arc(a, 3.014), MASONRY, FAR)
        g.quad(arc(a, 3.014), arc(b, 3.014), lintel(b), lintel(a), STONE, FAR)
        g.beam(arc(a, r + 0.071, 0.03), arc(b, r + 0.071, 0.03), 0.108, LIME, CLOSE)
        g.beam(arc(a, r, 0.031), arc(a, 3.014, 0.016), 0.031, SHADE, CLOSE)
        g.beam(hollow(a, 0), hollow(a, pi / 14), 0.04, LIME, CLOSE)
    for left, right in ((-3.014, -r), (r, 3.014)):
        g.quad(
            f(left, BASIN),
            f(right, BASIN),
            f(right, spring),
            f(left, spring),
            LIME,
            FAR,
        )
    # The fountain spout faces the pool. The bowl and spill are below
    # the spring, with an open space above the rim.
    centre = f(0, BASIN, -0.686)
    lathe(
        g,
        *centre[:2],
        [
            (75.18, 0.864),
            (75.68, 0.74),
            (76.493, 0.481),
            (76.798, 0.744),
            (77.16, 1.076),
            (77.283, 1.102),
        ],
        MOSS,
        FAR,
        16,
        True,
    )
    lathe(g, *centre[:2], [(77.256, 1.16), (77.411, 1.128)], STONE, MID, 16)
    lathe(g, *centre[:2], [(77.276, 1.045), (77.386, 1.05)], WATER, CLOSE, 16, True)
    normal = np.subtract(f(0, 0, 1), f(0, 0))
    disc(g, f(0, 79.212, -1.716), normal, 0.477, LIME, MID, 14)
    disc(g, f(0, 79.212, -1.663), normal, 0.29, SHADE, MID, 12)
    g.beam(f(0, 79.161, -1.756), f(0, 79.161, -1.187), 0.238, MOSS, MID)
    pipe(
        g,
        [
            f(0, 79.15 - 1.828 * t * t, -1.16 + 0.495 * t)
            for t in np.linspace(0.0, 1.0, 7)
        ],
        0.063,
        SPRAY,
        CLOSE,
        6,
    )
    for x in (-0.43, -0.166, 0.152, 0.398):
        pipe(
            g,
            [
                f(x, 77.384 - 2.067 * t * t, 0.4 + 0.574 * t - x * x * 0.3)
                for t in np.linspace(0.0, 1.0, 6)
            ],
            0.032,
            SPRAY,
            CLOSE,
            5,
        )
    for y, width in ((81.916, 0.312), (82.293, 0.545), (82.561, 0.404)):
        g.beam(
            f(-width * 0.5, y, 0.097),
            f(width * 0.5, y, 0.097),
            0.283,
            WARM,
            MID,
            0.328,
            True,
        )


def terrace(g):
    # Straight bays tangent to the central arc. The hill drops inside the
    # retaining wall. Join the terrace cap exactly to the upper pavement.
    stations = (-19.49, -16.3, -13.7, -10.59, -3.53, 3.53, 10.59, 13.7, 16.3, 19.49)
    impacts = []

    def front(x):
        return x, -0.447 - x * x / 104.0

    for a, b in pairwise(stations):
        l, r = front(a), front(b)
        point, w = plane(l, r)

        def f(u, h, d=0.0, point=point, w=w):
            return point(u + w * 0.5, h, d)

        if abs(a + b) < 15:
            apse(g, f)
            impacts.append(f(0, 75.357, 0.955)[:2])
            for s in (-1, 1):
                g.quad(
                    f(s * 3.014, BASIN),
                    f(s * w * 0.5, BASIN),
                    f(s * w * 0.5, 82.983),
                    f(s * 3.014, 82.983),
                    MASONRY,
                    FAR,
                )
        else:
            g.wall(l, r, BASIN, 82.983, STONE, FAR)
        g.wall(l, r, 82.983, TOP, MASONRY, FAR)
        # Keep the entire footprint dry above and behind the shell.
        g.quad((a, -6.224, TOP), (*l, TOP), (*r, TOP), (b, -6.224, TOP), PATH, FAR)
        for h, hgt, d in (
            (82.955, 0.168, 0.113),
            (83.535, 0.23, 0.164),
            (83.779, 0.18, 0.116),
            (84.764, 0.182, 0.098),
        ):
            g.beam(
                f(-w * 0.5, h, 0.041), f(w * 0.5, h, 0.041), d * 2, LIME, FAR, hgt, True
            )
        for i in range(1, round(w / 0.525)):
            x, z, _ = point(w * i / round(w / 0.525), TOP)
            lathe(
                g,
                x,
                z,
                [(83.87, 0.124), (84.13, 0.14), (84.435, 0.065), (84.693, 0.123)],
                STONE,
                MID,
                6,
            )
        g.beam(
            point(0.066, 75.16, 0.093), point(0.066, 83.61, 0.093), 0.493, MASONRY, FAR
        )
        for h in np.arange(75.84, 82.93, 0.612):
            g.beam(
                point(-0.28, h, 0.091), point(0.32, h, 0.091), 0.49, LIME, CLOSE, 0.054
            )
        x, z, _ = point(0, TOP)
        g.box(
            x - 0.231,
            z - 0.231,
            x + 0.231,
            z + 0.231,
            TOP,
            84.914,
            STONE,
            FAR,
            cap=LIME,
        )
    for x in (-19.49, 19.49):
        g.wall((x, -6.224), front(x), BASIN, TOP, STONE, FAR)
    # Lip from the survey footprint, with a circular apron at each return.
    outer = [
        (-17.04, -3.514),
        (-17.14, 2.526),
        (-16.339, 3.886),
        (-15.09, 4.087),
        (-14.99, 4.642),
        (-11.29, 5.124),
        (-5.243, 6.466),
        (0, 6.807),
        (5.36, 6.411),
        (10.81, 5.144),
        (14.612, 4.436),
        (15.3, 3.806),
        (16.725, 2.908),
        (16.754, -3.514),
    ]
    water_plane(g, sh.Polygon(outer), 75.357, impacts, WATER)
    for a, b in pairwise(outer):
        g.beam((*a, 75.329), (*b, 75.329), 0.35, LIME, FAR, 0.431, True)


def square(g):
    terrace(g)
    for j in (1, 3):
        (z, y), (t, h) = PROFILE[j : j + 2]
        steps(g, -0.61, z, t, 5.66, 17, y, h)
    for j in (9, 11, 13, 15):
        (z, y), (t, h) = PROFILE[j : j + 2]
        for x in (-9.61, 9.61):
            steps(g, x, z, t, 2.22, 31, y, h)
