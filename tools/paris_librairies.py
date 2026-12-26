"""Four independent Paris bookshop fronts, closed at the street glazing.

Local u points towards the reader in the street, +v to the reader's left.
The site builder supplies fitted widths, surveyed alignment and pavement height.
Window stock, signs in the game's own stroke type and colours are original
interpretations. Photographs used for the architectural cues only:

* https://devalence.net/projets/librairie-petite-egypte
* https://fr.linkedin.com/pulse/cest-par-ici-la-nouvelle-librairie-des-grands-%C3%A0-paris-gervais
* https://commons.wikimedia.org/wiki/File:Librairie_Delamain,_155_Rue_Saint-Honor%C3%A9,_75001_Paris,_November_2020.jpg
* https://www.livreshebdo.fr/article/le-classement-des-librairies-et-des-bibliotheques-les-plus-populaires-dans-le-monde-en-2025
"""

from math import cos, pi, sin

from paris_halles_mesh import CLOSE, FAR, GLASS, TRIM, WOOD
from paris_industrial import CLEAR, lathe
from paris_montorgueil_marche import BRASS, INK, LIGHT, MILK, _letters

LEAF = (48, (144, 184, 100))
BRICK = (0, (151, 63, 45))
FIR = (48, (37, 63, 47))
PINE = (48, (36, 83, 68))
YELLOW = (48, (218, 176, 87))
BONE = (0, (233, 228, 211))
DARK = (0, (56, 48, 41))
COLORS = (
    (168, 61, 51),
    (238, 219, 168),
    (224, 159, 62),
    (55, 105, 126),
    (225, 217, 192),
    (120, 137, 103),
    (80, 65, 84),
    (44, 61, 78),
    (198, 122, 82),
    (105, 156, 163),
)


def _stock(g, x, z, h, w, k):
    # Some books face out and others show their spines. An edge and a
    # page block catch light when passing the window at a grazing angle.
    top = h + 0.262 + 0.033 * (k % 5)
    a, b = z - w * 0.47, z + w * 0.47
    cover = (0, COLORS[(k * 7 + k // 3) % len(COLORS)])
    g.wall((x, b), (x, a), h, top, cover, CLOSE)
    g.wall((x, a), (x - 0.035, a), h, top, cover, CLOSE)
    g.wall((x - 0.035, b), (x, b), h, top, cover, CLOSE)
    g.quad(
        (x, a, top), (x - 0.035, a, top), (x - 0.035, b, top), (x, b, top), MILK, TRIM
    )
    ink = INK if sum(cover[1]) > 430 else BONE
    g.wall(
        (x + 0.005, z + 0.35 * w),
        (x + 0.005, z - 0.35 * w),
        top - 0.073,
        top - 0.049,
        ink,
        TRIM,
    )
    if k % 3:
        g.wall(
            (x + 0.004, z + 0.22 * w),
            (x + 0.004, z - 0.22 * w),
            h + 0.052,
            h + 0.137,
            ink,
            TRIM,
        )
    else:
        g.quad(
            (x + 0.004, z, h + 0.051),
            (x + 0.004, z + 0.23 * w, h + 0.134),
            (x + 0.004, z, h + 0.194),
            (x + 0.004, z - 0.23 * w, h + 0.134),
            ink,
            TRIM,
        )


def _window(g, a, b, paint, seed, rows=3):
    g.wall((0.064, b), (0.064, a), 0.483, 2.964, DARK)
    g.wall((0.202, b), (0.202, a), 0.48, 2.945, CLEAR)
    g.box(0.068, a, 0.227, b, 0.424, 0.526, paint)
    g.box(0.07, a, 0.21, b, 2.838, 2.887, LIGHT, CLOSE, bottom=True)
    for j in range(rows):
        bottom = 0.544 + j * 0.527
        g.box(0.061, a + 0.011, 0.18, b - 0.011, bottom - 0.03, bottom, WOOD, CLOSE)
        count = min(11, max(3, round((b - a) / (0.205 if j % 2 else 0.26))))
        step = (b - a - 0.053) / count
        for i in range(count):
            k = i + j * 13 + seed
            _stock(
                g,
                0.146 + 0.008 * (k % 4),
                a + 0.0265 + (i + 0.5) * step,
                bottom,
                step,
                k,
            )
    # The upper row of volumes is seen deeper inside the shop.
    n = min(26, max(6, round((b - a) / 0.117)))
    step = (b - a) / n
    for i in range(n):
        z = a + (i + 0.5) * step
        g.wall(
            (0.073, z + 0.435 * step),
            (0.073, z - 0.435 * step),
            2.234,
            2.475 + 0.026 * ((i + seed) % 7),
            (0, COLORS[(i * 3 + seed) % 10]),
            TRIM,
        )
    g.box(0.066, a, 0.135, b, 2.186, 2.235, WOOD, CLOSE, bottom=True)


def _door(g, c, r, paint):
    g.wall((0.077, c + r), (0.077, c - r), 0.071, 2.961, GLASS)
    for s in (-1, 1):
        z = c + s * r
        g.box(0.058, z - 0.046, 0.232, z + 0.046, 0, 2.997, paint)
        g.wall((0.239, z + 0.012), (0.239, z - 0.012), 0.08, 2.214, BRASS, TRIM)
    for y in (0.075, 2.235):
        g.box(0.071, c - r + 0.021, 0.213, c + r - 0.021, y, y + 0.086, paint)
    z = c - r * 0.715
    g.box(0.081, z - 0.014, 0.176, z + 0.014, 0.917, 1.276, BRASS, TRIM)


def _egypt(g, half):
    # Narrow left door, broad lime-green reveal and a white floating spiral
    # visible above the books. The bench sits below the projecting sill.
    door = half - 0.702
    a, b = -half + 0.179, door - 0.51
    _door(g, door, 0.473, LEAF)
    _window(g, a, b, LEAF, 3, 1)
    g.box(0.057, -half + 0.06, 0.243, half - 0.06, 2.921, 3.564, LEAF, bottom=True)
    _letters(
        g, "LIBRAIRIE", 0.251, (a + b) * 0.5, 3.237, b - a - 0.093, 0.086, CLOSE, INK
    )
    _letters(g, "PETITE ÉGYPTE", 0.085, door, 2.591, 0.86, 0.013, TRIM, BONE)
    center = b - (b - a) * 0.251
    g.box(0.079, center - 0.034, 0.141, center + 0.034, 1.047, 2.824, BONE, CLOSE)
    for j in range(10):
        edge = center + 0.426 * cos(j * pi / 7 + 0.22)
        low, high = sorted((center, edge))
        h = 1.112 + j * 0.178
        g.box(
            0.087,
            low - 0.027,
            0.132,
            high + 0.027,
            h,
            h + 0.047,
            BONE,
            CLOSE,
            bottom=True,
        )
    # Stepped right-hand display, short enough to reveal the staircase.
    for j in range(2):
        length = (b - a) * (0.47 - 0.128 * j)
        h = 1.054 + j * 0.472
        c = a + 0.027
        g.box(0.068, c, 0.184, c + length, h - 0.037, h, WOOD, CLOSE)
        n = min(10, max(3, round(length / 0.21)))
        for i in range(n):
            _stock(g, 0.145, c + (i + 0.5) * length / n, h, length / n, i + 15 * j)
    end = (a + b) / 2
    length = min((b - a) * 0.36, 1.23)
    g.box(
        0.061,
        end - length,
        0.292,
        end + length,
        0.36,
        0.421,
        WOOD,
        bottom=True,
        cap=MILK,
    )
    for side in (-1, 1):
        z = end + side * length * 0.773
        g.box(0.095, z - 0.024, 0.276, z + 0.024, 0, 0.365, INK)


def _ici(g, half):
    # Terracotta frame with a freestanding-looking lozenge panel beside
    # the right entrance and a string of coloured pennants in the big bay.
    span = 2 * half
    door = -half + 0.721
    a = door + 0.519
    b = a + 0.194 * span
    _door(g, door, 0.481, BRICK)
    _window(g, b + 0.028, half - 0.22, BRICK, 13)
    g.box(0.061, a, 0.212, b, 0, 3.006, BRICK)
    step = (b - a) / 4
    for i in range(4):
        for j in range(7):
            z = a + (i + 0.5) * step
            y = 0.32 + 0.393 * j
            r = min(0.112, step * 0.339)
            g.quad(
                (0.221, z, y - r),
                (0.221, z + r, y),
                (0.221, z, y + r),
                (0.221, z - r, y),
                BONE,
                CLOSE,
            )
    for j in range(4):
        z = a + (j + 0.5) * step
        g.quad(
            (0.221, z, 2.911 - r),
            (0.221, z + r, 2.911),
            (0.221, z, 2.911 + r),
            (0.221, z - r, 2.911),
            BONE,
            CLOSE,
        )
    _letters(
        g, "LIBRAIRIE", 0.088, -half * 0.306, 3.288, span * 0.596, 0.062, CLOSE, BONE
    )
    _letters(g, "ICI", 0.087, half * 0.74, 3.302, span * 0.176, 0.073, CLOSE, BONE)
    l, r = b + 0.083, half - 0.263
    for i in range(11):
        z = l + (r - l) * (i + 0.5) / 11
        w = (r - l) / 23
        h = 2.761 - 0.18 * sin((i + 0.5) * pi / 11)
        g.tri(
            (0.19, z - w, h),
            (0.19, z + w, h),
            (0.19, z, h - 0.201),
            (0, COLORS[(i * 7) % 10]),
            CLOSE,
        )


def _historic(g, half, delamain):
    paint = FIR if delamain else PINE
    _door(g, 0, 0.51, paint)
    for s in (-1, 1):
        a, b = sorted((s * 0.548, s * (half - 0.167)))
        _window(g, a, b, paint, 7 + s)
        if delamain:
            n = round((b - a) / 0.19)
            for i in range(n):
                z = a + (b - a) * i / n
                g.beam((0.13, z, 0.079), (0.13, z + 0.131, 0.39), 0.022, INK, TRIM)
            # Pale opaline globes suspended from brass arms.
            z = s * 0.619
            g.beam((0.194, z, 2.688), (0.444, z, 2.688), 0.044, BRASS, FAR)
            lathe(
                g,
                0.441,
                z,
                [(2.583, 0.048), (2.641, 0.105), (2.738, 0.102), (2.787, 0.045)],
                LIGHT,
                CLOSE,
                9,
                True,
            )
        else:
            g.box(0.114, a, 0.273, b, 0.594, 0.642, WOOD)
            g.wall((0.211, b), (0.211, a), 0.138, 0.513, INK, CLOSE)
            _letters(
                g,
                "BOOKS" if s > 0 else "PARIS",
                0.219,
                (a + b) / 2,
                0.341,
                b - a - 0.121,
                0.038,
                TRIM,
                MILK,
            )
            g.box(0.077, a, 0.223, b, 2.292, 2.344, PINE)
            for t in (1, 2):
                c = a + (b - a) * t / 3
                g.box(0.199, c - 0.018, 0.229, c + 0.018, 0.659, 2.882, PINE)
    if not delamain:
        g.box(0.076, -0.032, 0.177, 0.032, 0.141, 2.29, PINE)
        g.wall((0.081, 0.46), (0.081, -0.46), 2.394, 2.79, INK, CLOSE)
        _letters(g, "37", 0.092, 0, 2.589, 0.386, 0.033, CLOSE, MILK)
    if delamain:
        # Ivory-and-charcoal ticking over a pale name band.
        n = 2 * round(half / 0.175) + 1
        for j in range(n):
            a = half * (2 * j / n - 1)
            b = half * (2 * (j + 1) / n - 1)
            g.quad(
                (0.129, a, 3.604),
                (0.129, b, 3.604),
                (0.731, b, 3.232),
                (0.731, a, 3.232),
                BONE if j % 2 else (0, (119, 123, 107)),
            )
        g.box(0.681, -half, 0.748, half, 2.916, 3.237, BONE, bottom=True)
        _letters(
            g,
            "LIBRAIRIE DELAMAIN",
            0.757,
            0,
            3.067,
            half * 2 - 0.288,
            0.053,
            CLOSE,
            INK,
        )
        _letters(g, "GALLIMARD", 0.085, 0, 2.618, 0.932, 0.021, TRIM, BONE)
    else:
        g.box(
            0.058, -half + 0.067, 0.244, half - 0.067, 2.851, 3.278, YELLOW, bottom=True
        )
        _letters(
            g,
            "SHAKESPEARE AND COMPANY",
            0.251,
            0,
            3.074,
            half * 2 - 0.28,
            0.073,
            CLOSE,
            INK,
        )
        g.quad(
            (0.088, -half, 3.633),
            (0.088, half, 3.633),
            (0.51, half, 3.471),
            (0.51, -half, 3.471),
            PINE,
        )
        g.wall((0.51, half), (0.51, -half), 3.305, 3.471, PINE)
        _letters(
            g,
            "SHAKESPEARE AND COMPANY",
            0.519,
            0,
            3.389,
            half * 1.771,
            0.029,
            CLOSE,
            MILK,
        )


def librairie(g, name, width):
    """Emit a single frontage entirely inside the caller's measured wall."""
    if not 3.8 <= width <= 10:
        raise ValueError(f"Check the street frontage: {name} {width}")
    paint = {"egypte": LEAF, "ici": BRICK, "delamain": FIR, "shakespeare": PINE}[name]
    half = width * 0.5
    g.box(0.019, -half + 0.021, 0.059, half - 0.021, 0, 3.569, paint)
    for s in (-1, 1):
        z = s * (half - 0.093)
        g.box(0.049, z - 0.069, 0.235, z + 0.069, 0, 3.58, paint)
        g.wall(
            (0.242, z + 0.015),
            (0.242, z - 0.015),
            0.084,
            2.759,
            BRASS if name == "delamain" else paint,
            TRIM,
        )
    g.box(0.03, -half, 0.211, half, 3.565, 3.655, paint, bottom=True)
    if name == "egypte":
        _egypt(g, half)
    elif name == "ici":
        _ici(g, half)
    else:
        _historic(g, half, name == "delamain")
