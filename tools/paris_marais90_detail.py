"""Intrados, portails et points de repère des passages du IIIe."""

from math import sin, cos
import numpy as np
from paris_halles_mesh import (
    Mesh,
    STONE,
    LIME,
    SHADE,
    IRON,
    GLASS,
    FAR,
    CLOSE,
    TRIM,
    ZINC,
    BRONZE,
    GOLD,
)
from paris_boulevards_detail import place, BULB, IVORY
from paris_montorgueil_marche import _letters

BLUE = (0, (34, 67, 92))
ALMOND = (0, (79, 115, 98))
OXIDE = (0, (135, 54, 44))
PEARL = (21, (190, 186, 171))


def leaves(g, u, w, y, direction, mat=IRON):
    for side in (-1, 1):
        v = side * (w - 0.12)
        t = u + direction * min(1.37, w - 0.12)
        for h in (0.18, 1.04, 2.24):
            g.beam((u, v, y + h), (t, v, y + h), 0.05, mat, CLOSE)
        for x in np.linspace(u, t, 9):
            g.beam((x, v, y + 0.06), (x, v, y + 2.31), 0.035, mat, CLOSE)


def portal(f, s, n, i, a, b, w, cap, title, gate):
    g = Mesh(f.world)

    def floor(u):
        return s.floor(s.local(f.world(np.asarray([[u, 0]])))[0, 0])

    first = n == "Ancre" and i == 0
    second = n == "Ancre" and i == 1
    if first:
        b = (7.69, 0.418)
    if second:
        a = (0, -0.418)
    modern = n in ("RueBrantome", "Clairvaux", "Brantome", "Menetriers")
    stone = PEARL if modern else LIME
    metal = BLUE if n == "Ancre" else BRONZE if n in ("Veneur", "Veneur2", "Hesse") else IRON
    points = []
    for sign in (-1, 1):
        v = w * sign
        left = a[0] + a[1] * v
        right = b[0] + b[1] * v
        points.extend([(left, v, cap), (right, v, cap)])
        g.wall((left, v), (right, v), min(floor(left), floor(right)) - 0.29, cap, stone)
        for h in (0, 0.30):
            g.beam(
                (left, v, floor(left) + h), (right, v, floor(right) + h), 0.098, SHADE, FAR, 0.16
            )
        g.beam((left, v, cap - 0.12), (right, v, cap - 0.12), 0.135, metal, CLOSE)
    g.quad(points[0], points[1], points[3], points[2], PEARL)
    for u in np.linspace(a[0], b[0], max(3, round((b[0] - a[0]) / 3) + 1))[1:-1]:
        g.box(u - 0.069, -w, u + 0.069, w, cap - 0.12, cap + 0.04, metal, bottom=True)
        g.box(u - 0.17, -0.145, u + 0.17, 0.145, cap - 0.21, cap - 0.095, IRON, CLOSE, bottom=True)
        g.box(u - 0.11, -0.10, u + 0.11, 0.10, cap - 0.24, cap - 0.205, BULB, CLOSE, bottom=True)
    for end, (u, k) in enumerate((a, b)):
        if (first and end) or (second and not end):
            continue
        p = Mesh(np.asarray)
        y = floor(u)
        h = cap - y
        for sign in (-1, 1):
            v = sign * (w + 0.07)
            p.box(-0.24, v - 0.16, 0.14, v + 0.16, -0.23, h + 0.15, stone)
            for low, high in ((-0.17, 0.41), (h - 0.59, h - 0.44)):
                p.box(-0.25, v - 0.19, 0.18, v + 0.19, low, high, SHADE if low < 0 else STONE)
            if not modern:
                for t in np.arange(0.69, h - 0.64, 0.36):
                    p.box(0.13, v - 0.16, 0.15, v + 0.16, t, t + 0.018, SHADE, CLOSE)
        p.box(-0.26, -w - 0.26, 0.18, w + 0.26, h - 0.14, h + 0.23, stone, bottom=True)
        p.box(-0.13, -w - 0.31, 0.22, w + 0.31, h + 0.18, h + 0.26, SHADE, CLOSE, bottom=True)
        if title:
            width = min(w - 0.08, 1.7)
            p.box(0.15, -width, 0.204, width, h - 0.12, h + 0.18, BLUE, CLOSE, bottom=True)
            _letters(p, title, 0.215, 0, h + 0.03, 2 * width - 0.06, 0.043, TRIM, IVORY)

        def align(pts):
            pts[:, :, :2] *= 1 if end else -1
            pts[:, :, 0] += u + k * pts[:, :, 1]
            pts[:, :, 2] += y

        place(g, p, align)
        if gate == end:
            leaves(g, u + (-0.19 if end else 0.19), w, y, -1 if end else 1, metal)
    return g


def shop(g, s, u, v, w, mat, title=""):
    # The narrow north front of the theatre and the south edge of the
    # Ancre court have opposite normals. All strokes face the street.
    sign = 1 if v > 0 else -1
    p = Mesh(np.asarray)
    p.box(-0.29, -w, 0.025, w, -0.25, 2.85, mat)
    p.box(0.02, -w + 0.08, 0.086, w - 0.08, 2.27, 2.78, mat, CLOSE)
    p.box(0.02, -w - 0.04, 0.17, w + 0.04, 2.79, 2.88, ZINC, CLOSE, bottom=True)
    if title:
        _letters(p, title, 0.105, 0, 2.53, 2 * w - 0.28, 0.057, TRIM, IVORY)
    for side in (-1, 1):
        x = side * 0.45
        p.box(0.02, x - 0.43, 0.056, x + 0.43, 0.045, 2.26, mat, CLOSE)
        p.wall((0.064, x - 0.37), (0.064, x + 0.37), 0.41, 2.14, GLASS)
        p.beam((0.103, side * 0.12, 0.91), (0.103, side * 0.12, 1.19), 0.035, GOLD, TRIM)
        a, b = sorted([side * 0.98, side * (w - 0.11)])
        p.wall((0.042, a), (0.042, b), 0.52, 2.19, GLASS)
        for t in (a, b, (a + b) * 0.5):
            p.beam((0.07, t, 0.47), (0.07, t, 2.25), 0.071, mat, CLOSE)
        for h in (0.48, 1.86, 2.22):
            p.beam((0.07, a, h), (0.07, b, h), 0.075, mat, CLOSE)
        if title == "MAISON DE LA POÉSIE":
            middle = 0.5 * (a + b)
            p.box(
                0.055,
                middle - 0.35,
                0.088,
                middle + 0.35,
                0.77,
                1.78,
                OXIDE if side > 0 else BLUE,
                CLOSE,
            )
            for k in range(6):
                p.wall(
                    (0.092, middle - 0.25),
                    (0.092, middle + 0.20 - 0.045 * (k % 3)),
                    1.54 - 0.1 * k,
                    1.56 - 0.1 * k,
                    IVORY,
                    TRIM,
                )
        elif title:
            for j, color in enumerate((GOLD, OXIDE, ALMOND)):
                t = a + (b - a) * (0.23 + 0.27 * j)
                p.beam((0.089, t, 0.62), (0.089, t, 1.83), 0.016, IRON, TRIM)
                p.beam((0.089, t, 0.81), (0.089, t, 1.65), 0.11, color, CLOSE)
                p.beam((0.089, t, 1.83), (0.089, t + 0.072, 1.78), 0.02, GOLD, TRIM)

    def align(pts):
        x = pts[:, :, 0].copy()
        pts[:, :, 0] = u + sign * pts[:, :, 1]
        pts[:, :, 1] = v - sign * x
        pts[:, :, 2] += s.floor(u)

    place(g, p, align)


def planted(g, u, v, y, scale):
    from paris_industrial import lathe

    lathe(
        g, u, v, [(y - 0.18, 0.12), (y + 0.29, 0.20), (y + 0.32, 0.21)], OXIDE, CLOSE, 8, cap=True
    )
    for j in range(12):
        t = j * 2.4
        tip = (u + 0.18 * sin(t), v + 0.18 * cos(t), y + 0.59 + scale * (0.47 + 0.4 * cos(2 * t)))
        g.beam((u, v, y + 0.28), tip, 0.045, ALMOND, CLOSE)
        g.beam(
            tip,
            (tip[0] + 0.13 * sin(t), tip[1] + 0.12 * cos(t), tip[2] - 0.07),
            0.13,
            (0, (66 + j * 4, 106 + j * 3, 71)),
            CLOSE,
            0.038,
        )


def stairs(g, s, width):
    a, b = s.risers[0], s.risers[-1]
    for side in (-1, 1):
        v = side * width
        lo = s.floor(a - 0.02)
        hi = s.floor(b + 0.02)
        # A solid cheek masks the height transition behind each stringer.
        g.beam((a - 0.08, v, lo), (b + 0.08, v, hi), 0.18, PEARL, FAR, 0.43, ends=True)
        g.beam(
            (a - 0.08, v, lo + 0.21), (b + 0.08, v, hi + 0.21), 0.205, SHADE, FAR, 0.065, ends=True
        )


def maure(patch, strips):
    s = strips["Maure", 0]
    g = Mesh(s.world)
    # Close the two recessed portions beneath the overhang.
    for a, b, v, cap in ((1.2, 3.54, 1.075, 9.98),):
        g.wall((a, v), (b, v), 6.43, cap, PEARL)
        g.quad((a, 0.17, cap), (b, 0.17, cap), (b, v, cap), (a, v, cap), PEARL)
    g.wall((0.88, 2.48), (0.88, 8.84), 6.55, 10.48, PEARL)
    g.quad(
        (-0.06, 2.48, 10.48), (0.89, 2.48, 10.48), (0.89, 8.83, 10.48), (-0.06, 8.83, 10.48), PEARL
    )
    g.box(0.82, 2.47, 0.96, 8.84, 10.31, 10.58, SHADE)
    g.box(1.13, 0.86, 1.32, 1.13, 6.42, 10.04, PEARL)
    g.box(3.43, 0.86, 3.6, 1.13, 6.42, 10.04, PEARL)
    g.box(1.19, 0.09, 3.56, 0.29, 9.79, 10.14, PEARL, bottom=True)
    g.box(1.21, 0.93, 3.49, 1.09, 6.51, 7.03, SHADE)
    patch.add(g)
    s = strips["Maure", 2]
    g = Mesh(s.world)
    stairs(g, s, 1.27)
    for u, d, h in ((0, 1, 6.79), (5.15, 1, 9.19)):
        leaves(g, u, 1.25, h, d)
        for v in (-1.23, 1.23):
            g.post((u, v), 0.078, h - 0.1, h + 2.42, IRON)
    # Plaque encloses the lettering just above the lower gate.
    g.box(-0.11, -1.34, 0.12, 1.34, 9.17, 9.49, BLUE, bottom=True)
    p = Mesh(np.asarray)
    _letters(p, "PASSAGE DU MAURE", 0.125, 0, 9.33, 2.36, 0.046, TRIM, IVORY)

    def reverse(pts):
        pts[:, :, :2] *= -1

    place(g, p, reverse)
    patch.add(g)
    s = strips["Maure", 5]
    g = Mesh(s.world)
    g.wall((0.74, -0.86), (2.3, -0.86), 8.86, 12.15, PEARL)
    g.quad(
        (0.74, -0.87, 12.15), (2.3, -0.87, 12.15), (2.3, 0.09, 12.15), (0.74, 0.09, 12.15), PEARL
    )
    g.box(0.67, -0.9, 0.8, -0.72, 8.84, 12.19, PEARL)
    g.box(2.23, -0.9, 2.35, -0.72, 8.84, 12.19, PEARL)
    patch.add(g)
    s = strips["Maure", 6]
    g = Mesh(s.world)
    leaves(g, 13.27, 1.06, 9.06, -1)
    patch.add(g)


def biches(patch, s):
    g = Mesh(s.world)
    stairs(g, s, 2.31)
    # Railings follow the pitch of all 44 risers, keeping the open middle.
    for v in (-2.16, 2.16):
        for u in np.linspace(0.25, 17.1, 14):
            y = 15.28 - 0.425 * (u - 0.25)
            g.post((u, v), 0.043, y - 0.32, y + 0.94, IRON)
        for h in (0.61, 0.96):
            g.beam((0.25, v, 15.28 + h), (17.10, v, 8.12 + h), 0.064, IRON, FAR, ends=True)
    # Short covered head confirmed by the high returns over the upper flight.
    g.box(-3.12, -3.18, 6.6, 2.94, 19.18, 19.67, PEARL, bottom=True)
    for u in (-3.05, 0.14, 3.27, 6.45):
        g.box(u - 0.14, -3.13, u + 0.14, 2.94, 18.86, 19.29, SHADE, bottom=True)
        g.box(u - 0.18, -0.36, u + 0.18, 0.36, 18.79, 18.91, BULB, CLOSE, bottom=True)
    g.box(6.34, -2.16, 6.66, 2.16, 18.87, 19.39, BLUE, bottom=True)
    _letters(g, "PASSAGE DU PONT AUX BICHES", 6.68, 0, 19.13, 4.04, 0.052, TRIM, IVORY)
    patch.add(g)


def archives(patch, s):
    # Existing access control is closed. Keep the facade and gate solid.
    g = Mesh(s.world)
    g.box(21.32, -1.42, 21.64, 1.42, 8.75, 12.39, BLUE)
    for v in (-1.55, 1.55):
        g.box(20.97, v - 0.16, 21.69, v + 0.16, 8.7, 12.81, STONE)
        g.box(20.89, v - 0.21, 21.73, v + 0.21, 8.7, 9.44, SHADE)
    for v in np.arange(-1.32, 1.36, 0.12):
        g.beam((21.28, v, 9.1), (21.28, v, 12.23), 0.038, IRON, CLOSE)
    for h in (9.31, 10.14, 11.19, 12.18):
        g.beam((21.25, -1.46, h), (21.25, 1.46, h), 0.055, BRONZE, CLOSE)
    g.box(20.34, -1.69, 21.69, 1.69, 11.27, 11.95, STONE, bottom=True)
    g.box(20.20, -1.88, 21.75, 1.88, 12.34, 12.86, STONE, bottom=True)
    p = Mesh(np.asarray)
    _letters(p, "ARCHIVES NATIONALES", 0.012, 0, 12.56, 3.29, 0.061, TRIM, IRON)

    def align(pts):
        pts[:, :, :2] *= -1
        pts[:, :, 0] += 20.20

    place(g, p, align)
    patch.add(g)


def finish(patch, strips):
    from paris_foy89 import Strip

    s = strips["Ancre", 3]
    g = Mesh(s.world)
    for x, color in ((3.66, OXIDE), (8.11, ALMOND), (13.1, BLUE), (17.26, OXIDE), (22.36, ALMOND)):
        shop(g, s, x, 1.39 - 0.0085 * x, 2.03, color, "PEP’S" if x > 20 else "")
    for i, u in enumerate((1.22, 5.94, 10.36, 15.2, 19.55, 24.73)):
        planted(g, u, 0.94 if i % 2 else -1.08, s.floor(u), 0.69 + 0.17 * (i % 4))
        planted(g, u + 0.39, -1.09, s.floor(u + 0.39), 0.39)
    patch.add(g)
    s = strips["Moliere", 0]
    g = Mesh(s.world)
    shop(g, s, 25.86, -1.46, 3.02, IRON, "MAISON DE LA POÉSIE")
    for u, color in ((13.8, ALMOND), (19.2, OXIDE), (31.3, BLUE), (36.53, ALMOND), (41.1, IRON)):
        shop(g, s, u, -1.31 - 0.006 * u, 2.18, color)
    patch.add(g)
    maure(patch, strips)
    biches(patch, strips["Pont", 1])
    archives(patch, Strip((4980.3, -352.01), (4963.41, -365.57), (0, -2, 22, 2), [(0, 9)]))
