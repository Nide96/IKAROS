"""Cour d'honneur of the Invalides, its covered galleries and the side courts.

The Dôme and the contiguous nave remain in the resident model. The outline
of the BD TOPO holes is simplified to the common axes of the arcade rows.
"""

from itertools import pairwise
from math import pi, cos, sin
import shapely as sh
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, SHADE, LIME
from paris_ordres import SLATE, SHUTTER, PANE, vault, column, tympanum
from paris_paroisses import course, offset
from paris_industrial import disc, pipe
from paris_eustache import arc
from paris_quais import band
from paris_eglises import roof
from paris_brongniart import hip
from paris_plantes import Parterre
from paris_campus import plans
from paris_palais import french_flag
from paris_statues import robed, bulb, frame
from paris_montmartre import lettering
from paris_portes import wreath

COBBLES = (41, (174, 160, 146), 0)
GRANITE = (41, (154, 142, 130), 0)
WALK = (41, (199, 189, 173), 0)
CAST = (43, (64, 76, 71))
GILT = (43, (190, 149, 73))
CHALK = (21, (220, 208, 183))
C = -0.69
NORTH = -211.527
SOUTH = -108.561
WIDTH = 32.219


class Honneur(Parterre):
    ground_ids = (5, 20)

    def __init__(self, site):
        self.setup(
            site,
            [
                C + x
                for x in (
                    -38.443,
                    -32.72,
                    -31.68,
                    -29.22,
                    -28.837,
                    -13.303,
                    -12.97,
                    -4.014,
                    4.014,
                    12.97,
                    13.303,
                    28.837,
                    29.22,
                    31.68,
                    32.72,
                    38.443,
                )
            ],
            [
                -231.6,
                -225.5,
                -213.7,
                -211.23,
                -208.78,
                -208.41,
                -178.71,
                -178.35,
                -141.72,
                -141.39,
                -111.93,
                -111.52,
                -108.993,
                -103.194,
            ],
        )

    def height(self, u, v):
        c = self.levels
        if v < NORTH:
            return c["court_north"][1] - 0.015 * (NORTH - v)
        return c["court_north"][1] + min(1, (v - NORTH) / (SOUTH - NORTH)) * (
            c["court_south"][1] - c["court_north"][1]
        )

    def floors(self, g):
        self.transition(g, COBBLES)
        for i, (l, r) in enumerate(pairwise(self.xx)):
            for j, (a, b) in enumerate(pairwise(self.zz)):
                mat = COBBLES
                if i in (0, 1, 13, 14) or j in (1, 2, 12):
                    mat = WALK
                elif i in (3, 5, 9, 11) or j in (4, 6, 8, 10):
                    mat = GRANITE
                g.slab(sh.box(l, a, r, b), self.height, mat)


def prism(g, f, a, c, back, front, b, t, mat=STONE, reach=FAR, cap=None):
    loop = [f(u, b, d)[:2] for u, d in [(a, back), (c, back), (c, front), (a, front)]]
    g.solid(loop, b, t, mat, reach, cap)


def balustrade(g, f, u, r):
    prism(g, f, u - r, u + r, -0.48, 0.085, 18.586, 18.906, WARM)
    prism(g, f, u - r, u + r, -0.354, 0.121, 19.561, 19.764, LIME)
    for k in range(-4, 5):
        d = u + k * r * 0.211
        g.beam(f(d, 18.831, -0.158), f(d, 19.609, -0.158), 0.153, LIME, CLOSE)


def roundel(g, f, u, h, d, r, mat):
    v = f(u, h, d)
    n = tuple(a - b for a, b in zip(v, f(u, h, d - 1)))
    disc(g, v, n, r, mat, MID, 18)


def eye(g, f, u, h):
    prism(g, f, u - 1.153, u + 1.153, -2.962, 0.047, h - 0.152, h + 2.803, STONE, MID)
    roundel(g, f, u, h + 1.27, 0.101, 0.779, SHUTTER)
    arc(g, f, u, h + 1.27, 0.746, 0.223, 0.201, LIME, MID, 18, True)
    g.beam(f(u, h + 0.472, 0.238), f(u, h + 2.032, 0.238), 0.09, CHALK, CLOSE)
    for s in (-1, 1):
        g.beam(f(u + s * 1.282, h + 2.39, 0.13), f(u, h + 3.174, 0.13), 0.264, LIME, MID)
    course(g, f, u - 1.29, u + 1.29, h + 0.077, 0.255, 0.461, LIME, MID)
    g.post(f(u, h + 2.877, -0.142)[:2], 0.109, h + 2.978, h + 3.673, LIME, CLOSE, 6)


def gallery(g, f, r, n, b, axis=0):
    """Two genuine open storeys and a walkable passage behind each pier."""
    w = 2 * r / n
    gap = w * 0.322
    inner = 4.914
    # Slab and soffit use a single volume each, never one box per bay.
    for y, t in [(18.108, 18.621), (26.407, 27.258)]:
        loop = [f(u, y, d)[:2] for u, d in [(-r, -inner), (r, -inner), (r, 0.117), (-r, 0.117)]]
        g.solid(loop, y, t, WARM, FAR, cap=(4, (198, 187, 172)), bottom=True)
        course(g, f, -r, r, t - 0.111, 0.382, 0.665, LIME)
    for low, spring, high in [(b - 1.02, 15.845, 18.113), (18.621, 24.229, 26.419)]:
        for i in range(n + 1):
            u = -r + i * w
            hw = w * 0.5 - gap
            x0, x1 = max(-r, u - hw), min(r, u + hw)
            prism(g, f, x0, x1, -1.207, 0, low, high, STONE)
            course(g, f, x0 - 0.087, x1 + 0.087, spring - 0.092, 0.278, 0.462, LIME, MID)
        for i in range(n):
            u = (i - n // 2) * w
            vault(g, f, u, spring, gap, 1.681, high, 1.207, CHALK, 10)
            if low > 17:
                balustrade(g, f, u, gap)
                if not axis or abs(u) > 9.31:
                    eye(g, f, u, 27.22)
            if not (axis == 1 and i == n // 2 and low < 17):
                back = offset(f, u, -inner + 0.12)
                band(
                    g,
                    back,
                    -0.928,
                    0.928,
                    max(low + 0.389, 10.497),
                    spring - 0.106,
                    SHUTTER,
                    0.086,
                    FAR,
                )
                band(
                    g,
                    back,
                    -0.741,
                    0.741,
                    max(low + 1.34, 11.378),
                    spring - 0.283,
                    PANE,
                    0.151,
                    MID,
                )
                g.beam(
                    back(0, spring - 3.428, 0.235),
                    back(0, spring - 0.16, 0.235),
                    0.061,
                    LIME,
                    CLOSE,
                )
    if axis:
        # Projecting frontispiece. The north door has a clear opening onto
        # the esplanade. Only the south niche contains the bronze effigy.
        tympanum(g, offset(f, 0, 1.14), 27.417, 8.107, 3.664, 0.94)
        course(g, f, -8.143, 8.143, 27.314, 0.573, 1.812, LIME)
        for u in (-7.16, -2.491, 2.491, 7.16):
            for d in (-0.271, 0.271):
                x, z, _ = f(u + d, 0, 1.065)
                column(g, x, z, b - 0.217, 18.026, 0.255, FAR, n=8)
                column(g, x, z, 18.633, 27.068, 0.235, FAR, n=8)
        roundel(g, f, 0, 28.947, 2.193, 0.762, CAST)
        arc(g, f, 0, 28.947, 0.755, 0.219, 2.286, LIME, FAR, 24, True)
        for k in range(12):
            a = pi * k / 6
            g.beam(
                f(0.531 * cos(a), 28.947 + 0.531 * sin(a), 2.235),
                f(0.685 * cos(a), 28.947 + 0.685 * sin(a), 2.235),
                0.077,
                GILT,
                CLOSE,
            )
        if axis < 0:
            prism(g, f, -1.448, 1.448, -1.42, 0.746, 18.599, 20.023, SHADE, FAR)
            robed(g, f(0, 20.016, -0.396), 4.09, pi, "saint", lean=-1, reach=MID, bronze=True)
            p = frame(pi, f(0, 23.941, -0.413))
            bulb(g, p, (0, 0, 0), (0.665, 0.327, 0.16), CAST, MID, 8, 4)
            bulb(g, p, (0, -0.041, 0.124), (0.439, 0.172, 0.165), CAST, MID, 7, 3)


def wall_bays(g, f, a, c, n, grand=False):
    for y in (17.726, 26.961):
        course(g, f, a, c, y, 0.358, 0.426, LIME)
    for i in range(n):
        u = a + (i + 0.5) * (c - a) / n
        for b, t in [(11.89, 16.79), (19.48, 24.894)]:
            band(g, f, u - 1.193, u + 1.193, b - 0.131, t + 0.18, CHALK, 0.122, MID)
            band(g, f, u - 0.917, u + 0.917, b, t, PANE, 0.224, FAR)
            g.beam(f(u, b, 0.291), f(u, t, 0.291), 0.106, LIME, CLOSE)
            g.beam(f(u - 1, t - 1.375, 0.341), f(u + 1, t - 1.375, 0.341), 0.089, LIME, CLOSE)
        if grand:
            eye(g, f, u, 27.216)


def invalides(g, h, site):
    footprint = max(next(iter(plans(site).values())).geoms, key=lambda q: q.area)
    if len(footprint.interiors) != 5:
        raise ValueError("Unexpected Invalides courtyard layout")
    b = site["controls"]["court_centre"][1]
    z = (NORTH + SOUTH) * 0.5
    # Roof intersections stay behind the church. The central entry is
    # continuous from the north façade through the arcade to the court.
    for s in (-1, 1):
        outer = -45.912 if s < 0 else 44.753
        f = lambda u, y, d=0: (C + s * (WIDTH - d), z + s * u, y)
        gallery(g, f, (SOUTH - NORTH) * 0.5, 21, b)
        a, c = sorted([outer, C + s * (WIDTH + 4.839)])
        g.box(a, NORTH, c, SOUTH, b - 3.73, 27.221, STONE, FAR)
        grade = h["roof_west" if s < 0 else "roof_east"]
        roof(
            g,
            False,
            NORTH - 0.33,
            SOUTH + 0.61,
            (abs(outer - (C + s * WIDTH)) + 0.58) * 0.5,
            27.26,
            grade,
            (outer + C + s * WIDTH) * 0.5,
            SLATE,
        )
        for v in (-196.4, -183.5, -146.48, -125.31):
            x = (outer + C + s * WIDTH) * 0.5 + s * 2.166
            g.box(x - 0.911, v - 0.511, x + 0.911, v + 0.511, 30.683, grade + 1.18, STONE, FAR)
            g.box(x - 1.061, v - 0.638, x + 1.061, v + 0.638, grade + 1.18, grade + 1.57, LIME, MID)
        for a1, b1 in [(NORTH, -166.92), (-153.59, SOUTH)]:
            wall_bays(g, lambda u, y, d=0: (outer + s * d, u, y), a1, b1, 9)
        x0, x1 = sorted((outer, 83.17 if s > 0 else -84.456))
        g.box(x0, -166.92, x1, -153.59, 7.18, 27.185, STONE)
        roof(g, True, x0, x1, 6.826, 27.19, 34.424, -160.255, SLATE)
        for t in (1, -1):
            f = lambda u, y, d=0: (u, -160.255 + t * (6.665 + d), y)
            wall_bays(g, f, x0, x1, 7)
        x2, x3 = sorted((x1 if s > 0 else x0, 95.896 if s > 0 else -97.709))
        g.box(x2, NORTH, x3, SOUTH, 7.11, 27.155, STONE)
        roof(
            g,
            False,
            NORTH - 0.311,
            SOUTH + 0.482,
            (x3 - x2) * 0.5 + 0.177,
            27.16,
            h["roof_side"],
            (x2 + x3) * 0.5,
        )
        for t in (-1, 1):
            f = lambda u, y, d=0: ((x2 if t < 0 else x3) + t * d, u, y)
            wall_bays(g, f, NORTH, SOUTH, 21)
    for sign, edge, back in ((1, SOUTH, -99.652), (-1, NORTH, -224.731)):
        f = lambda u, y, d=0: (C + u, edge - sign * d, y)
        gallery(g, f, WIDTH, 13, b, -sign)
        for s in (-1, 1):
            a, c = sorted((C + s * (2.144 if sign < 0 else 0), C + s * WIDTH))
            prism(g, f, a - C, c - C, -abs(edge - back), -4.839, 6.827, 27.18, STONE)
            u, v = sorted((s * WIDTH, s * 96.675))
            prism(g, f, u, v, -abs(edge - back), 0, 6.821, 27.18, STONE)
            wall_bays(g, f, *sorted((s * 45.62, s * 83.384)), 8)
        if sign < 0:
            prism(g, f, -2.146, 2.146, -abs(edge - back), -4.842, 16.667, 27.18, STONE)
            g.quad(
                f(-2.154, 16.667, -4.836),
                f(2.154, 16.667, -4.836),
                f(2.154, 16.667, -abs(edge - back)),
                f(-2.154, 16.667, -abs(edge - back)),
                WARM,
            )
        crest = h["roof_south" if sign > 0 else "roof_north"]
        roof(
            g,
            True,
            C - 97.036,
            C + 97.036,
            0.5 * abs(edge - back) + 0.351,
            27.263,
            crest,
            (edge + back) * 0.5,
            SLATE,
        )
        hip(
            g,
            C,
            (edge + back) * 0.5,
            9.392,
            abs(edge - back) * 0.5 - 0.12,
            4.291,
            3.583,
            27.29,
            crest + 2.85,
            SLATE,
        )
    outside = lambda u, y, d=0: (C + u, -224.731 - d, y)
    for s in (-1, 1):
        wall_bays(g, outside, *sorted((s * 9.161, s * 96.451)), 17, True)
        for x in (4.11, 7.489):
            column(g, C + s * x, -225.481, b - 0.946, 26.718, 0.681, FAR, n=10)
        g.box(C + s * 91.11 - 7.73, -229.32, C + s * 91.11 + 7.73, -211.58, 7.1, 27.429, STONE)
        hip(g, C + s * 91.11, -220.43, 7.941, 9.128, 3.006, 4.051, 27.433, 38.286, SLATE)
        wall_bays(g, offset(outside, s * 91.11, 4.627), -7.512, 7.512, 3, True)
    vault(g, outside, 0, 14.438, 2.131, 2.218, 17.55, 1.82, LIME)
    portail(g, outside)
    french_flag(g, C, -218.131, 38.29, 45.584, -0.29)


def portail(g, outside):
    """North portal. A curved moulding frames the equestrian relief."""

    def f(u, h, d=0):
        return outside(-u, h, d)

    def q(u, v, y):
        return f(u, y, v)

    def shape(x, y, d, w, h, r, mat=CHALK, reach=MID, n=10):
        bulb(g, q, (x, d, y), (w, r, h), mat, reach, n, 6)

    def line(path, radii, d, mat=CHALK, reach=MID):
        pipe(g, [f(u, y, d) for u, y in path], radii, mat, reach, 8, True)

    # Trabeation and recessed upper windows between the paired columns.
    for u in (-5.783, 0.0, 5.783):
        for h, t in [(19.61, 24.391)] if u == 0 else [(11.813, 15.731), (19.61, 24.391)]:
            r = 1.419 if not u else 1.113
            band(g, f, u - r, u + r, h, t, PANE, 0.29, FAR)
            for x in (u - r - 0.076, u + r + 0.076):
                g.beam(f(x, h - 0.16, 0.342), f(x, t + 0.127, 0.342), 0.209, LIME, MID)
            arc(g, f, u, t, r, 0.148, 0.409, LIME, MID, 15, rise=0.423)
            g.beam(f(u, h, 0.367), f(u, t, 0.367), 0.111, CHALK, MID)
            for i in (1, 2):
                k = h + (t - h) * i / 3
                g.beam(f(u - r, k, 0.373), f(u + r, k, 0.373), 0.086, LIME, CLOSE)
            course(g, f, u - r - 0.244, u + r + 0.244, h - 0.169, 0.244, 0.567, LIME, MID)
        for i in range(-5, 6):
            x = u + i * 0.241
            g.beam(f(x, 19.411, 0.649), f(x, 20.208, 0.649), 0.066, CAST, CLOSE)
        g.beam(f(u - 1.397, 20.221, 0.649), f(u + 1.397, 20.221, 0.649), 0.113, CAST, MID)
    for h, t, d, mat in [
        (17.41, 17.796, 0.577, LIME),
        (17.778, 18.181, 0.857, STONE),
        (25.175, 25.837, 0.936, WARM),
        (25.826, 26.317, 1.108, LIME),
        (26.286, 26.653, 1.461, CHALK),
    ]:
        prism(g, f, -9.327, 9.327, -0.417, d, h, t, mat)
    for s in (-1, 1):
        wreath(g, f, 3.027 * s, 18.551, 0.512, 0.336)
        for k in range(10):
            x = s * (0.298 + 0.929 * k)
            g.beam(f(x, 25.711, 0.966), f(x, 25.917, 1.168), 0.386, LIME, MID)
    spring = 26.586
    n = 42
    for i in range(n):
        a, b = pi * i / n, pi * (i + 1) / n

        def at(t, d):
            return f(9.84 * cos(t), spring + 9.127 * sin(t), d)

        g.tri(f(0, spring, 0.691), at(a, 0.691), at(b, 0.691), STONE, FAR)
        g.tri(f(0, spring, -1.617), at(b, -1.617), at(a, -1.617), WARM, FAR)
        g.quad(at(a, 0.691), at(a, -1.617), at(b, -1.617), at(b, 0.691), LIME, FAR)
    for r, w, d, mat in [
        (7.89, 0.368, 1.071, CHALK),
        (8.232, 1.207, 1.15, LIME),
        (9.405, 0.273, 1.333, WARM),
        (9.653, 0.297, 1.458, CHALK),
    ]:
        arc(g, f, 0, spring, r, w, d, mat, FAR, 42, rise=r - 0.736)
    # A sun at the crown and two laurel sprays on the arch.
    for i in range(1, 34):
        a = pi * i / 34
        u = 8.848 * cos(a)
        y = spring + 8.156 * sin(a)
        if i == 17:
            roundel(g, f, 0, y, 1.346, 0.273, GILT)
            for j in range(18):
                t = pi * j / 9
                g.beam(
                    f(0.293 * cos(t), y + 0.293 * sin(t), 1.366),
                    f(0.555 * cos(t), y + 0.555 * sin(t), 1.366),
                    0.063,
                    LIME,
                    CLOSE,
                )
        else:
            for s in (-1, 1):
                g.beam(
                    f(u, y, 1.215),
                    f(
                        u + 0.421 * sin(a) + s * 0.32 * cos(a),
                        y - 0.421 * cos(a) + s * 0.32 * sin(a),
                        1.269,
                    ),
                    0.14,
                    CHALK,
                    CLOSE,
                )
            shape(u, y, 1.272, 0.163, 0.137, 0.131, WARM, CLOSE, 7)
    prism(g, f, -2.974, 2.974, 0.622, 1.087, 26.612, 28.196, LIME, FAR)
    prism(g, f, -3.122, 3.122, 0.657, 1.309, 28.152, 28.366, CHALK, FAR)
    lettering(g, f, "LUDOVICUS MAGNUS", 27.582, 0.058, 1.123, CAST, CLOSE)
    for k in range(3):
        for s in (-1, 1):
            u = 2.24 - 0.179 * k
            g.beam(
                f(s * 0.143, 26.963 + 0.182 * k, 1.131),
                f(s * u, 26.963 + 0.182 * k, 1.131),
                0.046,
                WARM,
                CLOSE,
            )

    # Horse in profile. The far hind leg and the lifted foreleg are
    # sculpted on separate planes. Short locks give the mane its silhouette.
    shape(-0.197, 30.571, 0.991, 1.798, 0.744, 0.531, CHALK, n=15)
    shape(-1.309, 30.523, 0.986, 0.812, 0.838, 0.524, LIME, n=12)
    shape(1.134, 30.677, 0.992, 0.678, 0.771, 0.503, CHALK, n=12)
    line(
        [(1.149, 30.716), (1.127, 31.289), (1.57, 32.022), (2.218, 32.227)],
        [0.611, 0.59, 0.483, 0.279],
        0.966,
        LIME,
    )
    line([(2.114, 32.237), (2.422, 31.949), (2.517, 31.414)], [0.329, 0.346, 0.195], 1.158, CHALK)
    shape(2.521, 31.397, 1.16, 0.228, 0.186, 0.166, LIME)
    shape(2.444, 32.036, 1.457, 0.054, 0.049, 0.043, SHADE, CLOSE)
    for x in (2.064, 2.298):
        line([(x, 32.353), (x + 0.098, 32.738)], [0.111, 0.012], 1.102, LIME)
    for i in range(8):
        t = i / 7
        u = 0.729 + t * 1.299
        y = 31.529 + 1.014 * sin(t * 1.737)
        line(
            [(u, y), (u - 0.161, y - 0.109), (u - 0.28, y - 0.336)],
            [0.082, 0.128, 0.018],
            1.411,
            STONE,
            CLOSE,
        )
    for i, coords in enumerate(
        [
            [(-1.241, 30.573), (-1.012, 29.957), (-1.723, 29.389), (-0.773, 28.817)],
            [(-1.648, 30.623), (-1.692, 30.04), (-2.358, 29.358), (-2.283, 28.556)],
            [(1.073, 30.572), (1.478, 29.896), (1.102, 29.256), (1.048, 28.562)],
            [(1.203, 30.631), (1.763, 30.313), (2.397, 30.061), (2.108, 29.364)],
        ]
    ):
        d = 0.963 if i % 2 == 0 else 1.291
        line(coords, [0.373, 0.271, 0.154, 0.095], d, CHALK if i % 2 else WARM)
        x, y = coords[-1]
        shape(x + 0.046, y - 0.071, d, 0.144, 0.158, 0.121, STONE)
    for i in range(5):
        d = 0.128 * i
        line(
            [
                (-1.704, 30.914),
                (-2.276, 31.066 + d),
                (-2.759 - d, 30.717 + d),
                (-2.501 - d, 30.083),
                (-2.924 - d, 29.15 - 0.111 * i),
            ],
            [0.077, 0.116, 0.156, 0.114, 0.019],
            0.917 + d,
            LIME if i % 2 else STONE,
        )
    # Rider, riding boot, cape and reins.
    line(
        [(-0.416, 31.086), (-0.467, 31.737), (-0.491, 32.338)], [0.538, 0.412, 0.544], 1.067, CHALK
    )
    shape(-0.45, 33.016, 1.072, 0.348, 0.389, 0.286, CHALK)
    shape(-0.66, 33.094, 0.972, 0.369, 0.412, 0.342, WARM)
    shape(-0.141, 32.99, 1.126, 0.096, 0.073, 0.102, CHALK, CLOSE)
    line(
        [(-0.616, 31.484), (0.039, 31.076), (0.308, 30.127), (0.682, 30.031)],
        [0.321, 0.253, 0.123, 0.082],
        1.584,
        LIME,
    )
    line([(-0.517, 32.445), (-0.112, 31.817), (0.407, 31.643)], [0.196, 0.145, 0.096], 1.562, LIME)
    line(
        [(0.356, 31.656), (0.995, 31.163), (1.961, 31.115), (2.512, 31.424)],
        0.049,
        1.489,
        WARM,
        CLOSE,
    )
    for i in range(5):
        d = 0.163 * i
        line(
            [
                (-0.693, 32.397),
                (-1.112 - d, 32.571),
                (-1.389 - d, 32.326),
                (-1.291 - d, 31.248 + d * 0.29),
            ],
            [0.057, 0.154, 0.151, 0.072],
            1.114 + d * 0.45,
            LIME if i % 2 else CHALK,
        )
    # Reclining figures on the ledge to the sides of the dedication.
    for s in (-1, 1):
        shape(s * 4.716, 27.372, 0.912, 0.581, 0.595, 0.39, LIME)
        shape(s * 4.518, 28.16, 1.068, 0.29, 0.319, 0.272, CHALK)
        line(
            [(s * 4.971, 27.572), (s * 5.387, 26.994), (s * 6.452, 26.859)],
            [0.416, 0.357, 0.21],
            1.019,
            LIME,
        )
        line(
            [(s * 4.721, 27.623), (s * 4.111, 27.379), (s * 3.679, 27.773)],
            [0.151, 0.123, 0.089],
            1.257,
            CHALK,
        )
        line([(s * 3.037, 28.82), (s * 4.616, 26.839)], 0.065, 1.236, WARM)
