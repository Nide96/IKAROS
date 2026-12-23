"""Saint-Eustache. Surveyed roofs, photo-guided elevations and stone details.

Distances are metres. The nave, transept and lantern use separate fits. The
principal controls are in paris_halles.json.gz (see paris_halles_survey.py).
All profiles are original geometry. There is no projected street panorama.
"""

import itertools
import math

import numpy as np
from paris_halles_mesh import (
    CLOSE,
    FAR,
    GLASS,
    IRON,
    LIME,
    MID,
    SLATE,
    STONE,
    VITRAIL,
    WARM,
    ZINC,
    circle,
    plane,
    sides,
)

RECESS = (21, (91, 83, 73))
DOOR = (0, (52, 60, 59))
LEAD = (0, (77, 80, 83))
COPPER = (0, (155, 123, 80))
PINNACLE = (21, (209, 195, 170))
RED = (0, (121, 93, 82))


def frustum(g, center, r0, r1, y0, y1, mat, reach=FAR, n=8):
    a = circle(center, r0, n, math.pi / n)
    b = circle(center, r1, n, math.pi / n)
    for i in range(n):
        g.quad((*a[i - 1], y0), (*a[i], y0), (*b[i], y1), (*b[i - 1], y1), mat, reach)


def band(g, f, u, v, h, out, width, depth, mat=STONE, reach=MID):
    g.beam(f(u, h, out), f(v, h, out), width, mat, reach, depth, True)


def arc(g, f, u, h, radius, width, out, mat, reach=MID, n=12, full=False, rise=None):
    """Raised archivolt with a lit face and an inner reveal."""
    angles = np.linspace(0, math.tau if full else math.pi, n + 1)

    def line(theta):
        x, y = math.cos(theta), math.sin(theta)
        z = (rise or radius) * y
        return [
            f(u + radius * x, h + z, out),
            f(u + (radius + width) * x, h + z + width * y, out),
            f(u + radius * x, h + z, out * 0.34),
        ]

    a = line(angles[0])
    for angle in angles[1:]:
        b = line(angle)
        g.quad(a[0], b[0], b[1], a[1], mat, reach)
        if width > 0.11:
            g.quad(a[0], a[2], b[2], b[0], WARM, reach)
        a = b


def arch(
    g,
    f,
    u,
    base,
    spring,
    r,
    mat=VITRAIL,
    depth=0.046,
    divisions=3,
    reach=FAR,
    rise=None,
    frame=True,
    tracery=True,
):
    lift = rise or r
    width = min(0.236, r * 0.127)
    uv = [(0.0, 0.0), (2 * r, 0.0), (2 * r, spring - base), (0.0, spring - base)]
    g.quad(
        f(u - r, base, depth),
        f(u + r, base, depth),
        f(u + r, spring, depth),
        f(u - r, spring, depth),
        mat,
        reach,
        uv,
    )
    n = 12 if r > 1.5 else 8
    for a, b in zip(np.linspace(0, math.pi, n + 1), np.linspace(0, math.pi, n + 1)[1:]):
        x, y = r * math.cos(a), lift * math.sin(a)
        xx, yy = r * math.cos(b), lift * math.sin(b)
        g.tri(
            f(u, spring, depth),
            f(u + x, spring + y, depth),
            f(u + xx, spring + yy, depth),
            mat,
            reach,
            [(r, spring - base), (x + r, y + spring - base), (xx + r, yy + spring - base)],
        )
    if not frame:
        return
    cap = depth + 0.22
    arc(g, f, u, spring, r, width, cap, LIME, MID, n, rise=lift)
    arc(g, f, u, spring, r + width, width * 0.54, cap - 0.072, WARM, CLOSE, n, rise=lift + width)
    for x in (-1, 1):
        a = u + x * (r + width * 0.51)
        g.beam(f(a, base, cap * 0.59), f(a, spring, cap * 0.59), width, STONE, MID, width * 1.1)
    band(g, f, u - r - 0.22, u + r + 0.22, base, cap * 0.52, 0.43, 0.22, LIME)
    for i in range(1, divisions):
        a = u - r + i * 2 * r / divisions
        hh = spring + lift * (0.34 if tracery else math.sqrt(max(0.0, 1 - ((a - u) / r) ** 2)))
        g.beam(f(a, base, depth + 0.068), f(a, hh, depth + 0.068), 0.116, STONE, MID, 0.15)
    if divisions > 1:
        band(g, f, u - r, u + r, (base + spring) * 0.5, depth + 0.055, 0.074, 0.059, LEAD, CLOSE)
        if tracery:
            for i in range(divisions):
                at = u - r + (i + 0.5) * 2 * r / divisions
                arc(
                    g,
                    f,
                    at,
                    spring + 0.034,
                    r / divisions - 0.046,
                    0.093,
                    depth + 0.16,
                    STONE,
                    CLOSE,
                    6,
                    rise=0.315 * lift,
                )
            for x in (-0.39, 0.39):
                arc(
                    g,
                    f,
                    u + x * r,
                    spring + 0.53 * lift,
                    r * 0.182,
                    0.096,
                    depth + 0.145,
                    STONE,
                    CLOSE,
                    8,
                    True,
                )
            arc(g, f, u, spring + 0.746 * lift, r * 0.139, 0.094, 0.157 + depth, STONE, CLOSE, 8, True)


def rose(g, f, u, h, r, depth=0.12):
    n = 32
    # Sixteen spokes. The central ribs in the south photograph are wider.
    for a, b in sides(circle((0, 0), r, n)):
        g.tri(
            f(u, h, depth),
            f(u + a[0], h + a[1], depth),
            f(u + b[0], h + b[1], depth),
            VITRAIL,
            FAR,
            [(r, r), (r + a[0], r + a[1]), (r + b[0], r + b[1])],
        )
    arc(g, f, u, h, r, 0.089 * r, depth + 0.25, LIME, FAR, n, True)
    arc(g, f, u, h, 1.09 * r, 0.041 * r, depth + 0.143, WARM, MID, n, True)
    arc(g, f, u, h, 0.54 * r, 0.04 * r, depth + 0.18, STONE, MID, n, True)
    for k, (x, y) in enumerate(circle((0, 0), r, 16)):
        g.beam(
            f(u, h, depth + 0.126),
            f(u + x, h + y, depth + 0.126),
            (0.078 if k % 4 == 0 else 0.039) * r,
            LIME if k % 4 == 0 else STONE,
            FAR,
            0.147,
        )
    arc(g, f, u, h, 0.05 * r, 0.072 * r, depth + 0.216, LIME, MID, 12, True)


def capped_column(g, p, y, h, radius, reach=MID):
    g.post(p, radius, y, h, STONE, reach, 10)
    for z, size, offset in (
        (y, 1.31, 0.26),
        (y + 0.26, 1.13, 0.14),
        (h - 0.48, 1.12, 0.14),
        (h - 0.33, 1.34, 0.33),
    ):
        g.post(p, radius * size, z, z + offset, LIME, CLOSE, 10)


def pinnacles(g, p, bottom, scale=1.0, reach=MID):
    g.post(p, 0.42 * scale, bottom, bottom + 1.12 * scale, LIME, reach, 6)
    frustum(g, p, 0.58 * scale, 0.095 * scale, bottom + 1.12 * scale, bottom + 1.89 * scale, STONE, reach, 6)
    g.post(p, 0.13 * scale, bottom + 1.85 * scale, bottom + 2.22 * scale, LIME, CLOSE, 6)


def lantern(g, data):
    center = data["center"]
    wide, belt, narrow, dome, tip = data["radii"]
    # Two open stages with daylight between the columns. The scan fixes
    # the maximum widths. The intervals are visible in the south photograph.
    pewter = (0, (154, 164, 174))
    g.post(center, wide * 0.84, 52.3, 57.32, LEAD, FAR, 8)
    for r, low, top in [(belt * 0.94, 57.24, 60.65), (narrow * 0.82, 63.83, 66.31)]:
        g.post(center, r * 1.13, low, low + 0.25, pewter, FAR, 8)
        g.post(center, r * 1.13, top - 0.24, top, pewter, FAR, 8)
        rim = circle(center, r, 8, math.pi / 8)
        for a, b in sides(rim):
            f, w = plane(b, a)
            g.post(a, min(0.19, 0.145 * w), low + 0.16, top - 0.13, pewter, FAR, 6)
            arc(g, f, w * 0.5, top - w * 0.40 - 0.22, w * 0.4, 0.103, 0.087, pewter, MID, 7)
            g.beam((*a, low + 0.74), (*b, low + 0.74), 0.073, LEAD, CLOSE)
            g.beam((*a, low + 0.31), (*b, low + 0.31), 0.112, pewter, MID)
    frustum(g, center, belt * 1.13, narrow * 0.8, 60.57, 63.96, LEAD)
    frustum(g, center, dome, tip, 66.19, 68.5, (0, (135, 148, 166)))
    for a, b in zip(
        circle(center, belt * 1.13, 8, math.pi / 8), circle(center, narrow * 0.8, 8, math.pi / 8)
    ):
        g.beam((*a, 60.57), (*b, 63.96), 0.094, (0, (139, 151, 162)), MID)
    frustum(g, center, tip, 0.085, 68.47, data["top"] - 0.67, pewter)
    g.post(center, 0.074, data["top"] - 0.72, data["top"], COPPER, FAR, 6)
    g.beam(
        (center[0] - 0.30, center[1], data["top"] - 0.33),
        (center[0] + 0.30, center[1], data["top"] - 0.33),
        0.07,
        COPPER,
        MID,
        ends=True,
    )


def roof_and_choir(g, data):
    hn, slope, c, skew = data["nave"]["model"]
    ht, pitch, x, lean = data["cross"]["model"]
    axis = lambda u: c + skew * (u - 44)
    mid = lambda v: x + lean * v
    radius = 6.96
    y, z = hn - slope * radius, ht - pitch * radius
    # Intersecting pitched roofs. Their intersection is hidden under
    # the octagonal lantern. The west end is hipped onto the portico.
    for sign in (-1, 1):
        a = (12.52, axis(12.52) + sign * radius)
        b = (72.6, axis(72.6) + sign * radius)
        c0, c1 = (17.95, axis(17.95)), (72.6, axis(72.6))
        g.quad((*a, y), (*b, y), (*c1, hn), (*c0, hn), SLATE, uv=((0, 0), (60, 0), (60, 14), (5.43, 14)))
        g.tri((*a, y), (*c0, hn), (12.52, axis(12.52), y), SLATE)
        g.wall(a, b, 25.8, y, STONE)
        g.beam((*a, y - 0.16), (*b, y - 0.16), 0.8, LIME, FAR, 0.49)
        g.beam((*a, y - 0.72), (*b, y - 0.72), 0.44, WARM, MID, 0.19)
        for i in range(19, 73, 4):
            g.beam((i, axis(i), hn + 0.06), (i, axis(i) + sign * radius, y + 0.05), 0.058, LEAD, CLOSE, 0.069)
        p0, p1 = (mid(-20.45) + sign * radius, -20.45), (mid(23.01) + sign * radius, 23.01)
        g.wall(p0, p1, 26.0, z, STONE)
        g.quad(
            (*p0, z),
            (*p1, z),
            (mid(23.01), 23.01, ht),
            (mid(-20.45), -20.45, ht),
            SLATE,
            uv=((0, 0), (43, 0), (43, 14.5), (0, 14.5)),
        )
        g.beam((*p0, z - 0.12), (*p1, z - 0.12), 0.73, LIME, FAR, 0.46)
        for v in (-17.2, -11.12, 12.32, 18.37):
            a, b = (mid(v) + sign * radius, v - 2.67), (mid(v) + sign * radius, v + 2.67)
            f, w = plane(*(a, b) if sign < 0 else (b, a))
            arch(g, f, w / 2, 30.0, 38.23, 1.94)
    g.beam((17.92, axis(17.92), hn), (72.6, axis(72.6), hn), 0.21, ZINC, FAR, 0.19)
    g.beam((mid(-20.45), -20.45, ht), (mid(23.01), 23.01, ht), 0.22, ZINC, FAR, 0.19)
    head = (72.6, axis(72.6))

    def half(r):
        return [
            (head[0] + math.cos(a) * r, head[1] + math.sin(a) * r)
            for a in np.linspace(-math.pi * 0.5, math.pi * 0.5, 9)
        ]

    inner = half(radius)
    outer = half(19.32)
    for i, (a, b, l, r) in enumerate(zip(inner, inner[1:], outer, outer[1:])):
        g.tri((*a, y), (*b, y), (*head, hn), SLATE, uv=((0, 0), (3, 0), (1, 14.5)))
        g.wall(a, b, 27.1, y, STONE)
        g.beam((*a, y - 0.14), (*b, y - 0.14), 0.72, LIME, FAR, 0.45)
        f, w = plane(b, a)
        arch(g, f, w * 0.5, 30.0, 38.73, w * 0.36, divisions=2)
        # A second, pitched ambulatory covers the ring of chapels.
        front, back = half(12.54)[i : i + 2]
        for start, end, z0 in ((a, b, 30.79), (l, r, 27.56)):
            g.quad(
                (*start, z0),
                (*end, z0),
                (*back, 32.92),
                (*front, 32.92),
                ZINC,
                uv=((0, 0), (5, 0), (5, 7.5), (0, 7.5)),
            )
        g.wall(l, r, 5.96, 27.56, STONE)
        g.beam((*l, 27.41), (*r, 27.41), 0.65, LIME, FAR, 0.47)
        f, w = plane(r, l)
        arch(g, f, w * 0.5, 14.42, 22.15, 2.45, divisions=4)
    for outside in [(85.25, -14.69), (91.22, -4.1), (93.13, 9.73), (85.17, 19.74)]:
        d = np.array(outside) - head
        distance = np.linalg.norm(d)
        start = np.array(head) + d * (6.78 / distance)
        # The four radial piers project past the ring of chapels. Carry
        # their feet back to the solid wall, through the lower sacristy
        # on the south side. A post ending at the eaves hangs in mid-air.
        along, _ = plane(head, outside)
        for bottom, top, radius, width, material in [
            (6.1, 12.51, 1.06, 1.14, STONE),
            (12.51, 20.37, 0.95, 1.05, STONE),
            (20.37, 27.57, 0.85, 0.97, STONE),
            (12.29, 12.64, 1.15, 1.23, LIME),
            (20.02, 20.44, 1.06, 1.18, LIME),
            (27.13, 27.67, 1.04, 1.14, LIME),
        ]:
            outline = [
                along(r, 0.0, s)[:2]
                for r, s in (
                    (18.3, -width),
                    (distance + radius, -width),
                    (distance + radius, width),
                    (18.3, width),
                )
            ]
            g.solid(outline, bottom, top, material)
        flying(g, start, outside, 27.3)
    # Axial chapel. The roof rises towards a broad, short east turret.
    apsis = [
        (96.0 + 7.22 * math.cos(a), head[1] + 7.63 * math.sin(a))
        for a in np.linspace(-math.pi * 0.5, math.pi * 0.5, 9)
    ]
    apsis = [(80.0, head[1] - 7.63)] + apsis + [(80.0, head[1] + 7.63)]
    for a, b in itertools.pairwise(apsis):
        g.wall(a, b, 6.0, 27.95, STONE)
        if a[0] == 80.0 or b[0] == 80.0:
            g.quad(
                (*a, 27.95),
                (*b, 27.95),
                (b[0], head[1], 38.23),
                (a[0], head[1], 38.23),
                ZINC,
                uv=((0, 0), (16, 0), (16, 13), (0, 13)),
            )
        else:
            g.tri((*a, 27.95), (*b, 27.95), (96.0, head[1], 38.23), ZINC)
        f, w = plane(b, a)
        for j in range(3 if w > 10.0 else 1):
            arch(g, f, w * (j + 0.5) / (3 if w > 10.0 else 1), 14.0, 23.0, min(w * 0.34, 1.7), divisions=2)
        g.beam((*a, 27.93), (*b, 27.93), 0.46, LIME, MID, 0.36)
        g.beam((*a, 7.0), (*a, 28.1), 0.57, STONE, MID)
    g.tri((*apsis[-1], 27.95), (*apsis[0], 27.95), (80.0, head[1], 38.23), WARM)
    tip = (94.63, head[1])
    g.post(tip, 1.97, 33.44, 39.44, LEAD, FAR, 8)
    g.post(tip, 1.69, 39.37, 44.0, RECESS, FAR, 8)
    g.post(tip, 2.12, 43.86, 44.52, ZINC, FAR, 8)
    for a in circle(tip, 1.87, 8, math.pi / 8):
        g.beam((*a, 39.27), (*a, 43.91), 0.17, LEAD, MID)
    frustum(g, tip, 2.15, 0.95, 44.51, 46.54, LEAD)
    frustum(g, tip, 0.95, 0.103, 46.54, 47.31, ZINC)
    g.post(tip, 0.073, 47.12, 47.82, COPPER, MID, 6)
    return axis, mid, y, z


def flying(g, upper, lower, base, brace=None):
    """Two sloping arches around a genuine air gap, with projecting piers."""
    f, reach = plane(upper, lower)
    p = lambda t, h, out=0.0: f(t * reach, h, out)
    for top, end in (brace or (42.39, 35.66), (36.38, 31.14)):

        def section(t, top=top, end=end):
            high = (1 - t) * top + t * end
            low = high - 0.74 - 3.22 * (2.0 * t - 1.0) ** 4
            return [p(t, y, o) for y, o in ((low, -0.64), (low, 0.64), (high, 0.64), (high, -0.64))]

        last = section(0.0)
        for t in (0.105, 0.238, 0.47, 0.713, 0.902, 1.0):
            a = section(t)
            for i in range(4):
                g.quad(last[i - 1], last[i], a[i], a[i - 1], WARM if i == 1 else STONE)
            last = a
        g.beam(p(0.0, top), p(1.0, end), 1.46, LIME, MID, 0.14)
    if brace:
        # These arcs meet the existing piers, without a projecting drain.
        g.post(p(0.51, 0.0)[:2], 0.67, base - 0.18, 39.05, STONE, FAR, 6)
        return
    g.post(lower, 0.93, base - 0.78, 35.5, STONE, FAR, 6)
    g.post(lower, 1.02, 35.17, 35.83, LIME, MID, 6)
    g.beam(p(0.96, 35.49), p(1.0 + 1.41 / reach, 35.43), 0.32, WARM, MID, 0.27, True)
    pinnacles(g, lower, 35.77, 0.76, CLOSE)


def aisles(g, data, axis):
    base = data["aisle"]
    for side, supports in zip((-1, 1), data["supports"]):

        def at(u, d, side=side):
            return u - side * d * data["nave"]["model"][3], axis(u) + side * d

        centres = supports["centres"]
        for stations in ((13.24, *centres[:4], 41.36), (55.02, *centres[4:])):
            for i, (u, w) in enumerate(itertools.pairwise(stations)):
                # The southern aisle widens slightly towards the transept.
                def width(x, side=side):
                    return 18.96 if side < 0 else 20.25 + 1.12 * max(0.0, 1.0 - abs(x - 44) / 21.0)

                a, b = at(u, width(u)), at(w, width(w))
                c, d = at(u, 6.96), at(w, 6.96)
                f, span = plane(*(a, b) if side > 0 else (b, a))
                g.wall(a, b, 5.85, base, STONE)
                g.beam((*a, 12.43), (*b, 12.43), 0.44, LIME, FAR, 0.35)
                g.beam((*a, 19.86), (*b, 19.86), 0.61, LIME, FAR, 0.57)
                g.beam((*a, 20.31), (*b, 20.31), 0.54, WARM, MID, 0.18)
                g.beam((*a, base - 0.3), (*b, base - 0.3), 0.87, LIME, FAR, 0.71)
                arch(g, f, span * 0.5, 12.96, 16.97, span * 0.371, (35, VITRAIL[1], 2), divisions=4)
                arch(g, f, span * 0.5, 20.89, 24.0, span * 0.34, divisions=3)
                f2, inside = plane(*(c, d) if side > 0 else (d, c))
                arch(g, f2, inside * 0.5, 30.15, 38.31, inside * 0.339, divisions=3)
                # Twin aisle pitches. A cap over each transverse bay runs
                # perpendicular to the long, darker zinc nave roof.
                shoulder = at(u, 11.6)
                back = at(w, 11.6)
                e, h = at(u, 15.1), at(w, 15.1)
                for s, t in ((a, b), (c, d)):
                    g.quad(
                        (*s, base),
                        (*t, base),
                        (*back, base + 2.1),
                        (*shoulder, base + 2.1),
                        ZINC,
                        uv=((0, 0), (6, 0), (6, 9), (0, 9)),
                    )
                peak = at((u + w) * 0.5, 16.2)
                g.tri((*a, base), (*b, base), (*peak, base + 3.01), RED)
                g.tri((*a, base), (*peak, base + 3.01), (*e, base + 1.6), LEAD)
                g.tri((*b, base), (*h, base + 1.6), (*peak, base + 3.01), LEAD)
                for q in (a, b) if i == 0 else (b,):
                    g.post(q, 0.596, 6.9, base + 0.85, STONE, FAR, 6)
                    for y in (10.02, 12.48, 19.68, 20.45, 27.42):
                        g.post(q, 0.735, y - 0.12, y + 0.16, LIME, CLOSE, 6)
                    g.post(q, 0.71, base + 0.44, base + 0.88, LIME, MID, 6)
                if i:
                    flying(g, c, at(u, 18.36), base)
                if i == 0:
                    g.wall(a, c, 6.0, base, WARM)
                if w == stations[-1]:
                    g.wall(b, d, 6.0, base, WARM)
            start, end = stations[0], stations[-1]
            f, span = plane(at(start, 6.98), at(end, 6.98))
            for u in np.arange(0.0, span - 0.1, 0.9):
                g.beam(f(u, 42.21), f(u, 43.48), 0.196, STONE, CLOSE)
            band(g, f, 0, span, 43.46, 0, 0.48, 0.23, LIME)
        flying(g, at(centres[-1], 6.96), at(centres[-1], 18.36), base)
        for start, end, d, top, low in supports["braces"]:
            flying(g, at(start, d), at(end, d), base, (top, low))


def portal(g, f, u, base):
    # Recessed paired doors and the stone trumeau. The five lights sit
    # directly above a wide lintel as in the south-facing street panorama.
    arch(g, f, u, base, 16.46, 4.65, RECESS, 0.127, frame=False)
    for k in (-1, 1):
        a = u + k * 1.713
        for top, low, mat in [(14.26, base + 0.04, DOOR), (16.15, 14.37, GLASS)]:
            g.quad(
                f(a - 1.48, low, 0.165),
                f(a + 1.48, low, 0.165),
                f(a + 1.48, top, 0.165),
                f(a - 1.48, top, 0.165),
                mat,
            )
        g.beam(f(a, base, 0.198), f(a, 16.14, 0.198), 0.095, IRON, CLOSE)
        for h in (base + 0.53, 12.26, 14.31):
            band(g, f, a - 1.5, a + 1.5, h, 0.217, 0.111, 0.14, IRON, CLOSE)
        for t in (3.55, 4.16, 4.76):
            pt = f(u + k * t, base, 0.37)
            capped_column(g, pt[:2], base, 16.4, 0.248)
        for h in (10.02, 12.15, 15.62, 16.65):
            band(g, f, u + k * 4.99, u + k * 3.35, h, 0.47, 0.64, 0.19, LIME, CLOSE)
    for i, size in enumerate((3.93, 4.27, 4.57, 4.87)):
        arc(g, f, u, 16.36, size, 0.24, 0.33 + 0.145 * i, (LIME, STONE)[i % 2], MID, 20)
        if i % 2 == 0:
            for a in np.linspace(0.09, math.pi - 0.09, 17):
                x = u + (size + 0.11) * math.cos(a)
                y = 16.36 + (size + 0.11) * math.sin(a)
                g.beam(f(x, y, 0.49 + i * 0.13), f(x, y, 0.71 + i * 0.13), 0.22, WARM, CLOSE, 0.25, True)
    capped_column(g, f(u, base, 0.462)[:2], base, 16.32, 0.33, FAR)
    band(g, f, u - 3.52, u + 3.52, 16.26, 0.38, 0.52, 0.31, LIME, FAR)
    for i in range(-2, 3):
        arch(g, f, u + i * 1.21, 16.53, 18.17, 0.52, depth=0.231, divisions=1)
    for i in (-1, 0, 1):
        arc(g, f, u + i * 1.25, 19.35, 0.43, 0.115, 0.421, STONE, CLOSE, 8, True)


def transepts(g, mid, eave, peak):
    for sign, v in ((1, 23.01), (-1, -20.45)):
        u = mid(v)
        a, b = (u - sign * 6.96, v), (u + sign * 6.96, v)
        f, span = plane(a, b)
        m = span / 2
        if sign == 1:
            # Register the sundial and carved side niches on their own wall
            # planes. Keep the rose, tracery and doorway as true reliefs.
            def register(coords, tag, m=m, f=f):
                width, ceiling, bottom = ((9.56, 55.71, 29.65), (12.56, 21.67, 10.02))[tag]
                uv = [(0.5 + (x - m) / width, (ceiling - y) / (ceiling - bottom)) for x, y in coords]
                face = g.tri if len(coords) == 3 else g.quad
                face(*(f(x, y) for x, y in coords), (38, STONE[1], tag), uv=uv)

            register([(0.0, 5.85), (span, 5.85), (span, 26.0), (0.0, 26.0)], 1)
            register([(0.0, 26.0), (span, 26.0), (span, eave), (0.0, eave)], 0)
            register([(0.0, eave), (span, eave), (m, peak)], 0)
        else:
            g.wall(a, b, 5.85, eave, STONE)
            g.tri(f(0, eave), f(span, eave), f(m, peak), STONE)
        for k in (-1, 1):
            side = m + k * (m - 0.57)
            p = f(side, 0.0, 0.131)[:2]
            g.post(p, 1.15, 7.24, 46.91, STONE, FAR, 10)
            for h in (10.12, 12.5, 16.25, 20.48, 21.76, 26.65, 28.12, 34.18, 39.55, 40.37, 43.26, 46.87):
                g.post(p, 1.31 if h < 40 else 1.42, h - 0.152, h + 0.16, LIME, MID, 10)
            for t in (-0.64, 0.64):
                g.beam(f(side + t, 12.45, 0.97), f(side + t, 40.51, 0.97), 0.224, LIME, MID)
            g.post(p, 0.94, 46.92, 48.26, WARM, FAR, 8)
            frustum(g, p, 1.06, 0.48, 48.26, 49.77, STONE)
            pinnacles(g, p, 49.63, 1.06, FAR)
            g.beam(f(m, peak + 0.1, 0.14), f(m + k * m, eave, 0.14), 0.48, LIME, FAR, 0.49)
            g.beam(f(m, peak - 0.78, 0.141), f(m + k * (m - 0.4), eave - 0.07, 0.141), 0.19, WARM, MID)
        for height, depth, width in [
            (12.49, 0.19, 0.22),
            (21.71, 0.76, 0.46),
            (22.31, 0.26, 0.33),
            (26.63, 0.52, 0.33),
            (27.79, 0.64, 0.32),
            (40.04, 0.63, 0.44),
            (41.48, 0.74, 0.53),
            (42.54, 0.58, 0.36),
        ]:
            if height > 20.0:
                band(g, f, 0.0, span, height, depth * 0.39, depth, width, LIME, FAR)
        for dx in np.linspace(-4.3, 4.3, 7):
            arch(g, f, m + dx, 22.8, 25.11, 0.562, depth=0.067, divisions=1)
        for height in (27.29, 40.87):
            for x in np.linspace(1.76, span - 1.76, 18):
                g.beam(f(x, height - 0.36, 0.308), f(x, height + 0.34, 0.308), 0.268, WARM, MID, 0.27)
        rose(g, f, m, 34.04, 3.63)
        rose(g, f, m, 46.71, 1.59)
        for dx in (-0.64, 0.64):
            arch(g, f, m + dx, 49.24, 49.58, 0.34, RECESS, 0.167, 1, MID)
        if sign == 1:
            portal(g, f, m, 7.98)
            # Compact gilt stag-and-cross ornament at the gable apex.
            g.beam(f(m, 51.27, 0.33), f(m, 52.56, 0.26), 0.34, COPPER, MID, 0.47)
            for k in (-1, 1):
                g.strips(
                    [f(m, 52.16, 0.29), f(m + k * 0.56, 52.67, 0.31), f(m + k * 0.63, 53.32, 0.32)],
                    0.11,
                    COPPER,
                    MID,
                )
            g.beam(f(m, 52.78, 0.35), f(m, 53.95, 0.29), 0.105, COPPER, MID)
            band(g, f, m - 0.34, m + 0.34, 53.52, 0.35, 0.11, 0.091, COPPER)
        else:
            arch(g, f, m, 10.02, 16.23, 3.3, divisions=5)


def west(g, data):
    top, short, high = data["porch"], data["base"], data["tower"]
    # The west front is classical, with one full tower on the north side.
    # Columns stand in front of actual recesses on both levels.
    g.box(3.21, -17.25, 13.79, 19.51, 5.95, 37.86, STONE, cap=ZINC)
    g.box(2.15, -17.84, 13.67, -6.66, 6.05, 38.24, STONE)
    g.box(2.01, 7.98, 13.48, 19.98, 6.02, 38.22, STONE)
    for y, h, x in [
        (8.1, 8.38, -2.0),
        (8.38, 8.64, -1.55),
        (8.64, 8.87, -1.1),
        (8.87, 9.12, -0.64),
        (9.12, 9.35, -0.15),
    ]:
        g.box(x, -17.49, 3.77, 19.7, y - 0.31, h, LIME)
    for y, h, u in [
        (20.9, 21.21, -0.19),
        (21.18, 22.36, 0.05),
        (22.33, 22.66, -0.42),
        (36.14, 36.53, -0.27),
        (36.48, 37.24, 0.03),
        (37.22, 37.86, -0.54),
    ]:
        g.box(u, -18.01, 14.0, 20.0, y, h, LIME if h - y < 0.77 else WARM, bottom=True)
    for z in (-16.77, -9.43, -7.46, -3.49, 4.3, 8.17, 10.03, 18.42):
        for y, h, r in [(9.3, 21.0, 0.697), (22.64, 36.28, 0.562)]:
            capped_column(g, (0.676, z), y, h, r, FAR)
            g.box(0.006, z - 0.78, 1.54, z + 0.78, h - 0.39, h, LIME, MID)
    f, _ = plane((3.2, 0.0), (3.2, 1.0))
    arch(g, f, 0.47, 9.36, 16.91, 2.98, DOOR, 0.1, 2, tracery=False)
    arch(g, f, 0.47, 24.36, 31.32, 3.67, VITRAIL, 0.1, 4)
    for sign in (-1, 1):
        center = -12.98 if sign < 0 else 14.15
        f, _ = plane((2.1 if sign < 0 else 1.96, 0.0), (2.1 if sign < 0 else 1.96, 1.0))
        arch(g, f, center, 9.41, 15.8, 2.33, DOOR, depth=0.129, divisions=2, tracery=False)
        arch(g, f, center, 24.57, 31.11, 2.45, depth=0.109, divisions=3)
        f, w = plane(*(((2.02, 19.985), (13.47, 19.985)) if sign > 0 else ((13.66, -17.85), (2.13, -17.85))))
        for x in (2.99, 8.46):
            arch(g, f, x, 12.14, 17.38, 1.63)
            arch(g, f, x, 25.41, 31.64, 1.69)
        for x in (0.46, 5.62, 10.97):
            capped_column(g, f(x, 8.0, 0.27)[:2], 8.0, 21.09, 0.43)
            capped_column(g, f(x, 22.0, 0.27)[:2], 22.0, 36.31, 0.39)
    # Rear gable of the loggia and the triangular fronton above it.
    g.box(0.27, -6.82, 13.21, 7.85, 37.71, 40.02, STONE)
    for x in (0.24, 13.16):
        g.tri((x, -7.94, 39.97), (x, 8.91, 39.97), (x, 0.48, top), STONE)
    for z in (-7.94, 8.91):
        g.quad(
            (0.24, z, 39.97),
            (13.16, z, 39.97),
            (13.16, 0.48, top),
            (0.24, 0.48, top),
            ZINC,
            uv=((0, 0), (13, 0), (13, 10), (0, 10)),
        )
        g.beam((0.13, z, 40.0), (0.13, 0.48, top), 0.64, LIME, FAR, 0.52)
    # The southern tower stops at a low parapet.
    g.box(1.54, 7.92, 13.81, 19.22, 37.67, short - 0.19, WARM, cap=ZINC)
    for a, b in sides([(1.41, 7.83), (13.82, 7.83), (13.82, 19.46), (1.41, 19.46)]):
        g.beam((*a, short - 0.29), (*b, short - 0.29), 0.53, STONE, FAR, 0.58)
    # North bell stage. Keep the cap square with rounded belfry openings.
    g.box(0.47, -17.69, 14.45, -4.43, 37.71, high - 3.16, STONE, cap=ZINC)
    for y in (39.82, 41.58, high - 6.12, high - 4.1, high - 3.12):
        g.box(0.13, -18.01, 14.75, -4.14, y - 0.221, y + 0.26, LIME, bottom=True)
    ring = [(0.43, -17.77), (0.43, -4.4), (14.51, -4.4), (14.51, -17.77)]
    for a, b in sides(ring):
        f, w = plane(a, b)
        arch(g, f, w / 2, 42.12, 50.72, 3.03, RECESS, 0.16, 2, tracery=False)
        for h in np.arange(42.4, 50.95, 0.68):
            band(g, f, w / 2 - 2.94, w / 2 + 2.94, h, 0.31, 0.38, 0.313, LEAD, MID)
        for x in (1.27, 2.44, w - 2.44, w - 1.27):
            capped_column(g, f(x, 0.0, 0.45)[:2], 41.46, high - 4.15, 0.462)
        band(g, f, -0.2, w + 0.2, high - 1.52, 0.08, 0.58, 0.31, LIME, FAR)
        for x in np.linspace(0.4, w - 0.4, 16):
            g.beam(f(x, high - 3.01), f(x, high - 1.46), 0.24, STONE, MID)
    for a in ring:
        g.post(a, 0.729, high - 3.12, high - 1.32, LIME, FAR, 8)
    frustum(g, (7.5, -11.1), 6.48, 3.7, high - 2.91, high - 0.39, ZINC, FAR, 16)
    g.post((7.5, -11.1), 3.7, high - 0.43, high, LEAD, FAR, 16)


def annexes(g, data):
    south = [
        (69.72, 20.48),
        (69.9, 23.41),
        (80.53, 23.06),
        (107.23, 14.76),
        (108.67, 11.14),
        (102.48, 0.73),
        (100.04, 7.18),
        (90.2, 8.67),
        (85.69, 15.71),
        (78.47, 19.71),
    ]
    h = data["sacristy"]
    north = [(4.28, -19.1), (12.99, -16.73), (13.58, -21.52), (24.92, -21.2), (14.03, -29.72)]
    for loop, top in ((south, h), (north, 19.52)):
        g.solid(loop, 6.0, top, WARM, cap=ZINC)
        for a, b in sides(loop):
            g.beam((*a, top - 0.22), (*b, top - 0.22), 0.45, STONE, FAR, 0.49)
            g.beam((*a, 12.59), (*b, 12.59), 0.31, LIME, MID, 0.27)
            f, w = plane(a, b)
            n = max(1, round(w / 3.19))
            for i in range(n):
                u = w * (i + 0.5) / n
                arch(g, f, u, 13.32, 17.32, min(0.84, 0.29 * w), divisions=2, tracery=False)


def church(g, data):
    axis, mid, _, eave = roof_and_choir(g, data)
    lantern(g, data["lantern"])
    aisles(g, data, axis)
    transepts(g, mid, eave, data["cross"]["model"][0])
    west(g, data)
    annexes(g, data)
