"""Bourse de Commerce, fluted Médicis column and lantern. Paris, 0.22.

The fitted axis looks away from the portico. Stone bays and the two
glazing grids have independent angular periods. Radii are local metres.
"""

import itertools
from math import atan2, cos, pi, sin, tau

import numpy as np
from paris_cite_letters import inscription
from paris_eustache import arch
from paris_halles_mesh import (
    CLOSE,
    FAR,
    IRON,
    LIME,
    MID,
    SHADE,
    STONE,
    TRIM,
    WARM,
    circle,
)
from paris_industrial import lathe, loft, pipe
from paris_statues import MANTLE, block, bulb, frame, robed

ZINC = (4, (99, 110, 123))
SLATE = (4, (74, 84, 96))
BRIGHT = (43, (189, 193, 186))
SEAM = (43, (92, 102, 108))
MUNTIN = (43, (71, 76, 80))
PITCH = (34, (100, 131, 144), 3)
PORTAL = (19, (68, 79, 79))
STONEWORK = (38, (192, 175, 149), 10)
PEDIMENT = (38, (176, 165, 148), 11)
DORIC = (0, (220, 210, 188))
BASALT = (0, (123, 120, 112))
GILT = (44, (179, 142, 78), 221)


def photopanel(g, p, x0, x1, d, y0, y1, mat, reach=MID):
    g.quad(p(x0, d, y1), p(x1, d, y1), p(x1, d, y0), p(x0, d, y0), mat, reach)


def bay(g, i, r, bottom, top):
    # Radial pilaster pairs flank an arched lower opening and a pair
    # of upper windows, separated horizontally by the sculpted frieze.
    p = frame(pi / 2 + tau * i / 25)

    def f(u, h, d):
        return p(u, r + d, h)

    for side in (-1, 1):
        a, b = sorted([side * 2.821, side * 3.939])
        block(g, p, a, b, r - 0.431, r + 0.162, bottom - 0.066, top - 0.921, STONE)
        for h, t, d in (
            (bottom + 0.93, 0.133, 0.28),
            (top - 2.27, 0.138, 0.34),
            (top - 1.42, 0.51, 0.29),
        ):
            block(g, p, a - 0.118, b + 0.118, r - 0.243, r + d, h, h + t, LIME, MID)
        g.beam(
            p(side * 2.553, r + 0.047, bottom + 0.773),
            p(side * 2.553, r + 0.047, top - 1.625),
            0.217,
            LIME,
            MID,
        )
    if i == 0:
        return
    # Skip the grille hidden behind the Médicis column.
    if i != 16:
        low = bottom + (0.26 if i % 4 == 0 else 1.65)
        arch(
            g,
            f,
            0,
            low,
            bottom + 6.162,
            1.821,
            PORTAL,
            depth=0.104,
            divisions=3,
            reach=FAR,
            rise=0.487,
            tracery=False,
        )
        block(
            g,
            p,
            -1.838,
            1.838,
            r + 0.073,
            r + 0.252,
            bottom + 4.577,
            bottom + 5.106,
            MUNTIN,
            MID,
        )
        for dx in (-1.68, -0.58, 0.58, 1.68):
            g.beam(
                p(dx, r + 0.297, low),
                p(dx, r + 0.297, bottom + 6.13),
                0.139,
                MUNTIN,
                CLOSE,
            )
        block(g, p, -2.0, 2.0, r - 0.023, r + 0.27, low - 0.187, low, LIME, MID)
        # Recessed paired lights. The photograph is sampled only on
        # the relief strip between the two levels.
        for center in (-0.88, 0.88):
            y = bottom + 8.417
            g.wall(
                p(center - 0.706, r + 0.082, 0)[:2],
                p(center + 0.706, r + 0.082, 0)[:2],
                y,
                top - 2.572,
                PORTAL,
            )
            g.beam(
                p(center, r + 0.145, y),
                p(center, r + 0.145, top - 2.557),
                0.075,
                LIME,
                CLOSE,
            )
            g.beam(
                p(center - 0.69, r + 0.145, y + 1.538),
                p(center + 0.69, r + 0.145, y + 1.538),
                0.075,
                LIME,
                CLOSE,
            )
        block(
            g,
            p,
            -1.966,
            1.966,
            r - 0.056,
            r + 0.251,
            bottom + 8.06,
            bottom + 8.318,
            LIME,
            MID,
        )
        photopanel(
            g, p, -1.841, 1.841, r + 0.111, bottom + 7.019, bottom + 7.937, STONEWORK
        )
    for dx in (-1.828, 0, 1.828):
        block(
            g,
            p,
            dx - 0.102,
            dx + 0.102,
            r - 0.069,
            r + 0.183,
            bottom + 8.301,
            top - 2.324,
            LIME,
            MID,
        )
    for h in (top - 2.425, top - 1.257, top - 0.396):
        g.beam(p(-4.18, r + 0.162, h), p(4.18, r + 0.162, h), 0.153, LIME, MID, 0.202)
    # Roof balusters, urn supports and two dormers along the zinc band.
    for j in range(12):
        dx = -3.685 + j * 0.67
        g.post(p(dx, r + 0.036, 0)[:2], 0.091, top - 0.036, top + 0.881, LIME, CLOSE, 6)
    block(g, p, -4.06, -3.19, r - 0.45, r + 0.246, top - 0.099, top + 1.196, STONE, MID)
    g.beam(
        p(-4.18, r + 0.022, top + 1.0),
        p(4.18, r + 0.022, top + 1.0),
        0.244,
        STONE,
        MID,
        0.434,
    )
    for x in (-1.02, 1.02):
        block(
            g,
            p,
            x - 0.681,
            x + 0.681,
            r - 2.006,
            r - 0.175,
            top + 0.267,
            top + 2.797,
            ZINC,
            MID,
        )
        block(
            g,
            p,
            x - 0.736,
            x + 0.736,
            r - 2.08,
            r - 0.142,
            top + 2.78,
            top + 2.984,
            BRIGHT,
            MID,
        )
        g.wall(
            p(x - 0.528, r - 0.149, 0)[:2],
            p(x + 0.528, r - 0.149, 0)[:2],
            top + 0.647,
            top + 2.613,
            PORTAL,
            MID,
        )


def portico(g, s):
    p = frame(pi / 2)

    def f(u, h, d):
        return p(u, 33.395 + d, h)

    # Four columns in two pairs, real space behind the shafts. The
    # arched door is closed. Keep the two narrow passages open.
    for side in (-1, 1):
        block(
            g,
            p,
            *sorted((side * 5.956, side * 7.89)),
            31.831,
            35.585,
            8.48,
            25.126,
            STONE,
        )
        for y in (9.919, 23.294, 24.836):
            block(
                g,
                p,
                *sorted((side * 5.896, side * 7.98)),
                31.81,
                35.736,
                y,
                y + 0.254,
                LIME,
                MID,
            )
        for x in (3.681 * side, 5.426 * side):
            u, v = p(x, 35.661, 0)[:2]
            block(g, p, x - 0.786, x + 0.786, 34.817, 36.561, 8.477, 10.06, STONE)
            lathe(
                g,
                u,
                v,
                [
                    (9.96, 0.829),
                    (10.28, 0.813),
                    (10.439, 0.663),
                    (10.56, 0.711),
                    (10.76, 0.641),
                    (21.873, 0.53),
                    (22.059, 0.617),
                    (22.221, 0.524),
                    (22.852, 0.853),
                    (23.012, 0.832),
                ],
                LIME,
                FAR,
                18,
                True,
            )
            for dx, dz in circle((0, 0), 1.0, 12):
                g.beam(
                    (u + 0.642 * dx, v + 0.642 * dz, 10.81),
                    (u + 0.54 * dx, v + 0.54 * dz, 21.918),
                    0.069,
                    DORIC,
                    CLOSE,
                )
                g.beam(
                    (u + 0.561 * dx, v + 0.561 * dz, 22.129),
                    (u + 0.834 * dx, v + 0.834 * dz, 22.841),
                    0.208,
                    STONE,
                    MID,
                )
            block(g, p, x - 0.89, x + 0.89, 34.75, 36.543, 22.947, 23.231, STONE)
        for h in (14.28, 15.683):
            a = p(6.983 * side, 35.54, h)
            b = p(6.983 * side, 36.12, h)
            g.beam(a, b, 0.086, IRON, CLOSE)
        g.beam(
            p(6.983 * side, 36.13, 14.078),
            p(6.983 * side, 36.13, 15.88),
            0.098,
            IRON,
            MID,
        )
    arch(
        g,
        f,
        0,
        8.677,
        13.218,
        1.871,
        PORTAL,
        depth=0.073,
        divisions=2,
        rise=1.909,
        tracery=False,
    )
    for j in range(11):
        t = pi * j / 10
        g.beam(
            f(0, 13.218, 0.198),
            f(1.71 * cos(t), 13.218 + 1.71 * sin(t), 0.198),
            0.052,
            GILT,
            CLOSE,
        )
    for y in (11.426, 13.309):
        g.beam(f(-1.808, y, 0.178), f(1.808, y, 0.178), 0.103, IRON, MID)
    block(g, p, -2.962, 2.962, 33.15, 34.269, 16.585, 17.103, LIME, FAR)
    for j in (-1, 1):
        block(
            g,
            p,
            j * 2.421 - 0.279,
            j * 2.421 + 0.279,
            33.12,
            34.074,
            15.578,
            16.609,
            STONE,
            MID,
        )
    for x in (-1.304, 0.0, 1.304):
        g.wall(
            f(x - 0.58, 0, 0.063)[:2], f(x + 0.58, 0, 0.063)[:2], 17.088, 20.697, PORTAL
        )
    for j in range(-9, 10):
        g.post(f(j * 0.272, 0, 0.785)[:2], 0.067, 17.0, 18.094, LIME, CLOSE, 6)
    g.beam(f(-2.616, 18.022, 0.785), f(2.616, 18.022, 0.785), 0.165, STONE, MID)
    block(g, p, -6.59, 6.59, 32.42, 36.742, 23.135, 25.446, STONE)
    # Underside of the entablature, visible while flying between the pairs.
    g.quad(
        p(-6.59, 32.42, 23.135),
        p(6.59, 32.42, 23.135),
        p(6.59, 36.742, 23.135),
        p(-6.59, 36.742, 23.135),
        SHADE,
    )
    for y in (23.267, 23.734, 24.902, 25.424):
        g.beam(p(-6.874, 36.746, y), p(6.874, 36.746, y), 0.16, LIME, FAR, 0.39, True)
    inscription(g, p, "BOURSE DE COMMERCE", 24.036, 36.772, 0.129)
    for x in np.linspace(-6.5, 6.5, 31):
        block(g, p, x - 0.116, x + 0.116, 36.69, 37.081, 25.038, 25.306, LIME, CLOSE)
    # The tympanum is one triangle. A local relief sample excludes sky,
    # signage and visitors. The three-dimensional silhouettes stand above it.
    for d, mat in ((36.94, PEDIMENT), (32.11, STONE)):
        g.tri(
            p(-6.942, d, 25.536),
            p(6.942, d, 25.536),
            p(0, d, 28.294),
            mat,
            FAR,
            ((0, 1), (1, 1), (0.5, 0)),
        )
    for sign in (-1, 1):
        x = 6.942 * sign
        g.quad(
            p(x, 36.94, 25.536),
            p(x, 32.11, 25.536),
            p(0, 32.11, 28.294),
            p(0, 36.94, 28.294),
            ZINC,
        )
        g.beam(p(x, 36.997, 25.591), p(0, 36.997, 28.313), 0.39, LIME, FAR, 0.536, True)
        g.beam(p(x * 0.889, 36.952, 25.458), p(0, 36.952, 27.935), 0.135, STONE, MID)
        block(
            g,
            p,
            *sorted((sign * 5.88, sign * 7.87)),
            33.29,
            36.78,
            25.119,
            25.695,
            LIME,
        )
        robed(g, p(sign * 6.768, 35.644, 25.566), 2.544, pi / 2, lean=sign, reach=MID)
        robed(g, p(sign * 1.786, 35.232, 27.498), 2.408, pi / 2, lean=sign, reach=MID)
    robed(g, p(0, 35.359, 28.089), s["pediment"] - 28.089, pi / 2, reach=FAR)


def cupola(g, s):
    # Horizontal joints are measured independently of the 25 masonry bays.
    # Opaque zinc at the foot, lighter overhead glazing and a glazed cap.
    profile = s["profile"]
    sections = 68

    def vertex(index, r, y):
        t = index * tau / sections
        return r * cos(t), r * sin(t), y

    for j, ((r, h), (rr, hh)) in enumerate(itertools.pairwise(profile)):
        for i in range(sections):
            a, b, c, d = (
                vertex(i, r, h),
                vertex(i + 1, r, h),
                vertex(i + 1, rr, hh),
                vertex(i, rr, hh),
            )
            mat = PITCH if r < 14.945 else (SLATE if (i // 2) % 2 else ZINC)
            if r >= 14.945 and i % 4 in (0, 3):
                mat = ZINC
            # Explicit, unwrapped sector coordinates across the seam.
            g.quad(
                a, b, c, d, mat, FAR, ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1))
            )
            if i % 2 == 0:
                g.beam(
                    a,
                    d,
                    0.159 if i % 4 == 0 else 0.109,
                    BRIGHT if i % 4 == 0 else SEAM,
                    MID,
                )
            if j in (3, 4, 9, 10, 14):
                g.beam(a, b, 0.139 if j in (4, 10) else 0.089, BRIGHT, MID)
    g.post((0, 0), 0.36, 44.92, 45.371, SEAM, FAR)
    g.post((0, 0), 0.053, 45.36, 46.419, IRON, MID)
    # Continue the crown down to the annular roof using identical ring
    # vertices. A single straight rib through the curved zinc disappears
    # behind several panels, so every rib above follows the profile.
    skirt = [profile[-1], (19.824, 27.773), (20.178, 26.115)]
    lathe(g, 0, 0, [(y, r) for r, y in skirt], SLATE, FAR, sections)
    for i in range(0, sections, 2):
        for (r, h), (rr, hh) in itertools.pairwise(skirt):
            g.beam(
                vertex(i, r, h),
                vertex(i, rr, hh),
                0.133,
                BRIGHT if i % 4 == 0 else SEAM,
                MID,
            )
    # A common gutter hides the change from 68 dome to 100 roof sectors.
    lathe(
        g,
        0,
        0,
        [
            (26.299, 20.135),
            (26.302, 20.377),
            (26.002, 20.391),
            (25.974, 19.768),
            (26.208, 19.781),
        ],
        SEAM,
        FAR,
        sections,
    )
    # Standing-seam annular roof, with gutters and the dormer strip.
    lathe(
        g,
        0,
        0,
        [(22.15, 33.221), (25.744, 32.105), (27.819, 26.864), (26.065, 19.951)],
        ZINC,
        FAR,
        100,
    )
    for a, b in circle((0, 0), 1.0, 100):
        g.beam(
            (a * 32.101, b * 32.101, 25.747),
            (a * 26.874, b * 26.874, 27.853),
            0.066,
            BRIGHT,
            CLOSE,
        )
        g.beam(
            (a * 26.874, b * 26.874, 27.853),
            (a * 20.045, b * 20.045, 26.117),
            0.062,
            SEAM,
            CLOSE,
        )


def medicis(g, s):
    x, z = s["column"]
    crown = s["platform"]
    a = atan2(z, x) - pi / 2
    p = frame(a, (x, z, 0))
    # Stone flutes cut into the cylindrical silhouette. Keep the edges
    # crisp independently of the circular metal cage above it.
    lathe(
        g,
        x,
        z,
        [
            (8.33, 2.127),
            (9.592, 2.123),
            (9.816, 1.827),
            (10.02, 1.961),
            (10.173, 1.878),
            (10.533, 1.767),
            (11.01, 1.702),
        ],
        STONE,
        FAR,
        48,
        True,
    )
    levels = [(10.799, 1.759), (11.199, 1.709), (25.167, 1.631), (32.218, 1.516)]
    strips = []
    for h, r in levels:
        strips.append(
            [
                (
                    x + (r - 0.119 * k) * cos(i * tau / 72),
                    z + (r - 0.119 * k) * sin(i * tau / 72),
                    h,
                )
                for i in range(72)
                for k in (sin(i * pi / 4.0) ** 2,)
            ]
        )
    loft(g, strips, STONE, FAR)
    for i in range(0, 72, 4):
        for lower, upper in itertools.pairwise(strips):
            g.beam(lower[i], upper[i], 0.069, DORIC, CLOSE)
    lathe(
        g,
        x,
        z,
        [
            (32.109, 1.527),
            (32.229, 1.677),
            (32.514, 1.612),
            (32.568, 1.757),
            (32.71, 1.666),
            (33.01, 1.72),
            (33.19, 1.778),
            (33.541, 2.032),
        ],
        WARM,
        FAR,
        36,
        True,
    )
    for dx, dz in circle((0, 0), 1.812, 24):
        bulb(g, frame(), (x + dx, z + dz, 33.131), (0.164, 0.168, 0.201), DORIC, CLOSE)
    for y, r, t, material in (
        (33.424, 2.078, 0.462, STONE),
        (33.843, 2.234, 0.23, DORIC),
        (34.032, 2.054, 0.369, WARM),
        (34.369, 2.301, crown - 34.369, STONE),
    ):
        block(g, p, -r, r, -r, r, y, y + t, material, FAR)
    # Bronze plaque, scrolls and small coat of arms on the curved base.
    block(g, p, -0.891, 0.891, 1.429, 1.913, 11.233, 13.269, MANTLE, MID)
    block(g, p, -0.757, 0.757, 1.893, 1.986, 11.37, 13.109, IRON, MID)
    for i in range(9):
        g.beam(
            p(-0.596, 1.993, 11.577 + i * 0.158),
            p(0.587, 1.993, 11.577 + i * 0.158),
            0.032,
            WARM,
            TRIM,
        )
    for i in (-1, 1):
        g.post(p(0.846 * i, 1.631, 0)[:2], 0.163, 11.33, 13.636, LIME, CLOSE)
        bulb(g, p, (i * 0.393, 1.627, 13.869), (0.45, 0.228, 0.521), LIME, CLOSE)
    # Crown of bent wrought iron. Place the basket on the measured
    # square slab and keep its centre clear around the slim mast.
    tip = s["crown"]
    for i in range(12):
        t = tau * i / 12

        def at(r, h, dt=0.0, t=t):
            return x + r * cos(t + dt), z + r * sin(t + dt), h

        pipe(
            g,
            [
                at(r, h)
                for r, h in [
                    (1.348, crown),
                    (1.389, crown + 0.438),
                    (1.216, crown + 0.982),
                    (0.763, crown + 1.383),
                    (0.539, crown + 1.592),
                    (0.29, crown + 2.041),
                    (0.172, tip - 0.225),
                ]
            ],
            0.049,
            IRON,
            MID,
            6,
        )
        g.beam(
            at(1.331, crown + 0.051), at(0.852, crown + 1.22, pi / 6), 0.061, IRON, MID
        )
        for h, r in (
            (crown + 0.108, 1.36),
            (crown + 0.626, 1.337),
            (crown + 1.525, 0.628),
            (crown + 2.061, 0.312),
        ):
            g.beam(at(r, h), at(r, h, pi / 6), 0.071, SEAM, MID)
    g.post((x, z), 0.084, crown - 0.032, tip + 0.622, IRON, FAR)
    bulb(g, frame(), (x, z, tip - 0.072), (0.196, 0.196, 0.183), BRIGHT, MID)


def bourse(g, court):
    s = court.s
    radius = s["wall"]
    eave = s["cornice"]
    # Leave the top open under the fitted shell. A flat cap through the
    # inner roof would be visible at grazing angles and block the drone.
    lathe(
        g,
        0,
        0,
        [
            (7.871, radius + 0.169),
            (9.786, radius + 0.169),
            (9.963, radius - 0.11),
            (eave - 0.768, radius - 0.11),
            (eave - 0.476, radius + 0.303),
            (eave - 0.181, radius + 0.303),
            (eave, radius + 0.472),
            (eave + 0.073, radius - 0.65),
        ],
        STONE,
        FAR,
        100,
    )
    for i in range(25):
        bay(g, i, radius, 8.874, eave)
    portico(g, s)
    cupola(g, s)
    medicis(g, s)
