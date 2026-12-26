"""Escalier de la rue d'Alsace, Gare de l'Est. Local X runs uphill."""

from itertools import pairwise
from math import atan2, pi
import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_guichets_sol import recut
from paris_halles import ROOT
from paris_halles_mesh import Mesh, FAR, CLOSE, LIME, STONE, IRON, BRONZE
from paris_vivienne_detail import lantern

FRAME = Frame(5031.54, -2285.64, atan2(-8.33, 1.94))
BASE, LAND, UPPER = 19.46, 23.48, 27.65
LOW = np.linspace(-8.55, 0.18, 27)
HIGH = np.linspace(3.95, 11, 22)


def curve(u):
    return np.sin(pi * np.clip((u - HIGH[0]) / (HIGH[-1] - HIGH[0]), 0, 1))


def arch(u):
    return np.clip(curve(u) * 1.23, 0, 1.23)


def flank(u):
    return 3.84 + arch(u)


def stepped(u, marks):
    # 8 mm bevel at each riser to keep the surface single valued.
    t = (u - marks[0]) / (marks[1] - marks[0])
    idx = np.floor(t)
    return np.clip(
        (idx + np.clip((t - idx) * (marks[1] - marks[0]) / 0.008, 0, 1))
        / (len(marks) - 1),
        0,
        1,
    )


class Street:
    def __init__(self):
        self.extent = sh.box(-14, -6.44, 20, 6.26)
        edge = [self.extent.boundary]
        # Include the swept edges of both curved upper flights as terrain cuts.
        for u in [
            -11,
            -9.6,
            0.37,
            1.3,
            3.8,
            11.3,
            12.4,
            15.2,
            17.2,
            *LOW,
            *HIGH,
            *[x + d for x in [*LOW[:-1], *HIGH[:-1]] for d in (0.008, 0.061)],
        ]:
            edge.append(sh.LineString([(u, -6.44), (u, 6.26)]))
        for v in [-5.94, -5.56, -2.36, -2.28, 2.28, 2.36, 5.51, 5.85]:
            edge.append(sh.LineString([(-14, v), (20, v)]))
        for dv in (0, 0.064):
            edge.append(
                sh.LineString(
                    [(u, flank(u) + dv) for u in [-14, 3.95, *HIGH[1:], 11.3, 12.4]]
                )
            )
        for sign in (-1, 1):
            for dv in (-1.6, -1.23, -0.84, -0.15, 0, 0.055):
                edge.append(
                    sh.LineString([(u, sign * (1.38 + arch(u) - dv)) for u in HIGH])
                )
        for u in (5.85, 5.90):
            edge.append(sh.LineString([(u, -3), (u, 3)]))
        self.edges = sh.union_all(edge)

    def profile(self, coords, base):
        u, v = FRAME.local(FRAME.world(coords).astype("f")).T
        half = np.where(
            u < 0.36, 2.28, np.where(u < 1.3, 2.28 + (u - 0.36) * 1.66, flank(u))
        )
        high = (
            BASE + stepped(u, LOW) * (LAND - BASE) + stepped(u, HIGH) * (UPPER - LAND)
        )
        # A level recess at the door, then a raised island between the arms.
        core = np.clip((1.38 + arch(u) - abs(v)) / 0.055, 0, 1) * (
            (u >= 3.95) & (u <= 11)
        )
        high += core * (LAND + (UPPER - LAND) * np.clip((u - 5.85) / 0.05, 0, 1) - high)
        # Fill the west abutment against the existing house, retain the low
        # footway along the station. Upper road fans out at the last landing.
        outer = np.where(
            u < 11.3, half, np.interp(u, [11.3, 12.4, 20], [3.84, 5.51, 5.51])
        )
        high = np.where((v < -2.36) & (u > -8.55) & (u < 0.36), LAND, high)
        y = BASE + (high - BASE) * np.clip(1 - (v - outer) / 0.064, 0, 1)
        mix = np.minimum.reduce(
            [(u + 14) / 3, (20 - u) / 2.8, (v + 6.44) / 0.5, (6.26 - v) / 0.41]
        )
        return base + np.clip(mix, 0, 1) * (y - base)

    def label(self, coords, mesh):
        u, v = coords.mean(1).T
        inner = sh.contains_xy(self.extent, u, v)
        sel = (
            inner
            & (u >= -8.55)
            & (u < 11.3)
            & (abs(v) < np.where(u < 0.36, 2.34, flank(u) + 0.07))
        )
        mesh["id"][sel] = 21
        mesh["tag"][sel] = 0
        mesh["uv"][sel] = coords[sel]
        edge = np.zeros(len(u), bool)
        for t in [*LOW[:-1], *HIGH[:-1]]:
            edge |= (u > t) & (u < t + 0.061)
        mesh["rgb"][sel] = np.where(
            edge[sel, None, None], (160, 148, 126), (207, 195, 172)
        )


def build(patch):
    recut(
        ROOT,
        patch,
        Street(),
        FRAME.local,
        FRAME.world,
        "Rue d’Alsace",
        materials=(5, 20),
    )
    g = Mesh(FRAME.world)

    def post(x, z, y):
        g.box(x - 0.21, z - 0.21, x + 0.21, z + 0.21, y - 0.18, y + 0.95, STONE)
        g.box(x - 0.257, z - 0.257, x + 0.257, z + 0.257, y + 0.92, y + 1.05, LIME)
        g.post((x, z), 0.065, y + 1.025, y + 2.94, IRON, FAR, 10)
        g.post((x, z), 0.118, y + 1.02, y + 1.34, IRON, CLOSE, 10)
        lantern(g, x, z, y + 3.18, 0.27)
        g.post((x, z), 0.059, y + 3.4, y + 3.53, BRONZE, CLOSE)

    def fence(points, stone=True):
        for (u, v, y), (x, z, t) in pairwise(points):
            for h, w in ((0.1, 0.224), (0.866, 0.14), (0.986, 0.235)):
                g.beam(
                    (u, v, y + h),
                    (x, z, t + h),
                    w,
                    LIME if stone else IRON,
                    FAR,
                    depth=0.117,
                )
            for s in np.linspace(
                0, 1, max(1, round(np.hypot(u - x, z - v) / 0.27)), endpoint=False
            ):
                a, b, h = u + s * (x - u), v + s * (z - v), y + s * (t - y)
                g.post(
                    (a, b),
                    0.082 if stone else 0.026,
                    h + 0.09,
                    h + 0.877,
                    STONE if stone else IRON,
                    CLOSE,
                    8,
                )
                if stone:
                    g.post((a, b), 0.108, h + 0.29, h + 0.47, LIME, CLOSE, 8)

    for sign in (-1, 1):
        for u, x in pairwise(LOW):
            v = sign * 2.303
            h = BASE + (LAND - BASE) * (u - LOW[0]) / (LOW[-1] - LOW[0])
            g.wall((u, v), (x, v), BASE - 0.15, h + 0.21, STONE)
        fence(
            [
                (LOW[0], sign * 2.30, BASE),
                (0.18, sign * 2.30, LAND),
                (0.38, sign * 2.30, LAND),
                (1.3, sign * 3.86, LAND),
                (3.95, sign * 3.86, LAND),
            ]
        )
        for k, r in enumerate((1.38, 3.84)):
            chain = [
                (x, sign * (r + arch(x)), LAND + (UPPER - LAND) * (x - 3.95) / 7.05)
                for x in HIGH
            ]
            fence(chain)
            for (u, v, h), (x, z, t) in pairwise(chain):
                g.wall(
                    (u, v),
                    (x, z),
                    BASE - 0.2 if sign == 1 and k == 1 else LAND - 0.05,
                    t + 0.042,
                    STONE,
                )
        for u, v, h in [(-8.55, 2.30, BASE), (3.95, 3.84, LAND), (11.0, 3.84, UPPER)]:
            post(u, sign * v, h)
    # The stone tongue of the double flight, with a central recessed door.
    g.wall((5.842, -1.35), (5.842, 1.35), LAND - 0.045, UPPER, STONE)
    g.wall((5.825, -0.74), (5.825, 0.74), LAND, LAND + 2.06, IRON)
    for sign in (-1, 1):
        g.beam(
            (5.79, sign * 0.77, LAND),
            (5.79, sign * 0.77, LAND + 2.075),
            0.14,
            LIME,
            FAR,
        )
    g.beam((5.785, -0.87, LAND + 2.13), (5.785, 0.87, LAND + 2.13), 0.154, LIME, FAR)

    g.box(5.69, -1.44, 6.73, 1.44, UPPER - 0.21, UPPER + 0.035, LIME)
    # One continuous balustrade. Each corner post belongs to its outgoing run.
    fence(
        [
            (11.0, -1.35, UPPER),
            (5.87, -1.35, UPPER),
            (5.87, 1.35, UPPER),
            (11.0, 1.35, UPPER),
        ]
    )
    patch.add(g, limit=2500)
