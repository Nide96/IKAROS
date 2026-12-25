"""Hôtel de Sully. The garden axis turns 10° beyond the raised logis."""

from itertools import pairwise
from math import cos, pi, sin, sqrt

import shapely as sh
from paris_eustache import arc, arch
from paris_halles_mesh import (
    CLOSE,
    FAR,
    GOLD,
    IRON,
    LIME,
    MID,
    PAVING,
    SHADE,
    STONE,
    TRIM,
    WARM,
)
from paris_industrial import lathe, pipe
from paris_maraissud_facades import (
    GLAZE,
    GREEN,
    OAK,
    PALE,
    casement,
    front,
    hip,
    niche,
    pediment,
    portal,
    side,
)
from paris_maraissud_ground import BEDS
from paris_ordres import LEAD, SLATE
from paris_paroisses import balusters, course
from paris_quais import band
from paris_statues import bulb, head

TOPIARY = (0, (70, 105, 47))
LIT = (0, (114, 142, 62))
SANDSTONE = (21, (205, 183, 148))
MARBLE = (21, (226, 219, 201))


def finial(g, x, z, b):
    lathe(
        g,
        x,
        z,
        [
            (b - 0.24, 0.13),
            (b + 0.22, 0.093),
            (b + 0.32, 0.175),
            (b + 0.47, 0.151),
            (b + 0.55, 0.072),
            (b + 0.94, 0.018),
        ],
        LEAD,
        MID,
        8,
        True,
    )


def sphinx(g, x, s):
    # Both forepaws rest on the edge of the projecting plinth.
    g.box(x - 0.5, -32.97, x + 0.5, -31.44, 6.91, 8.38, WARM)
    g.box(x - 0.55, -32.99, x + 0.55, -31.37, 8.37, 8.54, LIME)

    def p(i, d, y):
        return x + s * i, -32.22 + d, 8.54 + y

    bulb(g, p, (0, -0.116, 0.28), (0.33, 0.697, 0.256), MARBLE, MID, 10, 5)
    bulb(g, p, (0, 0.27, 0.54), (0.273, 0.275, 0.322), MARBLE, MID, 9, 5)
    head(g, p, -0.073, 0.35, 0.954, 0.164, MARBLE, LIME, CLOSE)
    for k in (-1, 1):
        pipe(
            g,
            [
                p(0.21 * k, 0.09, 0.37),
                p(0.21 * k, 0.41, 0.13),
                p(0.196 * k, 0.778, 0.078),
            ],
            [0.111, 0.089, 0.073],
            MARBLE,
            MID,
            7,
            True,
        )
        bulb(g, p, (0.224 * k, -0.47, 0.226), (0.144, 0.282, 0.215), MARBLE, CLOSE)


def crossbars(g, f, x, b, w, spring):
    # Fine bars and the darker iron straps over a heavier wooden leaf.
    for j in range(1, 7):
        y = b + (spring - b) * j / 6
        band(g, f, x - w, x + w, y - 0.024, y + 0.024, GREEN, 0.158, CLOSE)
    for j in (1, 2):
        y = spring + w * j / 3
        dx = sqrt(w * w - (y - spring) ** 2)
        band(g, f, x - dx, x + dx, y - 0.024, y + 0.024, GREEN, 0.158, CLOSE)
    for j in (-3, -2, -1, 0, 1, 2, 3):
        a = x + w * j / 4
        band(
            g,
            f,
            a - 0.027,
            a + 0.027,
            b,
            spring + sqrt(w * w - (a - x) ** 2),
            GREEN,
            0.138,
            MID,
        )
    for k in (-1, 1):
        a = x + 0.11 * k
        g.beam(f(a, b + 0.97, 0.171), f(a, b + 1.35, 0.171), 0.038, GOLD, TRIM)


def logis(g, h):
    eave = h["eaves"][1]
    # The vestibule opens at both ends. Bridge the height change with
    # actual steps near each sill and leave the rest of the floor visible.
    portal(g, -16.61, 14.89, -42.46, -33.16, 0, 1.42, 11.22, 0.47, 13.43)
    g.box(-16.61, -42.46, 14.89, -33.16, 13.43, eave, SANDSTONE)
    for i in range(4):
        g.box(-3.3, -33.126, 3.54, -30.37 - i * 0.555, 6.88, 7.625 + 0.145 * i, STONE)
    g.box(-1.43, -42.48, 1.43, -33.126, 6.96, 8.06, PAVING)
    for i in range(3):
        g.box(-2.51, -44.61 + i * 0.72, 2.4, -42.48, 6.87, 7.80 + i * 0.13, LIME)
    # The terrace descends into the garden through the central opening
    # in the low wall. Three steps span the old 37 cm change of grade.
    for i in range(3):
        g.box(-3.74, -54.88 + i * 0.37, 2.36, -53.593, 7.18, 7.436 + 0.124 * i, LIME)
    for s in (-1, 1):
        sphinx(g, 2.27 * s, s)
        f = side(1.42 * s, -s)
        for z in (-35.46, -39.96):
            arch(g, f, z, 8.08, 10.19, 0.79, OAK, 0.03, frame=False)
            band(g, f, z - 0.65, z + 0.65, 8.43, 10.08, GLAZE, 0.059, MID)
            for x in (-0.43, 0, 0.43):
                band(
                    g, f, z + x - 0.027, z + x + 0.027, 8.42, 10.08, GREEN, 0.08, CLOSE
                )
            course(g, f, z - 0.91, z + 0.91, 10.21, 0.13, 0.142, WARM, MID)
        for j in range(3):
            y = 8.09 + j * 0.97
            course(g, f, -42.44, -33.17, y, 0.151, 0.093, WARM, MID)
    for z in (-34.71, -37.72, -40.86):
        g.strips(
            [
                (1.396 * cos(k * pi / 12), z, 11.204 + 0.451 * sin(k * pi / 12))
                for k in range(13)
            ],
            0.148,
            WARM,
            MID,
        )
        g.box(-0.19, z - 0.19, 0.19, z + 0.19, 11.32, 11.68, IRON, MID, bottom=True)
        g.box(
            -0.151,
            z - 0.151,
            0.151,
            z + 0.151,
            11.28,
            11.41,
            (14, (238, 214, 158)),
            MID,
            bottom=True,
        )
    for z, s in ((-33.16, 1), (-42.46, -1)):
        f = front(z, s)
        a, b = (-8.05, 9.12) if s == 1 else (-16.45, 14.84)
        for y, w, d in (
            (13.37, 0.3, 0.28),
            (14.11, 0.16, 0.22),
            (19.83, 0.24, 0.31),
            (eave - 0.44, 0.231, 0.42),
            (eave - 0.09, 0.25, 0.58),
        ):
            course(g, f, a, b, y, w, d)
        for i in range(-2 if s == 1 else -4, 3 if s == 1 else 5):
            x = (1 if i > 0 else -1) * (0, 3.773, 6.621, 9.876, 13.419)[abs(i)]
            if i:
                casement(g, f, x, 8.64, 12.05, 0.871, 7, False)
                pediment(g, f, x, 12.53, 1.37, 0.54, True)
            casement(g, f, x, 14.31, 18.42, 1.08 if i == 0 else 0.914, 8)
        for k in (-1, 1):
            niche(g, f, k * 1.918, 14.42, 4.17, k * s)
            g.beam(
                f(k * 1.712, 8.09, 0.18), f(k * 1.712, 12.34, 0.18), 0.243, LIME, FAR
            )
            for j in range(12):
                y = 8.16 + 0.355 * j
                band(
                    g,
                    f,
                    k * 1.712 - 0.138,
                    k * 1.712 + 0.138,
                    y,
                    y + 0.299,
                    WARM,
                    0.334,
                    CLOSE,
                )
        course(g, f, -1.89, 1.89, 12.219, 0.25, 0.442)
        pediment(g, f, 0, 12.483, 1.889, 0.58, True, 0.46)
        for j in range(round((b - a) / 0.515)):
            x = a + j * 0.515 + 0.14
            g.beam(
                f(x, eave - 0.39, 0.12),
                f(x, eave - 0.39, 0.46),
                0.216,
                LIME,
                CLOSE,
                0.335,
                True,
            )
        for i in (-1, 0, 1):
            x = i * 5.53
            w = 1.03 if i else 1.26
            face = z - 1.08 * s
            g.box(
                x - w,
                min(face, face - 2.8 * s),
                x + w,
                max(face, face - 2.8 * s),
                eave - 0.05,
                eave + 1.97,
                WARM,
            )
            casement(g, front(face, s), x, eave + 0.16, eave + 1.72, w * 0.64, 4, False)
            pediment(g, front(face, s), x, eave + 2, w + 0.17, 0.557, not i)
    hip(g, -16.65, -42.53, 14.95, -33.1, eave, h["ridge"][1], 4.6)
    for x, z, _, crest in h["chimneys"]:
        w, d = (0.592, 0.377) if z > -30 else (0.624, 1.129)
        g.box(x - w, z - d, x + w, z + d, eave - 0.15, crest - 0.28, STONE)
        g.box(
            x - w - 0.117,
            z - d - 0.117,
            x + w + 0.117,
            z + d + 0.117,
            crest - 0.29,
            crest,
            PALE,
        )
        g.box(
            x - w + 0.148,
            z - d + 0.146,
            x + w - 0.148,
            z + d - 0.146,
            crest,
            crest + 0.042,
            SHADE,
            MID,
        )
    # Copy the indentation at the western party wall, including the
    # return of the later wing on the garden. There is no open gap here.
    g.solid(
        [
            (-16.47, -42.32),
            (-15.53, -54.2),
            (-27.99, -53.31),
            (-27.75, -44.27),
            (-26.1, -44.27),
            (-25.53, -37.14),
            (-29.52, -36.93),
            (-29.79, -33.5),
            (-14.05, -33.51),
            (-14.05, -42.32),
        ],
        4.48,
        20.23,
        SANDSTONE,
        cap=SLATE,
    )
    hip(g, -26.44, -53.39, -15.99, -33.56, 20.23, h["annex"][1], 4.84, True)
    wall = lambda z, y, d=0: (-16.47 - (z + 42.32) * 0.079 + d, z, y)
    for z in (-44.96, -49.04, -52.41):
        casement(g, wall, z, 8.46, 11.94, 0.83, 6, False)
        casement(g, wall, z, 13.75, 17.87, 0.91)


def wings(g, h):
    for west in (True, False):
        x0, x1 = (-14.91, -8.04) if west else (9.09, 14.18)
        x = x1 if west else x0
        base = 19.93 if west else 20.02
        g.box(x0, -33.25, x1, -8.38, 4.82, base, SANDSTONE)
        hip(
            g,
            x0,
            -33.26,
            x1,
            -8.31,
            base,
            h["wing_l" if west else "wing_r"][1],
            1.28,
            True,
        )
        f = side(x, 1 if west else -1)
        for y, w in (
            (8.06, 0.269),
            (13.37, 0.344),
            (18.93, 0.176),
            (base - 0.17, 0.253),
        ):
            course(g, f, -33.14, -8.45, y, w, w * 1.22)
        for j in range(5):
            z = -30.66 + j * 4.932
            if west:
                casement(g, f, z, 8.63, 11.823, 1.06, 6, False)
                pediment(g, f, z, 12.46, 1.44, 0.456, True)
            else:
                arch(
                    g,
                    f,
                    z,
                    7.345,
                    10.785,
                    1.856,
                    GLAZE,
                    0.064,
                    tracery=False,
                    frame=False,
                )
                crossbars(g, f, z, 7.363, 1.808, 10.785)
                arc(g, f, z, 10.785, 1.856, 0.249, 0.245, PALE, MID, 12)
                for k in (-1, 1):
                    a = z + 1.982 * k
                    g.beam(f(a, 7.265, 0.089), f(a, 10.813, 0.089), 0.25, LIME, MID)
            casement(g, f, z, 13.91, 17.421, 1.023)
            if j in (1, 2):
                niche(g, f, z + 2.466, 13.94, 3.94, 1 if j == 1 else -1)
            if j % 2 == 0:
                u = x - 0.973 if west else x + 0.973
                a, b = (u - 2.42, u) if west else (u, u + 2.42)
                g.box(a, z - 0.746, b, z + 0.746, base - 0.17, base + 1.59, STONE)
                face = side(u, 1 if west else -1)
                casement(g, face, z, base + 0.14, base + 1.44, 0.494, 3, False)
                pediment(g, face, z, base + 1.68, 0.862, 0.392)
        for k in range(6):
            z = -33.12 + k * 4.932
            for j in range(23):
                if 2 <= k <= 3 and j >= 12:
                    continue
                y = 7.6 + j * 0.49
                band(g, f, z - 0.219, z + 0.219, y, y + 0.442, STONE, 0.243, CLOSE)


def street_gate(g, h):
    terrace = h["terrace"][1]
    portal(g, -4.88, 6.19, -8.14, 0.095, 0, 1.853, 10.45, 1.762, terrace, 4.64)
    for z, s in ((0.095, 1), (-8.14, -1)):
        f = front(z, s)
        for k in (-1, 1):
            u = k * 2.345
            g.beam(f(u, 6.66, 0.08), f(u, 12.59, 0.08), 0.5, LIME, FAR, 0.43, True)
            course(g, f, u - 0.43, u + 0.43, 10.45, 0.235, 0.391)
            g.box(
                u - 0.29, z - 0.28, u + 0.29, z + 0.28, terrace, terrace + 0.964, LIME
            )
            lathe(
                g,
                u,
                z,
                [
                    (terrace + 0.959, 0.284),
                    (terrace + 1.21, 0.175),
                    (terrace + 1.46, 0.31),
                    (terrace + 1.81, 0.15),
                    (terrace + 1.94, 0.078),
                ],
                STONE,
                MID,
                9,
                True,
            )
        course(g, f, -4.78, 6.14, 12.64, 0.241, 0.392)
        course(g, f, -4.82, 6.17, terrace - 0.117, 0.241, 0.524)
        balusters(g, f, -4.79, 6.16, terrace, h["railing"][1] - terrace)
        for u in (-3.75, 4.175):
            casement(g, f, u, 8.34, 11.34, 0.665, 6, False)
        # Carved timber fan and radial bars above the carriageway.
        z0 = z - 0.185 * s
        for j in range(14):
            a = pi * j / 14
            b = pi * (j + 1) / 14
            g.tri(
                (0, z0, 10.45),
                (1.857 * cos(a), z0, 10.45 + 1.784 * sin(a)),
                (1.857 * cos(b), z0, 10.45 + 1.784 * sin(b)),
                (0, (142, 105, 73)),
            )
            g.beam(
                (0, z0 + s * 0.042, 10.45),
                (1.79 * cos(a), z0 + s * 0.042, 10.45 + 1.723 * sin(a)),
                0.065,
                PALE,
                CLOSE,
            )
        arc(g, front(z0, s), 0, 10.45, 0.75, 0.084, 0.093, WARM, MID, 14)
        course(g, f, -1.874, 1.874, 10.45, 0.143, 0.126, OAK)
    for k in (-1, 1):
        u = 1.735 * k
        g.box(u - 0.076, -3.04, u + 0.076, -0.26, 6.94, 10.31, OAK)
        for z in (-2.68, -1.32):
            band(
                g,
                side(u, -k),
                z - 0.29,
                z + 0.29,
                7.29,
                10.02,
                (0, (116, 83, 56)),
                0.09,
                MID,
            )
        f = side(k * 1.853, -k)
        arch(g, f, -5.7, 7.06, 9.72, 1.12, GLAZE, 0.064, tracery=False)
    for west in (True, False):
        x0, x1 = (-15.05, -4.81) if west else (6.14, 18.44)
        x = (x0 + x1) / 2
        eave = 20.23
        roof = h["pavilion_l" if west else "pavilion_r"][1]
        z = 0.532 if west else 0.716
        g.box(x0, -8.58, x1, z, 4.68, eave, SANDSTONE)
        if not west:
            g.box(14.03, -15.5, 18.41, -8.54, 4.68, 19.82, STONE, cap=SLATE)
            hip(g, 14.04, -15.5, 18.43, -8.44, 19.82, 22.72, 1.13, True)
        hip(g, x0, -8.63, x1, z + 0.031, eave, roof, 4.17)
        # Windows above the terrace, also visible on the return flight.
        terrace_face = side(x1 if west else x0, 1 if west else -1)
        for u in (-6.77, -4.06, -1.35):
            casement(g, terrace_face, u, 13.89, 17.832, 0.761, 8)
        for y in (13.25, 19.93):
            course(g, terrace_face, -8.57, z, y, 0.29, 0.35)
        for k in (-1, 1):
            finial(g, x + k * ((x1 - x0) / 2 - 4.17), (z - 8.63) / 2, roof)
        for f, a, b, n in (
            (front(z), x0, x1, 3),
            (front(-8.58, -1), -8.02 if west else 6.14, -4.81 if west else 9.09, 1),
        ):
            for y, width in (
                (8.02, 0.38),
                (13.14, 0.354),
                (19.76, 0.18),
                (20.12, 0.29),
            ):
                course(g, f, a, b, y, width, width * 1.34)
            for j in range(n):
                u = a + (b - a) * (j + 0.5) / n
                casement(g, f, u, 8.45, 12.5, 0.9, 8, False)
                casement(g, f, u, 13.795, 17.832, 0.98, 8)
            for u in (a + 0.244, b - 0.244):
                for i in range(25):
                    y = 7.12 + i * 0.51
                    band(g, f, u - 0.227, u + 0.227, y, y + 0.46, STONE, 0.188, MID)
        f = front(z)
        r = (x1 - x0) / 2 - 0.57
        pediment(g, f, x, eave, r, 3.12, True, 0.474)
        casement(g, front(z + 0.492), x, eave + 0.255, eave + 1.854, 0.775, 4, False)
        for k in (-1, 1):
            for j in range(4):
                bulb(
                    g,
                    lambda u, d, y, f=f: f(u, y, d),
                    (
                        x + k * (1.46 + 0.43 * j),
                        0.515,
                        eave + 0.641 + 0.298 * sin(j * pi / 3),
                    ),
                    (0.353, 0.119, 0.205),
                    PALE,
                    CLOSE,
                    6,
                    4,
                )


def court(g, floor):
    h = floor.data["court"]
    street_gate(g, h)
    wings(g, h)
    logis(g, h)


def orangery(g, h):
    eave = h["eaves"][1]
    g.box(-8.18, -4.68, 8.54, 0.668, 5.51, eave, SANDSTONE)
    hip(g, -8.23, -4.71, 8.58, 0.708, eave, h["ridge"][1], 1.54)
    f = front(0.668)
    for y in (12.47, eave - 0.31, eave - 0.055):
        course(g, f, -8.1, 8.49, y, 0.23, 0.371)
    for i in range(-2, 3):
        x = 0.141 + i * 3.253
        arch(g, f, x, 7.411, 10.365, 1.271, GLAZE, 0.056, tracery=False)
        crossbars(g, f, x, 7.422, 1.195, 10.365)
        casement(g, f, x, 13.183, 15.814, 0.834, 5, False)
        pediment(g, f, x, 16.186, 1.27, 0.777, i == 0)
        for k in (-1, 1):
            u = x + 1.195 * k
            g.beam(f(u, 12.598, 0.133), f(u, 16.112, 0.133), 0.227, LIME, MID)
        for k in (-1, 1):
            u = x + 1.487 * k
            for j in range(11):
                y = 7.533 + 0.451 * j
                band(g, f, u - 0.116, u + 0.116, y, y + 0.396, STONE, 0.164, CLOSE)
    # The engraved dial sits between the central arch and the upper bay.
    band(g, f, -0.44, 0.722, 11.816, 12.86, WARM, 0.493, MID)
    for i in range(-5, 6):
        a = i * pi / 13
        g.beam(
            f(0.141, 12.724, 0.521),
            f(0.141 + 0.51 * sin(a), 12.724 - 0.834 * cos(a), 0.521),
            0.018,
            IRON,
            CLOSE,
        )
    g.beam(f(0.141, 12.724, 0.51), f(0.141, 12.42, 0.97), 0.042, IRON, MID)
    for x in (-7.23, 7.51):
        g.box(x - 0.382, -2.631, x + 0.382, -1.54, 16.414, 19.812, STONE)
        g.box(x - 0.446, -2.747, x + 0.446, -1.424, 19.811, 20.051, PALE)
    for east in (True, False):
        a, b = (8.38, 15.51) if east else (-14.91, -8.098)
        x = (a + b) / 2
        crest = h["east" if east else "west"][1]
        if east:
            # At the back of this short door the old south and west
            # galleries meet at right angles. Keep both routes open.
            portal(g, a, b, 0.17, 1.979, 13.18, 1.155, 10.89, 0.44, 12.331, 5.45)
            g.box(a, 0.17, b, 1.979, 12.331, eave + 0.1, SANDSTONE)
            g.box(a, -4.68, 10.695, 0.178, 5.45, eave + 0.081, STONE)
            g.box(10.687, -4.39, b, 0.187, 14.247, eave + 0.084, STONE, bottom=True)
            window = 10.206
        else:
            g.solid(
                [(-13.55, -4.68), (b, -4.68), (b, 1.979), (a, 1.979)],
                5.42,
                eave + 0.1,
                SANDSTONE,
            )
            door = front(1.979)
            band(g, door, -14.22, -12.45, 7.57, 10.974, OAK, 0.081, FAR)
            for u in (-13.738, -12.926):
                for y in (7.94, 8.94, 9.94):
                    band(
                        g,
                        door,
                        u - 0.348,
                        u + 0.348,
                        y,
                        y + 0.82,
                        (0, (116, 83, 56)),
                        0.115,
                        MID,
                    )
                bulb(
                    g,
                    lambda u, d, h, door=door: door(u, h, d),
                    (u, 0.179, 9.35),
                    (0.088, 0.09, 0.093),
                    IRON,
                    CLOSE,
                    8,
                    4,
                )
            pediment(g, door, -13.335, 11.337, 1.144, 0.422, True)
            window = -10.301
        roof_front = 2.042
        hip(g, a, -4.673, b, roof_front, eave + 0.1, crest, (b - a) * 0.474)
        finial(g, x, -1.325, crest)
        f = front(1.979)
        for y in (11.94, eave - 0.34, eave + 0.02):
            course(g, f, a, b, y, 0.218, 0.36)
        casement(g, f, window, 8.47, 11.3, 0.807, 5, False)
        for u in (a + 1.73, b - 1.73):
            casement(g, f, u, 12.72, 15.35, 0.725, 5, False)
        for u in (a + 0.277, b - 0.277):
            for j in range(17):
                y = 7.69 + j * 0.44
                band(g, f, u - 0.228, u + 0.228, y, y + 0.403, STONE, 0.17, MID)
    # A stone sill covers the uneven joint to the older west gallery.
    g.box(11.917, -2.626, 14.443, 1.844, 7.756, h["gallery"][1] + 0.019, PAVING)
    # Five shallow treads meet the measured 70 cm change of level.
    for i in range(5):
        g.box(
            11.917,
            1.844,
            14.443,
            3.8 - 0.37 * i,
            7.26,
            h["gallery"][1] - 0.14 * (4 - i),
            LIME,
        )


def shrubs(g, floor):
    def pos(x, z, y):
        return x, z, y

    for x in (-7.563, 7.741):
        z = 1.98
        h = floor.garden_height(x, z)
        lathe(
            g,
            x,
            z,
            [
                (h - 0.126, 0.313),
                (h + 0.48, 0.435),
                (h + 0.51, 0.473),
                (h + 0.627, 0.473),
            ],
            WARM,
            FAR,
            10,
            True,
        )
        g.post((x, z), 0.072, h + 0.526, h + 1.36, OAK, FAR)
        bulb(g, pos, (x, z, h + 1.714), (0.684, 0.665, 0.703), TOPIARY, FAR, 10, 6)
        for i in range(6):
            a = i * pi / 3
            bulb(
                g,
                pos,
                (x + 0.484 * cos(a), z + 0.484 * sin(a), h + 1.898),
                (0.228, 0.236, 0.227),
                LIT if i % 2 else TOPIARY,
                CLOSE,
                6,
                4,
            )
    # Keep both walking lanes unobstructed. Shrubs sit tight to the walls.
    for s in (-1, 1):
        for i in range(17):
            z = 4.48 + i * 1.766
            x = (
                15.45 - (z - 1.82) * 0.038 - 0.512
                if s > 0
                else -14.78 - (z - 1.79) * 0.207 + 0.476
            )
            h = floor.garden_height(x, z)
            lift = 0.824 + 0.213 * sin(i * 1.34) + 0.18 * s
            bulb(
                g, pos, (x, z, h + lift * 0.61), (0.642, 1.19, lift), TOPIARY, MID, 7, 5
            )
            for k in (-1, 1):
                bulb(
                    g,
                    pos,
                    (x - s * 0.231, z + k * 0.543, h + lift * 0.922),
                    (0.488, 0.626, lift * 0.633),
                    LIT if (i + s * k) % 3 == 0 else TOPIARY,
                    CLOSE,
                    7,
                    4,
                )


def garden(g, floor):
    orangery(g, floor.data["garden"])
    shrubs(g, floor)
    # Four clipped beds and two wide crossing alleys. Their hard borders
    # follow the actual terrain rather than floating over a flat decal.
    for k, ring in enumerate(BEDS):
        outer = sh.Polygon(ring)
        inset = outer.buffer(-0.354, join_style="mitre")
        border = outer.difference(inset)

        def crest(x, z):
            return floor.garden_height(x, z) + 0.48

        g.slab(border, crest, LIT)
        for poly in (outer, inset):
            for a, b in pairwise(poly.exterior.coords):
                g.quad(
                    (*a, crest(*a) - 0.59),
                    (*b, crest(*b) - 0.59),
                    (*b, crest(*b)),
                    (*a, crest(*a)),
                    TOPIARY,
                )
        for j in range(12):
            p = inset.exterior.interpolate(0.036 + j / 12, normalized=True)
            x, z = p.x, p.y
            bulb(
                g,
                lambda x, z, y: (x, z, y),
                (x, z, crest(x, z) - 0.049),
                (0.257, 0.23, 0.154),
                LIT if (j + k) % 3 else TOPIARY,
                CLOSE,
                7,
                4,
            )
    for y, x0, x1 in ((8.16, -21.05, -6.02), (8.16, -0.17, 12.53)):
        line = lambda x, y=y: (x, 37.602 + 0.176 * x, y)
        g.beam(line(x0), line(x1), 0.47, LIME, FAR, 0.199, True)
        g.wall(line(x0)[:2], line(x1)[:2], 6.92, y - 0.06, WARM)
    # Enclosing party walls behind the planted beds.
    for a, b in (((15.45, 1.82), (14.02, 39.6)), ((-14.78, 1.79), (-21.41, 33.87))):
        g.wall(a, b, 6.774, 11.88, STONE)
        g.beam((*a, 11.85), (*b, 11.85), 0.332, LIME, FAR, 0.168)
    for x, z in [(-9.57, 3.06), (6.68, 3.15), (-11.53, 34.088)]:
        h = floor.garden_height(x, z)
        g.box(
            x - 1.05,
            z - 0.251,
            x + 1.05,
            z + 0.251,
            h + 0.412,
            h + 0.527,
            WARM,
            FAR,
            bottom=True,
        )
        for s in (-1, 1):
            g.box(
                x + s * 0.764 - 0.129,
                z - 0.201,
                x + s * 0.764 + 0.129,
                z + 0.201,
                h - 0.182,
                h + 0.414,
                STONE,
            )
