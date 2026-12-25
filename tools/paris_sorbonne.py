"""Sorbonne court, stepped paving, open porticoes and surrounding roofs.

The underlying university block is retained. The inside faces are lined
from the edge of the old building towards the surveyed court. The north
openings have physical depth and a clear passage behind all five piers.
"""

from itertools import pairwise
import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, LIME
from paris_ordres import LEAD, SLATE, vault, panel_door
from paris_rives import Square
from paris_eglises import PALE, effigy, roof
from paris_clochers import hipped
from paris_eustache import arc

PAVING = (36, (195, 183, 161))
BORDER = (36, (168, 160, 146))
KEEL = (21, (162, 149, 132))
PANE = (35, (64, 79, 86), 3)
WOOD = (0, (70, 59, 48))
GRILLE = (43, (77, 92, 95))


def light(g, f, u, b, t, r, reach=FAR):
    """Tall sash with a deep reveal and transom. Reuse the wing wall."""
    a, c = u - r, u + r
    g.quad(
        f(a, b, 0.058),
        f(c, b, 0.058),
        f(c, t, 0.058),
        f(a, t, 0.058),
        PANE,
        reach,
        ((0, 0), (2 * r, 0), (2 * r, t - b), (0, t - b)),
    )
    for x in (a - 0.098, c + 0.098):
        g.beam(f(x, b, 0.086), f(x, t, 0.086), 0.187, STONE, MID)
    g.beam(f(a - 0.23, b, 0.163), f(c + 0.23, b, 0.163), 0.38, LIME, MID, 0.16, True)
    g.beam(f(a - 0.22, t, 0.127), f(c + 0.22, t, 0.127), 0.26, WARM, MID, 0.28, True)
    g.beam(f(u, b, 0.119), f(u, t, 0.119), 0.095, LIME, CLOSE)
    for y in (b + (t - b) * 0.32, b + (t - b) * 0.66):
        g.beam(f(a, y, 0.102), f(c, y, 0.102), 0.076, STONE, CLOSE, 0.074)


def arcade(g, f, count, spacing, b, depth):
    """No infill between the two facing arch rings."""
    r = (spacing - 0.97) * 0.5
    crown = b + 6.01
    spring = b + 3.46
    for i in range(count + 1):
        u = (i - 0.5 * count) * spacing
        for d, w, y, t, m in [
            (0, 0.968, b - 0.4, spring, STONE),
            (0.132, 1.22, b - 0.08, b + 0.47, PALE),
            (0.136, 1.26, spring - 0.36, spring - 0.079, LIME),
            (0.19, 1.36, spring - 0.09, spring + 0.11, WARM),
        ]:
            plan = [
                f(x, 0, k)[:2]
                for x, k in (
                    (u - w * 0.5, d),
                    (u + w * 0.5, d),
                    (u + w * 0.5, -depth - d),
                    (u - w * 0.5, -depth - d),
                )
            ]
            g.solid(plan, y, t, m, bottom=True)
        if i < count:
            vault(g, f, u + spacing * 0.5, spring, r, r + 0.12, crown, depth, STONE, 14)
            # Five projecting stone voussoirs follow the curved extrados.
            for j in range(1, 6):
                a = np.pi * j / 6

                def voussoir(k):
                    return f(
                        u + spacing * 0.5 + k * np.cos(a), spring + (k + 0.12) * np.sin(a), 0.145
                    )

                g.beam(voussoir(r + 0.063), voussoir(r + 0.325), 0.148, LIME, CLOSE)
    edge = count * spacing * 0.5 + 0.71
    for y, w, t in [(crown - 0.43, 0.45, 0.22), (crown - 0.03, 0.73, 0.28)]:
        g.beam(f(-edge, y, 0.11), f(edge, y, 0.11), w, LIME, FAR, t, True)


class Cour(Square):
    def __init__(self, site):
        self.frame = Frame(*site["frame"])
        self.local, self.world = self.frame.local, self.frame.world
        self.rim = {}
        self.levels = site["controls"]
        self.b = self.levels["court_lower"][1]
        self.top = self.levels["court_upper"][1]
        self.w = 13.32
        self.steps = (-38.62, -36.26)
        self.inside = sh.Polygon(
            [
                (s * self.w, z)
                for s in (1, -1)
                for z in (
                    (-82.83, *self.steps, -13.22) if s == 1 else (-13.22, *self.steps[::-1], -82.83)
                )
            ]
        )
        self.cutout = sh.transform(self.inside.buffer(1.0, join_style="mitre"), self.world)

    def height(self, u, v):
        return float(np.interp(v, self.steps, [self.b, self.top]))

    def floors(self, g):
        self.transition(g, PAVING)
        # Recessed strips are part of the ground, never coplanar decals.
        grid = [-self.w, -10.51, -10.14, -3.35, -3.14, 3.14, 3.35, 10.14, 10.51, self.w]
        for k, (a, c) in enumerate(pairwise(grid)):
            for p, q in pairwise(
                [
                    -82.83,
                    -77.76,
                    -77.31,
                    -63.72,
                    -63.42,
                    -50.06,
                    -49.76,
                    *self.steps,
                    -28.15,
                    -27.9,
                    -13.22,
                ]
            ):
                g.slab(
                    sh.box(a, p, c, q), self.height, BORDER if (k % 2 or q - p < 0.6) else PAVING
                )

    def end(self, g):
        b = self.b
        f = lambda u, h, d=0: (u, -77.69 + d, h)
        arcade(g, f, 5, 4.95, b, 1.34)
        # Ground floor gallery between the columns and the rear doors.
        rear = lambda u, h, d=0: (u, -82.25 + d, h)
        g.box(-13.98, -83.66, 13.98, -82.25, b - 1.42, 36.91, PALE)
        for u in (-9.9, -4.95, 0, 4.95, 9.9):
            panel_door(g, rear, u, b, 22.07, 1.51)
        g.box(-13.8, -84.06, 13.8, -77.69, b + 5.97, 36.73, PALE, cap=LEAD, bottom=True)
        for i in range(-3, 4):
            u = i * 3.49
            for y, t in [(25.15, 29.3), (30.61, 34.49)]:
                light(g, f, u, y, t, 0.91)
        for y in (29.92, 35.18, 36.61):
            g.beam(f(-13.93, y, 0.11), f(13.93, y, 0.11), 0.67, LIME, FAR, 0.39, True)
        hipped(g, -18.5, 18.5, -86.91, 9.47, 36.56, self.levels["north"][3], 4.8, SLATE)
        for u in (-9.61, -4.84, 0, 4.84, 9.61):
            g.box(u - 0.99, -81.87, u + 0.99, -78.18, 36.37, 39.12, WARM, cap=LEAD)
            dormer = lambda v, y, d=0: (v, -78.18 + d, y)
            light(g, dormer, u, 36.91, 38.93, 0.62)
            arc(g, dormer, u, 39.18, 1.14, 0.187, 0.21, STONE, MID, n=10, rise=0.55)

    def wing(self, g, s):
        west = s < 0
        shoulder = "west" if west else "east"
        peak = self.levels[shoulder + "_wing"][3]
        high = self.levels[shoulder + "_pavilion"][3]

        def f(u, y, d=0):
            return ((13.1 - d) * s, u, y)

        def panel(u, v, a, b, low, top, m, **kwargs):
            x0, x1 = sorted((a * s, b * s))
            g.box(x0, u, x1, v, low, top, m, **kwargs)

        # Three bays open onto a shallower porch off each long wall.
        panel(-82.92, -12.32, 13.1, 14.61, self.b - 2.22, 36.21, PALE, cap=LEAD)
        porch = lambda u, h, d=0: ((10.28 - d) * s, u - 46.57, h)
        arcade(g, porch, 3, 3.34, self.b, 0.99)
        panel(-52.15, -40.99, 10.28, 13.67, self.b + 5.98, 39.43, STONE, bottom=True, cap=LEAD)
        for u in (-49.91, -46.57, -43.23):
            panel_door(g, f, u, self.b, 21.92, 1.16)
        for dz in (-3.34, 0, 3.34):
            for y, t in [(25.63, 30.17), (31.48, 35.68), (36.62, 38.46)]:
                light(g, porch, dz, y, t, 0.96)
        for u in (-5.25, -1.67, 1.67, 5.25):
            g.beam(porch(u, 24.81, 0.173), porch(u, 36.42, 0.173), 0.57, WARM, FAR)
        for u in (-5.21, 5.21):
            p = porch(u, self.b, 1.11)
            x, z = p[:2]
            g.box(x - 0.87, z - 0.88, x + 0.87, z + 0.88, self.b - 0.14, self.b + 1.92, WARM)
            g.box(x - 1, z - 1, x + 1, z + 1, self.b + 1.85, self.b + 2.09, LIME)
            effigy(g, lambda a, y, d: porch(a, y, d + 0.56), u, self.b + 2.09, 2.52)
        # Distinct north and south runs of high windows.
        for start, end, n in [(-77.91, -52.12, 8), (-40.97, -13.27, 8)]:
            for a, c in pairwise(np.linspace(start, end, n + 1)):
                u = (a + c) * 0.5
                y = self.height(0, u)
                if abs(u + 54) < 1.5 or abs(u + 39) < 1.5:
                    panel_door(g, f, u, y, 22.59, 0.98, fan=False)
                else:
                    light(g, f, u, y + 0.84, 23.76, 0.856)
                for low, t in [(25.53, 29.52), (30.92, 34.44)]:
                    light(g, f, u, low, t, 0.84)
                g.beam(f(a, 24.78, 0.056), f(a, 35.63, 0.056), 0.29, STONE, MID)
            for y, w in [(24.51, 0.56), (24.92, 0.36), (30.27, 0.23), (35.45, 0.42), (36.02, 0.58)]:
                g.beam(f(start, y, 0.12), f(end, y, 0.12), w, WARM, FAR, w * 0.64, True)
        roof(g, False, -82.26, -13.29, 6.42, 36.18, peak, 19.34 * s, SLATE)
        # Taller transverse pavilion and chimneys just above the ridge.
        a, c = sorted([s * 10.15, s * 27.3])
        hipped(g, a, c, -46.57, 5.79, 39.33, high, 4.58, SLATE)
        for t in (-71.97, -61.7, -53.44, -39.42, -31.44, -21.65):
            panel(t - 1.04, t + 1.04, 18.85, 19.99, 37.07, peak + 1.67, PALE)
            panel(t - 1.14, t + 1.14, 18.72, 20.11, peak + 1.51, peak + 1.89, LIME)
            for i in (-1, 0, 1):
                g.post((19.33 * s, t + i * 0.75), 0.18, peak + 1.84, peak + 2.36, KEEL, MID, 6)

    def model(self, g):
        self.end(g)
        for s in (-1, 1):
            self.wing(g, s)
        a, c = self.steps
        for k, z in enumerate(np.linspace(a, c, 7)[:-1]):
            g.box(
                -13.04,
                z,
                13.04,
                z + (c - a) / 6 + 0.007,
                self.b - 0.18,
                self.b + (self.top - self.b) * (k + 1) / 6 + 0.026,
                WARM,
            )
