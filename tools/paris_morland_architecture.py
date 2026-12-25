"""Morland. Original geometry in survey metres, (along, across, height).

The old H and its terrace use a stone frame. The additions on the two streets
stand on square spreading piers, independently of the walls and glass.
"""

from itertools import pairwise
from math import cos, pi, sin, tau

import numpy as np
import shapely as sh
from paris_cite_letters import inscription
from paris_halles_mesh import (
    BRONZE,
    CLOSE,
    FAR,
    GLASS,
    IVORY,
    LIME,
    MID,
    STONE,
    TRIM,
    WARM,
    WOOD,
    ZINC,
    rectangle,
    sides,
)
from paris_industrial import disc, loft, pipe
from paris_marais_hotels import Face
from paris_morland_survey import CROWNS
from paris_statues import bulb

CONCRETE = (21, (202, 196, 183))
PALE = (21, (226, 217, 198))
STEEL = (43, (57, 65, 66))
MULLION = (43, (44, 49, 51))
PANE = (19, (110, 141, 147))
SMOKE = (19, (80, 105, 113))
CLEAR = (24, (159, 186, 190), 242)
ROOF = (10, (144, 147, 141), 128)
LAMP = (14, (252, 224, 172))
FOLIAGE = (31, (72, 111, 58), 23)
BARK = (0, (101, 82, 61))


def at(u, v, y):
    return u, v, y


def pendant(g, x, z, soffit, scale=1.0):
    y = soffit - 0.91 * scale
    r = 0.55 * scale
    for a in range(3):
        t = a * tau / 3
        g.beam((x, z, soffit), (x + r * cos(t), z + r * sin(t), y), 0.019, STEEL, TRIM)
    g.post((x, z), r + 0.024, y - 0.041, y + 0.024, STEEL, CLOSE, 16)
    disc(g, (x, z, y - 0.046), (0, 0, -1), r - 0.021, LAMP, CLOSE)
    disc(g, (x, z, y - 0.053), (0, 0, -1), 0.115 * scale, STEEL, TRIM)


def pier(g, x, z, bottom, top, rx, rz, r=0.41):
    """Four intersecting barrel segments, tangent at the foot and soffit."""
    spring = bottom + 0.96
    left, right = rx if isinstance(rx, tuple) else (rx, rx)
    front, back = rz if isinstance(rz, tuple) else (rz, rz)

    def rim(s, y):
        a, b, c, d = [r + (link - r) * s for link in (left, right, front, back)]
        return [(*p, y) for p in rectangle(x - a, z - c, x + b, z + d)]

    rings = [rim(0.0, bottom - 0.38)]
    for j in range(13):
        t = j * pi / 24.0
        rings.append(rim(1.0 - cos(t), spring + (top - spring) * sin(t)))
    loft(g, rings, CONCRETE, FAR)
    g.box(
        x - r - 0.02,
        z - r - 0.02,
        x + r + 0.02,
        z + r + 0.02,
        bottom - 0.32,
        bottom + 0.13,
        WARM,
        MID,
    )


def ring_wall(g, loop, y0, y1, mat, reach=FAR):
    for a, b in sides(loop):
        g.wall(a, b, y0, y1, mat, reach)


def ribbon(g, bounds, y0, y1, bays, rows=1, radius=0.0, *, angled=None):
    """Recessed mullions, floor bands and cylindrical end panes."""
    u, v, U, V = bounds
    outline = sh.box(u, v, U, V) if angled is None else sh.Polygon(angled)
    if radius:
        outline = outline.buffer(-radius).buffer(radius, quad_segs=6)
    loop = list(sh.orient_polygons(outline, exterior_cw=True).exterior.coords)[:-1]
    ring_wall(g, loop, y0, y1, PANE)
    g.slab(outline, y1, ROOF)
    g.slab(outline, y0, CONCRETE, underside=True)
    for a, b in sides(loop):
        f = Face(g, a, b)
        n = max(1, round(f.width / bays))
        for i in range(n):
            x = i * f.width / n
            g.beam(f.p(x, y0, 0.045), f.p(x, y1, 0.045), 0.092, MULLION, MID, 0.113)
            if f.width < 1.0:
                continue
            for j in range(rows):
                y = y0 + (y1 - y0) * j / rows
                if (i * 3 + j * 5 + i // 3) % 11 in (0, 2, 7):
                    f.panel(
                        x + f.width / (2 * n),
                        f.width / n - 0.05,
                        y + 0.02,
                        y + (y1 - y0) / rows - 0.02,
                        0.013,
                        SMOKE,
                        MID,
                    )
        for j, y in enumerate(np.linspace(y0 + 0.055, y1 - 0.055, rows + 1)):
            f.band(
                f.width / 2,
                f.width,
                y,
                0.12 if j % 2 == 0 else 0.058,
                0.116,
                MULLION,
                MID,
            )


def limestone(g, a, b, y0, y1, n, floors, *, balconies=False):
    """The concrete grid has wide raised stiles and continuous stone sills."""
    f = Face(g, a, b)
    width = f.width / n
    height = (y1 - y0) / floors
    for i in range(n + 1):
        x = i * width
        g.beam(f.p(x, y0, 0.07), f.p(x, y1, 0.07), 0.36, PALE, FAR, 0.39, True)
        if i == n:
            continue
        middle = x + width * 0.5
        f.panel(middle, 0.067, y0, y1, 0.06, STEEL, MID)
        for j in range(floors):
            y = y0 + j * height
            key = (i * 17 + j * 31 + j // 2) % 19
            if key < 6:
                f.panel(
                    middle,
                    width - 0.37,
                    y + 0.39,
                    y + height - 0.08,
                    0.028,
                    (PANE, SMOKE, GLASS)[key % 3],
                    MID,
                )
            if key in (4, 7, 9, 13):
                f.panel(
                    middle,
                    width - 0.41,
                    y + height * (0.45 + 0.03 * (key % 6)),
                    y + height - 0.17,
                    0.073,
                    (0, (153, 148, 133)),
                    CLOSE,
                )
            f.panel(
                middle,
                width - 0.36,
                y + height - 0.52,
                y + height - 0.46,
                0.08,
                STEEL,
                CLOSE,
            )
    for j in range(floors + 1):
        y = y0 + j * height
        f.band(f.width / 2, f.width, y, 0.55, 0.18, STONE, FAR)
        if j == floors:
            continue
        f.band(f.width / 2, f.width, y + 0.255, 0.056, 0.23, LIME, MID)
        if balconies:
            # Continuous slabs are physical. A fine rail and individual
            # balusters come into view only when flying beside the building.
            f.band(f.width / 2, f.width, y, 0.186, 0.96, CONCRETE, MID)
            g.beam(
                f.p(0, y + 0.975, 0.87),
                f.p(f.width, y + 0.975, 0.87),
                0.061,
                STEEL,
                MID,
            )
            f.panel(
                f.width / 2,
                f.width,
                y + 0.147,
                y + 0.921,
                0.865,
                (42, (66, 68, 64)),
                CLOSE,
            )
            for x in np.linspace(0.08, f.width - 0.08, n * 3 + 1):
                g.beam(
                    f.p(x, y + 0.05, 0.87), f.p(x, y + 0.966, 0.87), 0.033, STEEL, TRIM
                )


def storey(g, bounds, low, top, side_counts, floors, balconies=()):
    x, z, X, Z = bounds
    g.box(x, z, X, Z, low, top - 0.24, GLASS, FAR, ROOF, True)
    # Clockwise order gives outward-positive facade coordinates.
    for i, ((a, b), n) in enumerate(
        zip(sides([(X, z), (x, z), (x, Z), (X, Z)]), side_counts)
    ):
        if n:
            limestone(g, a, b, low, top, n, floors, balconies=i in balconies)
    g.box(x - 0.4, z - 0.4, X + 0.4, Z + 0.4, top - 0.24, top, PALE, FAR, ROOF, True)


def parapet(g, bounds, y):
    for a, b in sides(rectangle(*bounds)):
        f = Face(g, a, b)
        f.panel(f.width * 0.5, f.width, y, y + 0.94, 0.0, CLEAR, MID)
        g.beam((*a, y + 0.99), (*b, y + 0.99), 0.057, STEEL, MID)
        n = max(1, round(f.width / 1.53))
        for j in range(n):
            g.beam(
                f.p(f.width * j / n, y, 0.0),
                f.p(f.width * j / n, y + 0.99, 0.0),
                0.041,
                STEEL,
                CLOSE,
            )


def tower(g, h):
    cap = h["terrace"]
    cornice = cap - 3.68
    # The two ground-floor service cores flank a real tapering passage.
    for s in (-1, 1):
        edge = -20.05 if s < 0 else 21.97
        lip = 1.0 + s * 2.35
        a, b = sorted([lip, edge])
        g.box(a, -17.5, b, -4.2, 6.8, 13.3, CONCRETE)
        x, X = sorted([1.0 + s * 4.65, edge])
        for z, Z in [(-23.19, -17.5), (-4.2, 0.38)]:
            g.box(x, z, X, Z, 6.8, 13.3, GLASS)
            f = Face(g, (X, z), (x, z))
            for u in np.linspace(0.14, f.width - 0.14, 9):
                g.beam(f.p(u, 7.36, 0.1), f.p(u, 13.37, 0.1), 0.188, PALE, MID)
            g.box(x - 0.03, z - 0.16, X + 0.03, Z + 0.16, 11.12, 11.23, BRONZE, MID)
        for v in np.arange(-17.0, -4.9, 1.58):
            u = lip - 0.039 * s
            g.wall((u, v), (u, v + 1.4), 7.88, 11.36, SMOKE)
            g.wall(
                (u - 0.021 * s, v), (u - 0.021 * s, v + 1.4), 10.57, 10.64, STEEL, MID
            )
            g.box(u - 0.069, v - 0.068, u + 0.069, v + 0.045, 7.57, 12.95, STEEL, MID)
        for v in (-21, -3.3):
            g.box(lip - 0.22, v - 0.26, lip + 0.22, v + 0.26, 7.16, 13.42, PALE)
    storey(g, (-19.89, -23.07, 21.88, 0.38), 13.11, cornice, (19, 10, 19, 10), 13)
    for x in (-19.95, 21.93):
        for v in (-23.09, 0.32):
            g.box(x - 0.32, v - 0.42, x + 0.32, v + 0.42, 7.13, cornice, STONE)
    # Roof restaurant, projecting slab, terrace and smaller upper enclosure.
    ribbon(g, (-17.7, -21.5, 19.5, -1.7), cornice, cap - 0.32, 2.1)
    parapet(g, (-19.98, -23.24, 21.99, 0.43), cornice)
    g.box(-20.62, -23.68, 22.58, 0.69, cap - 0.33, cap, CONCRETE, FAR, ROOF, True)
    ribbon(g, (-16.42, -20.47, 19.0, -5.13), cap, h["upper"], 2.25, 2)
    for x in np.linspace(-19.3, 21.3, 11):
        for v in (-22.53, 0.08):
            g.post((x, v), 0.112, cornice, cap - 0.26, BRONZE, MID)
    for x in (-13.0, 0.0, 13.0):
        g.box(x - 1.6, -14.5, x + 1.6, -12.5, h["upper"], h["upper"] + 0.42, ZINC, MID)
    for z in (-19.8, -14.1, -8.6, -2.36):
        pendant(g, 1.0, z, 13.11, 0.75)


def greenhouse(g, x, z, Z, y):
    # A lightweight horticultural frame above the planted roof terraces.
    for i in range(2):
        u = x + (i - 0.5) * 3.76
        for v in np.arange(z + 0.39, Z - 1.7, 2.36):
            g.box(
                u - 1.37,
                v,
                u + 1.37,
                v + 1.54,
                y,
                y + 0.33,
                WOOD,
                CLOSE,
                (31, (107, 133, 61), 22),
            )
        for s in (-1, 1):
            X = u + 1.84 * s
            g.wall((X, z), (X, Z), y + 0.08, y + 1.93, CLEAR, MID)
            g.quad(
                (X, z, y + 1.93),
                (X, Z, y + 1.93),
                (u, Z, y + 2.49),
                (u, z, y + 2.49),
                CLEAR,
                MID,
            )
            g.beam((X, z, y + 1.93), (X, Z, y + 1.93), 0.076, BRONZE, MID)
        for v in np.linspace(z, Z, round((Z - z) / 2.8) + 1):
            g.strips(
                [
                    (u - 1.84, v, y),
                    (u - 1.84, v, y + 1.93),
                    (u, v, y + 2.49),
                    (u + 1.84, v, y + 1.93),
                    (u + 1.84, v, y),
                ],
                0.081,
                BRONZE,
                MID,
            )
        g.beam((u, z, y + 2.49), (u, Z, y + 2.49), 0.066, BRONZE, MID)


def wings(g, h):
    for west in (True, False):
        x, X = (-42.57, -29.12) if west else (31.08, 44.88)
        y = h["west" if west else "east"]
        g.box(x, -55.53, X, 25.32, 6.4, 13.36, SMOKE)
        storey(
            g,
            (x, -55.53, X, 25.32),
            13.28,
            y,
            (6, 35, 6, 35),
            8,
            (1,) if west else (3,),
        )
        g.box(x, 25.25, X, 30.23, 6.0, y - 6.15, STONE, FAR, ROOF)
        for a, b in sides([(X, -55.53), (x, -55.53), (x, 25.33), (X, 25.33)]):
            f = Face(g, a, b)
            n = round(f.width / 4.5)
            for j in range(n + 1):
                t = f.width * j / n
                g.beam(
                    f.p(t, 6.8, 0.14), f.p(t, 13.32, 0.14), 0.49, PALE, FAR, 0.59, True
                )
                if j < n:
                    f.panel(t + 0.5 * f.width / n, 0.095, 7.2, 13, 0.056, STEEL, MID)
            f.band(f.width / 2, f.width, 10.92, 0.17, 0.19, CONCRETE, MID)
        # Recessed links on both sides of the tall central pavilion.
        a, b = (-29.2, -19.8) if west else (21.71, 31.25)
        g.box(a, -20.23, b, -1.87, 6.6, 13.4, STONE)
        storey(g, (a, -20.23, b, -1.87), 13.26, y, (4, 0, 4, 0), 8)
        center = (x + X) / 2
        g.box(
            center - 3.6,
            -18.48,
            center + 3.6,
            -14.9,
            y,
            h["plant_room"],
            WARM,
            FAR,
            ROOF,
        )
        for z, Z in [(-53.0, -24.8), (-9.2, 22.85)]:
            greenhouse(g, center, z, Z, y)
        parapet(g, (x + 0.18, -55.33, X - 0.18, 25.0), y)


def arcades(g, h):
    y = h["arcade"]
    base = y - 0.42
    # Six spreading columns under the long glass box on the boulevard.
    g.box(-27.67, -57.37, 29.67, -48.23, base, y, CONCRETE, FAR, ROOF, True)
    ribbon(g, (-27.59, -57.31, 29.59, -48.29), y, h["hostel"], 1.63, 10, 1.08)
    for x in np.linspace(-21.42, 23.42, 6):
        pier(g, x, -52.8, h["entrance"], base, 4.475, 4.54, 0.46)
    for x in np.linspace(-16.94, 18.94, 5):
        pendant(g, x, -52.8, base)
    # Two narrow arcades return around the garden. The low roof opposite
    # the hostel joins them to the central block of the former prefecture.
    for u, U, axis in [(-29.21, -21.19, -21.82), (23.19, 31.21, 23.82)]:
        g.box(u, -48.23, U, -30.33, base, y, CONCRETE, FAR, ROOF, True)
        for v in (-46.28, -41.06, -35.84):
            pier(
                g,
                axis,
                v,
                h["garden"],
                base,
                (axis - u - 0.02, U - axis - 0.02),
                2.59,
                0.263,
            )
        for v in (-43.68, -38.45):
            pendant(g, (u + U) / 2, v, base, 0.75)
    g.box(-29.21, -30.33, 31.21, -23.53, base, y, CONCRETE, FAR, ROOF, True)
    for x in np.linspace(-21.5, 23.5, 10):
        pier(g, x, -29.66, h["garden"], base, 2.487, (0.632, 6.11), 0.275)
    for x in (-19.0, -9.0, 1.0, 11.0, 21.0):
        pendant(g, x, -26.57, base, 0.74)


def hall(g, h):
    # Small market hall. Its sliding doors are modelled in the open position.
    # No glass is drawn or collidable across the central aisle.
    floor = h["court"]
    roof = h["market"]
    high = roof - 0.39
    g.box(-7.74, 2.0, 9.67, 29.76, high, roof, CONCRETE, FAR, ROOF, True)
    ribbon(g, (-4.52, 2.57, 6.03, 29.72), roof, h["residence"], 2.18, 7, 0.64)
    parapet(g, (-7.56, 2.22, 9.49, 29.64), roof)
    for x in (-3.19, 4.81):
        for z in (4.38, 11.55, 18.72, 25.89):
            pier(g, x, z, float(floor), high, 3.988, 3.57, 0.356)
    for x in (-7.16, 8.85):
        g.wall((x, 4.27), (x, 26.01), floor - 0.32, high, CLEAR)
        for z in np.linspace(4.32, 25.96, 12):
            g.box(
                x - 0.055,
                z - 0.048,
                x + 0.055,
                z + 0.048,
                floor - 0.2,
                high,
                STEEL,
                MID,
            )
        for y in (8.12, 11.15, 13.07, 15.1):
            g.box(x - 0.067, 4.22, x + 0.067, 25.99, y - 0.04, y + 0.045, STEEL, MID)
    for z in (4.27, 26.01):
        # Paired transoms and slim black aluminium door frames.
        g.wall((-7.16, z), (8.85, z), 11.27, high, CLEAR)
        for u, U in [(-7.16, -1.84), (2.84, 8.85)]:
            g.wall((u, z), (U, z), floor - 0.35, 11.27, CLEAR)
            for x in np.linspace(u, U, 4):
                g.box(
                    x - 0.055,
                    z - 0.065,
                    x + 0.055,
                    z + 0.065,
                    floor - 0.19,
                    11.36,
                    MULLION,
                )
            for x in np.linspace(u + 0.18, U - 0.18, round((U - u) / 0.2)):
                disc(g, (x, z - 0.014, 9.12), (0, -1, 0), 0.043, IVORY, TRIM, 7)
        g.box(-7.2, z - 0.092, 8.89, z + 0.092, 11.19, 11.37, MULLION, FAR, STEEL, True)
        for x in np.linspace(-7.16, 8.85, 10):
            g.box(x - 0.037, z - 0.048, x + 0.037, z + 0.048, 11.37, high, STEEL, MID)
    # Suspended rings at two different levels so both remain legible on a
    # low pass under the high vault. A loose row of produce crates at each side.
    for x in (-4.65, 0.78, 6.4):
        for z in (7.37, 14.57, 21.86):
            pendant(g, x, z, high, 0.92)
    for side in (-1, 1):
        for i, z in enumerate((7.5, 11.45, 15.48, 19.5, 23.0)):
            u = 0.82 + side * 4.85
            g.box(
                u - 0.95,
                z - 1.41,
                u + 0.95,
                z + 1.41,
                floor - 0.18,
                floor + 0.79,
                (0, (112, 76, 51)),
                FAR,
                WOOD,
            )
            g.box(
                u - 1.01,
                z - 1.46,
                u + 1.01,
                z + 1.46,
                floor + 0.78,
                floor + 0.855,
                WOOD,
                MID,
            )
            for j in range(3):
                center = z - 0.93 + j * 0.93
                g.box(
                    u - 0.76,
                    center - 0.404,
                    u + 0.76,
                    center + 0.404,
                    floor + 0.855,
                    floor + 1.093,
                    (0, (194, 152, 106)),
                    MID,
                    (0, (81, 67, 48)),
                )
                for offset in (-0.18, 0.18):
                    for k in range(6):
                        color = (
                            (169, 61, 34),
                            (209, 143, 50),
                            (131, 151, 66),
                            (70, 111, 58),
                            (224, 187, 86),
                        )
                        mat = (0, color[(i * 3 + j + side) % 5])
                        x = u - 0.58 + 0.23 * k
                        bulb(
                            g,
                            at,
                            (x, center + offset, floor + 1.10),
                            (0.125, 0.155, 0.137),
                            mat,
                            TRIM,
                            5,
                            3,
                        )
                for k in (-1, 1):
                    g.wall(
                        (u - 0.764 * k, center - 0.19),
                        (u - 0.764 * k, center + 0.19),
                        floor + 0.925,
                        floor + 1.052,
                        IVORY,
                        TRIM,
                    )


def river_gate(g, h, courts):
    # A street front skewed to follow the existing party walls. The two
    # stair cores leave the stone-lined continuation of the passage open.
    top = h["arcade"] - 0.26
    loop = [(-8.04, 29.71), (10.02, 29.71), (9.82, 54.64), (-8.22, 56.04)]
    g.solid(loop, top, top + 0.4, CONCRETE, FAR, ROOF, True)
    ribbon(
        g,
        (-8.22, 29.71, 10.02, 56.04),
        top + 0.4,
        h["river"],
        1.7,
        10,
        0.64,
        angled=loop,
    )
    for x, X in [(-8.25, -3.39), (5.14, 10.06)]:
        g.box(x, 30.0, X, 46.6, 6.04, top, STONE, FAR)
        for z in (31.7, 34.9, 42.4, 45.21):
            side = 1 if X < 0 else -1
            q = X + 0.021 if X < 0 else x - 0.021
            g.wall((q, z - 0.94), (q, z + 0.94), 7.2, 10.5, SMOKE, MID)
            for shift in (-0.06, 0.06):
                g.wall(
                    (q + 0.016 * side, z + shift),
                    (q + 0.016 * side, z + shift + 0.04),
                    7.13,
                    10.52,
                    MULLION,
                    CLOSE,
                )
    for x in (-3.22, 4.97):
        for z in (31.95, 38.52, 44.88, 51.57):
            pier(g, x, z, courts.level(z), top, 4.078, 3.15, 0.388)
    for x in (-8.01, 9.85):
        g.wall((x, 45.94), (x, 55.25 if x < 0 else 54.34), 6.1, top, SMOKE)
    for z in (31.34, 36.78, 41.72, 48.28, 53.17):
        pendant(g, 0.91, z, top, 0.89)


def vegetation(g, h, courts):
    # The lidar points constrain height. The branch layout is procedural.
    for i, (u, v) in enumerate(CROWNS):
        y = courts.level(v)
        height = h[f"crown_{i}"] - y
        radius = min(2.64, 0.33 * height)
        pipe(
            g,
            [
                (u, v, y - 0.26),
                (u + 0.08, v, y + height * 0.31),
                (u - 0.13, v + 0.14, y + height * 0.71),
            ],
            [0.142, 0.107, 0.067],
            BARK,
            FAR,
            7,
        )
        bulb(
            g,
            at,
            (u, v, y + 0.759 * height),
            (radius * 0.78, radius * 0.76, height * 0.241),
            FOLIAGE,
            FAR,
            8,
            5,
        )
        for j in range(6):
            a = i * 1.63 + j * tau / 6
            r = radius * (0.54 + 0.12 * ((i + j) % 3))
            x, z = u + cos(a) * r, v + sin(a) * r
            tip = y + (0.54 + 0.088 * (j % 3)) * height
            g.beam((u + 0.05, v, y + 0.27 * height), (x, z, tip), 0.093, BARK, MID)
            green = [(87, 123, 61), (107, 139, 63), (79, 118, 64), (64, 100, 52)][
                (i + j) % 4
            ]
            bulb(
                g,
                at,
                (x, z, tip),
                (0.52 * radius, 0.55 * radius, 0.205 * height),
                (31, green, 23),
                MID,
                6,
                4,
            )
    for i, plot in enumerate(courts.gardens):
        curb = list(plot.exterior.coords)
        g.strips(
            [(x, z, courts.level(z) + 0.042) for x, z in curb], 0.151, LIME, MID, 0.141
        )
        x, z, X, Z = plot.bounds
        for j in range(int(plot.area * 0.31)):
            u = x + ((0.377 + j * 0.61803) % 1) * (X - x)
            v = z + ((0.738 + j * 0.31819) % 1) * (Z - z)
            if not sh.contains_xy(plot, u, v):
                continue
            t = (i + 3 * j) % 7
            scale = 0.54 + 0.072 * t
            green = (31, (83 + 6 * t, 112 + 5 * t, 54 + t), 23)
            bulb(
                g,
                at,
                (u, v, courts.level(v) + 0.23 * scale),
                (0.75 * scale, 0.69 * scale, 0.55 * scale),
                green,
                CLOSE,
                7,
                4,
            )


def build_island(g, h, courts):
    tower(g, h)
    wings(g, h)
    arcades(g, h)
    hall(g, h)
    river_gate(g, h, courts)
    vegetation(g, h, courts)
    # Low, planted service annex beside the quieter court on rue Schomberg.
    g.box(
        19.0, 9.85, 31.14, 25.27, 6.93, h["annex"], STONE, FAR, (31, (103, 127, 65), 22)
    )
    for k in range(5):
        z = 10.14 + k * 2.99
        g.wall((18.976, z), (18.976, z + 2.69), 7.88, 9.97, SMOKE, MID)
        g.box(18.89, z - 0.01, 19.01, z + 0.05, 7.53, 10.06, STEEL, MID)


def pavilion(g, h):
    """Replace only the boulevard facade under the preserved roof."""
    x = -100.67
    v = -61.27
    low = h["pavilion_paving"]
    spring = low + 6.03
    radius = 5.29
    eave = h["pavilion_eaves"]
    peak = max(h["pavilion_pediment"], h["pavilion_ridge"]) + 0.53

    # The glazed entrance is closed. Recess the panes behind a real stone
    # intrados; retain the old longitudinal skylight and the adjoining walls.
    def p(i, y, d=0.0):
        return x + i, v - d, y

    def arc(r):
        return [(r * cos(a), spring + r * sin(a)) for a in np.linspace(0, pi, 37)]

    wall = sh.Polygon(
        [
            (-12.03, low - 0.82),
            (-12.03, eave + 0.42),
            (-7.3, eave + 0.42),
            (0, peak),
            (7.3, eave + 0.42),
            (12.03, eave + 0.42),
            (12.03, low - 0.82),
        ]
    )
    hole = sh.Polygon([(-radius, low - 1.09), (radius, low - 1.09), *arc(radius)])
    face = wall.difference(hole)
    for tri in sh.get_parts(sh.constrained_delaunay_triangles(face)):
        g.tri(*(p(i, y) for i, y in list(tri.exterior.coords)[:3]), STONE)
    for a, b in pairwise(face.exterior.coords):
        g.quad(p(*a), p(*b), p(*b, -0.61), p(*a, -0.61), WARM)
    # Black iron frame, fanlight with a second, concentric row of panes.
    g.wall((x - radius, v + 0.46), (x + radius, v + 0.46), low - 0.4, spring, GLASS)
    for q, r in pairwise(arc(radius + 0.02)):
        g.tri(p(0, spring, -0.46), p(*q, -0.46), p(*r, -0.46), PANE)
    for i in np.linspace(-radius, radius, 9):
        g.beam(p(i, low - 0.22, -0.37), p(i, spring, -0.37), 0.132, MULLION, MID)
    for y in [low + 0.19, low + 2.76, low + 3.35, spring - 0.11]:
        g.beam(p(-radius, y, -0.374), p(radius, y, -0.374), 0.163, MULLION, MID)
    for r, size, d in [
        (radius, 0.184, -0.35),
        (radius * 0.59, 0.082, -0.34),
        (radius * 0.235, 0.138, -0.33),
        (radius + 0.17, 0.204, 0.119),
        (radius + 0.45, 0.121, 0.113),
    ]:
        g.strips([p(*a, d) for a in arc(r)], size, MULLION if d < 0 else PALE, MID)
    for angle in np.linspace(0, pi, 23):
        a, b = cos(angle), sin(angle)
        g.beam(
            p(0.58 * a, spring + 0.58 * b, -0.33),
            p(radius * a, spring + radius * b, -0.33),
            0.069,
            MULLION,
            MID,
        )
    for j in range(29):
        a, b = pi * (j + 0.03) / 29, pi * (j + 0.97) / 29
        ring = [
            (a, radius + 0.21),
            (a, radius + 0.47),
            (b, radius + 0.47),
            (b, radius + 0.21),
        ]
        g.quad(
            *(p(r * cos(t), spring + r * sin(t), 0.164) for t, r in ring),
            LIME if j % 2 else WARM,
            CLOSE,
        )
    for s in (-1, 1):
        for i in (5.66, 7.97, 11.67):
            mid = x + s * i
            top = eave + 0.24 if i > 7 else spring
            g.box(
                mid - 0.28, v - 0.35, mid + 0.28, v + 0.17, low - 0.49, top, PALE, FAR
            )
            for y in np.arange(low + 0.43, top - 0.12, 0.51):
                g.box(
                    mid - 0.31,
                    v - 0.41,
                    mid + 0.31,
                    v - 0.34,
                    y,
                    y + 0.042,
                    WARM,
                    CLOSE,
                )
            g.box(
                mid - 0.39,
                v - 0.48,
                mid + 0.39,
                v + 0.15,
                low - 0.03,
                low + 0.56,
                WARM,
                MID,
            )
            g.box(
                mid - 0.39,
                v - 0.47,
                mid + 0.39,
                v + 0.15,
                top - 0.24,
                top + 0.07,
                LIME,
                MID,
            )
        mid = x + 9.84 * s
        g.box(
            mid - 1.28, v - 0.15, mid + 1.28, v - 0.008, low + 0.77, eave - 0.55, WARM
        )
        g.box(
            mid - 1.055,
            v - 0.161,
            mid + 1.055,
            v - 0.15,
            low + 1.09,
            eave - 0.95,
            SMOKE,
        )
        for y in np.linspace(low + 1.13, eave - 0.9, 7):
            g.beam(
                (mid - 1.12, v - 0.184, y),
                (mid + 1.12, v - 0.184, y),
                0.103,
                STEEL,
                CLOSE,
            )
        for shift in (-0.67, 0.0, 0.67):
            g.beam(
                (mid + shift, v - 0.185, low + 1.15),
                (mid + shift, v - 0.185, eave - 0.92),
                0.093,
                STEEL,
                CLOSE,
            )
        for y in np.arange(low + 0.61, spring + 0.08, 0.51):
            g.beam(p(5.96 * s, y, 0.024), p(7.7 * s, y, 0.024), 0.026, WARM, CLOSE)
        g.box(
            mid - 2.37,
            v - 0.49,
            mid + 2.2,
            v + 0.45,
            eave + 0.18,
            eave + 0.59,
            PALE,
            FAR,
            STONE,
            True,
        )
        g.strips(
            [p(7.27 * s, eave + 0.35, 0.24), p(0, peak, 0.24)], 0.42, PALE, FAR, 0.33
        )
        g.strips(
            [p(7.27 * s, eave + 0.12, 0.30), p(0, peak - 0.23, 0.30)], 0.113, WARM, MID
        )
        edge = [
            (mid + 2.21 * cos(a), v - 0.19, eave + 0.65 + 0.61 * sin(a))
            for a in np.linspace(0.0, pi, 17)
        ]
        g.strips(edge, 0.178, PALE, MID)
        for a, b in pairwise(edge):
            g.tri((mid, v - 0.17, eave + 0.55), a, b, STONE, MID)
    inscription(
        g,
        lambda u, d, y: (
            x - 6.46 * sin(u / 6.46),
            v - d,
            spring + (6.46 + y) * cos(u / 6.46),
        ),
        "PAVILLON DE L’ARSENAL",
        0.0,
        0.085,
        0.087,
        BRONZE,
        CLOSE,
    )
    for x0 in (-0.79, 0.79):
        g.beam(p(x0, low + 1.06, -0.25), p(x0, low + 1.76, -0.25), 0.068, BRONZE, CLOSE)
