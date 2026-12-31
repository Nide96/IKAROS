"""Bronze, benches and five-light candelabra in the Voltaire forecourt."""

from math import cos, sin, tau

import numpy as np
import shapely as sh
from mairie import IRON, R, world
from metro import FONTE, GLOBE
from paris_cite_letters import inscription
from paris_halles_mesh import CLOSE, FAR, IVORY, MID, STONE, TRIM, circle
from paris_industrial import lathe, loft, pipe
from paris_statues import block, bulb, frame, head
from sol import CURB, GRANITE

BRONZE = (44, (71, 103, 87))
VERT = (44, (82, 116, 102))
OMBRE = (43, (44, 64, 55))
ASSISE = (0, (128, 87, 61))


def statue(g, s):
    x, z = 6598.67, -108.53
    y = s.at(x, z)
    # Modelled after the silhouette from the forecourt. The coat is swept
    # towards his left knee, the hands clasp behind the back.
    p = frame(0.95, (x, z, y))

    def ring(cx, d, h, w, v):
        return [p(cx + w * i, d + v * j, h) for i, j in circle((0, 0), 1, 12)]

    loft(
        g,
        [
            [p(a * w, b * d, h) for a, b in ((1, 1), (-1, 1), (-1, -1), (1, -1))]
            for h, w, d in (
                (-0.38, 0.69, 0.86),
                (1.51, 0.48, 0.67),
                (1.55, 0.59, 0.78),
                (1.69, 0.61, 0.8),
            )
        ],
        STONE,
        FAR,
        True,
        True,
    )
    block(g, p, -0.5, 0.5, -0.69, 0.69, 1.68, 1.78, OMBRE, FAR)
    block(g, p, -0.45, 0.45, 0.625, 0.731, 1.016, 1.38, BRONZE, MID)
    inscription(g, p, "LEON BLUM", 1.162, 0.744, 0.0184, IVORY, TRIM)
    for k in (-1, 1):
        xx = 0.152 * k
        bulb(g, p, (xx, k * 0.215 + 0.06, 1.843), (0.109, 0.243, 0.095), OMBRE, MID)
        pipe(
            g,
            [p(xx, k * 0.215, 1.83), p(xx, k * 0.13, 2.26), p(xx, 0.04, 2.92)],
            [0.109, 0.141, 0.184],
            BRONZE,
            MID,
            7,
        )
    cloth = [
        (2.06, 0.02, 0.37, 0.45),
        (2.14, 0.026, 0.381, 0.46),
        (2.5, -0.009, 0.357, 0.33),
        (2.84, -0.016, 0.303, 0.263),
        (3.04, -0.011, 0.249, 0.25),
        (3.38, 0.014, 0.29, 0.232),
        (3.69, 0.050, 0.371, 0.211),
        (3.764, 0.078, 0.292, 0.169),
        (3.829, 0.103, 0.155, 0.14),
    ]
    loft(g, [ring(0, d, h, w, r) for h, d, w, r in cloth], BRONZE, FAR, True, True)
    for angle in (0.25, 0.58, 1.23, 1.62, 2.44, 2.95, 3.76, 4.43, 5.03):
        g.strips(
            [p(w * cos(angle), d + r * sin(angle), h) for h, d, w, r in cloth[:6]],
            0.031,
            VERT,
            CLOSE,
        )
    for k in (-1, 1):
        pipe(
            g,
            [
                p(k * 0.304, 0.02, 3.626),
                p(k * 0.372, -0.17, 3.284),
                p(k * 0.137, -0.277, 3.056),
            ],
            [0.111, 0.092, 0.074],
            BRONZE,
            MID,
            8,
            True,
        )
        bulb(g, p, (k * 0.065, -0.25, 3.012), (0.105, 0.089, 0.073), VERT, MID)
        g.strips(
            [p(k * 0.226, 0.162, 3.755), p(k * 0.127, 0.256, 3.57), p(0, 0.217, 3.325)],
            0.064,
            VERT,
            CLOSE,
        )
    head(g, p, 0, 0.13, 3.968, 0.169, VERT, OMBRE, MID)
    for k in (-1, 1):
        g.strips(
            [
                p(0.063 * k + 0.049 * cos(a), 0.254, 3.982 + 0.039 * sin(a))
                for a in np.linspace(0, tau, 10)
            ],
            0.011,
            OMBRE,
            TRIM,
        )
    g.beam(p(-0.024, 0.266, 3.99), p(0.024, 0.266, 3.99), 0.012, OMBRE, TRIM)


def candelabre(g, s, x, z, arms=4):
    y = s.at(x, z)
    lathe(
        g,
        x,
        z,
        [
            (y - 0.22, 0.211),
            (y + 0.21, 0.211),
            (y + 0.31, 0.147),
            (y + 0.79, 0.145),
            (y + 1.06, 0.077),
            (y + 3.14, 0.064),
            (y + 3.29, 0.129),
            (y + 3.54, 0.065),
            (y + 3.881, 0.05),
        ],
        IRON,
        MID,
        8,
    )
    for i in range(arms + 1):
        a = tau * i / max(arms, 1)
        if i == arms:
            u, v, h = x, z, y + 3.82
        else:
            u, v, h = x + 0.53 * cos(a), z + 0.53 * sin(a), y + 3.46
            g.strips(
                [
                    (x, z, y + 3.26),
                    ((u + x) / 2, (v + z) / 2, y + 3.45),
                    (u, v, y + 3.32),
                    (u, v, h),
                ],
                0.054,
                IRON,
                MID,
            )
            g.beam((x, z, y + 3.14), (u, v, y + 3.37), 0.047, IRON, CLOSE)
        lathe(
            g, u, v, [(h, 0.08), (h + 0.116, 0.127), (h + 0.44, 0.198)], GLOBE, MID, 6
        )
        lathe(
            g,
            u,
            v,
            [
                (h + 0.44, 0.219),
                (h + 0.48, 0.218),
                (h + 0.59, 0.04),
                (h + 0.666, 0.022),
            ],
            IRON,
            MID,
            6,
            True,
        )
        for du, dv in circle((0, 0), 1, 6):
            g.beam(
                (u + 0.108 * du, v + 0.108 * dv, h + 0.11),
                (u + 0.197 * du, v + 0.197 * dv, h + 0.44),
                0.022,
                IRON,
                CLOSE,
            )


def banc(g, s, x, z, angle):
    y = s.at(x, z) + 0.046
    p = frame(angle, (x, z, y))
    for k in (-1, 1):
        i = 0.834 * k
        for d in (-0.199, 0.181):
            g.beam(p(i, d, -0.17), p(i, d, 0.439), 0.071, FONTE, MID)
        g.beam(p(i, -0.245, 0.392), p(i, 0.245, 0.392), 0.076, FONTE, MID)
        g.beam(p(i, -0.199, 0.431), p(i, -0.294, 0.94), 0.065, FONTE, MID)
    for j in range(3):
        block(
            g,
            p,
            -1.017,
            1.017,
            0.143 * j - 0.209,
            0.143 * j - 0.077,
            0.422,
            0.487,
            ASSISE,
            MID,
        )
    for h in (0.633, 0.813):
        block(g, p, -1.017, 1.017, -0.281, -0.223, h, h + 0.127, ASSISE, MID)


def forecourt(g, s):
    # Align to the real paving axis. Follow the shipped terrain triangle by triangle.
    contour = sh.Polygon(
        world(
            np.array(
                [
                    [-13.55, 0.27],
                    [13.62, 0.27],
                    [15.38, 32.14],
                    [11.3, 36.73],
                    [-8.27, 29.03],
                    [-9.01, 22.07],
                    [-13.0, 11.18],
                ]
            )
        )
    )
    rim = contour.buffer(-0.51, join_style="mitre")
    s.pave(g, contour.difference(rim), GRANITE, 0.057, FAR, R)
    s.pave(g, rim, (36, (188, 178, 160)), 0.057, FAR, R)
    for u in (-8.13, 0, 8.13):
        path = sh.Polygon(
            world(
                np.array(
                    [
                        [u - 0.24, 0.34],
                        [u + 0.24, 0.34],
                        [u + 0.24, 32.15],
                        [u - 0.24, 32.15],
                    ]
                )
            )
        )
        s.pave(g, path.intersection(rim), CURB, 0.073, MID, R)
    for u, v in ((-9.17, 5.9), (9.17, 5.9), (-7.23, 21.38), (10.73, 23.77)):
        x, z = world(np.array([u, v]))
        candelabre(g, s, x, z)
    for i in (-12.5, -10.65, 10.65, 12.5):
        x, z = world(np.array([i, 1.25]))
        y = s.at(x, z)
        lathe(
            g,
            x,
            z,
            [(y - 0.148, 0.126), (y + 0.65, 0.112), (y + 0.77, 0.069)],
            IRON,
            MID,
            7,
            True,
        )
    for u, v, k in (
        (-11.79, 11.91, -1),
        (12.47, 12.51, 1),
        (-7.86, 17.74, -1),
        (12.76, 18.19, 1),
    ):
        x, z = world(np.array([u, v]))
        banc(g, s, x, z, -0.635 + k * 1.571)
    statue(g, s)


def island(g, s, patch):
    center = (6630.0, -53.0)

    def disc(r, n=48):
        return sh.Polygon(circle(center, r, n))

    s.pave(g, disc(8.43).difference(disc(7.43)), CURB, 0.082, FAR)
    s.pave(g, disc(7.43), GRANITE, 0.08, FAR)
    s.pave(g, disc(3.55), (36, (182, 169, 149), 5), 0.112, MID)
    # The municipal dataset used to populate the surrounding streets
    # omits the ring of young trees visible on the IGN orthophotograph.
    trees = []
    for i, (x, z) in enumerate(circle(center, 5.35, 10, 0.259)):
        y = s.at(x, z)
        s.pave(
            g, sh.Polygon(circle((x, z), 0.91, 12)), (36, (110, 99, 75), 5), 0.123, MID
        )
        trees.append(
            [
                x,
                y - 0.224,
                z,
                0.464 + 0.027 * (i % 3),
                i * 2.399,
                0.968,
                0.965,
                0.923,
                5 + (i % 3),
            ]
        )
    patch.replace(patch.next, 0, 0, 3, 0, np.asarray(trees, "<f4"))
    patch.next += 1


def signals(g, s, stations):
    """Fixed hardware only. No simulated right of way is asserted."""
    for x, z, angle in stations:
        y = s.at(x, z)
        p = frame(angle, (x, z, y))
        lathe(
            g,
            x,
            z,
            [
                (y - 0.135, 0.122),
                (y + 0.273, 0.126),
                (y + 0.326, 0.072),
                (y + 3.683, 0.072),
            ],
            IRON,
            MID,
            7,
            True,
        )
        block(g, p, -0.217, 0.217, 0.024, 0.369, 2.434, 3.636, IRON, MID)
        block(g, p, -0.251, 0.251, 0.058, 0.347, 2.371, 3.697, FONTE, MID)
        for h, c in (
            (3.396, (128, 48, 37)),
            (3.043, (127, 96, 44)),
            (2.694, (43, 93, 76)),
        ):
            bulb(g, p, (0.0, 0.383, h), (0.12, 0.049, 0.12), (0, c), CLOSE, 9, 5)
            block(g, p, -0.166, 0.166, 0.354, 0.541, h + 0.129, h + 0.155, IRON, CLOSE)
        # Repeater and reflective stripe on the narrow mast.
        block(g, p, -0.123, 0.123, 0.039, 0.249, 1.34, 1.835, IRON, CLOSE)
        g.post((x, z), 0.075, y + 0.97, y + 1.079, IVORY, CLOSE, 8)
