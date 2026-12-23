"""West wing of the former town hall on place du Louvre.

The archive retains the rear courtyard. On the square a lower civic gable
faces the church across the belfry. The front loggia has three round arches.
"""

import itertools
from math import cos, pi, sin

import numpy as np
from paris_auxerrois import LEAD, MORTAR, OAK, SLATE, balustrade, wheel
from paris_eustache import arc, arch
from paris_halles_mesh import CLOSE, FAR, IRON, LIME, MID, STONE, WARM
from paris_industrial import lathe
from paris_statues import robed

PANE = (19, (79, 91, 98))
IVORY = (0, (231, 220, 199))
# Keep the rear of the wing incl. both courtyard walls starting at 17 m.
WEST = (-0.84, -17.74, 16.02, 17.81)


def entrance(g, s):
    step, deck = s["step"], s["porch"]
    axis = s["roof"][2]

    def face(x, h, d=0):
        return 0.406 - d, axis + x, h

    def door(x, h, d=0):
        return 5.314 - d, axis + x, h

    for j in range(4):
        g.box(
            -1.72 + j * 0.427,
            axis - 11.19 + j * 0.01,
            5.48,
            axis + 11.19 - j * 0.01,
            7.21,
            step - 0.139 * (3 - j),
            WARM,
        )
    g.box(
        0.243,
        axis - 11.17,
        5.38,
        axis + 11.17,
        deck - 0.528,
        deck,
        STONE,
        cap=LEAD,
        bottom=True,
    )
    # Blind end bays, each with a pair of tall windows. The centre
    # openings are solid only above the arch and at the rear doors.
    for sign in (-1, 1):
        a, b = sorted((sign * 11.11, sign * 6.92))
        g.box(0.404, axis + a, 5.351, axis + b, step - 0.053, deck - 0.485, STONE)
        for t in (8.12, 9.73):
            arch(
                g,
                face,
                sign * t,
                step + 0.508,
                13.43,
                0.616,
                PANE,
                divisions=2,
                tracery=False,
            )
    for i, m in enumerate((-4.622, 0, 4.622)):
        r = 2.178 if i == 1 else 1.674
        spring = 13.22 if i == 1 else 12.693
        arch(
            g, door, m, step + 0.013, spring, r - 0.123, OAK, divisions=2, tracery=False
        )
        for t in np.linspace(-r + 0.437, r - 0.437, 6):
            g.beam(
                door(m + t, step + 0.12, 0.103),
                door(m + t, spring - 0.434, 0.103),
                0.043,
                IRON,
                CLOSE,
            )
        for d in (0.31, 0.191):
            arc(
                g,
                face,
                m,
                spring,
                r + (0.168 if d < 0.3 else 0),
                0.163,
                d,
                LIME if d > 0.3 else WARM,
                MID,
                16,
            )
        pts = [(m + r * cos(a), spring + r * sin(a)) for a in np.linspace(0, pi, 17)]
        for (x, y), (X, Y) in itertools.pairwise(pts):
            for d in (0, -0.975):
                g.quad(
                    face(x, y, d),
                    face(X, Y, d),
                    face(X, deck - 0.495, d),
                    face(x, deck - 0.495, d),
                    STONE,
                )
            g.quad(
                face(x, y), face(X, Y), face(X, Y, -0.975), face(x, y, -0.975), MORTAR
            )
    for sign in (-1, 1):
        for t, r in [(2.566, 0.389), (6.633, 0.349), (10.843, 0.263)]:
            z = axis + sign * t
            g.box(0.371, z - r, 1.428, z + r, step - 0.13, deck - 0.477, STONE)
            lathe(
                g,
                0.301,
                z,
                [
                    (step - 0.115, r * 1.234),
                    (step + 0.41, r * 1.24),
                    (step + 0.603, r),
                    (13.006, r * 0.882),
                    (13.313, r * 1.254),
                    (13.51, r * 1.191),
                ],
                LIME,
                FAR,
                10,
            )
            g.box(-0.135, z - 0.377, 0.572, z + 0.377, 13.517, deck + 0.242, LIME)
        for z in (axis + sign * 7.77, axis + sign * 10.763):
            g.box(0.103, z - 0.187, 1.031, z + 0.187, deck - 0.011, deck + 1.267, STONE)
    for y, h, mat in [
        (deck - 1.386, 0.174, WARM),
        (deck - 0.487, 0.263, LIME),
        (deck - 0.046, 0.144, LIME),
    ]:
        g.box(0.017, axis - 11.286, 0.647, axis + 11.286, y, y + h, mat)
    balustrade(g, (0.114, axis - 11.088), (0.114, axis + 11.088), deck + 0.052, 0.99)


def wings(g, s):
    axis = s["roof"][2]
    y = s["cornice"]
    x = 5.314
    # Join to the retained rear wing a few centimetres beyond the cut.
    g.box(x, -17.74, 16.065, 17.81, 7.18, y - 0.04, STONE)

    def face(t, h, d=0):
        return x - d, t, h

    for sill, h, extend in [
        (8.54, 0.291, 0.324),
        (15.454, 0.334, 0.324),
        (y - 0.92, 0.21, 0.214),
        (y - 0.31, 0.414, 0.48),
    ]:
        # Two returns terminate at the piers flanking the wheel window.
        # A continuous cornice here would run across the glazing.
        for lo, hi in ((-17.81, axis - 5.01), (axis + 5.01, 17.942)):
            g.box(x - extend, lo, x + 0.281, hi, sill, sill + h, LIME)
    for sign in (-1, 1):
        for off in (7.94, 11.115, 14.286, 17.471):
            z = axis + sign * off
            if abs(z) > 17.34:
                continue
            if off > 12:
                arch(g, face, z, 9.071, 13.122, 0.876, PANE, divisions=2, tracery=False)
            arch(g, face, z, 16.297, 20.33, 0.931, PANE, divisions=2, tracery=False)
            g.beam(
                face(z - 0.984, 19.718, 0.181),
                face(z + 0.984, 19.718, 0.181),
                0.121,
                IVORY,
                MID,
            )
            for k in (-1, 1):
                g.box(
                    x - 0.371,
                    z + 1.389 * k - 0.133,
                    x + 0.129,
                    z + 1.389 * k + 0.133,
                    15.891,
                    y - 0.563,
                    LIME,
                    MID,
                )
            g.box(
                x + 0.112,
                z - 0.836,
                x + 2.056,
                z + 0.836,
                y + 0.072,
                25.565,
                WARM,
                cap=LEAD,
            )

            def window(u, h, d=0, z=z):
                return x + 0.111 - d, z + u, h

            arch(
                g, window, 0, y + 0.183, 24.791, 0.538, PANE, divisions=2, tracery=False
            )
            arc(g, window, 0, 24.889, 0.717, 0.243, 0.277, STONE, MID)
            if off < 12 or sign == 1:
                g.tri(
                    window(-0.956, 25.51, 0.172),
                    window(0.956, 25.51, 0.172),
                    window(0, 26.043, 0.172),
                    LIME,
                )
    for a, b in itertools.pairwise(
        [(x - 0.125, y - 0.072), (6.32, 26.063), (13.218, 27.292), (16.047, 26.39)]
    ):
        g.quad(
            (a[0], -17.784, a[1]),
            (a[0], 17.903, a[1]),
            (b[0], 17.903, b[1]),
            (b[0], -17.784, b[1]),
            SLATE,
        )
        for z in (-17.784, 17.903):
            g.quad(
                (a[0], z, y - 0.09),
                (b[0], z, y - 0.09),
                (b[0], z, b[1]),
                (a[0], z, a[1]),
                WARM,
            )
    for z in (-17.74, 17.81):

        def side(t, h, d=0, z=z):
            return t, z + np.sign(z) * d, h

        for t in (7.666, 10.718, 13.756):
            for low, high in ((9.025, 13.084), (16.33, 20.4)):
                arch(g, side, t, low, high, 0.791, PANE, divisions=2, tracery=False)
        for h in (15.65, y - 0.232):
            g.beam(side(5.169, h), side(16.032, h), 0.494, LIME, MID, 0.327)


def frontage(g, s):
    peak, slope, axis = s["roof"]
    entrance(g, s)
    wings(g, s)
    half = 4.681
    eave = peak - slope * half

    def front(t, h, d=0):
        return 5.002 - d, axis + t, h

    g.box(5.002, axis - half, 13.97, axis + half, 17.324, eave, STONE)
    g.tri(front(-half, eave), front(half, eave), front(0, peak), LIME)
    g.tri(
        (13.964, axis - half, eave),
        (13.964, axis + half, eave),
        (13.964, axis, peak),
        STONE,
    )
    for sign in (-1, 1):
        z = axis + sign * 5.511
        g.quad(
            front(0, peak),
            front(sign * half, eave),
            (13.967, axis + sign * half, eave),
            (13.967, axis, peak),
            SLATE,
        )
        g.beam(
            front(sign * 4.848, eave - 0.271, 0.124),
            front(0, peak + 0.162, 0.124),
            0.373,
            WARM,
            FAR,
        )
        g.box(4.513, z - 1.127, 8.35, z + 1.127, 17.421, 31.43, STONE, cap=LEAD)
        for y in (18.439, 20.323, 25.843, 28.281, 31.344):
            g.box(4.167, z - 1.252, 8.443, z + 1.252, y - 0.196, y + 0.072, LIME)
        for t in (-0.876, 0.876):
            g.post((4.471, z + t), 0.164, 18.05, 28.052, LIME, MID, 6)
        g.box(4.031, z - 0.467, 4.687, z + 0.467, 20.241, 20.674, WARM)
        robed(g, (4.204, z, 20.633), 2.289, pi / 2, lean=sign, reach=MID)
        g.tri(
            (4.229, z - 0.92, 23.041),
            (4.229, z + 0.921, 23.041),
            (4.229, z, 23.722),
            LIME,
        )
        balustrade(g, (4.53, z - 1.082), (4.53, z + 1.082), 31.412, 0.397)
    wheel(g, front, 0, 23.143, 4.159, 10)
    wheel(g, front, 0, 31.829, 1.128, 5)
    balustrade(g, (4.756, axis - 4.472), (4.756, axis + 4.472), 28.576, 0.87)
    g.post((5.64, axis), 0.271, peak - 0.174, peak + 0.684, LIME, FAR)
    robed(g, (5.64, axis, peak + 0.675), s["finial"] - peak - 0.675, pi / 2, reach=MID)
