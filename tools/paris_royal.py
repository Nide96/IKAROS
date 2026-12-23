"""Cour d'honneur, galerie d'Orléans and garden arcades of the Palais-Royal."""

import itertools
from math import pi, tau

import numpy as np
import shapely as sh
from paris_fontaines import STILL, rim
from paris_halles_mesh import (
    CLOSE,
    FAR,
    IRON,
    LIME,
    MID,
    STONE,
    WARM,
    circle,
    plane,
    sides,
)
from paris_industrial import disc, lathe
from paris_statues import bulb, frame
from paris_stravinsky import water_plane

STRIPES = (44, (223, 220, 212), 223)
POLISHED = (44, (173, 182, 188), 224)
LIGHT = (0, (228, 226, 217))
GOLD = (44, (182, 146, 81), 221)
GRATE = (43, (90, 94, 90))
PORTLAND = (21, (190, 179, 161))
DOOR = (19, (68, 78, 79))
LEAD = (4, (142, 148, 150))


def ranks(s):
    """20 by 13 stations. Responses below the paving are not heights.

    Retain the two recovered rising ranks and the shorter west return.
    Interpolate the low plateau where the return is lost among the paving.
    """
    line = s["columns"]
    u, v = line["first"]
    step = line["step"]
    for j in range(13):
        for i in range(20):
            x, z = u + i * step, v + j * step
            y = 7.626 if 1 < i < 18 and j > 1 else 7.562
            if i in (0, 19):
                y = 7.213
            if j == 3:
                y = max(7.172, line["across"][0] * x + line["across"][1])
            if i == 3:
                y = max(7.173, 7.526 + 0.0202 * (z - 152.8))
            if i == 16:
                y = line["east"][0] * z + line["east"][1]
            yield x, z, y


def cylinder(g, x, z, ground, h):
    # 22 stripes of 8.7 cm. UV continuity is independent of the number
    # of sides; the shader integrates bands even on grazing rays.
    radius = 0.087 * 22 / tau
    n = 16
    loop = circle((x, z), radius, n, pi / n)
    ring = circle((x, z), radius - 0.016, n, pi / n)
    for i, ((a, b), (c, d)) in enumerate(zip(sides(loop), sides(ring), strict=True)):
        start, end = 11 * i / n, 11 * (i + 1) / n
        t = h - 0.013
        g.quad(
            (*a, ground - 0.035),
            (*b, ground - 0.035),
            (*b, t),
            (*a, t),
            STRIPES,
            FAR,
            [(start, 0), (end, 0), (end, 1), (start, 1)],
        )
        g.quad((*a, t), (*b, t), (*d, h), (*c, h), LIGHT, CLOSE)
    g.slab(sh.Polygon(ring), h, LIGHT)


def court(g, p):
    for x, z, h in ranks(p.s):
        cylinder(g, x, z, p.height(x, z), h)
    # Bronze edges and cross ties keep the three drains readable at FPV height.
    segments = [list(p.grilles.exterior.coords)] + [
        list(r.coords) for r in p.grilles.interiors
    ]
    for path in segments:
        for a, b in itertools.pairwise(path):
            g.beam(
                (*a, p.height(*a) + 0.022),
                (*b, p.height(*b) + 0.022),
                0.102,
                GRATE,
                MID,
                0.04,
            )
    u, v = p.s["columns"]["first"]
    for i in range(20):
        x = u + 3.19 * (i - 0.5)
        z = v + 3.19 * 3
        g.beam(
            (x, z - 1.42, p.height(x, z - 1.42) + 0.026),
            (x, z + 1.42, p.height(x, z + 1.42) + 0.026),
            0.043,
            GRATE,
            CLOSE,
        )
    for i in (3, 16):
        x = u + 3.19 * i
        for j in range(1, 13):
            z = v + 3.19 * (j - 0.5)
            g.beam(
                (x - 1.38, z, p.height(x - 1.38, z) + 0.021),
                (x + 1.38, z, p.height(x + 1.38, z) + 0.021),
                0.054,
                GRATE,
                CLOSE,
            )


def shaft(g, x, z, low, top):
    r = 0.313
    g.box(
        x - 0.435, z - 0.435, x + 0.435, z + 0.435, low - 0.187, low + 0.532, PORTLAND
    )
    g.box(x - 0.482, z - 0.482, x + 0.482, z + 0.482, low + 0.462, low + 0.611, STONE)
    # Main column, collar and capital; retain the full gap between shafts.
    lathe(
        g,
        x,
        z,
        [
            (low + 0.589, r),
            (low + 0.772, r * 1.14),
            (low + 0.891, r),
            (top - 0.411, r * 0.85),
            (top - 0.179, r * 1.25),
        ],
        LIME,
        FAR,
        10,
    )
    g.box(x - 0.467, z - 0.467, x + 0.467, z + 0.467, top - 0.189, top + 0.018, STONE)
    lathe(
        g,
        x,
        z,
        [(top - 0.636, 0.278), (top - 0.572, 0.312), (top - 0.493, 0.304)],
        WARM,
        CLOSE,
        10,
    )


def peristyle(g, p):
    top = p.s["gallery"]
    upper = p.s["parapet"]
    start, step = p.s["columns"]["first"][0], p.s["columns"]["step"]
    for north, lo, hi in [(True, 111.87, 115.853), (False, 137.721, 141.094)]:
        g.box(-33.047, lo, 31.29, hi, top - 1.063, top, STONE, cap=LEAD, bottom=True)
        for z in (lo + 0.482, hi - 0.482):
            g.box(-33.082, z - 0.648, 31.281, z + 0.648, top - 0.223, top + 0.095, LIME)
            g.box(-33.105, z - 0.559, 31.304, z + 0.559, top - 0.805, top - 0.691, WARM)
            g.box(-33.138, z - 0.172, 31.329, z + 0.172, top + 0.026, upper, STONE)
            g.box(
                -33.133,
                z - 0.212,
                31.324,
                z + 0.212,
                upper - 0.028,
                upper + 0.071,
                LIME,
            )
            for i in range(20):
                x = start + i * step
                shaft(g, x, z, p.height(x, z), top - 1.039)
                if i % 2 == int(north):
                    g.box(
                        x - 0.096,
                        z - 0.233,
                        x + 0.096,
                        z + 0.233,
                        top + 0.084,
                        upper + 0.042,
                        WARM,
                        MID,
                    )
        for i in range(1, 20, 2):
            x, z = start + (i - 0.5) * step, (hi + lo) / 2
            g.post((x, z), 0.034, top - 1.59, top - 0.977, IRON, CLOSE, 5)
            lathe(
                g,
                x,
                z,
                [
                    (top - 2.021, 0.096),
                    (top - 1.724, 0.177),
                    (top - 1.597, 0.179),
                    (top - 1.538, 0.042),
                ],
                IRON,
                MID,
                6,
                True,
            )
            lathe(
                g,
                x,
                z,
                [(top - 1.971, 0.141), (top - 1.711, 0.198)],
                # Pendant glass glows without adding a street-lamp light source.
                (14, (235, 207, 149)),
                CLOSE,
                6,
            )
    for end in (-32.446, 30.683):
        g.box(
            end - 0.556,
            115.799,
            end + 0.566,
            137.739,
            top - 1.044,
            top - 0.079,
            STONE,
            cap=LEAD,
            bottom=True,
        )
        for z in np.linspace(117.085, 136.36, 7):
            shaft(g, end, z, 7.069, top - 1.038)


def kinetic(g, p):
    for x, z, peak in p.s["spheres"]:
        pool = sh.box(x - 3.526, z - 3.535, x + 3.526, z + 3.535)
        water = 7.413
        inner = rim(g, pool, 0.431, 6.835, water + 0.155, PORTLAND)
        seeds = []
        for i in (-1, 0, 1):
            for j in (-1, 0, 1):
                u = x + 1.618 * i
                v = z + 1.618 * j
                # Slight variation in the elevation of the mirror balls.
                r = 0.704
                h = peak - r - 0.036 * ((2 * i + 3 * j) % 4)
                bulb(g, frame(), (u, v, h), (r, r, r), POLISHED, FAR, 16, 10)
                lathe(
                    g, u, v, [(water - 0.115, 0.214), (h - 0.504, 0.183)], IRON, MID, 8
                )
                seeds.append((u + 0.24, v - 0.18 + 0.0002 * i * j))
        water_plane(g, inner, water, seeds, STILL)


def colonnade(g, p):
    court(g, p)
    peristyle(g, p)
    kinetic(g, p)


def arcade(g, a, b, n, deep=False):
    """A continuous low shopping gallery with a recessed storefront."""
    f, width = plane(a, b)
    step = width / n
    top = 13.528 if deep else 13.194
    radius = step * 0.414
    spring = top - radius - 0.736
    depth = 2.118 if deep else 1.878

    def u(t, h, d=0):
        return f(t, h, d + depth)

    g.quad(
        u(0, top - 0.113),
        u(width, top - 0.113),
        f(width, top - 0.113, -0.673),
        f(0, top - 0.113, -0.673),
        WARM,
    )
    g.quad(u(0, top), u(width, top), f(width, top, -0.671), f(0, top, -0.671), LEAD)
    g.beam(u(0, top, 0.061), u(width, top, 0.061), 0.41, LIME, FAR, 0.283)
    for i in range(n):
        mid = (i + 0.5) * step
        for x in [i * step] if i else [0, width]:
            g.beam(
                u(x, 6.41, -0.238),
                u(x, top - 0.046, -0.238),
                step - 2 * radius,
                STONE,
                FAR,
                0.598,
                True,
            )
            g.beam(
                u(x, spring, -0.246),
                u(x, spring - 0.223, -0.246),
                step - 2 * radius + 0.2,
                LIME,
                MID,
                0.842,
            )
        g.quad(
            f(mid - radius, 7.08, 0.646),
            f(mid + radius, 7.08, 0.646),
            f(mid + radius, top - 0.32, 0.646),
            f(mid - radius, top - 0.32, 0.646),
            DOOR,
            MID,
        )
        for x in (mid - radius, mid, mid + radius):
            g.beam(f(x, 7.092, 0.671), f(x, top - 0.212, 0.671), 0.123, IRON, MID)
        for t in (9.451, 11.346):
            g.beam(
                f(mid - radius, t, 0.681), f(mid + radius, t, 0.681), 0.116, IRON, CLOSE
            )
        # Fill the spandrel only. A 3D opening remains under each arch.
        for x, y in itertools.pairwise(np.linspace(-1, 1, 11)):

            def arch(t, d, mid=mid):
                return u(mid + t * radius, spring + radius * (1 - t * t) ** 0.5, d)

            g.quad(
                arch(x, 0),
                arch(y, 0),
                u(mid + y * radius, top),
                u(mid + x * radius, top),
                STONE,
            )
            g.quad(arch(x, 0), arch(x, -0.441), arch(y, -0.441), arch(y, 0), WARM)
            g.beam(arch(x, 0.086), arch(y, 0.086), 0.163, LIME, MID)
        if i % 3 == 1:
            disc(
                g,
                u(mid, top - 0.356, 0.083),
                np.subtract(u(mid, top, 1), u(mid, top)),
                0.158,
                GOLD,
                CLOSE,
                10,
            )


def arcades(g):
    arcade(g, (-46.17, 105.99), (-47.507, -98.281), 46)
    arcade(g, (46.278, -98.118), (44.897, 105.9), 46)
    arcade(g, (-47.49, -98.24), (46.327, -98.24), 21, True)
