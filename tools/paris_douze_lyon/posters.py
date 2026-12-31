"""Small travel prints behind glass. Original cut-paper silhouettes, no raster atlas."""

import itertools

from paris_cite_letters import GLYPHS
from paris_douze_lyon.carving import COPPER, NEAR, ellipse, line
from paris_statues import panel


def travel_print(g, wall, offset, theme):
    # Local drawing in metres. Thin layers keep the printed colours aligned at grazing angles.
    def p(x, d, y):
        return wall(x + offset, 0.164 + d * 0.0021, y + 12.945)

    # Material 14 is emissive without registering a street light. Material 7 is reserved for bulbs.
    def ink(rgb):
        return (14, rgb)

    def shape(depth, colour, *points):
        for i in range(1, len(points) - 1):
            g.tri(
                *(p(x, depth, y) for x, y in (points[0], points[i], points[i + 1])),
                colour,
                NEAR,
            )

    def band(y0, y1, depth, colour):
        panel(g, p, -0.596, 0.596, depth, y0, y1, colour, NEAR)

    dusk = ink((14, 33, 54))
    cream = ink((144, 126, 91))
    yellow = ink((158, 109, 39))
    coral = ink((147, 53, 28))
    olive = ink((22, 52, 48))
    snow = ink((151, 148, 127))
    word, sky, sea, mountain = (
        ("NICE", (69, 120, 139), (31, 94, 106), (75, 96, 93)),
        ("ANNECY", (148, 97, 77), (40, 84, 99), (83, 87, 111)),
        ("ALPES", (42, 84, 122), (100, 123, 129), (137, 79, 45)),
    )[theme]
    trim = [(-0.646, 0.646, 0.0, 2.128, COPPER), (-0.618, 0.618, 0.028, 2.10, cream)]
    for depth, (x0, x1, y0, y1, colour) in enumerate(trim):
        panel(g, p, x0, x1, depth, y0, y1, colour, NEAR)
    band(0.056, 0.444, 2, dusk)
    band(0.444, 2.073, 2, ink(sky))
    ellipse(
        g,
        p,
        0.256 if theme != 1 else -0.228,
        3,
        1.694,
        0.205,
        0.205,
        yellow,
        NEAR,
        n=16,
    )
    band(0.444, 1.06, 5, ink(sea))
    for j in range(3):
        y = 0.566 + j * 0.136
        x = -0.247 + j * 0.223
        panel(g, p, x - 0.171, x + 0.158, 6, y, y + 0.015, cream, NEAR)
    if theme == 0:
        shape(
            4,
            ink(mountain),
            (-0.596, 1.035),
            (-0.596, 1.583),
            (-0.372, 1.366),
            (0.21, 1.034),
        )
        shape(
            7, olive, (-0.596, 1.046), (-0.596, 1.378), (-0.142, 1.216), (0.353, 1.046)
        )
        shape(8, cream, (-0.596, 0.444), (-0.596, 0.773), (0.333, 0.444))
        for i in range(3):
            x = -0.47 + i * 0.146
            y = 0.89 - i * 0.107
            shape(9, olive, (x - 0.057, 0.444), (x, y + 0.541), (x + 0.063, 0.444))
            shape(
                10,
                olive,
                (x - 0.052, 0.449),
                (x - 0.039, y + 0.19),
                (x + 0.038, y + 0.17),
                (x + 0.056, 0.449),
            )
    else:
        for i, (l, r, t, h) in enumerate(
            [
                (-0.596, 0.361, -0.302, 1.589),
                (-0.427, 0.596, 0.044, 1.881),
                (0.116, 0.596, 0.431, 1.507),
            ]
        ):
            base = 1.054
            shape(
                4 + i * 2,
                ink(mountain) if i != 2 else dusk,
                (l, base),
                (t, h),
                (r, base),
            )
            shape(
                5 + i * 2,
                snow,
                (t, h),
                (0.64 * t + 0.36 * r, 0.64 * h + 0.36 * base),
                (t - 0.034, h - 0.148),
            )
        shape(9, olive, (-0.596, 1.071), (-0.596, 1.408), (0.011, 1.071))
        if theme == 2:
            shape(
                10,
                snow,
                (-0.596, 0.444),
                (-0.596, 1.031),
                (0.596, 0.579),
                (0.596, 0.444),
            )
            for x, h in [(-0.36, 0.812), (-0.12, 0.571), (0.331, 0.498)]:
                shape(11, olive, (x - 0.149, 0.444), (x, 0.444 + h), (x + 0.149, 0.444))
                shape(12, dusk, (x - 0.115, 0.444), (x, 0.335 + h), (x, 0.444))
    if theme != 2:
        # Sails and hull against the lake or Mediterranean.
        shape(10, snow, (0.184, 0.815), (0.184, 1.347), (0.463, 0.815))
        shape(10, coral, (0.16, 0.815), (0.16, 1.249), (-0.052, 0.815))
        shape(11, dusk, (-0.073, 0.789), (0.492, 0.789), (0.382, 0.698), (0.041, 0.698))
    # Flat lettering prevents deep edge-on spikes on approach.
    for i, letter in enumerate(word):
        for path in GLYPHS[letter]:
            points = [
                (
                    (5 * (i - len(word) * 0.5) + 1 + int(t[0])) * 0.038,
                    0.148 + int(t[1]) * 0.05,
                )
                for t in path.split()
            ]
            for a, b in itertools.pairwise(points):
                line(g, p, *a, *b, 4, 0.024, cream, NEAR)
