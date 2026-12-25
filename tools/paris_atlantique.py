"""Montparnasse station with the elevated Jardin Atlantique and open tracks."""

from math import cos, sin, pi
from itertools import pairwise
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles import nearby
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, LIME, plane, circle
from paris_industrial import lathe
from paris_montmartre import lettering
from paris_paroisses import CHALK, ZINC, DARK
from paris_ordres import SLATE, LEAD, SKY, RIB
from paris_quais import GIRDER, STEEL, PANEL, band, tracks, glass_grid

WATER = (34, (53, 108, 119), 4)
CLAY = (4, (88, 126, 161))
GRASS = (31, (106, 146, 69), 22)
DECK = (36, (191, 179, 156))
SAND = (36, (207, 190, 154))


def approach(x):
    # The west path drops to the existing access at 41.80 m by the parapet.
    return 0.84 * min(1.0, max(0.0, (-66.83 - x) / 8.34))


def adjust_garden(source, patch, site):
    frame = Frame(*site["frame"])
    zone = sh.transform(sh.box(-76.3, 36.21, 86.67, 258.31), frame.world)
    deck = site["controls"]["court_garden"][1]
    # Keep trees at their actual plan position, clip the few crowns from
    # inside the old head building, and plant at the new upper deck level.
    for i, layer, detail, size, box, mesh in nearby(source, zone.bounds):
        if layer != 3:
            continue
        x, z = frame.local(mesh[:, ::2][:, :2]).T
        here = sh.contains_xy(zone, mesh[:, 0], mesh[:, 2])
        if not here.any():
            continue
        turf = here & (z > 67.4) & (z < 239.03) & (x > -72.7) & (x < 82.01)
        omit = here & (
            (z < 64.83)
            | (
                turf
                & (
                    ((x < -32.4) & (x > -55.34) & (z > 91) & (z < 227.5))
                    | (abs(x - 4.1) < 4)
                    | ((x - 4) ** 2 + (z - 153) ** 2 < 12.5**2)
                )
            )
        )
        updated = mesh.copy()
        updated[turf, 1] = [deck - 0.045 - approach(u) for u in x[turf]]
        patch.replace(i, len(mesh), size, layer, detail, updated[~omit])


def tennis(g, x, z, b):
    # Twin service boxes and alleys, a real net and corner posts.
    w = 6.01
    r = 12.19
    g.box(x - w - 2.23, z - r - 3.78, x + w + 2.23, z + r + 3.78, b - 0.1, b + 0.14, CLAY)
    for u in (-w, -4.47, 0, 4.47, w):
        extent = 6.33 if not u else r
        g.beam(
            (x + u, z - extent, b + 0.155), (x + u, z + extent, b + 0.155), 0.081, CHALK, MID, 0.035
        )
    for v in (-r, -6.33, 6.33, r):
        width = 4.47 if abs(v) < r else w
        g.beam(
            (x - width, z + v, b + 0.163), (x + width, z + v, b + 0.163), 0.084, CHALK, MID, 0.032
        )
    for s in (-1, 1):
        g.post((x + s * 6.38, z), 0.075, b + 0.09, b + 1.25, STEEL, MID, 6)
    g.beam((x - 6.38, z, b + 1.21), (x + 6.38, z, b + 1.21), 0.074, CHALK, MID)
    for j in range(1, 8):
        y = b + 0.22 + 0.114 * j
        g.beam((x - 6.36, z, y), (x + 6.36, z, y), 0.033, DARK, CLOSE)


def jardin(g, h):
    b = h["garden"]
    # All paved and planted polygons are disjoint. Coplanar turf decals
    # would flicker during approaches along the central promenade.
    envelope = sh.box(-75.17, 44.77, 85.73, 260.62)
    bed = sh.box(-66.83, 71.54, 79.8, 238.72)
    plaza = sh.Point(4.1, 153).buffer(13.13, quad_segs=12)
    walks = sh.union_all(
        [
            plaza,
            sh.box(0.36, 70, 7.85, 241),
            sh.box(-68.1, 85, 81, 91.33),
            sh.box(-67, 223, 81, 228),
            sh.box(-32.8, 151.27, 79.82, 154.78),
            sh.box(-34.0, 71, -30.45, 239),
            sh.box(31.3, 71, 35.0, 239),
            sh.box(60.8, 71, 64.9, 239),
        ]
    )
    g.slab(bed.difference(walks), b, GRASS)
    g.slab(walks.intersection(bed), b, SAND)

    def upper(x, z):
        return b - approach(x)

    ramp = sh.box(-75.17, 44.77, -66.83, 260.62)
    g.slab(envelope.difference(bed).difference(ramp), b, DECK)
    g.slab(ramp, upper, DECK)
    g.slab(envelope, b - 1.6, LEAD, FAR, True)
    rim = list(envelope.difference(ramp).union(ramp).exterior.coords)
    for a, c in pairwise(rim):
        g.quad((*a, b - 1.6), (*c, b - 1.6), (*c, upper(*c)), (*a, upper(*a)), STONE)
        g.beam((*a, upper(*a) + 0.38), (*c, upper(*c) + 0.38), 0.71, STONE, FAR, 0.87)
    for x in (-69, -42, -14, 14, 42, 69):
        for z in range(55, 251, 26):
            g.box(x - 0.67, z - 0.67, x + 0.67, z + 0.67, h["rail"] - 0.56, b - 1.54, WARM)
    for i in range(4):
        tennis(g, -45.14, 106.34 + i * 33.38, b)
    for sign in (-1, 1):
        g.box(
            4.1 + sign * 21 - 5,
            147.81,
            4.1 + sign * 21 + 5,
            158.03,
            b + 0.024,
            b + 0.51,
            LIME,
            cap=WATER,
        )
        for j in range(3):
            x = 4.1 + sign * (18.1 + j * 2.9)
            g.post((x, 153), 0.139, b + 0.46, b + 0.85, SKY, MID)
    lathe(
        g,
        4.1,
        153,
        [(b, 4.16), (b + 0.61, 4.16), (b + 0.79, 3.98), (b + 0.79, 3.54), (b + 0.54, 3.45)],
        LIME,
        FAR,
        32,
    )
    g.slab(sh.Polygon(circle((4.1, 153), 3.49, 32)), b + 0.63, WATER)
    g.post((4.1, 153), 0.48, b + 0.59, b + 5.86, RIB, FAR, 12)

    # Inclined instrument ring of the weather fountain.
    def ring(a):
        return 4.1 + 3.75 * cos(a), 153 + 2.84 * sin(a), b + 4.77 + 2.38 * sin(a)

    g.strips([ring(j * pi / 18) for j in range(37)], 0.19, STEEL, FAR)
    for i in range(8):
        g.beam((4.1, 153, b + 4.77), ring(i * pi / 4), 0.065, GIRDER, MID)
    for x in (-60.21, 31.12):
        for j in range(3):
            u = x + 15.2 * j
            z = 246.8 if x > 0 else 250.9
            t = h["tennis" if x < 0 else "vent"]
            g.box(u, z - 7.11, u + 14.9, z + 7.13, b, t - 0.94, SKY, cap=RIB)
            for s in (-1, 1):
                g.quad(
                    (u, z + s * 7.12, t),
                    (u + 14.92, z + s * 7.12, t),
                    (u + 14.92, z, t - 0.61),
                    (u, z, t - 0.61),
                    CHALK,
                )
    # Low, rounded office volumes set back from the garden.
    for x, w, z, t in (
        (-48, 20, 56.84, h["side"]),
        (1.72, 22.07, 55, h["sphere"]),
        (48, 19, 53.01, h["side"] - 0.12),
    ):
        loop = [(x + w * cos(j * pi / 18), z + 11.31 * sin(j * pi / 18)) for j in range(36)]
        g.solid(loop, b - 0.06, t, PANEL, FAR, ZINC)
        for y in (b + 1, b + 3.83, b + 6.74, b + 9.13):
            g.strips([(*p, y) for p in loop + [loop[0]]], 0.46, CHALK, FAR, 0.36)
        for a, c in pairwise(loop + [loop[0]]):
            g.beam((*a, b), (*a, t), 0.22, RIB, MID)
    for x in (-48.6, 46.6):
        g.box(x - 23, 42.0, x + 23, 58.4, b - 0.17, b + 7.31, STONE, FAR, LEAD)
    for i in range(8):
        x = -27.5 + i * 8
        g.beam((x, 31, b - 0.34), (x, 53, b - 0.34), 0.6, RIB, FAR, 0.83)


def montpar(g, h):
    b = h["street"]
    a = h["ledge"]
    # Rear tracks below the deck are separate collision surfaces. The
    # overlying park is supported on pillars. Its north end meets the hub.
    tracks(g, -62.41, 247.0, 224.86, h["rail"], 10, 13.93, (2, 6))
    jardin(g, h)
    g.box(-85.61, 0.21, 78.91, 20.33, b - 2, a, (43, (173, 167, 155)), cap=ZINC)
    g.box(-75.44, 4.22, -47.49, 17.92, a - 0.2, h["block"], RIB, cap=SLATE)
    for x0, x1, z in ((78.31, -84.68, 0.21), (-85.01, 78.68, 20.33)):
        f, width = plane((x0, z), (x1, z))
        for i in range(11):
            y = 44.46 + i * 3.93
            band(g, f, 0, width, y, y + 2.41, PANEL, 0.18, FAR)
            band(g, f, 0, width, y + 2.42, y + 2.72, CHALK, 0.27, MID)
        for i in range(66):
            u = (i + 0.41) * width / 66
            band(g, f, u - 0.121, u + 0.121, 43.53, a - 0.27, LIME, 0.35, MID)
    # Curved headwall and the inclined glass canopy at the main entrance.
    c = h["head"]

    def f(u, y, d=0):
        q = 1 - (u / 43) ** 2
        return u, -40.65 - 6.17 * q - d, y

    for i in range(28):
        x = -43 + i * 86 / 28
        v = x + 86 / 28
        arch = 4.53 * (1 - (x / 43) ** 2)
        arch2 = 4.53 * (1 - (v / 43) ** 2)
        g.quad(
            f(x, b - 0.72), f(v, b - 0.72), f(v, c - 4.3 + arch2), f(x, c - 4.3 + arch), PANEL, FAR
        )
        g.quad(
            f(x, c - 4.3 + arch),
            f(v, c - 4.3 + arch2),
            (v, 0, c - 0.28),
            (x, 0, c - 0.28),
            SKY,
            FAR,
        )
        g.beam(f(x, b, 0.16), f(x, c - 4.28 + arch, 0.16), 0.154, STEEL, FAR)
        g.beam(f(x, c - 4.18 + arch, 0.11), f(v, c - 4.18 + arch2, 0.11), 0.46, RIB, FAR)
        g.beam(f(x, c - 4.25 + arch), (x, 0, c - 0.17), 0.16, RIB, MID)
    for j in range(5):
        y = b + 2.77 + j * 2.44
        g.strips([f(x * 43 / 14, y, 0.18) for x in range(-14, 15)], 0.14, RIB, MID)
    g.box(-41.91, -49.07, 41.91, -45.71, b + 3.5, b + 3.82, STEEL, FAR, SKY, True)
    lettering(
        g, lambda x, y, d: f(-x, y, d), "MONTPARNASSE", b + 4.92, 0.56, 0.47, (14, (176, 188, 198))
    )
    for i in range(-4, 5):
        x = i * 7.83
        g.beam(f(x, b + 0.14, 0.51), f(x, b + 3.46, 0.51), 0.21, CHALK, FAR)
        g.beam(
            f(x - 3.24, b + 3.43, 0.47),
            f(x + 3.24, b + 3.43, 0.47),
            0.13,
            (14, (235, 186, 109)),
            MID,
        )
    for x in (-85.61, 78.91):
        out = -0.154 if x < 0 else 0.154
        for i in range(12):
            y = 41.37 + 3.85 * i
            g.quad(
                (x + out, 0.96, y),
                (x + out, 19.65, y),
                (x + out, 19.65, y + 2.35),
                (x + out, 0.96, y + 2.35),
                PANEL,
                MID,
            )
    for sign in (-1, 1):
        end = [
            (43 * sign, -40.66),
            (55 * sign, -40.61),
            (120 * sign, 3.72),
            (120 * sign, 47.26),
            (84 * sign, 47.26),
            (84 * sign, -0.04),
            (43 * sign, -0.04),
        ]
        g.solid(end, b - 2.14, c - 0.89, STONE, FAR, ZINC)
        a1, a2 = end[1:3]
        if sign > 0:
            a1, a2 = a2, a1
        wing, width = plane(a1, a2)
        glass_grid(g, wing, 2, width - 1.83, b + 2.06, c - 2.4, 24, 4)
        for j in range(13):
            u = 1.96 + j * (width - 3.9) / 12
            g.beam(wing(u, b - 0.47, 0.29), wing(u, c - 0.99, 0.29), 0.53, CHALK, FAR)
