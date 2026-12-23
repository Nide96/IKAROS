"""Saint-Merri, facing Stravinsky. Fitted crossing, choir and north facade."""

import itertools
import math

import numpy as np
import shapely as sh
from paris_beaubourg_frame import merri
from paris_eustache import frustum
from paris_halles_mesh import CLOSE, FAR, LIME, MID, STONE, VITRAIL, WARM, plane, sides
from paris_industrial import DARK, METAL, ZINC

DOOR = (0, (124, 49, 42))
GLASS = (40, (77, 76, 71), 1)
LUTETIAN = (0, (185, 174, 151))


def lancet(g, face, center, base, top, r, divisions, photo=False):
    """Two pointed arcs, stone reveals and branching tracery."""
    lift = min(1.33 * r, (top - base) * 0.57)

    def h(t):
        return (
            top
            - lift
            + lift
            * math.sqrt(max(0.0, 1.0 - ((abs(t) + 0.35) / 1.35) ** 2))
            / math.sqrt(1 - (0.35 / 1.35) ** 2)
        )

    def loc(t, y, d=0.041):
        return face(center + t * r, y, d)

    def uv(t, y):
        return ((1.0 - t) / 2, (top - y) / (top - base)) if photo else (r * t, y - base)

    mat = GLASS if photo else VITRAIL
    for a, b in itertools.pairwise(np.linspace(-1, 1, 13)):
        g.quad(
            loc(a, base),
            loc(b, base),
            loc(b, h(b)),
            loc(a, h(a)),
            mat,
            FAR,
            (uv(a, base), uv(b, base), uv(b, h(b)), uv(a, h(a))),
        )
        g.quad(
            loc(a, h(a), 0.018),
            loc(a, h(a), 0.23),
            loc(b, h(b), 0.23),
            loc(b, h(b), 0.018),
            WARM,
            MID,
        )
        g.beam(loc(a, h(a), 0.23), loc(b, h(b), 0.23), 0.187, STONE, MID)
    for t in (-1, 1):
        g.beam(loc(t, base, 0.177), loc(t, h(t), 0.177), 0.229, STONE, MID, 0.289)
    g.beam(loc(-1.10, base, 0.21), loc(1.10, base, 0.21), 0.421, LIME, MID, 0.164)
    for t in np.linspace(-1, 1, divisions + 1)[1:-1]:
        y = top - lift * 0.89
        g.beam(loc(t, base, 0.107), loc(t, y, 0.107), 0.096, WARM, MID)
        for side in (-1, 1):
            branch = t + side / divisions
            g.beam(
                loc(t, y, 0.107),
                loc(branch, h(branch) - 0.11, 0.107),
                0.078,
                WARM,
                CLOSE,
            )
    for j in range(divisions):
        u = (2 * j + 1) / divisions - 1
        g.strips(
            [
                loc(
                    u + 0.79 * math.cos(t) / divisions,
                    h(u) - 0.8 + 0.437 * math.sin(t),
                    0.126,
                )
                for t in np.linspace(0, math.tau, 10)
            ],
            0.064,
            STONE,
            CLOSE,
        )


def gable(g, face, center, base, width, roof):
    h, _, slope = roof
    eave = h - slope * width
    a, b = center - width, center + width
    g.quad(face(a, base), face(a, eave), face(b, eave), face(b, base), STONE)
    g.tri(face(a, eave), face(center, h), face(b, eave), LIME)
    for t in (a, b):
        g.beam(face(t, eave, 0.14), face(center, h, 0.14), 0.29, WARM, FAR)
        g.beam(face(t, base, 0.1), face(t, eave + 1, 0.1), 0.59, LUTETIAN, FAR)
        frustum(
            g, face(t, 0, 0.1)[:2], 0.32, 0.05, eave + 0.86, eave + 2.03, STONE, MID, 6
        )
    for y in [base + 1.3, 18.64, eave - 0.29, eave + 0.14]:
        g.beam(face(a, y, 0.13), face(b, y, 0.13), 0.71, LIME, FAR, 0.19)
    for t in (-0.43, 0.43):
        g.quad(
            face(center + t - 0.272, eave + 0.88, 0.07),
            face(center + t + 0.272, eave + 0.88, 0.07),
            face(center + t + 0.272, eave + 1.75, 0.07),
            face(center + t - 0.272, eave + 1.75, 0.07),
            DARK,
        )
    g.beam(face(center, h - 0.1), face(center, h + 1.88), 0.119, METAL, MID)
    g.beam(
        face(center - 0.46, h + 1.36), face(center + 0.46, h + 1.36), 0.112, METAL, MID
    )
    lancet(g, face, center, 19.02, eave - 1.11, width * 0.635, 5, True)
    door = max(10.47, base + 0.92)
    lancet(g, face, center, door, door + 5.33, 1.58, 2)
    g.quad(
        face(center - 1.29, door, 0.3),
        face(center + 1.29, door, 0.3),
        face(center + 1.29, door + 3.86, 0.3),
        face(center - 1.29, door + 3.86, 0.3),
        DOOR,
    )
    g.beam(face(center, door, 0.34), face(center, door + 3.86, 0.34), 0.096, DARK)


def roof(g, f, a, b, survey, width):
    """f(s,t) follows the ridge. Its transverse coordinate is in the fit's frame."""
    h, c, slope = survey
    eave = h - width * slope
    for sign in (-1, 1):
        t = c + sign * width
        g.quad((*f(a, t), eave), (*f(b, t), eave), (*f(b, c), h), (*f(a, c), h), ZINC)
        g.wall(f(a, t), f(b, t), 19.6, eave, STONE)
        for j in np.arange(a + 0.76, b, 0.82):
            g.beam((*f(j, c), h + 0.024), (*f(j, t), eave + 0.024), 0.034, METAL, CLOSE)
        g.beam((*f(a, t), eave), (*f(b, t), eave), 0.51, LIME, FAR, 0.33)
    g.beam((*f(a, c), h), (*f(b, c), h), 0.23, ZINC, FAR)


def church(g, survey):
    data = survey["saint_merri"]
    nave = data["nave"]["parameters"]
    trans = data["transept"]["parameters"]
    center = nave[1]
    crossing = trans[1]
    plan = sh.transform(sh.from_wkt(survey["buildings"]["merri"]), merri.local)
    # Continuous stone foundation under the buttresses and recessed doors.
    g.solid(list(plan.exterior.coords)[:-1], 7.65, 10.94, WARM, FAR, STONE)
    g.box(-35.19, -11.68, 19.33, 6.51, 10.85, 20.36, STONE, FAR, ZINC)
    g.box(-5.12, 6.47, 19.25, 14.68, 10.86, 20.41, STONE, FAR, ZINC)
    g.box(-33.58, -4.06, 22.58, 6.69, 20.21, 21.4, ZINC)
    roof(g, lambda u, v: (u, v), -35.64, 23.28, nave, 5.08)
    roof(g, lambda v, u: (u, v), -12.77, 15.38, trans, 4.59)
    for v, sg in [(-12.79, -1), (15.40, 1)]:

        def face(u, h, d=0.0, v=v, sg=sg):
            return u, v + d * sg, h

        gable(g, face, crossing, 10.61, 4.59, trans)
        g.box(
            crossing - 4.58,
            min(v - sg * 0.083, -3.3),
            crossing + 4.58,
            max(v - sg * 0.083, 6.4),
            10.57,
            23.41,
            STONE,
        )
    # Splayed stone steps down to the square, with progressively shorter
    # treads and projecting mouldings on the north doorway.
    for i in range(8):
        x = crossing
        v = -15.44 + i * 0.336
        w = 2.74 - i * 0.088
        y = 9.74 + 0.195 * i
        g.box(x - w, v, x + w, v + 0.341, 9.23, y, WARM, FAR, STONE)
        g.beam((x - w, v, y), (x + w, v, y), 0.095, LIME, MID, 0.103)
    for x in (crossing - 1.82, crossing + 1.82):
        g.post((x, -13.1), 0.266, 10.43, 15.26, LIME, FAR, 7)
        frustum(g, (x, -13.1), 0.425, 0.045, 15.26, 16.91, STONE, MID, 7)
        g.beam((x, -13.1, 14.93), (crossing, -13.1, 17.05), 0.28, LIME, FAR)
    # Along the square the aisle and clerestory are distinct walls. Each
    # bay has a shallow chapel roof and a detached flying buttress.
    lines = [(-34.69, crossing - 4.59, 5), (crossing + 4.59, 19.68, 4)]
    for a, b, n in lines:
        for sign in (-1, 1):
            inner = center + sign * 5.08

            def upper(u, h, d=0.0, inner=inner, sign=sign):
                return u, inner + d * sign, h

            row = -11.88 if sign < 0 else 14.81

            def lower(u, h, d=0.0, row=row, sign=sign):
                return u, row + sign * d, h

            bays = np.linspace(a, b, n + 1)
            for x, y in itertools.pairwise(bays):
                mid = (x + y) / 2
                r = 0.345 * (y - x)
                lancet(g, upper, mid, 23.1, 29.24, r, 3)
                if sign > 0 and mid < crossing:
                    continue
                g.wall((x, row), (y, row), 10.75, 20.87, LUTETIAN)
                g.tri(lower(x, 20.87), lower(y, 20.87), lower(mid, 22.07), STONE)
                for end in (x, y):
                    g.quad(
                        lower(end, 20.87),
                        (end, inner, 21.22),
                        (mid, inner, 22.65),
                        lower(mid, 22.07),
                        ZINC,
                    )
                lancet(g, lower, mid, 12.12, 20.07, r * 1.07, 3)
            if sign > 0 and a < crossing:
                continue
            for y in (11.52, 20.73, 21.23):
                g.beam(lower(a, y, 0.144), lower(b, y, 0.144), 0.57, LIME, FAR, 0.164)
            for u in bays:
                g.beam(
                    lower(u, 10.52, 0.23), lower(u, 23.04, 0.23), 0.71, STONE, FAR, 0.92
                )
                g.beam(
                    upper(u, 22.01, 0.18), upper(u, 30.73, 0.18), 0.59, LIME, FAR, 0.62
                )

                def rib(t, dh, u=u, inner=inner, row=row):
                    return u, inner + t * (row - inner), 28.32 - 5.73 * t - dh

                for l, r in itertools.pairwise(np.linspace(0, 1, 6)):
                    t0 = 0.61 + 1.95 * (2 * l - 1) ** 4
                    t1 = 0.61 + 1.95 * (2 * r - 1) ** 4
                    for dx in (-0.31, 0.31):
                        offset = np.array([dx, 0.0, 0.0])
                        g.quad(
                            offset + rib(l, 0),
                            offset + rib(r, 0),
                            offset + rib(r, t1),
                            offset + rib(l, t0),
                            STONE,
                        )
                    g.beam(rib(l, t0), rib(r, t1), 0.62, WARM, MID, 0.11)
                g.beam(rib(0, 0), rib(1, 0), 0.73, LIME, FAR, 0.18)
                frustum(g, (u, row), 0.46, 0.07, 22.88, 24.88, STONE, MID, 6)
    # Polygons turn round the apse. The top of its lead roof meets the
    # fitted ridge. Keep both heights continuous through the choir.
    for scale, base, cap, ridge in [
        (1.0, 10.79, 21.31, 24.5),
        (0.386, 21.2, nave[0] - 5.08 * nave[2], nave[0]),
    ]:
        loop = [
            (19.25 + 14.76 * math.cos(t) * scale, center + 13.17 * math.sin(t) * scale)
            for t in np.linspace(-math.pi / 2, math.pi / 2, 9)
        ]
        for a, b in itertools.pairwise(loop):
            g.wall(a, b, base, cap, STONE)
            g.tri((*a, cap), (*b, cap), (23.28, center, ridge), ZINC)
            face, w = plane(b, a)
            lancet(g, face, w / 2, base + 1.58, cap - 0.81, w * 0.362, 2)
            g.post(a, 0.33, base, cap + 0.47, WARM, FAR, 6)
    gable(g, lambda v, h, d=0.0: (-35.66 - d, v, h), center, 10.47, 5.08, nave)
    # South-west belfry and its short pyramidal roof.
    top = data["tower"]
    x, z = -30.65, 7.77
    g.box(x - 4.21, z - 3.85, x + 4.21, z + 3.85, 9.21, top - 3.13, LUTETIAN, FAR, ZINC)
    for a, b in sides(
        [
            (x - 4.26, z - 3.92),
            (x + 4.26, z - 3.92),
            (x + 4.26, z + 3.92),
            (x - 4.26, z + 3.92),
        ]
    ):
        g.tri((*a, top - 3.13), (*b, top - 3.13), (x, z, top), ZINC)
        f, w = plane(b, a)
        for u in (w * 0.305, w * 0.695):
            lancet(g, f, u, top - 9.11, top - 4.14, 0.912, 2)
        for h in (top - 3.24, top - 9.64):
            g.beam((*a, h), (*b, h), 0.51, LIME, FAR, 0.23)
        g.post(a, 0.33, 10.35, top - 2.85, STONE, FAR, 6)
        frustum(g, a, 0.32, 0.05, top - 2.82, top - 1.23, WARM, MID, 6)
