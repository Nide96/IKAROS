"""Two distinct blocks of the Samaritaine, between the Seine and Rivoli.

The corner cuts are taken from the cadastral footprint. The two open
light courts and the pitched glass canopy have separate height controls.
"""

from itertools import pairwise
from math import sin, cos, tau
import numpy as np
import shapely as sh
from paris_halles_mesh import FAR, MID, CLOSE, TRIM, STONE, WARM, LIME, plane, sides
from paris_eglises import PALE
from paris_cite_letters import inscription
from paris_eustache import arc

WINDOW = (34, (99, 128, 139), 4)
VERRE = (34, (140, 160, 169), 5)
SMOKE = (34, (78, 95, 99), 4)
MIRROR = (34, (162, 183, 187), 5)
STEEL = (43, (77, 92, 95))
GREEN = (43, (97, 129, 117))
COPPER = (43, (153, 132, 97))
GUIDE = (43, (164, 178, 180))
DARK = (43, (58, 65, 68))
GILT = (0, (228, 179, 73))
APRICOT = (0, (232, 170, 75))
ZINC = (4, (142, 155, 168))
ROOF = (4, (122, 131, 136))
LEAVES = (32, (79, 115, 60))
GLINT = (44, (200, 209, 211))


def glazing(g, f, u, v, low, top, m, depth=0.055):
    g.quad(
        f(u, low, depth),
        f(v, low, depth),
        f(v, top, depth),
        f(u, top, depth),
        m,
        FAR,
        ((0, 0), (v - u, 0), (v - u, top - low), (0, top - low)),
    )


def letters(g, f, text, x, y, depth, scale, mat=GILT):
    # Plate-mounted metal lettering stays legible from the opposite pavement.
    inscription(g, lambda u, d, z: f(x + u, z, d), text, y, depth, scale, mat)


def canopy(g, f, w, h, depth=2.06):
    for a, c in pairwise(np.linspace(0, w, 1 + max(2, round(w / 2.63)))):
        g.quad(
            f(a, h),
            f(c, h),
            f(c, h - 0.21, depth),
            f(a, h - 0.21, depth),
            VERRE,
            FAR,
            ((0, 0), (c - a, 0), (c - a, depth), (0, depth)),
        )
        g.beam(f(a, h, 0.012), f(a, h - 0.21, depth), 0.151, STEEL, MID)
        g.beam(f(a, h + 1.66, 0.018), f(a, h - 0.21, depth), 0.073, DARK, CLOSE)
    g.beam(f(0, h - 0.19, depth), f(w, h - 0.19, depth), 0.223, STEEL, FAR, 0.221, True)


def rail(g, f, w, y, d):
    for h in (y + 0.12, y + 1.03):
        g.beam(f(0.11, h, d), f(w - 0.11, h, d), 0.089, STEEL, MID)
    for u in np.linspace(0.13, w - 0.13, 1 + max(1, round(w / 1.09))):
        g.beam(f(u, y, d), f(u, y + 1.09, d), 0.07, STEEL, CLOSE)
    for i in np.linspace(0.17, w - 0.17, 1 + max(1, round(w / 0.28))):
        g.beam(f(i, y + 0.12, d), f(i, y + 1, d), 0.034, COPPER, TRIM)


def hotel(g, a, b, n, sign=False):
    f, w = plane(a, b)
    # Pilasters continue across the stepped balcony line.
    for i, (l, r) in enumerate(pairwise(np.linspace(0, w, n + 1))):
        u = (l + r) * 0.5
        glazing(g, f, l + 0.23, r - 0.23, 8.28, 13.61, SMOKE)
        glazing(g, f, l + 0.32, r - 0.32, 14.04, 33.54, WINDOW)
        for t in (l + 0.61, r - 0.61):
            g.beam(f(t, 8.31, 0.117), f(t, 33.13, 0.117), 0.127, COPPER, MID)
        for t in (u - 0.66, u + 0.66):
            g.beam(f(t, 8.33, 0.095), f(t, 33.61, 0.095), 0.084, STEEL, MID)
        for h in (14.17, 18.35, 22.17, 25.99, 29.88, 33.48):
            g.beam(f(l, h, 0.14), f(r, h, 0.14), 0.311, GREEN, FAR, 0.306)
            g.beam(f(l, h + 0.15, 0.29), f(r, h + 0.15, 0.29), 0.076, COPPER, CLOSE)
        if i % 2 == 0:
            g.beam(f(u, 31.43, 0.31), f(u, 33.69, 0.55), 0.274, WARM, MID)
        for t in (l + 0.23, r - 0.23):
            g.beam(f(t, 13.61, 0.241), f(t, 34.07, 0.241), 0.77, PALE, FAR, 0.789)
            g.beam(f(t, 14.18, 0.647), f(t, 32.96, 0.647), 0.214, WARM, MID, 0.121)
        if not i or i == n - 1:
            t = l + 0.11 if not i else r - 0.11
            g.beam(f(t, 8.41, 0.03), f(t, 35.28, 0.03), 1.396, STONE, FAR, 1.08, True)
            g.beam(f(t, 14.0, 0.54), f(t, 34.64, 0.54), 0.76, LIME, MID, 0.21)
    for y, width in ((13.49, 1.0), (14.16, 0.41), (33.79, 0.53), (34.49, 0.34)):
        g.beam(f(0, y, 0.098), f(w, y, 0.098), width, PALE, FAR, width * 0.61, True)
    canopy(g, f, w, 13.69, 1.75)
    if sign:
        for k in range(1, 7):
            x = k * w / 7
            g.beam(f(x, 14.51, 0.28), f(x, 33.85, 0.28), 1.236, PALE, FAR, 1.08, True)
            g.beam(f(x, 14.42, 0.77), f(x, 32.81, 0.77), 0.841, LIME, MID, 0.15)
            for y in (14.84, 31.55, 32.29, 32.93, 33.61):
                g.beam(f(x - 0.84, y, 0.393), f(x + 0.84, y, 0.393), 1.07, WARM, MID, 0.331, True)
        g.beam(f(9.7, 18.41, 0.6), f(w - 9.7, 18.41, 0.6), 0.37, DARK, MID, 0.55)
        letters(g, f, "CHEVAL BLANC", w * 0.5, 18.47, 1.026, 0.294)
        letters(g, f, "PARIS", w * 0.5, 17.74, 1.026, 0.107)
    rail(g, f, w, 34.51, 0.19)


def setback(g, outline, b, h, n):
    """Lower setbacks have stone balconies; the upper terrace is open."""
    g.solid(outline, b, h, PALE, cap=ZINC)
    for a, c in sides(outline):
        f, w = plane(a, c)
        if w < 2:
            continue
        for l, r in pairwise(np.linspace(0, w, 1 + max(1, round(w / 3.54)))):
            glazing(g, f, l + 0.257, r - 0.257, b + 0.32, h - 0.38, SMOKE)
            g.beam(
                f((l + r) * 0.5, b + 0.27, 0.14),
                f((l + r) * 0.5, h - 0.36, 0.14),
                0.094,
                GUIDE,
                MID,
            )
        g.beam(f(0, b + 0.1, 0.32), f(w, b + 0.1, 0.32), 1.37, LIME, FAR, 0.285, True)
        rail(g, f, w, b + 0.24, 0.86)
        if n != 0:
            g.beam(f(0, h - 0.11, 0.026), f(w, h - 0.11, 0.026), 0.27, COPPER, MID)


def seine(g, h):
    front = [
        (-29.02, -35.33),
        (-25.8, -5.6),
        (-19.89, -0.02),
        (19.91, 0.02),
        (26.0, -5.3),
        (29.49, -35.33),
    ]
    g.solid(front, h["street"] - 2.27, 34.62, WARM, cap=ZINC)
    for j, (a, b) in enumerate(pairwise(front)):
        hotel(g, a, b, [6, 2, 7, 2, 6][j], sign=j == 2)
        if j in (0, 4):
            f, w = plane(a, b)
            c = w * 0.5
            for sign in (-1, 1):
                u = c + sign * 7.46
                g.beam(f(u, 14.13, 0.37), f(u, 32.48, 0.37), 1.71, LIME, FAR, 1.18, True)
                g.beam(
                    f(u, 32.16, 0.37), f(c + sign * 3.23, 37.34, 0.37), 1.71, LIME, FAR, 1.18, True
                )
                g.beam(f(u, 14.13, 1.03), f(u, 31.84, 1.03), 0.417, STONE, MID)
            g.beam(f(c - 3.72, 37.11, 0.39), f(c + 3.72, 37.11, 0.39), 1.69, PALE, FAR, 1.27, True)
            glazing(g, f, c - 5.31, c + 5.31, 13.98, 33.65, WINDOW, 0.497)
            for v in (c - 2.67, c, c + 2.67):
                g.beam(f(v, 13.93, 0.607), f(v, 33.01, 0.607), 0.37, GREEN, MID)
            letters(g, f, "SAMARITAINE", c, 31.22, 0.903, 0.168)
    setback(
        g,
        [
            (-27.86, -35.42),
            (-24.44, -6.27),
            (-19.5, -1.03),
            (19.2, -1.03),
            (24.66, -6.04),
            (28.13, -35.42),
        ],
        34.51,
        37.88,
        0,
    )
    setback(
        g,
        [
            (-25.61, -34.73),
            (-22.16, -8.2),
            (-17.7, -3.04),
            (17.82, -3.04),
            (22.46, -7.77),
            (26.42, -34.73),
        ],
        37.83,
        h["terrace"],
        1,
    )
    setback(
        g,
        [
            (-22.37, -33.16),
            (-20.96, -11.27),
            (-15.53, -6.93),
            (15.92, -6.93),
            (21.76, -12.1),
            (22.69, -33.16),
        ],
        h["terrace"] - 0.03,
        h["wing"],
        2,
    )
    # Sloped zinc with set-back dormers. Use actual roof planes for contact.
    top = h["crown"]
    outline = [
        (-17.82, -32.63),
        (-17.48, -12.11),
        (-14.53, -9.6),
        (14.89, -9.6),
        (17.62, -12.32),
        (18.73, -32.63),
    ]
    ridge = [(x * 0.87, -21.55 + (z + 21.55) * 0.76) for x, z in outline]
    for (p, q), (a, b) in zip(sides(outline), sides(ridge)):
        g.quad(
            (*p, h["wing"] - 0.15), (*q, h["wing"] - 0.15), (*b, top - 0.57), (*a, top - 0.57), ROOF
        )
        g.beam((*a, top - 0.58), (*b, top - 0.58), 0.13, STEEL, MID)
    g.slab(sh.Polygon(ridge), top - 0.57, ZINC)
    g.box(-5.3, -26.44, 6.35, -20.4, top - 0.88, top, STEEL, cap=ROOF)
    for i in range(-2, 3):
        x = i * 5.63
        g.box(x - 1.42, -12.94, x + 1.42, -9.61, h["wing"] - 0.09, 45.43, PALE, cap=ROOF)
        glazing(
            g,
            lambda u, y, d=0: (u, -9.61 + d, y),
            x - 1.15,
            x + 1.15,
            h["wing"] + 0.36,
            45.17,
            SMOKE,
        )
    for s in (-1, 1):
        x = s * 13.5
        g.post((x, -8.43), 0.071, h["wing"] - 0.36, 52.13, GUIDE, MID, 6)
        for i in range(6):

            def point(k, t):
                return x + 3.33 * k / 6, -8.43 + 0.22 * sin(k * 1.52), 51.97 - 0.21 * k / 6 - t

            g.quad(point(i, 0), point(i + 1, 0), point(i + 1, 1.77), point(i, 1.77), SMOKE, MID)


def storey(g, a, b, h, sign=False):
    f, w = plane(a, b)
    top = h["store"] - 4.34
    n = max(1, round(w / 5.339))
    for y in (13.68, 18.16, 22.79, 27.23, 31.72):
        g.beam(f(0, y, 0.19), f(w, y, 0.19), 0.322, APRICOT, FAR, 0.68)
        for s in (-1, 1):
            g.beam(
                f(0, y + s * 0.35, 0.27), f(w, y + s * 0.35, 0.27), 0.181, GREEN, MID, 0.145, True
            )
    for j, (u, v) in enumerate(pairwise(np.linspace(0, w, n + 1))):
        glazing(g, f, u + 0.12, v - 0.12, 7.89, top - 0.09, SMOKE if j % 3 == 2 else WINDOW)
        for p in (u + 0.06, v - 0.06):
            g.beam(f(p, 8.14, 0.186), f(p, top + 0.41, 0.186), 0.309, GREEN, FAR, 0.379)
        for p in np.linspace(u + 0.36, v - 0.36, 4):
            g.beam(f(p, 8.25, 0.134), f(p, top - 0.21, 0.134), 0.081, GUIDE, MID)
        for y in (13.68, 18.16, 22.79, 27.23, 31.72):
            for x in (u + 0.19, v - 0.19):
                g.beam(f(x, y - 0.47, 0.39), f(x, y + 0.46, 0.39), 0.483, COPPER, CLOSE)
            if j % 2 == 0:
                x = (u + v) * 0.5
                g.strips(
                    [f(x + m * 0.26, y + 0.177 * cos(m * 1.75), 0.365) for m in range(-6, 7)],
                    0.058,
                    LIME,
                    CLOSE,
                    0.05,
                )
        if j % 2 == 0:
            x = (u + v) * 0.5
            arc(g, f, x, top + 0.22, 1.14, 0.22, 0.21, LIME, MID, n=10, rise=0.55)
    canopy(g, f, w, 13.51, 1.77)
    g.beam(f(0, top, 0.09), f(w, top, 0.09), 0.689, GUIDE, FAR, 0.424, True)
    if sign:
        g.beam(
            f(1.48, 29.77, 0.412),
            f(min(27.5, w - 1.48), 29.77, 0.412),
            0.34,
            STEEL,
            FAR,
            3.54,
            True,
        )
        center = (1.48 + min(27.5, w - 1.48)) * 0.5
        letters(g, f, "SAMARITAINE", center, 28.92, 0.645, 0.384, (0, (241, 217, 167)))


def main_block(g, h):
    outline = [(-34.81, -111.8), (-28.94, -35.18), (29.45, -35.18), (32.8, -119.7)]
    court = [(-12.88, -94.82), (-12.39, -72.16), (12.47, -72.16), (13.14, -95.48)]
    for p, q in pairwise(outline):
        if q[1] == p[1]:
            continue
        storey(g, p, q, h, p[0] > 0)
    storey(g, outline[-1], outline[0], h)
    # Preserve the survey's quadrangular court as a real void. Cornices and
    # gallery rails on all four sides are visible in a vertical dive.
    top = h["store"]
    eave = top - 4.34
    ridge = [(x * 0.88, -75 + (v + 75) * 0.91) for x, v in outline]
    for (a, b), (p, q) in zip(sides(outline), sides(ridge)):
        g.wall(a, b, 6.22, eave, DARK)
        g.quad((*a, eave), (*b, eave), (*q, top), (*p, top), ZINC)
        f, w = plane(a, b)
        for u in np.linspace(2.4, w - 2.4, int(w / 5.14)):
            g.beam(f(u, eave, 0.05), f(u, top, -3.19), 0.144, STEEL, MID)
            g.beam(f(u - 0.96, eave + 0.22, 0.15), f(u + 0.96, eave + 0.22, 0.15), 0.41, LIME, MID)
            glazing(
                g,
                lambda v, y, d=0: f(v, y, d - 0.31),
                u - 0.88,
                u + 0.88,
                eave + 0.35,
                eave + 2.67,
                SMOKE,
            )
    g.slab(sh.Polygon(ridge, [court]), top, ZINC)
    g.slab(sh.Polygon(court), h["atrium"], VERRE)
    for p, q in sides(court):
        g.wall(p, q, 6.18, top, PALE)
        f, w = plane(q, p)
        for a, b in pairwise(np.linspace(0, w, 8)):
            for y in (18.23, 22.72, 27.21, 31.70):
                glazing(g, f, a + 0.225, b - 0.225, y, y + 3.56, WINDOW)
        for y in (22.31, 26.8, 31.29, 35.92):
            g.beam(f(0, y, 0.17), f(w, y, 0.17), 0.52, GUIDE, MID, 0.28, True)
    # Ridge skylight above the central hall, distinct from the open court.
    for s in (-1, 1):
        z = -50.32 + 10.53 * s
        y = h["terrace_ridge"]
        shoulder = h["ridge_side"]
        g.wall((-19.4, z), (19.4, z), top - 0.11, shoulder, VERRE)
        for a, b in pairwise(np.linspace(-19.4, 19.4, 21)):
            g.quad(
                (a, z, shoulder),
                (b, z, shoulder),
                (b, -50.32, y),
                (a, -50.32, y),
                VERRE,
                FAR,
                ((0, 0), (b - a, 0), (b - a, 10.8), (0, 10.8)),
            )
            g.beam((a, z, shoulder + 0.089), (a, -50.32, y + 0.089), 0.132, GUIDE, MID)
        for a in range(5):
            g.beam(
                (-19.41, -50.32 + 2.09 * (a + 1) * s, y + (shoulder - y) * (a + 1) / 5 + 0.06),
                (19.41, -50.32 + 2.09 * (a + 1) * s, y + (shoulder - y) * (a + 1) / 5 + 0.06),
                0.122,
                GUIDE,
                MID,
            )
        x = 19.4 * s
        g.wall((x, -60.85), (x, -39.79), top - 0.11, shoulder, WINDOW)
        g.tri((x, -60.85, shoulder), (x, -39.79, shoulder), (x, -50.32, y), WINDOW)
        g.box(
            x + 3.1 * s - 0.72,
            -61.01,
            x + 3.1 * s + 0.72,
            -39.6,
            top - 0.06,
            top + 0.73,
            PALE,
            cap=LEAVES,
        )


def rivoli(g, h):
    """The north block has a folded vertical curtain facing rue de Rivoli."""
    plan = [
        (-33.71, -164.19),
        (-37.39, -161.6),
        (-36.4, -148.41),
        (-31.67, -148.92),
        (-30, -130.21),
        (-28.44, -130.35),
        (-28.42, -132.07),
        (-23.53, -132.81),
        (-22.68, -125.7),
        (-10.4, -126.5),
        (-9.4, -120.49),
        (31.6, -125.61),
        (31.7, -154.4),
        (28, -158.11),
    ]
    inner = [(-16.8, -150.0), (-15.3, -132.33), (13.5, -136.3), (13.5, -146.89)]
    cap = h["rivoli"] - 2.14
    g.slab(sh.Polygon(plan, [inner]), cap, ROOF)
    g.slab(sh.Polygon(inner), h["glass_court"], WINDOW)
    # Interior elevations. Keep the centre free down to the measured floor.
    for a, b in sides(inner):
        f, w = plane(b, a)
        g.wall(a, b, 6.17, cap, STEEL)
        glazing(g, f, 0, w, h["glass_court"] + 0.03, cap - 0.12, VERRE)
        for t in (17.04, 21.13, 25.24, 29.42, 33.54):
            g.beam(f(0, t, 0.066), f(w, t, 0.066), 0.364, GUIDE, MID, 0.289)
        for u in np.linspace(0.22, w - 0.22, int(w / 1.49)):
            g.beam(f(u, 13.63, 0.18), f(u, cap - 0.13, 0.18), 0.127, GUIDE, MID)
    for i, (a, b) in enumerate(sides(plan)):
        f, w = plane(a, b)
        g.wall(a, b, 6.17, cap, STONE)
        if i not in (0, 1, 11, 12, 13):
            for low in (9.17, 13.67, 18.16, 22.64, 27.12, 31.61):
                for p, q in pairwise(np.linspace(0, w, 1 + max(1, round(w / 3.5)))):
                    glazing(g, f, p + 0.36, q - 0.36, low, low + 3.46, WINDOW)
            continue
        n = 2 * max(2, round(w / 2.5))

        def curve(u):
            return (
                0.621
                + 0.313 * cos(tau * 5 * u / w)
                + 0.154 * sin(tau * 2 * u / w)
                + 0.103 * sin(tau * 9 * u / w)
            )

        for j, (p, q) in enumerate(pairwise(np.linspace(0, w, n + 1))):
            a, c = curve(p), curve(q)
            mat = MIRROR if j % 5 in (0, 1) else VERRE
            g.quad(
                f(p, 13.56, a),
                f(q, 13.56, c),
                f(q, cap + 0.32, c),
                f(p, cap + 0.32, a),
                mat,
                FAR,
                ((0, 0), (q - p, 0), (q - p, cap - 13.24), (0, cap - 13.24)),
            )
            g.beam(f(p, 13.55, a + 0.03), f(p, cap + 0.33, a + 0.03), 0.095, GUIDE, MID)
            for y in (13.58, 18.27, 22.97, 27.6, 32.13, cap + 0.32):
                g.beam(f(p, y, a + 0.024), f(q, y, c + 0.024), 0.08, GUIDE, MID)
            glazing(g, f, p, q, 8.48, 13.53, SMOKE)
            if not j % 2:
                g.beam(f(p, 8.42, 0.193), f(p, 13.73, 0.193), 0.236, STEEL, FAR)
        canopy(g, f, w, 13.74, 1.28)
        if i == 13:
            g.beam(f(w * 0.32, 15.46, 1.28), f(w * 0.68, 15.46, 1.28), 0.19, GUIDE, MID, 0.34)
            letters(g, f, "SAMARITAINE", w * 0.5, 15.53, 1.406, 0.268, DARK)
    g.box(-29.0, -159.74, 24.21, -152.22, cap - 0.12, h["rivoli"], GUIDE, cap=ZINC)
    g.box(17.39, -152.51, 27.72, -129.4, cap - 0.12, h["rivoli_terrace"], GUIDE, cap=ROOF)
    for j in range(7):
        x = 18.33 + j * 1.41
        g.beam(
            (x, -151.25, h["rivoli_terrace"]), (x, -130.33, h["rivoli_terrace"]), 0.29, STEEL, MID
        )


def samaritaine(g, h):
    seine(g, h)
    main_block(g, h)
    rivoli(g, h)
