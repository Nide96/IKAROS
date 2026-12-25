"""Hôtel de Ville, two interior courts, the rear pavilions and forecourt."""

from itertools import pairwise
import shapely as sh
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, LIME
from paris_ordres import LEAD, SLATE, SKY, RIB, PANE, SHUTTER, side
from paris_paroisses import course
from paris_plantes import Parterre
from paris_eustache import arc
from paris_quais import band, pitch, glass_grid
from paris_brongniart import hip
from paris_etienne import pinnacle
from paris_eglises import roof

GRANITE = (41, (164, 156, 149), 1)
PALE = (41, (181, 174, 166), 1)
DARK = (41, (145, 137, 135), 1)


class Mairie(Parterre):
    keep_bank = True
    ground_ids = (5, 20)

    def __init__(self, site, inner=False):
        self.inner = inner
        if inner:
            self.setup(
                site,
                [-49.451, -46.5, -43.1, -23.1, -19.5, 19.5, 23.1, 43.1, 46.5, 49.451],
                [-20.122, -17.29, -14.22, 5.19, 7.57, 13.69, 27.12, 28.763],
            )
        else:
            self.setup(
                site,
                [-66.239] + [i * 5.96 for i in range(-10, 11)] + [66.239],
                [
                    -98.62,
                    -93.71,
                    -87.75,
                    -81.79,
                    -75.83,
                    -69.87,
                    -63.91,
                    -57.95,
                    -51.99,
                    -46.03,
                    -42.862,
                ],
            )

    def height(self, u, v):
        c = self.levels
        if self.inner:
            return c["court_north" if u >= 0 else "court_south"][1]
        h = c["street"][1]
        return (
            h
            + (c["court_west" if u < 0 else "court_east"][1] - h) * abs(u) / 54
            + 0.00218 * (v + 66)
        )

    def floors(self, g):
        self.transition(g, GRANITE)
        for i, (l, r) in enumerate(pairwise(self.xx)):
            for j, (a, b) in enumerate(pairwise(self.zz)):
                if self.inner:
                    mat = GRANITE if i in (1, 3, 5, 7) or j in (1, 3) else PALE
                else:
                    mat = GRANITE if (i + j) % 2 else PALE
                    if j in (0, 9) or i in (0, 21):
                        mat = DARK
                g.slab(sh.box(l, a, r, b), self.height, mat)


def windows(g, f, n, a, c):
    for y in (8.419, 14.327, 20.941, 26.895):
        course(g, f, a, c, y, 0.238, 0.387, LIME)
    for k in range(n):
        u = a + (k + 0.5) * (c - a) / n
        for b, h, r in [(8.37, 12.41, 1.279), (15.083, 18.729, 1.056), (21.687, 24.962, 0.893)]:
            if b < 10:
                pitch(g, f, u, b, r, h, 1.316, PANE, SHUTTER, 4, 0.13)
                arc(g, f, u, h, r + 0.077, 0.238, 0.328, LIME, MID, n=12)
            else:
                glass_grid(g, f, u - r, u + r, b, h, 2, 2, PANE, SHUTTER, 0.117)
                course(g, f, u - r - 0.192, u + r + 0.192, h, 0.261, 0.289, LIME, MID)
                band(g, f, u - r - 0.145, u - r, b, h, WARM, 0.152, CLOSE)
                band(g, f, u + r, u + r + 0.145, b, h, WARM, 0.152, CLOSE)
        if k % 2:
            g.beam(f(u, 15.711, 0.269), f(u, 18.712, 0.269), 0.146, LIME, CLOSE)


def skylight(g, x, z, a, b, h):
    hip(g, x, z, a, b, a * 0.593, b * 0.639, h, h + 0.869, SKY)
    for i in range(-3, 4):
        u = x + a * 0.158 * i
        g.beam((u, z - b * 0.63, h + 0.903), (u, z + b * 0.63, h + 0.903), 0.087, RIB, MID)


def lucarne(g, x, z, b, t, r):
    f = side(z)
    g.box(x - r, z - 3.817, x + r, z, b - 0.419, t, STONE, FAR, cap=SLATE)
    roof(g, False, z - 3.888, z + 0.113, r + 0.114, t, t + r * 0.997, x, SLATE)
    pitch(g, f, x, b, r * 0.676, t - 0.979, 0.871, PANE, SHUTTER, 4, 0.095)
    arc(g, f, x, t - 0.973, r * 0.69, 0.142, 0.287, LIME, MID, 12, rise=0.918)
    for s in (-1, 1):
        g.beam(f(x + s * (r + 0.146), t, 0.173), f(x, t + r * 1.022, 0.173), 0.227, LIME, MID)
        g.beam(f(x + s * r * 0.894, b - 0.41, 0.09), f(x + s * r * 0.894, t, 0.09), 0.19, LIME, MID)
    g.post((x, z - 0.063), 0.073, t + r * 0.868, t + r * 1.73, RIB, MID, n=6)


def hotel(g, h, site):
    # The laser profile drops to 24 m over the enclosed atrium. Keep the
    # court floors and the large rear central ridge separate.
    for s in (-1, 1):
        a, b = sorted((7.654 * s, 18.672 * s))
        g.box(a, -20.56, b, 7.261, 6.39, 28.192, STONE, FAR)
        hip(g, (a + b) / 2, -6.69, 5.918, 13.951, 3.985, 12.429, 28.192, h["roof_central"], LEAD)
        f = lambda u, y, d=0: (s * (18.672 + d), u, y)
        windows(g, f, 6, -19.319, 7.237)
        windows(g, lambda u, y, d=0: (s * (48.342 - d), u, y), 10, -19.274, 27.995)
        windows(g, lambda u, y, d=0: (s * u, -19.316 + d, y), 6, 18.79, 48.219)
        windows(g, lambda u, y, d=0: (s * u, 27.995 - d, y), 4, 30.798, 48.219)
        windows(g, lambda u, y, d=0: (s * (30.72 + d), u, y), 3, 13.104, 27.89)
        for z in (-12.11, 0.912):
            skylight(g, 13.144 * s, z, 3.288, 3.719, h["roof_central"] - 0.113)
        for z in (-12.23, 0.398, 13.23):
            skylight(g, s * 59.927, z, 4.881, 4.698, 36.374)
    g.box(-7.661, -19.724, 7.661, 7.04, 6.39, 21.777, WARM, FAR)
    # Pitched glass is below the adjoining wings and visible only from above.
    for s in (-1, 1):

        def at(u, z):
            return u * s, z, h["roof_glass"] - 0.314 * u

        g.quad(at(0, -19.54), at(7.78, -19.54), at(7.78, 7.12), at(0, 7.12), SKY, FAR)
        for j in range(13):
            z = -19.41 + j * 2.206
            g.beam(at(0, z), at(7.78, z), 0.147, RIB, MID)
        for x in (2.561, 5.199):
            g.beam(at(x, -19.54), at(x, 7.128), 0.144, RIB, MID)
        windows(g, lambda u, y, d=0: (u * s, 13.03 - d, y), 3, 18.731, 30.594)
    g.beam((0, -19.36, h["roof_glass"]), (0, 7.292, h["roof_glass"]), 0.212, LEAD, FAR)
    g.box(-18.69, 7.125, 18.69, 13.216, 6.37, 32.617, STONE, FAR, cap=LEAD)
    g.box(-30.722, 13.03, 30.722, 29.24, 6.31, 32.221, STONE, FAR, cap=LEAD)
    hip(g, 0, 20.369, 30.953, 7.581, 28.339, 4.329, 32.221, h["roof_middle"] - 6.757, LEAD)
    for s in (-1, 1):
        x = 20.872 * s
        g.box(x - 3.39, 6.74, x + 3.39, 13.52, 6.611, 31.994, WARM, FAR)
        hip(g, x, 10.13, 3.533, 3.646, 1.137, 1.27, 31.994, 36.545, SLATE)
        windows(g, lambda u, y, d=0: (x + u, 6.736 - d, y), 2, -3.271, 3.289)
        windows(g, lambda u, y, d=0: (s * (24.277 + d), u, y), 2, 6.781, 13.011)
    # Tall slate pavilions and the long roof along rue de Lobau.
    g.box(-27.46, 22.706, 27.46, 43.832, 25.63, 33.17, STONE, FAR)
    hip(g, 0, 33.27, 27.556, 10.702, 23.876, 6.421, 33.17, h["roof_middle"], SLATE)
    for i in range(-4, 5):
        x = 5.813 * i - 0.619
        lucarne(g, x, 43.91, 33.247, 36.79, 1.251)
        pitch(g, side(43.891), x, 26.427, 1.283, 30.738, 1.144, PANE, SHUTTER, 6, 0.082)
    for y in (25.391, 32.936):
        course(g, side(43.96), -70.014, 70.014, y, 0.368, 0.514, LIME)
    for x, key, w in [
        (-64.011, "roof_tower2", 7.048),
        (-34.171, "roof_block2", 6.289),
        (33.59, "roof_block", 6.18),
        (64.711, "roof_tower", 6.986),
    ]:
        top = h[key]
        g.box(x - w, 24.626, x + w, 44.559, 25.8, 33.131, STONE, FAR)
        hip(g, x, 34.672, w + 0.243, 10.216, w * 0.593, 5.509, 33.131, top, SLATE)
        for s in (-1, 1):
            pinnacle(g, x + s * w * 0.56, 39.876, top, 1.65)
            g.box(x + w * s - 0.273, 43.871, x + w * s + 0.273, 44.893, 25.443, 34.076, LIME, FAR)
        for i in (-1, 0, 1):
            pitch(
                g,
                side(44.634),
                x + i * 3.481,
                26.405,
                1.022,
                30.417,
                1.115,
                PANE,
                SHUTTER,
                4,
                0.104,
            )
        lucarne(g, x, 44.78, 33.19, 39.517, 2.38)
    for s in (-1, 1):
        for x in (44.991, 50.041, 54.86):
            lucarne(g, x * s, 43.86, 27.327, 31.247, 1.473)
