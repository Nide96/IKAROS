"""Late Gothic stonework and timber joinery for the hôtel de Sens."""

from math import cos, pi, sin

import numpy as np
from paris_eustache import arc
from paris_halles_mesh import (
    CLOSE,
    FAR,
    IRON,
    LIME,
    MID,
    SHADE,
    STONE,
    TRIM,
    plane,
)
from paris_industrial import lathe
from paris_ordres import LEAD, SLATE
from paris_paroisses import course
from paris_quais import band

ASHLAR = (21, (214, 201, 178))
LIGHT = (21, (226, 214, 192))
CHISEL = (21, (161, 147, 125))
OAK = (0, (98, 51, 43))
RUBY = (0, (145, 52, 45))
OLD_RED = (0, (122, 43, 38))
GLASS = (34, (61, 72, 81), 4)
REVEAL = (0, (67, 60, 55))
SHINGLE = (4, (67, 76, 94))
PIPE = (43, (77, 74, 68))


def shifted(f, x, d):
    return lambda u, y, t=0: f(u + x, y, t + d)


def facade(g, a, b, cap=19.26, mat=ASHLAR, low=6.9):
    f, length = plane(a, b)
    band(g, f, 0, length, low, cap, mat, 0, FAR)
    return f, length


def cornice(g, f, length, cap, courses=()):
    course(g, f, -0.025, length + 0.025, cap - 0.24, 0.225, 0.21, STONE)
    course(g, f, -0.06, length + 0.06, cap - 0.07, 0.165, 0.31, LIGHT)
    course(g, f, -0.085, length + 0.085, cap + 0.044, 0.072, 0.325, LEAD, MID)
    for y in courses:
        course(g, f, 0, length, y, 0.126, 0.177, STONE, MID)
        band(g, f, 0, length, y - 0.135, y - 0.062, CHISEL, 0.043, CLOSE)


def window(g, f, x, b, t, w=0.74, cross=True, bars=False, wood=False):
    """Stone mullion and transom, red inner sash, narrow lead came or bars."""
    shade = RUBY if wood else ASHLAR
    a, c = x - w, x + w
    band(g, f, a - 0.123, c + 0.123, b - 0.11, t + 0.11, SHADE, 0.035, FAR)
    band(g, f, a - 0.06, c + 0.06, b - 0.054, t + 0.048, OAK, 0.065, FAR)
    band(g, f, a, c, b, t, GLASS, 0.086, FAR)
    for u in (a - 0.105, c + 0.105):
        g.beam(f(u, b - 0.11, 0.118), f(u, t + 0.11, 0.118), 0.116, shade, MID, 0.171)
    course(g, f, a - 0.193, c + 0.193, b - 0.105, 0.142, 0.252, shade, MID)
    course(g, f, a - 0.163, c + 0.163, t + 0.101, 0.161, 0.192, shade, MID)
    if cross:
        band(g, f, x - 0.071, x + 0.071, b, t, shade, 0.175, FAR)
        y = b + (t - b) * 0.665
        band(g, f, a, c, y - 0.065, y + 0.065, shade, 0.207, FAR)
        band(g, f, x - 0.119, x + 0.119, b, t, OLD_RED, 0.112, CLOSE)
        band(g, f, a, c, y - 0.112, y + 0.112, OLD_RED, 0.137, CLOSE)
    elif t - b > 1.47 and not bars:
        band(g, f, a, c, t - 0.59, t - 0.526, OAK, 0.146, MID)
    if bars:
        for i in np.linspace(a + 0.075, c - 0.075, max(2, round(w * 11))):
            band(g, f, i - 0.021, i + 0.021, b, t, IRON, 0.249, CLOSE)
        for y in (b + 0.19, t - 0.19):
            g.beam(f(a - 0.05, y, 0.267), f(c + 0.05, y, 0.267), 0.044, IRON, CLOSE)
    else:
        for y in np.arange(b + 0.325, t - 0.16, 0.325):
            band(g, f, a, c, y - 0.009, y + 0.009, PIPE, 0.103, TRIM)
        for s in (-0.52, 0.52):
            u = x + w * s
            band(g, f, u - 0.012, u + 0.012, b, t, PIPE, 0.101, TRIM)


def pin(g, f, x, b, height, mat=STONE, d=0.17):
    p, q, _ = f(x, b, d)
    lathe(
        g,
        p,
        q,
        [
            (b, 0.114),
            (b + 0.07, 0.159),
            (b + 0.164, 0.103),
            (b + 0.56 * height, 0.07),
            (b + 0.61 * height, 0.14),
            (b + height, 0.017),
        ],
        mat,
        MID,
        6,
        True,
    )
    y = b + 0.764 * height
    g.beam(f(x - 0.17, y, d), f(x + 0.17, y, d), 0.089, mat, CLOSE, 0.098, True)


def ogive(g, f, x, spring, r, lift, out, width, mat, reach=MID):
    """Two tangent curves meet at the crown rather than a semicircle."""
    for side in (-1, 1):
        chain = []
        for t in np.linspace(0, 1, 9):
            u = side * r * (1 - t * t * (1.37 - 0.37 * t))
            y = spring + lift * t * (1.21 - 0.21 * t)
            chain.append(f(x + u, y, out))
        g.strips(chain, width, mat, reach)


def gable(g, f, x, eave, r, crest):
    # A stone gable projects just above the two slopes. End hooks are
    # distinct from the finials on the traceried dormers.
    a, b, c = (
        f(x - r, eave - 0.15, 0.166),
        f(x + r, eave - 0.15, 0.166),
        f(x, crest, 0.166),
    )
    g.tri(a, b, c, ASHLAR, FAR)
    for side in (-1, 1):
        u = x + r * side
        g.beam(f(u, eave, 0.196), f(x, crest, 0.196), 0.192, STONE, FAR, 0.281, True)
        for t in (0.26, 0.57, 0.84):
            p = x + (u - x) * t
            y = crest + (eave - crest) * t
            g.beam(
                f(p, y, 0.232),
                f(p + 0.135 * side, y + 0.18, 0.245),
                0.142,
                CHISEL,
                CLOSE,
                0.17,
                True,
            )
    pin(g, f, x, crest - 0.17, 0.7, STONE, 0.20)


def dormer(g, f, x, eave, kind="wood", w=0.87):
    """Slate cheeks merging into the pitch, timber or carved stone front."""
    ornate = kind == "stone"
    simple = kind == "small"
    b = eave + (0.28 if ornate else 0.46)
    t = b + (2.52 if ornate else 1.47 if simple else 2.12)
    high = t + (0.92 if simple else 1.35)
    d = 0.18 if ornate else -0.044
    front = shifted(f, x, d)
    r = w + 0.142
    mat = STONE if ornate else RUBY
    # Closed cheeks extend into the parent slope, also at the hip corners.
    for sign in (-1, 1):
        a = sign * r
        g.quad(
            front(a, b - 0.23),
            front(a, t + 0.07),
            front(a, t + 0.07, -2.62),
            front(a, b - 0.23, -0.33),
            SHINGLE,
        )
        g.quad(
            front(a * 1.14, t, -0.03),
            front(0, high + 0.11),
            front(0, high + 0.11, -3.15),
            front(a * 1.14, t, -2.62),
            SLATE,
        )
        g.beam(
            front(a * 1.06, t, 0.082),
            front(0, high + 0.08, 0.082),
            0.152,
            mat,
            FAR,
            0.14,
            True,
        )
    band(g, front, -r, r, b - 0.19, t + 0.08, mat, 0.006, FAR)
    g.tri(
        front(-r, t + 0.08, 0.006),
        front(r, t + 0.08, 0.006),
        front(0, high + 0.07, 0.006),
        mat,
        FAR,
    )
    window(g, front, 0, b + 0.088, t - 0.09, w - 0.107, not simple, False, not ornate)
    g.tri(
        front(-r * 0.76, t + 0.139, 0.07),
        front(r * 0.76, t + 0.139, 0.07),
        front(0, high - 0.16, 0.07),
        CHISEL if ornate else OAK,
        MID,
    )
    for s in (-1, 1):
        g.beam(
            front(0, t + 0.2, 0.101),
            front(s * r * 0.46, t + 0.47, 0.101),
            0.05,
            mat,
            CLOSE,
        )
    g.beam(
        front(0, t + 0.08, 0.103), front(0, high - 0.079, 0.103), 0.096, mat, MID, 0.09
    )
    if ornate:
        for s in (-1, 1):
            g.beam(
                front(s * r, eave - 0.295, 0.19),
                front(s * r, high - 0.46, 0.19),
                0.183,
                LIME,
                MID,
                0.17,
                True,
            )
            pin(g, front, s * r, high - 0.51, 1.08, LIME)
        pin(g, front, 0, high - 0.07, 0.88, LIME)
        ogive(
            g,
            front,
            0,
            t + 0.09,
            r * 0.89,
            high - t - 0.136,
            0.194,
            0.112,
            LIGHT,
            CLOSE,
        )
        for j in range(5):
            arc(
                g,
                front,
                -0.74 + 0.37 * j,
                b - 0.143,
                0.107,
                0.041,
                0.134,
                LIME,
                CLOSE,
                8,
                full=True,
            )
    else:
        course(g, front, -r - 0.12, r + 0.12, b - 0.183, 0.132, 0.317, LEAD, FAR)


def door(g, f, x, b, r, spring, lift, large=False):
    band(g, f, x - r, x + r, b, spring, OLD_RED, 0.069, FAR)
    for a, c in zip(np.linspace(0, pi, 13)[:-1], np.linspace(0, pi, 13)[1:]):
        g.tri(
            f(x, spring, 0.069),
            f(x + r * cos(a), spring + lift * sin(a), 0.069),
            f(x + r * cos(c), spring + lift * sin(c), 0.069),
            OLD_RED,
            FAR,
        )
    for s in (-1, 1):
        u = x + s * (r + 0.096)
        g.beam(f(u, b, 0.117), f(u, spring, 0.117), 0.20, ASHLAR, MID, 0.196)
    arc(g, f, x, spring, r, 0.21, 0.211, LIME, FAR, 12, rise=lift)
    arc(g, f, x, spring, r + 0.24, 0.078, 0.147, CHISEL, CLOSE, 12, rise=lift + 0.24)
    for u in np.linspace(x - r + 0.071, x + r - 0.071, round(16 * r)):
        band(g, f, u - 0.011, u + 0.011, b, spring, OAK, 0.091, CLOSE)
    band(g, f, x - 0.043, x + 0.043, b, spring, RUBY, 0.111, MID)
    if large:
        for sign in (-1, 1):
            for i in (0.26, 0.71):
                u = x + sign * r * i
                band(
                    g,
                    f,
                    u - r * 0.172,
                    u + r * 0.172,
                    b + 0.95,
                    spring - 0.08,
                    GLASS,
                    0.126,
                    MID,
                )
                band(
                    g,
                    f,
                    u - 0.017,
                    u + 0.017,
                    b + 0.95,
                    spring - 0.08,
                    RUBY,
                    0.154,
                    CLOSE,
                )
    course(g, f, x - r - 0.21, x + r + 0.21, b, 0.147, 0.31, STONE, MID)


def turret(g, x, z, r, top, seat, angle=0):
    """Corbelled circular watch turret with a swept slate skirt."""
    cap = top - 4.38
    lathe(
        g,
        x,
        z,
        [
            (seat, 0.04),
            (seat + 0.45, r * 0.36),
            (seat + 0.52, r * 0.47),
            (seat + 0.65, r * 0.43),
            (seat + 0.97, r * 0.68),
            (seat + 1.01, r * 0.79),
            (seat + 1.15, r * 0.74),
            (seat + 1.51, r * 0.97),
            (seat + 1.66, r),
        ],
        STONE,
        FAR,
        16,
    )
    lathe(g, x, z, [(seat + 1.66, r), (cap, r)], ASHLAR, FAR, 16)
    for y in (seat + 1.68, cap - 1.42, cap - 0.12):
        lathe(
            g,
            x,
            z,
            [
                (y - 0.12, r - 0.025),
                (y - 0.04, r + 0.101),
                (y + 0.06, r + 0.116),
                (y + 0.11, r),
            ],
            LIME,
            MID,
            16,
        )
    lathe(
        g,
        x,
        z,
        [
            (cap - 0.035, r + 0.17),
            (cap + 0.17, r + 0.13),
            (cap + 0.72, r * 0.782),
            (top - 0.38, 0.121),
            (top, 0.016),
        ],
        SHINGLE,
        FAR,
        20,
        True,
    )
    g.post((x, z), 0.034, top - 0.24, top + 0.32, LEAD, MID, 6)
    for a in np.arange(6) * pi / 3 + angle:
        centre = np.array([x, z]) + r * np.array([cos(a), sin(a)])
        tang = 0.5 * np.array([sin(a), -cos(a)])
        f, _ = plane(centre - tang, centre + tang)
        window(g, f, 0.5, seat + 2.03, min(cap - 1.67, seat + 3.19), 0.222, False)
