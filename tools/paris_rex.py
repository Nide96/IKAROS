"""Grand Rex. Rounded entrance on the corner of the boulevard and rue Poissonnière."""

from math import cos, sin, pi
import shapely as sh
from paris_halles_mesh import FAR, MID, STONE, LIME, WARM
from paris_industrial import lathe
from paris_ordres import LEAD, PANE
from paris_paroisses import course
from paris_montmartre import lettering, NEON, GOLD, BULB
from paris_quais import band, glass_grid, PANEL
from paris_campus import plans, perimeter
from paris_front import volume

CREAM = (4, (226, 219, 196))
TEAL = (43, (51, 85, 87))
VERMILION = (43, (162, 56, 39))
GILT = (43, (211, 168, 75))


def rex(g, h, site):
    b = h["street"]
    e = h["roof_front"]
    p = plans(site)
    base = (
        sh.union_all(list(p.values()))
        .buffer(0.18, join_style="mitre")
        .buffer(-0.18, join_style="mitre")
        .simplify(0.34)
    )
    # The stage block, auditorium and the sign form three very different
    # profiles. The tower is a cylinder whose front quarter steps down
    # to the marquee, centred on the corner visible in the point cloud.
    volume(g, base, b - 1.6, e, CREAM, LEAD)
    volume(
        g,
        base.intersection(sh.box(-35, -27, -18, 18)),
        e - 0.02,
        h["roof_stage"] - 0.27,
        WARM,
        LEAD,
    )
    g.box(-18, -8.89, 12.41, 3.43, e - 0.061, h["roof_house"] - 0.24, STONE, cap=LEAD)
    for a, c, f, w in perimeter(base):
        if w < 1.6:
            continue
        n = max(1, round(w / 2.29))
        glass_grid(g, f, 0.12, w - 0.12, b + 0.18, b + 4.18, n, 2, PANEL, TEAL)
        if max(a[1], c[1]) > 5.1 or min(a[0], c[0]) < -20.1:
            for j in range(3):
                y = b + 6.48 + 4.89 * j
                for i in range(n):
                    u = (i + 0.5) * w / n
                    band(g, f, u - 0.43, u + 0.43, y, y + 2.01, PANE, 0.095, MID)
        course(g, f, 0, w, e - 0.53, 0.74, 0.38, LIME)
        course(g, f, 0, w, b + 4.31, 0.53, 1.42, TEAL)

    # The boulevard is oblique to the local block. Project all borders
    # and the geometric sign in the same facade coordinates.
    def face(u, y, d=0):
        return -4.11 - u * 0.989 + d * 0.151, -20.71 - u * 0.151 - d * 0.989, y

    for j in range(3):
        course(g, face, -14.5, 13.67, e - 1.09 - 0.54 * j, 0.19, 0.52, GILT)
    for j in (-1, 1):
        for k in range(3):
            u = j * (11.31 + 0.46 * k)
            band(g, face, u - 0.151, u + 0.151, b + 5.73, e - 2.31, VERMILION, 0.61, MID)
    band(g, face, -11.1, 11.1, b + 7.13, e - 2.53, CREAM, 0.687, FAR)
    lettering(g, face, "REX", b + 11.41, 1.16, 0.89, VERMILION, MID)
    for sign in (-1, 1):
        for j in range(2):
            x = sign * 9.39 + j * 0.13
            g.beam(face(x, b + 12.37, 0.91), face(x + 1.3 * sign, b + 12.37, 0.91), 0.22, GILT, MID)
    # Close all four edges between the two painted faces so letters
    # from the other side do not shine through in a raking view.
    for q in (0.76, 3.44):
        at = lambda a, y: face(12.64 + a, y, q)
        g.quad(
            at(-0.5, b + 6.55), at(0.5, b + 6.55), at(0.5, e + 1.04), at(-0.5, e + 1.04), TEAL, FAR
        )
    for y in (b + 6.55, e + 1.04):
        g.quad(
            face(12.14, y, 0.76),
            face(13.14, y, 0.76),
            face(13.14, y, 3.44),
            face(12.14, y, 3.44),
            TEAL,
            FAR,
        )
    for sign in (-1, 1):
        f = lambda u, y, d=0: face(12.64 + sign * (0.39 + d), y, 2.1 - u * sign)
        band(g, f, -1.34, 1.34, b + 6.55, e + 1.04, TEAL, 0.11, FAR)
        for j, letter in enumerate("REX"):
            lettering(g, f, letter, e - 3.97 - 4.91 * j, 0.644, 0.181, GOLD, MID)
        for u in (-1.24, 1.24):
            g.beam(f(u, b + 6.54, 0.21), f(u, e + 1.14, 0.21), 0.095, GOLD, MID)
    x, z, t = 11.26, -11.48, h["sign"]
    lathe(
        g,
        x,
        z,
        [
            (b - 0.63, 6.52),
            (b + 4.1, 6.52),
            (b + 5.32, 7.19),
            (b + 5.72, 6.18),
            (e - 0.48, 6.18),
            (e - 0.13, 6.58),
            (e + 0.12, 6.58),
            (e + 0.36, 4.14),
            (t - 4.2, 4.14),
            (t - 3.9, 4.54),
            (t - 3.6, 4.54),
        ],
        CREAM,
        FAR,
        32,
        True,
    )
    for j in range(16):
        a = j * pi / 8
        u, v = cos(a), sin(a)
        g.beam(
            (x + 4.21 * u, z + 4.21 * v, e + 0.49),
            (x + 4.21 * u, z + 4.21 * v, t - 3.87),
            0.34,
            GILT,
            FAR,
        )
        g.beam(
            (x + 4.27 * u, z + 4.27 * v, e + 0.53),
            (x + 4.27 * u, z + 4.27 * v, t - 4.51),
            0.126,
            GOLD,
            MID,
        )
        if j > 9 or j < 3:
            g.beam(
                (x + 6.19 * u, z + 6.19 * v, b + 5.65),
                (x + 6.19 * u, z + 6.19 * v, e - 0.13),
                0.71,
                TEAL,
                FAR,
            )
            g.beam(
                (x + 6.61 * u, z + 6.61 * v, b + 6.0),
                (x + 6.61 * u, z + 6.61 * v, e - 0.78),
                0.106,
                NEON,
                MID,
            )
    for y, r, tint in (
        (b + 4.11, 7.82, TEAL),
        (b + 4.66, 7.91, NEON),
        (b + 4.95, 7.82, BULB),
        (e + 0.32, 6.41, GOLD),
        (t - 5.01, 4.37, GOLD),
    ):
        lathe(g, x, z, [(y, r), (y + 0.21, r)], tint, FAR, 40)
    g.post((x, z), 7.91, b + 4.16, b + 4.65, TEAL, FAR, 40)
    for j in range(24):
        a = 2 * pi * j / 24
        g.post((x + 6.57 * cos(a), z + 6.57 * sin(a)), 0.103, b - 0.47, b + 4.25, GILT, MID)
    for j in range(3):
        a = -pi / 4 + 2 * pi * j / 3
        u, v = cos(a), sin(a)
        crest = lambda k, y, d=0: (x + (2.18 + d) * u + k * v, z + (2.18 + d) * v - k * u, y)
        # A triangular backing screens the two return signs.
        band(g, crest, -3.76, 3.76, t - 3.64, t - 0.32, (43, (34, 41, 46)), -0.003, FAR)
        lettering(g, crest, "REX", t - 3.39, 0.527, 0.156, GOLD, MID)
        for k in (-2.62, 0, 2.62):
            g.beam(crest(k, t - 4.31), crest(k, t - 0.63), 0.118, TEAL, FAR)
    for i in range(7):
        a = pi * (i - 5) / 11
        f = lambda k, y, d=0: (
            x + (6.63 + d) * cos(a) - k * sin(a),
            z + (6.63 + d) * sin(a) + k * cos(a),
            y,
        )
        glass_grid(g, f, -0.86, 0.86, b + 0.07, b + 3.99, 2, 2, PANEL, GILT)
