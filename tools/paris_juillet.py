"""Opéra Bastille and the pedestal of the Colonne de Juillet.

The ground classification follows a ramp up into the former steps. Recover
the pavement from both sides of the entrance with the existing balcony datum.
"""

from itertools import pairwise
from math import sin, pi
import shapely as sh
from paris_halles_mesh import FAR, MID, CLOSE, TRIM, STONE, WARM, LIME
from paris_montmartre import lettering
from paris_ordres import COPPER, PANE
from paris_quais import band, glass_grid
from paris_statues import frame, block, bulb
from paris_industrial import disc, lathe, pipe
from paris_eustache import arc
from paris_plantes import Parterre

DARK = (43, (51, 77, 64))
LIGHT = (43, (116, 148, 123))
SLAB = (36, (171, 164, 151))
IRON = (43, (38, 49, 59))
SILVER = (43, (145, 161, 167))
WHITE = (0, (228, 229, 219))


class Opera(Parterre):
    ground_ids = (5, 20)

    def __init__(self, site):
        self.setup(
            site,
            (-9.31, -4.47, -2.61, 1.64, 5.86, 10.06, 14.31, 16.74, 21.44),
            (-116.73, -111.93, -109.09, -106.14, -103.23, -100.37, -97.39, -94.5, -91.33, -86.41),
        )

    def height(self, u, v):
        # No class-2 returns from the middle of the steps are used as pavement.
        t = max(0, min(1, (v + 112) / 17))
        cross = max(0, min(1, (u - 8.0) / 13.5))
        return self.levels["street"][1] + 0.183 * t - 0.23 * cross * t + 0.004 * min(v + 112, 0)

    def floors(self, g):
        self.transition(g, SLAB)
        for i, (l, r) in enumerate(pairwise(self.xx)):
            for j, (a, b) in enumerate(pairwise(self.zz)):
                mat = (36, (158, 155, 148)) if i in (0, 7) or j == 1 else SLAB
                g.slab(sh.box(l, a, r, b), self.height, mat)


def relief(g, p, sign):
    """Walking lion, the projecting foreleg and the recessed far paws."""

    # The long axis is the line of the pedestal. Use a much shallower
    # scale perpendicular to it so the relief remains embedded in bronze.
    def q(u, v, y):
        return p(u * sign, 3.319 + 0.318 * v, y + 16.087)

    def form(x, y, z, a, b, c, mat=COPPER, reach=MID, n=10):
        bulb(g, q, (x, z, y), (a, c, b), mat, reach, n, 6)

    def stroke(points, radii, depth, mat=COPPER, reach=MID):
        pipe(g, [q(u, depth, y) for u, y in points], radii, mat, reach, 8, True)

    # The back slopes down after the haunch. Model its two shoulders
    # separately so the transition survives raking light at sunset.
    form(-0.26, 1.161, 0.153, 1.116, 0.436, 0.69, n=15)
    form(0.467, 1.263, 0.187, 0.624, 0.369, 0.539, n=13)
    form(0.692, 1.036, 0.257, 0.396, 0.491, 0.471, LIGHT)
    form(-0.756, 1.009, 0.156, 0.398, 0.487, 0.659)
    form(-1.247, 1.247, 0.233, 0.614, 0.641, 0.674, LIGHT, n=14)
    form(-1.802, 1.264, 0.366, 0.441, 0.438, 0.623, n=13)
    form(-2.086, 1.157, 0.454, 0.274, 0.197, 0.523, LIGHT)
    form(-2.206, 1.261, 0.971, 0.115, 0.074, 0.082, DARK, CLOSE)
    form(-2.021, 1.369, 0.903, 0.047, 0.044, 0.089, DARK, TRIM)
    form(-1.774, 1.558, 0.867, 0.122, 0.148, 0.176, LIGHT, CLOSE)
    stroke([(-2.267, 1.074), (-2.063, 1.048), (-1.944, 1.066)], 0.023, 0.932, DARK, CLOSE)
    stroke(
        [(-2.149, 1.078), (-2.083, 0.953), (-2.148, 0.896)],
        [0.064, 0.049, 0.021],
        0.701,
        LIGHT,
        CLOSE,
    )
    # A sweeping mane, with secondary ridges along the cheek.
    for i in range(12):
        t = i / 11
        x = -1.928 + 0.991 * t
        y = 1.417 + 0.247 * sin(pi * t)
        d = 0.871 + 0.141 * sin(i * 1.961)
        stroke(
            [
                (x, y),
                (x - 0.087, y - 0.154),
                (x + 0.012, y - 0.433),
                (x - 0.028, y - 0.572),
                (x + 0.11, y - 0.766 + 0.132 * sin(i)),
            ],
            [0.043, 0.116, 0.093, 0.069, 0.009],
            d,
            LIGHT if i % 3 else COPPER,
            CLOSE,
        )
    stroke(
        [(-1.641, 1.747), (-1.378, 1.862), (-1.087, 1.788), (-0.873, 1.601)],
        [0.073, 0.076, 0.084, 0.031],
        0.584,
        LIGHT,
        CLOSE,
    )
    # Four distinct footfalls. Taper the wrist and ankle into a wide paw.
    limbs = [
        ([(-1.117, 0.954), (-1.307, 0.541), (-1.551, 0.182), (-1.694, 0.118)], 0.166),
        ([(0.387, 1.14), (0.133, 0.738), (0.361, 0.352), (0.203, 0.127)], 0.209),
        ([(-0.91, 1.157), (-0.497, 0.841), (-0.498, 0.441), (-0.475, 0.122)], 0.561),
        ([(0.658, 1.221), (0.729, 0.834), (1.229, 0.459), (1.201, 0.117)], 0.583),
    ]
    for i, (path, d) in enumerate(limbs):
        mat = LIGHT if i > 1 else COPPER
        stroke(path, [0.238, 0.174, 0.071, 0.061], d, mat)
        u, y = path[-1]
        form(u - 0.095, 0.093, d, 0.171, 0.09, 0.241, mat)
        for k in range(3):
            form(u - 0.221 + 0.041 * k, 0.078, d + 0.071 * k, 0.048, 0.061, 0.159, LIGHT, TRIM, 7)
    stroke(
        [
            (0.671, 1.356),
            (0.972, 1.209),
            (1.286, 1.017),
            (1.649, 0.954),
            (1.953, 0.972),
            (2.176, 1.119),
            (2.302, 1.337),
        ],
        [0.089, 0.082, 0.071, 0.062, 0.047, 0.04, 0.031],
        0.367,
    )
    stroke(
        [(2.157, 1.094), (2.262, 1.338), (2.381, 1.501)], [0.046, 0.106, 0.017], 0.43, LIGHT, CLOSE
    )
    g.beam(q(-2.601, 0.37, -0.026), q(2.612, 0.37, -0.026), 0.089, LIGHT, MID, 0.123)


def socle(g):
    # Keep the entire footprint inside the top round step (radius 7.79),
    # including the square corners and the depth of the bronze portraits.
    # The resident plinth is rotated about 45 degrees from the opera.
    angle = pi / 4 - 0.011
    p = frame(angle, (-21.913, -170.264, 0))
    block(g, p, -4.981, 4.981, -4.981, 4.981, 13.178, 13.356, STONE, FAR)
    block(g, p, -4.686, 4.686, -4.686, 4.686, 13.356, 14.698, LIME, FAR)
    block(g, p, -4.928, 4.928, -4.928, 4.928, 14.698, 14.961, STONE, FAR)
    block(g, p, -4.261, 4.261, -4.261, 4.261, 14.961, 15.284, DARK, FAR)
    for j in range(4):
        p = frame(angle + pi * j / 2, (-21.913, -170.264, 0))
        f = lambda u, h, d=0: p(u, 4.686 + d, h)
        normal = [b - a for a, b in zip(p(0, 0, 0), p(0, 1, 0))]
        for i in range(-4, 5):
            u = i * 1.018
            disc(g, p(u, 4.75, 13.998), normal, 0.446, DARK, FAR, 16)
            arc(g, f, u, 13.998, 0.373, 0.068, 0.121, COPPER, MID, 16, True)
            bulb(g, p, (u, 4.811, 14.015), (0.139, 0.061, 0.182), LIGHT, CLOSE, 7, 4)
            bulb(g, p, (u, 4.812, 13.788), (0.224, 0.083, 0.073), COPPER, TRIM, 9, 4)
            bulb(g, p, (u + 0.032, 4.817, 13.877), (0.097, 0.107, 0.116), LIGHT, CLOSE, 8, 4)
            bulb(g, p, (u - 0.126, 4.827, 13.981), (0.071, 0.077, 0.042), LIGHT, TRIM, 7, 4)
            bulb(g, p, (u + 0.032, 4.839, 14.116), (0.156, 0.09, 0.076), COPPER, CLOSE, 9, 4)
            g.beam(p(u - 0.196, 4.825, 13.716), p(u + 0.196, 4.825, 13.716), 0.037, LIGHT, CLOSE)
            if i < 4:
                band(g, f, u + 0.455, u + 0.563, 13.388, 14.63, WARM, 0.052, MID)
        for y, w, d, mat in [
            (15.57, 3.87, 3.958, DARK),
            (18.247, 3.34, 3.414, LIGHT),
            (20.52, 3.754, 3.841, DARK),
            (21.64, 3.533, 3.591, LIGHT),
        ]:
            g.beam(p(-w, d, y), p(w, d, y), 0.22, mat, FAR, 0.157)
        if j % 2 == 0:
            relief(g, p, 1 if j == 0 else -1)
        else:
            for i in range(10):
                length = 2.451 - 0.171 * ((i * 3) % 4)
                band(
                    g,
                    lambda u, y, d: p(u, d, y),
                    -length,
                    length,
                    16.183 + 0.14 * i,
                    16.231 + 0.14 * i,
                    LIGHT,
                    3.359,
                    TRIM,
                )
        for i in (-1, 0, 1):
            u = i * 1.942
            g.strips(
                [
                    p(u + t * 0.95, 3.447, 20.11 - 0.719 * (1 - t * t))
                    for t in (k / 7 for k in range(-7, 8))
                ],
                0.112,
                DARK,
                MID,
            )
            bulb(g, p, (u, 3.469, 19.26), (0.191, 0.126, 0.184), COPPER, CLOSE)
    for y, r in [(25.26, 2.067), (32.28, 1.987), (39.51, 1.872), (46.73, 1.783)]:
        lathe(
            g,
            -21.913,
            -170.264,
            [
                (y - 0.166, r - 0.168),
                (y - 0.097, r + 0.109),
                (y + 0.181, r + 0.109),
                (y + 0.246, r - 0.113),
            ],
            LIGHT,
            MID,
            48,
        )


def bastille(g, h):
    socle(g)
    # The top of the original stair terminates 0.58 m short of the rebate.
    # Give the new steps a continuous solid back and a level upper landing.
    start, end = -102.591, -90.186
    base = h["street"] + 0.091
    for i in range(22):
        a, b = [start + (end - start) * k / 22 for k in (i, i + 1)]
        y = base + (14.776 - base) * (i + 1) / 22
        g.box(-2.817, a, 14.537, b, 10.34, y, (21, (171, 172, 174)), FAR, cap=(4, (204, 204, 199)))
    g.box(-2.817, end, 14.537, -84.118, 10.34, 14.776, STONE, FAR, cap=(4, (178, 178, 174)))
    for x in (-2.693, 5.86, 14.418):
        for i in range(9):
            u = (i + 0.33) / 9
            y = base + (14.776 - base) * u
            z = start + (end - start) * u
            g.post((x, z), 0.053, y - 0.06, y + 1.12, SILVER, MID, n=6)
        g.beam((x, start, base + 1.11), (x, end, 15.886), 0.102, SILVER, FAR)
    face = lambda u, y, t=0: (5.86 - u, -84.15 - t, y)
    glass_grid(g, face, -8.77, 8.77, 14.783, 31.29, 8, 6, PANE, SILVER, 0.241)
    for k in range(-3, 4):
        u = 2.19 * k
        g.beam(face(u, 18.48, 0.427), face(u, 31.277, 0.427), 0.144, IRON, MID, 0.143)
    for k in range(2, 6):
        y = 14.783 + 2.751 * k
        g.beam(face(-8.778, y, 0.491), face(8.778, y, 0.491), 0.202, IRON, MID, 0.128)
    for x in (-5.785, 0, 5.785):
        glass_grid(
            g, face, x - 2.37, x + 2.37, 14.782, 18.022, 4, 1, (34, (33, 64, 78), 4), SILVER, 0.511
        )
        for u in (-1.991, -0.372, 0.372, 1.991):
            band(g, face, x + u - 0.049, x + u + 0.049, 15.18, 16.911, WHITE, 0.653, CLOSE)
    g.box(-3.002, -87.29, 14.72, -84.27, 18.161, 18.490, IRON, FAR, bottom=True)
    for x in (-0.68, 5.87, 12.42):
        g.beam((x, -87.17, 18.44), (x, -84.38, 20.2), 0.114, SILVER, MID)
    top = lambda u, y, t=0: (5.86 - u, -92.15 - t, y)
    band(g, top, -10.97, 10.97, 31.381, 32.378, IRON, 0.092, FAR)
    lettering(g, top, "OPERA BASTILLE", 31.559, 0.158, 0.172, WHITE, MID)
    for u in (-10.052, 10.052):
        band(g, top, u - 0.465, u + 0.465, 13.43, 31.377, IRON, 0.108, FAR)
        for j in range(6):
            band(
                g,
                top,
                u - 0.292,
                u + 0.292,
                14.993 + j * 2.761,
                15.137 + j * 2.761,
                SILVER,
                0.191,
                CLOSE,
            )
