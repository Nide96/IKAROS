"""Elevated gallery, coloured bays, library and planted wall at quai Branly."""

from math import cos, sin, pi, ceil
from itertools import pairwise
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles_mesh import FAR, MID, CLOSE, plane
from paris_industrial import lathe
from paris_quais import glass_grid, band
from paris_paroisses import CHALK, ZINC
from paris_ordres import LEAD, RIB

PAINT = (43, (115, 47, 38))
RED = (43, (155, 50, 37))
SCREEN = (34, (99, 141, 145), 4)
INK = (43, (63, 47, 45))
BLIND = (43, (59, 58, 50))
PANEL = (34, (60, 86, 92), 5)
ROOF = (4, (174, 126, 111))
GARDEN = (0, (70, 96, 55))
COLOURS = [
    (147, 50, 46),
    (170, 75, 47),
    (217, 138, 39),
    (143, 58, 45),
    (93, 61, 55),
    (153, 38, 38),
    (178, 82, 47),
    (195, 99, 51),
    (166, 49, 39),
    (185, 62, 47),
    (92, 57, 51),
    (162, 51, 43),
]


def volume(g, outline, b, h, mat, cap=ROOF):
    g.solid(outline, b, h, mat, FAR, cap, True)


def leafwall(g, f, w, b, t):
    # Alternating apertures and planted pockets. Relief follows the
    # planting bays, not the joints of the decorative window grid.
    palette = (
        (45, 80, 54),
        (62, 103, 46),
        (87, 124, 63),
        (99, 120, 54),
        (72, 113, 72),
        (53, 99, 61),
        (107, 144, 63),
    )
    for k in range(5):
        h = b + (t - b) * k / 5
        pitch = (t - b) / 5
        for j in range(24):
            u = (j + 0.5) * w / 24
            q = w / 48
            if (j + 2 * k) % 6 in (1, 2) and 1 <= j < 22:
                band(g, f, u - q, u + q, h + 0.51, h + pitch - 0.26, PANEL, 0.25, FAR)
                g.beam(f(u - q, h + 0.47, 0.39), f(u + q, h + 0.47, 0.39), 0.34, RIB, MID, 0.14)
                g.beam(f(u - q, h + 0.49, 0.36), f(u - q, h + pitch - 0.21, 0.36), 0.14, BLIND, MID)
                continue
            for i in range(3):
                y = h + pitch * i / 3
                d = 0.23 + 0.071 * ((j * 35 + 17 * i + k * 9) % 6)
                colour = (0, palette[(17 * j + 11 * i + 5 * k) % len(palette)])
                band(g, f, u - q, u + q, y, y + pitch / 3, colour, d, FAR)
                for z in range(2):
                    a = u - q + 0.76 * z
                    g.tri(
                        f(a, y + 0.22, d + 0.02),
                        f(a + 0.8, y + 0.41, d + 0.02),
                        f(a + 0.44, y - 0.11, d + 0.42),
                        colour,
                        MID,
                    )


def museum_wall(g, h, site):
    frame = Frame(*site["frame"])
    block = sh.transform(sh.from_wkt(site["plots"]["0241924903"]), frame.local)
    (block,) = sh.get_parts(block)
    top = h["living_wall"]
    g.solid(list(block.exterior.coords)[:-1], 1.4, top, GARDEN, FAR, ZINC)
    for a, c in pairwise(list(block.simplify(0.41).exterior.coords)):
        if sh.is_ccw(block.exterior):
            a, c = c, a
        f, w = plane(a, c)
        if w < 2:
            continue
        if max(a[1], c[1]) < -40:
            leafwall(g, f, w, 6.6, top)
        else:
            glass_grid(
                g, f, 0.25, w - 0.25, 7.36, top - 0.69, max(2, round(w / 1.82)), 6, PANEL, INK
            )
        g.beam(f(0.01, top, 0.09), f(w - 0.01, top, 0.09), 0.32, BLIND, FAR, 0.43)


def branly(g, h, site):
    museum_wall(g, h, site)
    up = h["middle"]
    under = h["street"] + 7.82
    # The long wall is not planar. The footprint turns towards the river
    # near the east tip. Keep the taper and recess on the garden face.
    front = [
        (-84.0, -8.1),
        (-62.74, -11.1),
        (-56.45, -15.99),
        (-23.3, -17.61),
        (-3.2, -18.14),
        (18.12, -16.88),
        (39.14, -14.53),
        (54, -12.24),
        (71.48, -9.17),
        (84.71, -5.7),
        (99.84, -1.62),
        (107.61, 1.21),
    ]
    back = [
        (103.76, 28.17),
        (23.16, 11.86),
        (33.53, 8.64),
        (33.62, 6.39),
        (-7.49, 11.9),
        (-58.47, 20.78),
        (-84.21, 28.14),
    ]
    volume(g, front + back, under, up, PAINT)
    # The visible concrete shafts stop at the ground. No foundation
    # prism or balcony mesh closes the route below the gallery.
    for j in range(14):
        x = -75 + j * 13.34
        z = -1.05 + (0.00223 * x * x if x > 0 else -0.066 * x)
        for side in (-1, 1):
            v = z + side * (6.78 if x < 12 or x > 46 else 5.26)
            p = x + 2.35 * side * (j % 2)
            g.post((p, v), 0.563 + 0.14 * (j % 3), 0.31, under, PAINT, FAR, 10)
            g.post((p, v), 0.86, under - 0.48, under + 0.01, INK, MID, 10)
    for a, c in pairwise(front):
        f, w = plane(c, a)
        glass_grid(
            g, f, 0, w, under + 0.16, up - 0.83, max(2, round(w / 2.26)), 3, SCREEN, INK, 0.09
        )
        for i in range(ceil(w / 1.23)):
            u = w * (i + 0.54) / ceil(w / 1.23)
            g.beam(f(u, under + 3.1, 0.42), f(u, up - 0.27, 0.87), 0.177, BLIND, MID, 0.28)
        for y in (under + 0.26, under + 3.18, up - 0.66):
            g.beam(f(0.01, y, 0.35), f(w - 0.01, y, 0.35), 0.79, INK, FAR, 0.36)
    # Plan positions taken from the projecting portions of the building
    # footprint. Separate LiDAR windows establish the top of every bay.
    boxes = [
        (-60.21, -19.83, 7.55),
        (-40.35, -21.24, 6.12),
        (-20.2, -24.12, 4.01),
        (-7.22, -22.87, 6.28),
        (4.39, -21.59, 6.12),
        (21.89, -20.71, 6.93),
        (28.18, -22.54, 4.67),
        (42.38, -18.54, 5.55),
        (58.94, -16.34, 8.12),
        (75.14, -14.07, 5.62),
        (88.14, -12.91, 4.51),
        (103.42, -7.41, 4.91),
    ]
    for j, (u, v, w) in enumerate(boxes):
        y = h[f"roof_box_{j}"]
        b = max(under + 0.27, y - (6.53, 5.21, 4.82, 7.04)[j % 4])
        angle = 0.00277 * u + 0.022

        def p(a, d):
            return u + a * cos(angle) - d * sin(angle), v + a * sin(angle) + d * cos(angle)

        outline = [p(-w / 2, 0), p(w / 2, 0), p(w / 2, 9.17), p(-w / 2, 9.17)]
        volume(g, outline, b, y, (43, COLOURS[j]), INK)
        for s in (-1, 1):
            g.beam(
                (*p(w * 0.495 * s, -0.013), b), (*p(w * 0.495 * s, -0.013), y), 0.067, INK, CLOSE
            )
    for a, c in pairwise(back):
        f, w = plane(c, a)
        if w > 8:
            glass_grid(
                g,
                f,
                0.32,
                w - 0.31,
                under + 0.22,
                under + 5.23,
                max(3, int(w / 1.67)),
                2,
                PANEL,
                INK,
            )
            for i in range(ceil(w / 4.7)):
                u = w * (i + 0.5) / ceil(w / 4.7)
                g.beam(f(u, under + 6.11, 0.22), f(u, up - 0.62, 0.22), 0.16, RED, MID)
    # Low glazed central core and raised east salon.
    base = h["podium"]
    lathe(g, -32.2, 12.41, [(0.88, 21.14), (base, 21.14)], PANEL, FAR, 48, True)
    for i in range(48):
        x = -32.2 + 21.18 * cos(i * pi / 24)
        z = 12.41 + 21.18 * sin(i * pi / 24)
        g.beam((x, z, 2.1), (x, z, base), 0.245, CHALK, MID)
    volume(
        g, [(-75, -9.65), (-42, -15.3), (-36, 16), (-71, 23.34)], up - 0.12, h["west"], CHALK, CHALK
    )
    g.box(-23.1, -0.54, -20.13, 2.62, up, h["library"], PAINT, cap=LEAD)
    salon = [
        (76.0 + 21.54 * cos(j * pi / 24), 9.98 + 11.41 * sin(j * pi / 24) + 3.62 * cos(j * pi / 24))
        for j in range(48)
    ]
    volume(g, salon, up - 0.16, h["east"], PANEL, CHALK)
    g.strips([(*p, h["east"] - 0.38) for p in salon + [salon[0]]], 0.48, CHALK, FAR)
    # Bridge to the administration wing, and separate glazed stair at east.
    volume(
        g,
        [(-100.41, -25.72), (-68.64, -32.76), (-66.2, -24.3), (-97.13, -13.02)],
        10.12,
        h["link"],
        PAINT,
    )
    volume(
        g, [(-95.2, -6.5), (-72.62, -11.1), (-69.96, 9.38), (-85.0, 28.04)], 7.51, h["west"], INK
    )
    g.box(104.0, 3.2, 111.1, 26.29, 1.72, h["screen"], PANEL, cap=ZINC)
    glass_grid(
        g, lambda u, y, d=0: (111.1 + d, u, y), 3.29, 26.23, 7.42, h["screen"], 9, 3, SCREEN, RIB
    )
