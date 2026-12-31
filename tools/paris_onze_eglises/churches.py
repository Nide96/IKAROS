"""Ecclesiastical architecture of the 11th.

All elevations use the local vertical datum. Each plan is expressed with
the entrance at x=0, +x towards the choir, +z to the right of the nave.
"""

from math import cos, pi, sin, tau

from paris_eglises import cross, effigy, roof
from paris_eustache import arc, arch, frustum
from paris_halles_mesh import CLOSE, FAR, LIME, MID, SHADE, STONE, WARM, plane
from paris_ordres import (
    LEAD,
    SHUTTER,
    SLATE,
    STAINED,
    column,
    panel_door,
    side,
    tympanum,
    vault,
    west,
)

CREAM = (21, (220, 211, 194))
TRIMSTONE = (21, (230, 221, 204))
GRAPHITE = (43, (51, 55, 62))
GREY = (43, (90, 94, 98))
ZINC = (4, (116, 127, 144))
DARK = (0, (34, 38, 44))
BLUE = (0, (91, 141, 164))
GOLD = (44, (209, 166, 91), 221)
OAK = (0, (72, 47, 38))
SIGNS = (-1, 1)


def panel(g, f, u, b, w, h, d, m, reach=FAR):
    g.quad(
        f(u - w / 2, b, d),
        f(u + w / 2, b, d),
        f(u + w / 2, b + h, d),
        f(u - w / 2, b + h, d),
        m,
        reach,
    )


def disc(g, f, u, h, r, d, m, n=24, reach=FAR):
    for i in range(n):
        a, b = i * tau / n, (i + 1) * tau / n
        g.tri(
            f(u, h, d),
            f(u + r * cos(a), h + r * sin(a), d),
            f(u + r * cos(b), h + r * sin(b), d),
            m,
            reach,
        )


def rose(g, f, u, h, r, n=12):
    # Pierced radial tracery against the dark glass. The wedge spacings
    # preserve the aperture between each foiled head even from below.
    disc(g, f, u, h, r + 0.09, 0.07, DARK, 32)
    arc(g, f, u, h, r, r * 0.111, 0.32, LIME, FAR, 32, full=True)
    arc(g, f, u, h, r * 1.12, r * 0.047, 0.21, WARM, MID, 32, full=True)
    arc(g, f, u, h, r * 0.91, r * 0.057, 0.24, CREAM, MID, 32, full=True)
    for i in range(n):
        a = tau * i / n
        v = a + pi / n
        x, y = u + 0.757 * r * cos(a), h + 0.757 * r * sin(a)
        rr = r * (0.157 if n == 12 else 0.205)
        disc(g, f, x, y, rr, 0.11, STAINED, 10, MID)
        arc(g, f, x, y, rr, 0.044 * r, 0.224, CREAM, MID, 10, full=True)
        for k in (0, 1, 2, 3):
            t = a + k * tau / 4
            disc(
                g,
                f,
                x + 0.47 * rr * cos(t),
                y + 0.47 * rr * sin(t),
                rr * 0.29,
                0.14,
                BLUE if k % 2 else WARM,
                5,
                CLOSE,
            )
        g.beam(
            f(u + 0.28 * r * cos(v), h + 0.28 * r * sin(v), 0.163),
            f(u + 0.92 * r * cos(v), h + 0.92 * r * sin(v), 0.163),
            r * 0.051,
            LIME,
            FAR,
            0.12,
        )
        g.beam(
            f(u + 0.28 * r * cos(a), h + 0.28 * r * sin(a), 0.16),
            f(u + 0.61 * r * cos(a), h + 0.61 * r * sin(a), 0.16),
            r * 0.018,
            BLUE,
            CLOSE,
            0.05,
        )
    disc(g, f, u, h, r * 0.27, 0.15, BLUE, 14)
    arc(g, f, u, h, r * 0.24, r * 0.068, 0.25, CREAM, FAR, 16, full=True)
    arc(g, f, u, h, r * 0.11, r * 0.037, 0.24, TRIMSTONE, MID, 12, full=True)


def clock(g, f, h, r, blue=False):
    disc(g, f, 0, h, r, 0.061, BLUE if blue else CREAM, 24)
    arc(g, f, 0, h, r, 0.13 * r, 0.21, LIME, FAR, 24, full=True)
    arc(g, f, 0, h, r * 0.926, 0.05 * r, 0.109, DARK, MID, 24, full=True)
    for i in range(12):
        t = tau * i / 12
        g.beam(
            f(0.7 * r * cos(t), h + 0.7 * r * sin(t), 0.13),
            f(0.86 * r * cos(t), h + 0.86 * r * sin(t), 0.13),
            0.069 * r,
            DARK,
            MID,
            0.052,
        )
    for t, l in ((2.54, 0.61), (0.48, 0.83)):
        g.beam(
            f(-0.12 * r * cos(t), h - 0.12 * r * sin(t), 0.17),
            f(l * r * cos(t), h + l * r * sin(t), 0.17),
            0.088 * r,
            DARK,
            FAR,
            0.056,
        )
    disc(g, f, 0, h, 0.073 * r, 0.225, GOLD, 8, MID)


def louver(g, f, u, b, h, r):
    arch(g, f, u, b, h - r, r, DARK, divisions=1, tracery=False)
    for j in range(10):
        y = b + 0.25 + j * (h - r * 0.51 - b - 0.25) / 10
        panel(g, f, u, y, 1.9 * r, 0.145, 0.096, GREY, MID)
        panel(g, f, u, y + 0.145, 1.89 * r, 0.045, 0.099, SHADE, CLOSE)


def crown(g, x, z, b, t, r=0.57):
    g.post((x, z), r, b, b + 0.34 * (t - b), WARM, FAR)
    g.post((x, z), r * 1.15, b + 0.31 * (t - b), b + 0.38 * (t - b), LIME, MID)
    frustum(g, (x, z), r * 1.07, r * 0.06, b + 0.37 * (t - b), t, CREAM)
    g.post((x, z), r * 0.087, t - 0.11, t + 0.39, GRAPHITE, MID, 6)


def belfry(g, x, z, b, h, span, top, joseph=False):
    """Square bell chamber, corner pinnacles and an octagonal masonry spire."""
    r = span / 2
    low = h - 8.44
    g.box(x - r, z - r, x + r, z + r, b, h, CREAM, cap=LEAD)
    for y, over, depth in [
        (low - 10.6, 0.14, 0.33),
        (low - 1.08, 0.12, 0.17),
        (low - 0.2, 0.41, 0.58),
        (low + 0.34, 0.19, 0.23),
        (h - 0.48, 0.16, 0.19),
        (h, 0.39, 0.45),
    ]:
        g.box(
            x - r - over,
            z - r - over,
            x + r + over,
            z + r + over,
            y - depth / 2,
            y + depth / 2,
            LIME,
            FAR,
            bottom=True,
        )
    for dx in SIGNS:
        for dz in SIGNS:
            xx, zz = x + dx * (r - 0.31), z + dz * (r - 0.31)
            g.box(
                xx - 0.52,
                zz - 0.52,
                xx + 0.52,
                zz + 0.52,
                b - 0.05,
                low - 0.52,
                STONE,
                FAR,
            )
            g.post(
                (xx + 0.41 * dx, zz + 0.41 * dz), 0.28, b + 0.06, low - 0.28, LIME, MID
            )
            g.post((xx + 0.36 * dx, zz + 0.36 * dz), 0.39, low, h - 0.11, STONE, MID)
            crown(g, xx, zz, h + 0.1, h + (5.06 if joseph else 6.35), 0.76)
    for nx, nz in ((-1, 0), (0, 1), (0, -1), (1, 0)):

        def f(u, y, d=0, nx=nx, nz=nz):
            return (x + nx * (r + d) + nz * u, z + nz * (r + d) - nx * u, y)

        for sign in SIGNS:
            louver(g, f, sign * r * 0.36, low + 1.06, h - 0.98, r * 0.284)
            if not joseph:
                arch(
                    g, f, sign * 1.07, low - 10.13, low - 7, 0.836, STAINED, divisions=1
                )
        if joseph or nx == -1:
            dial = 1.36 if joseph else 1.57
            clock(g, f, low - 3.68, dial, not joseph)
            arc(
                g, f, 0, low - 3.68, dial * 1.17, 0.146, 0.18, STONE, MID, 24, full=True
            )
            if nx == -1:
                for k in range(12):
                    t = tau * (k + 0.5) / 12
                    u, v = dial * 1.23 * cos(t), low - 3.68 + dial * 1.23 * sin(t)
                    disc(g, f, u, v, 0.093, 0.24, WARM, 6, CLOSE)
        else:
            rose(g, f, 0, low - 3.67, 1.44, 8)
        for y in (low - 1.29, h - 0.79):
            for k in range(-5, 6):
                u = k * (r - 0.3) / 5
                g.beam(
                    f(u, y, 0.19),
                    f(u, y + 0.39, 0.26),
                    0.237,
                    LIME,
                    MID,
                    0.35,
                    ends=True,
                )
        # Short colonnettes and the pair of projecting arch mouldings.
        for u in (-0.70 * r, 0, 0.70 * r):
            g.beam(f(u, low + 0.57, 0.16), f(u, h - 1.79, 0.16), 0.31, STONE, MID)
            for y in (low + 0.78, h - 2.14):
                g.beam(
                    f(u - 0.32, y, 0.173),
                    f(u + 0.32, y, 0.173),
                    0.46,
                    LIME,
                    MID,
                    0.28,
                    True,
                )
        for k in SIGNS:
            arc(
                g,
                f,
                k * r * 0.36,
                h - 0.98 - r * 0.284,
                r * 0.321,
                0.141,
                0.227,
                LIME,
                MID,
            )
        if not joseph:
            for k in (-1, 1):
                arch(
                    g,
                    f,
                    k * 1.12,
                    b + 3,
                    b + 7.82,
                    0.29,
                    DARK,
                    divisions=1,
                    frame=False,
                    reach=MID,
                )
        elif nx != -1:
            for k in (-1, 1):
                arch(g, f, k * 1.15, low - 11, low - 8.43, 0.67, DARK, divisions=1)
        if not joseph:
            for y, thick in ((b + 2.55, 0.47), (b + 11.12, 0.31), (b + 18.92, 0.38)):
                g.beam(
                    f(-r - 0.25, y, 0.139),
                    f(r + 0.25, y, 0.139),
                    0.49,
                    STONE,
                    FAR,
                    thick,
                    True,
                )
            if nx == -1:
                for k in SIGNS:
                    u = 1.15 * k
                    arch(
                        g,
                        f,
                        u,
                        b + 12.34,
                        b + 16.52,
                        0.62,
                        SHADE,
                        divisions=1,
                        frame=False,
                        reach=MID,
                    )
                    g.beam(
                        f(u, b + 12.25, 0.134), f(u, b + 16.25, 0.134), 0.39, CREAM, MID
                    )
                    arc(g, f, u, b + 16.51, 0.7, 0.14, 0.24, LIME, MID)
        # Recessed gable at the foot of the spire.
        y = h + 0.15

        def f2(u, y, d=0):
            return f(u, y, d + 0.11)

        g.tri(f2(-1.43, y), f2(1.43, y), f2(0, y + 3.99), STONE)
        arch(g, f2, 0, y + 0.34, y + 1.54, 0.51, DARK, divisions=1)
        g.strips(
            [f2(-1.48, y, 0.2), f2(0, y + 4.08, 0.2), f2(1.48, y, 0.2)], 0.21, LIME, FAR
        )
        for k in range(3):
            yy = h + (top - h) * (0.33 + 0.197 * k)

            def spire(u, y, d=0):
                t = (y - h - 0.75) / (top - h - 1.53)
                radius = (r * 1.092 * (1 - t) + 0.15 * t) * cos(pi / 8)
                return f(u, y, radius - r + d)

            dial = 0.34 - 0.043 * k
            disc(g, spire, 0, yy, dial, 0.044, DARK, 12, MID)
            arc(g, spire, 0, yy, dial, 0.091, 0.097, CREAM, MID, 12, full=True)
    g.post((x, z), r * 1.096, h + 0.05, h + 0.77, STONE, FAR)
    frustum(g, (x, z), r * 1.092, 0.15, h + 0.75, top - 0.78, STONE, FAR)
    for i in range(8):
        a = (i + 0.5) * tau / 8
        g.beam(
            (x + r * 1.09 * cos(a), z + r * 1.09 * sin(a), h + 0.64),
            (x + 0.15 * cos(a), z + 0.15 * sin(a), top - 0.78),
            0.149,
            LIME,
            FAR,
        )
    for ratio in (0.48, 0.82):
        y = h + 0.75 + ratio * (top - h - 1.53)
        radius = r * 1.092 * (1 - ratio) + 0.15 * ratio
        g.post((x, z), radius + 0.068, y - 0.05, y + 0.065, LIME, MID)
    g.post((x, z), 0.14, top - 0.83, top - 0.55, GOLD, FAR)
    cross(g, x, z, top - 0.62, 1.33)


def apsis(g, x, r, b, eave, ridge):
    for i in range(9):

        def p(j):
            a = pi * (j / 9 - 0.5)
            return x + r * cos(a), r * sin(a)

        a, bp = p(i), p(i + 1)
        g.wall(a, bp, b, eave, STONE)
        g.tri((*a, eave), (*bp, eave), (x, 0, ridge), SLATE)
        g.beam((*a, eave), (*bp, eave), 0.27, LIME, FAR)
        g.beam((*a, eave), (x, 0, ridge), 0.13, ZINC, MID)
        f, w = plane(bp, a)
        arch(g, f, w / 2, eave - 7.5, eave - 2.27, w * 0.31, STAINED, divisions=1)
        g.post(a, 0.28, b, eave - 0.27, LIME, FAR)
        g.beam(f(0, eave - 7.86, 0.11), f(w, eave - 7.86, 0.11), 0.29, CREAM, FAR)
        if eave - b > 23:
            arch(
                g, f, w / 2, eave - 17.71, eave - 11.52, w * 0.28, STAINED, divisions=1
            )
            g.beam(f(0, eave - 18.32, 0.08), f(w, eave - 18.32, 0.08), 0.31, STONE, FAR)


def nave(
    g,
    *,
    x0,
    x1,
    half,
    aisle,
    crossing,
    arm,
    transept,
    base,
    low,
    high,
    ridge,
    bays,
    returns,
):
    """Side chapels, basilica, transept, projecting buttresses and two-storey bays."""
    g.box(x0, -half, x1, half, base, high, STONE)
    roof(g, True, 0.21 if returns else x0, x1, half + 0.19, high, ridge)
    a, b = crossing - transept, crossing + transept
    g.box(a, -arm, b, arm, base - 0.12, high - 0.09, CREAM)
    roof(
        g,
        False,
        -arm - 0.12,
        arm + 0.12,
        transept + 0.19,
        high - 0.09,
        ridge - 0.11,
        crossing,
    )
    for sign in SIGNS:
        for i, j, n in bays:
            inner = sign * (half - 0.13)
            z = sign * aisle
            f, upper = side(z), side(half * sign)
            g.box(i, min(z, inner), j, max(z, inner), base - 0.08, low, CREAM)
            fall = low + 2.67
            g.quad((i, z, low), (j, z, low), (j, inner, fall), (i, inner, fall), ZINC)
            for x in (i, j):
                g.tri((x, z, low), (x, inner, fall), (x, inner, low), STONE)
            g.beam(f(i, low), f(j, low), 0.33, STONE, FAR)
            g.beam(upper(i, high - 0.44), upper(j, high - 0.44), 0.42, CREAM, FAR)
            g.beam(
                f(i, low - 6.86, 0.07), f(j, low - 6.86, 0.07), 0.37, LIME, MID, 0.25
            )
            step = (j - i) / n
            for k in range(n):
                xx = i + (k + 0.5) * step
                # Folded metal flashings on the ridge, gutters on the aisle.
                g.beam(
                    (xx, 0, ridge + 0.029),
                    (xx, sign * (half + 0.19), high + 0.028),
                    0.098,
                    LEAD,
                    MID,
                )
                for off in (-0.34, -0.16, 0.0, 0.16, 0.34):
                    u = xx + off * step
                    g.beam(
                        (u, z, low + 0.047),
                        (u, inner, fall + 0.047),
                        0.073,
                        LEAD,
                        CLOSE,
                    )
                if k % 2 == 1:
                    g.beam(
                        f(xx - 0.5 * step - 0.43, base + 0.14, 0.12),
                        f(xx - 0.5 * step - 0.43, low, 0.12),
                        0.144,
                        LEAD,
                        MID,
                    )
            for k in range(n):
                xx = i + (k + 0.5) * step
                for win, bottom, eave in [
                    (f, low - 6.46, low),
                    (upper, fall + 0.37, high),
                ]:
                    if eave - bottom < 3:
                        continue
                    for offset in (-0.94, 0.94):
                        arch(
                            g,
                            win,
                            xx + offset,
                            bottom,
                            eave - 1.83,
                            0.687,
                            STAINED,
                            divisions=1,
                            tracery=False,
                        )
                xx += step * 0.5
                g.box(xx - 0.29, z - 0.45, xx + 0.29, z + 0.45, base, low + 0.54, WARM)
                g.beam(f(xx, low + 0.55), upper(xx, fall + 0.21), 0.34, LIME, FAR)
                g.beam(upper(xx, fall), upper(xx, high - 0.1), 0.47, LIME, FAR)
                if returns:
                    g.beam(upper(xx, high - 1.29), f(xx, low + 0.75), 0.42, STONE, FAR)
        f = side(arm * sign)
        tympanum(
            g,
            lambda u, y, d=0, f=f: f(u + crossing, y, d),
            high - 0.07,
            transept,
            ridge - high + 0.41,
            0.29,
        )
        rose(g, f, crossing, high - 4.01, 2.73)
        for dx in (-2.25, 0, 2.25):
            arch(
                g,
                f,
                crossing + dx,
                base + 5.0,
                high - 9.78,
                0.803,
                STAINED,
                divisions=2,
            )
        for dx in (-transept + 0.45, transept - 0.45):
            g.beam(
                f(crossing + dx, base, 0.26),
                f(crossing + dx, high + 0.11, 0.26),
                1.04,
                STONE,
                FAR,
            )
            crown(g, crossing + dx, arm * sign, high - 0.23, high + 4.08)
        for h in (high - 7.86, high - 0.2):
            g.beam(f(a, h, 0.15), f(b, h, 0.15), 0.41, LIME, FAR)
    apsis(g, x1, half, base, high, ridge)
    cross(g, crossing, 0, ridge - 0.08, 1.9)


def portico(g, front, wall, spacing, r, base, spring, t):
    """Covered entrance. Vaulted fore-arches remain open down to the doors."""
    for k in (-1, 0, 1):
        u = k * spacing
        panel_door(g, west(wall), u, base, spring - 0.44, r * 0.75)
        vault(g, west(front), u, spring, r, r, t, wall - front + 0.054)
        arc(g, west(front), u, spring, r + 0.24, 0.22, 0.29, CREAM, FAR, 16)
        arc(g, west(front), u, spring, r + 0.48, 0.106, 0.23, WARM, MID, 16)
        for sign in SIGNS:
            column(
                g,
                front - 0.05,
                u + sign * (r + 0.3),
                base,
                spring - 0.047,
                0.24,
                MID,
                0,
                8,
            )
    width = spacing * 1.5
    for k in (-1.5, -0.5, 0.5, 1.5):
        e = spacing * 0.5 - r
        u = k * spacing
        g.box(front - 0.04, u - e, wall + 0.02, u + e, base - 0.3, t, STONE)
        g.box(
            front - 0.41,
            u - e - 0.07,
            front + 0.53,
            u + e + 0.07,
            base - 0.09,
            base + 1.01,
            WARM,
            MID,
        )
        g.box(
            front - 0.33,
            u - e - 0.07,
            front + 0.42,
            u + e + 0.07,
            spring - 0.33,
            spring,
            LIME,
            MID,
        )
    g.box(
        front - 0.4,
        -width - 0.37,
        wall + 0.09,
        width + 0.37,
        t - 0.06,
        t + 0.37,
        CREAM,
        bottom=True,
    )


def stairs(g, x, width, top, n, tread=0.35):
    for j in range(n):
        xx = x - j * tread
        g.box(
            xx,
            -width - j * 0.056,
            xx + tread + 0.01,
            width + j * 0.056,
            top - n * 0.185 - 0.43,
            top - j * 0.176,
            STONE if j % 2 else WARM,
        )


def ambroise(g):
    # Ballu's paired steeples stand almost ten metres behind the west front.
    nave(
        g,
        x0=1.88,
        x1=80.48,
        half=6.30,
        aisle=12.52,
        crossing=47.83,
        arm=18.41,
        transept=5.91,
        base=9.4,
        low=22.84,
        high=34.13,
        ridge=39.21,
        bays=[(1.81, 41.99, 7), (53.6, 71.5, 3)],
        returns=True,
    )
    for sign in SIGNS:
        z = 14.78 * sign
        belfry(g, 9.81, z, 9.6, 49.39, 7.44, 71.22)
        g.box(
            53.49,
            min(sign * 18.31, sign * 12.23),
            71.27,
            max(sign * 18.31, sign * 12.23),
            9.56,
            22.69,
            STONE,
            cap=LEAD,
        )
        f = side(sign * 18.31)
        for k in range(5):
            arch(g, f, 55.25 + 3.58 * k, 15.54, 20.18, 1.04, STAINED, divisions=2)
        for x in (53.5, 59.42, 65.48, 70.99):
            g.beam(f(x, 10, 0.21), f(x, 23.28, 0.21), 0.55, LIME, FAR)
        g.beam(f(53.55, 22.58, 0.08), f(71.18, 22.58, 0.08), 0.43, LIME, FAR)
        g.beam(f(53.55, 15.23, 0.08), f(71.18, 15.23, 0.08), 0.29, LIME, MID)
        g.post((27.7, sign * 12.58), 3.49, 10, 22.55, STONE, FAR, 8)
        frustum(g, (27.7, sign * 12.58), 3.56, 0.31, 22.54, 27.28, ZINC, FAR)
        g.post((27.7, sign * 12.58), 3.64, 22.35, 22.7, CREAM, FAR)
        for k in (-1, 0, 1):
            t = pi / 2 * sign + k * pi / 4

            def chapel(u, h, d=0, t=t, sign=sign):
                radius = 3.49 * cos(pi / 8) + d
                return (
                    27.7 + radius * cos(t) - u * sin(t),
                    sign * 12.58 + radius * sin(t) + u * cos(t),
                    h,
                )

            arch(g, chapel, 0, 15.87, 20.36, 0.71, STAINED, divisions=2)
        # Recessed aisle gables linking the projecting arcade to the towers
        g.box(
            0.35,
            min(sign * 5.87, sign * 11.54),
            6.31,
            max(sign * 5.87, sign * 11.54),
            20.01,
            22.94,
            CREAM,
            cap=ZINC,
        )
        g.tri(
            (0.29, sign * 6.06, 22.86),
            (0.29, sign * 6.06, 28.24),
            (0.29, sign * 11.53, 22.86),
            STONE,
        )
        g.quad(
            (0.35, sign * 6.04, 28.24),
            (6.1, sign * 6.04, 28.24),
            (6.1, sign * 11.54, 22.91),
            (0.35, sign * 11.54, 22.91),
            ZINC,
        )
        g.beam((0.19, sign * 6.04, 28.38), (0.19, sign * 11.54, 23), 0.51, LIME, FAR)
        g.box(
            2.11,
            min(sign * 6.02, sign * 11.47),
            6.26,
            max(sign * 6.02, sign * 11.47),
            9.76,
            20.32,
            STONE,
        )
        g.post((53.81, sign * 11.86), 1.02, 21.32, 36.57, STONE, FAR)
        crown(g, 53.81, sign * 11.86, 36.37, 40.46, 0.92)
        g.post((74, sign * 7.7), 4.37, 10, 22.9, STONE, FAR, 12)
        frustum(g, (74, sign * 7.7), 4.61, 0.14, 22.89, 27.67, LEAD, FAR, 12)
    g.box(-0.07, -6.27, 1.94, 6.27, 20.42, 34.4, CREAM)
    # Deep narthex behind the three round arches. Keep all door meshes on
    # one plane, with the arcades projected in front of it.
    g.box(1.63, -11.41, 3.8, 11.41, 9.73, 20.64, SHADE)
    g.box(-0.72, -12.28, 1.73, 12.28, 9.59, 12.1, CREAM)
    stairs(g, -0.981, 12.31, 11.94, 6, tread=0.257)
    portico(g, -0.29, 1.63, 7.46, 2.77, 12.11, 17, 20.74)
    for k in range(-1, 2):
        u = 7.46 * k
        for sign in SIGNS:
            column(g, -0.59, u + sign * 3.22, 12.12, 16.98, 0.17, CLOSE, 0, 8)
        g.box(-0.61, u - 0.22, -0.18, u + 0.22, 19.86, 20.49, CREAM, MID, bottom=True)
    for i in range(-9, 10):
        u = i * 1.13
        arch(g, west(-0.20), u, 21.28, 22.66, 0.35, SHUTTER, divisions=1, frame=False)
        if i % 2 == 0:
            g.beam(
                (-0.51, u - 0.565, 21.04), (-0.51, u - 0.565, 23.13), 0.18, LIME, MID
            )
    g.box(-0.22, -11.56, 0.47, 11.56, 21.02, 23.05, STONE)
    g.box(-0.68, -11.82, 0.54, 11.82, 23.04, 23.45, TRIMSTONE, bottom=True)
    for k in range(-11, 12):
        u = k * 0.977
        g.beam((-0.46, u, 22.91), (-0.49, u, 23.168), 0.245, LIME, MID, 0.45)
    f = west(-0.07)
    rose(g, f, 0, 28.34, 3.92)
    for sign in SIGNS:
        u = sign * 5.97
        g.box(-0.5, u - 0.46, 0.71, u + 0.46, 20.9, 35, STONE)
        column(g, -0.64, u, 23.43, 33.15, 0.275, MID, 1)
        # Saints on consoles framing the rose at Saint-Ambroise.
        statue = sign * 5.12
        arch(
            g, f, statue, 25.79, 28.31, 0.53, WARM, divisions=1, frame=False, reach=MID
        )
        effigy(g, f, statue, 25.94, 2.38)
        crown(g, -0.48, statue, 28.83, 30.82, 0.52)
        g.beam(
            f(statue - 0.54, 28.85, 0.31),
            f(statue + 0.54, 28.85, 0.31),
            0.82,
            LIME,
            MID,
            0.22,
        )
        g.post((-0.03, u), 0.69, 34.92, 37.64, CREAM, FAR)
        for k in SIGNS:
            arch(
                g,
                west(-0.69),
                u + k * 0.24,
                35.35,
                36.89,
                0.129,
                DARK,
                divisions=1,
                frame=False,
                reach=MID,
            )
        crown(g, -0.03, u, 37.3, 40.81, 0.8)
        g.box(-0.65, u - 0.7, 0.7, u + 0.7, 37.23, 37.6, LIME)
    g.box(-0.67, -6.15, 0.73, 6.15, 33.13, 33.61, LIME)
    for k in range(-8, 9):
        u = k * 0.667
        g.beam(f(u, 32.78, 0.24), f(u, 33.19, 0.4), 0.27, STONE, MID)
    tympanum(g, west(-0.11), 34.38, 6.43, 6.57, 0.47)
    for k in range(-1, 2):
        arch(
            g,
            west(-0.58),
            k * 1.53,
            34.58,
            37.01 - 1.10 * abs(k),
            0.548,
            DARK,
            divisions=1,
        )
    for sign in SIGNS:
        for i in range(1, 8):
            u = 0.758 * i * sign
            g.beam(
                f(u, 40.36 - abs(u), 0.57), f(u, 40.01 - abs(u), 0.57), 0.22, CREAM, MID
            )
    cross(g, -0.39, 0, 40.93, 1.74)


def joseph(g):
    # The east portal on rue Saint-Maur carries just one central bell tower.
    nave(
        g,
        x0=4.09,
        x1=73.12,
        half=5.74,
        aisle=10.82,
        crossing=42.2,
        arm=16.48,
        transept=5.88,
        base=18.29,
        low=29.36,
        high=37.42,
        ridge=41.87,
        bays=[(4.01, 36.37, 6), (48.04, 67.49, 4)],
        returns=False,
    )
    g.box(2.08, -10.51, 5.23, 10.51, 18.48, 29.88, WARM)
    g.box(-1.07, -11.84, 2.35, 11.84, 18.46, 21.43, STONE)
    stairs(g, -1.39, 11.86, 21.257, 6)
    portico(g, -0.24, 2.08, 7.22, 2.74, 21.44, 26.01, 29.29)
    g.box(-1.51, -4.33, 1.87, 4.33, 29.24, 29.78, LIME, bottom=True)
    belfry(g, 3.39, 0, 29.46, 55.02, 8.29, 71.45, joseph=True)
    for sign in SIGNS:
        inner = sign * 3.94
        outer = sign * 11.21
        g.tri(
            (-0.27, inner, 29.51), (-0.27, inner, 38.04), (-0.27, outer, 29.51), CREAM
        )
        g.quad(
            (-0.29, inner, 38.04),
            (4.36, inner, 38.04),
            (4.36, outer, 29.58),
            (-0.29, outer, 29.58),
            ZINC,
        )
        g.tri((4.36, inner, 29.49), (4.36, inner, 38.04), (4.36, outer, 29.51), CREAM)
        g.beam((-0.53, inner, 38.04), (-0.53, outer, 29.55), 0.55, TRIMSTONE, FAR)
        g.post((-0.07, sign * 10.67), 0.65, 21.25, 30.34, CREAM, FAR)
        crown(g, -0.07, sign * 10.67, 30.17, 33.1, 0.55)
        g.post((10.18, sign * 10.82), 2.93, 18.86, 29.96, CREAM, FAR, 12)
        frustum(g, (10.18, sign * 10.82), 3.04, 0.24, 29.91, 31.87, LEAD, FAR, 12)
        g.post((10.18, sign * 10.82), 3.08, 29.48, 29.88, STONE, FAR, 12)
        for k in (-2, 0, 2):
            t = pi / 2 * sign + k * pi / 6

            def chapel(u, h, d=0, t=t, sign=sign):
                radius = 2.93 * cos(pi / 12) + d
                return (
                    10.18 + radius * cos(t) - u * sin(t),
                    sign * 10.82 + radius * sin(t) + u * cos(t),
                    h,
                )

            arch(g, chapel, 0, 23.18, 27.56, 0.54, STAINED, divisions=1)
        za, zb = sorted([sign * 10.63, sign * 16.14])
        g.box(48, za, 67.3, zb, 18.76, 29.29, STONE, cap=ZINC)
        f = side(sign * 16.14)
        for k in range(4):
            u = 50.41 + 4.8 * k
            arch(g, f, u, 23.56, 26.94, 1.28, STAINED, divisions=2)
            g.beam(f(u + 2.18, 19, 0.16), f(u + 2.18, 29.59, 0.16), 0.49, LIME, FAR)
    # Central projecting pointed pediment and openwork lancets under the dial.
    f = west(-0.814)
    tympanum(g, f, 34.29, 4.23, 5.28, 0.43)
    for u in (-1, 0, 1):
        arch(g, west(-1.244), u * 1.17, 34.65, 36.72 - abs(u), 0.38, DARK, divisions=1)
    for u in (-1.9, 1.9):
        column(g, -1.01, u, 29.59, 34.28, 0.34, FAR, 1)
    disc(g, f, 0, 32.1, 0.78, 0.083, SHUTTER)
    arc(g, f, 0, 32.1, 0.77, 0.13, 0.24, LIME, FAR, 20, full=True)
    arc(g, f, 0, 32.1, 0.99, 0.08, 0.19, WARM, MID, 20, full=True)
    for k in range(10):
        a = tau * k / 10
        g.beam(
            f(0, 32.1, 0.18),
            f(0.78 * cos(a), 32.1 + 0.78 * sin(a), 0.18),
            0.096,
            WARM,
            MID,
        )
    disc(g, f, 0, 32.1, 0.21, 0.27, STONE, 12, MID)
    for sign in SIGNS:
        arch(g, west(-0.27), sign * 6.02, 30.09, 33.48, 0.46, DARK, divisions=1)
        for k in range(1, 8):
            u = sign * (4 + k * 0.838)
            y = 37.23 - abs(u - sign * 4) * 1.17
            g.beam((-0.49, u, y), (-0.49, u, y - 0.34), 0.28, LIME, MID)
    cross(g, -0.96, 0, 39.43, 1.43)
    for sign in SIGNS:
        a, b = sorted([sign * 7.86, sign * 12.68])
        g.box(67.01, a, 87.28, b, 18.31, 28.79, WARM, cap=ZINC)
        for x in (69.79, 73.43, 77.48, 81.68, 84.92):
            f = side(sign * (12.68 if x < 79 else 12.78))
            arch(g, f, x, 22.5, 26.43, 0.93, STAINED, divisions=1)
        g.beam(f(67.21, 28.59, 0.099), f(87.49, 28.59, 0.099), 0.32, LIME, FAR)
        g.beam(f(67.21, 22.13, 0.089), f(87.49, 22.13, 0.089), 0.29, LIME, MID)
    g.box(79.24, -12.78, 87.48, 12.78, 18.36, 29.12, CREAM)
    roof(g, False, -12.82, 12.82, 4.18, 29.11, 31.76, 83.34, ZINC)

    # Return of the rue du Chevet. The rear elevation sits directly on the pavement.
    def back(u, h, d=0):
        return 87.48 + d, u, h

    for sign in SIGNS:
        for u in (5.5, 8.26):
            arch(g, back, sign * u, 21.64, 26.29, 1.08, STAINED, divisions=2)
        arch(g, back, sign * 11.37, 19.74, 24.17, 0.92, SHUTTER, divisions=1)
        for u in (3.44, 10.06, 12.57):
            g.beam(
                back(sign * u, 18.89, 0.14),
                back(sign * u, 29.68, 0.14),
                0.55,
                STONE,
                FAR,
            )
    for i in range(-17, 18):
        u = i * 0.705
        g.beam(back(u, 28.17, 0.12), back(u, 28.81, 0.27), 0.29, LIME, MID)
    g.beam(back(-12.97, 28.84, 0.16), back(12.97, 28.84, 0.16), 0.46, LIME, FAR)
    g.post((86.13, 0), 3.47, 18.41, 28.49, STONE, FAR, 12)
    frustum(g, (86.13, 0), 3.53, 0.1, 28.41, 31.3, ZINC, FAR, 12)


def marguerite(g):
    # Asymmetric plan. Low classical west front and long slate-clad lantern
    # on the south side of the choir, beyond the crossing.
    g.box(0.14, -12.1, 8.04, 12.18, 7.97, 16.79, CREAM)
    roof(g, True, 0.11, 8.07, 12.2, 16.78, 20.23, 0, ZINC)
    g.box(7.85, -6.25, 31.06, 12.43, 8.01, 16.39, CREAM)
    roof(g, True, 7.91, 30.61, 9.44, 16.4, 20.5, 3.08, ZINC)
    g.box(5.43, -2.61, 31.14, 6.25, 14.61, 20.31, STONE)
    roof(g, True, 5.39, 31.17, 4.46, 20.3, 23.14, 1.82)
    g.box(30.42, -20.85, 48.48, 26.6, 7.64, 18.84, CREAM)
    roof(g, False, -20.91, 26.68, 9.1, 18.83, 23.09, 39.45)
    g.box(29.83, -5.43, 54.1, 8.41, 7.91, 25.89, STONE)
    roof(g, True, 29.81, 54.14, 7.04, 25.89, 32.23, 1.49)
    # Ocular window in the upper gable behind the nave.
    for sign, x in ((-1, 29.81), (1, 54.14)):

        def apex(u, h, d=0, x=x, sign=sign):
            return x + sign * d, 1.49 + u, h

        disc(g, apex, 0, 27.73, 1.14, 0.074, STAINED)
        arc(g, apex, 0, 27.73, 1.14, 0.19, 0.26, CREAM, FAR, 20, full=True)
        for k in range(8):
            a = tau * k / 8
            g.beam(
                apex(0, 27.73, 0.14),
                apex(1.14 * cos(a), 27.73 + 1.14 * sin(a), 0.14),
                0.054,
                LEAD,
                MID,
            )
        if sign > 0:
            for u in (-3.81, 0, 3.81):
                arch(g, apex, u, 15.69, 22.42, 1.22, STAINED, divisions=3)
            g.beam(
                apex(-6.88, 15.31, 0.048), apex(6.88, 15.31, 0.048), 0.32, CREAM, FAR
            )
        g.beam(apex(-7, 25.79, 0.15), apex(7, 25.79, 0.15), 0.41, LIME, FAR)
        g.strips(
            [apex(-7, 25.94, 0.09), apex(0, 32.33, 0.09), apex(7, 25.94, 0.09)],
            0.31,
            ZINC,
            FAR,
        )
    for z in (-5.43, 8.41):
        f = side(z)
        for u in (33.68, 41.99, 50.43):
            disc(g, f, u, 24.38, 1.01, 0.058, STAINED)
            arc(g, f, u, 24.38, 1.01, 0.12, 0.19, LIME, FAR, 20, full=True)
    g.box(48.28, 7.96, 53.79, 24.22, 7.41, 13.93, WARM, cap=ZINC)

    def vestry(u, h, d=0):
        return 53.79 + d, u, h

    for u in (10.67, 14.46, 18.27, 22.06):
        panel(g, vestry, u, 11, 1.31, 2.13, 0.051, SHUTTER)
        g.beam(vestry(u, 11, 0.079), vestry(u, 13.13, 0.079), 0.094, CREAM, MID)

    def back(u, h, d=0):
        return 48.48 + d, u, h

    for u in (-17.32, -10.51):
        arch(g, back, u, 11.38, 15.96, 1.29, STAINED, divisions=2)
    for z in (-6.25, 12.43):
        f = side(z)
        for k in range(5):
            x = 10.32 + 4.38 * k
            arch(g, f, x, 10.5, 14.04, 1.22, STAINED, divisions=3)
    for z0, z1 in ((-20.85, -6.55), (12.48, 26.6)):
        f = west(30.42)
        for j in range(2):
            u = z0 + (j + 0.5) * (z1 - z0) / 2
            arch(g, f, u, 11.05, 15.92, 1.27, STAINED, divisions=3)
        g.beam(f(z0, 18.48, 0.15), f(z1, 18.48, 0.15), 0.41, LIME, FAR)
        for u in (z0 + 0.41, z1 - 0.41):
            g.beam(f(u, 8.29, 0.21), f(u, 18.46, 0.21), 0.89, STONE, FAR)
    for z in (-20.85, 26.6):
        f = side(z)
        tympanum(g, lambda u, y, d=0, f=f: f(u + 39.45, y, d), 18.86, 9.12, 4.37, 0.35)
        for u in (34.68, 44.38):
            arch(g, f, u, 11.26, 16.22, 1.46, STAINED, divisions=2)
        panel_door(g, f, 39.42, 9.74, 13.67, 1.65)
        if z > 0:
            effigy(g, f, 39.46, 19.36, 2.78)
            for sign in SIGNS:
                u = 39.46 + sign * 1.76
                g.beam(
                    f(u, 19.41, 0.46),
                    f(u - sign * 0.98, 20.79, 0.46),
                    0.28,
                    LIME,
                    CLOSE,
                )
    # Narrow black slate clock tower below the small square open bell cage.
    x, z = 42.32, 10.05
    g.box(x - 4.03, z - 3.98, x + 4.03, z + 3.98, 15.85, 38.28, SLATE)
    for nx, nz in ((-1, 0), (1, 0), (0, -1), (0, 1)):

        def f(u, h, d=0, nx=nx, nz=nz):
            return (x + nx * (4.03 + d) + nz * u, z + nz * (3.98 + d) - nx * u, h)

        louver(g, f, 0, 27.72, 34.39, 1.38)
        clock(g, f, 35.57, 0.98)
        for dx in (-3.82, 3.82):
            g.beam(f(dx, 22, 0.036), f(dx, 38.24, 0.036), 0.25, CREAM, FAR)
        for k in range(-6, 7):
            g.beam(
                f(0.577 * k, 37.63, 0.18), f(0.577 * k, 38.17, 0.23), 0.19, LIME, MID
            )
    g.box(x - 4.44, z - 4.4, x + 4.44, z + 4.4, 38.16, 38.68, LIME, bottom=True)
    g.box(x - 4.47, z - 4.44, x + 4.47, z + 4.44, 38.67, 38.83, ZINC)
    for dx in SIGNS:
        for dz in SIGNS:
            g.post((x + 1.23 * dx, z + 1.23 * dz), 0.113, 38.8, 41.73, GRAPHITE, FAR)
    frustum(g, (x, z), 0.74, 0.35, 39.32, 40.98, GREY, FAR)
    g.post((x, z), 0.12, 40.94, 41.73, GRAPHITE, FAR)
    g.box(x - 1.41, z - 1.41, x + 1.41, z + 1.41, 41.65, 41.9, GRAPHITE, bottom=True)
    frustum(g, (x, z), 1.96, 0.14, 41.89, 43.04, SLATE, FAR, 4)
    cross(g, x, z, 43.02, 1.28)
    # Rue Saint-Bernard: three rectilinear oak doors and an austere pediment.
    f = west(-0.13)
    g.box(-0.13, -6.58, 0.22, 6.58, 8, 17.41, CREAM)
    g.box(-0.34, -12.24, 0.43, 12.27, 16.42, 16.88, STONE, bottom=True)
    g.box(-0.29, -6.47, 0.24, 6.47, 15.95, 16.17, STONE)
    for k in range(-16, 17):
        u = k * 0.374
        g.beam(f(u, 16.99, 0.31), f(u, 17.22, 0.31), 0.167, STONE, MID)
    tympanum(g, f, 17.43, 6.7, 3.26, 0.39)
    cross(g, -0.24, 0, 20.6, 1.64)
    stairs(g, -1.2, 6.59, 9.14, 3)
    g.box(-0.88, -6.5, 0.36, 6.5, 8, 9.32, WARM)
    for u in (-5.85, -3.39, 3.39, 5.85):
        g.box(-0.53, u - 0.31, 0.18, u + 0.31, 9.27, 17.03, STONE)
        g.box(-0.73, u - 0.42, 0.19, u + 0.42, 9.31, 10, LIME)
        g.box(-0.65, u - 0.45, 0.06, u + 0.45, 16.65, 17.18, LIME)
    for u in (-4.65, 0, 4.65):
        width, h = (1.34, 3.4) if u else (3.53, 6.11)
        panel(g, f, u, 9.32, width, h, 0.047, DARK)
        for k in SIGNS:
            panel(
                g,
                f,
                u + width * 0.24 * k,
                9.35,
                width * 0.443,
                h - 0.23,
                0.068,
                OAK,
                MID,
            )
            for y in (0.16, 0.48, 0.78):
                panel(
                    g,
                    f,
                    u + width * 0.24 * k,
                    9.35 + h * y,
                    width * 0.368,
                    h * 0.156,
                    0.088,
                    GRAPHITE,
                    CLOSE,
                )
            g.beam(
                f(u + width * 0.52 * k, 9.32, 0.16),
                f(u + width * 0.52 * k, 9.32 + h, 0.16),
                0.18,
                LIME,
                FAR,
            )
        g.beam(
            f(u - width * 0.55, h + 9.32, 0.17),
            f(u + width * 0.55, h + 9.32, 0.17),
            0.25,
            LIME,
            FAR,
        )
    for sign in SIGNS:
        for y in (11.43, 15.03):
            f = west(0.14)
            disc(g, f, sign * 9.39, y, 0.52, 0.064, DARK, 14)
            arc(g, f, sign * 9.39, y, 0.54, 0.11, 0.14, STONE, MID, 14, full=True)
