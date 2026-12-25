"""Light, glass and metal details on three existing landmarks.

Coordinates follow the local planes of the installed IKM/IKP structures.
The thin frames, diaphragms and rails do not replace their collision cores.
"""

from math import cos, sin, pi, ceil
import shapely as sh
from paris_halles_mesh import FAR, MID, CLOSE
from paris_industrial import WHITE, STEEL
from paris_ordres import LEAD, SKY, RIB
from paris_paroisses import course
from paris_quais import band, glass_grid, PANEL, GIRDER
from paris_front import volume, BRONZE, MATT, DOVE
from paris_campus import perimeter, GLAZING

SILVER = (43, (201, 210, 212))
DARK = (43, (49, 57, 65))
IRIS = (43, (90, 115, 128))
SHIELD = (34, (107, 144, 157), 4)
MIDNIGHT = (34, (35, 57, 75), 5)
ALLOY = (43, (120, 135, 140))
LIGHT = (14, (206, 178, 132))


def diaphragm(g, f, x, y, r, n=8):
    # The overlapping vanes are staggered in depth around the open iris.
    for j in range(n):
        a, b = j * 2 * pi / n, (j + 1) * 2 * pi / n

        def at(theta, scale, d):
            return f(x + r * cos(theta) * scale, y + r * sin(theta) * scale, d)

        g.quad(
            at(a, 1, 0.161),
            at(b, 1, 0.161),
            at(b + 0.43, 0.53, 0.247),
            at(a + 0.43, 0.53, 0.247),
            DOVE if j % 2 else ALLOY,
            MID,
        )
        g.tri(at(a, 0.96, 0.172), at(a + 0.44, 0.47, 0.262), at(a + 0.56, 0.61, 0.233), IRIS, CLOSE)
    band(g, f, x - r * 0.358, x + r * 0.358, y - r * 0.358, y + r * 0.358, MIDNIGHT, 0.143, MID)


def ima(g, h, site):
    # Centre each of 240 diaphragms over the measured module lattice.
    # A continuous dark recess prevents the old opaque panel from showing
    # through the apertures at shallow angles.
    f = lambda u, y, d=0: (u, 16.046 - 0.00016 * u + d, y)
    dx = 77.45 / 24
    dy = 2.76
    band(g, f, -44.266, 33.184, 9.69, 37.28, SHIELD, 0.019, FAR)
    for i in range(25):
        x = -44.26 + i * dx
        g.beam(f(x, 9.68, 0.22), f(x, 37.29, 0.22), 0.115, SILVER, FAR, 0.39)
    for j in range(11):
        y = 9.68 + j * dy
        g.beam(f(-44.26, y, 0.24), f(33.18, y, 0.24), 0.32, SILVER, FAR, 0.104)
    for i in range(24):
        x = -44.26 + (i + 0.5) * dx
        for j in range(10):
            y = 11.06 + j * dy
            band(
                g,
                f,
                x - 1.42,
                x + 1.42,
                y - 1.18,
                y + 1.18,
                (43, (157, 177, 181)) if (i + j * 7) % 5 else (43, (149, 169, 178)),
                0.089,
                FAR,
            )
            diaphragm(g, f, x, y, 0.83)
            for u in (-1, 1):
                for v in (-1, 1):
                    a, b = x + u * 1.06, y + v * 0.797
                    g.quad(
                        f(a - 0.28, b, 0.182),
                        f(a, b - 0.28, 0.182),
                        f(a + 0.28, b, 0.182),
                        f(a, b + 0.28, 0.182),
                        SILVER,
                        MID,
                    )
                    g.quad(
                        f(a - 0.13, b, 0.208),
                        f(a, b - 0.13, 0.208),
                        f(a + 0.13, b, 0.208),
                        f(a, b + 0.13, 0.208),
                        MIDNIGHT,
                        CLOSE,
                    )
            for u, v in ((0, 1.0), (0, -1.0), (1.13, 0), (-1.13, 0)):
                a, b = x + u, y + v
                band(g, f, a - 0.128, a + 0.128, b - 0.128, b + 0.128, IRIS, 0.142, CLOSE)
                band(g, f, a - 0.068, a + 0.068, b - 0.068, b + 0.068, SILVER, 0.162, CLOSE)
    for y in (9.63, 37.42):
        course(g, f, -44.31, 33.26, y, 0.19, 0.54, SILVER)
    for u in range(-42, 31, 4):
        g.beam(f(u, 6.45, 0.025), f(u, 9.63, 0.025), 0.177, DARK, MID, 0.51)


def maillot(g, h, site):
    # The 1970s hotel rises behind the lower conference halls. Its curved
    # outline comes from a horizontal section above the surrounding roofs.
    ring = [
        (-1.3, -120),
        (-10.9, -118.6),
        (-20.5, -114.1),
        (-28.6, -106.5),
        (-28.7, -100.6),
        (-14.1, -89.8),
        (-0.3, -87.3),
        (14.1, -90.5),
        (27.1, -100.6),
        (27.1, -106.6),
        (20, -113.6),
        (9.1, -118.9),
    ]
    shape = sh.Polygon(ring)
    b = site["controls"]["court_hotel"][1]
    t = h["roof_high"]
    volume(g, shape, b - 0.76, t - 2.61, PANEL, LEAD)
    volume(g, shape.buffer(-3.74), t - 2.82, t - 0.8, GIRDER, MATT)
    for a, c, f, w in perimeter(shape):
        n = round(w / 1.76)
        for i in range(n):
            x = (i + 0.5) * w / n
            band(g, f, x - 0.26, x + 0.26, b + 9.4, t - 2.53, DOVE, 0.194, FAR)
            g.beam(f(x, b + 9.4, 0.327), f(x, t - 2.22, 0.327), 0.227, WHITE, MID, 0.51)
        for j in range(34):
            y = b + 9.31 + j * (t - b - 12) / 33
            band(g, f, 0, w, y, y + 0.55, RIB, 0.14, FAR)
        for y in (b + 9.35, t - 7.53, t - 2.58):
            course(g, f, 0, w, y, 0.67, 0.67, DOVE)
    for x, z in ((-5.13, -106.38), (7.13, -101.36)):
        g.box(x - 3, z - 1.6, x + 3, z + 1.6, t - 0.89, t, ALLOY)
    # Restore the stepped roof edge and the set of rectangular plant
    # screens, retaining the dedicated inclined face and central void.
    roof = h["roof_terrace"]
    top = sh.Polygon([(-39, 46), (1, 41), (39, 46), (39, 2), (27, -45), (-25, -45), (-39, 2)])
    volume(g, top, 41.54, roof - 0.82, MATT, DOVE)
    for x, z, rx, rz in (
        (-17, -27, 10, 7),
        (12, -23, 10, 8),
        (2, 0, 11, 7),
        (-1, 23, 9, 7),
        (-28, 12, 4, 10),
        (28, 12, 4, 10),
    ):
        g.box(x - rx, z - rz, x + rx, z + rz, roof - 1, roof + 0.66, STEEL, cap=GIRDER)
        for j in range(8):
            v = z - rz + 0.52 + (2 * rz - 1.04) * j / 7
            g.beam(
                (x - rx + 0.26, v, roof + 0.71),
                (x + rx - 0.26, v, roof + 0.71),
                0.28,
                DARK,
                MID,
                0.135,
            )
    for s in (-1, 1):
        # The long lower plates continue around both sides, below the
        # inclined frontage. They do not bridge to the traffic lanes.
        side = sh.Polygon(
            [(s * 57, 59), (s * 67, 59), (s * 64, 17), (s * 52, -42), (s * 43, -52), (s * 49, -2)]
        )
        volume(g, side, b - 0.55, 23.28, GLAZING, MATT)
        for a, c, f, w in perimeter(side):
            course(g, f, 0, w, 23.18, 0.54, 0.32, STEEL)
            glass_grid(g, f, 0.1, w - 0.1, 13.4, 22.64, max(1, round(w / 2.2)), 3, PANEL, DOVE)
    # Lightweight awnings above the existing doors.
    for x in (-34.0, 34.0):
        g.box(x - 9.26, 52.61, x + 9.26, 64.12, 18.43, 18.66, STEEL, cap=SKY, bottom=True)
        for z in (53.61, 58.17, 63.89):
            g.beam((x - 9.3, z, 18.83), (x + 9.3, z, 18.83), 0.211, WHITE, FAR)
        for u in (x - 7, x + 7):
            g.beam((u, 55.8, 11.31), (u, 63.51, 18.55), 0.28, DOVE, FAR)
            g.beam((u, 55.8, 11.31), (u, 53.01, 18.55), 0.28, DOVE, FAR)


def maine(g, h, site):
    """Register the two bowed facades and the terrace independently.

    The packed shell ends at the lower maintenance roof after alignMaine.
    The LAS returns on the public platform are nearly flat. Exclude the
    steps and the people by using the median, not the highest return.
    """
    base = site["controls"]["roof_band"][1]
    deck = site["controls"]["roof_pad"][1]
    crest = h["roof_crest"]
    sill = 32.16
    scale = (base - sill) / (233.483368 - sill)
    pitch = 3.47 * scale
    cap = base - 0.79
    for s in (-1, 1):

        def face(x, y, d=0):
            return (x, -0.33 - 0.002 * x + s * (19.225 - 0.00724 * x * x + d), y)

        # The vertical coordinates follow all 58 storeys continuously.
        # Offsetting the second front prevents matching patterns at night.
        for j in range(41):
            x = -30.25 + 60.5 * j / 40
            g.beam(face(x, sill - 0.45, 0.33), face(x, cap + 0.13, 0.33), 0.216, DARK, FAR, 0.56)
            if j % 4 == 0:
                g.beam(
                    face(x + 0.013, sill - 0.45, 0.596),
                    face(x + 0.013, cap + 0.18, 0.596),
                    0.244,
                    BRONZE,
                    FAR,
                    0.147,
                )
                g.beam(
                    face(x, sill - 0.45, 0.68), face(x, cap + 0.14, 0.68), 0.068, SILVER, MID, 0.055
                )
            if not j:
                continue
            u = x - 60.5 / 40
            pane = (34, (53, 78, 94) if j % 5 else (35, 57, 75), 6)
            bay = j if s > 0 else j + 48
            for i in range(6):
                a = sill - 0.619 + pitch * 58 * i / 6
                b = sill - 0.619 + pitch * 58 * (i + 1) / 6
                lo = (a - sill) / pitch + 0.195
                hi = (b - sill) / pitch + 0.195
                g.quad(
                    face(u, a, 0.18),
                    face(x, a, 0.18),
                    face(x, b, 0.18),
                    face(u, b, 0.18),
                    pane,
                    FAR,
                    uv=((bay - 1, lo), (bay, lo), (bay, hi), (bay - 1, hi)),
                )
        for j in range(58):
            y = sill + pitch * j - 0.667
            for i in range(12):
                x = -30.26 + 60.52 * i / 12
                u = x + 60.52 / 12
                g.quad(
                    face(x, y, 0.294),
                    face(u, y, 0.294),
                    face(u, y + 0.69, 0.294),
                    face(x, y + 0.69, 0.294),
                    DARK,
                    MID,
                )
        for y in (sill - 0.37, sill + pitch * 28, sill + pitch * 56, cap + 0.37):
            g.strips([face(-30.26 + 60.52 * i / 18, y, 0.48) for i in range(19)], 0.53, BRONZE, FAR)
        # Shadow gap beneath the service parapet, with a steel cornice.
        for j in range(40):
            a = -30.25 + 60.5 * j / 40
            b = a + 60.5 / 40
            g.quad(
                face(a, cap - 0.42, 0.276),
                face(b, cap - 0.42, 0.276),
                face(b, base + 0.065, 0.276),
                face(a, base + 0.065, 0.276),
                DARK,
            )
            g.beam(
                face(a, base + 0.09, 0.312), face(b, base + 0.09, 0.312), 0.22, BRONZE, FAR, 0.19
            )
    maine_roof(g, base, deck, crest)


def maine_roof(g, base, deck, crest):
    # The low mechanical floor and the public lookout are separate
    # landable levels. The outer catwalk remains part of the IKP2 mesh.
    from paris_halles_mesh import BALUSTRADE, circle

    frame = (43, (137, 158, 161))
    aqua = (34, (74, 132, 147), 4)
    paint = (0, (51, 91, 129))
    planks = (36, (195, 181, 160), 7)
    edge = [
        (-20.41, -10.07),
        (-9.72, -10.83),
        (0.0, -11.04),
        (10.21, -10.78),
        (20.36, -9.87),
        (20.36, 8.52),
        (10.36, 9.738),
        (0.61, 10.18),
        (-10.52, 9.709),
        (-20.41, 8.441),
    ]
    outer = [
        (-22.31, -11.472),
        (-9.72, -12.861),
        (0.0, -13.012),
        (10.21, -12.86),
        (22.268, -11.482),
        (22.268, 10.241),
        (10.36, 11.599),
        (0.61, 12.004),
        (-10.52, 11.582),
        (-22.31, 10.181),
    ]
    service = sh.Polygon(outer)
    lower = deck - 0.684
    g.solid(outer, base - 0.052, lower, SILVER, FAR, cap=LEAD)
    g.solid(edge, lower - 0.117, deck, DOVE, FAR, cap=planks)
    # Round blue marking, flush with the timber floor, clear for takeoff.
    g.solid(circle((0.38, -0.88), 5.87, 64), deck - 0.043, deck + 0.022, paint)
    for j in range(64):

        def rim(q):
            a = 2 * pi * q / 64
            return 0.38 + 5.88 * cos(a), -0.88 + 5.88 * sin(a), deck + 0.029

        g.beam(rim(j), rim(j + 1), 0.115, SILVER, MID, 0.035)
    for _, _, f, w in perimeter(service):
        course(g, f, 0.005, w - 0.005, lower - 0.11, 0.173, 0.264, DOVE)
        course(g, f, 0.014, w - 0.014, base + 0.33, 0.211, 0.157, STEEL)
        count = ceil(w / 1.49)
        for k in range(count):
            a, b = k * w / count, (k + 1) * w / count
            band(g, f, a + 0.067, b - 0.066, base + 0.548, lower - 0.34, aqua, 0.051, FAR)
            g.beam(f(a, base + 0.12, 0.116), f(a, lower + 0.066, 0.116), 0.097, frame, MID)
        for t in (lower + 0.03, lower + 0.93):
            g.beam(f(0, t), f(w, t), 0.079, STEEL, MID)
        for k in range(count * 3):
            u = k * w / (count * 3)
            g.beam(f(u, lower - 0.04), f(u, lower + 0.955), 0.042, SILVER, CLOSE)
    # Glass wind screens, with an inward canopy and visible fixing brackets.
    # Work in one perimeter order so the ends of the sloped lights meet.
    inner = [(u * 0.902, v * 0.809) for u, v in edge]
    for j, (a, b) in enumerate(zip(edge, edge[1:] + edge[:1])):
        c, d = inner[j], inner[(j + 1) % len(edge)]
        count = ceil(sh.Point(a).distance(sh.Point(b)) / 1.59)

        def panel_point(k, y, inside=False):
            u, v = (c, d) if inside else (a, b)
            t = k / count
            return u[0] + t * (v[0] - u[0]), u[1] + t * (v[1] - u[1]), y

        def postpoint(k, y):
            return panel_point(k, y)

        for y, width in ((deck + 0.061, 0.105), (deck + 1.092, 0.047), (crest - 0.061, 0.136)):
            g.beam((*a, y), (*b, y), width, frame, FAR)
        g.beam((*c, crest - 0.211), (*d, crest - 0.211), 0.103, STEEL, FAR)
        for k in range(count):
            g.beam(postpoint(k, deck - 0.511), postpoint(k, crest), 0.103, DOVE, FAR)
            g.beam(
                postpoint(k, crest - 0.055), panel_point(k, crest - 0.212, True), 0.093, frame, MID
            )
            g.quad(
                postpoint(k, deck + 0.117),
                postpoint(k + 1, deck + 0.117),
                postpoint(k + 1, crest - 0.105),
                postpoint(k, crest - 0.105),
                BALUSTRADE,
                FAR,
            )
            g.quad(
                postpoint(k, crest - 0.036),
                postpoint(k + 1, crest - 0.036),
                panel_point(k + 1, crest - 0.197, True),
                panel_point(k, crest - 0.197, True),
                BALUSTRADE,
                MID,
            )
            g.beam(
                postpoint(k, crest - 0.64), panel_point(k, crest - 0.211, True), 0.056, STEEL, CLOSE
            )
            if k % 2 == 0:
                p = postpoint(k, crest - 0.448)
                g.post(p[:2], 0.096, p[2] - 0.16, p[2] + 0.086, frame, CLOSE, 8)
    # Entry pavilion at the west end of the observation deck. Leave the
    # central disc and the two long viewing galleries free of furniture.
    y = crest - 0.139
    g.box(-18.123, -2.523, -14.327, 6.102, deck - 0.064, y, aqua, FAR, cap=WHITE)
    g.box(-18.422, -2.74, -14.06, 6.319, y - 0.143, y + 0.054, DOVE, FAR, cap=WHITE)
    for i in range(9):
        z = -2.514 + 1.074 * i
        g.beam((-14.292, z, deck), (-14.292, z, y), 0.116, frame, FAR)
        g.beam((-18.26, z, y + 0.062), (-14.152, z, y + 0.062), 0.056, SILVER, MID)
    for k in (-1, 1):
        z = 1.327 + k * 0.984
        g.beam((-14.169, z, deck + 0.817), (-14.169, z, deck + 1.388), 0.053, BRONZE, CLOSE)
        g.beam((-14.24, z, deck + 1.418), (-14.24, z, deck + 1.616), 0.082, LIGHT, CLOSE)
    g.beam((-14.225, -2.43, y - 0.367), (-14.225, 6.04, y - 0.367), 0.094, BRONZE, MID)
    # Cable trays and low service housings are visible below the public floor.
    for sign in (-1, 1):
        for k in range(6):
            z = -7.831 + 2.874 * k
            a, b = sorted((sign * 23.061, sign * 25.042))
            g.box(a, z, b, z + 1.683, base - 0.131, base + 0.924, STEEL, MID, cap=ALLOY)
            for i in range(4):
                v = z + 0.246 + i * 0.389
                g.beam(
                    (a + 0.14, v, base + 0.957),
                    (b - 0.14, v, base + 0.957),
                    0.145,
                    DARK,
                    CLOSE,
                    0.074,
                )
        for offset in (0.0, 0.438):
            g.beam(
                (sign * (25.751 + offset), -10.271, base + 0.289),
                (sign * (25.751 + offset), 9.482, base + 0.289),
                0.226,
                BRONZE,
                MID,
            )
