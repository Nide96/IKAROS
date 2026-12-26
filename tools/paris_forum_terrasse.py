"""Two small brasserie terraces facing the garden, in Halles local metres.

The square tables, tubular chairs and planted tubs are an interpretation of
the western frontage. Keep a clear strip along the arcade and the axes of
the stairs. The only close-only geometry is surface trim and tableware.
"""

import math

from paris_halles_mesh import BRONZE, CLOSE, FAR, IRON, TRIM, circle, sides

IVORY = (0, (229, 224, 207))
STEEL = (32, (164, 169, 162))
SOIL = (0, (78, 62, 49))
LEAVES = ((6, (75, 110, 63)), (6, (119, 144, 75)), (6, (84, 125, 70)))


def _level(u):
    # Garden.height, between the controls at u=-100 and u=2.
    return 9.20 + (2.0 - u) * 0.01 / 102.0


def _pot(g, u, v, k):
    y = _level(u)
    g.box(u - 0.42, v - 0.42, u + 0.42, v + 0.42, y - 0.005, y + 0.81, IVORY)
    g.quad(
        *[(*p, y + 0.816) for p in circle((u, v), 0.515, 4, math.pi / 4)], SOIL, CLOSE
    )
    # A forked stem and three irregular clusters, with a different silhouette
    # at each end of the terrace. Stems and crowns keep their contact mesh.
    fork = (u, v, y + 1.26)
    g.beam((u, v, y + 0.81), fork, 0.067, BRONZE, FAR)
    for j in range(3):
        a = k * 1.71 + j * 2.4
        x, z = u + 0.26 * math.cos(a), v + 0.26 * math.sin(a)
        h = y + 1.76 + 0.28 * j + 0.14 * (k % 2)
        bottom, tip = (x, z, h - 0.30), (x + 0.07, z - 0.04, h + 0.49)
        g.beam(fork, (x, z, h - 0.16), 0.042, BRONZE, FAR)
        ring = [
            (px, pz, h + 0.095 * math.cos(a + i * 2.6))
            for i, (px, pz) in enumerate(circle((x, z), 0.46 - 0.04 * j, 6, a))
        ]
        for i, (p, q) in enumerate(sides(ring)):
            g.tri(bottom, p, q, LEAVES[0])
            g.tri(q, p, tip, LEAVES[1 + i % 2])


def _chair(g, u, v, angle, enamel):
    # Local +x points towards the table. The rear legs continue up the back.
    c, s = math.cos(angle), math.sin(angle)
    y = _level(u)

    def at(x, z, h):
        return u + c * x - s * z, v + s * x + c * z, y + h

    seat = [
        at(x, z, 0.46)[:2]
        for x, z in ((-0.2, -0.22), (0.2, -0.22), (0.2, 0.22), (-0.2, 0.22))
    ]
    g.solid(seat, y + 0.418, y + 0.46, enamel, FAR, bottom=True)
    for side in (-1, 1):
        z = side * 0.205
        g.beam(at(0.21, z, -0.003), at(0.16, z, 0.43), 0.029, STEEL, FAR)
        g.beam(at(-0.15, z, -0.003), at(-0.25, z, 0.86), 0.029, STEEL, FAR)
    for h in (0.657, 0.766):
        x = -0.15 - 0.10 * h / 0.86
        g.beam(at(x, -0.205, h), at(x, 0.205, h), 0.024, enamel, FAR, 0.088)
    g.beam(at(-0.25, -0.216, 0.86), at(-0.25, 0.216, 0.86), 0.03, STEEL, FAR, ends=True)


def _table(g, u, v, k, enamel):
    y = _level(u)
    top = y + 0.755
    g.box(u - 0.217, v - 0.217, u + 0.217, v + 0.217, y - 0.004, y + 0.041, IRON)
    g.beam((u, v, y + 0.04), (u, v, top - 0.034), 0.074, STEEL, FAR)
    g.box(
        u - 0.36,
        v - 0.36,
        u + 0.36,
        v + 0.36,
        top - 0.045,
        top,
        IVORY,
        FAR,
        bottom=True,
    )
    for side in (-1, 1):
        _chair(
            g,
            u + 0.675 * side,
            v,
            (math.pi if side > 0 else 0) + 0.11 * math.sin(k + side),
            enamel,
        )
    # Occupied tables have moving cups. Match the rest pose at each seat.
    if k in (2, 5):
        for side in (-1, 1):
            angle = (math.pi if side > 0 else 0) + 0.11 * math.sin(k + side)
            c, s = math.cos(angle), math.sin(angle)
            x = u + 0.675 * side + 0.483 * c - 0.126 * s
            z = v + 0.483 * s + 0.126 * c
            g.post((x, z), 0.081, top, top + 0.037, IVORY, TRIM, 10)
    else:
        x, z = u - 0.142, v + 0.074
        g.post((x, z), 0.092, top, top + 0.011, enamel, TRIM, 8)
        g.solid(
            circle((x, z), 0.055, 8), top + 0.011, top + 0.09, IVORY, TRIM, cap=SOIL
        )
        g.box(u + 0.065, v - 0.21, u + 0.228, v + 0.036, top, top + 0.009, enamel, TRIM)


def terrasses(g):
    # The nearest existing trees stand at (-8.57,-38.56) and (-10.42,54).
    # Keep u=-0.55 and the gaps between tables open to the garden.
    for i, (centre, pitch, enamel) in enumerate(
        (
            (-46.8, 1.8, (32, (59, 76, 80))),
            (50.4, 1.65, (32, (121, 67, 55))),
        )
    ):
        for j in range(3):
            _table(g, -2.65, centre + (j - 1) * 2 * pitch, i * 3 + j, enamel)
        for j, sign in enumerate((-1, 1)):
            _pot(g, -4.25, centre + sign * (2 * pitch + 0.85), i * 2 + j)
