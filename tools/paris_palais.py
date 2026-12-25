"""The Assembly chamber, cour d'honneur, Chaillot and the lower theatre."""

from itertools import pairwise
from math import cos, sin, pi, tau
import shapely as sh
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, LIME
from paris_industrial import lathe
from paris_ordres import LEAD, PANE, RIB, SKY, SHUTTER, side
from paris_quais import band, glass_grid, pitch
from paris_paroisses import course
from paris_statues import frame, block, robed
from paris_eustache import arc
from paris_plantes import Parterre

METAL = (43, (77, 86, 87))
TERRACE = (36, (195, 187, 172))
AXIS = -0.308


class Deputes(Parterre):
    ground_ids = (5, 20)

    def __init__(self, site):
        x, z, a = site["frame"]
        self.setup(
            {**site, "frame": (x, z, a + AXIS)},
            (-28.2, -25.1, -21.6, -21, -17.5, -11, -4.5, -1, -0.4, 3.8, 6.12),
            (-0.49, 2.1, 7.86, 8.48, 14.93, 19.5, 26.8, 27.28, 30.44, 32.52),
        )

    def height(self, u, v):
        b = self.levels["court_centre"][1]
        return b - 0.04 + 0.04 * min(1, max(0, (v - 8) / 18))

    def floors(self, g):
        self.transition(g, TERRACE)
        for i, (l, r) in enumerate(pairwise(self.xx)):
            for j, (a, b) in enumerate(pairwise(self.zz)):
                mat = (36, (147, 144, 135)) if i in (2, 7) or j in (2, 6) else TERRACE
                if i in (1, 8) and j in (4, 5):
                    mat = (36, (173, 173, 165))
                g.slab(sh.box(l, a, r, b), self.height, mat)


def french_flag(g, x, z, b, t, angle=0):
    p = frame(angle, (x, z, b))
    g.post((x, z), 0.072, b, t, SHUTTER, FAR, n=8)
    width = min((t - b) * 0.63, 3.25)
    for i, cloth in enumerate(((0, (41, 66, 133)), (0, (237, 232, 215)), (0, (200, 62, 54)))):

        def pt(k, j):
            u = (k + 3 * i) / 9
            return p(
                u * width,
                0.32 * sin(8 * u),
                t - b - 0.13 - 0.49 * u + 0.12 * sin(7 * u) - width * 0.644 * j,
            )

        for j in range(3):
            g.quad(pt(j, 0), pt(j + 1, 0), pt(j + 1, 1), pt(j, 1), cloth, FAR)


def bourbon(g, h):
    # The street elevation and the court do not share an axis. Keep the
    # stone colonnade exactly registered to the existing temple front.
    french_flag(g, -22.41, -49.44, 32.09, 39.17, 0.155)
    f = side(-45.15)
    for u in (-29.512, -22.412, -15.312):
        glass_grid(g, f, u - 1.339, u + 1.339, 10.919, 15.91, 2, 3, PANE, METAL, 0.083)
        for s in (-1, 1):
            g.beam(f(u + 1.472 * s, 10.9, 0.14), f(u + 1.472 * s, 16.18, 0.14), 0.194, LIME, MID)
        course(g, f, u - 1.754, u + 1.754, 16.202, 0.32, 0.282, STONE, MID)
    for x in (-37.22, -7.59):
        band(g, f, x - 1.71, x + 1.71, 12.76, 21.32, WARM, 0.082, MID)
        robed(
            g,
            (x, -45.615, 13.441),
            5.41,
            pi,
            style="allegory",
            lean=1 if x < -22 else -1,
            depth=0.65,
        )
        g.box(x - 1.21, -46.11, x + 1.21, -44.96, 12.81, 13.445, STONE, MID)
    cx, cz = -17.42, -23.78
    peak = max(30.42, h["roof_rotunda"])
    lathe(g, cx, cz, [(29.84, 5.25), (30.232, 5.18), (30.251, 4.981)], LEAD, FAR, 48)
    lathe(
        g,
        cx,
        cz,
        [(30.251, 4.981), (peak + 0.471, 2.648), (peak + 0.527, 0.574)],
        SKY,
        FAR,
        48,
        True,
    )
    for i in range(24):
        a = tau * i / 24

        def p(r, y):
            return cx + r * cos(a), cz + r * sin(a), y

        g.strips(
            [p(0.477, peak + 0.596), p(2.643, peak + 0.538), p(5.123, 30.283)], 0.093, RIB, MID
        )
        g.strips([p(5.026, 29.046), p(10.462, 29.053), p(15.91, 25.612)], 0.142, RIB, MID)
    # The inner wings each have a short return that narrows the courtyard.
    p = frame(AXIS)
    for s in (-1, 1):
        for start, end, offset in [(1.26, 14.52, 16.211), (15.52, 27.174, 14.755)]:
            x = -10.784 + s * offset

            def facade(u, h, d=0):
                return p(x - s * d, u, h)

            n = 5 if start < 2 else 4
            course(g, facade, start - 0.38, end + 0.5, 12.459, 0.234, 0.446, LIME)
            course(g, facade, start - 0.38, end + 0.5, 17.119, 0.235, 0.393, STONE)
            for i in range(n):
                u = start + (i + 0.5) * (end - start) / n
                for b, t in [(8.32, 11.754), (13.11, 16.458)]:
                    a = u - 0.724
                    glass_grid(g, facade, a, a + 1.448, b, t, 2, 3, PANE, METAL, 0.326)
                    course(g, facade, a - 0.175, a + 1.622, t + 0.049, 0.205, 0.501, LIME, MID)
                    course(g, facade, a - 0.14, a + 1.589, b, 0.213, 0.477, WARM, MID)
    # Main doorway behind the four columns and the stone crest over the beam.
    f = lambda u, h, d=0: p(-10.8 + u, 1.881 + d, h)
    for t in (-3.81, 0, 3.81):
        pitch(g, f, t, 8.47, 1.246, 13.64, 1.321, PANE, METAL, 5, 0.173)
        arc(g, f, t, 13.64, 1.298, 0.164, 0.452, LIME, MID, 14)
    block(g, p, -17.038, -4.591, 5.545, 6.151, 19.67, 20.051, LIME, FAR)
    for i in range(19):
        u = -16.621 + 0.646 * i
        block(g, p, u - 0.164, u + 0.164, 5.749, 6.125, 19.29, 19.69, STONE, MID)
    for side_ in (-1, 1):
        t = -10.89 + side_ * 11.35
        for z in (13.624, 23.834):
            block(g, p, t - 0.753, t + 0.753, z - 0.746, z + 0.746, 6.176, 7.18, LIME, MID)
            a, b, _ = p(t, z, 0)
            lathe(
                g,
                a,
                b,
                [
                    (7.16, 0.52),
                    (7.412, 0.324),
                    (7.66, 0.47),
                    (8.293, 0.789),
                    (8.461, 0.647),
                    (8.51, 0.789),
                ],
                WARM,
                MID,
                12,
                True,
            )


def chaillot(g, h):
    # Eight 4 m figures above the existing, slightly oblique line of plinths.
    for j in (-4, -3, -2, -1, 1, 2, 3, 4):
        x, z = (
            -0.894 + 11 * j + 5.5 * (1 if j > 0 else -1),
            35.005 + 0.1224 * (j + (0.5 if j > 0 else -0.5)),
        )
        style = ("nymph", "allegory", "saint", "nymph")[abs(j) - 1]
        robed(
            g,
            (x, z, 34.586),
            4.199,
            pi * (-0.5 if j < 0 else 0.5) + 0.086 * j,
            style=style,
            lean=(-1) ** abs(j),
            reach=FAR,
            gilded=True,
        )
    for s in (-1, 1):
        # The inside edges are offset from the geometric axis of the park.
        def wall(u, y, d=0):
            return (-0.658 - 0.0112 * u + s * (30.86 - d), u, y)

        for k in range(6):
            a = -18.38 + k * 6.157
            glass_grid(g, wall, a + 0.887, a + 5.488, 39.365, 56.666, 3, 4, PANE, RIB, 0.292)
            glass_grid(g, wall, a + 1.051, a + 5.32, 34.22, 38.44, 3, 1, PANE, METAL, 2.397)
        for k in range(7):
            a = -18.38 + k * 6.157
            x0, z0, _ = wall(a, 0, -0.209)
            x1, z1, _ = wall(a, 0, 1.647)
            g.box(min(x0, x1), a - 0.706, max(x0, x1), a + 0.706, 33.891, 58.875, LIME, FAR)
            for y in (35.32, 57.56):
                course(g, wall, a - 0.927, a + 0.927, y, 0.437, 2.47, STONE, MID)
        for y in (39.0, 57.297, 59.057):
            course(g, wall, -19.09, 19.29, y, 0.576, 2.738, LIME)
        # Keep the 1937 inscriptions on the south face. Raised jambs and
        # lower windows run below the lettering, outside the entrance.
        f = lambda u, y, d=0: (-0.86 + s * 49.88 + u, 20.8 + s * 0.58 + 0.0111 * u + d, y)
        for k in (-2, -1, 0, 1, 2):
            u = 6.01 * k
            glass_grid(g, f, u - 2.123, u + 2.123, 35.312, 44.571, 3, 3, PANE, METAL, 0.528)
            for sign in (-1, 1):
                g.beam(
                    f(u + sign * 2.235, 35.03, 0.451),
                    f(u + sign * 2.235, 44.78, 0.451),
                    0.427,
                    STONE,
                    MID,
                )
        course(g, f, -16.344, 16.344, 44.875, 0.513, 0.962, LIME)
        for i in range(17):
            x = s * 44.992
            z = 66.01 + i * 1.859
            y = 33.865 - (z - 66) * 14.59 / 30
            g.post((x, z), 0.071, y - 0.23, y + 1.066, METAL, MID, n=6)
        g.beam((x, 66.011, 34.931), (x, 95.754, 20.455), 0.131, METAL, FAR)
    f = side(66.19)
    for k in range(-5, 6):
        u = 6.5 * k
        glass_grid(g, f, u - 2.501, u + 2.501, 20.51, 25.773, 4, 2, PANE, METAL, 0.102)
        glass_grid(
            g, f, u - 2.582, u + 2.582, 26.36, 31.38, 4, 2, (34, (62, 82, 94), 4), METAL, 0.13
        )
        for i in (-1, 1):
            band(
                g,
                f,
                u + 0.44 * i - 0.061,
                u + 0.44 * i + 0.061,
                21.327,
                22.991,
                (43, (185, 156, 98)),
                0.268,
                CLOSE,
            )
    for y, h0, w in [(26.391, 0.195, 0.673), (31.733, 0.473, 1.186), (32.886, 0.305, 0.435)]:
        course(g, f, -37.761, 37.761, y, h0, w, STONE)
