"""Rue du Figuier. The street arch, court arch and the paired side loggia."""

from itertools import pairwise
from math import cos, pi, sin, sqrt

import numpy as np
import shapely as sh
from paris_eustache import arc
from paris_halles_mesh import (
    CLOSE,
    FAR,
    IRON,
    LIME,
    MID,
    STONE,
    TRIM,
    WARM,
    plane,
)
from paris_montmartre import lettering
from paris_ordres import LEAD, SOFFIT
from paris_paroisses import course
from paris_quais import band
from paris_sens_detail import (
    ASHLAR,
    CHISEL,
    LIGHT,
    cornice,
    door,
    dormer,
    facade,
    gable,
    ogive,
    shifted,
    turret,
    window,
)
from paris_statues import bulb

BOARD = (0, (34, 52, 84))
INK = (0, (232, 233, 218))
GRILLE = (32, (53, 53, 54))
EAVE = 19.32


def curve(f, x, r, spring, lift):
    return [f(x - r * cos(a), spring + lift * sin(a)) for a in np.linspace(0, pi, 17)]


def spandrel(g, chain, cap):
    for a, b in pairwise(chain):
        g.quad(a, b, (*b[:2], cap), (*a[:2], cap), ASHLAR, FAR)


def passage(g, front, back, bottom):
    """Match corresponding points of two asymmetric arches by ruled surfaces."""
    for a, b in pairwise(range(len(front))):
        g.quad(front[a], front[b], back[b], back[a], SOFFIT, FAR)
    for i in [0, -1]:
        a, b = front[i], back[i]
        g.quad((*a[:2], bottom), (*b[:2], bottom), b, a, WARM, FAR)


def grille(g, f, x, b, r, spring, lift, depth=0):
    for t in np.linspace(-r, r, round(r * 11) + 1):
        y = spring + lift * sqrt(max(0, 1 - (t / r) ** 2))
        g.beam(f(x + t, b, depth), f(x + t, y, depth), 0.042, GRILLE, FAR, 0.045)
    for t in (b + 0.18, spring - 0.24):
        g.beam(f(x - r, t, depth), f(x + r, t, depth), 0.075, IRON, MID, 0.103)
    for u in np.arange(x - r + 0.093, x + r - 0.093, 0.181):
        for d in (-1, 1):
            g.beam(
                f(u - 0.09, spring - 0.54, d * 0.009 + depth),
                f(u + 0.09, spring - 0.54 + d * 0.30, d * 0.009 + depth),
                0.021,
                GRILLE,
                TRIM,
            )


def jamb(g, f, x, b, r, spring, head, heavy):
    for i in (-1, 1):
        for u, w, d, mat in (
            (0.058, 0.132, 0.095, WARM),
            (0.216, 0.176, 0.178, LIGHT),
            (0.347, 0.079, 0.153, STONE),
        ):
            a = x + i * (r + u)
            g.beam(f(a, b, d), f(a, spring, d), w, mat, MID, w + 0.094)
        a = x + i * (r + 0.18)
        for t, width, depth in (
            (b + 0.21, 0.49, 0.39),
            (b + 0.502, 0.21, 0.33),
            (spring - 0.11, 0.128, 0.31),
        ):
            course(
                g,
                f,
                a - 0.213,
                a + 0.213,
                t,
                width,
                depth,
                LIME if t > b + 0.42 else CHISEL,
                MID,
            )
        if heavy:
            for j in range(1, 10):
                y = spring - 0.42 * j
                band(
                    g,
                    f,
                    a - 0.125,
                    a + 0.125,
                    y - 0.012,
                    y + 0.012,
                    CHISEL,
                    0.329,
                    CLOSE,
                )
    for w, lift, thick, d, mat in (
        (0.018, head, 0.133, 0.182, WARM),
        (0.193, head + 0.215, 0.154, 0.289, LIME),
        (0.389, head + 0.361, 0.071, 0.213, STONE),
    ):
        ogive(g, f, x, spring, r + w, lift, d, thick, mat)
    arc(
        g,
        f,
        x,
        spring - 0.115,
        r,
        0.128,
        0.181,
        WARM,
        MID,
        16,
        rise=0.797 if heavy else 0.476,
    )


def vestibule(g, street, court):
    # The outer gate and courtyard mouth differ by 2.05 m in Z. A straight
    # cut normal to the street wall would run into the south range.
    face = curve(street, 8.2, 1.73, 11.86, 0.814)
    rear = curve(court, 5.095, 2.185, 11.67, 1.37)[::-1]
    spandrel(g, face, EAVE)
    spandrel(g, rear, EAVE)
    passage(g, face, rear, 6.9)
    for t in (0.034, 0.476, 0.948):
        chain = []
        for a, b in zip(face, rear):
            p = np.array(a) * (1 - t) + np.array(b) * t
            chain.append((*p[:2], p[2] - 0.037))
        g.strips(chain, 0.137, STONE, MID)
        for p in (chain[0], chain[-1]):
            g.beam((*p[:2], 7.1), p, 0.164, STONE, MID, 0.15)
    for i in (0, -1):
        a, b = np.array(face[i]), np.array(rear[i])
        for y, r in ((8.05, 0.20), (11.64, 0.144)):
            g.beam((*a[:2], y), (*b[:2], y), r, STONE, MID, 0.124)
        # Iron gate leaves in open position against the reveals.
        f, length = plane(a[:2], b[:2])
        d = 0.088 if i == 0 else -0.088
        for x in np.linspace(0.21, 1.87, 12):
            g.beam(f(x, 7.81, d), f(x, 11.83, d), 0.043, GRILLE, MID)
        for y in (8, 8.51, 10.88, 11.76):
            g.beam(f(0.18, y, d), f(1.91, y, d), 0.061, GRILLE, MID, 0.076)
        for x in (0.20, 1.88):
            g.beam(f(x, 7.82, d), f(x, 11.83, d), 0.104, GRILLE, MID, 0.103)
        for t in (0.44, 0.79):
            x = length * t
            g.beam(f(x, 10.57, d), f(x, 11.17, d), 0.186, IRON, CLOSE, 0.196)
            g.beam(
                f(x, 10.64, d),
                f(x, 11.09, d),
                0.206,
                (0, (220, 196, 146)),
                CLOSE,
                0.208,
            )
    arc(g, court, 5.095, 11.67, 2.19, 0.222, 0.222, LIGHT, FAR, 16, rise=1.383)
    arc(g, court, 5.095, 11.67, 2.472, 0.083, 0.176, CHISEL, MID, 16, rise=1.69)
    for u in (2.807, 7.383):
        g.beam(court(u, 7.45, 0.08), court(u, 11.79, 0.08), 0.196, LIME, FAR, 0.26)
        course(g, court, u - 0.225, u + 0.225, 11.68, 0.176, 0.318, STONE)


def plaque(g, f, x, y, lines):
    band(g, f, x - 0.384, x + 0.384, y - 0.073, y + 0.456, LIGHT, 0.081, MID)
    band(g, f, x - 0.343, x + 0.343, y - 0.044, y + 0.424, BOARD, 0.106, MID)
    for i, line in enumerate(lines):
        lettering(g, shifted(f, x, 0), line, y + 0.218 - 0.185 * i, 0.019, 0.119, INK)


def gatehouse(g, h):
    w = h.outline
    front, n = plane(w[33], w[29])
    inner, m = plane(w[24], w[23])
    # Both ends are cut through the masonry, with no rectangular proxy.
    for a, c in ((0, 6.47), (9.93, 11.122), (12.758, n)):
        band(g, front, a, c, 6.9, EAVE, ASHLAR, 0, FAR)
    for a, c in ((0, 2.91), (7.28, m)):
        band(g, inner, a, c, 6.9, EAVE, ASHLAR, 0, FAR)
    vestibule(g, front, inner)
    # Smaller pedestrian gate retains its grille.
    side = curve(front, 11.94, 0.818, 10.494, 0.541)
    back = curve(shifted(front, 0, -0.59), 11.94, 0.818, 10.494, 0.541)
    spandrel(g, side, EAVE)
    passage(g, side, back, 6.9)
    grille(g, front, 11.94, 7.648, 0.818, 10.494, 0.541, -0.268)
    jamb(g, front, 8.2, 7.644, 1.73, 11.86, 4.236, True)
    jamb(g, front, 11.94, 7.644, 0.818, 10.494, 2.649, False)
    arc(g, front, 8.2, 11.86, 1.739, 0.151, 0.22, LIGHT, FAR, 16, rise=0.835)
    arc(g, front, 11.94, 10.494, 0.824, 0.132, 0.146, LIGHT, MID, 14, rise=0.546)
    for a, c, y in (
        (0, 2.35, 10.96),
        (2.35, 5.78, 11.33),
        (3.1, 7.19, 15.92),
        (9.15, 10.42, 15.92),
        (10.42, 13.66, 13.86),
        (13.1, n, 11.3),
    ):
        course(g, front, a, c, y, 0.123, 0.193, STONE)
    for a, c in ((0, 0.91), (6.88, n)):
        course(g, front, a, c, EAVE - 0.174, 0.186, 0.21, STONE)
        course(g, front, a, c, EAVE - 0.025, 0.119, 0.306, LEAD)
    for u in (1.72, 2.24, 2.76):
        band(g, front, u - 0.202, u + 0.202, 11.59, 12.79, CHISEL, 0.048, MID)
        arc(g, front, u, 12.79, 0.20, 0.08, 0.113, STONE, CLOSE, 9)
    for u, b, t, r in (
        (4.113, 12.36, 14.817, 0.428),
        (4.113, 16.35, 18.55, 0.427),
        (5.62, 16.24, 16.86, 0.192),
        (10.596, 14.885, 17.92, 0.427),
    ):
        window(g, front, u, b, t, r, False)
    plaque(g, front, 1.14, 10.02, ["RUE DU", "FIGUIER"])
    plaque(g, front, 13.52, 10.03, ["HOTEL DE", "SENS"])
    # The dark ball and date are visible in the street gable.
    gable(g, front, 4.10, EAVE, 3.126, h.top["gable_se"])
    bulb(
        g,
        lambda u, d, y: front(u, y, d),
        (4.52, 0.194, 20.44),
        (0.064, 0.066, 0.067),
        GRILLE,
        CLOSE,
    )
    lettering(g, shifted(front, 4.52, 0), "1830", 20.16, 0.192, 0.019, CHISEL)
    dormer(g, front, 10.43, EAVE, "stone", 0.828)
    cornice(g, inner, m, EAVE)
    course(g, inner, 0.01, m - 0.02, 13.55, 0.171, 0.221, STONE)
    window(g, inner, 5.092, 14.27, 17.76, 0.858)
    dormer(g, inner, 5.10, EAVE, "stone", 0.89)
    dormer(g, inner, 1.487, EAVE, "small", 0.561)
    for key, r, seat in (("turret_e", 1.513, 13.22), ("turret_se", 1.66, 13.1)):
        x, z, top, *_ = h.data["peaks"][key]
        turret(g, x, z, r, top, seat)


def loggia(g, h):
    # Paired arcade on the two angled court fronts. Its rear wall and
    # central pier are physical, with an open walk behind the arches.
    w = h.outline
    edges = [
        (w[25], w[24], (13.762, 0.255), (18.093, 4.144)),
        (w[26], w[25], (12.607, -2.61), (13.762, 0.255)),
    ]
    for j, (a, b, c, d) in enumerate(edges):
        f, n = plane(a, b)
        rear, m = plane(c, d)
        width = [1.824, 1.287][j]
        x = [2.6, 2.34][j]
        head = curve(f, x, width, 10.31, 1.112)
        lining = curve(rear, m * 0.5, m * 0.46, 10.31, 1.112)
        spandrel(g, head, EAVE)
        passage(g, head, lining, 6.9)
        for u, v in ((0, x - width), (x + width, n)):
            band(g, f, u, v, 6.9, EAVE, ASHLAR, 0, FAR)
        arc(g, f, x, 10.31, width, 0.189, 0.199, LIGHT, FAR, 16, rise=1.12)
        arc(g, f, x, 10.31, width + 0.259, 0.071, 0.159, STONE, MID, 16, rise=1.36)
        for u in (x - width - 0.16, x + width + 0.16):
            course(g, f, u - 0.286, u + 0.286, 10.29, 0.194, 0.247, LIGHT)
            course(g, f, u - 0.33, u + 0.33, 7.984, 0.283, 0.259, WARM)
        band(g, rear, 0, m, 6.9, 12.1, SOFFIT, 0, FAR)
        door(g, rear, m * 0.48, 7.882, 0.669, 10.065, 0.169)
        window(g, f, x, 13.08, 15.96, 0.821)
        window(g, f, x, 16.945, 18.29, 0.384, False)
        cornice(g, f, n, EAVE, (12.516, 16.45))
        if not j:
            gable(g, f, x, EAVE, 2.835, h.top["gable_e"])
            for s in (-1, 1):
                window(
                    g, shifted(f, 0, 0.181), x + 0.493 * s, 20.43, 21.69, 0.211, False
                )
        for end, reach in [(0, 0), (n, m)]:
            if j == 0 and end == 0 or j == 1 and end == n:
                continue
            g.wall(f(end, 0)[:2], rear(reach, 0)[:2], 6.9, 12.13, ASHLAR)
    g.slab(
        sh.Polygon([w[24], w[25], w[26], edges[1][2], edges[0][2], edges[0][3]]),
        11.65,
        SOFFIT,
        underside=True,
    )


def screen(g, h):
    a, b = h.ways["w55541117"]
    f, n = plane(a, b)
    back = shifted(f, 0, -0.454)
    cap = h.top["screen"] + 0.093
    positions = np.linspace(2.05, n - 2.05, 4)
    left = 0
    for x in positions:
        r = 1.034
        for view in (f, back):
            band(g, view, left, x - r, 7.1, cap, ASHLAR, 0, FAR)
            band(g, view, x - r, x + r, 7.1, 8.93, ASHLAR, 0, FAR)
            spandrel(g, curve(view, x, r, 11.23, 1.09), cap)
            arc(g, view, x, 11.23, r, 0.194, 0.056, LIGHT, MID, 16, rise=1.096)
        passage(g, curve(f, x, r, 11.23, 1.09), curve(back, x, r, 11.23, 1.09), 8.928)
        g.beam(
            f(x - r, 8.925, -0.22),
            f(x + r, 8.925, -0.22),
            0.636,
            WARM,
            FAR,
            0.211,
            True,
        )
        grille(g, f, x, 8.925, r, 11.23, 1.09, -0.176)
        left = x + r
    for view in (f, back):
        band(g, view, left, n, 7.1, cap, ASHLAR, 0, FAR)
        course(g, view, 0, n, 8.755, 0.106, 0.114, STONE)
    g.beam(f(0, cap, -0.224), f(n, cap, -0.224), 0.633, LEAD, FAR, 0.095, True)


def porch(g, h):
    gatehouse(g, h)
    loggia(g, h)
    screen(g, h)
    w = h.outline
    f, n = facade(g, w[29], w[27], EAVE)
    cornice(g, f, n, EAVE, (11.384, 15.943))
    for x in (4.414, 5.113):
        window(g, f, x, 9.135, 10.67, 0.147, False, True)
    for x in (3.4, 8.47):
        window(g, f, x, 12.84, 15.51, 0.625, x > 4)
        window(g, f, x, 16.827, 18.391, 0.665, True)
        dormer(g, f, x, EAVE, "wood", 0.793)
    f, n = facade(g, w[27], w[26], EAVE)
    cornice(g, f, n, EAVE, (12.209, 16.633))
    for x in (2.268, 6.01):
        window(g, f, x, 9, 10.68, 0.617, True, True)
        window(g, f, x, 13.417, 15.892, 0.669)
        window(g, f, x, 17.172, 18.631, 0.435, False)
