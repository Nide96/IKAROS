"""Open-air stations with separate glazed gallery roofs on each platform."""

import itertools
from math import atan, cos, pi, sin

import numpy as np
from paris_beaubourg_frame import Frame
from paris_halles_mesh import CLOSE, FAR, LIME, MID, SHADE, STONE, WARM, Mesh
from paris_joffrin.station import BULB, NAVY, PAPER, inscription
from paris_onze_places.mairie import ring
from paris_vincent93 import IRON, STEEL, ZINC

from paris_ligne2.axis import GAUGE, SIDE, STOPS
from paris_ligne2.ironwork import BEARING, BLACK, DARK, RUST, SOFFIT, TRACK

GLASS = (24, (157, 180, 185), 187)
OPAL = (24, (197, 207, 197), 211)
SLATE = (10, (98, 109, 115), 115)
TILE = (36, (137, 132, 126))
TACTILE = (36, (227, 215, 179))
FASCIA = (32, (139, 151, 154))
ALU = (32, (184, 191, 185))
SHADOW = (0, (46, 57, 60))
BRICK = (21, (166, 113, 80))
WOOD = (0, (157, 93, 61))
BLUE = (0, (39, 82, 151))
EDGE = SIDE + 1.31


def word(g, cx, v, h, text, w, t, face, col=PAPER):
    stamp = Mesh(None)
    inscription(stamp, text, v, h, w, t, col, face)
    for reach, faces in stamp.batches.items():
        for xyz, m, c, tag, uv in faces:
            g.tri(*(np.asarray(xyz) + [cx, 0, 0]), (m, c, tag), reach, uv)


def plaques(g, x, d, h, s, name, short=False):
    """Enamel nameplates, with the blue line roundel."""
    w = 2.13 if short else 2.58
    g.box(
        x - w - 0.044,
        d - 0.065,
        x + w + 0.044,
        d + 0.065,
        h - 0.373,
        h + 0.373,
        FASCIA,
        MID,
        bottom=True,
    )
    v = d + s * 0.082
    g.wall((x - w, v), (x + w, v), h - 0.318, h + 0.318, NAVY, MID)
    ring(g, x + s * (0.381 - w), v + s * 0.013, h, 0, 0.263, BLUE, 20)
    word(g, x + s * (0.381 - w), v + s * 0.041, h - 0.126, "2", 0.216, 0.252, s)
    word(
        g,
        x + s * 0.331,
        v + s * 0.035,
        h - 0.121,
        name,
        2.964 if short else 4.152,
        0.247,
        s,
    )


def masonry(g, x, z, b, y, last=False):
    """Banded stone ashlar, oversailing corbels and end cartouche."""
    cap = y + 5.73 if last else y - 0.703
    w = 0.985 if last else 0.901
    g.box(x - w, z - 0.728, x + w, z + 0.728, b - 0.35, cap, WARM)
    g.box(
        x - w - 0.225, z - 0.913, x + w + 0.225, z + 0.913, b - 0.53, b + 0.692, SHADE
    )
    g.box(
        x - w - 0.133, z - 0.852, x + w + 0.133, z + 0.852, b + 0.674, b + 0.926, STONE
    )
    for a in np.arange(y - 0.925, b + 1.11, -0.495):
        g.box(
            x - w - 0.057, z - 0.791, x + w + 0.057, z + 0.791, a - 0.432, a, STONE, MID
        )
    for a, u, h, m in [
        (y - 1.58, w + 0.092, 0.273, LIME),
        (y - 1.32, w + 0.17, 0.307, STONE),
        (y - 1.01, w + 0.282, 0.413, WARM),
    ]:
        g.box(x - u, z - 0.902, x + u, z + 0.902, a, a + h, m, bottom=True)
    if not last:
        return
    g.box(x - 1.137, z - 0.868, x + 1.137, z + 0.868, y - 0.751, y + 0.429, STONE)
    g.box(x - 1.12, z - 0.891, x + 1.12, z + 0.891, y + 0.396, y + 0.596, LIME)
    for s in (-1, 1):
        g.box(
            x + s * 0.835 - 0.118,
            z - 0.779,
            x + s * 0.835 + 0.118,
            z + 0.779,
            y + 0.581,
            y + 5.799,
            STONE,
            MID,
        )
    for h, w, r in [(5.32, 1.052, 0.811), (5.583, 1.183, 0.924), (5.838, 1.224, 0.976)]:
        g.box(x - w, z - r, x + w, z + r, y + h, y + h + 0.197, LIME, MID, bottom=True)
    sign = 1 if z > 0 else -1
    d = z + sign * 0.825
    ring(g, x, d, y + 4.699, 0, 0.703, SHADE, 32)
    ring(g, x, d + sign * 0.128, y + 4.699, 0.481, 0.691, LIME, 30)
    ring(g, x, d + sign * 0.134, y + 4.699, 0, 0.441, STONE, 24)
    word(g, x, d + sign * 0.173, y + 4.477, "M", 0.478, 0.451, sign, SHADE)
    for s in (-1, 1):
        line = [
            (x + s * (0.087 + 0.496 * t), d, y + 3.711 + 0.369 * t - 0.705 * t * t)
            for t in np.linspace(0, 1, 6)
        ]
        g.strips(line, 0.099, STONE, CLOSE)
    for x1, x2 in itertools.pairwise(np.linspace(-1.163, 1.163, 13)):
        a, b = [
            y + 6.023 + 0.61 * np.sqrt(max(0, 1 - (t / 1.165) ** 2)) for t in (x1, x2)
        ]
        for s in (-1, 1):
            d = z + s * 0.884
            g.quad(
                (x + x1, d, y + 5.983),
                (x + x2, d, y + 5.983),
                (x + x2, d, b),
                (x + x1, d, a),
                STONE,
            )
            g.beam((x + x1, d, a), (x + x2, d, b), 0.128, LIME, MID)
        g.quad(
            (x + x1, z - 0.884, a),
            (x + x1, z + 0.884, a),
            (x + x2, z + 0.884, b),
            (x + x2, z - 0.884, b),
            SHADE,
        )


def landing(g, end, w, h, s, H, frame, name):
    """Two flights descending to the west concourse, panelled side glazing."""
    a = -end
    length = 14.75
    foot = H.height(*frame.world((a - length, 0))) + 0.235
    d = s * (w - 1.693)
    # First landing next to the transverse concourse.
    b = a - length
    g.box(b - 3.48, d - 1.351, b + 0.076, d + 1.351, foot - 0.732, foot, TILE)
    sections = [
        (0, 6.813, h + 0.88, (h + 0.88 + foot) * 0.5),
        (6.813, 8.196, (h + 0.88 + foot) * 0.5, (h + 0.88 + foot) * 0.5),
        (8.196, length, (h + 0.88 + foot) * 0.5, foot),
    ]
    for i, (l, r, top, bot) in enumerate(sections):
        steps = 1 if i == 1 else 22
        for j in range(steps):
            z = a - l - (r - l) * j / steps
            y = top + (bot - top) * (j + 1) / steps
            g.box(
                z - (r - l) / steps - 0.004,
                d - 1.252,
                z,
                d + 1.252,
                y - 0.322,
                y,
                TILE,
                FAR,
                STONE,
            )
            if steps > 1:
                g.beam(
                    (z - 0.033, d - 1.22, y + 0.013),
                    (z - 0.033, d + 1.22, y + 0.013),
                    0.061,
                    TACTILE,
                    CLOSE,
                    depth=0.014,
                )
        g.beam(
            (a - l, d, top - 0.359), (a - r, d, bot - 0.359), 2.602, BEARING, FAR, 0.323
        )
        for t in (-1, 1):
            v = d + t * 1.231
            g.beam(
                (a - l, v, top - 0.047),
                (a - r, v, bot - 0.047),
                0.136,
                IRON,
                FAR,
                0.414,
            )
            g.beam((a - l, v, top + 0.959), (a - r, v, bot + 0.959), 0.071, ZINC, MID)
            for x1, y1 in zip(
                np.linspace(l, r, 7, endpoint=False),
                np.linspace(top, bot, 7, endpoint=False),
            ):
                g.beam(
                    (a - x1, v, y1 - 0.078), (a - x1, v, y1 + 0.969), 0.051, IRON, MID
                )
            v = d + t * 1.345
            g.quad(
                (a - l, v, top + 0.187),
                (a - r, v, bot + 0.187),
                (a - r, v, bot + 3.137),
                (a - l, v, top + 3.137),
                GLASS,
                MID,
            )
            for dy in (0.256, 0.937, 2.841, 3.151):
                g.beam((a - l, v, top + dy), (a - r, v, bot + dy), 0.109, FASCIA, MID)
            for x1, y1 in zip(
                np.linspace(l, r, steps // 4 + 1, endpoint=False),
                np.linspace(top, bot, steps // 4 + 1, endpoint=False),
            ):
                g.beam((a - x1, v, y1 + 0.1), (a - x1, v, y1 + 3.16), 0.083, STEEL, MID)
        g.beam(
            (a - l, d, top + 3.232), (a - r, d, bot + 3.232), 3.239, SLATE, FAR, 0.157
        )
    for x in (a - 7.5, b + 0.71):
        y = H.height(*frame.world((x, d)))
        g.box(
            x - 0.332,
            d - 0.826,
            x + 0.332,
            d + 0.826,
            y - 0.461,
            max(y + 0.26, foot + (a - length - x) * -0.512),
            BRICK,
        )
    # Masonry booking office around a dark, recessed portal.
    for t in (-1, 1):
        x = b - 1.76 + t * 1.51
        g.box(
            x - 0.453,
            d - 1.531,
            x + 0.453,
            d + 1.531,
            foot - 0.824,
            foot + 3.489,
            BRICK,
        )
        for y in np.arange(0.05, 3.325, 0.421):
            g.box(
                x - 0.477,
                d - 1.546,
                x + 0.477,
                d + 1.546,
                foot + y,
                foot + y + 0.049,
                STONE,
                CLOSE,
            )
    g.box(
        b - 3.91,
        d - 1.728,
        b + 0.367,
        d + 1.728,
        foot + 3.14,
        foot + 3.491,
        FASCIA,
        bottom=True,
    )
    g.box(
        b - 2.899, d - 0.641, b - 0.621, d + 0.641, foot - 0.181, foot + 2.617, SHADOW
    )
    for pos in (-1.018, 0, 1.018):
        g.post(
            (b - 1.76 + pos, d + s * 0.836),
            0.048,
            foot - 0.059,
            foot + 2.677,
            ZINC,
            MID,
        )
    g.box(b - 3.136, d - 1.484, b - 0.384, d + 1.484, foot + 2.499, foot + 3.246, BRICK)
    v = d + s * 1.529
    g.wall((b - 3.033, v), (b - 0.487, v), foot + 2.596, foot + 3.085, NAVY, MID)
    word(g, b - 1.76, v + 0.025 * s, foot + 2.719, "METRO", 1.489, 0.254, s)

    # Tiled eaves, brass-lined opening and one low intermediate tread.
    z = d + s * 1.685
    g.box(b - 3.909, d - 1.719, b + 0.364, d + 1.719, foot + 3.491, foot + 3.634, SLATE)
    g.box(b - 2.739, d - 1.945, b - 0.746, d + 1.945, foot - 0.597, foot - 0.172, STONE)
    for t in (-1, 1):
        x = b - 1.76 + t * 1.069
        g.beam((x, z, foot - 0.094), (x, z, foot + 2.519), 0.084, BEARING, MID)
        g.beam((x, z, foot + 2.75), (x, z + s * 0.681, foot + 3.19), 0.048, IRON, MID)
        for j in np.linspace(0.225, 2.447, 5):
            g.beam(
                (x - 0.27, z, foot + j), (x + 0.27, z, foot + j), 0.047, STONE, CLOSE
            )
    g.beam(
        (b - 3.345, z, foot + 3.276),
        (b - 0.175, z, foot + 3.276),
        1.458,
        STEEL,
        MID,
        0.103,
    )
    g.beam(
        (b - 2.847, z + s * 0.211, foot + 3.147),
        (b - 0.685, z + s * 0.211, foot + 3.147),
        0.115,
        BULB,
        MID,
        0.071,
    )
    # The long stair has its own exterior downpipes and roof seams.
    for l, r, top, bot in sections:
        for t in (-1, 1):
            v = d + t * 1.613
            g.beam((a - l, v, top + 3.243), (a - r, v, bot + 3.243), 0.135, ZINC, MID)
        for t in np.linspace(0, 1, 5 if r - l > 2 else 1, endpoint=False):
            u = a - l - t * (r - l)
            y = top * (1 - t) + bot * t + 3.346
            g.beam((u, d - 1.546, y), (u, d + 1.546, y), 0.043, FASCIA, CLOSE, 0.054)


def gallery(g, end, w, h, s, k, name):
    """Sidewall and roof have independent mullions. The running lines stay open."""

    def z(d):
        return s * d

    def box(a, b, u, v, lo, hi, m, reach=FAR, bottom=False):

        left, right = sorted([z(u), z(v)])
        g.box(a, left, b, right, h + lo, h + hi, m, reach, bottom=bottom)

    box(-end, end, EDGE, w, -0.592, 0.88, BEARING, bottom=True)
    box(-end, end, EDGE, w, 0.829, 0.906, TILE)
    box(-end, end, EDGE, EDGE + 0.29, 0.881, 0.924, STONE, MID)
    box(-end, end, EDGE + 0.475, EDGE + 0.892, 0.887, 0.932, TACTILE, MID)
    box(-end, end, EDGE + 1.031, EDGE + 1.113, 0.884, 0.922, PAPER, MID)
    box(-end, end, EDGE - 0.026, EDGE + 0.055, 0.65, 0.848, ALU, MID)
    box(-end, end, w - 0.181, w + 0.128, 0.882, 1.907, STEEL)
    box(-end, end, w - 0.197, w + 0.171, 1.878, 2.073, ZINC, MID)
    box(-end, end, w - 0.138, w + 0.149, 5.093, 5.352, STEEL)
    box(-end, end, w - 0.161, w + 0.224, 5.261, 5.453, SLATE)
    # Separate longitudinal canopies. Their slender half-trusses leave
    # a clear approach above the train roof in both directions.

    for d, dy in [(2.91, 5.021), (w - 0.326, 5.373), (w + 0.284, 5.412)]:
        g.beam((-end, z(d), h + dy), (end, z(d), h + dy), 0.153, STEEL, FAR, 0.237)
    bays = 20
    lines = np.linspace(-end, end, bays + 1)
    for i, (a, b) in enumerate(itertools.pairwise(lines)):
        c = (a + b) * 0.5
        g.wall((a, z(w)), (b, z(w)), h + 2.017, h + 5.176, GLASS, MID)
        for v1, v2, y1, y2, m in [
            (2.84, 3.129, 5.087, 5.11, SLATE),
            (3.129, w - 0.633, 5.11, 5.405, OPAL),
            (w - 0.633, w + 0.393, 5.405, 5.48, SLATE),
        ]:
            g.quad(
                (a, z(v1), h + y1),
                (b, z(v1), h + y1),
                (b, z(v2), h + y2),
                (a, z(v2), h + y2),
                m,
                MID if m == OPAL else FAR,
            )
        for x in (a, c):
            for d, dy in [(w, 3.918), (w, 2.667)]:
                g.beam(
                    (x, z(d), h + dy),
                    (x + (b - a) / 2, z(d), h + dy),
                    0.055,
                    FASCIA,
                    MID,
                )
            g.beam((x, z(w), h + 1.998), (x, z(w), h + 5.274), 0.087, FASCIA, MID)
            g.beam(
                (x, z(2.84), h + 5.099), (x, z(w + 0.39), h + 5.503), 0.071, ALU, MID
            )
            g.beam((x, z(2.84), h + 4.433), (x, z(2.84), h + 5.05), 0.042, IRON, MID)
        g.beam((a, z(2.84), h + 4.433), (b, z(2.84), h + 4.433), 0.046, FASCIA, MID)
        g.beam(
            (a, z(w - 0.135), h + 0.819),
            (a, z(w - 0.135), h + 5.247),
            0.193,
            FASCIA,
            FAR,
        )
        g.beam(
            (a, z(w - 0.118), h + 5.175),
            (a, z(2.84), h + 4.948),
            0.161,
            STEEL,
            FAR,
            0.173,
        )
        g.strips(
            [
                (a, z(w - 1.497 + 1.341 * cos(t)), h + 3.465 + 1.481 * sin(t))
                for t in np.linspace(0, pi / 2, 8)
            ],
            0.142,
            FASCIA,
            MID,
        )
        g.beam(
            (a, z(w + 0.178), h - 0.742),
            (a, z(w + 0.178), h + 1.853),
            0.171,
            ZINC,
            MID,
            0.219,
        )
        g.beam(
            (a, z(w + 0.184), h - 0.657),
            (b, z(w + 0.184), h + 1.793),
            0.124,
            STEEL,
            MID,
        )
        g.beam(
            (a, z(w + 0.211), h + 1.871), (b, z(w + 0.211), h + 1.871), 0.132, ALU, MID
        )
        g.beam(
            (a, z(w + 0.173), h - 0.586),
            (b, z(w + 0.173), h - 0.586),
            0.2,
            STEEL,
            FAR,
            0.217,
        )
        if i % 2 == 0:
            g.beam(
                (a + 0.456, z(5.41), h + 4.699),
                (b - 0.458, z(5.41), h + 4.699),
                0.187,
                BULB,
                MID,
                0.125,
            )
            for x in (a + 0.463, b - 0.463):
                g.beam(
                    (x, z(5.41), h + 4.71), (x, z(5.41), h + 5.283), 0.033, DARK, CLOSE
                )
        if i in (3, 7, 11, 15, 18):
            # Individual enamelled seat shells on a shared bar.
            g.beam(
                (c - 1.36, z(w - 1.005), h + 1.278),
                (c + 1.36, z(w - 1.005), h + 1.278),
                0.132,
                BEARING,
                MID,
            )
            for t in (-0.845, 0.845):
                g.post((c + t, z(w - 1.005)), 0.067, h + 0.821, h + 1.33, IRON, MID)
            for u in (-1.044, -0.522, 0, 0.522, 1.044):
                box(
                    c + u - 0.231,
                    c + u + 0.231,
                    w - 1.297,
                    w - 0.779,
                    1.321,
                    1.424,
                    WOOD,
                    MID,
                )
                box(
                    c + u - 0.224,
                    c + u + 0.224,
                    w - 0.838,
                    w - 0.737,
                    1.419,
                    1.886,
                    WOOD,
                    MID,
                )
        if i in (1, 5, 10, 14, 17):
            plaques(g, c, z(w - 0.298), h + 2.651, -s, name, k)
        if i in (4, 13):
            plaques(g, c, z(w + 0.363), h + 1.131, s, name, k)
    for d in (w - 1.96, w - 0.536):
        g.beam((end, z(d), h + 0.847), (end, z(d), h + 2.046), 0.091, IRON, MID)
    for dy in (1.245, 1.681, 2.041):
        g.beam((end, z(EDGE + 0.159), h + dy), (end, z(w), h + dy), 0.062, IRON, MID)
    g.beam(
        (end, z(EDGE + 0.159), h + 0.843),
        (end, z(EDGE + 0.159), h + 2.073),
        0.071,
        IRON,
        MID,
    )


def station(k, H):
    x, h, z, m, L = STOPS[k]
    frame = Frame(x, z, atan(m))
    g = Mesh(frame.world)
    a = L * 0.5
    w = 7.626 if k else 8.149
    name = "LA CHAPELLE" if k else "BARBES ROCHECHOUART"
    g.box(-a, -EDGE - 0.05, a, EDGE + 0.05, h - 1.06, h - 0.161, SOFFIT, bottom=True)
    for x in np.linspace(-a, a, round(L / 0.76), endpoint=False):
        g.beam(
            (x, -3.064, h - 0.151), (x, 3.064, h - 0.151), 0.201, BLACK, CLOSE, 0.098
        )
    for s in (-1, 1):
        for v in (s * SIDE - GAUGE * 0.5, s * SIDE + GAUGE * 0.5):
            g.beam((-a, v, h - 0.068), (a, v, h - 0.068), 0.087, TRACK, FAR, 0.136)
            g.beam((-a, v, h - 0.129), (a, v, h - 0.129), 0.161, RUST, MID, 0.052)
        g.beam(
            (-a, s * 0.936, h - 0.029),
            (a, s * 0.936, h - 0.029),
            0.128,
            BEARING,
            MID,
            0.109,
        )
        gallery(g, a, w, h, s, k, name)
        for x in np.linspace(-a, a, 6):
            last = abs(x) > a - 0.01
            v = s * (w - 0.604)
            b = H.height(*frame.world((x, v)))
            masonry(g, x, v, b, h, last)
        landing(g, a, w, h, s, H, frame, name)
        g.beam(
            (-a, s * (w - 0.65), h - 0.617),
            (a, s * (w - 0.65), h - 0.617),
            0.741,
            STEEL,
            FAR,
            0.593,
        )
    for i, x in enumerate(np.linspace(-a, a, 21)):
        g.beam((x, -w, h - 0.955), (x, w, h - 0.955), 0.273, STEEL, FAR, 0.531)
        if i % 4 == 0:
            g.beam((x, -w, h - 1.166), (x, w, h - 1.166), 0.691, BEARING, FAR, 0.339)
            for s in (-1, 1):
                g.beam(
                    (x, s * (w - 0.797), h - 2.617),
                    (x, s * (w - 3.684), h - 1.132),
                    0.247,
                    STEEL,
                    MID,
                    0.279,
                )
    finish(g, k, a, w, h)
    return g


def finish(g, k, end, w, h):
    """Exit signs, equipment cabinets, brass clock and framed posters."""
    for s in (-1, 1):
        for c in (-end + 5.046, end - 5.033):
            d = s * (w - 1.446)
            g.post((c, d), 0.047, h + 4.086, h + 5.262, STEEL, MID)
            g.box(
                c - 1.048,
                d - 0.121,
                c + 1.048,
                d + 0.121,
                h + 3.624,
                h + 4.119,
                NAVY,
                MID,
                bottom=True,
            )
            for face in (-1, 1):
                word(g, c, d + face * 0.143, h + 3.765, "SORTIE", 1.281, 0.212, face)
                g.strips(
                    [
                        (c - 0.872, d + face * 0.141, h + 3.873),
                        (c - 0.662, d + face * 0.141, h + 3.983),
                    ],
                    0.029,
                    PAPER,
                    CLOSE,
                )
                g.strips(
                    [
                        (c - 0.872, d + face * 0.141, h + 3.873),
                        (c - 0.662, d + face * 0.141, h + 3.755),
                    ],
                    0.029,
                    PAPER,
                    CLOSE,
                )
        # Enamel clock on a curved steel rib.
        x = 2.215
        d = s * (w - 0.699)
        g.post((x, d), 0.046, h + 4.286, h + 5.262, STEEL, MID)
        for t, r, m in [(0, 0.466, DARK), (0.055, 0.393, PAPER)]:
            ring(g, x, d - t * s, h + 3.931, 0, r, m, 24)
        for i in range(12):
            a = pi * i / 6
            g.beam(
                *[
                    (x + r * cos(a), d - 0.083 * s, h + 3.931 + r * sin(a))
                    for r in (0.287, 0.364)
                ],
                0.017,
                DARK,
                CLOSE,
            )
        for a, r in ((0.923, 0.322), (2.049, 0.239)):
            g.beam(
                (x, d - 0.106 * s, h + 3.931),
                (x + r * cos(a), d - 0.106 * s, h + 3.931 + r * sin(a)),
                0.037,
                DARK,
                MID,
            )
        # Open edge at the top of the stair, kept clear from the train envelope.
        for dy in (1.245, 1.681, 2.041):
            g.beam(
                (-end, s * (EDGE + 0.134), h + dy),
                (-end, s * (w - 2.981), h + dy),
                0.062,
                IRON,
                MID,
            )
        for j in (EDGE + 0.135, w - 2.981):
            g.beam(
                (-end, s * j, h + 0.843), (-end, s * j, h + 2.071), 0.068, STEEL, MID
            )
        # Maintenance panels below the platform and drainpipes on selected piers.
        for c in np.linspace(-end, end, 6)[1:-1]:
            x = c + 0.714
            g.post((x, s * (w + 0.216)), 0.073, h - 4.841, h + 5.461, BEARING, MID)
            for y in (-4.571, -2.253, 0.51, 2.842, 4.981):
                g.post((x, s * (w + 0.216)), 0.096, h + y, h + y + 0.097, ZINC, CLOSE)
            g.beam(
                (x, s * (w + 0.216), h - 4.833),
                (x, s * (w - 0.386), h - 5.12),
                0.122,
                BEARING,
                MID,
            )
        for c in (-9.49, 10.48):
            d = s * (w - 0.236)
            g.box(
                c - 1.201,
                d - 0.088,
                c + 1.201,
                d + 0.088,
                h + 1.45,
                h + 3.184,
                IRON,
                MID,
            )
            z = d - 0.116 * s
            g.wall(
                (c - 1.133, z),
                (c + 1.133, z),
                h + 1.536,
                h + 3.097,
                (0, (69, 128, 134)),
                MID,
            )
            ring(
                g, c + 0.21, z - 0.021 * s, h + 2.49, 0, 0.443, (0, (229, 161, 96)), 23
            )
            for j, m in enumerate((STEEL, BLUE, NAVY)):
                pts = [
                    (
                        x,
                        z - s * (0.042 + j * 0.013),
                        h + 2.259 - 0.113 * j + 0.139 * sin(2.56 * x + j),
                    )
                    for x in np.linspace(c - 1.133, c + 1.133, 10)
                ]
                for a, b in itertools.pairwise(pts):
                    g.quad(a, b, (*b[:2], h + 1.54), (*a[:2], h + 1.54), m, CLOSE)
            word(g, c, z - 0.105 * s, h + 1.617, "PARIS", 1.145, 0.241, -s)
        # Longitudinal outboard glazing bars between the deep canopy frames.
        for x in np.linspace(-end, end, 21)[:-1]:
            for dx in (0.25, 0.75):
                i = x + dx * end / 10
                g.beam((i, s * w, h + 2.016), (i, s * w, h + 5.175), 0.046, ALU, CLOSE)
            for d in (4.146, 5.575, 6.834):
                y = 5.111 + (d - 3.129) * 0.296 / (w - 3.762)
                g.beam(
                    (x, s * d, h + y + 0.044),
                    (x + end / 10, s * d, h + y + 0.044),
                    0.061,
                    ALU,
                    MID,
                )
        # Small LED luminaires under the viaduct.
        for x in np.linspace(-end, end, 11)[1:-1]:
            d = s * (w - 3.514)
            g.box(
                x - 0.078,
                d - 0.796,
                x + 0.078,
                d + 0.796,
                h - 1.365,
                h - 1.097,
                DARK,
                MID,
                bottom=True,
            )
            g.box(
                x - 0.069,
                d - 0.742,
                x + 0.069,
                d + 0.742,
                h - 1.402,
                h - 1.359,
                BULB,
                MID,
                bottom=True,
            )
