"""Saint-Germain-l'Auxerrois, its porch and the detached municipal belfry.

The two roof fits cross at the transept. Windows and stonework are new
geometry in elevation planes. All five arches open into a single covered passage.
"""

import itertools
from math import cos, pi, sin, tau

import numpy as np
from paris_eustache import arc, arch
from paris_halles_mesh import (
    CLOSE,
    FAR,
    IRON,
    LIME,
    MID,
    SHADE,
    STONE,
    TRIM,
    VITRAIL,
    WARM,
    circle,
    plane,
    sides,
)
from paris_industrial import disc, lathe, pipe
from paris_sainte_chapelle import ogive, pinnacle
from paris_statues import block, bulb, frame, head, plumage, robed

SLATE = (4, (89, 98, 112))
LEAD = (4, (133, 139, 145))
MORTAR = (21, (166, 153, 131))
DARK = (0, (46, 50, 53))
OAK = (0, (91, 70, 53))
PEARL = (0, (229, 211, 175))
DIAL = (0, (43, 54, 69))
GOLD = (44, (215, 164, 64), 221)
PAINT = (35, (74, 84, 95), 3)
SILL = (36, (195, 181, 160))


def glass(g, f, x, base, peak, w, n, mat=PAINT):
    """Pointed windows. The crown has two tangent arcs, not a half disc."""
    r = w / 2
    spring = peak - 1.42 * r
    inset = 0.057
    curve = (
        [(x - r, base)]
        + [(x + t * r, spring + 1.42 * r * ogive(t)) for t in np.linspace(-1, 1, 13)]
        + [(x + r, base)]
    )
    for (a, b), (c, d) in itertools.pairwise(curve):
        g.tri(
            f(x, base, inset),
            f(a, b, inset),
            f(c, d, inset),
            mat,
            FAR,
            ((0, 0), (a - x, b - base), (c - x, d - base)),
        )
        g.quad(
            f(a, b, inset), f(c, d, inset), f(c, d, 0.16), f(a, b, 0.16), MORTAR, MID
        )
        g.beam(f(a, b, 0.162), f(c, d, 0.162), 0.131, LIME, MID)
    g.beam(
        f(x - r - 0.106, base, 0.153),
        f(x + r + 0.106, base, 0.153),
        0.232,
        STONE,
        MID,
        0.165,
    )
    if n == 0:
        return
    top = spring - 0.097
    for j in range(1, n):
        at = x - r + j * w / n
        g.beam(f(at, base, 0.129), f(at, top + 0.02, 0.129), 0.097, STONE, MID, 0.142)
    if n < 2:
        return
    for j in range(n):
        at = x - r + (j + 0.5) * w / n
        for sign in (-1, 1):
            g.strips(
                [
                    f(at + t * r / n * sign, top + ogive(t) * r * 1.41 / n, 0.134)
                    for t in [0, 0.5, 0.88, 1]
                ],
                0.084,
                LIME,
                CLOSE,
            )
    arc(g, f, x, peak - 0.758 * r, 0.344 * r, 0.073, 0.135, LIME, MID, 12, True)
    for t in (0.26, 0.516, 0.776):
        h = base + (spring - base) * t
        g.beam(f(x - r, h, 0.082), f(x + r, h, 0.082), 0.036, IRON, CLOSE)


def wheel(g, f, x, y, r, n):
    # Radiating petals branch around the small circular lights.
    for a, b in sides(circle((0, 0), r, 48)):
        g.tri(
            f(x, y, 0.067),
            f(x + a[0], y + a[1], 0.067),
            f(x + b[0], y + b[1], 0.067),
            PAINT,
            FAR,
            ((0, 0), a, b),
        )
    for k, w, dp in [
        (1, 0.052, 0.341),
        (1.052, 0.038, 0.227),
        (0.941, 0.032, 0.254),
        (0.173, 0.025, 0.203),
    ]:
        arc(g, f, x, y, r * k, w * r, dp, LIME, MID, 48, True)
    for t in np.arange(n) * tau / n:

        def at(a, b, t=t):
            return f(
                x + r * (a * cos(t) - b * sin(t)),
                y + r * (a * sin(t) + b * cos(t)),
                0.227,
            )

        g.beam(at(0.166, 0), at(0.91, 0), r * 0.021, LIME, MID)
        for side in (-1, 1):
            g.strips(
                [
                    at(0.212, 0),
                    at(0.371, side * 0.061),
                    at(0.511, side * 0.07),
                    at(0.666, 0),
                ],
                0.021 * r,
                STONE,
                MID,
            )
            g.strips(
                [
                    at(0.501, side * 0.07),
                    at(0.731, side * 0.127),
                    at(0.911, side * 0.061),
                    at(0.935, 0),
                ],
                0.018 * r,
                PEARL,
                CLOSE,
            )
        if n > 8:
            arc(
                g,
                f,
                x + 0.78 * r * cos(t),
                y + 0.78 * r * sin(t),
                0.086 * r,
                0.024 * r,
                0.202,
                STONE,
                CLOSE,
                10,
                True,
            )


def balustrade(g, a, b, y, h):
    f, w = plane(a, b)
    for dy in (0, h):
        g.beam(f(0, y + dy), f(w, y + dy), 0.238, LIME, FAR, 0.16)
    n = round(w / 0.963)
    for j in range(n):
        t = j * w / n
        g.beam(f(t, y), f(t, y + h), 0.095, STONE, MID)
        for sign in (-1, 1):
            g.beam(
                f(t, y + h * (0.5 + 0.425 * sign)),
                f(t + w / n, y + h * (0.5 - 0.425 * sign)),
                0.085,
                WARM,
                CLOSE,
            )


def jamb(g, base, side, i):
    # Viewed from the square. The attributes separate the figures even
    # when only their silhouettes are visible against the carved stone.
    angle = pi / 2 + side * 0.652
    h = (1.68, 1.617, 1.701)[i]
    p = frame(angle, base)
    s = side * (-1) ** i
    bishop = side > 0 and i == 0
    angel = side > 0 and i == 2
    royal = side < 0 and i > 0
    robed(
        g,
        base,
        h,
        angle,
        style="nymph" if angel or bishop else "saint",
        lean=s,
        reach=TRIM,
    )
    if royal:
        x, z, y = p(-s * 0.024, 0.021, h - 0.077)
        lathe(
            g,
            x,
            z,
            [(y, 0.113), (y + 0.043, 0.124), (y + 0.078, 0.121)],
            PEARL,
            TRIM,
            9,
            True,
        )
        for t in np.arange(6) * tau / 6:
            pipe(
                g,
                [
                    (x + 0.099 * cos(t), z + 0.099 * sin(t), y + 0.066),
                    (x + 0.129 * cos(t), z + 0.129 * sin(t), y + 0.155),
                ],
                [0.035, 0.004],
                STONE,
                TRIM,
                5,
            )
    if bishop:
        # Mitre and curled crozier.
        g.tri(
            p(-0.127, 0.106, h - 0.112),
            p(0.113, 0.106, h - 0.112),
            p(0, 0.062, h + 0.126),
            PEARL,
            TRIM,
        )
        rod = [p(0.237, 0.124, 0.03), p(0.237, 0.124, h - 0.047)]
        rod.extend(
            p(0.164 + 0.073 * cos(t), 0.124, h - 0.047 + 0.073 * sin(t))
            for t in np.linspace(0.32, 1.53 * pi, 10)
        )
        pipe(g, rod, 0.019, LIME, TRIM, 5)
    elif angel:
        wing = frame(angle, base, (1.032, 1.027, 1.897))
        for sign in (-1, 1):
            plumage(g, wing, sign, STONE, PEARL, TRIM)
        pipe(
            g,
            [p(0.246, 0.155, 0.96), p(0.246, 0.155, 1.659), p(0.246, 0.155, 1.739)],
            [0.027, 0.032, 0.069],
            STONE,
            TRIM,
            6,
        )
        bulb(g, p, (0.244, 0.153, 1.756), (0.042, 0.046, 0.078), PEARL, TRIM)
    elif side < 0 and i == 0:
        block(g, p, -0.135, 0.002, 0.212, 0.286, 0.951, 1.202, LIME, TRIM)
        for y in (1.016, 1.051, 1.127):
            g.beam(p(-0.109, 0.293, y), p(-0.016, 0.293, y), 0.012, WARM, TRIM)
    elif side > 0:
        g.beam(p(0.113, 0.241, 0.91), p(0.119, 0.241, 1.452), 0.052, LIME, TRIM)
        bulb(g, p, (0.119, 0.241, 1.492), (0.029, 0.03, 0.063), PEARL, TRIM)
    else:
        bulb(g, p, (0.03, 0.236, 1.111), (0.078, 0.081, 0.078), PEARL, TRIM)


def trumeau(g, base):
    # Central Virgin and Child. Layered mantle and a child held on one arm.
    origin = (-29.761, 0.559, base + 0.879)
    p = frame(pi / 2, origin)
    robed(g, origin, 2.351, pi / 2, reach=CLOSE)
    for side in (-1, 1):
        g.strips(
            [
                p(0.032 * side, 0.075, 2.343),
                p(0.163 * side, 0.112, 2.218),
                p(0.199 * side, 0.124, 1.987),
                p(0.226 * side, 0.116, 1.728),
            ],
            0.067,
            LIME,
            TRIM,
        )
    bulb(g, p, (0.186, 0.335, 1.649), (0.14, 0.126, 0.214), PEARL, CLOSE, 8)
    head(g, p, 0.213, 0.346, 1.931, 0.112, PEARL, STONE, TRIM)
    for side in (-1, 1):
        pipe(
            g,
            [
                p(0.186 + side * 0.064, 0.357, 1.574),
                p(0.106 + side * 0.057, 0.493, 1.421),
                p(0.069 + side * 0.064, 0.459, 1.321),
            ],
            [0.074, 0.061, 0.049],
            LIME,
            TRIM,
            6,
        )
        pipe(
            g,
            [
                p(0.186 + side * 0.117, 0.349, 1.712),
                p(0.217 + side * 0.158, 0.429, 1.618),
                p(0.201 + side * 0.123, 0.476, 1.654 + side * 0.074),
            ],
            [0.051, 0.045, 0.036],
            PEARL,
            TRIM,
            6,
        )
    g.post((-29.736, 0.559), 0.242, base, base + 0.949, STONE, MID)
    g.post((-29.782, 0.559), 0.326, base + 0.841, base + 0.911, LIME, CLOSE, 8)


def portal(g, back, floor):
    """Double leaf and splayed jambs behind the central arch. The large
    tympanum above the lintel is plain today. Keep it free of figures.
    """
    base = floor + 0.047
    lintel = base + 3.516
    oak = (0, (108, 72, 48))
    rail = (0, (69, 59, 48))
    # A true recess from the paired front colonnettes to the doors.
    for sign in (-1, 1):
        a, b = sorted((sign * 0.131, sign * 1.384))
        g.quad(
            back(a, base, 0.074),
            back(b, base, 0.074),
            back(b, lintel, 0.074),
            back(a, lintel, 0.074),
            oak,
        )
        for t in np.linspace(a, b, 8):
            g.beam(
                back(t, base, 0.096), back(t, lintel, 0.096), 0.042, rail, TRIM, 0.027
            )
        for y in np.linspace(base + 0.352, lintel - 0.256, 5):
            g.beam(back(a, y, 0.124), back(b, y, 0.124), 0.078, IRON, CLOSE, 0.053)
            for x in (0.456, 0.995):
                arc(
                    g,
                    back,
                    sign * x,
                    y + 0.141,
                    0.121,
                    0.034,
                    0.153,
                    IRON,
                    TRIM,
                    8,
                    True,
                )
        x = sign * 0.316
        arc(g, back, x, base + 1.516, 0.082, 0.024, 0.191, GOLD, TRIM, 10, True)
        g.beam(
            back(x, base + 1.596, 0.145),
            back(x, base + 1.709, 0.145),
            0.063,
            GOLD,
            CLOSE,
        )
    g.beam(back(0, base, 0.156), back(0, lintel, 0.156), 0.316, LIME, FAR, 0.283)
    for h in (lintel + 0.022, lintel + 0.224):
        g.beam(back(-1.631, h, 0.218), back(1.631, h, 0.218), 0.188, STONE, FAR, 0.308)
    # The vault at the back is much deeper than the applied tracery
    # of the west rose. Successive orders frame the six statues.
    for side in (-1, 1):
        g.quad(
            back(side * 1.377, base, 0.031),
            back(side * 2.554, base, 1.142),
            back(side * 2.554, lintel, 1.142),
            back(side * 1.377, lintel, 0.031),
            WARM,
        )
        for i in range(3):
            off = side * (1.582 + i * 0.365)
            depth = 0.315 + 0.367 * i
            x, z, _ = back(off, 0, depth)
            g.post((x, z), 0.239, base - 0.054, base + 1.098, STONE, FAR, 8)
            g.post((x, z), 0.278, base + 1.043, base + 1.217, LIME, MID, 8)
            jamb(g, (x - 0.061, z - side * 0.06, base + 1.216), side, i)
            lathe(
                g,
                x,
                z,
                [
                    (base + 3.035, 0.273),
                    (base + 3.15, 0.282),
                    (base + 3.344, 0.097),
                    (lintel + 0.385, 0.157),
                    (lintel + 0.506, 0.268),
                ],
                LIME,
                MID,
                7,
                True,
            )
    trumeau(g, base)
    last = None
    for i, colour in enumerate((LIME, WARM, STONE, LIME)):
        span = 1.543 + i * 0.324
        path = [
            back(
                t * span,
                lintel + 0.24 + (2.311 + 0.389 * i) * ogive(t),
                0.215 + 0.312 * i,
            )
            for t in np.linspace(-1, 1, 25)
        ]
        g.strips(path, 0.176, colour, MID, 0.233)
        if last is not None:
            for a, b, c, d in zip(last, last[1:], path, path[1:]):
                g.quad(a, b, d, c, MORTAR)
        last = path


def vault(g, center, w, foot):
    # Four curved sails meet the diagonal ribs. All geometry is above
    # the traversable envelope, including the transverse arch at each bay.
    middle = -32.526
    span = 2.634

    def point(a, b):
        h = foot + (17.654 - foot) * (1.0 - min(abs(a), abs(b)) ** 1.59) ** 0.531
        h -= 0.439 * max(abs(a), abs(b)) ** 2
        return middle + a * span, center + b * w, h

    grid = np.linspace(-1, 1, 11)
    for a, b in itertools.pairwise(grid):
        for c, d in itertools.pairwise(grid):
            if a * c < 0:
                g.quad(point(a, c), point(b, c), point(b, d), point(a, d), WARM, CLOSE)
            else:
                g.quad(point(b, c), point(b, d), point(a, d), point(a, c), WARM, CLOSE)
    for sign in (-1, 1):
        g.strips([point(t, sign * t) for t in grid], 0.206, LIME, MID)
        g.strips([point(t, sign) for t in grid], 0.222, STONE, MID)
    g.post((middle, center), 0.241, 17.386, 17.745, LIME, MID, 8)
    g.post((middle, center), 0.146, 17.321, 17.586, GOLD, CLOSE, 8)


def side_opening(g, side, z, floor, deck):
    # North and south openings. The stained glass visible from the west
    # belongs on the back wall, behind the free transverse passage.
    def f(t, h, d=0):
        return -32.851 + t, z + side * (0.244 + d), h

    radius = 1.893
    spring = 11.688
    path = [(t * radius, spring + 2.331 * ogive(t)) for t in np.linspace(-1, 1, 17)]
    for sign in (-1, 1):
        a, b = sorted((-32.851 + sign * radius, -35.879 if sign < 0 else -29.323))
        g.box(a, z - 0.244, b, z + 0.244, floor - 0.059, deck - 0.355, STONE)
        glass(g, f, sign * 0.489, 14.864, 16.908, 0.793, 1)
    for (x, y), (X, Y) in itertools.pairwise(path):
        for d in (0, -0.488):
            g.quad(
                f(x, y, d),
                f(X, Y, d),
                f(X, deck - 0.52, d),
                f(x, deck - 0.52, d),
                STONE,
            )
        g.quad(f(x, y), f(X, Y), f(X, Y, -0.488), f(x, y, -0.488), MORTAR)
    for d, w in ((0.035, 0.127), (0.196, 0.109), (-0.467, 0.144)):
        g.strips([f(t, h, d) for t, h in path], w, LIME, MID)
    g.box(-34.918, z - 0.452, -30.796, z + 0.469, 7.44, floor - 0.085, WARM)


def porch(g, s):
    floor, deck = s["threshold"], s["porch"]
    center = 0.559
    # A shallow stair up from place du Louvre to the covered ambulatory.
    for j in range(5):
        g.box(
            -38.39 + 0.489 * j,
            -10.746 + j * 0.033,
            -29.3,
            11.869 - j * 0.031,
            7.35,
            floor - (4 - j) * 0.139,
            SILL,
        )

    def front(x, y, d=0):
        return -35.76 - d, center + x, y

    def back(x, y, d=0):
        return -29.42 - d, center + x, y

    g.box(-35.876, -10.627, -29.13, 11.749, deck - 0.511, deck, LEAD, bottom=True)
    # The two smaller end bays lead to glass and lancets further in.
    stations = (-10.87, -6.47, -2.691, 2.691, 6.47, 10.87)
    for i, x in enumerate(stations):
        z = center + x
        g.box(-35.796, z - 0.303, -34.812, z + 0.303, floor - 0.13, deck - 0.16, WARM)
        lathe(
            g,
            -35.796,
            z,
            [
                (floor, 0.449),
                (floor + 0.671, 0.413),
                (floor + 0.873, 0.304),
                (13.207, 0.287),
                (13.45, 0.421),
                (13.61, 0.337),
                (deck - 0.159, 0.221),
            ],
            STONE,
            FAR,
            8,
        )
        pinnacle(g, -36.11, z, deck - 0.168, 1.321, 0.243)
        if i not in (0, 5):
            g.post((-36.176, z), 0.414, 10.664, 10.869, LIME, MID)
            robed(g, (-36.221, z, 10.866), 1.62, pi / 2, lean=(-1) ** i, reach=CLOSE)
            pinnacle(g, -36.229, z, 12.493, 1.165, 0.258, LIME, CLOSE)
    for i, (l, r) in enumerate(itertools.pairwise(stations)):
        mid = (l + r) / 2
        span = (r - l) / 2 - 0.306
        central = i == 2
        outer = i in (0, 4)
        spring = 11.687 if outer else 13.461
        rise = 2.29 if outer else 3.753 if central else 3.192
        curve = [
            (mid + t * span, spring + rise * ogive(t)) for t in np.linspace(-1, 1, 15)
        ]
        for (x, y), (xx, yy) in itertools.pairwise(curve):
            for d in (0, -0.911):
                g.quad(
                    front(x, y, d),
                    front(xx, yy, d),
                    front(xx, deck - 0.366, d),
                    front(x, deck - 0.366, d),
                    STONE,
                )
            g.quad(
                front(x, y),
                front(xx, yy),
                front(xx, yy, -0.911),
                front(x, y, -0.911),
                WARM,
            )
        for dp, lift, w, mat in [
            (0.181, 0.066, 0.132, LIME),
            (0.106, 0.285, 0.136, WARM),
            (-0.372, -0.114, 0.176, MORTAR),
            (-0.803, 0.035, 0.15, LIME),
        ]:
            g.strips([front(x, y + lift, dp) for x, y in curve], w, mat, MID)
        if outer:
            glass(g, back, mid, floor + 0.49, 15.732, span * 1.859, 3, VITRAIL)
            for sign in (-1, 1):
                glass(g, front, mid + sign * 0.526, 14.73, 16.98, 0.866, 1)
        elif central:
            portal(g, back, floor)
        else:
            glass(g, back, mid, floor, 13.826, span * 1.766, 0, OAK)
            for dx in np.arange(-span * 0.71, span * 0.7, 0.254):
                g.beam(
                    back(mid + dx, floor + 0.07, 0.105),
                    back(mid + dx, 11.95, 0.105),
                    0.024,
                    SHADE,
                    TRIM,
                )
            g.beam(back(mid, floor, 0.163), back(mid, 12.378, 0.163), 0.163, STONE, MID)
        if not outer:
            vault(g, center + mid, (r - l) * 0.499, 13.421)
    for side in (-1, 1):
        z = center + 11.046 * side
        side_opening(g, side, z, floor, deck)
        x = -32.794
        for a, b in sides(
            [
                (x - 2.85, z - side * 3.288),
                (x + 2.85, z - side * 3.288),
                (x + 2.85, z),
                (x - 2.85, z),
            ]
        ):
            g.tri(
                (*a, deck - 0.012),
                (*b, deck - 0.012),
                (x, z - 1.661 * side, 22.257),
                SLATE,
            )
        pinnacle(g, x, z - 1.661 * side, 22.072, 0.912, 0.138)
    balustrade(g, (-35.78, -10.67), (-35.78, 11.791), deck + 0.052, 0.824)
    # The iron fence follows both returns, leaving the central gate open.
    for side in (-1, 1):
        for a, b in [
            ((-38.45, center + side * 2.83), (-38.45, center + side * 11.81)),
            ((-38.45, center + side * 11.81), (-30.63, center + side * 11.81)),
        ]:
            f, w = plane(a, b)
            for y in (8.002, 9.276, 9.573):
                g.beam(f(0, y), f(w, y), 0.065, IRON, MID)
            for t in np.arange(0.038, w, 0.202):
                g.beam(f(t, 7.833), f(t, 9.858), 0.037, IRON, CLOSE)


def front_wall(g, s):
    y = s["roof"][0]
    x = -29.42
    center = 0.742

    def f(u, h, d=0):
        return x - d, center + u, h

    g.box(x, -6.1, -27.76, 7.597, 7.84, 28.764, STONE)
    g.tri(f(-6.201, 28.73), f(6.201, 28.73), f(0, y + 0.629), LIME)
    for sign in (-1, 1):
        g.beam(f(sign * 6.348, 28.54, 0.14), f(0, y + 0.748, 0.14), 0.373, WARM, FAR)
        z = center + sign * 5.849
        g.post((x - 0.243, z), 1.031, 17.73, 30.819, STONE, FAR)
        for h in (20.739, 24.423, 29.84, 30.81):
            g.post((x - 0.243, z), 1.167, h - 0.205, h + 0.087, LIME, MID)
        pinnacle(g, x - 0.243, z, 30.899, 1.947, 0.351, LIME)
    wheel(g, f, 0, 23.013, 4.118, 16)
    wheel(g, f, 0, 32.179, 1.246, 6)
    balustrade(g, f(-5.27, 28.04, 0.294)[:2], f(5.27, 28.04, 0.294)[:2], 28.039, 0.739)
    g.post((x, center), 0.237, y + 0.369, y + 1.124, LIME, FAR)
    robed(g, (x, center, y + 1.101), s["finial"] - y - 1.101, pi / 2, reach=MID)


def nave(g, s):
    peak, slope, dz, drift = s["roof"]
    z0 = dz - 28.35 * drift
    z1 = dz + 28.75 * drift
    cross, rise, dx = s["cross"]
    # Nave, polygonal east end and transept. Side lights between exterior
    # piers are on the actual splayed faces, not a row of texture cards.
    shape = [(-28.45, z0 - 5.51), (28.75, z1 - 5.51)]
    shape.extend(
        (28.75 + 5.51 * sin(t), z1 - 5.51 * cos(t)) for t in np.linspace(0, pi, 9)[1:]
    )
    shape.append((-28.45, z0 + 5.51))
    g.solid(shape, 7.181, 27.906, STONE)
    for i, (a, b) in enumerate(sides(shape)):
        if i == len(shape) - 1:
            continue
        f, w = plane(b, a)
        n = 11 if w > 20 else 1
        for j in range(n):
            t = (j + 0.5) * w / n
            if -3.72 < f(t, 0)[0] < 6.3:
                continue
            glass(
                g,
                f,
                t,
                22.591 if n > 1 else 23.453,
                27.176,
                min(2.69, w * 0.684),
                2 if n > 1 else 1,
            )
        g.beam(f(0, 27.456, 0.061), f(w, 27.456, 0.061), 0.315, LIME, MID, 0.202)
        if i in (0, len(shape) - 2):
            left = (a[0], a[1], peak - 5.51 * slope)
            right = (b[0], b[1], peak - 5.51 * slope)
            g.quad(
                left,
                right,
                (b[0], dz + b[0] * drift, peak),
                (a[0], dz + a[0] * drift, peak),
                SLATE,
            )
        else:
            g.tri(
                (*a, peak - 5.51 * slope),
                (*b, peak - 5.51 * slope),
                (28.75, z1, peak),
                SLATE,
            )
    g.beam((-29.42, z0, peak), (28.75, z1, peak), 0.294, LEAD, FAR, 0.173)
    for sign, edge in ((1, 19.948), (-1, -17.756)):
        g.box(dx - 4.72, min(edge, 1.3), dx + 4.72, max(edge, 1.3), 7.113, 27.919, WARM)
        for side in (-1, 1):
            x = dx + side * 4.841
            y = cross - 4.841 * rise
            g.quad(
                (x, edge, y),
                (dx, edge, cross),
                (dx, 1.291, cross),
                (x, 1.291, y),
                SLATE,
            )
            g.box(x - 0.444, edge - 0.592, x + 0.444, edge + 0.592, 7.26, 27.983, STONE)
            pinnacle(g, x, edge, 27.821, 2.528, 0.471)
        g.beam((dx, 1.299, cross), (dx, edge, cross), 0.274, LEAD, FAR, 0.166)

        def end(u, h, d=0, edge=edge, sign=sign):
            return dx + sign * u, edge + sign * (0.103 + d), h

        g.tri(end(-4.78, 27.83), end(4.78, 27.83), end(0, cross + 0.238), STONE)
        for side in (-1, 1):
            g.beam(
                end(4.96 * side, 27.813, 0.115),
                end(0, cross + 0.371, 0.115),
                0.341,
                LIME,
                FAR,
            )
        wheel(g, end, 0, 23.574, 3.396, 12)
        glass(g, end, 0, 28.77, 32.853, 1.304, 2)
        pinnacle(g, dx, edge, cross - 0.027, 1.411, 0.224)
        glass(g, end, 0, 8.448, 15.46, 4.038, 0, OAK)
        for side in (-1, 1):
            glass(g, end, side * 3.182, 10.052, 15.911, 1.225, 1)
    # Flying buttresses tied into the nave near the springing line.
    for sign in (-1, 1):
        for x in (
            -26.4,
            -20.359,
            -14.55,
            -8.821,
            -3.229,
            6.32,
            10.911,
            15.874,
            20.87,
            25.88,
            30.683,
        ):
            z = dz + x * drift
            v = z + sign * 11.713
            g.box(x - 0.336, v - 0.465, x + 0.336, v + 0.465, 16.319, 24.117, WARM)
            g.box(x - 0.49, v - 0.587, x + 0.49, v + 0.587, 23.9, 24.271, LIME, MID)
            pinnacle(g, x, v, 24.241, 2.349, 0.277)

            def span(t, d=0, z=z, x=x, sign=sign):
                return x, z + sign * (5.393 + t * 6.263), 26.348 - 2.807 * t - d

            g.beam(span(0), span(1), 0.581, STONE, FAR, 0.514)
            g.beam(span(0, -0.294), span(1, -0.294), 0.717, LIME, MID, 0.114)
            g.strips(
                [span(t, 0.077 + 1.708 * t**5) for t in np.linspace(0, 1, 7)],
                0.394,
                WARM,
                MID,
            )
            g.box(
                x - 0.271,
                z + 5.52 * sign - 0.345,
                x + 0.271,
                z + 5.52 * sign + 0.345,
                19.775,
                27.548,
                STONE,
            )
    # Chancel south side, Romanesque bell tower with a low lead parapet.
    x, z, h = s["tower"]
    g.box(x - 3.199, z - 2.892, x + 3.199, z + 2.892, 16.951, h - 0.912, WARM, cap=LEAD)
    for a, b in sides(
        [
            (x - 3.199, z - 2.892),
            (x - 3.199, z + 2.892),
            (x + 3.199, z + 2.892),
            (x + 3.199, z - 2.892),
        ]
    ):
        f, w = plane(a, b)
        for t in (-1, 0, 1):
            for y in (31.692, 36.16):
                arch(
                    g, f, w / 2 + t * w * 0.279, y, y + 2.636, 0.551, DARK, divisions=1
                )
                for i in range(6):
                    k = y + 0.21 + i * 0.416
                    g.beam(
                        f(w / 2 + t * w * 0.279 - 0.49, k, 0.092),
                        f(w / 2 + t * w * 0.279 + 0.49, k, 0.092),
                        0.101,
                        MORTAR,
                        CLOSE,
                        0.074,
                    )
        for level in (30.991, 35.463, 40.561):
            g.beam(f(0, level, 0.052), f(w, level, 0.052), 0.395, LIME, FAR, 0.355)
        balustrade(g, a, b, h - 0.939, 0.839)
        g.post(a, 0.351, 26.8, h, STONE, FAR)


def aisles(g, s):
    plan = [
        (-29.234, -18.553),
        (-29.234, 20.321),
        (27.173, 21.13),
        (33.937, 20.304),
        (41.221, 16.221),
        (42.006, 9.52),
        (42.148, -2.323),
        (41.439, -11.693),
        (36.53, -15.324),
        (29.131, -17.916),
    ]
    g.solid(plan, 6.203, 17.114, WARM, cap=SLATE)
    for j, (a, b) in enumerate(sides(plan)):
        f, w = plane(a, b)
        n = 10 if w > 53 else 6 if j == 0 else max(1, round(w / 5.62))
        for i in range(n):
            t = (i + 0.5) * w / n
            x, z, _ = f(t, 17.114)
            if j == 0 and abs(z - 0.57) < 11.62:
                continue
            if j in (1, 9) and -3.09 < x < 6.2:
                continue
            glass(g, f, t, 9.77, 16.497, min(w / n * 0.694, 3.694), 3)
            x, z, _ = f(t - w / (2 * n), 0, 0.058)
            g.post((x, z), 0.408, 7.31, 17.65, STONE, FAR, 6)
            g.post((x, z), 0.471, 16.879, 17.212, LIME, MID, 6)
        g.beam(f(0, 16.988, 0.043), f(w, 16.988, 0.043), 0.266, LIME, FAR)
        g.beam(f(0, 9.282, 0.067), f(w, 9.282, 0.067), 0.213, STONE, MID)
    for side in (-1, 1):

        def pt(x, t, side=side):
            edge = (
                20.363 + 0.0142 * (x + 29.234)
                if side == 1
                else -18.526 + 0.011 * (x + 29.234)
            )
            z = (1 - t) * edge + t * (s["roof"][2] + s["roof"][3] * x + side * 5.31)
            return x, z, 17.098 + 5.417 * t

        g.quad(pt(-29.234, 0), pt(28.67, 0), pt(28.67, 1), pt(-29.234, 1), SLATE)
        g.tri(
            pt(-29.234, 0), pt(-29.234, 1), (-29.234, pt(-29.234, 1)[1], 17.084), STONE
        )
        for x in (-26.24, -20.35, -14.46, -8.716, 9.413, 14.734, 19.954, 25.027):
            a = pt(x - 2.651, 0.131)
            b = pt(x + 2.651, 0.131)
            apex = (x, pt(x, 0.473)[1], s["aisle"])
            g.tri(a, b, apex, SLATE)
            g.tri(a, pt(x - 2.651, 0.834), apex, SLATE)
            g.tri(b, pt(x + 2.651, 0.834), apex, SLATE)
    for a, b in itertools.pairwise(plan[2:]):
        g.tri((*a, 17.107), (*b, 17.107), (27.7, 1.88, s["aisle"]), SLATE)


def belfry(g, s):
    x, z, top = s["belfry"]
    p = frame(0.098, (x, z, 0))

    def ring(r):
        return [p(a * r, b * r, 0)[:2] for a, b in [(-1, -1), (-1, 1), (1, 1), (1, -1)]]

    g.solid(ring(3.71), 6.554, 26.49, STONE)
    g.solid(ring(3.376), 26.21, top - 0.981, WARM, cap=SLATE)
    for at, r in [
        (8.01, 4.007),
        (17.003, 3.966),
        (22.894, 3.866),
        (26.53, 3.831),
        (31.46, 3.541),
        (38.586, 3.481),
        (45.49, 3.994),
        (45.98, 3.891),
    ]:
        g.solid(ring(r), at - 0.25, at + 0.096, LIME)
    for i, (a, b) in enumerate(sides(ring(3.71))):
        f, w = plane(a, b)
        mid = w / 2
        glass(g, f, mid, 7.993, 14.817, 3.97, 0, OAK if i == 0 else VITRAIL)
        for t in (mid - 1.144, mid + 1.144):
            glass(g, f, t, 18.006, 22.393, 1.411, 1)
        if i == 0:
            # Enamel clock on the Louvre side, surrounded by minute marks.
            cy = 24.757
            disc(g, f(mid, cy, 0.174), (-1, -0.098, 0), 1.152, DIAL, FAR, 32)
            arc(g, f, mid, cy, 1.148, 0.127, 0.234, GOLD, MID, 32, True)
            for t in np.arange(12) * tau / 12:
                g.beam(
                    f(mid + 0.778 * sin(t), cy + 0.778 * cos(t), 0.223),
                    f(mid + 1.037 * sin(t), cy + 1.037 * cos(t), 0.223),
                    0.093,
                    GOLD,
                    CLOSE,
                )
            for angle, r in ((-0.999, 0.643), (1.041, 0.891)):
                g.beam(
                    f(mid, cy, 0.266),
                    f(mid + r * sin(angle), cy + r * cos(angle), 0.266),
                    0.094,
                    GOLD,
                    MID,
                )
        g.post(a, 0.673, 7.832, 17.844, STONE, FAR)
        g.post(a, 0.453, 17.746, 26.993, LIME, FAR)
        pinnacle(g, *a, 26.974, 2.573, 0.419)
    for a, b in sides(ring(3.376)):
        f, w = plane(a, b)
        for j in range(3):
            t = w * (j + 1) / 4
            glass(g, f, t, 27.343, 31.057, 1.16, 1)
            glass(g, f, t, 32.064, 44.844, 1.281, 0, DARK)
            for k in range(13):
                y = 32.351 + k * 0.83
                g.beam(
                    f(t - 0.603, y, 0.113),
                    f(t + 0.603, y, 0.113),
                    0.116,
                    MORTAR,
                    MID,
                    0.165,
                )
        g.post(a, 0.417, 26.535, 45.213, LIME, FAR)
        balustrade(g, a, b, 46.186, top - 46.281)
        g.post(a, 0.373, 45.068, top, LIME, FAR, 6)
    # Open connecting arches; the view into the courtyard stays clear.
    for lo, hi in ((-38.688, -32.465), (-25.761, -18.298)):
        m = (lo + hi) * 0.5
        w = hi - lo

        def facade(t, h, d=0):
            return -32.429 - d, t, h

        for a, b in itertools.pairwise(np.linspace(-1, 1, 13)):
            i, j = m + w * 0.5 * a, m + w * 0.5 * b
            y, Y = 12.157 + ogive(a) * 3.997, 12.157 + ogive(b) * 3.997
            for depth in (0, -1.34):
                g.quad(
                    facade(i, y, depth),
                    facade(j, Y, depth),
                    facade(j, 17.233, depth),
                    facade(i, 17.233, depth),
                    STONE,
                )
            g.quad(
                facade(i, y),
                facade(j, Y),
                facade(j, Y, -1.34),
                facade(i, y, -1.34),
                MORTAR,
            )
            g.beam(facade(i, y, 0.115), facade(j, Y, 0.115), 0.196, LIME, MID)
        for z_ in (lo, hi):
            g.box(-32.68, z_ - 0.367, -30.803, z_ + 0.369, 7.117, 17.268, STONE)
        balustrade(g, (-32.413, lo), (-32.413, hi), 17.287, 0.767)


def church(g, place):
    s = place.s
    aisles(g, s)
    nave(g, s)
    porch(g, s)
    front_wall(g, s)
    belfry(g, s)
