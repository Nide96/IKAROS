"""Rue du Mont-Cenis, uphill from Caulaincourt.

Axis, 39 steps, handrail and lighting: OpenStreetMap contributors, way
577494523 (ODbL). Survey of packed relief along the axis gives a lower
threshold at 55.25 and the tree terrace at 61.9 metres. The three
flights, granite nosings and battered wings interpret the local profile.
Reference: https://www.la-tete-en-lair.net/rue-du-mont-cenis18me
"""

import itertools
from math import ceil, hypot

import numpy as np
from paris_halles_mesh import Mesh, circle

METAL = (32, (46, 55, 55))
RIM = (32, (73, 78, 70))
EDGE = (8, (192, 182, 164))
WALL = (8, (140, 131, 117))
JOINT = (8, (109, 102, 94))
TOP = (8, (170, 159, 144))
DETAIL = 65
MID = 115
WIDTH = 2.08
STEP = 0.278
RISE = 0.171
START = 1.90
BASE = 55.26
END = START + 39 * STEP + 1.72
LEVEL = BASE + 39 * RISE


def world(p):
    # Local x points east across the stair, local z goes up the hill.
    transform = np.array([[32.29, 15.68], [-15.68, 32.29]]) / hypot(15.68, 32.29)
    return p @ transform + [3915.84, -3621.88]


def lamp(g, v, h):
    for radius, low, high in (
        (0.157, -0.035, 0.18),
        (0.124, 0.172, 0.414),
        (0.141, 0.41, 0.46),
        (0.09, 0.458, 0.654),
        (0.058, 0.65, 3.28),
        (0.089, 1.0, 1.08),
        (0.101, 3.09, 3.195),
        (0.149, 3.24, 3.318),
        (0.26, 3.74, 3.808),
        (0.042, 3.93, 4.063),
    ):
        g.post((0, v), radius, h + low, h + high, METAL, MID)

    def ring(r, y):
        return [(*p, h + y) for p in circle((0, v), r, 6)]

    for a, b, mat in [
        (ring(0.135, 3.305), ring(0.237, 3.75), (14, (220, 185, 132))),
        (ring(0.273, 3.802), ring(0.03, 4), METAL),
    ]:
        for i in range(6):
            g.quad(a[i - 1], a[i], b[i], b[i - 1], mat, MID)
            if mat != METAL:
                g.beam(a[i], b[i], 0.023, METAL, DETAIL)


def railing(g, x, sections):
    for i, (a, b) in enumerate(itertools.pairwise(sections)):
        z, h = a
        end, high = b
        for d, w in [(0.96, 0.055), (0.14, 0.029)]:
            if x == 0 and d < 0.9:
                continue
            g.beam((x, z, h + d), (x, end, high + d), w, METAL, MID, ends=True)
        n = ceil((end - z) / 1.38)
        for j in range(n + int(i == len(sections) - 2)):
            p = z + (end - z) * j / n
            y = h + (high - h) * j / n
            g.post((x, p), 0.041, y - 0.125, y + 0.988, METAL, MID, 6)
            g.post((x, p), 0.068, y - 0.065, y + 0.137, RIM, DETAIL, 6)
            g.post((x, p), 0.056, y + 0.824, y + 0.871, RIM, DETAIL, 6)
        if x == 0:
            continue
        for j in range(1, 8 * n):
            if j % 8:
                p = z + (end - z) * j / (8 * n)
                y = h + (high - h) * j / (8 * n)
                g.beam((x, p, y + 0.137), (x, p, y + 0.941), 0.023, METAL, DETAIL)


def wing(g, x, w, sections):
    # Sloping paving either side of the stairs. Give each course real
    # joints, with the mortar 12 mm below the individual granite blocks.
    left, right = sorted((x, w))
    for (a, y), (b, h) in itertools.pairwise(sections):

        def face(l, r, s, t, d, material, reach, a=a, b=b, y=y, h=h):
            lo = y + (h - y) * (s - a) / (b - a) + d
            hi = y + (h - y) * (t - a) / (b - a) + d
            g.quad((l, s, lo), (l, t, hi), (r, t, hi), (r, s, lo), material, reach)

        face(left, right, a, b, 0, JOINT, 0)
        for l, r in [(left, right), (right, left)]:
            s, t, lo, hi = (a, b, y, h) if l < r else (b, a, h, y)
            g.quad((l, s, 54.95), (l, t, 54.95), (l, t, hi), (l, s, lo), WALL)
        n = ceil((b - a) / 0.31)
        dx = (right - left) / 8
        for j in range(n):
            for i in range(-1, 8):
                r = left + dx * (i + 0.5 * (j % 2))
                l = max(left, r) + 0.01
                end = min(right, r + dx) - 0.01
                if end <= l:
                    continue
                v = 134 + (i * 29 + j * 41 + i * j * 3) % 28
                face(
                    l,
                    end,
                    a + j * (b - a) / n + 0.009,
                    a + (j + 1) * (b - a) / n - 0.009,
                    0.012,
                    (8, (v, v - 5, v - 13)),
                    MID,
                )
    g.wall((right, sections[0][0]), (left, sections[0][0]), 54.95, sections[0][1], WALL)
    g.wall(
        (right, sections[-1][0]), (left, sections[-1][0]), 54.95, sections[-1][1], WALL
    )


def escalier():
    g = Mesh(world)
    sections = []
    for j in range(3):
        v = START + j * (13 * STEP + 0.86)
        h = BASE + j * 13 * RISE
        sections.extend([(v, h + RISE), (v + 13 * STEP, h + 13 * RISE + 0.061)])
        for k in range(13):
            y = h + (k + 1) * RISE
            t = v + k * STEP
            end = t + STEP + (0.86 if k == 12 and j < 2 else 0)
            shade = (j * 19 + k * 7) % 12
            mat = (8, (153 + shade, 144 + shade, 131 + shade))
            g.wall(
                (WIDTH, t), (-WIDTH, t), y - RISE if j + k else 54.95, y - 0.033, mat
            )
            g.quad(
                (WIDTH, t, y - 0.033),
                (-WIDTH, t, y - 0.033),
                (-WIDTH, t + 0.019, y),
                (WIDTH, t + 0.019, y),
                EDGE,
            )
            for a, b, stone in ((t + 0.019, t + 0.07, EDGE), (t + 0.07, end, TOP)):
                g.quad(
                    (-WIDTH, a, y), (-WIDTH, b, y), (WIDTH, b, y), (WIDTH, a, y), stone
                )
    for sign in (-1, 1):
        wing(g, sign * WIDTH, sign * 5.68, sections)
        x = sign * (WIDTH + 0.078)
        for (z, y), (v, h) in itertools.pairwise(sections):
            g.beam(
                (x, z, y + 0.073),
                (x, v, h + 0.073),
                0.277,
                EDGE,
                0,
                depth=0.28,
                ends=True,
            )
        railing(g, x, [(z, y + 0.2) for z, y in sections])
        # Short transverse fences mark each change in the gradient.
        for i in (1, 3, 5):
            z, h = sections[i]
            z += 0.21
            a, b = sign * 2.26, sign * 5.57
            if i == 5:
                h = LEVEL
            lo, hi = sorted((a, b))
            g.box(
                lo, z - 0.096, hi, z + 0.096, h - 0.035, h + 0.108, WALL, MID, cap=EDGE
            )
            for y, thickness in [(0.23, 0.028), (0.96, 0.051)]:
                g.beam((a, z, h + y), (b, z, h + y), thickness, METAL, MID, ends=True)
            for j in range(22):
                px = a + (b - a) * j / 21
                if j % 7:
                    g.beam((px, z, h + 0.228), (px, z, h + 0.955), 0.021, METAL, DETAIL)
                else:
                    g.post((px, z), 0.037, h + 0.071, h + 1.014, METAL, MID, 6)
    railing(g, 0, sections)
    for i in [1, 3]:
        lamp(g, sections[i][0] + 0.43, sections[i][1] - 0.061)
    # End the flat landing around the existing plane tree. The low course
    # around its roots retains soil, leaving 1.1 m of exposed earth.
    g.box(-5.68, END, 5.68, 18.75, 58.4, LEVEL, WALL, cap=TOP)
    # A shallow apron returns the top edge to the original street.
    g.quad(
        (-5.68, 18.75, LEVEL),
        (-5.68, 20.44, 61.724),
        (5.68, 20.44, 61.724),
        (5.68, 18.75, LEVEL),
        TOP,
    )
    for x in (-5.68, 5.68):
        g.quad(
            (x, 18.75, 60.9),
            (x, 20.44, 60.9),
            (x, 20.44, 61.724),
            (x, 18.75, LEVEL),
            WALL,
        )
    x, z = 0.48, 15.34
    g.box(
        x - 0.56,
        z - 0.56,
        x + 0.56,
        z + 0.56,
        LEVEL - 0.05,
        LEVEL + 0.09,
        (8, (95, 82, 66)),
    )
    for s in (-1, 1):
        p = x + s * 0.62
        q = z + s * 0.62
        g.box(
            p - 0.06,
            z - 0.56,
            p + 0.06,
            z + 0.56,
            LEVEL - 0.02,
            LEVEL + 0.196,
            WALL,
            MID,
            cap=EDGE,
        )
        g.box(
            x - 0.68,
            q - 0.06,
            x + 0.68,
            q + 0.06,
            LEVEL - 0.02,
            LEVEL + 0.196,
            WALL,
            MID,
            cap=EDGE,
        )
    return g
