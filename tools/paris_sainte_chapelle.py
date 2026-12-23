"""Sainte-Chapelle, exterior in the royal precinct on the Île de la Cité.

The x axis follows the ridge towards the apse. The two measured roof
planes meet at x=0, z=0 below the openwork spire. The west porch is open.
All the ornaments are new stylised geometry, not a resampled photo mesh.
"""

import itertools
from math import cos, pi, sin, tau

import numpy as np
import shapely as sh
from paris_anges import parapet, weathervane
from paris_eustache import arc, arch
from paris_halles_mesh import (
    CLOSE,
    FAR,
    LIME,
    MID,
    SHADE,
    STONE,
    VITRAIL,
    WARM,
    WOOD,
    circle,
    plane,
    sides,
)
from paris_industrial import disc, lathe
from paris_portals import portal
from paris_statues import block, bulb, frame

LEAD = (4, (124, 130, 135))
EDGE = (43, (188, 183, 165))
FINIAL = (44, (95, 91, 78))
FORGE = (43, (68, 66, 65))
GILT = (44, (201, 152, 65), 221)
FRET = (0, (228, 217, 192))
TRACERY = (38, (198, 183, 157), 8)
TALL = (35, (68, 81, 104), 3)
INK = (0, (63, 57, 51))
R = 6.13
START = -15.24
END = 10.72


def ogive(t):
    return max(0.0, 2.25 - (0.5 + abs(t)) ** 2) ** 0.5 / 2**0.5


def lancet(g, a, b, narrow, wall, base, parapet):
    """Two or four lances under a common pointed head, with a true reveal."""
    face, w = plane(a, b)
    centre = w * 0.5

    def p(i, y, d=0.064):
        return face(centre + i, y, d)

    r = centre - (0.32 if narrow else 0.51)
    low = base + 8.84
    spring = parapet - (5.27 if narrow else 6.66)
    rise = parapet - spring - 2.29
    # Splayed moulding on a slightly recessed, opaque stained-glass insert.
    vertices = [(-r, low), (-r, spring)]
    for t in np.linspace(-1, 1, 13)[1:]:
        vertices.append((r * t, spring + rise * ogive(t)))
    vertices.append((r, low))
    for (x, y), (xx, yy) in itertools.pairwise(vertices):
        g.tri(
            p(0, low),
            p(x, y),
            p(xx, yy),
            TALL,
            FAR,
            ((0.0, 0.0), (x, y - low), (xx, yy - low)),
        )
        g.quad(
            p(x, y),
            p(xx, yy),
            p(1.05 * xx, yy + 0.065, 0.26),
            p(1.05 * x, y + 0.065, 0.26),
            WARM,
            MID,
        )
        g.beam(
            p(1.05 * x, y + 0.065, 0.25),
            p(1.05 * xx, yy + 0.065, 0.25),
            0.167,
            LIME,
            MID,
        )
    g.beam(p(-r - 0.12, low, 0.17), p(r + 0.12, low, 0.17), 0.18, LIME, MID, 0.42)
    n = 2 if narrow else 4
    h = spring - 0.81
    for j in range(1, n):
        x = r * (2 * j / n - 1)
        g.beam(
            p(x, low, 0.18),
            p(x, h, 0.18),
            0.13 if j == n // 2 else 0.081,
            LIME,
            MID,
            0.175,
        )
    for j in range(n):
        xx = r * ((2 * j + 1) / n - 1)
        for side in (-1, 1):
            g.strips(
                [
                    p(xx + side * t * r / n, h + 0.918 * ogive(t), 0.17)
                    for t in (0, 0.55, 0.88, 1.0)
                ],
                0.087,
                STONE,
                MID,
            )
    # Traceries and iron cross ties fade independently of the tall glass.
    for i in range(1, 7):
        y = low + (h - low) * i / 7
        g.beam(p(-r, y, 0.122), p(r, y, 0.122), 0.038, FORGE, CLOSE)
    for dx, dy, rad in (
        [(0, 0.73, 0.45)]
        if narrow
        else [(-r * 0.405, 0.77, 0.588), (r * 0.405, 0.77, 0.588), (0, 1.98, 0.54)]
    ):
        arc(g, face, centre + dx, spring + dy, rad, 0.104, 0.206, STONE, MID, 12, True)
        for j in range(4):
            phi = j * tau / 4
            arc(
                g,
                face,
                centre + dx + 0.53 * rad * cos(phi),
                spring + dy + 0.53 * rad * sin(phi),
                0.42 * rad,
                0.061,
                0.19,
                LIME,
                CLOSE,
                8,
                True,
            )
    # The upper gable carries a separate stone profile, with a crocket at its tip.
    for side in (-1, 1):
        g.beam(
            p(side * (r + 0.18), spring + 1.09, 0.34),
            p(0, parapet + 0.34, 0.34),
            0.191,
            STONE,
            FAR,
            0.33,
        )
        g.beam(
            p(side * (r + 0.14), spring + 0.82, 0.35),
            p(0, parapet + 0.01, 0.35),
            0.084,
            LIME,
            CLOSE,
        )
    g.post(p(0, 0, 0.29)[:2], 0.067, parapet + 0.17, parapet + 1.01, FINIAL, MID, 5)
    # Low chapel, two smaller windows per straight bay and a blind plinth.
    for i in range(n // 2):
        arch(
            g,
            face,
            (i + 0.5) * w / (n // 2),
            base + 2.55,
            base + 4.36,
            r * 0.725 / (n // 2),
            VITRAIL,
            divisions=2,
            rise=0.85,
            reach=MID,
            tracery=False,
        )
    for y, width, depth in [
        (base + 1.9, 0.26, 0.38),
        (base + 5.88, 0.18, 0.18),
        (base + 7.13, 0.37, 0.45),
        (base + 7.51, 0.157, 0.33),
        (parapet - 0.26, 0.291, 0.37),
    ]:
        g.beam(p(-centre, y, 0.08), p(centre, y, 0.08), width, wall, MID, depth)


def pinnacle(g, x, z, low, h, r, stone=STONE, reach=MID):
    lathe(
        g,
        x,
        z,
        [
            (low, r),
            (low + 0.09 * h, r * 1.22),
            (low + 0.13 * h, r * 0.87),
            (low + 0.27 * h, r * 0.84),
            (low + 0.32 * h, r * 0.97),
            (low + 0.81 * h, r * 0.199),
            (low + 0.845 * h, r * 0.413),
            (low + 0.873 * h, r * 0.205),
            (low + h, 0.019),
        ],
        stone,
        reach,
        6,
        True,
    )
    for i in range(3):
        t = 0.4 + i * 0.123
        g.post(
            (x, z),
            r * (1.12 - 0.96 * t),
            low + h * t,
            low + h * t + 0.064 * h,
            LIME,
            CLOSE,
            5,
        )


def pier(g, c, angle, base, roof, w):
    p = frame(angle, (*c, 0))
    block(g, p, -w, w, -0.16, 1.73, base, base + 6.6, WARM)
    block(g, p, -w * 0.82, w * 0.82, -0.166, 1.52, base + 6.56, roof - 0.58, STONE)
    for level in (base + 7.28, base + 14.28, base + 21.28):
        hi = min(level + 6.83, roof - 0.88)
        if hi > level:
            g.quad(
                p(-w * 0.8, 1.534, hi),
                p(w * 0.8, 1.534, hi),
                p(w * 0.8, 1.534, level),
                p(-w * 0.8, 1.534, level),
                TRACERY,
                MID,
            )
    # Strip courses step inwards as the slender buttress rises.
    for h, d, t in [
        (base + 1.2, 1.89, 0.36),
        (base + 6.8, 1.79, 0.41),
        (base + 13.94, 1.62, 0.218),
        (roof - 3.63, 1.61, 0.229),
        (roof - 0.67, 1.68, 0.37),
    ]:
        block(g, p, -w - 0.035, w + 0.035, -0.145, d, h - 0.13, h + t, LIME, MID)
    g.beam(
        p(0, 1.32, roof - 1.42), p(0, 2.38, roof - 0.992), 0.215, SHADE, MID, 0.29, True
    )
    block(g, p, -0.82 * w, 0.82 * w, -0.08, 1.42, roof - 0.38, roof + 0.04, STONE)
    pinnacle(g, *p(0, 0.886, 0)[:2], roof - 0.17, 3.8, w * 0.885, LIME, FAR)


def rose(g):
    # Upper west wall behind the open porch. The centre of the glazing
    # is capped separately so neither a flat stairwell nor the sky shows through.
    def f(u, h, d=0):
        return (-20.94 - d, u, h)

    y = 26.69
    for a, b in sides(circle((0, 0), 4.615, 64)):
        g.tri(
            f(0, y, 0.071),
            f(a[0], y + a[1], 0.071),
            f(b[0], y + b[1], 0.071),
            TALL,
            FAR,
            ((0, 0), a, b),
        )
    for r, w, depth in [
        (4.64, 0.239, 0.36),
        (4.92, 0.166, 0.28),
        (4.45, 0.112, 0.29),
        (1.17, 0.094, 0.22),
        (0.64, 0.093, 0.25),
    ]:
        arc(g, f, 0, y, r, w, depth, LIME, MID, 48, True)
    for j in range(16):
        co, si = cos(j * tau / 16), sin(j * tau / 16)

        def d(r, t, co=co, si=si):
            return f(co * r - si * t, y + si * r + co * t, 0.218)

        g.beam(d(1.23, 0), d(4.5, 0), 0.09, STONE, MID)
        for sign in (-1, 1):
            g.strips(
                [
                    d(1.36, 0),
                    d(1.94, 0.235 * sign),
                    d(2.97, 0.35 * sign),
                    d(3.43, 0.197 * sign),
                    d(3.71, 0),
                ],
                0.084,
                FRET,
                CLOSE,
            )
        arc(g, f, 3.9 * co, y + 3.9 * si, 0.406, 0.084, 0.219, STONE, MID, 12, True)
        if j % 2 == 0:
            g.beam(d(0.61, 0), d(1.16, 0), 0.082, LIME, MID)


def porch(g, s, base):
    deck = 13.49
    top = s["porch"]
    # Level threshold over a sloping courtyard. Carry the plinth right
    # under the jambs, including on the downhill (north) side.
    g.box(-21.29, -6.173, START + 0.021, 6.173, 4.91, base, STONE, cap=LIME)
    for i in range(5):
        x = -21.275 - i * 0.326
        g.box(x - 0.339, -3.117, x, 3.117, 4.93, base - (i + 1) * 0.177, WARM, cap=LIME)
    # Arch faces have thickness. The two levels deliberately keep free space
    # between the outer arcade and the closed sculpted double doors.
    for y in (deck, 21.64, top):
        g.box(
            -21.22,
            -6.27,
            START + 0.032,
            6.27,
            y - 0.392,
            y,
            STONE,
            cap=(36, (195, 181, 154)),
            bottom=True,
        )
    for h, height in ((base, deck), (deck, 21.64)):
        for v in (-5.85, -3.30, 3.30, 5.85):
            g.post((-20.72, v), 0.376, h - 0.27, height, STONE, FAR, 8)
            g.post((-20.72, v), 0.518, h - 0.12, h + 0.38, WARM, MID)
            g.post((-20.72, v), 0.467, height - 2.72, height - 2.46, LIME, MID)
            for dx in (-0.215, 0.215):
                g.post((-21.01, v + dx), 0.09, h + 0.25, height - 2.582, LIME, CLOSE, 6)
        for mid in (-4.575, 0, 4.575):
            radius = 0.956 if mid else 3.012

            def vault(u, d, mid=mid, radius=radius, height=height):
                return (-20.72 + d, mid + radius * u, height - 3.27 + 2.6 * ogive(u))

            for a, b in itertools.pairwise(np.linspace(-1, 1, 13)):
                for depth in (-0.257, 0.257):
                    g.quad(
                        vault(a, depth),
                        vault(b, depth),
                        (-20.72 + depth, mid + radius * b, height),
                        (-20.72 + depth, mid + radius * a, height),
                        STONE,
                    )
                g.quad(
                    vault(a, -0.257),
                    vault(a, 0.257),
                    vault(b, 0.257),
                    vault(b, -0.257),
                    WARM,
                )
                g.beam(vault(a, -0.32), vault(b, -0.32), 0.198, LIME, MID)
                g.beam(vault(a, -0.439), vault(b, -0.439), 0.071, WARM, CLOSE)
        # Two ribs run from the four corners to the central keystone.
        for side in (-1, 1):
            for x in (-20.72, START - 0.091):
                g.strips(
                    [
                        (x, 3.29 * side, height - 3.19),
                        (x * 0.78 - 3.94, 2.52 * side, height - 1.955),
                        (x * 0.41 - 10.612, 1.30 * side, height - 0.992),
                        (-17.979, 0, height - 0.496),
                    ],
                    0.165,
                    WARM,
                    MID,
                )
        bulb(
            g, frame(), (-17.979, 0, height - 0.492), (0.242, 0.242, 0.274), LIME, CLOSE
        )

        def front(u, y, d):
            return START - d, u, y

        arch(
            g,
            front,
            0,
            h - 0.05,
            h + 3.55,
            1.91,
            INK,
            divisions=2,
            reach=FAR,
            rise=1.81,
            tracery=False,
        )
        for side in (-1, 1):
            g.box(
                START - 0.187,
                min(0, side * 1.547),
                START - 0.09,
                max(0, side * 1.547),
                h - 0.042,
                h + 3.27,
                WOOD,
            )
        for r in (2.0, 2.32, 2.63):
            arc(
                g,
                front,
                0,
                h + 3.56,
                r,
                0.18,
                0.19 + r * 0.062,
                LIME,
                MID,
                16,
                False,
                rise=r * 0.96,
            )
            for j in (-1, 1):
                g.post((START - 0.267, j * r), 0.145, h - 0.12, h + 3.61, STONE, MID)
        g.beam(
            front(-1.983, h + 3.301, 0.237),
            front(1.983, h + 3.301, 0.237),
            0.264,
            LIME,
            FAR,
        )
        portal(g, frame(pi / 2, (START, 0, h)), upper=h == deck)
    # The great rose stands over the west arcade, recessed between two turrets.
    g.box(-20.94, -6.005, START + 0.15, 6.005, 21.48, top - 0.24, STONE)
    for v in (-5.65, 5.65):
        g.box(-21.18, v - 0.386, -20.56, v + 0.386, 21.39, top + 0.41, LIME)
    for y in (21.67, 32.53, 33.02, 34.38):
        g.beam((-21.11, -6.15, y), (-21.11, 6.15, y), 0.25, LIME, FAR, 0.43, True)
    parapet(g, frame(pi / 2, (-21.11, 0, 33.101)))

    def gable(u, h, d):
        return START - d, u, h

    disc(g, gable(0, 37.72, 0.068), (-1, 0, 0), 1.389, VITRAIL, FAR, 24)
    arc(g, gable, 0, 37.72, 1.41, 0.184, 0.284, FRET, MID, 24, True)
    for u, v in circle((0, 0), 0.82, 8):
        arc(g, gable, u, 37.72 + v, 0.412, 0.097, 0.225, STONE, MID, 8, True)
    for j in (-1, 1):
        x, z = START - 0.18, j * 6.28
        lathe(
            g,
            x,
            z,
            [
                (base - 0.9, 1.373),
                (base + 1.22, 1.37),
                (base + 1.6, 1.19),
                (top - 9.36, 1.19),
                (top - 9, 1.39),
                (top - 8.8, 1.20),
                (top - 1.45, 1.18),
                (top - 0.98, 1.44),
                (top + 0.09, 1.415),
                (top + 0.45, 1.039),
                (top + 3.45, 1.01),
                (top + 3.85, 0.86),
            ],
            STONE,
            FAR,
            10,
            True,
        )
        for u, v in circle((x, z), 1.051, 8):
            g.post((u, v), 0.131, top + 0.28, top + 3.439, LIME, MID)
            pinnacle(g, u, v, top + 2.96, 2.33, 0.244)
        pinnacle(g, x, z, top + 3.76, s["west"] - top - 3.76, 1.049, STONE, FAR)
        for y in (deck, 21.64):
            g.beam((-21.12, 6.02 * j, y), (-15.27, 6.02 * j, y), 0.44, STONE, FAR, 0.31)
            for i in range(9):
                g.post(
                    (-20.95 + i * 0.66, 6.02 * j), 0.063, y, y + 0.88, STONE, CLOSE, 5
                )
            g.beam(
                (-21.12, 6.02 * j, y + 0.879),
                (-15.27, 6.02 * j, y + 0.879),
                0.127,
                LIME,
                MID,
            )
    for h in (deck, 21.64):
        for i in range(23):
            g.post((-21.13, -5.79 + i * 0.526), 0.098, h - 0.12, h + 0.89, LIME, MID, 6)
            if i < 22:
                arc(
                    g,
                    lambda u, y, d: (-21.13 - d, u, y),
                    -5.527 + i * 0.526,
                    h + 0.536,
                    0.214,
                    0.074,
                    0.037,
                    STONE,
                    CLOSE,
                    8,
                    False,
                    rise=0.293,
                )
        g.beam((-21.13, -6, h + 0.89), (-21.13, 6, h + 0.89), 0.23, STONE)
    rose(g)


def spire(g, s):
    roof = s["roof"]
    peak = s["finial"]
    bell = roof + 1.68
    # An octagonal bell chamber open between the colonnettes. Keep a
    # central timber post for contact even where the exterior is pierced.
    lathe(
        g,
        0,
        0,
        [
            (roof - 4.14, 2.33),
            (bell - 0.81, 2.17),
            (bell - 0.59, 2.47),
            (bell - 0.18, 2.39),
            (bell, 2.61),
        ],
        FORGE,
        FAR,
        8,
        True,
    )
    g.post((0, 0), 0.433, bell - 0.21, peak - 10, FORGE, FAR, 8)
    for j in range(8):
        p = frame(j * pi / 4)
        # Copper flashing and corner strips die into the two roof slopes.
        for i in (-0.885, 0.885):
            x, z = p(i, 2.075, 0)[:2]
            floor = roof - s["pitch"] * abs(z)
            g.beam((x, z, floor - 0.083), p(i, 2.046, bell - 0.618), 0.098, EDGE, MID)
        g.beam(
            p(-0.99, 2.247, bell - 0.396), p(0.99, 2.247, bell - 0.396), 0.13, EDGE, MID
        )
        for i in (-0.91, 0, 0.91):
            g.post(
                p(i, 1.99, 0)[:2],
                0.087 if i == 0 else 0.154,
                bell,
                bell + 6.35,
                FINIAL,
                FAR,
                6,
            )
        for sign in (-1, 1):
            g.strips(
                [
                    p(sign * 0.9, 2, bell + 3.8),
                    p(sign * 0.65, 2, bell + 4.64),
                    p(0, 2, bell + 5.42),
                ],
                0.132,
                EDGE,
                MID,
            )
            g.beam(
                p(sign * 0.94, 2.01, bell + 5.45),
                p(0, 2.01, bell + 7.64),
                0.155,
                FINIAL,
                FAR,
            )
        g.beam(p(-1, 1.99, bell + 0.67), p(1, 1.99, bell + 0.67), 0.124, EDGE, MID)
        for n in range(7):
            g.post(
                p(-0.86 + n * 0.286, 2.0, 0)[:2],
                0.052,
                bell + 0.03,
                bell + 0.69,
                FINIAL,
                CLOSE,
                5,
            )
        for h in (bell + 5.35, bell + 7.66):
            g.beam(p(-0.81, 1.765, h), p(0.81, 1.765, h), 0.214, FORGE, FAR)
        g.post(p(0, 1.67, 0)[:2], 0.121, bell + 5.32, bell + 9.644, EDGE, MID, 6)
        p0 = p(0.91, 2, 0)
        lathe(
            g,
            *p0[:2],
            [(bell + 4.33, 0.203), (bell + 6.421, 0.196), (bell + 9.72, 0.026)],
            FINIAL,
            FAR,
            6,
            True,
        )
        for j in range(4):
            g.post(
                p0[:2],
                0.217 - 0.029 * j,
                bell + 6.42 + 0.59 * j,
                bell + 6.58 + 0.59 * j,
                GILT,
                CLOSE,
                6,
            )
    lathe(
        g,
        0,
        0,
        [
            (bell + 5.3, 1.58),
            (bell + 7.91, 1.594),
            (bell + 8.6, 1.911),
            (bell + 9.1, 1.34),
            (peak - 2.34, 0.213),
            (peak - 1.71, 0.332),
            (peak - 1.4, 0.067),
        ],
        FINIAL,
        FAR,
        8,
        True,
    )
    for a, b in circle((0, 0), 1.0, 8):
        g.beam(
            (1.84 * a, 1.84 * b, bell + 8.51),
            (0.155 * a, 0.155 * b, peak - 1.88),
            0.096,
            EDGE,
            MID,
        )
        for t in np.linspace(0.09, 0.9, 9):
            r = 1.86 - 1.705 * t
            h = bell + 8.51 + (peak - bell - 10.39) * t
            g.beam(
                (r * a, r * b, h),
                ((r + 0.165) * a, (r + 0.165) * b, h + 0.33),
                0.097,
                FINIAL,
                CLOSE,
            )
    g.post((0, 0), 0.064, peak - 1.64, peak + 0.713, GILT, FAR)
    g.beam((-0.75, 0, peak - 0.216), (0.75, 0, peak - 0.216), 0.091, GILT, FAR)
    bulb(g, frame(), (0, 0, peak + 0.615), (0.227, 0.124, 0.167), GILT, MID)


def chapel(g, court):
    s = court.s
    base = 6.5
    eave = s["parapet"]
    ridge = s["roof"]
    apex = (END, 0, ridge)
    foot = (ridge - eave) / s["pitch"]
    # Four longitudinal windows on each side and seven facets in the apse.
    north = [(x, -R) for x in np.linspace(START, END, 5)]
    south = [(x, R) for x in np.linspace(START, END, 5)]
    apse = [(END + R * cos(t), R * sin(t)) for t in np.linspace(pi / 2, -pi / 2, 8)]
    outline = south + apse[1:-1] + north[::-1]
    loop = sh.Polygon(outline)
    g.slab(loop, eave, LEAD)
    g.wall(north[0], south[0], base - 2.2, eave, STONE)
    for i, (a, b) in enumerate(itertools.pairwise(outline)):
        g.wall(a, b, base - 2.2, eave, STONE)
        lancet(g, a, b, 4 <= i < 11, LIME, base, eave)
    for p in (north, south):
        for x, z in p[1:-1]:
            pier(g, (x, z), 0 if z > 0 else pi, base - 1.42, eave, 0.608)
    for t, (x, z) in zip(np.linspace(pi / 2, -pi / 2, 8), apse, strict=True):
        pier(g, (x, z), t - pi / 2, base - 1.42, eave, 0.384)
    # Standing seams, cresting, and the rim connecting the two roof slopes.
    for sign in (-1, 1):
        a, b = (START, sign * foot, eave), (END, sign * foot, eave)
        g.quad(a, b, apex, (START, 0, ridge), LEAD)
        for x in np.linspace(START + 0.04, END, 34):
            g.beam(
                (x, sign * foot, eave + 0.027),
                (x, 0, ridge + 0.029),
                0.043,
                EDGE,
                CLOSE,
            )
        g.beam(a, b, 0.284, EDGE, FAR)
    for i in range(7):
        a, b = [
            (END + foot * cos(t), foot * sin(t), eave)
            for t in (pi / 2 - i * pi / 7, pi / 2 - (i + 1) * pi / 7)
        ]
        g.tri(a, b, apex, LEAD)
        g.beam(a, b, 0.27, STONE, FAR)
        g.beam(a, apex, 0.128, EDGE, MID)
        for f in (1 / 3, 2 / 3):
            g.beam(np.array(a) * (1 - f) + np.array(b) * f, apex, 0.052, EDGE, CLOSE)
    g.tri((START, -foot, eave), (START, foot, eave), (START, 0, ridge), STONE)
    for sign in (-1, 1):
        g.beam(
            (START - 0.077, sign * foot, eave),
            (START - 0.077, 0, ridge + 0.21),
            0.267,
            LIME,
            FAR,
        )
    g.beam((START, 0, ridge), (END, 0, ridge), 0.346, EDGE)
    g.beam((START, 0, ridge + 0.74), (END, 0, ridge + 0.74), 0.085, FINIAL, MID)
    for x in np.arange(START, END, 0.62):
        if abs(x) < 2:
            continue
        g.post((x, 0), 0.059, ridge + 0.065, ridge + 1.11, FINIAL, MID, 5)
        for side in (-1, 1):
            g.beam(
                (x, 0, ridge + 0.26),
                (x + 0.293 * side, 0, ridge + 0.737),
                0.06,
                FINIAL,
                CLOSE,
            )
    for x in (START, END):
        lathe(
            g,
            x,
            0,
            [
                (ridge - 0.26, 0.426),
                (ridge + 0.647, 0.28),
                (ridge + 0.782, 0.42),
                (ridge + 1.03, 0.28),
            ],
            EDGE,
            FAR,
            8,
            True,
        )
    weathervane(g, frame(-pi / 2, (END, 0, ridge + 0.959)))
    porch(g, s, base)
    spire(g, s)

    precinct(g, s)


def stone_front(g, a, b, count, top):
    """Court-facing ashlar, high round-headed lights and pilaster strips."""
    f, width = plane(a, b)
    step = width / count
    for level in (8.43, 12.37, top - 1.11, top - 0.36):
        g.beam(f(0, level, 0.097), f(width, level, 0.097), 0.227, LIME, MID, 0.329)
    for i in range(count):
        u = (i + 0.5) * step
        r = min(0.984, step * 0.296)
        for low, shoulder in ((8.68, 11.23), (13.14, top - 3.49)):
            arch(
                g,
                f,
                u,
                low,
                shoulder,
                r,
                (19, (60, 69, 71)),
                reach=MID,
                rise=0.84,
                divisions=3,
                tracery=False,
            )
            for y in np.arange(low + 0.97, shoulder, 0.98):
                g.beam(f(u - r, y, 0.153), f(u + r, y, 0.153), 0.071, FRET, CLOSE)
            g.beam(
                f(u - r - 0.15, low, 0.11),
                f(u + r + 0.15, low, 0.11),
                0.16,
                LIME,
                MID,
                0.39,
            )
        if i:
            g.beam(
                f(i * step, 8.52, 0.11),
                f(i * step, top - 0.38, 0.11),
                0.374,
                STONE,
                MID,
                0.305,
            )
            g.beam(
                f(i * step - 0.29, top - 1.41, 0.2),
                f(i * step + 0.29, top - 1.41, 0.2),
                0.273,
                LIME,
                CLOSE,
                0.38,
            )


def precinct(g, s):
    # Reconnect the short north gallery and the block facing the boulevard.
    # The original Palace retains the other courts and the Conciergerie.
    low = s["gallery"]
    wing = s["wing"]
    north = [(-10.68, -17.35), (27.5, -18.95), (27.5, -10.97), (-10.68, -9.097)]
    g.solid(north, 3.88, low, WARM, cap=LEAD)
    g.box(-10.673, -22.058, -9.68, -16.97, 3.83, 30.641, STONE, cap=LEAD)
    g.wall((-10.648, -22.05), (-10.648, -9.086), 3.7, 30.641, STONE)
    # This return connects the gallery at the chevet.
    g.box(9.27, -10.539, 13.83, -7.085, 4.59, low - 0.318, STONE, cap=LEAD)
    for a, b in sides(north):
        g.beam((*a, low - 0.226), (*b, low - 0.226), 0.367, LIME, FAR, 0.583)
        g.beam((*a, low + 0.52), (*b, low + 0.52), 0.145, STONE, MID, 0.26)
        count = max(1, int(np.linalg.norm(np.subtract(a, b)) / 0.567))
        for t in np.arange(count) / count:
            g.post(
                np.array(a) * (1 - t) + np.array(b) * t,
                0.092,
                low - 0.07,
                low + 0.58,
                STONE,
                CLOSE,
                5,
            )
    stone_front(g, north[1], north[0], 11, low)
    stone_front(g, north[3], north[2], 11, low)
    # The eaves of this mansard sit below the roof of the neighbouring wing.
    # Fit the outline to the BD TOPO corners instead of extending it over the court.
    corners = [(27.59, -19.05), (41.36, -19.73), (38.09, 31.02), (25.02, 31.02)]
    eave = 22.51
    g.solid(corners, 3.92, eave, STONE)
    # plane() extrudes to the left. Walk these three walls clockwise so
    # the reveals stand proud of the masonry on the courtyard side.
    stone_front(g, corners[0], corners[3], 14, eave)
    stone_front(g, corners[1], corners[0], 4, eave)
    stone_front(g, corners[2], corners[1], 14, eave)
    g.wall((24.92, 31.0), (38.1, 31.0), 3.83, 30.64, WARM)
    inner = [(29.361, -16.97), (39.09, -17.48), (36.08, 31.0), (26.965, 31.0)]
    for i, ((a, b), (c, d)) in enumerate(zip(sides(corners), sides(inner))):
        g.quad((*a, eave), (*b, eave), (*d, wing - 1.15), (*c, wing - 1.15), LEAD)
        g.beam((*a, eave - 0.07), (*b, eave - 0.07), 0.299, LIME, FAR, 0.61)
        if i not in (1, 3):
            continue
        for t in np.linspace(0.035, 0.962, 15):
            base = np.array(a) * (1 - t) + np.array(b) * t
            cap = np.array(c) * (1 - t) + np.array(d) * t
            start = base * 0.63 + cap * 0.37
            norm = np.subtract(base, cap)
            norm /= np.linalg.norm(norm)
            tangent = np.array([-norm[1], norm[0]])
            x, z = start
            g.box(
                x - 0.864,
                z - 0.843,
                x + 0.864,
                z + 0.843,
                eave + 0.203,
                eave + 3.137,
                WARM,
                cap=LEAD,
                bottom=True,
            )
            x += 0.898 * np.sign(norm[0])
            g.wall(
                (x, z - 0.642),
                (x, z + 0.642),
                eave + 0.51,
                eave + 2.839,
                (19, (61, 75, 84)),
                MID,
            )
            g.beam((x, z, eave + 0.62), (x, z, eave + 2.817), 0.088, LIME, CLOSE)
            g.beam(
                (x, z - 0.686, eave + 2.067),
                (x, z + 0.686, eave + 2.067),
                0.087,
                LIME,
                CLOSE,
            )
            g.beam(
                (x, z - 0.846, eave + 0.506),
                (x, z + 0.846, eave + 0.506),
                0.198,
                LIME,
                MID,
                0.347,
            )
            g.beam(
                (x, z - 1.0, eave + 3.16),
                (x, z + 1.0, eave + 3.16),
                0.243,
                EDGE,
                MID,
                0.27,
            )
            g.beam(
                (*(base + tangent * 1.3), eave),
                (*(cap + tangent * 1.3), wing - 1.15),
                0.066,
                EDGE,
                CLOSE,
            )
    for a, b in sides(inner):
        g.tri((*a, wing - 1.15), (*b, wing - 1.15), (32.76, 8.5, wing), LEAD)
    # Small corner pavilion with a curved zinc roof above the return.
    pavilion = s["pavilion"]
    g.box(26.77, 16.98, 38.274, 24.872, 21.82, 27.832, STONE, cap=LEAD)
    band = [
        (26.56, 27.83),
        (27.09, 29.52),
        (28.29, 31.061),
        (29.98, 31.84),
        (30.16, pavilion),
        (34.72, pavilion),
        (34.91, 31.84),
        (36.72, 31.06),
        (37.91, 29.52),
        (38.55, 27.83),
    ]
    for (x, y), (xx, yy) in itertools.pairwise(band):
        g.quad((x, 16.8, y), (xx, 16.8, yy), (xx, 25.05, yy), (x, 25.05, y), LEAD)
        for z in (16.8, 25.05):
            g.tri((x, z, y), (xx, z, yy), (32.57, z, 27.8), LEAD)
    for x in (27.07, 38.27):
        for z in (17.24, 24.53):
            g.post((x, z), 0.28, 27.6, 29.51, SHADE, MID, 6)
