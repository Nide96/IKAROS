"""Saint-Gervais and Saint-Sulpice: two different west fronts and roof sections."""

from math import cos, sin, pi
from itertools import pairwise
import numpy as np
from paris_auxerrois import glass
from paris_eustache import arc, arch
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, SHADE, LIME, circle, plane
from paris_industrial import lathe
from paris_statues import robed
from paris_ordres import panel_door, engaged
from paris_ordres import (
    LEAD,
    SLATE,
    TRIMSTONE,
    SHUTTER,
    RIB,
    STAINED,
    west,
    side,
    column,
    tympanum,
    drum,
    vault,
)

BRASS = (44, (205, 164, 92), 221)
PALE = (21, (214, 202, 178))
BED = (21, (163, 148, 128))
DARK = (43, (37, 43, 48))
CLOCK = (0, (46, 61, 65))


def trim(g, a, b, width, h, mat=LIME):
    g.box(a, -width, b, width, h - 0.27, h + 0.08, mat, FAR, bottom=True)


def roof(g, along, start, stop, r, eave, peak, center=0, mat=SLATE):
    """Gable with continuous ridge and folded eaves."""

    def pt(x, v, h):
        return (x, v + center, h) if along else (center + v, x, h)

    for sign in (-1, 1):
        a, b = pt(start, r * sign, eave), pt(stop, r * sign, eave)
        g.quad(a, b, pt(stop, 0, peak), pt(start, 0, peak), mat)
        g.beam(a, b, 0.30, RIB, FAR)
    for x in (start, stop):
        g.tri(pt(x, -r, eave), pt(x, 0, peak), pt(x, r, eave), STONE)
    g.beam(pt(start, 0, peak), pt(stop, 0, peak), 0.24, LEAD, FAR)


def cross(g, x, z, b, size):
    g.post((x, z), 0.14 * size, b, b + 0.34 * size, LEAD, FAR)
    g.beam((x, z, b + 0.29 * size), (x, z, b + size), 0.075 * size, BRASS, MID, ends=True)
    g.beam(
        (x, z - 0.24 * size, b + 0.71 * size),
        (x, z + 0.24 * size, b + 0.71 * size),
        0.071 * size,
        BRASS,
        MID,
        ends=True,
    )


def nave(g, h, *, gothic, start, choir, half, aisle, crossing, arm, transverse, lower, eave, bays):
    base = h["street"] - 2.25
    ridge = h["ridge"]
    top = h["transept"]
    # Merge the two gables along their valleys. No overlapping flat caps
    # are used to bridge the transept.
    g.box(start, -half, choir, half, base, eave, STONE)
    g.box(crossing - transverse, -arm, crossing + transverse, arm, base, eave - 0.07, WARM)
    roof(g, True, start, choir, half + 0.15, eave, ridge)
    roof(g, False, -arm - 0.1, arm + 0.1, transverse + 0.15, eave - 0.04, top, crossing)
    for sign in (-1, 1):
        z = aisle * sign
        outside = side(z)
        high = side(sign * half)
        for a, b, n in bays:
            inner = sign * (half - 0.19)
            u, v = sorted((inner, z))
            g.box(a, u, b, v, base, lower, PALE)
            fall = h["aisle"] if not gothic else lower + 5.73
            g.quad((a, inner, fall), (a, z, lower), (b, z, lower), (b, inner, fall), LEAD)
            for x in (a, b):
                g.tri((x, inner, lower), (x, z, lower), (x, inner, fall), WARM)
            for y in (lower - 0.52, base + 5.09):
                g.beam(outside(a, y), outside(b, y), 0.42, LIME, FAR)
            width = (b - a) / n
            for j in range(n):
                x = a + width * (j + 0.5)
                radius = min(width * 0.32, 2.1)
                if gothic:
                    glass(g, outside, x, base + 6.01, lower - 1.04, 2 * radius, 2)
                    glass(g, high, x, fall + 0.17, eave - 0.91, 2 * radius, 3)
                else:
                    arch(
                        g,
                        outside,
                        x,
                        base + 5.74,
                        lower - radius - 1.23,
                        radius,
                        STAINED,
                        divisions=3,
                        tracery=False,
                    )
                    arch(
                        g,
                        high,
                        x,
                        fall + 0.25,
                        eave - radius - 1.24,
                        radius,
                        STAINED,
                        divisions=3,
                        tracery=False,
                    )
                post = x + width / 2
                g.box(post - 0.35, z - 0.55, post + 0.35, z + 0.55, base, lower + 0.62, STONE)
                g.beam(outside(post, lower + 0.6), high(post, fall + 0.56), 0.48, WARM, FAR, 0.39)
                g.beam(high(post, fall), high(post, eave), 0.68, LIME, FAR, 0.49)
                if gothic:
                    g.post((post, z), 0.49, lower + 0.61, lower + 2.7, STONE, FAR, 6)
                    # Open flying buttress. The curved soffit leaves
                    # daylight above the aisle roof.
                    p = []
                    for t in np.linspace(0, 1, 7):
                        p.append(
                            (
                                post,
                                z + (half * sign - z) * t,
                                lower + 2.31 + 8.66 * t + 2.28 * sin(pi * t),
                            )
                        )
                    g.strips(p, 0.60, LIME, FAR, 0.72)
                    g.beam(p[0], (post, sign * half, lower + 13.93), 0.61, STONE, FAR, 0.57)
                    g.beam((post, z, lower + 2.66), (post, z, lower + 4.13), 0.24, LIME, MID)
        f = side(arm * sign)
        r = transverse * 0.7
        for s in (-1, 1):
            v = crossing + s * (transverse - 0.55)
            g.beam(f(v, base), f(v, eave, 0.73), 1.25, STONE, FAR)
            g.beam(f(v, base + 2.1), f(v, eave * 0.82, 0.87), 0.59, LIME, MID)
        if gothic:
            glass(g, f, crossing, base + 9.01, eave - 2, 2 * r, 5)
        else:
            # At Saint-Sulpice both returns of the transept project
            # beyond the aisles and the clerestory.
            arch(
                g,
                f,
                crossing,
                base + 13.81,
                eave - r - 2.85,
                r - 0.44,
                STAINED,
                divisions=5,
                tracery=False,
            )
            panel_door(g, f, crossing, base + 2.67, base + 9.04, 2.52)
            tympanum(g, lambda u, y, d=0: f(crossing + u, y, d), base + 11.46, 4.59, 1.93, 0.89)
            for xsign in (-1, 1):

                def ret(u, y, d=0):
                    return crossing + xsign * (transverse + d), sign * u, y

                for u in [half + 2.83, half + 8.29, half + 13.75]:
                    arch(g, ret, u, h["aisle"] + 1.26, eave - 4.1, 1.55, STAINED, divisions=2)
                for u in [half + 0.39, half + 5.54, half + 10.98, half + 16.58, arm - 0.76]:
                    engaged(g, ret, u, h["aisle"], eave - 0.85, 0.83)
                for level in (h["aisle"] + 0.21, eave - 1.11):
                    g.beam(
                        ret(half, level, 0.35), ret(arm, level, 0.35), 0.86, TRIMSTONE, FAR, 0.43
                    )
                engaged(
                    g, f, crossing + xsign * (transverse - 1.97), base + 3.12, eave - 1.37, 0.91
                )
        tympanum(g, lambda u, y, d=0: f(crossing + u, y, d), eave, transverse, top - eave)
        g.beam(
            f(crossing - transverse, eave - 0.55),
            f(crossing + transverse, eave - 0.55),
            0.64,
            LIME,
            FAR,
        )
    # Radial panels. Separate stone caps and glass in the curved choir.
    for r, low, hi, peak in [(aisle, base, lower, lower + 5.1), (half, lower, eave, ridge)]:

        def point(a, y):
            return (choir + r * cos(a), r * sin(a), y)

        for a, b in pairwise(np.linspace(-pi / 2, pi / 2, 10)):
            p, q = point(a, low), point(b, low)
            g.wall(p[:2], q[:2], low, hi, STONE)
            g.tri(point(a, hi), point(b, hi), (choir, 0, peak), LEAD if r == aisle else SLATE)
            g.beam(point(a, hi), point(b, hi), 0.27, LIME, FAR)
            f, w = plane(q[:2], p[:2])
            if r == half:
                glass(g, f, w / 2, low + 6.44, hi - 0.93, w * 0.66, 2)
            else:
                g.beam(point(a, low), point(a, hi + 1.4), 0.84, WARM, FAR)
                arch(g, f, w / 2, low + 6.2, hi - w * 0.34 - 1, w * 0.29, STAINED, divisions=2)
    cross(g, crossing, 0, max(ridge, top), 2.21)


def effigy(g, f, v, b, h):
    """Turn a relief towards the street or the outside of its lantern."""
    from math import atan2

    x, z, _ = f(v, b, 0.47)
    a, c, _ = f(v, b, 1.47)
    theta = atan2(x - a, c - z)
    robed(
        g,
        (x, z, b),
        h,
        angle=theta,
        style="saint",
        lean=-1 if v < 0 else 1,
        depth=0.81,
        reach=CLOSE,
    )
    g.beam(f(v - 0.7, b, 0.49), f(v + 0.7, b, 0.49), 0.98, STONE, MID, 0.19)


def gervais_front(g, h):
    # Three superposed orders: paired Doric, Ionic and Corinthian shafts.
    # The upper crown is curved, the lower one is triangular.
    base = h["street"]
    for i in range(10):
        g.box(-5.4 + 0.42 * i, -12.9, 3.8, 12.9, base - 1.42, base + 0.145 * (i + 1), BED)
    floor = base + 1.45
    g.box(2.57, -12.5, 6.57, 12.5, base - 1.35, 37.28, PALE)
    g.box(2.61, -6.27, 7.44, 6.27, 36.98, 49.34, WARM)
    g.box(5.28, -16.31, 9.43, 16.31, base - 1.8, 24.38, WARM, cap=LEAD)
    for order, (b, t, wide, places) in enumerate(
        [
            (floor, 20.02, 12.82, (4.04, 10.61)),
            (22.52, 34.41, 12.34, (4.00, 10.47)),
            (37.12, 47.26, 6.43, (4.12,)),
        ]
    ):
        r = (0.57, 0.55, 0.49)[order]
        fore = (0.81, 1.08, 1.33)[order]
        for s in (-1, 1):
            for v in places:
                low = b + (0.44 if order != 1 else 1.18)
                g.box(fore - 0.87, s * v - 1.68, 3.33, s * v + 1.68, b - 0.13, low, WARM)
                for d in (-0.77, 0.77):
                    column(g, fore, s * v + d, low, t, r, FAR, order)
                    for a in np.linspace(0.64 * pi, 1.36 * pi, 8):
                        g.beam(
                            (fore + cos(a) * r, s * v + d + sin(a) * r, low + r * 0.86),
                            (fore + cos(a) * r * 0.85, s * v + d + sin(a) * r * 0.85, t - r * 1.52),
                            0.057,
                            TRIMSTONE,
                            CLOSE,
                        )
                g.box(fore - 1.1, s * v - 1.79, 3.08, s * v + 1.79, t - 0.13, t + 2.55, STONE)
                for y in [t + 0.31, t + 1.91, t + 2.53]:
                    g.box(fore - 1.4, s * v - 1.91, 2.88, s * v + 1.91, y - 0.17, y + 0.09, LIME)
        g.box(fore - 0.24, -wide, 4.2, wide, t, t + 2.42, STONE)
        for y in (t + 0.31, t + 2.05, t + 2.51):
            trim(g, fore - 0.59, 3.91, wide + 0.16, y)
        for v in np.arange(-wide + 0.42, wide, 0.42):
            g.box(fore - 0.78, v - 0.11, fore - 0.04, v + 0.11, t + 1.49, t + 1.88, LIME, CLOSE)
    f = west(2.57)
    for v in [-7.36, 0, 7.36]:
        panel_door(g, f, v, floor, 15.46 if v else 16.91, 1.39 if v else 2.45)
        if v:
            a = lambda s, h, d=0: f(v + s, h, d)
            g.beam(a(-1.88, 17.41, 0.2), a(1.88, 17.41, 0.2), 0.55, LIME, MID, 0.38)
            arc(g, a, 0, 17.41, 1.88, 0.27, 0.39, LIME, MID, 18, rise=0.97)
            arc(g, a, 0, 19.38, 0.69, 0.19, 0.28, LIME, CLOSE, 18, True)
        if v:
            arch(g, f, v, 24.19, 30.29, 1.3, SHADE, divisions=1, tracery=False)
            effigy(g, f, v, 24.54, 4.51)
            effigy(g, west(1.33), np.sign(v) * 10.33, 37.03, 2.49)
    for sign in (-1, 1):
        for x in (3.38, 5.48):
            engaged(g, side(sign * 12.5), x, floor, 36.98, 0.93)
        # Masonry scrolls joining the upper order to the lower cornice.
        for u, v in pairwise(np.linspace(6.11, 9.81, 10)):
            a = 37.16 + 4.43 * ((9.81 - u) / 3.7) ** 2
            c = 37.16 + 4.43 * ((9.81 - v) / 3.7) ** 2
            g.quad(
                (2.64, u * sign, 37.01),
                (2.64, v * sign, 37.01),
                (2.64, v * sign, c),
                (2.64, u * sign, a),
                STONE,
            )
            g.quad(
                (2.64, u * sign, a),
                (4.1, u * sign, a),
                (4.1, v * sign, c),
                (2.64, v * sign, c),
                WARM,
            )
            g.beam((2.5, u * sign, a), (2.5, v * sign, c), 0.36, LIME, MID)
    f0 = west(2.61)
    for t in (38.03, 39.14, 46.24):
        g.beam(f0(-3, t, 0.33), f0(3, t, 0.33), 0.17, STONE, MID)
    tympanum(g, west(0.59), 22.33, 5.98, 3.26, 1.27)
    arch(g, f, 0, 25.1, 30.85, 2.18, STAINED, divisions=2)
    arch(g, west(2.61), 0, 37.91, 43.53, 2.11, STAINED, divisions=3)
    crown = h["pediment"]
    # Circular segment above the attic.
    for a, b in pairwise(np.linspace(-6.48, 6.48, 22)):

        def upper(v):
            return crown - 0.16 - 2.42 * (v / 6.48) ** 2

        g.quad((0.38, a, 49.56), (0.38, b, 49.56), (0.38, b, upper(b)), (0.38, a, upper(a)), STONE)
        g.quad(
            (0.38, a, upper(a)), (0.38, b, upper(b)), (5.61, b, upper(b)), (5.61, a, upper(a)), LEAD
        )
        g.quad((5.61, a, 49.23), (5.61, b, 49.23), (5.61, b, upper(b)), (5.61, a, upper(a)), WARM)
        g.beam((0.21, a, upper(a)), (0.21, b, upper(b)), 0.39, LIME, FAR)
    cross(g, 2, 0, crown, 1.63)


def gervais_tower(g):
    # The IGN roof at Y=65.61 is a rectangular construction shelter.
    # The restored roof was observed from above by the City in March 2025.
    x, z = 43.6, -7.66
    a = 5.34
    g.box(x - a, z - a, x + a, z + a, 11.02, 50.43, WARM, cap=LEAD)
    for i in range(4):
        corners = [(-a, -a), (a, -a), (a, a), (-a, a)]
        p, q = corners[i], corners[(i + 1) % 4]
        f, w = plane((x + q[0], z + q[1]), (x + p[0], z + p[1]))
        for y in (32, 47.31, 49.89):
            g.beam(f(-0.41, y, 0.21), f(w + 0.41, y, 0.21), 0.76, LIME, FAR, 0.43)
        for u in [2.83, 7.85]:
            arch(g, f, u, 36.37, 44.31, 1.6, DARK, divisions=1, tracery=False)
            for y in np.arange(37.09, 44.3, 0.57):
                g.beam(f(u - 1.55, y, 0.17), f(u + 1.55, y, 0.17), 0.23, RIB, MID, 0.22)
        for u in np.linspace(0.24, w - 0.24, 13):
            g.beam(f(u, 50.28), f(u, 51.58), 0.25, LIME, FAR)
        g.beam(f(0, 51.72), f(w, 51.72), 0.42, LIME, FAR)
    # The little open bell frame on the terrace never occupies its whole width.
    for a, b in [(-1.6, -1.6), (-1.6, 1.6), (1.6, -1.6), (1.6, 1.6)]:
        g.beam((x + a, z + b, 50.41), (x + a, z + b, 55.94), 0.34, RIB, FAR)
        g.beam((x + a, z + b, 51.14), (x - a, z + b, 54.64), 0.25, LEAD, FAR)
        g.beam((x + a, z + b, 51.14), (x + a, z - b, 54.64), 0.25, LEAD, FAR)
        if a * b < 0:
            g.tri(
                (x + a * 1.31, z + b * 1.31, 55.92),
                (x - a * 1.31, z + b * 1.31, 55.92),
                (x, z, 58.56),
                LEAD,
            )
        if a * b > 0:
            g.tri(
                (x + a * 1.31, z + b * 1.31, 55.92),
                (x + a * 1.31, z - b * 1.31, 55.92),
                (x, z, 58.56),
                LEAD,
            )
    lathe(
        g,
        x,
        z,
        [(53.41, 1.01), (53.72, 0.72), (54.79, 0.58), (55.21, 0.23)],
        SHUTTER,
        MID,
        14,
        True,
    )
    g.post((x, z), 0.102, 58.51, 59.86, RIB)


def gervais(g, h):
    nave(
        g,
        h,
        gothic=True,
        start=5.3,
        choir=54.7,
        half=5.29,
        aisle=18.41,
        crossing=33,
        arm=19.64,
        transverse=5.61,
        lower=23.83,
        eave=38.82,
        bays=[(8.15, 27.56, 4), (38.53, 54.7, 3)],
    )
    g.box(60.2, -7.58, 78.72, 6.29, 8.05, 23.71, WARM, cap=LEAD)
    g.box(59.3, -4.41, 73.19, 4.13, 23.66, 28.27, STONE)
    roof(g, True, 60.3, 73.23, 4.52, 28.27, h["chapel"])
    for s in (-1, 1):
        arch(
            g, lambda u, y, d: (78.72 + d, u, y), s * 3.85, 13.07, 19.62, 1.48, STAINED, divisions=2
        )
        for x in (69.12, 73.41, 77.82):
            arc_side = side(-7.58 if s < 0 else 6.29)
            arch(g, arc_side, x - 1.25, 13.12, 19.87, 1.13, STAINED, divisions=2)
            engaged(g, arc_side, x, 10, 23.61, 0.62)
    gervais_front(g, h)
    gervais_tower(g)


def dial(g, f, r, h):
    """Clock with a rim, twelve batons and hands in a fixed position."""
    for (a, b), (c, d) in pairwise(circle((0, 0), r, 32) + [(r, 0)]):
        g.tri(f(0, h, 0.08), f(a, h + b, 0.08), f(c, h + d, 0.08), CLOCK)
    arc(g, f, 0, h, r, 0.12, 0.17, BRASS, MID, 32, True)
    for i in range(12):
        a, b = cos(i * pi / 6), sin(i * pi / 6)
        g.beam(
            f(a * r * 0.74, h + b * r * 0.74, 0.16),
            f(a * r * 0.93, h + b * r * 0.93, 0.16),
            0.08,
            BRASS,
            CLOSE,
        )
    for a, b in [(-0.59, 0.23), (0.45, 0.71)]:
        g.beam(f(0, h, 0.17), f(a * r, h + b * r, 0.17), 0.093, BRASS, MID)


def sulpice_tower(g, summit, north):
    """The north lantern has a balustrade. The unfinished south tower has
    unshuttered stone apertures and stops at a lower cylindrical cornice.
    """
    x, z = 6.72, -21.04 if north else 21.04
    width = 5.56
    ledge = 63.05 if north else 62.44
    g.box(x - width, z - width, x + width, z + width, 47.02, ledge, PALE, cap=LEAD)
    for y, half in [(48.48, 6.12), (49.25, 5.97), (ledge - 1.09, 5.91), (ledge, 6.24)]:
        g.box(x - half, z - half, x + half, z + half, y - 0.38, y + 0.12, LIME, bottom=True)
    for side_no in range(4):
        theta = pi * 0.5 * side_no
        u, v = cos(theta), sin(theta)

        def face(w, h, d=0):
            return (x + u * (width + d) - w * v, z + v * (width + d) + w * u, h)

        if north:
            arch(g, face, 0, 50.43, 57.13, 2.38, DARK, divisions=1, tracery=False)
            for y in np.arange(50.7, 57.27, 0.62):
                g.beam(face(-2.31, y, 0.18), face(2.31, y, 0.18), 0.31, LEAD, MID, 0.27)
            for j in [-4.26, 4.26]:
                a, b, _ = face(j, 50, 0.29)
                column(g, a, b, 49.12, 60.89, 0.57, FAR, 1)
            tympanum(g, face, 60.83, 6.03, 2.79, 1.29)
        else:
            g.quad(
                face(-1.78, 50, 0.075),
                face(1.78, 50, 0.075),
                face(1.78, 56.59, 0.075),
                face(-1.78, 56.59, 0.075),
                DARK,
            )
            for off in [-2.06, 2.06, -4.75, 4.75]:
                g.beam(face(off, 49.16, 0.33), face(off, 56.96, 0.33), 0.56, LIME, FAR)
            g.beam(face(-2.44, 56.84, 0.46), face(2.44, 56.84, 0.46), 0.74, LIME, FAR, 0.39)
            dial(g, face, 1.52, 59.16)
            arc(g, face, 0, 61.32, 5.57, 0.55, 1.02, LIME, FAR, 18, rise=2.57)
    radius = 5.42 if north else 5.02
    base = ledge + 1.12
    rim = summit - (1.74 if north else 0.53)
    for h, r in [(ledge, 6.06), (base, 5.84), (rim - 0.61, radius + 0.58), (rim, radius + 0.73)]:
        lathe(g, x, z, [(h - 0.24, r - 0.52), (h + 0.12, r), (h + 0.35, r)], LIME, FAR, 32, True)

    def xy(i, r, h):
        a = i * pi / 4
        return (x + cos(a) * r, z + sin(a) * r, h)

    for i in range(8):
        a, b = xy(i - 0.5, radius, base), xy(i + 0.5, radius, base)
        f, w = plane(b[:2], a[:2])

        def face(u, h, d=0):
            return f(w * 0.5 + u, h, d)

        r = w * 0.275
        for sign in (-1, 1):
            u, v = sorted([sign * w * 0.5, sign * r])
            g.wall(face(u, base)[:2], face(v, base)[:2], base, rim - 0.52, STONE)
            g.wall(face(u, base, -0.57)[:2], face(v, base, -0.57)[:2], base, rim - 0.52, SHADE)
            g.wall(
                face(sign * r, base)[:2], face(sign * r, base, -0.57)[:2], base, rim - 0.52, WARM
            )
        vault(g, face, 0, base + 7.61, r, 1.67, rim - 0.42, 0.57, n=9)
        if north:
            arch(
                g,
                face,
                0,
                base,
                base + 7.61,
                r,
                DARK,
                depth=-0.37,
                divisions=1,
                rise=1.66,
                frame=False,
            )
            for h in np.arange(base + 0.3, base + 7.53, 0.61):
                g.beam(face(-r, h, -0.14), face(r, h, -0.14), 0.21, LEAD, MID, 0.29)
            a, b, _ = xy(i + 0.5, radius + 0.31, base)
            column(g, a, b, base, rim - 0.61, 0.41, FAR, 2, 10)
            effigy(g, face, 0, base + 0.25, 2.46)
        else:
            g.beam(xy(i + 0.5, radius, base), xy(i + 0.5, radius, rim - 0.43), 0.64, PALE, FAR)
    if north:
        for i in range(42):
            a = 2 * pi * i / 42
            g.post(
                (x + 5.42 * cos(a), z + 5.42 * sin(a)),
                0.135,
                rim + 0.21,
                summit - 0.24,
                LIME,
                MID,
                6,
            )
        lathe(g, x, z, [(summit - 0.32, 5.81), (summit, 5.81), (summit, 5.09)], TRIMSTONE, FAR, 42)


def loggia(g, h):
    floor = h["street"] + 1.61
    # Both galleries are open from one pier to the next. The passage
    # depth remains a real void for the collision and shadow queries.
    for j in range(12):
        g.box(-5.09 + 0.39 * j, -27.86, 1.31, 27.86, 6.61, h["street"] + 0.134 * (j + 1), BED)
    g.box(0.21, -27.91, 13.83, 27.91, 6.42, floor, PALE)
    g.box(10.82, -27.25, 14.33, 27.25, floor - 0.2, 44.62, WARM)
    for s in (-1, 1):
        a, b = sorted((s * 18.62, s * 27.84))
        g.box(1.75, a, 13.37, b, floor - 0.35, 47.65, STONE)
        for v in (s * 20.01, s * 26.55):
            column(g, 0.97, v, floor + 0.19, 24.71, 0.89, FAR)
            column(g, 1.04, v, 27.82, 42.59, 0.81, FAR, 1)
        panel_door(g, west(1.75), s * 23.4, floor + 0.33, 18.13, 2.11)
        arch(g, west(1.75), s * 23.4, 29.28, 37.36, 2.08, STAINED, divisions=3)
        f = side(s * 27.84)
        for y, lintel in ((floor, 24.54), (27.59, 42.51)):
            for u in (2.79, 4.14, 10.81, 12.16):
                engaged(g, f, u, y, lintel, 0.86)
            arch(g, f, 7.53, y + 1.43, lintel - 4.71, 2.15, STAINED, divisions=3)
            g.beam(f(4.24, y + 1.38, 0.43), f(10.78, y + 1.38, 0.43), 0.75, LIME, FAR, 0.47)
            for u in np.linspace(4.63, 10.38, 14):
                g.beam(f(u, y + 0.08, 0.43), f(u, y + 1.36, 0.43), 0.22, PALE, MID)
        for u in (2.59, 5.73, 8.86, 12.12):
            g.box(u - 0.29, s * 27.93 - 0.29, u + 0.29, s * 27.93 + 0.29, 45.45, 47.73, LIME, FAR)
        g.beam(f(1.58, 47.73), f(13.45, 47.73), 0.72, LIME, FAR, 0.42)
    pitch = 5.22
    for level, (bottom, top) in enumerate([(floor, 24.54), (27.59, 42.51)]):
        for j in range(8):
            v = (j - 3.5) * pitch
            column(g, 1.22, v, bottom, top, 0.89 if not level else 0.77, FAR, level)
            g.box(3.54, v - 0.68, 5.31, v + 0.68, bottom, top, PALE)
            if j == 7:
                continue
            u = v + pitch / 2
            vault(g, west(3.54), u, top - 4.37, pitch * 0.5 - 0.675, 2.46, top, 1.77)
            if level:
                arch(g, west(10.82), u, bottom + 0.54, top - 5.86, 1.58, STAINED, divisions=2)
            else:
                panel_door(g, west(10.82), u, floor, 18.73, 1.97 if j == 3 else 1.64)
        g.box(0.38, -28.16, 13.96, 28.16, top, top + 3.05, WARM, bottom=True)
        for y in [top + 0.22, top + 2.06, top + 2.75]:
            trim(g, -0.21, 14.08, 28.32, y, LIME)
        for v in np.arange(-27.55, 27.62, 0.92):
            g.box(0.13, v - 0.21, 0.48, v + 0.21, top + 0.46, top + 1.57, STONE, MID)
        if level:
            g.beam((0.78, -18.48, bottom + 1.29), (0.78, 18.48, bottom + 1.29), 0.43, LIME, FAR)
            for v in np.linspace(-18.2, 18.2, 81):
                g.post((0.78, v), 0.114, bottom, bottom + 1.21, STONE, MID, 6)
    top = h["loggia"]
    g.box(1.16, -27.43, 13.23, 27.43, 45.46, top - 2.37, STONE, cap=LEAD)
    for z in np.linspace(-14.65, 14.65, 82):
        width = 0.46 if abs(z / 4.83 - round(z / 4.83)) < 0.054 else 0.134
        g.box(0.96 - width, z - width, 1.17 + width, z + width, top - 2.43, top - 0.24, LIME, MID)
    g.beam((1.1, -15.08, top - 0.21), (1.1, 15.08, top - 0.21), 0.88, LIME, FAR, 0.43)
    sulpice_tower(g, h["north"], True)
    sulpice_tower(g, h["south"], False)


def sulpice(g, h):
    nave(
        g,
        h,
        gothic=False,
        start=13.22,
        choir=91.4,
        half=8.09,
        aisle=24.44,
        crossing=63.27,
        arm=28.05,
        transverse=8.75,
        lower=21.63,
        eave=42.07,
        bays=[(13.13, 54.64, 5), (71.91, 91.4, 3)],
    )
    # The domed Lady Chapel is separate from the two west towers.
    g.box(101, -8.84, 119.36, 8.94, 7.89, 30.23, WARM, cap=LEAD)
    g.box(101, 8.73, 118.18, 26.22, 7.26, 19.04, STONE, cap=LEAD)
    drum(g, 111.22, 0, 8.63, 30.19, h["chapel"] - 32.31, LEAD, 18, True)
    cross(g, 111.22, 0, h["chapel"] - 2.23, 2.32)
    for s in (-1, 1):
        f = side(-8.84 if s < 0 else 8.94)
        for x in (105.73, 111.22, 116.71):
            arch(g, f, x, 19.45, 26.21, 1.61, STAINED, divisions=2)
            engaged(g, f, x - 2.27, 18.99, 30.23, 0.85)
        lateral = side(s * 24.44)
        for u in [16.12, 23.25, 30.83, 38.52, 46.07, 52.4]:
            g.beam(lateral(u, 20.87), lateral(u, 23.74), 0.81, LIME, FAR)
    for z in (-5.11, 0, 5.11):
        arch(g, lambda u, y, d: (119.36 + d, u, y), z, 12.21, 25.79, 1.65, STAINED, divisions=3)
    for z in (11.72, 16.0, 20.12, 24.23):
        arch(g, lambda u, y, d: (118.18 + d, u, y), z, 11.02, 16.44, 1.24, STAINED, divisions=2)
    loggia(g, h)
