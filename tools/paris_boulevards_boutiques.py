"""Street-level arcades, from rue Saint-Marc to rue du Faubourg-Montmartre.

Each pair of rows follows the axis south to north, west first. A blank
title extends the display rather than adding a door. The two auxiliary
galleries are represented by their end grilles only. See docs/v86/boutiques.md.
"""

from itertools import pairwise
from math import cos, sin, pi

from paris_galeries_boutiques import _Front, _card, _display, _print
from paris_halles_mesh import FAR, CLOSE, TRIM, GLASS, IRON, WOOD
from paris_industrial import CLEAR, lathe, disc
from paris_librairies import COLORS, _stock
from paris_montorgueil_marche import BRASS, INK, MILK, _letters

MONT = ("GALERIE MONTMARTRE", "gate")
VAR = ("GALERIE DES VARIÉTÉS", "gate")
ROWS = {
    "panoramas": (
        (
            ("ESTAMPES", "art"),
            ("", "art"),
            ("OBJETS", "pots"),
            ("", "cafe"),
            ("CLUB COCHON", "cafe"),
            MONT,
            ("", "art"),
            ("GRAVURE", "frames"),
            ("", "cafe"),
            ("SAVEURS DE L’ORIENT", "cafe"),
            ("", "cafe"),
            ("STERN", "stern"),
            VAR,
            ("BROCHE", "cafe"),
            ("", "cafe"),
            ("SINDANG GRILL", "cafe"),
            ("", "cafe"),
            ("YUJIN", "cafe"),
            ("", "cafe"),
            ("", "cafe"),
            ("GYOZA BAR", "cafe"),
            ("", "cafe"),
            ("CANARD ET CHAMPAGNE", "cafe"),
            ("", "cafe"),
            ("PRINS PHILATÉLIE", "stamp"),
            ("PHILA 2000", "stamp"),
            ("KOKASHITA", "cafe"),
            ("", "cafe"),
            ("", "cakes"),
        ),
        (
            ("", "frames"),
            ("ESTAMPE", "art"),
            ("", "art"),
            ("", "cafe"),
            ("COINSTOT VINO", "cafe"),
            MONT,
            ("", "art"),
            ("", "cafe"),
            ("KASHMIR", "cafe"),
            ("", "cafe"),
            ("LOMBEM", "cafe"),
            ("ASTAIR", "cafe"),
            VAR,
            ("FAGGIO", "cafe"),
            ("", "cafe"),
            ("NOGLU", "cakes"),
            ("", "cafe"),
            ("", "cafe"),
            ("BAR DES VARIÉTÉS", "cafe"),
            ("", "cafe"),
            ("CHEZ MARCO", "cafe"),
            ("MARIGNY PHILATÉLIE", "stamp"),
            ("RACINES", "cafe"),
            ("ASADO", "cafe"),
            ("MISSIVE NOCTURNE", "cafe"),
            ("", "cafe"),
            ("TIMBRES", "stamp"),
            ("", "stamp"),
            ("", "cakes"),
        ),
    ),
    "jouffroy": (
        (
            ("", "cafe"),
            ("", "art"),
            ("", "frames"),
            ("SALON DES MIROIRS", "mirrors"),
            ("OSSTINA", "pots"),
            ("AMOUR DE PIERRES", "jewels"),
            ("", "jewels"),
            ("DÉCORATION", "lamps"),
            ("", "frames"),
            ("PAPIERS", "art"),
            ("", "art"),
            ("", "pots"),
            ("", "houses"),
            ("PAIN D’ÉPICES", "houses"),
            ("", "houses"),
            ("LOUTSA", "cafe"),
            ("", "cafe"),
            ("", "art"),
            ("", "frames"),
        ),
        (
            ("", "art"),
            ("GALERIE", "art"),
            ("", "frames"),
            ("", "lamps"),
            ("", "art"),
            ("HÔTEL RONCERAY", "mirrors"),
            ("", "cakes"),
            ("COMPTOIR DE MATHILDE", "cakes"),
            ("IRIS GALERIE", "art"),
            ("", "art"),
            ("GRÉVIN LA BOUTIQUE", "houses"),
            ("LA MAISON DU ROY", "lamps"),
            ("LE VALENTIN", "cakes"),
            ("", "cakes"),
            ("", "canes"),
            ("GALERIE FAYET", "canes"),
            ("PYLONES", "pots"),
            ("STUDIORAMA", "art"),
            ("COIFFEUR", "mirrors"),
        ),
    ),
    "jouffroy_nord": (
        (
            ("", "art"),
            ("PARIS EST TOUJOURS PARIS", "art"),
            ("", "frames"),
            ("BILL POSTERS", "art"),
            ("", "art"),
            ("PLUMYA BLOSSOMYA", "art"),
            ("GALERIE PORTFOLIO", "art"),
            ("", "frames"),
            ("RESTAURATION", "frames"),
        ),
        (
            ("LIBRAIRIE DU PASSAGE", "rare"),
            ("", "rare"),
            ("", "rare"),
            ("", "rare"),
            ("LIVRES ANCIENS", "rare"),
            ("", "rare"),
            ("", "art"),
            ("", "frames"),
            ("GALERIE MONTFORT", "art"),
        ),
    ),
    "verdeau": (
        (
            ("HONORÉ DES ARTS", "art"),
            ("", "art"),
            ("ANTIQUITÉS", "pots"),
            ("", "lamps"),
            ("", "art"),
            ("GRAVURES", "art"),
            ("", "frames"),
            ("COLLECTIONS", "camera"),
            ("", "camera"),
            ("", "art"),
            ("", "frames"),
            ("", "old"),
            ("LIBRAIRIE FARFOUILLE", "old"),
            ("KEOPI", "cafe"),
            ("", "cloth"),
        ),
        (
            ("", "cafe"),
            ("", "frames"),
            ("", "wool"),
            ("LE BONHEUR DES DAMES", "wool"),
            ("CURIOSITÉS", "pots"),
            ("", "pots"),
            ("", "old"),
            ("LIBRAIRIE JN SANTON", "old"),
            ("", "old"),
            ("", "art"),
            ("CARTES POSTALES", "stamp"),
            ("", "art"),
            ("ANTIQUAIRE", "lamps"),
            ("", "frames"),
            ("", "art"),
        ),
    ),
}
BULB = (14, (243, 202, 139))
AMBER = (0, (202, 146, 77))
WINE = (48, (124, 43, 43))
TEAK = (48, (111, 63, 38))
EBONY = (48, (62, 46, 41))
CREAM = (48, (221, 205, 177))
OCEAN = (48, (44, 74, 79))
PALE = (48, (124, 152, 138))
OVERRIDES = {
    "STERN": EBONY,
    "ASTAIR": OCEAN,
    "CANARD ET CHAMPAGNE": INK,
    "GALERIE FAYET": WINE,
    "LIBRAIRIE FARFOUILLE": WINE,
    "GRÉVIN LA BOUTIQUE": WINE,
    "LE VALENTIN": TEAK,
}


class Front(_Front):
    def __init__(self, host, along, side, width):
        super().__init__(host, along, side)
        self.width = width

    def point(self, p):
        x, z, h = p
        return self.along + self.side * z, self.side * (self.width - x), h


def bays(f):
    """Keep joints on both sides of each transverse arcade."""
    a, b = f.shop
    if f.name == "panoramas":
        sections = ((23.35, 5), (27.25, 1), (56.55, 6), (60.33, 1), (b, 16))
    else:
        sections = ((b, len(ROWS[f.name][0])),)
    for end, n in sections:
        if not 3.3 <= (end - a) / n <= 5.5:
            raise ValueError(f"{f.name} invalid bay width {(end-a)/n}")
        yield from pairwise(a + (end - a) * i / n for i in range(n + 1))
        a = end


def _books(g, a, b, k):
    # Long runs of antique bindings, occasional covers, then the sloped
    # table of books facing the reader behind the lower pane.
    span = b - a
    for j in range(3):
        y = 0.93 + 0.429 * j
        g.box(-0.418, a, -0.151, b, y - 0.034, y, WOOD, TRIM)
        n = round(span / 0.125)
        for i in range(n):
            t = (i + 1) * (j + 3) + k
            h = y + 0.258 + 0.026 * (t % 6)
            z = a + (i + 0.5) * span / n
            if (i + j) % 7 == 0:
                _stock(g, -0.175, z, y, span / n, t)
            else:
                _card(
                    g,
                    -0.209,
                    z,
                    (h + y) / 2,
                    span * 0.94 / n,
                    h - y,
                    (0, COLORS[t % 10]),
                )
                if t % 3:
                    _card(g, -0.202, z, h - 0.059, span * 0.77 / n, 0.015, BRASS)
    n = round(span / 0.298)
    for i in range(n):
        z = a + (i + 0.5) * span / n
        w = span * 0.44 / n
        g.quad(
            (-0.044, z - w, 0.518),
            (-0.044, z + w, 0.518),
            (-0.27, z + w, 0.81),
            (-0.27, z - w, 0.81),
            (0, COLORS[(i + k) % 10]),
            TRIM,
        )
        g.quad(
            (-0.17, z - w * 0.7, 0.687),
            (-0.17, z + w * 0.7, 0.687),
            (-0.19, z + w * 0.7, 0.713),
            (-0.19, z - w * 0.7, 0.713),
            MILK,
            TRIM,
        )


def _collector(g, kind, a, b, k):
    span = b - a
    if kind == "stamp":
        n = round(span / 0.74)
        for i in range(n):
            z = a + (i + 0.5) * span / n
            _card(g, -0.35, z, 1.391, span * 0.91 / n, 1.46, INK)
            for j in range(12):
                u = z + (j % 3 - 1) * span * 0.271 / n
                h = 0.94 + 0.294 * (j // 3)
                _card(g, -0.33, u, h, 0.156, 0.196, MILK)
                _card(g, -0.321, u, h, 0.133, 0.164, (0, COLORS[(k + j + i * 3) % 10]))
                g.tri(
                    (-0.31, u - 0.049, h - 0.048),
                    (-0.31, u + 0.049, h - 0.048),
                    (-0.31, u, h + 0.055),
                    MILK,
                    TRIM,
                )
    elif kind == "camera":
        for j in range(2):
            h = 0.73 + j * 0.74
            g.box(-0.42, a, -0.043, b, h - 0.028, h, WOOD, TRIM)
            n = round(span / 0.61)
            for i in range(n):
                z = a + (i + 0.5) * span / n
                g.box(-0.355, z - 0.164, -0.199, z + 0.164, h, h + 0.225, INK, TRIM)
                g.box(
                    -0.314,
                    z - 0.091,
                    -0.215,
                    z + 0.064,
                    h + 0.214,
                    h + 0.28,
                    IRON,
                    TRIM,
                )
                for x, r, mat in (
                    (-0.188, 0.101, BRASS),
                    (-0.173, 0.085, INK),
                    (-0.163, 0.052, GLASS),
                ):
                    disc(g, (x, z, h + 0.108), (1, 0, 0), r, mat, TRIM, 8)
    elif kind == "canes":
        n = round(span / 0.246)
        for i in range(n):
            z = a + (i + 0.5) * span / n
            top = 1.625 + 0.089 * ((i + k) % 5)
            g.beam(
                (-0.244, z, 0.467),
                (-0.244, z, top),
                0.033,
                EBONY if i % 2 else WOOD,
                TRIM,
            )
            g.strips(
                [
                    (-0.244, z, top),
                    (-0.244, z - 0.044, top + 0.044),
                    (-0.244, z - 0.095, top + 0.044),
                    (-0.244, z - 0.135, top - 0.019),
                ],
                0.042,
                BRASS if i % 3 else MILK,
                TRIM,
            )
        for y in (0.656, 1.377):
            _card(g, -0.184, (a + b) / 2, y, span, 0.043, BRASS)


def _houses(g, a, b, k):
    # Dollhouse miniatures with gables, shutters and inset doors.
    for j in range(2):
        y = 0.55 + 0.798 * j
        g.box(-0.413, a, -0.041, b, y - 0.039, y, WOOD, TRIM)
        n = round((b - a) / 0.67)
        for i in range(n):
            z = a + (i + 0.5) * (b - a) / n
            w = (b - a) * 0.396 / n
            roof = y + 0.42 + 0.032 * ((i + j) % 4)
            g.box(
                -0.315,
                z - w,
                -0.151,
                z + w,
                y,
                roof,
                (0, COLORS[(k + i + 3 * j) % 10]),
                TRIM,
            )
            g.tri(
                (-0.151, z - w, roof),
                (-0.151, z + w, roof),
                (-0.151, z, roof + 0.156),
                MILK,
                TRIM,
            )
            for s in (-1, 1):
                g.quad(
                    (-0.13, z, roof + 0.165),
                    (-0.13, z + s * w * 1.1, roof - 0.012),
                    (-0.342, z + s * w * 1.1, roof - 0.012),
                    (-0.342, z, roof + 0.165),
                    WINE,
                    TRIM,
                )
                for h in (0.109, 0.315):
                    _card(g, -0.143, z + s * w * 0.62, y + h, 0.076, 0.109, GLASS)
            _card(g, -0.143, z, y + 0.095, 0.088, 0.191, TEAK)


def _brasserie(g, a, b, k, stern):
    # A shallow bar behind each restaurant pane. Framed blackboard and
    # low pendant, plus bottles or a place setting at counter height.
    z = (a + b) / 2
    g.box(-0.429, a, -0.099, b, 0.458, 0.875, WINE if k % 2 else TEAK, TRIM)
    g.box(-0.431, a, -0.048, b, 0.875, 0.956, MILK, TRIM)
    g.wall(
        (-0.407, b),
        (-0.407, a),
        0.995,
        2.284,
        (0, (164, 106, 58) if k % 3 else (112, 82, 61)),
        CLOSE,
    )
    size = 0.56 if stern else 0.68
    c = z - 0.28 * (b - a)
    if not stern and k % 3 == 1:
        _print(g, c, 1.633, size, 0.93, k, "art")
    else:
        _card(g, -0.354, c, 1.633, size, 0.975, BRASS)
        _card(g, -0.332, c, 1.633, size - 0.043, 0.932, INK)
        _letters(
            g,
            ("MENU", "CARTE", "VINS")[k % 3],
            -0.319,
            c,
            1.9,
            size - 0.1,
            0.022,
            TRIM,
            MILK,
        )
        for i in range(5):
            _card(
                g,
                -0.318,
                c,
                1.714 - i * 0.095,
                size * (0.62 - 0.07 * ((i + k) % 3)),
                0.014,
                MILK,
            )
    n = 2 if b - a > 3.5 else 1
    for i in range(n):
        pos = z + (i / n - 0.066) * (b - a)
        _card(g, -0.243, pos, 2.092, 0.014, 0.563, INK)
        lathe(
            g,
            -0.243,
            pos,
            [(1.783, 0.122), (1.944, 0.054)],
            BULB if k % 2 else BRASS,
            TRIM,
            7,
        )
        lathe(g, -0.243, pos, [(1.721, 0.046), (1.798, 0.075)], BULB, TRIM, 7, True)
    if stern:
        # Gilded silhouette of the fox seen through the glass of Stern.
        def point(u, v):
            return -0.162, z + 0.19 * (b - a) + u, 0.956 + v

        for sign in (-1, 1):
            t = sign * 0.205
            g.quad(
                point(t - 0.045, 0),
                point(t + 0.011, 0),
                point(t + 0.103, 0.365),
                point(t - 0.035, 0.38),
                AMBER,
                TRIM,
            )
        g.quad(
            point(-0.23, 0.314),
            point(0.27, 0.261),
            point(0.32, 0.503),
            point(-0.24, 0.533),
            AMBER,
            TRIM,
        )
        g.quad(
            point(-0.206, 0.531),
            point(-0.275, 0.312),
            point(-0.59, 0.167),
            point(-0.46, 0.37),
            AMBER,
            TRIM,
        )
        g.quad(
            point(0.19, 0.399),
            point(0.286, 0.342),
            point(0.454, 0.583),
            point(0.271, 0.701),
            AMBER,
            TRIM,
        )
        g.tri(point(0.255, 0.669), point(0.37, 0.597), point(0.26, 0.827), AMBER, TRIM)
        g.tri(point(0.46, 0.577), point(0.388, 0.52), point(0.592, 0.527), MILK, TRIM)
        return
    if k % 4 == 0:
        # A stack of white saucers and two cups on a different counter.
        for j in range(2):
            c = z + (0.123 + j * 0.121) * (b - a)
            lathe(
                g,
                -0.231,
                c,
                [(0.956, 0.081), (0.983, 0.146), (0.991, 0.146)],
                MILK,
                TRIM,
                7,
                True,
            )
            lathe(g, -0.231, c, [(0.991, 0.048), (1.095, 0.076)], MILK, TRIM, 7)
            lathe(g, -0.231, c, [(1.063, 0.052), (1.077, 0.067)], EBONY, TRIM, 7, True)
        return
    for i in range(4):
        t = z + (0.335 - 0.057 * i) * (b - a)
        if i == 3 and k % 2:
            lathe(g, -0.164, t, [(0.956, 0.076), (1.02, 0.114)], MILK, TRIM, 7, True)
            break
        # The bottle profile and foil are read from the side in low flight.
        h = 1.156 + ((i + k) % 3) * 0.041
        lathe(
            g,
            -0.233,
            t,
            [(0.956, 0.05), (h, 0.05), (h + 0.057, 0.021), (h + 0.14, 0.021)],
            INK if i % 2 else OCEAN,
            TRIM,
            5,
            True,
        )
        _card(g, -0.174, t, 1.064, 0.065, 0.102, BRASS if i % 2 else MILK)


def _flag(g, z, paint, books):
    # Low-profile blade readable along the axis. The restrained projection
    # fits inside the envelope of the neighbouring opaline wall lamps.
    g.box(0.024, z - 0.012, 0.302, z + 0.012, 3.126, 3.169, IRON, bottom=True)
    g.box(0.078, z - 0.018, 0.288, z + 0.018, 2.733, 3.135, paint, bottom=True)
    for side in (-1, 1):
        v = z + side * 0.022
        g.wall((0.090, v), (0.276, v), 2.749, 3.111, BRASS, TRIM)
        v += side * 0.005
        g.wall((0.098, v), (0.268, v), 2.76, 3.10, paint, TRIM)
        v += side * 0.005
        if books:
            for d in (-1, 1):
                u = 0.184 + d * 0.068
                g.quad(
                    (0.184, v, 2.846),
                    (u, v, 2.867),
                    (u, v, 3.007),
                    (0.184, v, 2.985),
                    MILK,
                    TRIM,
                )
        else:
            g.quad(
                (0.116, v, 2.925),
                (0.184, v, 3.052),
                (0.249, v, 2.925),
                (0.184, v, 2.80),
                MILK,
                TRIM,
            )
            g.wall(
                (0.165, v + side * 0.004),
                (0.202, v + side * 0.004),
                2.897,
                2.953,
                paint,
                TRIM,
            )


def _globe(g, z):
    g.beam((0.045, z, 2.748), (0.239, z, 2.748), 0.043, IRON, FAR)
    lathe(g, 0.232, z, [(2.722, 0.068), (2.804, 0.084)], IRON, FAR, 7)
    lathe(
        g,
        0.232,
        z,
        [(2.788, 0.074), (2.877, 0.135), (2.97, 0.104), (3.005, 0.025)],
        BULB,
        FAR,
        8,
        True,
    )


def _horns(g):
    # Branching crest over the former Segas shop, retained by Fayet.
    for s in (-1, 1):

        def p(t, y, s=s):
            return 0.118 + 0.065 * t, s * t, y

        g.strips(
            [p(0, 2.452), p(0.392, 2.475), p(0.798, 2.621), p(1.079, 2.809)],
            0.055,
            BRASS,
            FAR,
        )
        for t, h in [(0.402, 2.484), (0.603, 2.548), (0.78, 2.611)]:
            g.strips(
                [p(t, h), p(t - 0.03, h + 0.117), p(t + 0.024, h + 0.226)],
                0.029,
                BRASS,
                FAR,
            )
        g.tri(p(0, 2.238), p(0, 2.569), p(0.15, 2.531), MILK, FAR)


def _gate(g, half):
    # The crossing is a closed grille against a recessed dark vestibule.
    span = 2 * half - 0.29
    n = round(span / 0.152)
    for i in range(n + 1):
        t = (i / n - 0.5) * span
        g.box(-0.047, t - 0.014, 0.005, t + 0.014, 0, 2.693, IRON, FAR)
        if i % 2:
            g.quad(
                (0.012, t - 0.057, 2.325),
                (0.012, t, 2.441),
                (0.012, t + 0.057, 2.325),
                (0.012, t, 2.209),
                BRASS,
                TRIM,
            )
    for h in (0.238, 1.146, 2.321):
        g.box(-0.012, -span / 2, 0.032, span / 2, h - 0.028, h + 0.028, IRON, FAR)
    # A physical plane behind the grille, also blocks a rotor between bars.
    g.wall((-0.097, half), (-0.097, -half), 0, 2.696, GLASS)
    _card(g, 0.041, 0, 1.175, 0.153, 0.236, BRASS)


def _window(g, kind, a, b, k, paint):
    # Transparent pane and raised timber riser. There is real depth
    # between the display, the merchandise and the opaque party wall.
    z = (a + b) * 0.5
    span = b - a
    g.wall((0, b), (0, a), 0.415, 2.665, CLEAR)
    g.box(-0.443, a, 0.018, b, 0, 0.428, paint)
    g.box(-0.436, a - 0.014, 0.083, b + 0.014, 0.397, 0.461, WOOD)
    g.box(-0.347, a, -0.11, b, 2.282, 2.318, BULB, TRIM, bottom=True)
    g.box(-0.025, a, 0.042, b, 2.261, 2.331, paint, bottom=True)
    lights = max(2, round(span / 0.84))
    for j in range(lights):
        t = a + j * span / lights
        c = t + 0.5 * span / lights
        _card(
            g,
            0.023,
            c,
            0.214,
            0.849 * span / lights,
            0.243,
            BRASS if kind in ("rare", "stern") else WOOD,
        )
        _card(g, 0.029, c, 0.214, 0.797 * span / lights, 0.204, paint)
        if j:
            y = 0.456 if j % 2 == 0 else 2.317
            g.box(-0.013, t - 0.022, 0.034, t + 0.022, y, 2.67, paint, CLOSE)
    if kind in ("rare", "old"):
        _books(g, a, b, k)
    elif kind in ("stamp", "camera", "canes"):
        _collector(g, kind, a, b, k)
    elif kind == "houses":
        _houses(g, a, b, k)
    elif kind in ("cafe", "stern"):
        _brasserie(g, a, b, k, kind == "stern")
    elif kind == "mirrors":
        for i in (-1, 0, 1):
            t = z + i * span * 0.303
            _card(g, -0.277, t, 1.35, span * 0.278, 1.614, BRASS)
            _card(g, -0.268, t, 1.35, span * 0.258, 1.55, GLASS)
            g.tri(
                (-0.248, t - 0.113 * span, 0.635),
                (-0.248, t + 0.114 * span, 1.528),
                (-0.248, t + 0.114 * span, 1.702),
                PALE,
                TRIM,
            )
    else:
        _display(g, kind, a, b, k)


def _door(g, z, d, paint):
    g.wall((-0.083, z + 0.465), (-0.083, z - 0.465), 0, 2.694, GLASS)
    for h in (0.092, 0.423, 2.263):
        g.box(
            -0.101,
            z - 0.464,
            0.021,
            z + 0.464,
            h - 0.05,
            h + 0.05,
            paint,
            TRIM,
            bottom=True,
        )
    _card(g, -0.065, z, 0.267, 0.838, 0.226, paint)
    g.box(-0.098, z - 0.046, 0.01, z + 0.046, 0.473, 2.209, paint, TRIM)
    handle = z - d * 0.361
    g.box(-0.082, handle - 0.019, 0.043, handle + 0.019, 0.94, 1.29, BRASS, TRIM)
    g.box(-0.441, z - d * 0.46 - 0.045, 0.053, z - d * 0.46 + 0.045, 0, 2.687, paint)
    _card(g, 0.06, z - d * 0.46, 1.376, 0.021, 2.442, BRASS)
    # Shallow fanlight above the transom.
    if d > 0:
        for i in range(5):
            ang = pi * (i + 1) / 6
            g.beam(
                (-0.044, z, 2.312),
                (-0.044, z + 0.412 * cos(ang), 2.312 + 0.327 * sin(ang)),
                0.023,
                BRASS,
                TRIM,
            )


def _bay(g, half, name, kind, k, arc):
    pano = arc == "panoramas"
    verde = arc == "verdeau"
    paint = (
        (OCEAN, WINE, EBONY, TEAK, INK)[(k + 2 * (k // 3)) % 5]
        if pano
        else (OCEAN, PALE, EBONY, CREAM)[k % 4] if verde else (TEAK, EBONY, WINE)[k % 3]
    )
    if kind == "rare":
        paint = TEAK
    elif kind == "houses":
        paint = CREAM
    elif kind == "wool":
        paint = OCEAN
    elif kind == "old":
        paint = WINE if g.side < 0 else EBONY
    elif kind == "canes":
        paint = INK
    paint = OVERRIDES.get(name, paint)
    rim = CREAM if verde else (48, (171, 119, 74)) if pano else paint
    back = (
        (0, (98, 70, 53))
        if kind in ("rare", "old", "stamp", "canes", "houses")
        else (0, (201, 167, 119))
    )
    g.wall((-0.448, half), (-0.448, -half), 0, 3.35, INK if kind == "gate" else back)
    # The lateral piers close both sill ends, even at a row terminus.
    for d in (-1, 1):
        t = d * (half - 0.058)
        g.box(-0.452, t - 0.056, 0.061, t + 0.056, 0, 3.291, rim)
        _card(g, 0.067, t, 1.465, 0.024, 2.384, BRASS if not verde else MILK)
        if pano or verde:
            g.box(-0.005, t - 0.057, 0.081, t + 0.057, 2.521, 2.665, rim, CLOSE)
    g.box(-0.443, -half + 0.006, 0.034, half - 0.006, 2.652, 3.303, paint, bottom=True)
    g.wall((0.078, half), (0.078, -half), 3.256, 3.35, rim)
    g.quad(
        (0.078, -half, 3.256),
        (0.078, half, 3.256),
        (0.033, half, 3.256),
        (0.033, -half, 3.256),
        BRASS,
    )
    for h in (2.711, 3.182):
        _card(g, 0.042, 0, h, 2 * half - 0.24, 0.018, BRASS)
    if name:
        title = "M ET G SEGAS" if name == "GALERIE FAYET" else name
        ink = INK if paint in (CREAM, PALE) else MILK
        _letters(
            g,
            title,
            0.049,
            0,
            2.936,
            2 * half - 0.677,
            0.051 if kind == "gate" else 0.047,
            TRIM,
            ink,
        )
    else:
        for t in (-0.89, 0, 0.89):
            g.quad(
                (0.054, t - 0.137, 2.942),
                (0.054, t, 3.036),
                (0.054, t + 0.137, 2.942),
                (0.054, t, 2.848),
                BRASS,
                TRIM,
            )
    if kind == "gate":
        _gate(g, half)
        return
    a, b = -half + 0.11, half - 0.11
    d = 1 if k % 3 else -1
    if name:
        t = d * (half - 0.555)
        _door(g, t, d, paint)
        if d < 0:
            a = t + 0.502
        else:
            b = t - 0.502
    _window(g, kind, a, b, k, paint)
    if name and (
        kind in ("rare", "old", "wool")
        or name in ("ASTAIR", "PHILA 2000", "GRÉVIN LA BOUTIQUE", "PAIN D’ÉPICES")
    ):
        _flag(g, half - 0.16, paint, kind in ("rare", "old"))
    elif pano and (name or k % 2):
        _globe(g, half - 0.146)
    if name == "GALERIE FAYET":
        _horns(g)
        _letters(g, "FAYET", 0.029, (a + b) / 2, 1.841, 0.88, 0.035, TRIM, MILK)
    if name == "STERN":
        for t in (a + 0.055, b - 0.055):
            g.box(0.012, t - 0.048, 0.078, t + 0.048, 0.447, 2.645, BRASS, CLOSE)
            _card(g, 0.082, t, 1.532, 0.032, 2.001, WOOD)
    if kind == "rare":
        # Brass lip at the foot of the sloped display shelf.
        g.box(-0.36, a, 0.069, b, 0.468, 0.516, BRASS, CLOSE)
        if not name:
            _letters(
                g,
                "ESTAMPES" if k % 2 else "LIVRES",
                0.028,
                (a + b) / 2,
                2.488,
                b - a - 0.2,
                0.038,
                TRIM,
                MILK,
            )


def boutiques(g, f):
    """Emit the two rows in local (station, lateral distance, floor-relative y)."""
    for side, row in zip((-1, 1), ROWS[f.name], strict=True):
        for i, ((a, b), (name, kind)) in enumerate(zip(bays(f), row, strict=True)):
            front = Front(g, (a + b) * 0.5, side, f.width)
            _bay(front, (b - a) * 0.5, name, kind, i + side * 7, f.name)
