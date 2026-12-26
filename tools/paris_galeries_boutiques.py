"""Street-level shop bays inside the two Saint-Denis arcades.

A shop uses the same local conventions as the Montorgueil lettering (+x
towards the visitor, +z to their left). Bay reorientation happens before
the main builder applies the surveyed bend, elevation and world transform.
Positions and photographic references are documented in docs/v85/boutiques.md.
"""

from itertools import pairwise
from math import cos, sin, tau

from paris_halles_mesh import FAR, GLASS, IRON, TRIM, UNIT, WOOD, Mesh
from paris_industrial import CLEAR, lathe
from paris_librairies import COLORS, _stock
from paris_montorgueil_marche import BRASS, INK, LIGHT, MILK, _letters

# West to east. Empty names are adjoining display windows. Numbering these
# as independent shops would exaggerate the actual density of businesses.
# Each entry pairs the fasciaboard lettering with the contents of the case.
CERF = (
    (
        ("ESTAMPES", "art"),
        ("", "art"),
        ("CÉRAMIQUE", "pots"),
        ("", "pots"),
        ("PARFUMS", "scent"),
        ("MADAME Z", "scent"),
        ("", "scent"),
        ("LUNETIER", "optics"),
        ("POUR VOS BEAUX YEUX", "optics"),
        ("DEAR", "jewels"),
        ("CÉCILE BOCCARA", "jewels"),
        ("KALANY MYA", "cakes"),
        ("", "cloth"),
        ("ALE", "cloth"),
        ("LA PETITE OURSE", "lamps"),
        ("", "lamps"),
        ("TENSIRA", "cloth"),
        ("LE LABO", "books"),
        ("LIL WEASEL", "wool"),
        ("AURÉLIEN FRANCK", "jewels"),
        ("", "jewels"),
        ("DESSINS", "art"),
        ("", "jewels"),
        ("KHARA TUKI", "jewels"),
    ),
    (
        ("GALERIE", "art"),
        ("", "art"),
        ("OBJETS", "pots"),
        ("", "pots"),
        ("BIJOUX", "jewels"),
        ("ÉRIC ET LYDIE", "jewels"),
        ("", "jewels"),
        ("RICKSHAW", "cloth"),
        ("", "cloth"),
        ("GRAVURES", "art"),
        ("", "art"),
        ("CÉRAMISTE", "pots"),
        ("", "pots"),
        ("TRICOT", "wool"),
        ("", "wool"),
        ("SAVONS", "scent"),
        ("DE MARSEILLE ET D’AILLEURS", "scent"),
        ("", "scent"),
        ("", "wool"),
        ("LIL WEASEL", "wool"),
        ("", "cloth"),
        ("DUKE STORE", "cloth"),
        ("", "cloth"),
        ("ATELIER", "art"),
    ),
)
BOURG = (
    (
        ("PAPETERIE", "books"),
        ("", "art"),
        ("IMPRIMERIE", "art"),
        ("", "books"),
        ("GRAVURE", "art"),
        ("", "art"),
        ("ENCADREMENT", "frames"),
        ("", "frames"),
        ("ATELIER", "pots"),
        ("", "pots"),
    ),
    (
        ("GALERIE", "art"),
        ("", "art"),
        ("CÉRAMIQUE", "pots"),
        ("", "pots"),
        ("LUMINAIRES", "lamps"),
        ("", "frames"),
        ("ATELIER LULLI", "wood"),
        ("LINKSURY", "cloth"),
        ("", "cloth"),
        ("DESSIN", "art"),
    ),
)
MAHOGANY = ((120, 63, 37), (151, 87, 50), (103, 55, 37), (139, 75, 43))
SAGE = ((88, 125, 99), (87, 130, 112), (112, 145, 101))
HONEY = ((179, 99, 51), (160, 77, 41), (195, 115, 59))
PEWTER = (32, (67, 63, 56))
PAPER = (0, (247, 232, 198))


class _Front(Mesh):
    """Emit directly to the host mesh, without an intermediate quantisation."""

    def __init__(self, host, along, side):
        self.host = host
        self.along = along
        self.side = side

    def point(self, p):
        x, z, h = p
        return (self.along + self.side * z, self.side * (1.5 - x), h)

    def tri(self, a, b, c, mat, reach=FAR, uv=UNIT):
        self.host.tri(self.point(a), self.point(b), self.point(c), mat, reach, uv)


def _title(g, name, half, ink):
    # W is absent from the shared portico alphabet. Draw the four diagonals
    # without changing any other lettering, including the two Lil Weasel signs.
    pitch = min(0.047, (2 * half - 0.46) / (5 * len(name)))
    for i, char in enumerate(name):
        z = (len(name) - 1 - 2 * i) * 2.5 * pitch
        if char != "W":
            _letters(g, char, 0.046, z, 3.023, 5 * pitch, pitch, TRIM, ink)
            continue
        path = ((1.85, 2), (1, -2), (0, 0.5), (-1, -2), (-1.85, 2))
        for (u, a), (v, b) in pairwise(path):

            def point(x, y, z=z):
                return 0.046, z + pitch * x, 3.023 + pitch * y

            g.quad(
                point(u - 0.25, a),
                point(u + 0.25, a),
                point(v + 0.25, b),
                point(v - 0.25, b),
                ink,
                TRIM,
            )


def _card(g, x, z, y, w, h, color):
    g.wall((x, z + w / 2), (x, z - w / 2), y - h / 2, y + h / 2, color, TRIM)


def _flag(g, z, seed, paint):
    # Projecting enamel blade. Its silhouette and bracket have real contacts,
    # even when the small leaf-and-lozenge decoration is out of range.
    g.box(0.023, z - 0.018, 0.464, z + 0.018, 3.257, 3.294, IRON, bottom=True)
    g.beam((0.045, z, 3.407), (0.29, z, 3.265), 0.023, IRON, TRIM)
    g.box(0.116, z - 0.022, 0.439, z + 0.022, 2.721, 3.205, paint, bottom=True)
    for x in (0.154, 0.402):
        g.box(x - 0.011, z - 0.009, x + 0.011, z + 0.009, 3.201, 3.259, BRASS)
    for s in (-1, 1):
        a = z + s * 0.027
        g.wall((0.13, a), (0.425, a), 2.74, 3.18, BRASS, TRIM)
        g.wall((0.145, a + s * 0.004), (0.41, a + s * 0.004), 2.759, 3.161, paint, TRIM)
        for k, r in enumerate((0.119, 0.078, 0.041)):
            b = a + s * (0.009 + 0.004 * k)
            g.quad(
                (0.278 - r, b, 2.96),
                (0.278, b, 2.96 + 1.35 * r),
                (0.278 + r, b, 2.96),
                (0.278, b, 2.96 - 1.35 * r),
                (PAPER, paint, (0, COLORS[seed % 10]))[k],
                TRIM,
            )


def _lamp(g, z, cerf):
    # Shallow wall arm and the flared opaline pendant of Bourg-l'Abbé.
    g.beam((0.028, z, 3.257), (0.329, z, 3.257), 0.034, PEWTER, FAR)
    g.box(0.286, z - 0.019, 0.324, z + 0.019, 3.132, 3.259, BRASS)
    shape = (
        [(2.743, 0.073), (3.036, 0.123), (3.121, 0.037)]
        if cerf
        else [
            (2.711, 0.049),
            (2.813, 0.108),
            (2.946, 0.069),
            (3.09, 0.098),
            (3.141, 0.036),
        ]
    )
    lathe(g, 0.305, z, shape, LIGHT, FAR, 6, True)
    if cerf:
        for i in range(6):
            a = i * tau / 6
            g.beam(
                (0.305 + 0.073 * cos(a), z + 0.073 * sin(a), 2.74),
                (0.305 + 0.124 * cos(a), z + 0.124 * sin(a), 3.051),
                0.014,
                PEWTER,
                TRIM,
            )
        lathe(g, 0.305, z, [(3.032, 0.137), (3.143, 0.031)], PEWTER, FAR, 6)
    lathe(g, 0.305, z, [(2.684, 0.025), (2.744, 0.078)], BRASS, TRIM, 6)


def _wood(g, a, b):
    # A cabinetmaker's bench, suspended tools and upright boards in four
    # colours of timber. Keep the bench and trestles behind the safety pane.
    c = (a + b) * 0.5
    g.box(-0.34, a, -0.064, c + 0.36, 0.837, 0.924, WOOD, TRIM)
    for z in (a + 0.165, c + 0.182):
        g.box(-0.227, z - 0.058, -0.125, z + 0.058, 0.415, 0.84, WOOD, TRIM)
    for i in range(7):
        z = a + 0.183 + i * (c - a) / 7
        h = 1.415 + 0.054 * (i % 3)
        _card(g, -0.29, z, h, 0.038, 0.497, PEWTER)
        _card(g, -0.284, z, h + 0.179, 0.086, 0.247, (0, COLORS[(i * 3) % 10]))
        _card(g, -0.275, z, h - 0.169, 0.076, 0.067, BRASS)
    for i in range(6):
        z = c + 0.495 + i * (b - c - 0.63) / 5
        g.box(
            -0.312,
            z - 0.08,
            -0.143,
            z + 0.08,
            0.425,
            1.56 + i % 4 * 0.155,
            (48, MAHOGANY[i % 4]),
            TRIM,
        )
    lathe(
        g,
        -0.179,
        c,
        [(0.924, 0.115), (1.003, 0.064), (1.13, 0.098), (1.172, 0.036)],
        WOOD,
        TRIM,
        8,
        True,
    )


def _print(g, z, y, w, h, k, kind):
    # Original cut-paper silhouettes, small landscapes and mounts.
    _card(g, -0.313, z, y, w, h, BRASS if k % 2 else WOOD)
    _card(g, -0.305, z, y, w - 0.05, h - 0.05, PAPER)
    if kind == "frames":
        _card(g, -0.299, z, y, w - 0.151, h - 0.154, INK)
        _card(g, -0.293, z, y, w - 0.189, h - 0.192, MILK)
        return
    _card(g, -0.296, z, y, w * 0.736, h * 0.775, (0, COLORS[k % 10]))
    r = min(h, w) * 0.156
    u = z + w * (0.099 if k % 2 else -0.09)
    v = y + 0.125 * h
    g.quad(
        (-0.286, u - r, v),
        (-0.286, u, v + r),
        (-0.286, u + r, v),
        (-0.286, u, v - r),
        BRASS,
        TRIM,
    )
    g.tri(
        (-0.281, z - w * 0.36, y - h * 0.381),
        (-0.281, z + w * 0.15, y + h * 0.102),
        (-0.281, z + w * 0.36, y - h * 0.381),
        INK,
        TRIM,
    )


def _wares(g, kind, z, h, k, step):
    tone = (0, COLORS[k % 10])
    if kind == "jewels":
        # Velvet display bust and fine chain with a central pendant.
        color = INK if k % 3 else MILK
        g.box(-0.313, z - 0.143, -0.113, z + 0.143, h, h + 0.079, WOOD, TRIM)
        for bottom, top, lo, hi in (
            (0.076, 0.308, 0.085, 0.179),
            (0.308, 0.373, 0.179, 0.077),
            (0.373, 0.452, 0.077, 0.068),
        ):
            g.quad(
                (-0.171, z - lo, h + bottom),
                (-0.171, z + lo, h + bottom),
                (-0.171, z + hi, h + top),
                (-0.171, z - hi, h + top),
                color,
                TRIM,
            )
        for s in (-1, 1):
            g.quad(
                (-0.155, z + s * 0.108, h + 0.355),
                (-0.155, z + s * 0.094, h + 0.355),
                (-0.155, z, h + 0.193),
                (-0.155, z, h + 0.169),
                BRASS,
                TRIM,
            )
        _card(g, -0.148, z, h + 0.168, 0.053, 0.061, tone)
    elif kind == "optics":
        for s in (-1, 1):
            c = z + s * 0.068
            for i in range(8):
                t = i * tau / 8

                def lens(a, r, c=c):
                    return (-0.143, c + cos(a) * r, h + 0.067 + sin(a) * r * 0.876)

                g.quad(
                    lens(t, 0.062),
                    lens(t, 0.049),
                    lens(t + tau / 8, 0.049),
                    lens(t + tau / 8, 0.062),
                    INK if k % 2 else tone,
                    TRIM,
                )
        _card(g, -0.143, z, h + 0.078, 0.03, 0.012, BRASS)
    elif kind == "wool":
        r = 0.107 + (k % 3) * 0.008
        lathe(
            g,
            -0.184,
            z,
            [(h, 0.063), (h + r, r), (h + r * 1.78, 0.072)],
            tone,
            TRIM,
            7,
            True,
        )
        _card(g, -0.047, z, h + r, 0.063, 0.151, PAPER)
    elif kind == "cakes":
        lathe(
            g,
            -0.154,
            z,
            [(h, 0.093), (h + 0.068, 0.103), (h + 0.139, 0.057)],
            tone,
            TRIM,
            7,
            True,
        )
        _card(g, -0.043, z, h + 0.149, 0.063, 0.043, (0, (194, 45, 65)))
    elif kind == "scent":
        size = 0.171 + 0.046 * (k % 4)
        g.box(-0.231, z - 0.071, -0.094, z + 0.071, h, h + size, tone, TRIM)
        _card(g, -0.089, z, h + size * 0.51, 0.103, 0.071, MILK)
        g.box(
            -0.193,
            z - 0.034,
            -0.131,
            z + 0.034,
            h + size - 0.005,
            h + size + 0.052,
            BRASS,
            TRIM,
        )
    elif kind == "pots":
        r = 0.107 + 0.011 * (k % 4)
        lathe(
            g,
            -0.192,
            z,
            [(h, 0.073), (h + 0.137, r), (h + r * 2.35, 0.052), (h + r * 2.85, 0.069)],
            tone,
            TRIM,
            7,
        )
        lathe(
            g, -0.192, z, [(h + r * 2.67, 0.074), (h + r * 2.72, 0.074)], BRASS, TRIM, 7
        )
    elif kind == "books":
        _stock(g, -0.105, z, h, min(0.329, step * 0.94), k)
    elif kind == "lamps":
        top = h + 0.441 + 0.077 * (k % 4)
        g.post((-0.175, z), 0.023, h, top, BRASS, TRIM, 6)
        lathe(g, -0.175, z, [(h, 0.108), (h + 0.055, 0.087)], INK, TRIM, 7, True)
        lathe(
            g,
            -0.175,
            z,
            [(top - 0.167, 0.13), (top + 0.055, 0.068)],
            LIGHT if k % 2 else tone,
            TRIM,
            7,
            True,
        )
    else:
        # Bolts of cloth on a rail with fine contrast selvages.
        w = step * 0.44
        g.box(-0.283, z - w, -0.119, z + w, h, h + 0.572 + (k % 3) * 0.151, tone, TRIM)
        for d in (0.052, 0.093):
            _card(g, -0.113, z, h + d, w * 2, 0.021, MILK)
        _card(g, -0.108, z + w * 0.827, h + 0.284, w * 0.091, 0.536, BRASS)


def _display(g, kind, a, b, seed):
    if kind == "wood":
        _wood(g, a + 0.056, b - 0.056)
        return
    if kind in ("art", "frames"):
        n = round((b - a) / 0.86)
        for i in range(n):
            z = a + (i + 0.5) * (b - a) / n
            h = 0.785 + 0.19 * ((i + seed) % 3)
            _print(g, z, 1.32, (b - a) * 0.77 / n, h, seed + 3 * i, kind)
        return
    # (pitch, shelf levels). Displays are readable both at standing eye
    # height and through the glass from a drone skimming over the sill.
    pitch, rows = {
        "jewels": (0.564, (0.789, 1.398)),
        "optics": (0.427, (0.749, 1.07, 1.391, 1.712)),
        "cloth": (0.368, (0.611,)),
        "lamps": (0.537, (0.479, 1.387)),
        "wool": (0.344, (0.536, 0.935, 1.334, 1.733)),
        "scent": (0.306, (0.612, 1.09, 1.569)),
        "cakes": (0.344, (0.711, 1.04, 1.37)),
        "books": (0.32, (0.526, 1.027, 1.528)),
        "pots": (0.448, (0.531, 1.02, 1.509)),
    }[kind]
    n = round((b - a - 0.15) / pitch)
    step = (b - a - 0.15) / n
    for j, h in enumerate(rows):
        g.box(-0.357, a + 0.05, -0.036, b - 0.05, h - 0.035, h, WOOD, TRIM, bottom=True)
        for i in range(n):
            k = i * 7 + j * 3 + seed
            if kind in ("pots", "lamps") and k % 4 == 0:
                continue
            _wares(g, kind, a + 0.075 + (i + 0.5) * step, h, k, step)


def _bay(g, cerf, side, half, name, kind, seed):
    palette = MAHOGANY if cerf else SAGE if side < 0 else HONEY
    paint = (48, palette[(seed + seed // 3) % len(palette)])
    paper = kind in ("optics", "jewels", "art", "wood", "frames")
    back = (0, (220, 198, 160) if paper else (105, 77, 59))
    # Alternate the hinged side instead of repeating a procession of doors.
    door = 1 if seed % 3 else -1
    a, b = -half + 0.095, half - 0.095
    g.wall((-0.377, half), (-0.377, -half), 0, 3.45, back)
    if name:
        jamb = door * (half - 1.026)
        if door < 0:
            a = jamb + 0.046
        else:
            b = jamb - 0.046
        z = door * (half - 0.539)
        g.wall((-0.056, z + 0.459), (-0.056, z - 0.459), 0, 2.77, GLASS)
        g.box(-0.371, jamb - 0.052, 0.061, jamb + 0.052, 0, 2.781, paint)
        _card(g, 0.069, jamb, 1.381, 0.018, 2.611, BRASS)
        for h in (0.09, 0.432, 2.296):
            g.box(
                -0.084,
                z - 0.452,
                0.031,
                z + 0.452,
                h - 0.039,
                h + 0.039,
                paint,
                TRIM,
                bottom=True,
            )
        g.box(-0.078, z - 0.039, 0.006, z + 0.039, 0.441, 2.272, paint, TRIM)
        handle = z - door * 0.346
        g.box(-0.059, handle - 0.018, 0.065, handle + 0.018, 0.912, 1.228, BRASS, TRIM)
        _card(g, -0.046, z, 0.254, 0.821, 0.231, paint)

    # Stepped stall riser, internal lighting rail and rectangular opening.
    g.wall((0, b), (0, a), 0.388, 2.782, CLEAR)
    g.box(-0.379, a, 0.007, b, 0, 0.419, paint)
    g.box(-0.374, a - 0.018, 0.079, b + 0.018, 0.384, 0.446, WOOD)
    g.box(-0.352, a, -0.087, b, 2.25, 2.309, LIGHT, TRIM, bottom=True)
    for u in (-half + 0.056, half - 0.056):
        g.box(-0.383, u - 0.055, 0.062, u + 0.055, 0, 2.849, paint)
        _card(g, 0.069, u, 1.439, 0.017, 2.558, BRASS)
    # The upper run of windows leads the eye toward the skylight.
    g.box(-0.017, a, 0.054, b, 2.248, 2.314, paint, bottom=True)
    n = round((b - a) / 0.853)
    for j in range(n):
        low = a + j * (b - a) / n
        center = low + (b - a) * 0.5 / n
        g.wall(
            (-0.225, center + 0.346),
            (-0.225, center - 0.346),
            2.294,
            2.813,
            GLASS,
            TRIM,
        )
        if j:
            g.box(-0.012, low - 0.018, 0.027, low + 0.018, 2.318, 2.793, paint, TRIM)
        if j and j % 2 == 0:
            g.box(-0.021, low - 0.016, 0.031, low + 0.016, 0.434, 2.277, paint, TRIM)
        if cerf:
            _card(
                g,
                0.012,
                center,
                0.212,
                (b - a) * 0.82 / n,
                0.192,
                (0, MAHOGANY[(seed + j) % 4]),
            )
        else:
            _card(g, 0.012, center, 0.212, 0.031, 0.331, BRASS)
    g.box(-0.371, -half + 0.003, 0.038, half - 0.003, 2.767, 3.399, paint, bottom=True)
    # Continuous cornice made of front faces only. No coincident end caps
    # where two neighbours meet or above the two changes of direction.
    g.wall((0.083, half), (0.083, -half), 3.36, 3.45, WOOD if cerf else paint)
    g.quad(
        (0.083, -half, 3.36),
        (0.083, half, 3.36),
        (0.031, half, 3.36),
        (0.031, -half, 3.36),
        BRASS,
    )
    for y in (2.801, 3.291):
        _card(g, 0.043, 0, y, 2 * half - 0.067, 0.019, BRASS)
    if name:
        _title(g, name, half, PAPER if cerf or side > 0 else INK)
        z = door * (half - 0.203)
        if cerf and seed % 3:
            _flag(g, z, seed, paint)
        else:
            _lamp(g, z, cerf)
    else:
        for i in range(-2, 3):
            z = i * half * 0.302
            r = 0.083 if i % 2 else 0.129
            g.quad(
                (0.047, z - r, 3.023),
                (0.047, z, 3.023 + r),
                (0.047, z + r, 3.023),
                (0.047, z, 3.023 - r),
                BRASS,
                TRIM,
            )
            _card(g, 0.052, z, 3.023, 0.053, 0.053, paint)
    _display(g, kind, a, b, seed)


def boutiques(g, cerf, start, end):
    """Both rows, positive v south. Keep a bay joint at the surveyed turn."""
    sides = CERF if cerf else BOURG
    bend, count = (14.7, 3) if cerf else (37.44, 8)
    n = len(sides[0])
    cuts = [start + i * (bend - start) / count for i in range(count)]
    cuts += [bend + i * (end - bend) / (n - count) for i in range(n - count + 1)]
    for side, row in zip((-1, 1), sides, strict=True):
        for i, ((a, b), (name, kind)) in enumerate(
            zip(pairwise(cuts), row, strict=True)
        ):
            if not 3.45 <= b - a <= 5.5:
                raise ValueError(f"Arcade shop width {b-a:.2f} at {a:.2f}")
            front = _Front(g, (a + b) * 0.5, side)
            seed = i + 5 * side + 11 * int(cerf)
            _bay(front, cerf, side, (b - a) * 0.5, name, kind, seed)
