"""Upper storeys of the three Grands Boulevards arcades.

In the local frame +u goes north and +v east. Heights are relative to the
walking surface. The caller adds the floor profile exactly once at export.
"""

from itertools import pairwise
from math import cos, hypot, pi, sin, tau

import numpy as np
from paris_halles_mesh import BRONZE, CLOSE, FAR, GLASS, IRON, LIME, STONE, TRIM
from paris_industrial import CLEAR
from paris_montorgueil_marche import _letters

ENAMEL = (0, (244, 235, 211))
INK = (0, (35, 40, 54))
GILT = (49, (216, 173, 95))
OAK = (48, (109, 65, 47))
LIT = (14, (245, 204, 139))
CELADON = (48, (85, 114, 110))
PARGET = (0, (220, 205, 179))


def rise(f):
    """Drop from longitudinal ridge to the top of the zinc curb, metres."""
    return {
        "panoramas": 1.60,
        "jouffroy": 2.26,
        "jouffroy_nord": 1.84,
        "verdeau": 2.56,
    }[f.name]


def _cross_section(f):
    # Profiles from the transverse sections of the IGN point cloud. Preserve
    # a sharp crown, roll out the shoulders of the two pointed vaults.
    if f.name == "panoramas":
        side = [(0.0, 0.0), (1.0, 1.0)]
    elif f.name == "verdeau":
        side = [
            (0.0, 0.0),
            (0.29, 0.145),
            (0.52, 0.31),
            (0.72, 0.51),
            (0.89, 0.74),
            (1.0, 1.0),
        ]
    else:
        side = [(0.0, 0.0), (0.34, 0.18), (0.64, 0.405), (0.875, 0.67), (1.0, 1.0)]
    return [
        (v * f.width, f.ridge - y * rise(f))
        for v, y in [(-v, y) for v, y in side[:0:-1]] + side
    ]


def _roof(g, f, section, bays):
    a, b = f.glass

    def roof(u):
        return [(u, v, h - f.floor(u)) for v, h in section]

    # One continuous pane per facet. Secondary glazing bars use one face
    # on either side of the glass, preserving the silhouette from above.
    edges = list(zip(roof(a), roof(b)))
    for (p, q), (r, s) in pairwise(edges):
        g.quad(p, q, s, r, CLEAR)
    for p, q in edges:
        g.beam(p, q, 0.072 if p[1] == 0 else 0.039, IRON, FAR, depth=0.073)
    for u in bays:
        g.strips(roof(u), 0.077, IRON, FAR, depth=0.104)
    for x, z in pairwise(bays):
        for u in np.linspace(x, z, 7)[1:-1]:
            for p, q in pairwise(roof(u)):
                for side in (-1, 1):
                    _, v, y = p
                    _, w, t = q
                    g.quad(
                        (u - 0.016, v, y + 0.018 * side),
                        (u + 0.016, v, y + 0.018 * side),
                        (u + 0.016, w, t + 0.018 * side),
                        (u - 0.016, w, t + 0.018 * side),
                        IRON,
                        CLOSE,
                    )
    if f.name == "panoramas":
        # Separate short ventilators at the ridge of the pitched roof.
        for x, z in list(pairwise(bays))[1::3]:
            for sign in (-1, 1):

                def vent(u, v, sign=sign):
                    return u, sign * v, f.ridge - f.floor(u) + 0.17 - 0.84 * v

                g.quad(vent(x, 0), vent(z, 0), vent(z, 0.38), vent(x, 0.38), CLEAR)
                for v in (0, 0.38) if sign > 0 else (0.38,):
                    g.beam(vent(x, v), vent(z, v), 0.042, IRON, FAR)
                for u in (x, z):
                    g.beam(vent(u, 0), vent(u, 0.38), 0.052, IRON, FAR)
                    g.beam(
                        vent(u, 0.38),
                        (u, sign * 0.38, f.ridge - f.floor(u) - 0.38),
                        0.04,
                        IRON,
                        CLOSE,
                    )


def _lamp(g, f, u, side):
    # Box lanterns down the middle, copper shades at Jouffroy, six-sided
    # lanterns on scroll brackets at Verdeau.
    if not side:
        h, v, n, r = 4.65, 0, 4, 0.289
        top = f.ridge - rise(f) - f.floor(u) - 0.21
        g.beam((u, -f.width, top), (u, f.width, top), 0.039, IRON, FAR)
        g.beam((u, 0, top), (u, 0, h + 0.19), 0.028, IRON, FAR)
    else:
        v = side * (f.width - 0.50)
        h, n, r = 3.94, 6, 0.17
        g.strips(
            [
                (u, side * f.width, h + 0.52),
                (u, v + side * 0.11, h + 0.52),
                (u, v + side * 0.022, h + 0.48),
                (u, v, h + 0.41),
                (u, v, h + 0.14),
            ],
            0.031,
            IRON,
            CLOSE,
        )
        g.strips(
            [
                (u, v + side * (0.27 + 0.11 * cos(t)), h + 0.41 + 0.11 * sin(t))
                for t in np.linspace(pi / 2, 1.8 * pi, 7)
            ],
            0.022,
            BRONZE,
            TRIM,
        )

    def p(i, radius, y):
        t = tau * (i + 0.5) / n
        return u + radius * cos(t), v + radius * sin(t), h + y

    for i in range(n):

        def band(w, y, z, k, mat, i=i):
            g.quad(p(i, w, y), p(i + 1, w, y), p(i + 1, z, k), p(i, z, k), mat, CLOSE)

        if f.name.startswith("jouffroy"):
            g.tri(p(i, r, 0.06), p(i + 1, r, 0.06), p(0, 0, 0.20), BRONZE, CLOSE)
            band(r, 0.06, r, 0.002, OAK)
            band(r, 0.002, r * 0.68, -0.031, GILT)
            band(r * 0.68, -0.031, r * 0.55, -0.139, LIT)
            g.tri(
                p(i, r * 0.55, -0.139),
                p(i + 1, r * 0.55, -0.139),
                p(0, 0, -0.196),
                LIT,
                CLOSE,
            )
        else:
            g.tri(
                p(i, r, r * 0.75), p(i + 1, r, r * 0.75), p(0, 0, r * 1.41), IRON, CLOSE
            )
            band(r, r * 0.75, r, r * 0.57, IRON)
            band(r, r * 0.57, 0.61 * r, -1.03 * r, LIT)
            g.tri(
                p(i, 0.61 * r, -1.03 * r),
                p(i + 1, 0.61 * r, -1.03 * r),
                p(0, 0, -1.43 * r),
                BRONZE,
                CLOSE,
            )
            g.beam(p(i, r, r * 0.57), p(i, 0.61 * r, -1.03 * r), 0.022, IRON, CLOSE)


def _storeys(g, f, bays, side):
    v = f.width * side
    plain = f.name == "panoramas"
    a, b = f.glass

    def eave(u):
        return f.ridge - rise(f) - f.floor(u)

    # Above the Jouffroy stairs, the Grévin cornice and the stairway
    # occupy the last bay up to soffit level on opposite sides.
    limit = f.shop[1] if f.name == "jouffroy" else b
    g.quad(
        (a, v, 3.35), (limit, v, 3.35), (limit, v, eave(limit)), (a, v, eave(a)), PARGET
    )
    if limit < b:
        g.quad(
            (limit, v, f.soffit),
            (b, v, f.soffit),
            (b, v, eave(b)),
            (limit, v, eave(limit)),
            PARGET,
        )
    for dist, h, r, mat in [(0.02, 0.095, 0.15, LIME), (0.096, 0.19, 0.04, BRONZE)]:
        w = v - side * dist
        g.beam((a, w, eave(a) - h), (b, w, eave(b) - h), r, mat, FAR, depth=r * 1.25)
    for i, (l, r) in enumerate(pairwise(bays)):
        color = (
            (OAK, CELADON, BRONZE, INK)[(i + side) % 4]
            if f.name.startswith("jouffroy")
            else STONE
        )
        overpass = r > limit
        bottom = f.soffit + 0.09 if overpass else 3.42
        for y in (bottom, eave((l + r) * 0.5) - 0.38):
            g.beam(
                (l, v - 0.037 * side, y),
                (r, v - 0.037 * side, y),
                0.109,
                color,
                FAR,
                depth=0.138,
            )
        g.beam(
            (l, v - 0.041 * side, 3.38),
            (l, v - 0.041 * side, eave(l) - 0.18),
            0.103,
            color,
            FAR,
        )
        count = 2 if plain else 4
        for p, q in pairwise(np.linspace(l + 0.07, r - 0.07, count + 1)):
            margin = 0.37 if plain else 0.044
            start, end = p + margin, q - margin
            top = eave((l + r) * 0.5) - 0.463
            low = 3.88 if plain else bottom + 0.082
            w = v - 0.023 * side
            g.wall((start, w), (end, w), low, top, GLASS)
            w -= 0.023 * side
            for u in (start, end):
                g.beam((u, w, low), (u, w, top), 0.04, color, CLOSE)
            for y in (low, low + 0.52 * (top - low), top - 0.21 * (top - low)):
                g.beam((start, w, y), (end, w, y), 0.044, color, CLOSE)
            if plain:
                g.beam(
                    ((p + q) * 0.5, w, low),
                    ((p + q) * 0.5, w, top),
                    0.039,
                    ENAMEL,
                    CLOSE,
                )
                g.beam(
                    (start, v - 0.102 * side, low + 0.48),
                    (end, v - 0.102 * side, low + 0.48),
                    0.035,
                    IRON,
                    CLOSE,
                )
                for u in (start, end):
                    g.beam(
                        (u, v - 0.102 * side, low + 0.48),
                        (u, v, low + 0.48),
                        0.036,
                        IRON,
                        CLOSE,
                    )
        if not plain and not overpass and (i % 2 == (side > 0)):
            _lamp(g, f, (l + r) * 0.5, side)


def _clock(g, u, y, verdeau):
    # Both dials look south. Fine strokes lie in the dial plane, positive
    # local v to the right as seen from the south. No runtime clock texture.
    def p(depth, v, w):
        return u - depth, v, y + w

    def at(depth, r, t):
        return p(depth, r * sin(t), r * cos(t))

    # Moulded stucco and fluted rim, with a projecting brass bezel.
    rings = [
        (0.052, 0.705, LIME),
        (0.123, 0.651, STONE),
        (0.124, 0.612, PARGET),
        (0.159, 0.567, ENAMEL),
        (0.169, 0.519, BRONZE),
        (0.198, 0.482, GILT),
        (0.191, 0.438, ENAMEL),
    ]
    for t, b in pairwise(np.linspace(0, tau, 41)):
        for (d, r, _), (e, q, mat) in pairwise(rings):
            g.quad(at(d, r, t), at(d, r, b), at(e, q, b), at(e, q, t), mat, CLOSE)
        g.tri(p(0.191, 0, 0), at(0.191, 0.438, t), at(0.191, 0.438, b), ENAMEL, CLOSE)
        if verdeau and (t < pi * 0.5 or t >= pi * 1.5):
            g.quad(
                at(0.075, 0.69, t),
                at(0.075, 0.69, b),
                at(0.06, 0.815, b),
                at(0.06, 0.815, t),
                LIME,
                CLOSE,
            )
        g.quad(
            at(-0.161 if verdeau else 0, 0.705, t),
            at(-0.161 if verdeau else 0, 0.705, b),
            at(0.052, 0.705, b),
            at(0.052, 0.705, t),
            STONE,
            CLOSE,
        )
    # Leaf relief below the clock.
    for sign in (-1, 1):
        for j in range(6):
            t = pi + sign * (0.36 + j * 0.18)
            tip = at(0.147, 0.84, t + sign * 0.137)
            base = at(0.155, 0.55, t)
            ridge = at(0.25, 0.68, t + sign * 0.043)
            for s in (-1, 1):
                g.quad(
                    at(0.147, 0.69, t + s * 0.095),
                    base,
                    ridge,
                    tip,
                    STONE if s > 0 else ENAMEL,
                    TRIM,
                )
    # Roman hours, minute marks and two fixed hands (10:49 and 06:12).
    for i in range(60):
        angle = i * tau / 60
        if i % 5:
            g.quad(
                at(0.203, 0.407, angle - 0.012),
                at(0.203, 0.407, angle + 0.012),
                at(0.203, 0.426, angle + 0.012),
                at(0.203, 0.426, angle - 0.012),
                BRONZE,
                TRIM,
            )
            continue

        def stroke(x, z, xx, zz, angle=angle):
            r = 0.006 / hypot(xx - x, zz - z)
            dx, dz = (zz - z) * r, -(xx - x) * r

            def tip(t, h):
                return p(
                    0.204,
                    t * cos(angle) + h * sin(angle),
                    h * cos(angle) - t * sin(angle),
                )

            g.quad(
                tip(x - dx, z - dz),
                tip(x + dx, z + dz),
                tip(xx + dx, zz + dz),
                tip(xx - dx, zz - dz),
                INK,
                TRIM,
            )

        number = (
            "XII",
            "I",
            "II",
            "III",
            "IV",
            "V",
            "VI",
            "VII",
            "VIII",
            "IX",
            "X",
            "XI",
        )[i // 5]
        for j, char in enumerate(number):
            x = 0.043 * (j - (len(number) - 1) / 2)
            if char == "I":
                stroke(x, 0.31, x, 0.416)
            else:
                stroke(x - 0.014, 0.416, x + 0.014 if char == "X" else x, 0.31)
                stroke(x + 0.014, 0.416, x - 0.014 if char == "X" else x, 0.31)
    for i, angle in enumerate(
        [(10 + 49 / 60) * tau / 12, 49 * tau / 60]
        if verdeau
        else [(6 + 12 / 60) * tau / 12, 12 * tau / 60]
    ):
        d = 0.225 + i * 0.012
        g.quad(
            at(d, 0.082, angle + pi),
            at(d, 0.117, angle + 0.22),
            at(d, 0.36 if i else 0.268, angle),
            at(d, 0.117, angle - 0.22),
            INK,
            CLOSE,
        )
    for j in range(12):
        g.tri(
            p(0.247, 0, 0),
            at(0.246, 0.031, j * tau / 12),
            at(0.246, 0.031, (j + 1) * tau / 12),
            GILT,
            CLOSE,
        )


def _gable(g, f, section, end):
    v = f.width
    sign = 1 - 2 * end
    # Inset the tympanum behind the 77 mm end rib. The zinc roof liner
    # lies exactly on the plane of the opening, from eave to old roof.
    u = f.glass[end] + 0.024 * sign
    floor = f.floor(u)
    eave = f.ridge - rise(f) - floor
    h = f.soffit
    chopin = f.name == "jouffroy" and end
    verdeau = f.name == "verdeau" and end
    w = u + sign * 0.036
    # Gable is closed down to the underside of the entrance or connector.
    # Dark backing instead of a second glass pane against an original roof.
    for (x, y), (xx, yy) in pairwise(section):
        g.quad((u, x, h), (u, xx, h), (u, xx, yy - floor), (u, x, y - floor), LIME)
    for y in (h + 0.075, eave - 0.15):
        g.beam((w, -v, y), (w, v, y), 0.12, LIME, FAR, depth=0.15)
        g.beam(
            (w + sign * 0.079, -v, y + 0.067),
            (w + sign * 0.079, v, y + 0.067),
            0.034,
            BRONZE,
            CLOSE,
        )
    if chopin:
        # Windows above the Hôtel Chopin and fan moulding around its dormer.
        for x1, x2 in ((-1.69, -0.87), (-0.60, 0.60), (0.87, 1.69)):
            g.wall((w, x1), (w, x2), h + 0.34, eave - 0.45, GLASS)
            for x in (x1, (x1 + x2) * 0.5, x2):
                g.beam(
                    (w - 0.029, x, h + 0.34),
                    (w - 0.029, x, eave - 0.44),
                    0.049,
                    ENAMEL,
                    CLOSE,
                )
            for y in (h + 0.34, h + 1.69, eave - 1.42, eave - 0.44):
                g.beam((w - 0.028, x1, y), (w - 0.028, x2, y), 0.067, ENAMEL, CLOSE)
            # Diamond lattice in the lower panels of the three windows.
            for slope in (-1, 1):
                for start in np.arange(x1 - 1.34 + 0.064, x2 - 0.045, 0.142):
                    l = max(x1, start)
                    r = min(x2, start + 1.34)
                    y = h + 0.34 if slope > 0 else h + 1.68
                    left = y + slope * (l - start)
                    right = y + slope * (r - start)
                    x = w - 0.016 * slope - 0.027
                    g.quad(
                        (x, l, left - 0.011),
                        (x, l, left + 0.011),
                        (x, r, right + 0.011),
                        (x, r, right - 0.011),
                        BRONZE,
                        TRIM,
                    )
        for side in (-1, 1):
            x = 0.736 * side
            g.beam((w, x, h + 0.19), (w, x, eave - 0.23), 0.116, LIME, CLOSE)
            g.strips(
                [
                    (w - 0.094, x + 0.091 * cos(t), h + 1.77 + 0.091 * sin(t))
                    for t in np.linspace(0, tau, 13)
                ],
                0.042,
                ENAMEL,
                TRIM,
            )
        for x in np.linspace(-v + 0.095, v - 0.095, 32):
            g.box(
                u - 0.139,
                x - 0.025,
                u - 0.023,
                x + 0.025,
                eave - 0.311,
                eave - 0.21,
                PARGET,
                TRIM,
                bottom=True,
            )
        g.wall((w, -0.53), (w, 0.53), eave + 0.39, eave + 1.66, GLASS)
        for x in (-0.54, 0, 0.54):
            g.beam(
                (w - 0.028, x, eave + 0.42),
                (w - 0.028, x, eave + 1.72),
                0.059,
                ENAMEL,
                CLOSE,
            )
        g.beam(
            (w - 0.028, -0.6, eave + 1.7),
            (w - 0.028, 0.6, eave + 1.7),
            0.097,
            ENAMEL,
            CLOSE,
        )
        for x, y in section:
            if abs(x) > 0.55:
                g.beam(
                    (w, 0.56 * np.sign(x), eave + 0.46),
                    (w, x, y - floor),
                    0.049,
                    ENAMEL,
                    CLOSE,
                )
        _clock(g, u, eave + 0.51, False)
        return
    # Square mesh on the high light at the end of the arcade.
    base = h + 1.88 if verdeau else h + 0.20

    def peak(x):
        return np.interp(x, *zip(*section)) - floor - 0.07

    # Include the exact cross-section vertices in the fanlight.
    cuts = sorted(set([x for x, y in section] + list(np.linspace(-v, v, 9))))
    for x, xx in pairwise(cuts):
        if xx - x > 0.001:
            g.quad(
                (w, x, base), (w, xx, base), (w, xx, peak(xx)), (w, x, peak(x)), GLASS
            )
    k = w + sign * 0.029
    for x in np.linspace(-v + 0.04, v - 0.04, 9):
        g.beam((k, x, base), (k, x, peak(x)), 0.038, IRON, CLOSE)
    arr = [(y - floor - 0.07, x) for x, y in reversed(section) if x >= 0]
    for y in np.arange(base + 0.42, f.ridge - floor - 0.17, 0.42):
        span = np.interp(y, *zip(*arr))
        g.beam((k, -span, y), (k, span, y), 0.036, IRON, CLOSE)
    if verdeau:
        # Projecting sill and lintel roses below the clock.
        for x in (-v + 0.225, v - 0.225):
            g.box(
                u - 0.29,
                x - 0.102,
                u,
                x + 0.102,
                h + 0.15,
                h + 0.84,
                LIME,
                CLOSE,
                bottom=True,
            )
            g.beam(
                (u - 0.04, x, h + 0.15), (u - 0.34, x, h + 0.84), 0.151, STONE, CLOSE
            )
            g.beam(
                (u - 0.03, x, h + 0.98), (u - 0.03, x, h + 1.72), 0.15, ENAMEL, CLOSE
            )
        for y in (h + 0.86, h + 1.69):
            g.beam((u - 0.108, -v, y), (u - 0.108, v, y), 0.22, LIME, FAR, depth=0.31)
            g.beam(
                (u - 0.226, -v, y + 0.07),
                (u - 0.226, v, y + 0.07),
                0.026,
                BRONZE,
                CLOSE,
            )
        # No continuous cornice across the face of the clock.
        for side in (-1, 1):
            g.beam(
                (u - 0.055, 0.71 * side, base),
                (u - 0.055, v * side, base),
                0.154,
                ENAMEL,
                CLOSE,
            )
            for x in np.linspace(0.80, v - 0.07, 8) * side:
                g.box(
                    u - 0.156,
                    x - 0.03,
                    u - 0.091,
                    x + 0.03,
                    base - 0.24,
                    base - 0.05,
                    STONE,
                    TRIM,
                    bottom=True,
                )
        _clock(g, u - 0.177, h + 1.826, True)


def _stern(g, f, u, inscription):
    # Two transverse arch rings at the Galerie des Variétés crossing.
    v = f.width
    h = f.ridge - rise(f) - f.floor(u)
    arch = [(v * cos(t), 3.49 + 1.46 * sin(t)) for t in np.linspace(0, pi, 21)]
    for (p, y), (q, z) in pairwise(arch):
        for x in (u - 0.17, u + 0.17):
            g.quad((x, p, y), (x, q, z), (x, q, h), (x, p, h), LIME)
            g.beam((x, p, y), (x, q, z), 0.086, STONE, FAR)
        g.quad(
            (u - 0.17, p, y),
            (u + 0.17, p, y),
            (u + 0.17, q, z),
            (u - 0.17, q, z),
            STONE,
        )
    g.quad(
        (u - 0.17, -v, h), (u + 0.17, -v, h), (u + 0.17, v, h), (u - 0.17, v, h), PARGET
    )
    for sign in (-1, 1):
        x = u + sign * 0.204
        g.beam((x, -v, h - 0.15), (x, v, h - 0.15), 0.14, STONE, FAR)
        for s in (-1, 1):
            g.strips(
                [
                    (x, 1.127 * s + 0.332 * cos(t), 5.58 + 0.332 * sin(t))
                    for t in np.linspace(0, tau, 17)
                ],
                0.039,
                STONE,
                CLOSE,
            )
        g.box(
            x - 0.074, -0.12, x + 0.074, 0.12, 4.914, 5.624, STONE, CLOSE, bottom=True
        )
        for depth in (0.11, 0.18):
            y = h - depth
            g.beam(
                (x + sign * 0.057, -v, y),
                (x + sign * 0.057, v, y),
                0.055,
                ENAMEL,
                CLOSE,
            )
        for z in np.linspace(-v + 0.067, v - 0.067, 22):
            g.box(
                x - 0.05,
                z - 0.035,
                x + 0.056,
                z + 0.035,
                h - 0.307,
                h - 0.221,
                PARGET,
                TRIM,
                bottom=True,
            )
    if inscription:
        # Hand-set lettering facing rue Saint-Marc, mirrored from the
        # default convention of a sign facing along the positive u axis.
        for text, centre, y, width, k in [
            ("STERN", -0.696, 5.69, 1.034, 0.046),
            ("GRAVEUR", 0.696, 5.69, 1.034, 0.046),
            ("CARTES DE VISITE", 0, 6.524, 2.62, 0.043),
        ]:
            x = u - 0.270
            g.box(
                x,
                centre - width * 0.5,
                u - 0.16,
                centre + width * 0.5,
                y - 0.195,
                y + 0.195,
                INK,
                CLOSE,
                bottom=True,
            )
            for e in (-1, 1):
                g.beam(
                    (x, centre - width * 0.5, y + e * 0.182),
                    (x, centre + width * 0.5, y + e * 0.182),
                    0.013,
                    GILT,
                    TRIM,
                )
            index = len(g.batches[CLOSE])
            _letters(g, text, x - 0.012, -centre, y, width - 0.08, k, CLOSE, GILT)
            for i in range(index, len(g.batches[CLOSE])):
                points, *attrs = g.batches[CLOSE][i]
                g.batches[CLOSE][i] = ([(x, -z, y) for x, z, y in points], *attrs)


def nave(g, f):
    """Emit the upper work for one uninterrupted ridge."""
    section = _cross_section(f)
    a, b = f.glass
    bays = np.linspace(a, b, 1 + round((b - a) / 4.21))
    _roof(g, f, section, bays)
    for side in (-1, 1):
        _storeys(g, f, bays, side)
    for end in (0, 1):
        _gable(g, f, section, end)
    if f.name == "panoramas":
        _stern(g, f, 56.43, True)
        _stern(g, f, 60.09, False)
        for u in bays[1:-1:2]:
            if abs(u - 58.26) > 3:
                _lamp(g, f, u, 0)
