"""Entrances of line 4 on boulevard Ornano, from north and street level."""

import itertools

import numpy as np
from paris_halles_mesh import CLOSE, FAR, IRON, MID, STONE, WOOD, Mesh
from paris_joffrin.station import (
    BULB,
    NAVY,
    PAPER,
    SHADE,
    STEEL,
    STEP,
    inscription,
    local,
)
from paris_onze_places.mairie import ring
from paris_ornano.gates import GATES

# Top landing elevations from the uncut IKH and IKS triangles, with a steel sill.
LANDINGS = (25.19, 25.30, 24.924, 24.72, 24.10, 24.58, 23.65)
PAINT = (43, (37, 68, 57))
BLACK = (43, (29, 43, 42))
PINK = (0, (187, 33, 117))
JADE = (0, (27, 164, 151))
GOLD = (14, (250, 183, 25))
YELLOW = (0, (219, 155, 35))
LANTERN = (14, (247, 235, 216))
TILE = (21, (214, 207, 187))
PALE = (0, (226, 217, 186))


def mast(g, x, z, h):
    """Double hoop with an open centre and a three-dimensional yellow M."""
    g.post((x, z), 0.066, h - 0.44, h + 3.33, PAINT, FAR, 10)
    for dy, r, ht in [
        (0, 0.135, 0.26),
        (0.24, 0.112, 0.13),
        (0.36, 0.09, 0.07),
        (3.10, 0.092, 0.13),
    ]:
        g.post((x, z), r, h + dy, h + dy + ht, BLACK, MID, 12)
    y = h + 3.805
    for radius in (0.483, 0.567):
        pts = [
            (x + radius * np.cos(t), z, y + radius * np.sin(t))
            for t in np.linspace(0, np.pi * 2, 33)
        ]
        g.strips(pts, 0.039, PAINT, MID)
    for angle in np.linspace(0, np.pi * 2, 9)[:-1]:
        g.beam(
            *[(x + r * np.cos(angle), z, y + r * np.sin(angle)) for r in (0.48, 0.57)],
            0.024,
            BLACK,
            CLOSE,
        )
    for s in (-1, 1):
        g.beam(
            (x + s * 0.288, z, y - 0.215),
            (x + s * 0.367, z, y - 0.318),
            0.024,
            PAINT,
            MID,
        )
        g.beam(
            (x + s * 0.288, z, y + 0.202),
            (x + s * 0.386, z, y + 0.29),
            0.024,
            PAINT,
            MID,
        )
        for d in (-0.039, 0.039):
            g.strips(
                [
                    (x + s * 0.288, z + d, y - 0.249),
                    (x + s * 0.288, z + d, y + 0.205),
                    (x, z + d, y - 0.132),
                ],
                0.089,
                GOLD,
                MID,
            )
        g.strips(
            [
                (x + s * 0.288, z, y - 0.249),
                (x + s * 0.288, z, y + 0.205),
                (x, z, y - 0.132),
            ],
            0.095,
            YELLOW,
            MID,
        )


def board(g, z, h, simplon):
    name = "SIMPLON" if simplon else "PORTE DE CLIGNANCOURT"
    for x in (-0.61, 0.61):
        g.post((x, z), 0.052, h + 0.12, h + 2.99, PAINT, MID)
    g.box(
        -0.989,
        z - 0.099,
        0.989,
        z + 0.099,
        h + 1.24,
        h + 3.046,
        PAINT,
        MID,
        bottom=True,
    )
    for s in (-1, 1):
        d = z + s * 0.114
        g.wall((-0.93, d), (0.93, d), h + 2.704, h + 2.995, NAVY, MID)
        g.wall(
            (0.85 * s, d + s * 0.01),
            (0.936 * s, d + s * 0.01),
            h + 2.707,
            h + 2.997,
            JADE,
            MID,
        )
        ring(g, -0.80 * s, d + s * 0.012, h + 2.85, 0, 0.115, PINK, n=18)
        g.strips(
            [
                (-0.838 * s, d + s * 0.023, h + 2.918),
                (-0.859 * s, d + s * 0.023, h + 2.84),
                (-0.749 * s, d + s * 0.023, h + 2.84),
            ],
            0.018,
            PAPER,
            CLOSE,
        )
        g.beam(
            (-0.791 * s, d + s * 0.023, h + 2.894),
            (-0.791 * s, d + s * 0.023, h + 2.782),
            0.016,
            PAPER,
            CLOSE,
        )
        inscription(
            g,
            name,
            d + s * 0.024,
            h + 2.78,
            1.11 if simplon else 1.318,
            0.148 if simplon else 0.114,
            LANTERN,
            s,
        )
        g.wall(
            (-0.9, d),
            (0.9, d),
            h + 1.311,
            h + 2.644,
            PAPER if s < 0 else (0, (65, 90, 103)),
            MID,
        )
        if s > 0:
            # Hand-drawn graphic composition on the poster face.
            ring(g, 0, d + 0.014, h + 2.135, 0, 0.352, (0, (235, 138, 88)), 30)
            for i, (r, y, m) in enumerate(
                [
                    (0.53, 1.84, (0, (112, 164, 153))),
                    (0.38, 1.72, JADE),
                    (0.52, 1.605, PAINT),
                ]
            ):
                pts = [
                    (x, d + 0.029 + i * 0.011, h + y + 0.086 * np.sin(x * 5 + i * 2))
                    for x in np.linspace(-0.9, 0.9, 12)
                ]
                for a, b in itertools.pairwise(pts):
                    g.quad(a, b, (*b[:2], h + 1.317), (*a[:2], h + 1.317), m, CLOSE)
            inscription(g, "PARIS", d + 0.071, h + 1.388, 0.632, 0.149, PAPER)
        else:
            for i, m in enumerate([JADE, YELLOW, PINK, NAVY, PAINT, WOOD]):
                pts = [
                    (
                        x,
                        d - 0.014 - i * 0.009,
                        h + 1.965 + 0.405 * np.sin(3 * x + i) + 0.09 * np.cos(8 * x),
                    )
                    for x in np.linspace(-0.83, 0.83, 10)
                ]
                g.strips(pts, 0.016, m, CLOSE)
                for x, dz, y in pts[1:-1:2]:
                    ring(g, x, dz - 0.012, y, 0, 0.023, m, 8, reach=CLOSE)


def entrance(i):
    start, end, w, datum, count = GATES[i]
    h = LANDINGS[i]
    vec = np.subtract(end, start)
    g = Mesh(local(start, vec))
    length = np.linalg.norm(vec)
    d = -length
    delta = 3.12 / count
    pitch = (length - 0.4) / count
    assert h - 3.12 > datum - 3.61
    for k in range(count):
        z = -k * pitch
        y = h - (k + 1) * delta
        gray = 154 - round(89 * k / count)
        g.quad(
            (-w - 0.041, z, y),
            (w + 0.041, z, y),
            (w + 0.041, z - pitch, y),
            (-w - 0.041, z - pitch, y),
            (36, (gray, gray - 2, gray - 8)),
        )
        g.wall((-w - 0.045, z), (w + 0.045, z), y, y + delta, STONE)
        g.beam(
            (-w, z - 0.034, y + 0.009),
            (w, z - 0.034, y + 0.009),
            0.045,
            STEEL if k > 1 else PALE,
            CLOSE,
            depth=0.015,
        )
    g.box(-w - 0.06, d - 0.1, w + 0.06, d + 0.42, datum - 3.75, h - 3.12, SHADE)
    g.box(
        -w - 0.04,
        d - 0.141,
        w + 0.04,
        d + 0.073,
        datum - 3.79,
        h + 0.124,
        (0, (20, 24, 26)),
    )
    g.box(-w - 0.12, d - 0.199, w + 0.12, d + 0.12, h - 1.11, h + 0.147, TILE)
    g.box(-w - 0.145, d - 0.214, w + 0.145, d + 0.14, h + 0.132, h + 0.204, STONE, MID)
    g.box(-w - 0.115, d + 0.062, w + 0.115, d + 0.27, h - 0.872, h - 0.76, STEEL, MID)
    g.box(-w - 0.065, -0.028, w + 0.065, 0.352, h - 0.38, h + 0.018, STEEL, FAR, STEP)
    for k in range(6):
        g.beam(
            (-w, 0.03 + k * 0.054, h + 0.027),
            (w, 0.03 + k * 0.054, h + 0.027),
            0.018,
            SHADE,
            CLOSE,
            depth=0.013,
        )
    for s in (-1, 1):
        x = s * (w + 0.021)
        g.box(x - 0.089, d - 0.15, x + 0.089, 0.044, datum - 3.77, h + 0.133, TILE)
        g.box(
            x - 0.135,
            d - 0.207,
            x + 0.135,
            0.074,
            h - 0.845,
            h + 0.185,
            (21, (171, 154, 136)),
        )
        g.box(x - 0.147, d - 0.221, x + 0.147, 0.084, h + 0.174, h + 0.226, STONE, MID)
        for t in np.linspace(d, -0.18, 5):
            g.post((x, t), 0.049, h + 0.19, h + 1.239, PAINT, MID)
            g.post((x, t), 0.072, h + 0.22, h + 0.32, BLACK, CLOSE)
        for dy in (0.287, 1.025, 1.219):
            g.beam((x, d, h + dy), (x, -0.154, h + dy), 0.055, PAINT, MID, ends=True)
        for t in np.arange(d + 0.105, -0.18, 0.13):
            g.beam((x, t, h + 0.288), (x, t, h + 1.222), 0.024, PAINT, CLOSE)
        # Descending rail and tiled side wall.
        g.beam(
            (s * (w - 0.149), -0.02, h + 0.879),
            (s * (w - 0.149), d + 0.27, h - 2.27),
            0.059,
            IRON,
            FAR,
        )
        for y in np.arange(0.25, 2.88, 0.251):
            g.beam(
                (s * (w - 0.074), d + 0.08, h - y),
                (s * (w - 0.074), -0.25 - (length - 0.47) * y / 3.2, h - y),
                0.012,
                STEEL,
                CLOSE,
            )
        for t in (0.05, 0.324, 0.656, 0.921):
            z = -0.02 - t * (length - 0.29)
            y = h + 0.879 - 3.149 * t
            g.beam((s * (w - 0.149), z, y), (s * w, z, y), 0.038, BLACK, CLOSE)
        for depth, r, m in [(0.14, 0.143, BLACK), (0.16, 0.103, BULB)]:
            ring(g, s * w * 0.62, d + depth, h - 0.369, 0, r, m, 16)
    for y in (0.287, 1.025, 1.219):
        g.beam((-w, d, h + y), (w, d, h + y), 0.055, PAINT, MID)
    for x in np.arange(-w + 0.12, w - 0.079, 0.138):
        g.beam((x, d, h + 0.288), (x, d, h + 1.222), 0.024, PAINT, CLOSE)
    if i < 2 or i in (2, 4):
        board(g, d, h, i < 2)
    if i in (0, 2, 3, 4, 6):
        mast(g, -w - 0.32, d + 0.18 if i < 2 else -0.083, h)
    return g
