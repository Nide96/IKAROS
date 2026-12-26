"""Sentier, rue des Petits-Carreaux, line 3. Above-pavement ironwork only.

Photographic references, inspected as views, no photo or plan embedded:
* L'Art nouveau, front view towards the staircase. Low Guimard cartouches,
  flared stone cheeks, descending black handrail and blue name at the lintel.
  https://lartnouveau.com/artistes/guimard/metro/sentier/1met_sent1.jpg
* Emma Cunningham-Bradshaw, Touchstone Gallery, French Connections, part 1
  (13 December 2023), first Sentier view. Side-mounted carriage, cream
  nameplate, curved crown and returns on the Art Nouveau railing.
  https://www.touchstonegallery.com/blog-all/french-connections-part-1
* https://www.ratp.fr/vos-lignes/vos-stations/sentier (access 2, line 3).

The dimensions, patina and stylised diagram replacing the advert are artistic
estimates. Local u follows the descending stairs. +v is the left side looking
down. Keep the central 2.64 m completely open to the rear edge at u=5.45 m.
"""

from math import cos, pi, sin, tau

import shapely as sh
from paris_cite_letters import inscription
from paris_halles_mesh import CLOSE, FAR, TRIM, circle, pieces, sides
from paris_industrial import disc, loft

CAST = (32, (51, 91, 77))
JADE = (32, (82, 124, 101))
SHADOW = (32, (42, 63, 53))
RAIL = (32, (44, 44, 39))
STONE = (21, (178, 163, 147))
RIM = (21, (211, 199, 175))
WHITE = (0, (223, 225, 215))
LIGHT = (14, (167, 174, 167))
OCHRE = (0, (211, 182, 109))
LINE = (0, (152, 144, 56))
INK = (0, (27, 38, 63))


def _post(g, u, v, terminal=False):
    # The cast foot swells at pavement height and again above the grip.
    profile = (
        (0.267, 0.101),
        (0.345, 0.077),
        (0.419, 0.041),
        (0.874, 0.034),
        (0.913, 0.069),
        (0.954, 0.052),
    )
    rings = [[(x, z, y) for x, z in circle((u, v), r, 6, pi / 6)] for y, r in profile]
    loft(g, rings, CAST, FAR)
    for sign in (-1, 1):
        g.strips([(u, v + sign * r, y) for y, r in profile[:4]], 0.023, JADE, CLOSE)
    size = 1.15 if terminal else 0.77
    # Leaf tips on the intermediate uprights. The two leading posts end
    # in a rounded bell with a small fluted tip.
    if terminal:
        loft(
            g,
            [
                [(x, z, y) for x, z in circle((u, v), r, 8)]
                for y, r in (
                    (0.93, 0.048),
                    (1.144, 0.063),
                    (1.179, 0.122),
                    (1.235, 0.041),
                    (1.295, 0.019),
                )
            ],
            JADE,
            FAR,
            cap=True,
        )
    else:
        g.beam((u, v, 0.952), (u, v, 1.128), 0.047, CAST, FAR)
    for sign in (-1, 1):
        g.strips(
            [
                (u, v, 0.914),
                (u + 0.038 * sign * size, v, 1.031),
                (u + 0.065 * sign * size, v, 1.098),
                (u + 0.022 * sign * size, v, 1.14),
            ],
            0.024,
            JADE,
            CLOSE,
        )


def _cartouche(g, a, b):
    # Cast panel with a true oval opening. A curled leaf wraps around either
    # end of the opening. The silhouette stays resident, ribs appear nearby.
    u, v = a
    x, z = b[0] - u, b[1] - v
    span = abs(x) + abs(z)

    def p(t, y, d=0):
        return u + t * x - d * z / span, v + t * z + d * x / span, y

    for h in (0.413, 0.856):
        g.beam(p(0.015, h), p(0.985, h), 0.041, SHADOW, FAR)
    arch = [p(j / 6, 0.872 + 0.205 * sin(pi * j / 6) ** 0.58) for j in range(7)]
    g.strips(arch, 0.044, CAST, FAR)
    for side in (-1, 1):
        g.strips(
            [
                p(0.5 + side * s, h)
                for s, h in (
                    (0.475, 0.856),
                    (0.411, 0.916),
                    (0.386, 0.91),
                    (0.381, 0.876),
                )
            ],
            0.026,
            JADE,
            CLOSE,
        )
    # The superellipse leaves a dark rim and a noticeably wider middle.
    outline, hole = [], []
    for i in range(16):
        t = i * tau / 16
        ct, st = cos(t), sin(t)

        def curve(q):
            return q * abs(q) ** (-0.52) if abs(q) > 1.0e-6 else 0

        outline.append((0.5 + 0.399 * curve(ct), 0.633 + 0.222 * curve(st)))
        hole.append((0.5 + 0.218 * ct, 0.633 + 0.142 * st))
    # Perforate the small side lobes too. The 3 openings pass light in
    # every LOD. The thickness of the casting appears on approach.
    apertures = [hole] + [
        [
            (
                0.5 + side * (0.307 + 0.05 * cos(t * tau / 8)),
                0.648 + 0.068 * sin(t * tau / 8),
            )
            for t in range(8)
        ]
        for side in (-1, 1)
    ]
    for tri in pieces(sh.Polygon(outline, apertures)):
        g.tri(*(p(*q) for q in tri), CAST, FAR)
    for loop in apertures:
        for c, d in sides(loop):
            g.quad(
                p(*c, -0.017), p(*d, -0.017), p(*d, 0.017), p(*c, 0.017), SHADOW, CLOSE
            )
    for side in (-1, 1):

        def at(t, h, d, side=side):
            return p(0.5 + side * t, h, d)

        for chain in (
            (
                (0.009, 0.677),
                (0.064, 0.752),
                (0.132, 0.783),
                (0.224, 0.787),
                (0.318, 0.74),
                (0.334, 0.648),
                (0.301, 0.56),
                (0.245, 0.532),
                (0.209, 0.564),
            ),
            ((0.06, 0.617), (0.117, 0.658), (0.166, 0.744), (0.242, 0.794)),
        ):
            g.strips([at(t, h, 0) for t, h in chain], 0.03, JADE, TRIM)


def _cheek(g, s):
    # A rounded nose meets the straight coping, with the top and the end
    # of each stone entirely within the reserved 30 cm strip.
    v = s * 1.47
    nose = [
        (0.151 + 0.145 * cos(i * pi / 8), v + 0.143 * sin(i * pi / 8))
        for i in range(4, 13)
    ]
    g.solid(nose + [(5.478, v - 0.143), (5.478, v + 0.143)], 0, 0.257, STONE, cap=RIM)
    g.box(0.156, v - 0.139, 5.477, v + 0.139, 0.252, 0.293, RIM)
    pins = [(0.187 + j * (5.6 - 0.187) / 5, v) for j in range(6)]
    for i, point in enumerate(pins):
        _post(g, *point, terminal=i == 0)
        if i:
            _cartouche(g, pins[i - 1], point)
            if i < 5:
                g.wall(
                    (point[0] - 0.008, v + 0.144 * s),
                    (point[0] + 0.008, v + 0.144 * s),
                    0.007,
                    0.251,
                    SHADOW,
                    TRIM,
                )
    # The handrail continues below grade in the stair model. Here it ends
    # where its centre is 24 mm above the pavement.
    z = s * 1.351
    g.strips([(0.19, z, 0.979), (0.53, z, 0.979), (2.19, z, 0.024)], 0.039, RAIL, FAR)
    for x, h in ((0.21, 0.971), (1.105, 0.649), (2.072, 0.092)):
        g.beam((x, z, h), (x, v, h), 0.028, RAIL, CLOSE)


def _lintel(g):
    g.box(5.476, -1.613, 5.745, 1.613, 0, 0.314, STONE, cap=RIM)
    g.box(5.474, -1.319, 5.484, 1.319, 0.008, 0.307, WHITE)
    g.wall((5.471, 0.712), (5.471, -0.129), 0.036, 0.233, SHADOW)
    for i in range(4):
        h = 0.063 + i * 0.044
        for z in (0.153, 0.538):
            g.wall(
                (5.468, z + 0.133),
                (5.468, z - 0.114 + 0.012 * i),
                h,
                h + 0.009,
                WHITE,
                TRIM,
            )
    g.wall((5.468, -0.301), (5.468, -1.097), 0.023, 0.247, INK)
    inscription(
        g,
        lambda a, x, h: (x, -0.699 - a, h),
        "SENTIER",
        0.092,
        5.458,
        0.019,
        LIGHT,
        CLOSE,
    )
    disc(g, (5.468, -0.216, 0.135), (-1, 0, 0), 0.071, LINE, CLOSE, 12)
    inscription(
        g, lambda a, x, h: (x, -0.216 - a, h), "3", 0.099, 5.458, 0.018, WHITE, TRIM
    )


def _board(g):
    # Unlike a tall "Métropolitain" entrance, the name and map are parallel
    # to the steps, anchored to the side railing on two swan-neck brackets.
    u, v = 3.29, 1.442
    for side in (-1, 1):
        g.strips(
            [
                (u + side * x, v, y)
                for x, y in (
                    (0.583, 0.285),
                    (0.583, 1.171),
                    (0.606, 1.32),
                    (0.719, 1.47),
                    (0.766, 1.584),
                    (0.766, 2.573),
                    (0.738, 2.798),
                    (0.669, 2.949),
                    (0.601, 3.027),
                )
            ],
            0.053,
            CAST,
            FAR,
        )
        g.beam(
            (u + side * 0.584, v, 0.421),
            (u + side * 0.584, 1.48, 0.421),
            0.043,
            JADE,
            FAR,
        )
    g.box(u - 0.761, v - 0.039, u + 0.761, v + 0.039, 1.55, 2.854, SHADOW, bottom=True)
    for h in (1.589, 2.783):
        g.beam((u - 0.75, v, h), (u + 0.75, v, h), 0.096, CAST, FAR)
    for s in (-1, 1):
        # The inside and street faces read in opposite directions.
        def p(x, h, out, s=s):
            return u - s * x, v + s * out, h

        g.quad(
            p(-0.715, 1.645, 0.042),
            p(0.715, 1.645, 0.042),
            p(0.715, 2.731, 0.042),
            p(-0.715, 2.731, 0.042),
            WHITE,
            CLOSE,
        )
        # Original graphic evoking interchanges and a local street plan.
        # It is deliberately not a reconstruction of a network map.
        for j in range(6):
            h = 1.714 + j * 0.153
            g.wall(
                p(-0.67, h, 0.045)[:2],
                p(0.67, h, 0.045)[:2],
                h,
                h + 0.007,
                (0, (172, 177, 166)),
                TRIM,
            )
        for j, mat in enumerate((LINE, (0, (142, 80, 74)), (0, (86, 123, 144)))):
            points = (
                (
                    (-0.65, 2.43),
                    (-0.39, 2.43),
                    (-0.17, 2.21),
                    (0.25, 2.21),
                    (0.53, 1.93),
                    (0.655, 1.93),
                ),
                ((-0.426, 1.704), (-0.426, 1.995), (-0.17, 2.21), (-0.17, 2.62)),
                (
                    (-0.638, 1.787),
                    (0.034, 1.787),
                    (0.25, 1.997),
                    (0.25, 2.21),
                    (0.665, 2.62),
                ),
            )[j]
            g.strips([p(x, h, 0.051 + 0.006 * j) for x, h in points], 0.014, mat, TRIM)
        for x in (-0.17, 0.25):
            disc(g, p(x, 2.21, 0.074), (0, s, 0), 0.034, INK, TRIM, 8)
            disc(g, p(x, 2.21, 0.077), (0, s, 0), 0.021, WHITE, TRIM, 8)
        g.wall(p(-0.706, 0, 0.067)[:2], p(0.706, 0, 0.067)[:2], 2.804, 3.091, OCHRE)
        inscription(
            g,
            lambda x, d, h: p(x * 0.74 - 0.15 * (h - 2.95), h + 0.139 * x * x, d),
            "SENTIER",
            2.862,
            0.091,
            0.034,
            SHADOW,
            CLOSE,
        )
        for x in (-0.559, 0.559):
            inscription(
                g,
                lambda a, d, h, x=x: p(a + x, h, d),
                "LIGNE",
                2.983,
                0.090,
                0.0078,
                SHADOW,
                TRIM,
            )
            inscription(
                g,
                lambda a, d, h, x=x: p(a + x, h, d),
                "3",
                2.862,
                0.09,
                0.024,
                SHADOW,
                TRIM,
            )
    g.box(u - 0.716, v - 0.055, u + 0.716, v + 0.055, 2.79, 3.111, CAST, bottom=True)
    crown = [
        (u + 0.762 * cos(j * pi / 14), v, 2.764 + 0.598 * sin(j * pi / 14))
        for j in range(15)
    ]
    g.strips(crown, 0.031, JADE, CLOSE)
    g.beam((u, v, 3.11), (u, v, 3.342), 0.036, CAST, FAR)
    g.box(
        u - 0.175, v - 0.085, u + 0.175, v + 0.085, 3.149, 3.267, JADE, FAR, bottom=True
    )
    g.box(
        u - 0.14,
        v - 0.076,
        u + 0.14,
        v + 0.076,
        3.131,
        3.151,
        LIGHT,
        CLOSE,
        bottom=True,
    )


def entourage(g):
    """Emit the fixed parapets, cartouches, map case and lintel at Y >= 0."""
    _lintel(g)
    for sign in (-1, 1):
        _cheek(g, sign)
    for j in range(3):
        a, b = (5.6, -1.47 + 0.98 * j), (5.6, -1.47 + 0.98 * (j + 1))
        if j:
            _post(g, *a)
        _cartouche(g, a, b)
    _board(g)
