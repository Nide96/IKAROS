"""Two triumphal gates on the Grands Boulevards and the Louvre garden arch.

Surveyed roof and street levels, three unobstructed passages under each
monument. The relief groups interpret poses in two dimensions plus depth.
"""

from math import cos, sin, pi
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, LIME, SHADE
from paris_industrial import pipe, lathe
from paris_ordres import side, vault
from paris_statues import bulb, head, frame
from paris_paroisses import course
from paris_montmartre import lettering, wall_panel
from paris_quadrige import team

BRASS = (43, (201, 161, 80))
ROSE = (21, (183, 131, 112))
CHALK = (0, (228, 219, 199))
MORTAR = (21, (142, 129, 111))
IRON = (43, (62, 68, 64))


def face(d, sign):
    return lambda x, y, t=0: (sign * x, sign * (d + t), y)


def border(g, f, x, y, w, h, t):
    wall_panel(g, f, x - w, x + w, y - h, y + h, WARM, t, MID)
    for s in (-1, 1):
        g.beam(f(x + s * w, y - h, t + 0.07), f(x + s * w, y + h, t + 0.07), 0.13, LIME, MID, 0.12)
        g.beam(f(x - w, y + s * h, t + 0.07), f(x + w, y + s * h, t + 0.07), 0.13, LIME, MID, 0.12)


def wreath(g, f, x, y, r, t):
    points = [f(x + r * cos(i * pi / 12), y + r * sin(i * pi / 12), t) for i in range(25)]
    g.strips(points, 0.131, STONE, MID)
    for i in range(14):
        a = i * pi / 7
        g.tri(
            f(x + r * cos(a), y + r * sin(a), t + 0.065),
            f(x + r * 1.26 * cos(a + 0.31), y + r * 1.26 * sin(a + 0.31), t + 0.084),
            f(x + r * cos(a + 0.18), y + r * sin(a + 0.18), t + 0.068),
            CHALK,
            CLOSE,
        )


def figure(g, f, x, y, h, s, t, pose=0, material=CHALK, edge=STONE):
    """Model a stepped tunic, torso, shield and legs in a shallow relief."""
    p = lambda u, v, a: f(x + s * u * h, y + h * a, t + h * v)

    def line(path, r, m=material):
        g.strips([p(*a) for a in path], h * r, m, MID, h * r * 0.84)

    bulb(g, p, (0.018, 0.04, 0.647), (0.131, 0.061, 0.17), material, MID, 7, 4)
    bulb(g, p, (0.013, 0.051, 0.886), (0.071, 0.064, 0.096), material, MID, 7, 4)
    bulb(g, p, (0.015, 0.043, 0.946), (0.09, 0.065, 0.051), edge, CLOSE, 6, 3)
    for sign in (-1, 1):
        line(
            [
                (0.051 * sign, 0.051, 0.53),
                (0.104 * sign + 0.052, 0.066, 0.267),
                (0.132 * sign, 0.06, 0.035),
            ],
            0.078,
        )
        line([(0.13 * sign, 0.057, 0.032), (0.13 * sign + 0.091, 0.055, 0.024)], 0.071, edge)
        g.tri(p(0, 0.122, 0.588), p(sign * 0.175, 0.079, 0.367), p(0, 0.108, 0.39), edge, MID)
    line([(-0.105, 0.056, 0.731), (-0.203, 0.082, 0.55), (-0.097, 0.142, 0.62)], 0.067)
    if pose == 0:
        line([(0.092, 0.042, 0.742), (0.202, 0.068, 0.62), (0.33, 0.077, 0.81)], 0.068)
        line([(0.26, 0.061, 0.11), (0.34, 0.084, 1.142)], 0.022, edge)
        g.tri(p(0.34, 0.081, 1.146), p(0.573, 0.074, 1.067), p(0.339, 0.08, 0.966), material, MID)
    elif pose == 1:
        line([(0.089, 0.05, 0.721), (0.256, 0.068, 0.914), (0.33, 0.052, 1.13)], 0.071)
        bulb(g, p, (-0.162, 0.125, 0.552), (0.147, 0.039, 0.159), edge, CLOSE, 8, 4)
    else:
        line([(0.096, 0.048, 0.722), (0.224, 0.083, 0.554), (0.316, 0.067, 0.577)], 0.067)


def keystones(g, f, x, y, r, thick, n):
    for j in range(n):
        a, b = (j + 0.028) * pi / n, (j + 0.972) * pi / n
        t = 0.174 if j != n // 2 else 0.239
        w = thick if j != n // 2 else thick * 1.26

        def at(a, d, v):
            return f(x + (r + d) * cos(a), y + (r + d) * sin(a), v)

        g.quad(
            at(a, 0.025, t),
            at(b, 0.025, t),
            at(b, w, t),
            at(a, w, t),
            STONE if j % 3 else LIME,
            MID,
        )
        g.quad(at(a, w, t), at(b, w, t), at(b, w, 0.004), at(a, w, 0.004), WARM, MID)


def shell(g, b, t, w, d, r, main, s, small, u, ledge, rough=False):
    for a, l, spring in [(0, r, main), (-u, s, small), (u, s, small)]:
        vault(g, side(d), a, b + spring, l, l, ledge, 2 * d, STONE, 24 if a == 0 else 12)
        for sign in (-1, 1):
            keystones(
                g, face(d, sign), a, b + spring, l, 0.69 if a == 0 else 0.44, 27 if a == 0 else 15
            )
    for sign in (-1, 1):
        for l, h in [(r, u - s), (u + s, w)]:
            x, x1 = sorted((l * sign, h * sign))
            g.box(x, -d, x1, d, b - 1.6, ledge, STONE)
            g.box(x - 0.132, -d - 0.21, x1 + 0.132, d + 0.21, b - 0.19, b + 0.48, LIME)
            g.box(x - 0.091, -d - 0.16, x1 + 0.091, d + 0.16, b + 0.45, b + 0.69, WARM)
        if rough:
            # Bossage follows each little semicircle up to the spring of the large arch.
            for j in range(1, 11):
                y = b + 0.43 + 0.59 * j
                for a, c in [(r + 0.016, u - s - 0.016), (u + s + 0.016, w - 0.018)]:
                    l, h = sorted((sign * a, sign * c))
                    g.box(
                        l,
                        -d - 0.096,
                        h,
                        d + 0.096,
                        y - 0.29,
                        y + 0.241,
                        WARM if j % 3 == 0 else STONE,
                    )
    g.box(-w, -d, w, d, ledge - 0.09, t - 0.28, STONE, cap=LIME)
    for y, h, ex, mat in [
        (ledge, 0.31, 0.48, LIME),
        (ledge + 0.36, 0.28, 0.238, WARM),
        (ledge + 0.61, 0.17, 0.36, LIME),
        (t - 0.64, 0.24, 0.21, WARM),
        (t - 0.29, 0.38, 0.48, LIME),
        (t - 0.048, 0.092, 0.41, STONE),
    ]:
        g.box(-w - ex, -d - ex, w + ex, d + ex, y - h * 0.5, y + h * 0.5, mat, bottom=True)
    for sign in (-1, 1):
        f = face(d, sign)
        for j in range(int(w * 4)):
            x = -w + 0.25 + 0.5 * j
            g.beam(
                f(x, ledge - 0.55, 0.104), f(x, ledge - 0.14, 0.155), 0.212, LIME, MID, 0.41, True
            )


def obelisk(g, f, x, b, s, y):
    # Recessed trophy on the obelisks above each side exit.
    w = 1.69
    g.quad(
        f(x - w, b, 0.24), f(x + w, b, 0.24), f(x + 0.61, y, 0.24), f(x - 0.61, y, 0.24), WARM, FAR
    )
    g.tri(f(x - 0.61, y, 0.24), f(x + 0.61, y, 0.24), f(x, y + 0.93, 0.24), STONE, FAR)
    for a in (-1, 1):
        g.strips(
            [f(x + a * (w + 0.021), b, 0.26), f(x + a * 0.631, y, 0.26), f(x, y + 0.94, 0.26)],
            0.158,
            LIME,
            MID,
        )
        g.beam(
            f(x + a * 1.89, b + 0.67, 0.357),
            f(x - a * 1.27, y - 0.86, 0.419),
            0.146,
            CHALK,
            MID,
            0.126,
        )
    for i in range(4):
        h = b + 2.29 + i * 2.15
        w = 1.95 - i * 0.281
        for sign in (-1, 1):
            g.tri(
                f(x, h - 0.16, 0.52),
                f(x + w * sign, h + 1.63, 0.37),
                f(x + w * 0.76 * sign, h - 0.54, 0.45),
                LIME,
                MID,
            )
            g.beam(f(x, h - 0.28, 0.56), f(x + w * sign, h + 1.85, 0.32), 0.127, STONE, MID)
        wreath(g, f, x, h + 0.19, 0.63 - 0.061 * i, 0.61)
    g.beam(f(x - 2.28, b, 0.264), f(x + 2.28, b, 0.264), 0.53, LIME, FAR, 0.33)
    figure(g, f, x + 0.41 * s, b + 0.17, 3.54, s, 0.54, 1)
    bulb(
        g,
        lambda u, v, a: f(x + u, b + a, v),
        (-1.28 * s, 0.67, 0.91),
        (0.79, 0.44, 0.682),
        STONE,
        MID,
        9,
        5,
    )


def denis(g, h):
    b = h["street"]
    t = h["crown"]
    d = 2.86
    y = t - 3.54
    shell(g, b, t, 12.76, d, 4.92, 10.45, 1.34, 3.37, 8.98, y)
    for sign in (-1, 1):
        f = face(d, sign)
        for s in (-1, 1):
            obelisk(g, f, 8.99 * s, b + 5.25, s, y - 1.62)
            course(g, f, min(4.99 * s, 7.44 * s), max(4.99 * s, 7.44 * s), b + 10.41, 0.48, 0.43)
        border(g, f, 0, y - 2.58, 5.25, 1.88, 0.113)
        for i in range(-4, 5):
            figure(
                g,
                f,
                i * 1.06,
                y - 4.25 + (i % 2) * 0.13,
                2.52 - 0.266 * abs(i),
                1 if i <= 0 else -1,
                0.132,
                (i + sign) % 3,
            )
        lettering(g, f, "LVDOVICO MAGNO", y + 1.082, 0.288, 0.218, BRASS, MID)
        course(g, f, -12.59, 12.59, y + 2.54, 0.114, 0.17)


def martin(g, h):
    b = h["street"]
    t = h["crown"]
    d = 2.36
    y = t - 4.21
    shell(g, b, t, 9.12, d, 2.77, 6.9, 1.54, 4.21, 5.91, y, True)
    for sign in (-1, 1):
        f = face(d, sign)
        for s in (-1, 1):
            border(g, f, s * 6.01, y - 3.37, 2.66, 2.37, 0.11)
            for i in (-1, 0, 1):
                figure(
                    g,
                    f,
                    s * 6.01 + i * 1.431,
                    y - 5.51,
                    3.8 - 0.98 * abs(i),
                    -s,
                    0.153,
                    (i + 1 + sign) % 3,
                )
            course(g, f, min(3.21 * s, 8.98 * s), max(3.21 * s, 8.98 * s), y - 6.02, 0.18, 0.29)
        lettering(g, f, "LVDOVICO MAGNO", y + 2.33, 0.183, 0.165, IRON, MID)
        # Abridged inscriptions. The dedication differs on the two faces.
        lettering(
            g,
            f,
            "VESONTIONE SEQVANISQVE" if sign > 0 else "QVOD LIMBVRGO CAPTO",
            y + 1.34,
            0.116,
            0.14,
            IRON,
            CLOSE,
        )
        course(g, f, -9.12, 9.12, y + 3.32, 0.15, 0.197)


def guard(g, p, k):
    """Eight uniformed figures, standing in contrapposto above the columns."""

    def limb(points, radii, m=STONE):
        pipe(g, [p(*a) for a in points], radii, m, MID, 7, True)

    s = 1 if k % 2 == 0 else -1
    for a in (-1, 1):
        limb(
            [(0.172 * a, 0, 1.22), (0.176 * a, 0.021, 0.719), (0.213 * a, 0.084 * a * s, 0.137)],
            [0.148, 0.122, 0.099],
        )
        bulb(
            g, p, (0.213 * a, 0.094 + 0.084 * a * s, 0.112), (0.128, 0.218, 0.108), WARM, MID, 7, 4
        )
        limb(
            [
                (0.321 * a, 0.008, 1.89),
                (0.385 * a, 0.026, 1.49),
                (0.321 * a, 0.185, 1.13 if a == s else 1.43),
            ],
            [0.129, 0.097, 0.086],
            LIME,
        )
    limb(
        [(0, 0, 0.996), (0, 0.018, 1.49), (0, 0, 1.83), (0, 0, 2.067)],
        [0.383, 0.277, 0.356, 0.173],
        CHALK,
    )
    g.beam(p(0.281 * s, 0.183, 1.915), p(-0.223 * s, 0.251, 1.167), 0.107, WARM, CLOSE, 0.053)
    limb(
        [(0.406 * s, 0.192, 0.023), (0.378 * s, 0.197, 1.41), (0.42 * s, 0.123, 2.35)],
        [0.045, 0.04, 0.031],
        SHADE,
    )
    head(g, p, 0.019 * s, 0.03, 2.239, 0.185, CHALK, WARM, MID)
    hat = 0.112 + 0.048 * (k % 4)
    limb(
        [(0, 0.027, 2.32), (0, 0.027, 2.378 + hat), (0, -0.006, 2.426 + hat)],
        [0.207, 0.229, 0.132],
        LIME,
    )
    if k % 3 != 1:
        limb(
            [(0.137 * s, 0.08, 2.41), (0.199 * s, 0.026, 2.663), (0.168 * s, -0.042, 2.82)],
            [0.052, 0.078, 0.017],
        )


def quadrige(g, h):
    b = h["street"]
    t = (h["attic"] + h["pier"]) * 0.5
    y = b + 10.51
    d = 3.326
    shell(g, b, t, 11.45, d, 3.37, 6.4, 1.47, 4.07, 7.41, y)
    for sign in (-1, 1):
        f = face(d, sign)
        for s in (-1, 1):
            for u in (4.65, 10.177):
                x = s * u
                z = sign * (d + 0.663)
                g.box(x - 0.784, z - 0.77, x + 0.784, z + 0.77, b - 0.39, b + 1.49, LIME)
                lathe(
                    g,
                    x,
                    z,
                    [
                        (b + 1.48, 0.665),
                        (b + 1.69, 0.675),
                        (b + 1.861, 0.492),
                        (y - 1.102, 0.433),
                        (y - 0.41, 0.642),
                    ],
                    ROSE,
                    FAR,
                    18,
                )
                for k, r, w in (
                    (b + 1.822, 0.587, 0.136),
                    (y - 1.126, 0.529, 0.172),
                    (y - 0.363, 0.688, 0.144),
                ):
                    lathe(g, x, z, [(k - w, r - 0.089), (k, r), (k + w, r - 0.094)], LIME, MID, 16)
                for j in range(9):
                    a = 2 * pi * j / 9
                    g.beam(
                        (x + 0.48 * cos(a), z + 0.48 * sin(a), y - 1.102),
                        (x + 0.703 * cos(a), z + 0.703 * sin(a), y - 0.47),
                        0.219,
                        STONE,
                        MID,
                        0.14,
                        True,
                    )
                g.box(
                    x - 0.77, z - 0.768, x + 0.77, z + 0.768, y - 0.34, y + 0.618, LIME, bottom=True
                )
                g.box(x - 0.668, z - 0.693, x + 0.668, z + 0.693, y + 0.617, y + 0.837, STONE)
                pose = (4 if sign < 0 else 0) + (2 if u > 8 else 0) + (1 if s > 0 else 0)
                guard(g, frame(pi if sign < 0 else 0, (x, z, y + 0.829)), pose)
            border(g, f, s * 7.41, b + 7.86, 1.87, 1.54, 0.123)
            for i in (-1, 0, 1):
                figure(g, f, s * 7.41 + i * 0.94, b + 6.486, 2.43 - 0.45 * abs(i), s, 0.153, 1 + i)
            wreath(g, f, 7.4 * s, y + 1.934, 0.907, 0.26)
        border(g, f, 0, y + 1.934, 4.073, 1.103, 0.128)
        # Fine engraved lines represent the scale of the dedication.
        # Avoid inventing words which are not legible in the source.
        for j, r in enumerate((2.41, 3.54, 3.19, 3.48, 2.69, 2.27)):
            for a, c in ((-r, -r * 0.31), (-r * 0.279, r * 0.37), (r * 0.404, r)):
                wall_panel(
                    g, f, a, c, y + 2.641 - 0.274 * j, y + 2.707 - 0.274 * j, BRASS, 0.192, CLOSE
                )
        course(g, f, -11.44, 11.44, y - 0.783, 0.551, 0.184, (21, (157, 84, 68)), FAR)
        for j in range(10):
            wreath(g, f, -10.59 + 2.342 * j, y - 1.651, 0.332, 0.213)
    team(g, t, h["crown"])
