"""Freestanding horses, chariot and gilded victories on the garden axis."""

from math import cos, sin, pi
from paris_statues import head, bulb, frame, robed, GILT, AUREATE
from paris_halles_mesh import FAR, MID, CLOSE, WARM, LIME
from paris_industrial import pipe, loft

GREEN = (44, (71, 111, 97))
PATINA = (44, (94, 139, 125))
DARK = (43, (50, 79, 76))
TACK = (43, (163, 138, 84))


def horse(g, x, z, b, stride, turn):
    """Hind legs flex back through the hock, forelegs bend at the knee."""
    p = frame(turn, (x, z, b))

    def rod(chain, radii, mat=GREEN, lod=FAR):
        pipe(g, [p(*a) for a in chain], radii, mat, lod, 8, True)

    # Rib cage, hindquarters, withers and shoulders.
    bulb(g, p, (0, -0.045, 1.56), (0.429, 1.048, 0.484), GREEN, FAR, 12, 7)
    bulb(g, p, (0, -0.782, 1.594), (0.464, 0.53, 0.527), GREEN, FAR, 11, 7)
    bulb(g, p, (0, 0.615, 1.613), (0.438, 0.538, 0.58), PATINA, FAR, 11, 7)
    for s in (-1, 1):
        a = 0.11 if s == stride else -0.21
        rod(
            [
                (0.222 * s, -0.83, 1.62),
                (0.261 * s, -0.49, 1.19),
                (0.249 * s, -0.965, 0.729),
                (0.259 * s, -0.992 + a, 0.18),
                (0.258 * s, -0.866 + a, 0.026),
            ],
            [0.226, 0.19, 0.097, 0.074, 0.105],
        )
        if s == stride:
            knee = (0.292 * s, 1.34, 0.957)
            foot = (0.334 * s, 1.04, 0.529)
            hoof = (0.326 * s, 1.17, 0.423)
        else:
            knee = (0.324 * s, 0.672, 0.834)
            foot = (0.308 * s, 0.571, 0.19)
            hoof = (0.296 * s, 0.672, 0.024)
        rod(
            [(0.267 * s, 0.576, 1.59), (0.292 * s, 0.749, 1.24), knee, foot, hoof],
            [0.159, 0.146, 0.119, 0.079, 0.114],
        )
        bulb(g, p, hoof, (0.108, 0.168, 0.104), DARK, MID, 7, 4)
        bulb(g, p, (0.264 * s, -0.87 + a, 0.061), (0.114, 0.162, 0.09), DARK, MID, 7, 4)
        rod(
            [
                (0.375 * s, 0.544, 1.407),
                (0.431 * s, 0.771, 1.76),
                (0.357 * s, 0.969, 2.1),
                (0.14 * s, 0.684, 2.47),
            ],
            [0.037, 0.049, 0.043, 0.037],
            TACK,
            MID,
        )
        rod(
            [
                (0.199 * s, 1.81, 2.38),
                (0.34 * s, 1.25, 2.18),
                (0.438 * s, 0.41, 2.16),
                (0.51 * s, -1.28, 2.22),
            ],
            [0.029, 0.026, 0.027, 0.026],
            DARK,
            CLOSE,
        )
    rod(
        [
            (0, 0.5, 1.76),
            (0, 0.728, 2.177),
            (0, 0.986, 2.653),
            (0, 1.305, 2.789),
            (0, 1.542, 2.706),
            (0, 1.914, 2.347),
        ],
        [0.417, 0.387, 0.324, 0.26, 0.226, 0.139],
    )
    bulb(g, p, (0, 1.88, 2.351), (0.174, 0.219, 0.164), DARK, MID, 8, 4)
    for s in (-1, 1):
        rod(
            [(0.119 * s, 1.266, 2.91), (0.153 * s, 1.167, 3.126), (0.167 * s, 1.198, 3.24)],
            [0.102, 0.067, 0.012],
            GREEN,
            MID,
        )
        bulb(g, p, (0.217 * s, 1.577, 2.72), (0.039, 0.061, 0.041), DARK, CLOSE, 7, 3)
        rod(
            [(0.15 * s, 1.219, 2.945), (0.258 * s, 1.498, 2.736), (0.226 * s, 1.839, 2.32)],
            [0.036, 0.042, 0.034],
            TACK,
            CLOSE,
        )
    for i in range(6):
        y = 2.91 - i * 0.142
        d = 1.052 - i * 0.133
        rod(
            [(0, d, y), (-0.082, d - 0.137, y + 0.028), (-0.247, d - 0.281, y - 0.259)],
            [0.105, 0.111, 0.025],
            DARK,
            MID,
        )
    rod(
        [
            (0, -1.097, 1.87),
            (0.126 * stride, -1.426, 1.637),
            (0.18 * stride, -1.701, 0.839),
            (0.25 * stride, -1.73, 0.455),
            (0.41 * stride, -1.836, 0.292),
        ],
        [0.118, 0.169, 0.145, 0.105, 0.044],
        DARK,
    )


def team(g, t, crest):
    # A narrow plinth above the attic supports all four hooves and wheels.
    for j, (w, d, y, low) in enumerate(
        [(5.17, 2.75, 0.181, -0.11), (4.86, 2.68, 0.554, 0.165), (5.0, 2.74, 0.682, 0.539)]
    ):
        g.box(-w, -d, w, d, t + low, t + y, WARM if j == 1 else LIME)
    b = t + 0.683
    for i, x in enumerate((-2.32, -0.786, 0.786, 2.32)):
        horse(
            g,
            x,
            0.32 if i in (0, 3) else 0.481,
            b,
            (-1, 1, -1, 1)[i],
            (0.071, -0.059, 0.034, -0.076)[i],
        )
    # Wheel spokes, axle, drawbar and the high curved front of the vehicle.
    g.beam((-1.22, -1.732, b + 0.792), (1.22, -1.732, b + 0.792), 0.186, DARK, FAR)
    g.beam((0, -1.68, b + 0.73), (0, 0.75, b + 1.079), 0.129, PATINA, FAR)
    g.box(-0.908, -2.548, 0.908, -1.091, b + 0.704, b + 0.868, GREEN, bottom=True)
    for s in (-1, 1):
        at = lambda a, r: (s * 1.04, -1.73 + r * cos(a), b + 0.794 + r * sin(a))
        wheel = [at(i * pi / 12, 0.76) for i in range(25)]
        g.strips(wheel, 0.125, GREEN, FAR)
        for i in range(10):
            g.beam(at(0, 0), at(i * pi / 5, 0.75), 0.068, PATINA, MID)
        g.beam((s * 0.19, -1.871, b + 2.351), (s * 2.694, -0.818, b + 2.241), 0.043, TACK, MID)
    rings = [
        [
            (
                0.939 * cos(j * pi / 12),
                -1.812 + 0.778 * sin(j * pi / 12),
                b + h + 0.27 * sin(j * pi / 12) * j0,
            )
            for j in range(13)
        ]
        for j0, h in enumerate((0.788, 1.516))
    ]
    loft(g, rings, PATINA, FAR, False)
    g.strips(rings[-1], 0.098, TACK, MID)
    # Central figure holding the reins. Her top is tied to the measured crest.
    p = frame(0, (0, -1.923, b + 0.851), (1.0, 1.0, (crest - b - 0.851) / 3.18))
    rings = []
    for y, r, d in [
        (0, 0.503, 0.412),
        (1.12, 0.398, 0.342),
        (1.76, 0.292, 0.321),
        (2.28, 0.473, 0.284),
        (2.51, 0.19, 0.14),
    ]:
        rings.append(
            [
                (p((r + 0.057 * cos(8 * a)) * cos(a), d * sin(a), y))
                for a in (i * pi / 12 for i in range(24))
            ]
        )
    loft(g, rings, GREEN, FAR, cap=True)
    head(g, p, 0, 0.011, 2.829, 0.246, PATINA, DARK, FAR)
    for sign in (-1, 1):
        pipe(
            g,
            [p(0.398 * sign, 0, 2.299), p(0.559 * sign, 0.14, 1.926), p(0.35 * sign, 0.628, 2.06)],
            [0.157, 0.112, 0.087],
            PATINA,
            FAR,
            8,
            True,
        )
        x = sign * 3.94
        robed(g, (x, -0.12, b - 0.09), 3.12, -0.539 * sign, style="victory", lean=sign, reach=FAR)
        for j in range(8):
            # Extend each outer wing into a tapered, stepped silhouette.
            a, b0 = (j / 8, (j + 1) / 8)

            def wing(v, k):
                return (
                    x + sign * (0.174 + 0.864 * v - 0.193 * k),
                    -0.22 - 0.37 * v,
                    b + 2.18 + v * 1.074 - k * (0.46 + 0.612 * v),
                )

            g.quad(
                wing(a, 0), wing(b0, 0), wing(b0, 1), wing(a, 1), AUREATE if j % 2 else GILT, MID
            )
            g.tri(wing(a, 1), wing(b0, 1), wing((a + b0) / 2, 1.19), GILT, MID)
