"""Two neighbouring Paris termini. Stone fronts, glazed gables and platforms.

The local +v axis points towards each forecourt. The measured station halls
are open to the north. The entrances in the head buildings remain closed.
"""

from math import cos, sin, pi
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, LIME, SHADE
from paris_ordres import LEAD, SKY, RIB, side, west
from paris_paroisses import offset, CHALK, ZINC
from paris_quais import PANEL, GIRDER, TEAL, TICKET, band, pitch, glass_grid, span, tracks
from paris_montmartre import lettering
from paris_eglises import dial, roof
from paris_statues import robed


def elevated(g, f, c, b, w, base, top, first=6, rows=2):
    """The lower row of large doors is separate from the attic lights."""
    for i in range(c):
        x = b + (i + 0.5) * w
        pitch(
            g, f, x, base - 0.17, w * 0.305, base + first - 1.11, 1.12, PANEL, CHALK, 3, 0.124, MID
        )
        h = (top - base - first - 0.64) / rows
        for j in range(rows):
            l = base + first + 0.54 + h * j
            band(g, f, x - w * 0.225, x + w * 0.225, l + 0.19, l + 0.79 * h, PANEL, 0.1, MID)
            band(g, f, x - 0.052, x + 0.052, l + 0.23, l + 0.77 * h, CHALK, 0.144, CLOSE)
            band(g, f, x - w * 0.25, x + w * 0.25, l + 0.05, l + 0.24, CHALK, 0.165, CLOSE)
    for y in (base + first + 0.17, top - 0.24):
        g.beam(f(b, y, 0.16), f(b + c * w, y, 0.16), 0.42, LIME, MID, 0.42)


def pediment(g, f, x, r, y, lift, base=-0.085):
    g.tri(f(x - r, y, base), f(x + r, y, base), f(x, y + lift, base), STONE, FAR)
    for s in (-1, 1):
        for d, h, w, mat in (
            (0.19, 0.07, 0.63, LIME),
            (0.27, 0.58, 0.21, CHALK),
            (0.105, -0.58, 0.22, WARM),
        ):
            g.beam(f(x + s * r, y + h, base + d), f(x, y + h + lift, base + d), w, mat, FAR)


def allegory(g, x, z, b, height, i, lod=MID):
    r = 0.14 * height
    g.box(x - r, z - r, x + r, z + r, b - 0.34, b + 0.12, LIME, FAR)
    robed(
        g,
        (x, z, b + 0.12),
        height,
        (-1 if i % 2 else 1) * (0.055 + 0.045 * (i % 4)),
        lean=(-1 if i % 3 == 0 else 1),
        reach=lod,
    )
    if i % 3 == 0:
        g.beam(
            (x - 0.27 * height, z + 0.07 * height, b + 0.12),
            (x - 0.25 * height, z + 0.09 * height, b + 0.93 * height),
            0.074,
            CHALK,
            lod,
        )
    elif i % 3 == 1:
        g.post(
            (x - 0.18 * height, z + 0.02 * height),
            0.064 * height,
            b,
            b + 0.4 * height,
            CHALK,
            lod,
            6,
        )


def portico(g, f, x, r, ground, spring, rise, n=5):
    pitch(g, f, x, ground - 0.1, r, spring, rise, PANEL, LIME, 12, 0.21)
    # Pin-like columns with illuminated transoms over the doors.
    door = ground + 6.01
    for i in range(n):
        pos = x - r + 2 * r * (i + 0.5) / n
        band(
            g,
            f,
            pos - r * 0.78 / n,
            pos + r * 0.78 / n,
            ground + 3.26,
            ground + 3.77,
            (14, (208, 166, 107)),
            0.39,
            MID,
        )
        band(
            g, f, pos - 0.087, pos + 0.087, ground, ground + 3.29, (43, (151, 142, 127)), 0.37, MID
        )
    from paris_eustache import arc

    arc(g, f, x, spring, r + 0.33, 0.281, 0.46, WARM, MID, 28, rise=rise + 0.33)
    arc(g, f, x, spring, r + 0.71, 0.193, 0.49, LIME, MID, 28, rise=rise + 0.73)
    for i in range(1, n):
        u = x - r + 2 * r * i / n
        g.beam(f(u, ground, 0.47), f(u, door, 0.47), 0.55, LIME, MID)
    for y in (door, door + 0.72, spring):
        g.beam(f(x - r, y, 0.33), f(x + r, y, 0.33), 0.4, STONE, FAR)
    for i in range(1, n * 2):
        u = 2.0 * i / (2 * n) - 1
        g.beam(
            f(x + u * r, door, 0.32),
            f(x + u * r, spring + rise * (1 - u * u) ** 0.5, 0.32),
            0.14,
            GIRDER,
            MID,
        )


def nord(g, h):
    b = h["street"]
    level = h["rail"]
    axis = -7.65
    a = side(101.15)
    f = offset(a, axis)
    # The west and east roofs are unequal. Retain the drop to each side
    # gallery instead of stretching the main pitch across all three spans.
    span(
        g, (axis, -90.16), (axis, 82.31), 68.06, h["valley"], h["ridge"], TEAL, SKY, LEAD, 13, level
    )
    for cx, w, crest in ((-54.61, 25.79, h["side_w"]), (47.08, 41.02, h["side_e"])):
        span(g, (cx, -90.08), (cx, 83.8), w, 36.64, crest, TEAL, SKY, LEAD, 13, level)
    for x1, x2 in ((-41.81, -41.55), (26.32, 26.58)):
        g.box(x1, -89.91, x2, 81.29, 36.52, h["valley"], PANEL, FAR)
        for k in range(14):
            z = -89.67 + k * 13.121
            g.beam((x1, z, 36.53), (x1, z, h["valley"]), 0.28, TEAL, MID)
    tracks(g, -55.65, 79.18, 218.91, level, 9, 13.75, (1, 3, 7))
    # Glazed northern screen above the open tracks.
    back = lambda u, y, d=0: (axis + u, -90.19 - d, y)
    g.tri(back(-34, 45.68), back(34, 45.68), back(0, h["ridge"]), SKY)
    glass_grid(g, back, -34, 34, 36.91, 45.69, 22, 3, SKY)
    for j in range(17):
        x = (j - 8) * 3.78
        g.beam(
            back(x, 45.42, 0.16),
            back(x, h["ridge"] - abs(x) * (h["ridge"] - 45.68) / 34, 0.16),
            0.19,
            TEAL,
            MID,
        )
    for u in (-34.0, 34.0):
        g.beam(back(u, 45.68, 0.22), back(0, h["ridge"], 0.22), 0.33, TEAL, FAR)
    # West and east annexes and the internal face of the concourse.
    g.box(-83.4, -90.47, -67.6, 88.62, b - 4, h["west"], STONE, cap=LEAD)
    g.box(67.72, 40, 120.17, 90.13, b - 4, h["east"], ZINC, cap=LEAD)
    g.box(95.97, 11.55, 120.09, 39.97, b - 3, h["east"] - 0.08, WARM, cap=SKY)
    g.box(68.08, 6.1, 92.88, 39.96, b - 1, h["side"], PANEL, cap=ZINC)
    elevated(g, west(-83.4), 25, -88, 7.02, b, h["west"], 5, 1)
    elevated(g, side(90.13), 9, 71, 5.39, b, h["east"])
    g.box(-87.91, 83.95, 71.88, 101.15, b - 3, 43.65, STONE, cap=LEAD)
    g.box(-41.92, 79.84, 26.56, 100.79, b - 3, h["colonnade"], STONE, cap=LEAD)
    # Screen beneath the apex. A thick return closes the pitch at both ends.
    for s in (-1, 1):
        g.quad(
            (axis + 34 * s, 79.86, 48.32),
            (axis + 34 * s, 101.15, 48.32),
            (axis, 101.15, 58.81),
            (axis, 79.86, 58.81),
            ZINC,
            FAR,
        )
    g.tri((axis - 34, 79.86, 48.32), (axis + 34, 79.86, 48.32), (axis, 79.86, 58.81), SKY)
    glass_grid(g, lambda u, y, d=0: (axis + u, 79.83 - d, y), -33.9, 33.9, b + 0.25, 47.79, 22, 5)
    pediment(g, f, 0, 34.0, 48.32, 10.49, -0.03)
    g.quad(f(-34, 43.61, 0), f(34, 43.61, 0), f(34, 48.35, 0), f(-34, 48.35, 0), STONE)
    portico(g, f, 0, 10.63, b, 42.55, 10.57, 6)
    dial(g, offset(f, 0, 0.53), 1.22, 43.68)
    for sign in (-1, 1):
        portico(g, f, sign * 26.44, 6.16, b, 40.5, 6.08, 4)
        for u, w in ((15.64, 7.19), (34.67, 3.8)):
            x = sign * u
            top = 54.61 if u < 20 else 49.52
            g.box(axis + x - 0.5 * w, 100.87, axis + x + 0.5 * w, 102.49, b - 1, top, STONE)
            q = offset(f, x, 1.34)
            pitch(g, q, 0, b + 2.56, w * 0.197, 39.28, 1.41, PANEL, WARM, 5)
            for s in (-1, 1):
                g.beam(
                    q(s * w * 0.36, b + 0.53, 0.18),
                    q(s * w * 0.36, top - 0.8, 0.18),
                    0.53,
                    LIME,
                    MID,
                    0.55,
                )
            for y in (b + 0.71, 43.0, top - 1.08, top):
                g.beam(q(-w * 0.54, y, 0.09), q(w * 0.54, y, 0.09), 0.83, LIME, FAR, 0.43)
            if u < 20:
                lettering(g, q, "NORD", top - 3.21, 0.295, 0.168, SHADE)
                from paris_eustache import arc

                arc(g, q, 0, top - 5.67, 1.0, 0.165, 0.43, LIME, MID, 16, True)
                for col in (-2.47, 2.47):
                    for step in (0.0, 0.161, 0.322):
                        g.beam(
                            q(col + step - 0.16, 43.73, 0.49),
                            q(col + step - 0.16, top - 3.54, 0.49),
                            0.087,
                            WARM,
                            CLOSE,
                        )
                    for r in (-0.354, 0.354):
                        arc(g, q, col + r, top - 3.34, 0.27, 0.11, 0.41, CHALK, MID, 10, True)
        start = 36.8 if sign > 0 else -59.55
        elevated(g, f, 5, start, 4.55, b, 43.61, 6.19, 2)
        c = -70.03 if sign < 0 else 69.08
        g.box(axis + c - 9.78, 90.41, axis + c + 9.78, 101.92, b - 2, 46.21, STONE)
        pediment(g, offset(f, c, 0.83), 0, 9.78, 46.18, h["pavilion"] - 46.18)
        roof(g, False, 90.43, 101.93, 9.78, 46.22, h["pavilion"], axis + c, LEAD)
        portico(g, offset(f, c, 0.77), 0, 6.26, b, 39.37, 5.53, 4)
    # Nine rooftop figures and fourteen smaller ones along the three bays.
    g.box(axis - 1.24, 98.2, axis + 1.24, 101.4, 57.85, 59.64, LIME)
    allegory(g, axis, 99.93, 59.64, h["pediment"] - 59.76, 1)
    for j, u in enumerate((-36, -33.5, -18.04, -13.59, 13.59, 18.04, 33.5, 36)):
        allegory(g, axis + u, 101.7, 54.89 if abs(u) < 20 else 49.79, 4.48, j)
    for j, u in enumerate(
        (-31.0, -28.0, -25.0, -22.0, -8.77, -5.22, -1.7, 1.7, 5.22, 8.77, 22.0, 25.0, 28.0, 31.0)
    ):
        allegory(g, axis + u, 102.14, b + 6.96, 2.38, j, CLOSE)


def est(g, h):
    from paris_ordres import vault

    b = h["street"]
    level = h["rail"]
    # Repeated island roofs from the lidar profile. A three-metre gap
    # separates the projections. It stays open down to platform level.
    tracks(g, -83.3, 136, 224.1, level, 13, 14.01, (1, 4, 10, 12))
    top = h["shed"]
    for i in range(13):
        x = -83.3 + 14.01 * i
        end = 135 if i < 4 or i > 9 else 119
        for sign in (-1, 1):
            v = x + sign * 5.31
            g.quad(
                (x, -88.41, top - 0.67), (x, end, top - 0.67), (v, end, top), (v, -88.41, top), ZINC
            )
            g.beam((v, -88.42, top), (v, end, top), 0.19, RIB, FAR)
            for s in range(-88, end, 9):
                g.beam((x, s, top - 0.66), (v, s, top + 0.02), 0.105, GIRDER, MID)
        for k in range(-83, end, 17):
            g.post((x, k), 0.147, level + 0.36, top - 0.64, TEAL, FAR, 6)
            for sign in (-1, 1):
                g.beam((x, k, top - 1.81), (x + 3.68 * sign, k, top - 0.43), 0.147, TEAL, MID)
            g.beam(
                (x - 0.62, k - 2.42, top - 0.96),
                (x - 0.62, k + 2.42, top - 0.96),
                0.126,
                TICKET,
                CLOSE,
            )
    # Long transverse concourse and the glazed strip between the two wings.
    g.box(-101.42, 136.02, 99.36, 175.23, b - 6, 29.03, STONE)
    glass_grid(g, lambda u, y, d=0: (u, 136.02 - d, y), -89, 91, level + 0.16, 28.32, 45, 2)
    span(g, (-99.36, 161.59), (98.93, 161.59), 27.55, 29.12, h["transept"], GIRDER, SKY, ZINC, 23)
    g.box(-31.84, 188.03, 28.61, 212.38, b - 0.76, h["minor"], WARM, cap=SKY)
    for i in range(8):
        x = -29.3 + 7.82 * i
        g.beam((x, 188.13, h["minor"] + 0.09), (x, 212.33, h["minor"] + 0.09), 0.196, TEAL, FAR)
    # Flanking administrative blocks and stone link, with a true recess
    # behind the long street loggia.
    g.box(-44.79, 211.76, 39.89, 228.18, b - 3, h["gallery"] - 2.01, STONE)
    roof(g, True, -44.71, 39.79, 8.29, h["gallery"] - 2, h["gallery"], 219.98, ZINC)
    elevated(g, side(228.18), 17, -44.65, 4.96, b, h["gallery"] - 2, 7.36, 2)
    for x1, x2 in ((-44.8, -31.97), (28.69, 39.63)):
        g.box(x1, 175.35, x2, 211.59, b - 4, h["gallery"] - 2.24, LIME, cap=ZINC)
        roof(
            g,
            False,
            175.35,
            211.59,
            (x2 - x1) * 0.5,
            h["gallery"] - 2.12,
            h["gallery"],
            (x1 + x2) * 0.5,
            ZINC,
        )
    for i, c in enumerate((-59.94, 54.92)):
        x1, x2 = (-99.1, -74.98) if not i else (69.81, 91.74)
        t = h["west"] if not i else h["east"]
        e = h["west_gable"] if not i else h["east_gable"]
        g.box(x1, 175.55, x2, 233.23, b - 6, 36.16, STONE)
        roof(
            g,
            False,
            175.49,
            233.37,
            (x2 - x1) * 0.5,
            36.19,
            h["gallery"] + 0.41,
            (x1 + x2) * 0.5,
            LEAD,
        )
        elevated(g, side(233.23), 5, x1 + 0.14, (x2 - x1 - 0.28) / 5, b, 36.19, 7.05)
        # One clock and one stone figure per end pavilion.
        g.box(c - 14.68, 175.87, c + 14.68, 219.04, b - 5, 36.91, STONE)
        roof(g, False, 175.76, 218.63, 14.73, 36.96, t, c, ZINC)
        f = offset(side(219.04), c)
        pediment(g, f, 0, 14.72, 36.91, t - 36.91, 0.013)
        pitch(g, f, 0, b + 4.62, 11.31, 29.54, 8.21, SKY, TEAL, 13, 0.157)
        # Radiating spokes of the glazed lunette.
        for j in range(1, 14):
            theta = j * pi / 14
            g.beam(
                f(0, 29.54, 0.389),
                f(11.25 * cos(theta), 29.54 + 8.15 * sin(theta), 0.389),
                0.176,
                TEAL,
                MID,
            )
        dial(g, offset(f, 0, 0.49), 1.81, 30.26)
        g.box(c - 1.52, 217.27, c + 1.52, 219.57, t - 0.76, t + 0.37, STONE)
        allegory(g, c, 218.35, t + 0.37, max(e - t - 0.51, 2.95), i)
        lettering(g, f, "GARE DE L EST", b + 7.43, 0.201, 0.61, CHALK)
        glass_grid(g, f, -13.7, 13.7, b, b + 4.54, 10, 2, PANEL, TEAL, 0.183)
        for j in range(5):
            u = (j - 2) * 5.35
            band(g, f, u - 2.21, u + 2.21, b + 3.42, b + 3.89, (14, (208, 149, 67)), 0.26, MID)
        for y in (b + 4.88, b + 5.33):
            g.beam(f(-14.65, y, 0.41), f(14.65, y, 0.41), 0.45, CHALK, MID)
    # Covered pavement. Free corridor extends 4 to 7 m behind the arcade.
    y = h["marquise"]
    front = side(234.84)
    g.box(-75.82, 228.22, 70.67, 234.92, y - 0.33, y, LIME, FAR, LEAD, True)
    for x in (-59.94, 54.92):
        g.box(x - 14.61, 219.22, x + 14.61, 228.11, y - 0.36, y - 0.025, WARM, FAR, SKY, True)
    pitchstep = 5.39
    for i in range(28):
        x = -75.39 + i * pitchstep
        g.box(x - 0.365, 233.76, x + 0.365, 234.84, b - 3.52, y - 0.34, STONE)
        if i < 27:
            vault(
                g,
                front,
                x + pitchstep * 0.5,
                b + 6.01,
                pitchstep * 0.5 - 0.365,
                2.37,
                y - 0.341,
                1.08,
                STONE,
                9,
            )
        g.box(x - 0.48, 233.73, x + 0.48, 234.97, b + 5.73, b + 6.08, LIME, MID)
    g.beam(front(-75.74, y - 0.21, 0.15), front(70.51, y - 0.21, 0.15), 0.53, LIME, FAR)
