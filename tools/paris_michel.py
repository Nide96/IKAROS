"""Saint-Michel. Recessed conch, Davioud elevation and original bronze studies.

In the frame of the north wall, -v points towards the bridge. The rock,
feathers and two different figures are interpreted from the photographs,
not computed from returns hidden behind the cornice.
"""

import itertools
from math import cos, pi, sin, tau

import numpy as np
import shapely as sh
from paris_archange import BRONZE, DARK, angel, chimera
from paris_cite_letters import inscription
from paris_eustache import arc
from paris_fontaines import POOL, SHEET, jet, rim
from paris_fronton import cartouche, children, supporters, virtue
from paris_halles_mesh import CLOSE, FAR, LIME, MID, SHADE, STONE, WARM, circle
from paris_industrial import disc, lathe, loft, pipe
from paris_statues import frame, head
from paris_stravinsky import water_plane

PINK = (44, (213, 166, 159), 225)
MARBLE = (21, (179, 142, 123))
PALE = (0, (228, 217, 198))
BLACK = (0, (68, 73, 71))
MEDAL = (44, (177, 145, 98))
ZINC = (4, (115, 123, 136))


def conch(g, s):
    # Recessed half cylinder and quarter dome. Share spring line vertices.
    r = 2.372
    sill = s["sill"]
    spring = s["arch"] - 3.74

    def point(a, t):
        return r * cos(a) * cos(t), -0.14 + 1.93 * sin(a) * cos(t), spring + r * sin(t)

    angles = np.linspace(0, pi, 21)
    for a, b in itertools.pairwise(angles):
        p, q = point(a, 0), point(b, 0)
        g.wall(p[:2], q[:2], sill - 0.25, spring, WARM)
        for y in np.linspace(sill + 0.31, spring - 0.36, 5):
            g.wall(
                (p[0] * 0.987, p[1] - 0.02),
                (q[0] * 0.987, q[1] - 0.02),
                y,
                y + 0.077,
                SHADE,
                CLOSE,
            )
    rings = [[point(a, t) for a in angles] for t in np.linspace(0, pi / 2, 10)]
    loft(g, rings, WARM, FAR, closed=False)
    for a, b in itertools.pairwise(angles):
        a, b = point(a, 0)[0], point(b, 0)[0]

        def height(x):
            return spring + (max(0, r * r - x * x)) ** 0.5

        g.quad(
            (a, -0.14, height(a)),
            (b, -0.14, height(b)),
            (b, -0.14, s["cornice"]),
            (a, -0.14, s["cornice"]),
            STONE,
        )

    # Archivolts with voussoirs, a carved keystone and scrolls.
    def face(x, y, off):
        return x, -0.14 - off, y

    for radius, width, depth, mat in [
        (r, 0.24, 0.286, LIME),
        (r + 0.25, 0.335, 0.207, STONE),
        (r + 0.585, 0.113, 0.291, LIME),
    ]:
        arc(g, face, 0, spring, radius, width, depth, mat, FAR, 24)
        for side in (-1, 1):
            x = side * (radius + width / 2)
            g.box(
                x - width / 2,
                -0.14 - depth,
                x + width / 2,
                0.006,
                sill - 0.022,
                spring,
                mat,
            )
    for a in np.linspace(0.075, pi - 0.075, 19):
        g.beam(
            face(cos(a) * r, spring + sin(a) * r, 0.291),
            face(cos(a) * (r + 0.67), spring + sin(a) * (r + 0.67), 0.301),
            0.024,
            SHADE,
            CLOSE,
        )
    head(
        g,
        frame(0, (0, -0.565, spring + r + 0.372), (1, -1, 1)),
        0,
        0,
        0,
        0.305,
        LIME,
        STONE,
    )
    # Fractured blue-grey stone under the bronze. Offset consecutive
    # planes so the crest carries the forward foot and the lower shoulder.
    rng = np.random.default_rng(1160)
    rings = []
    for y, dx, z, r, depth, slope in [
        (12.23, 0.019, -0.58, 1.396, 1.106, 0.043),
        (12.714, -0.086, -0.614, 1.423, 1.21, 0.181),
        (13.033, 0.061, -0.606, 1.182, 1.049, 0.132),
        (13.321, -0.047, -0.719, 1.258, 0.886, -0.171),
        (13.532, 0.129, -0.672, 1.133, 1.038, -0.163),
        (13.749, -0.071, -0.64, 1.012, 0.887, 0.061),
        (14.327, 0.063, -0.757, 0.961, 0.829, 0.136),
        (14.605, 0.09, -0.903, 0.711, 0.604, 0.097),
        (14.631, 0.058, -1.116, 0.354, 0.478, 0.019),
    ]:
        ring = []
        for a, b in circle((0, 0), 1, 11):
            radial = rng.uniform(0.867, 1.14)
            ring.append(
                (
                    dx + r * a * radial,
                    z + depth * b * radial,
                    y
                    + a * slope
                    + rng.uniform(-0.041, 0.029) * (0.19 if y > 14.5 else 1.0),
                )
            )
        rings.append(ring)
    loft(g, rings, (21, (162, 159, 153)), FAR, cap=True)
    angel(g)


def facade(g, s):
    base = s["sill"]
    top = s["arch"]
    cornice = s["cornice"]
    # The abutting apartment keeps its own roof. The rear wall closes
    # the niche behind the hemisphere without filling the recess.
    g.solid(
        [(-8.04, 1.962), (8.07, 1.962), (9.198, 5.51), (-9.24, 5.59)],
        6.81,
        cornice,
        WARM,
    )
    g.box(-7.71, -0.129, 7.71, 2.053, 6.882, base - 0.144, WARM)
    g.box(-2.39, -0.126, 2.39, 2.124, top - 0.727, cornice - 0.141, STONE)
    for side in (-1, 1):
        g.solid(
            [
                (side * 2.372, -0.14),
                (side * 7.658, -0.14),
                (side * 8.15, 2.001),
                (side * 2.372, 2.001),
            ],
            base - 0.17,
            cornice - 0.022,
            STONE,
        )
        for y in np.arange(base + 0.42, top - 0.3, 0.914):
            a, b = sorted([side * 2.426, side * 7.586])
            g.box(a, -0.179, b, -0.122, y, y + 0.044, (21, (156, 143, 122)), CLOSE)
        for y, width, height, depth, mat in [
            (10.27, 5.1, 0.21, 0.926, WARM),
            (10.58, 5.2, 0.339, 0.801, STONE),
            (11.013, 5.093, 0.13, 0.69, LIME),
            (base - 0.51, 5.122, 0.259, 0.75, STONE),
            (base - 0.23, 5.193, 0.247, 0.84, LIME),
        ]:
            x = side * 5.032
            g.box(x - width / 2, -depth, x + width / 2, -0.064, y, y + height, mat)
        x = side * 5.103
        g.box(x - 1.214, -0.385, x + 1.214, -0.125, 12.181, 12.914, SHADE, MID)
        g.box(x - 1.116, -0.422, x + 1.116, -0.38, 12.222, 12.848, BLACK, MID)
        # Recessed drum behind each bronze roundel.
        pipe(
            g,
            [(x, -0.096, 19.5), (x, -0.249, 19.5), (x, -0.291, 19.5)],
            [1.036, 0.973, 0.693],
            DARK,
            FAR,
            24,
        )
        disc(g, (x, -0.265, 19.5), (0, -1, 0), 0.746, DARK, FAR, 24)

        def face(a, y, d):
            return a, -0.14 - d, y

        for rad, w, d, mat in [
            (0.726, 0.121, 0.221, BRONZE),
            (0.825, 0.165, 0.241, LIME),
            (1.008, 0.061, 0.17, WARM),
        ]:
            arc(g, face, x, 19.5, rad, w, d, mat, MID, 24, True)
        for t in np.arange(16) * tau / 16:
            g.beam(
                (x + 0.156 * cos(t), -0.269, 19.5 + 0.156 * sin(t)),
                (x + 0.739 * cos(t), -0.314, 19.5 + 0.739 * sin(t)),
                0.052,
                BRONZE,
                CLOSE,
            )
        cartouche(g, x, top + 1.436)
    g.box(-7.881, -0.783, 7.881, 5.46, top - 0.17, top + 0.129, LIME)
    g.box(-7.947, -0.976, 7.947, 5.534, cornice - 0.344, cornice - 0.094, STONE)
    g.box(-8.009, -1.011, 8.009, 5.718, cornice - 0.122, cornice + 0.077, LIME)
    for i, x in enumerate((-7.027, -3.563, 3.563, 7.027)):
        g.box(x - 0.585, -1.012, x + 0.585, -0.087, 10.36, base - 0.2, STONE)
        g.box(x - 0.711, -1.154, x + 0.711, -0.095, base - 0.246, base + 0.058, LIME)
        lathe(
            g,
            x,
            -0.612,
            [
                (base - 0.012, 0.512),
                (base + 0.172, 0.517),
                (base + 0.357, 0.44),
                (base + 0.462, 0.437),
                (top - 1.125, 0.375),
            ],
            PINK,
            FAR,
            16,
        )
        lathe(
            g,
            x,
            -0.612,
            [
                (top - 1.14, 0.391),
                (top - 1.047, 0.448),
                (top - 0.974, 0.404),
                (top - 0.468, 0.602),
                (top - 0.361, 0.618),
            ],
            LIME,
            FAR,
            12,
        )
        for t in np.arange(10) * tau / 10:
            pipe(
                g,
                [
                    (x + cos(t) * r, -0.612 + sin(t) * r, top + y)
                    for y, r in [(-1.049, 0.433), (-0.705, 0.571), (-0.602, 0.692)]
                ],
                [0.052, 0.101, 0.017],
                STONE,
                CLOSE,
                6,
            )
        g.box(x - 0.637, -1.241, x + 0.637, -0.093, top - 0.373, top + 0.185, LIME)
        virtue(g, x, top + 0.188, i)
    g.box(-2.663, -0.421, 2.663, -0.124, top + 0.564, cornice - 0.69, WARM)
    children(g, top)
    # Barrel roof behind the raised inscription and broken pediment.
    rows = []
    for z in (0.083, 5.579):
        rows.append(
            [
                (7.38 * cos(t), z, cornice + 0.048 + 5.88 * sin(t))
                for t in np.linspace(0, pi, 25)
            ]
        )
    loft(g, rows, ZINC, FAR, closed=False)
    for row in rows:
        for a, b in itertools.pairwise(row):
            g.tri((0, a[1], cornice + 0.028), a, b, ZINC)
    g.box(-3.581, -0.47, 3.581, 2.481, cornice, s["attic"], STONE)
    g.box(-2.728, -0.526, 2.728, -0.436, cornice + 0.88, s["attic"] - 0.588, PALE)
    # Carved capitals. Keep a single continuous marble slab at distance.
    plaque = frame(0, (0, 0, cornice), (-1, -1, 1))
    for words, y, scale in (
        ("FONTAINE SAINT MICHEL", 3.281, 0.035),
        ("SOUS LE REGNE DE NAPOLEON III EMPEREUR DES FRANCAIS", 2.721, 0.0192),
        ("CE MONUMENT A ETE ELEVE PAR LA VILLE DE PARIS", 2.223, 0.0211),
        ("AN MDCCCLX", 1.695, 0.03),
    ):
        inscription(g, plaque, words, y, 0.542, scale, (0, (108, 102, 93)))
    for t in (0.881, 4.211):
        g.beam(plaque(-2.846, 0.546, t), plaque(2.846, 0.546, t), 0.157, LIME, MID)
    for x in (-2.779, 2.779):
        g.beam(plaque(x, 0.558, 0.922), plaque(x, 0.558, 4.111), 0.144, LIME, MID)
    for side in (-1, 1):
        g.box(
            3.224 * side - 0.153,
            -0.795,
            3.224 * side + 0.153,
            -0.39,
            cornice + 0.211,
            s["attic"],
            LIME,
        )
        q = [
            (
                side * (4.435 + 0.111 * t * cos(t)),
                -0.278,
                cornice + 1.05 + 0.096 * t * sin(t),
            )
            for t in np.linspace(0.26, 3.96 * pi, 30)
        ]
        pipe(g, q, 0.111, LIME, MID, 6)
    g.box(-4.029, -0.85, 4.029, 2.7, s["attic"] - 0.231, s["attic"] + 0.107, LIME)
    a = s["attic"]

    def roof(x):
        return a + 2.036 - 0.129 * x * x

    for x, b in itertools.pairwise(np.linspace(-3.95, 3.95, 19)):
        g.quad(
            (x, -0.494, a),
            (b, -0.494, a),
            (b, -0.494, roof(b)),
            (x, -0.494, roof(x)),
            STONE,
        )
        g.quad(
            (x, -0.88, roof(x)),
            (b, -0.88, roof(b)),
            (b, 2.415, roof(b)),
            (x, 2.415, roof(x)),
            LIME,
        )
        g.beam((x, -0.836, roof(x)), (b, -0.836, roof(b)), 0.26, LIME, FAR)
    supporters(g, s)


def basins(g, place):
    s = place.s
    water = 7.966
    front = [(4.628 * cos(t), -5.486 - 1.812 * sin(t)) for t in np.linspace(0, pi, 29)]
    pool = sh.Polygon([(-4.628, -0.37), (4.628, -0.37), *front])
    inner = rim(g, pool, 0.238, 7.37, 8.096, MARBLE)
    ends = []
    for i, side in enumerate((-1, 1)):
        x, z, h = s["dragons"][i]
        x += side * 0.238
        for w, d, y, b, mat in [
            (1.433, 1.043, 7.31, 7.994, WARM),
            (1.286, 0.906, 7.941, 9.113, MARBLE),
            (1.356, 0.979, 9.083, 9.234, SHADE),
            (1.417, 1.024, 9.196, 9.422, LIME),
        ]:
            g.box(x - w, z - d, x + w, z + d, y, b, mat)
        pos = chimera(g, side, x, z, h)
        ends.append(
            jet(g, pos, (side * 1.374, -6.111, water - 0.033), 0.438, 0.069, FAR)
        )
    # Three broad stepped basins with curved stone lips. The sheets
    # leave the nosing and turn down into the next level.
    low = water
    for i, (y, v, width) in enumerate(
        zip(s["steps"], [-5.016, -3.774, -2.628], [4.25, 4.369, 4.214], strict=True)
    ):

        def point(a, t, width=width, v=v, y=y, low=low):
            return (
                a * width,
                v - 0.284 * (1 - a * a) - 0.294 * t,
                y + 0.036 - (y - low + 0.067) * t * t,
            )

        edge = [point(t, 0)[:2] for t in np.linspace(-1, 1, 25)]
        shape = [(-width, -0.31), *edge, (width, -0.31)]
        g.solid(shape, low - 0.186, y - 0.016, STONE, cap=(29, (69, 107, 103), 3))
        for k, (a, b) in enumerate(itertools.pairwise(edge)):
            g.beam((*a, y - 0.111), (*b, y - 0.111), 0.143, WARM, MID)
            if k in (0, 23):
                continue
            section = [k / 12 - 0.993, (k + 1) / 12 - 1.006]
            loft(
                g,
                [[point(t, r) for t in section] for r in (0, 0.27, 0.68, 1)],
                SHEET,
                MID,
                closed=False,
            )
            if not i and k % 3 == 2:
                ends.append(point(np.mean(section), 1)[:2])
        low = y
    g.box(-1.494, -1.521, 1.494, 0.09, 9.923, 12.287, WARM)
    lathe(
        g,
        0,
        -0.653,
        [
            (11.154, 0.827),
            (11.648, 1.333),
            (12.154, 1.649),
            (12.21, 1.778),
            (12.374, 1.786),
        ],
        STONE,
        FAR,
        24,
        True,
    )
    for x in (-0.58, -0.354, -0.124, 0.142, 0.338, 0.541):
        jet(g, (x, -1.691, 13.43), (x * 0.95, -2.64, 12.14), 0.089, 0.091)
        jet(g, (x * 1.44, -2.198, 12.215), (x * 1.54, -2.792, 10.031), 0.041, 0.051)
    water_plane(g, inner, water, np.round(ends, 5), POOL)


def fountain(g, place):
    facade(g, place.s)
    conch(g, place.s)
    basins(g, place)
