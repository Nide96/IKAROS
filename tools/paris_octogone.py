"""Place Vendôme. Finish the standing column and align the eight street fronts."""

from math import cos, sin, pi
from paris_statues import bulb, frame, head
from paris_industrial import pipe
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, LIME, plane
from paris_quais import band
from paris_eustache import arc
from paris_ordres import tympanum, PANE, RIB, LEAD
from paris_paroisses import course, offset
from paris_portes import wreath

BRONZE = (44, (76, 104, 93))
BRIGHT = (44, (106, 131, 112))
DEEP = (43, (51, 72, 65))
GOLD = (43, (174, 145, 85))
RAIL = (43, (54, 60, 58))


def procession(g):
    # Follow the same pitch and taper as paris_vendome.column. Reserve
    # a gap above and below each scene so the winding edge stays legible.
    for j in range(21 * 23):
        ratio = (j + 0.37) / (22 * 23)
        a = 44 * pi * ratio
        r = 1.923 - 0.28 * ratio
        y = 14.97 + ratio * 24.99
        c, s = cos(a), sin(a)

        def p(u, v, h):
            return ((r + v) * c + u * s, (r + v) * s - u * c, y + h)

        if (j + j // 23) % 13 in (3, 4):
            # A horse and its rider follow the spiral in profile.
            if (j + j // 23) % 13 == 4:
                continue

            def limb(a, b, c, mat=BRONZE):
                g.strips([p(*a), p(*b), p(*c)], 0.049, mat, CLOSE)

            for dx in (-0.289, 0.264):
                limb((dx, 0.033, 0.523), (dx + 0.094, 0.04, 0.329), (dx - 0.073, 0.03, 0.203))
                limb(
                    (dx + 0.097, 0.041, 0.543),
                    (dx + 0.142, 0.046, 0.387),
                    (dx + 0.182, 0.018, 0.235),
                )
            g.quad(
                p(-0.35, 0.032, 0.448),
                p(0.351, 0.031, 0.431),
                p(0.343, 0.035, 0.614),
                p(-0.35, 0.035, 0.653),
                BRIGHT,
                CLOSE,
            )
            g.quad(
                p(-0.399, 0.043, 0.464),
                p(-0.507, 0.04, 0.746),
                p(-0.389, 0.05, 0.79),
                p(-0.213, 0.054, 0.559),
                BRIGHT,
                CLOSE,
            )
            limb((-0.359, 0.05, 0.776), (-0.496, 0.047, 0.75), (-0.591, 0.032, 0.668), BRIGHT)
            limb((0.323, 0.04, 0.589), (0.468, 0.029, 0.525), (0.47, 0.027, 0.342), DEEP)
            bulb(g, p, (0, 0.043, 0.866), (0.07, 0.059, 0.084), BRIGHT, CLOSE, 5, 3)
            g.tri(
                p(-0.091, 0.021, 0.611),
                p(0.134, 0.049, 0.603),
                p(0.036, 0.073, 0.856),
                BRONZE,
                CLOSE,
            )
            limb((-0.018, 0.073, 0.727), (-0.179, 0.073, 0.661), (-0.302, 0.069, 0.713))
            continue
        if (j + j // 23) % 11 in (6,):
            # Wheel and inclined barrel.
            g.strips(
                [
                    p(0.169 * cos(k * pi / 4), 0.065, 0.391 + 0.169 * sin(k * pi / 4))
                    for k in range(9)
                ],
                0.041,
                BRIGHT,
                CLOSE,
            )
            g.beam(p(-0.229, 0.045, 0.477), p(0.216, 0.048, 0.647), 0.094, BRONZE, CLOSE)
            continue
        eye = 0.844 + 0.081 * sin(j * 1.72)
        v = 0.049 + 0.016 * cos(j * 2.568)
        # Low polygon silhouettes attached to the shaft, visible only up close.
        g.quad(
            p(-0.113, 0.011, 0.451),
            p(0.125, 0.011, 0.454),
            p(0.084, v, eye - 0.091),
            p(-0.092, v, eye - 0.104),
            BRIGHT,
            CLOSE,
        )
        g.quad(
            p(-0.069, v, eye - 0.099),
            p(0.071, v, eye - 0.097),
            p(0.053, v, eye + 0.051),
            p(-0.065, v, eye + 0.079),
            BRONZE,
            CLOSE,
        )
        for k in (-1, 1):
            t = 0.123 + 0.049 * cos(j * 2.4)
            g.quad(
                p(k * t - 0.036, 0.018, 0.213),
                p(k * t + 0.036, 0.018, 0.213),
                p(k * 0.071 + 0.04, 0.033, 0.489),
                p(k * 0.071 - 0.04, 0.033, 0.492),
                BRONZE,
                CLOSE,
            )
            g.tri(
                p(k * 0.099, 0.009, eye - 0.09),
                p(k * 0.193, v, 0.594 + k * 0.086),
                p(0, v + 0.02, 0.616),
                BRIGHT,
                CLOSE,
            )
        bulb(g, p, (0, v + 0.032, eye - 0.017), (0.066, 0.043, 0.076), BRIGHT, CLOSE, 5, 3)
        if j % 3:
            g.beam(p(0.065, 0.077, 0.367), p(-0.146, 0.089, eye + 0.105), 0.035, DEEP, CLOSE)
        if j % 4 == 0:
            g.beam(p(0.193, 0.024, 0.32), p(0.17, 0.032, 1.161), 0.033, DEEP, CLOSE)
            g.tri(
                p(0.181, 0.032, 1.171),
                p(-0.198, 0.011, 1.063),
                p(0.169, 0.048, 0.937),
                BRIGHT,
                CLOSE,
            )


def base(g):
    for j in range(4):
        a = j * pi * 0.5
        p = frame(a, (0, 0, 0))
        f = lambda u, y, d=0: p(u, 2.81 + d, y)
        for s in (-1, 1):
            x = s * 2.04
            for k in (-1, 0, 1):
                g.beam(
                    f(x - 0.47 * s + 0.18 * k, 8.35, 0.098),
                    f(x + 0.409 * s + 0.197 * k, 12.41, 0.112),
                    0.079,
                    BRONZE,
                    MID,
                )
                g.tri(
                    f(x + 0.42 * s + 0.198 * k, 12.42, 0.114),
                    f(x - 0.57 * s, 12.062, 0.193),
                    f(x + 0.33 * s, 11.793, 0.168),
                    BRIGHT,
                    MID,
                )
            bulb(g, p, (x, 2.978, 9.731), (0.481, 0.123, 0.731), BRONZE, MID, 9, 5)
            bulb(g, p, (x, 3.073, 9.731), (0.291, 0.112, 0.438), BRIGHT, CLOSE, 7, 5)
            for i in range(7):
                t = i * pi / 3.5
                bulb(
                    g,
                    p,
                    (x + 0.413 * cos(t), 3.073, 9.731 + 0.557 * sin(t)),
                    (0.049, 0.051, 0.056),
                    BRIGHT,
                    CLOSE,
                    5,
                    3,
                )
            g.strips(
                [
                    f(s * (0.19 + i * 0.142), 12.331 - 0.553 * sin(pi * i / 16), 0.198)
                    for i in range(17)
                ],
                0.133,
                BRIGHT,
                MID,
            )
        if j == 2:
            band(g, f, -0.718, 0.718, 8.27, 10.43, DEEP, 0.181, FAR)
            for y in (8.57, 9.51, 10.34):
                g.beam(f(-0.674, y, 0.24), f(0.674, y, 0.24), 0.108, BRONZE, MID)
            for s in (-1, 1):
                g.beam(f(0.614 * s, 8.28, 0.217), f(0.614 * s, 10.414, 0.217), 0.107, BRIGHT, MID)
        for k in range(7):
            x = (k - 3) * 0.769
            g.beam(f(x, 12.94, 0.317), f(x, 12.94, 0.467), 0.132, BRONZE, CLOSE, 0.131, True)


def emperor(g):
    # Retain the existing bronze core, sceptre and surveyed crest at 50.31.
    p = frame()
    head(g, p, 0, 0.117, 49.826, 0.341, BRIGHT, DEEP, MID)
    for s in (-1, 1):
        for i in range(5):
            a = s * (0.345 + i * 0.229)
            bulb(
                g,
                p,
                (0.317 * sin(a), 0.291 * cos(a), 50.102 - 0.114 * cos(a)),
                (0.108, 0.076, 0.087),
                BRONZE,
                CLOSE,
                6,
                3,
            )
        pipe(
            g,
            [
                (0.507 * s, 0.032, 49.044),
                (0.664 * s, 0.13, 48.6),
                (0.847, 0.144, 48.993) if s > 0 else (-0.556, 0.481, 48.275),
            ],
            [0.176, 0.154, 0.118],
            BRONZE,
            FAR,
            8,
            True,
        )
        for i in range(5):
            a = s * (0.41 + i * 0.52)
            g.strips(
                [
                    (0.403 * sin(a), 0.351 * cos(a), 48.57),
                    (0.449 * sin(a + 0.187), 0.388 * cos(a + 0.187), 47.64),
                    (0.517 * sin(a + 0.316), 0.434 * cos(a + 0.316), 46.469),
                ],
                0.082,
                BRIGHT,
                MID,
            )
        g.beam((0.463 * s, 0.28, 49.1), (-0.289 * s, 0.441, 48.116), 0.141, BRIGHT, MID)
    g.beam((-0.586, 0.411, 46.413), (-0.586, 0.411, 49.737), 0.091, BRIGHT, FAR)


def bays(g, a, b, n, top, level, pediment=False):
    f, w = plane(a, b)
    e = 24.39
    # The solid behind the street front and its varied rooflines are kept.
    band(g, f, 0, w, level - 1.42, e, STONE, 0.061, FAR)
    g.quad(
        f(0, e, 0.061), f(w, e, 0.061), f(w, e + 0.031, -3.45), f(0, e + 0.031, -3.45), LEAD, FAR
    )
    for u in (0, w):
        g.quad(
            f(u, level - 1.42, 0.061),
            f(u, e, 0.061),
            f(u, e, -3.42),
            f(u, level - 1.42, -3.42),
            WARM,
            FAR,
        )
    for y, h, d in (
        (level + 0.18, 0.46, 0.31),
        (12.51, 0.252, 0.414),
        (13.17, 0.77, 0.312),
        (22.92, 0.337, 0.44),
        (23.624, 0.678, 0.672),
        (24.223, 0.341, 0.78),
    ):
        course(g, f, 0, w, y, h, d)
    for i in range(n):
        bay = w / n
        x = (i + 0.5) * bay
        r = bay * 0.343
        band(g, f, x - r, x + r, level - 0.12, 10.272, PANE, 0.184, FAR)
        for j in range(10):
            ang = j * pi / 10
            a1 = ang + pi / 10
            g.tri(
                f(x, 10.244, 0.185),
                f(x + r * cos(ang), 10.272 + r * sin(ang), 0.185),
                f(x + r * cos(a1), 10.272 + r * sin(a1), 0.185),
                PANE,
                FAR,
            )
        arc(g, f, x, 10.27, r, 0.206, 0.265, LIME, MID, n=10)
        g.beam(f(x, level, 0.211), f(x, 10.3 + r, 0.211), 0.092, RAIL, MID)
        for y, h in ((13.764, 3.73), (19.112, 2.56)):
            band(g, f, x - 0.82, x + 0.82, y, y + h, PANE, 0.131, FAR)
            for s in (-1, 1):
                band(
                    g,
                    f,
                    x + s * 0.904 - 0.066,
                    x + s * 0.904 + 0.066,
                    y - 0.11,
                    y + h + 0.12,
                    LIME,
                    0.246,
                    MID,
                )
            g.beam(f(x, y, 0.19), f(x, y + h, 0.19), 0.089, RIB, CLOSE)
            g.beam(
                f(x - 0.84, y + 0.73 * h, 0.191),
                f(x + 0.84, y + 0.73 * h, 0.191),
                0.087,
                RIB,
                CLOSE,
            )
            course(g, f, x - 1.0, x + 1.0, y + h + 0.19, 0.178, 0.362, LIME, MID)
            if y < 15:
                course(g, f, x - 1.15, x + 1.15, y - 0.047, 0.221, 0.7, LIME, MID)
                g.beam(f(x - 1.0, y + 0.94, 0.561), f(x + 1.0, y + 0.94, 0.561), 0.072, RAIL, MID)
                for k in range(-4, 5):
                    u = x + k * 0.237
                    g.beam(f(u, y + 0.08, 0.573), f(u, y + 0.957, 0.573), 0.055, RAIL, CLOSE)
        for u in (x - 0.5 * bay,):
            course(g, f, u - 0.411, u + 0.401, 22.605, 0.406, 0.519, WARM, MID)
            g.beam(f(u, 13.512, 0.243), f(u, 22.48, 0.243), 0.311, LIME, FAR, 0.575)
        if not (pediment and abs(x - w * 0.5) < 6.31):
            d = -1.24
            eave = offset(f, x, d)
            g.quad(
                eave(-0.988, 24.3),
                eave(0.988, 24.3),
                eave(0.745, 27.23),
                eave(-0.745, 27.23),
                LIME,
                FAR,
            )
            for sign in (-1, 1):
                g.quad(
                    eave(0.988 * sign, 24.3),
                    eave(0.745 * sign, 27.23),
                    eave(0.71 * sign, 27.23, -3.22),
                    eave(0.95 * sign, 24.3, -3.22),
                    LEAD,
                    MID,
                )
            g.quad(
                eave(-0.759, 27.218),
                eave(0.759, 27.218),
                eave(0.759, 27.31, -3.22),
                eave(-0.759, 27.31, -3.22),
                LEAD,
                MID,
            )
            band(g, eave, -0.524, 0.524, 24.68, 26.629, PANE, 0.091, FAR)
            arc(g, eave, 0, 26.589, 0.599, 0.127, 0.148, LIME, MID, n=9, rise=0.434)
    if pediment:
        tympanum(g, offset(f, w * 0.5), 24.27, min(7.7, w * 0.48), min(3.43, top - 25), 0.707)
        wreath(g, f, w * 0.5, 25.531, 0.639, 0.827)


def vendome(g, h, site):
    procession(g)
    base(g)
    emperor(g)
    # An octagon with carriageway openings in the north and south.
    for start, end, count, key, portico in [
        ((-60.07, -54.39), (-46.17, -68.514), 5, "opera", True),
        ((-46.17, -68.514), (-11.89, -68.514), 9, "opera", False),
        ((13.18, -68.514), (48.83, -68.514), 9, "opera", False),
        ((48.83, -68.514), (60.7, -55.47), 5, "opera", True),
        ((60.7, -55.47), (60.7, 55.026), 29, "east", True),
        ((60.7, 55.026), (47.86, 67.816), 5, "south", True),
        ((47.86, 67.816), (12.49, 67.816), 9, "south", False),
        ((-12.31, 67.816), (-47.43, 67.816), 9, "south", False),
        ((-47.43, 67.816), (-60.07, 54.64), 5, "south", True),
        ((-60.07, 54.64), (-60.07, -54.39), 29, "ritz", True),
    ]:
        bays(g, start, end, count, h["roof_" + key], h["street"], portico)
