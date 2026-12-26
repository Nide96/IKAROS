"""Three boulevard entrances. Local +u faces the street, +v the viewer's left.

The portico follows the Variétés' own facade photograph. The other entrances
share the marquee line visible in the JDS and Bartoloni & Ventalon photographs.
All poster artwork and show titles are original geometric compositions.
"""

from paris_halles_mesh import CLOSE, FAR, GLASS, LIME, SHADE, STONE, TRIM, WARM
from paris_industrial import disc, lathe
from paris_montorgueil_marche import _letters

BLACK = (0, (25, 23, 29))
BRONZE = (32, (102, 78, 57))
BRASS = (49, (236, 187, 95))
PEARL = (0, (241, 230, 202))
RED = (14, (248, 38, 42))
BLUE = (14, (50, 106, 250))
GLOW = (14, (255, 216, 152))
STEEL = (32, (68, 70, 81))


def _panel(g, u, v, y, w, h, color, reach=CLOSE):
    g.wall((u, v + w / 2), (u, v - w / 2), y - h / 2, y + h / 2, color, reach)


def _poster(g, u, v, y, w, h, i):
    # Printed sun, diagonally cut stage wings and an off-centre spotlight.
    title, paper, ink = (
        ("ÉCLAT", (31, 123, 151), (247, 181, 50)),
        ("MINUIT", (39, 39, 77), (232, 68, 66)),
        ("AZUR", (178, 39, 70), (57, 178, 181)),
    )[i]
    g.box(
        u - 0.064,
        v - w / 2,
        u,
        v + w / 2,
        y - h / 2,
        y + h / 2,
        BLACK,
        CLOSE,
        bottom=True,
    )
    _panel(g, u + 0.005, v, y, w - 0.045, h - 0.045, PEARL)
    _panel(g, u + 0.009, v, y, w - 0.08, h - 0.08, (0, paper))
    disc(
        g,
        (u + 0.013, v + w * 0.09, y + h * 0.03),
        (1, 0, 0),
        min(w, h) * 0.218,
        (0, ink),
        CLOSE,
        16,
    )
    for s in (-1, 1):
        g.tri(
            (u + 0.017, v + s * 0.38 * w, y + 0.14 * h),
            (u + 0.017, v + s * 0.38 * w, y - 0.29 * h),
            (u + 0.017, v + s * 0.03 * w, y - 0.29 * h),
            BLACK,
            CLOSE,
        )
    _letters(g, title, u + 0.022, v, y + 0.29 * h, 0.79 * w, h * 0.034, CLOSE, PEARL)
    for j in range(2):
        _panel(
            g,
            u + 0.023,
            v,
            y - (0.34 + 0.044 * j) * h,
            w * (0.62 - j * 0.18),
            0.016,
            PEARL,
            TRIM,
        )


def _doors(g, v, w, top, bronze):
    _panel(g, 0.093, v, top * 0.5, w, top - 0.095, GLASS)
    for s in (-1, 0, 1):
        c = v + s * (w * 0.5 - 0.03)
        g.box(0.086, c - 0.025, 0.134, c + 0.025, 0.04, top, bronze, CLOSE)
    for s in (-1, 1):
        _panel(g, 0.142, v + s * 0.091, 1.03, 0.025, 0.47, BRASS, TRIM)
    _panel(g, 0.14, v, 0.12, w, 0.127, bronze)


def _varietes(g, w):
    # Four columns to each order, with a deeper base to the lower shafts.
    half = 0.5 * w
    bay = (w - 1.42) / 3.0
    g.box(0.018, -half, 0.079, half, 0.01, 11.07, SHADE)
    for j in (-1, 0, 1):
        v = j * bay
        _doors(g, v, bay - 0.47, 3.28, BRONZE)
        _panel(g, 0.117, v, 4.23, bay - 0.43, 1.81, (0, (78, 62, 49)))
        for k in range(-4, 5):
            c = v + k * (bay - 0.71) / 9
            _panel(g, 0.162, c, 1.91, 0.035, 3.31, BRONZE)
            g.tri(
                (0.168, c - 0.055, 3.55),
                (0.168, c, 3.73),
                (0.168, c + 0.055, 3.55),
                BRASS,
                CLOSE,
            )
        for h in (0.38, 2.92, 3.39):
            _panel(g, 0.174, v, h, bay - 0.53, 0.048, BRASS)
        _panel(g, 0.193, v, 4.78, 0.032, 0.8, BLACK)
        g.box(0.16, v - 0.135, 0.397, v + 0.135, 3.89, 4.31, GLOW, CLOSE, bottom=True)
        for h in (3.85, 4.29):
            g.box(0.131, v - 0.17, 0.423, v + 0.17, h, h + 0.061, BRONZE, CLOSE)
        _panel(g, 0.102, v, 8.44, bay - 0.35, 3.71, (0, (87, 67, 47)))
        _panel(g, 0.128, v, 8.12, bay * 0.66, 2.81, GLASS)
        _panel(g, 0.149, v, 8.12, 0.059, 2.81, BRONZE)
        # Negative spaces between the waisted balusters remain open.
        for k in range(8):
            c = v + (k - 3.5) * (bay - 0.58) / 8
            for y, a, b in ((6.04, 0.076, 0.038), (6.29, 0.038, 0.064)):
                g.quad(
                    (0.711, c + a, y),
                    (0.711, c - a, y),
                    (0.711, c - b, y + 0.25),
                    (0.711, c + b, y + 0.25),
                    LIME,
                    CLOSE,
                )
    for k in (-1.5, -0.5, 0.5, 1.5):
        c = k * bay
        for top in (False, True):
            lo, hi, r = (6.04, 10.37, 0.231) if top else (0.18, 5.18, 0.293)
            g.box(0.165, c - 0.346, 0.827, c + 0.346, lo, lo + 0.215, STONE)
            lathe(
                g,
                0.495,
                c,
                [
                    (lo + 0.201, r + 0.029),
                    (lo + 0.29, r + 0.029),
                    (lo + 0.36, r),
                    (hi - 0.34, r * 0.854),
                    (hi - 0.19, r + 0.022),
                    (hi - 0.105, r + 0.022),
                ],
                LIME,
                FAR,
                12,
            )
            g.box(
                0.174, c - 0.323, 0.833, c + 0.323, hi - 0.114, hi, STONE, bottom=True
            )
            if top:
                for s in (-1, 1):
                    for a, radius, mat in (
                        (0.836, 0.104, WARM),
                        (0.843, 0.067, LIME),
                        (0.849, 0.033, SHADE),
                    ):
                        disc(
                            g,
                            (a, c + 0.201 * s, hi - 0.162),
                            (1, 0, 0),
                            radius,
                            mat,
                            CLOSE,
                            10,
                        )
        g.box(0.501, c - 0.285, 0.799, c + 0.285, 6.03, 6.603, STONE, CLOSE)
    for h, top, depth, cut, mat in (
        (0.00, 0.18, 0.862, 0.051, STONE),
        (5.162, 5.298, 0.854, 0.08, WARM),
        (5.281, 5.86, 0.705, 0.171, STONE),
        (5.843, 6.063, 0.884, 0, LIME),
        (6.529, 6.648, 0.817, 0.312, LIME),
        (10.35, 10.485, 0.826, 0.159, WARM),
        (10.466, 10.949, 0.713, 0.103, STONE),
        (10.914, 11.097, 0.881, 0.02, LIME),
    ):
        g.box(0.026, -half + cut, depth, half - cut, h, top, mat, bottom=True)
    for v in (-bay, 0.0, bay):
        g.box(0.702, v - 0.215, 0.755, v + 0.215, 5.343, 5.793, LIME, CLOSE)
    for s in (-1, 1):
        _poster(g, 0.848, s * 1.5 * bay, 2.50, 0.94, 1.57, int(s + 1))
    # Pediment with recessed tympanum, oculus and a double raking cornice.
    g.tri(
        (0.591, half - 0.11, 11.065),
        (0.591, 0, 12.918),
        (0.591, -half + 0.11, 11.065),
        STONE,
    )
    for h, u, thick, mat in (
        (11.024, 0.665, 0.078, WARM),
        (11.185, 0.716, 0.152, LIME),
    ):
        for s in (-1, 1):
            g.beam(
                (u, s * (half - 0.08), h),
                (u, 0, h + 1.666),
                thick,
                mat,
                FAR,
                0.30,
                True,
            )
    for u, r, mat in (
        (0.607, 0.343, SHADE),
        (0.624, 0.286, LIME),
        (0.638, 0.218, WARM),
    ):
        disc(g, (u, 0, 11.764), (1, 0, 0), r, mat, CLOSE)
    g.box(0.773, -half + 0.99, 0.846, half - 0.99, 9.137, 9.881, BLACK, CLOSE)
    _letters(g, "THÉÂTRE DES VARIÉTÉS", 0.857, 0, 9.427, w - 2.1, 0.104, CLOSE, RED)
    _panel(g, 0.854, 0, 7.618, w * 0.632, 1.02, PEARL)
    _panel(g, 0.863, 0, 7.618, w * 0.624, 0.94, (0, (16, 149, 179)))
    _letters(g, "PROCHAINEMENT", 0.87, 0, 7.618, w * 0.583, 0.098, CLOSE, BLACK)


def _boulevard(g, w, cinema):
    half = 0.5 * w
    neon = BLUE if cinema else RED
    trim = BRONZE if cinema else STEEL
    g.box(0.016, -half, 0.077, half, 0, 4.736, BLACK)
    _doors(g, 0, w * 0.587, 2.39, trim)
    for s in (-1, 1):
        c = s * 0.402 * w
        g.box(0.071, c - 0.092 * w, 0.147, c + 0.092 * w, 0.012, 4.45, trim)
        _poster(g, 0.211, c, 1.204, 0.169 * w, 2.19, 0 if s > 0 else 2)
        _panel(g, 0.159, c, 3.56, 0.112 * w, 1.39, BLACK)
        for d in (-1, 1):
            _panel(g, 0.172, c + d * w * 0.061, 3.57, 0.025, 1.48, neon)
    if cinema:
        for i in (-1, 1):
            _poster(g, 0.203, i * 0.151 * w, 3.465, 0.28 * w, 1.74, (i + 1) // 2)
    else:
        _poster(g, 0.219, 0, 3.47, 0.575 * w, 1.73, 1)
    _panel(g, 0.221, 0, 2.443, 0.574 * w, 0.043, neon)
    g.box(0.062, -half, 1.575, half, 4.427, 5.172, BLACK, bottom=True)
    if cinema:
        for k in range(21):
            v = (k - 10) * w / 21.5
            g.box(
                0.164,
                v - 0.042,
                1.536,
                v + 0.042,
                4.349,
                4.432,
                STEEL,
                CLOSE,
                bottom=True,
            )
            g.quad(
                (0.202, v - 0.014, 4.342),
                (1.51, v - 0.014, 4.342),
                (1.51, v + 0.014, 4.342),
                (0.202, v + 0.014, 4.342),
                GLOW,
                CLOSE,
            )
        _letters(g, "MAX LINDER", 1.591, 0, 4.973, w - 0.24, 0.081, CLOSE, BRASS)
        _letters(g, "PANORAMA", 1.588, 0, 4.61, w - 0.52, 0.061, CLOSE, BLUE)
    else:
        for s in (-1, 1):
            v = s * (half - 0.096)
            g.box(
                0.193,
                v - 0.023,
                1.552,
                v + 0.023,
                4.379,
                4.448,
                RED,
                CLOSE,
                bottom=True,
            )
            for x in (0.44, 1.26):
                disc(g, (x, v * 0.586, 4.416), (0, -1, 0), 0.082, GLOW, CLOSE)
        for y in (4.456, 5.134):
            _panel(g, 1.587, 0, y, w - 0.034, 0.032, RED)
        _letters(g, "THÉÂTRE DES", 1.597, 0, 4.938, w * 0.64, 0.046, CLOSE, PEARL)
        _letters(g, "NOUVEAUTÉS", 1.599, 0, 4.642, w - 0.18, 0.065, CLOSE, RED)


def theatre(g, name, width):
    if name == "varietes":
        _varietes(g, width)
    elif name in ("nouveautes", "max"):
        _boulevard(g, width, name == "max")
    else:
        raise ValueError(f"Unknown boulevard entrance {name}")
