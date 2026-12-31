"""Small granite kerb extensions beside narrow service lanes, boulevard Voltaire."""

import math

import numpy as np
import shapely as s
from paris_halles_mesh import Mesh
from shops import LO, MED
from terrain import within

GRANITE = (0, (151, 148, 138))
EDGE = (0, (186, 180, 167))
BASE = (0, (65, 63, 53))
GRATING = (32, (71, 79, 73))
DEFLECT = (32, (110, 116, 106))


def grill(g):
    # Local +Z points from the trunk towards the nearest sidewalk.
    loop = [
        (-1.51, 1.35),
        (-1.49, -0.40),
        (-1.33, -0.70),
        (-1.1, -0.82),
        (1.1, -0.82),
        (1.33, -0.70),
        (1.49, -0.40),
        (1.51, 1.35),
    ]
    y = 0.083
    for j in range(len(loop)):
        p, q = loop[j - 1], loop[j]
        g.wall(p, q, -0.138, y, GRANITE, LO)
        if j:
            g.beam((*p, y), (*q, y), 0.098, EDGE, LO, depth=0.03)
    for i in range(2, len(loop)):
        g.tri((*loop[0], y), (*loop[i], y), (*loop[i - 1], y), GRANITE, LO)
    g.quad(
        (-0.68, -0.65, 0.094),
        (-0.68, 0.65, 0.094),
        (0.68, 0.65, 0.094),
        (0.68, -0.65, 0.094),
        BASE,
        LO,
    )
    for d in (-1, 1):
        a, b = sorted((d * 0.336, d * 0.662))
        for lo, hi in ((a, b), (-0.33, 0.33)):
            z1, z2 = (-0.646, 0.646) if lo == a else (a, b)
            g.quad(
                (lo, z1, 0.104),
                (lo, z2, 0.104),
                (hi, z2, 0.104),
                (hi, z1, 0.104),
                GRATING,
                MED,
            )
        for t in np.linspace(-0.60, 0.60, 8):
            low = 0.32 if abs(t) < 0.321 else 0.024
            p, q = sorted((d * low, d * 0.634))
            g.quad(
                (t - 0.027, p, 0.112),
                (t - 0.027, q, 0.112),
                (t + 0.027, q, 0.112),
                (t + 0.027, p, 0.112),
                DEFLECT,
                MED,
            )


def pockets(m, c, folder):
    # Do not extend into a running lane or put islands over crossings.
    marked = s.STRtree(
        [s.Point(x, z) for _, _, tag, x, z, _ in c.stations if tag == "crossing"]
    )
    busy = s.STRtree(
        [s.Point(x, z) for _, _, tag, x, z, _ in c.stations if tag != "crossing"]
    )
    points = []
    for x, y, z in np.load(folder / "trees.npy").astype(float):
        p = np.array([x, z])
        if not within(p) or not -0.45 < m.distance(p) < 1.52:
            continue
        station, t, name, kind, _ = m.road(p)
        if (
            name != "Boulevard Voltaire"
            or kind == "pedestrian"
            or not 6.7 < math.dist(station, p) < 10.3
        ):
            continue
        n = t[::-1] * [-1, 1]
        if n @ (p - station) < 0:
            n = -n
            t = -t
        if m.distance(p + 1.35 * n) > -0.13:
            continue
        boundary = [
            p + u * t + v * n
            for u, v in ((-1.6, -0.9), (1.6, -0.9), (1.6, 1.4), (-1.6, 1.4))
        ]
        shape = s.Polygon(boundary)
        if (
            m.near(marked, shape, 3.98)
            or m.near(busy, shape, 0.35)
            or m.near(m.traffic, shape, 1.5)
            or m.near(m.walls, shape, 0.65)
        ):
            continue
        if any(math.dist(q, p) < 3.75 for q in points):
            continue
        ground = m.ground.height(*p)
        heights = [m.ground.height(*pt) for pt in boundary]
        if max(abs(h - ground) for h in heights) > 0.051:
            continue
        g = Mesh(lambda x: x)
        grill(g)
        c.add(g, p, t, n, ground, name, 0, "grille")
        points.append(p)
    print(
        "Tree grates",
        len(points),
        "Voltaire view",
        sum(math.dist(q, [6413, -241]) < 100 for q in points),
    )
