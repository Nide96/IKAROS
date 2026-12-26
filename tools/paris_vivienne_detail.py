"""Brass fanlights and bookstalls at Vivienne, INHA exhibition bays at Colbert."""

from itertools import pairwise
from math import sin, cos, pi, tau
import numpy as np
from paris_boulevards_boutiques import Front, _bay
from paris_boulevards_detail import entrance, place, GILT, IVORY, INK, BULB
from paris_boulevards_haut import _roof
from paris_halles_mesh import Mesh, STONE, LIME, BRONZE, IRON, GLASS, TRIM, CLOSE, FAR
from paris_industrial import CLEAR, lathe, disc
from paris_vivienne import C, D, J, L, NECK, R

ROSE = (0, (189, 117, 91))
SAGE = (0, (157, 178, 151))
UMBER = (48, (79, 48, 31))
CREAM = (0, (240, 219, 168))
CORNICE = (0, (222, 187, 115))
DARK = (32, (66, 68, 57))

# Coordinates from the shop nodes and reference views. Untitled bays carry
# displays only. Colbert has exhibition cabinets and reading rooms.
NAMES = {
    (0, -1): [
        (8, "BISTROT VIVIENNE", "cafe"),
        (18, "ESTAMPE", "frames"),
        (30, "ARTISANS", "art"),
        (42, "ANTIQUITÉS", "pots"),
        (56, "MODE", "cloth"),
        (72, "GALERIE", "art"),
        (82, "OBJETS", "lamps"),
    ],
    (0, 1): [
        (7, "MAISON", "cloth"),
        (19, "THÉ", "cakes"),
        (33, "BIJOUX", "pots"),
        (58, "PARFUMS", "pots"),
        (74, "ATELIER", "frames"),
        (94, "LIBRAIRIE JOUSSEAUME", "rare"),
    ],
    (1, -1): [
        (7, "LIVRES ANCIENS", "old"),
        (21, "GALERIE", "art"),
        (35, "CURIOSITÉS", "pots"),
        (49, "DAROCO", "cafe"),
    ],
    (1, 1): [
        (10, "ESTAMPES", "rare"),
        (22, "SALON", "cakes"),
        (39, "ATELIER", "cloth"),
    ],
    (2, -1): [(8, "VINS", "cafe"), (22, "BINET PAPILLON", "pots")],
    (2, 1): [(11, "CAVES LEGRAND", "cafe"), (26, "LE BOUGAINVILLE", "cafe")],
    (3, -1): [
        (9, "LE GRAND COLBERT", "cafe"),
        (23, "HISTOIRE DE L ART", "frames"),
        (41, "ARCHIVES", "rare"),
        (58, "ESTAMPES", "art"),
    ],
    (3, 1): [
        (12, "INHA", "frames"),
        (31, "ÉDITIONS", "old"),
        (49, "PHOTOGRAPHIE", "camera"),
        (63, "COLLECTIONS", "frames"),
    ],
    (4, -1): [(13, "RECHERCHE", "old")],
    (4, 1): [(18, "EXPOSITIONS", "frames")],
}


def lantern(g, x, z, y, r=0.15):
    lathe(
        g,
        x,
        z,
        [
            (y - r, 0.035),
            (y - r * 0.6, r * 0.81),
            (y, r),
            (y + r * 0.6, r * 0.81),
            (y + r, 0.035),
        ],
        BULB,
        CLOSE,
        10,
    )
    g.post((x, z), 0.052, y + r * 0.87, y + r + 0.09, BRONZE, CLOSE)


def fan(g, centre, w, base, high, depth, mat):
    path = [
        (depth, centre + w * cos(t), base + high * sin(t))
        for t in np.linspace(0, pi, 17)
    ]
    for a, b in pairwise(path):
        g.tri((depth, centre, base), a, b, GLASS)
    g.strips(path, 0.071, mat, FAR)
    for p in path[2:-1:2]:
        g.beam(
            (depth + 0.016, centre, base), (depth + 0.016, *p[1:]), 0.027, GILT, CLOSE
        )
    g.beam(path[0], path[-1], 0.07, mat, FAR)


def row(g, f, side, a, b):
    count = round((b - a) / 4.36)
    cuts = np.linspace(a, b, count + 1)
    col = f.i >= 3
    for i, (l, r) in enumerate(pairwise(cuts)):
        centre = (l + r) / 2
        k = i + (side + 1) * 2 + f.i
        name, kind = (
            "",
            (
                ("art", "frames", "old", "frames")
                if col
                else ("cloth", "art", "pots", "frames")
            )[k % 4],
        )
        for x, title, display in NAMES[f.i, side]:
            if l <= x < r:
                name, kind = title, display
        h = Front(g, centre, side, f.width)
        _bay(h, (r - l) * 0.5, name, kind, k, f.name)
        s = side * f.width
        g.wall((l, s), (r, s), 3.29, f.soffit, IVORY if col else CREAM)
        for t in (l, r) if i == 0 else (r,):
            z = s - side * 0.071
            g.post((t, z), 0.126, -0.035, 3.37, ROSE if col else LIME, FAR, 10)
            for y, rad in [(0.09, 0.18), (0.39, 0.149), (3.06, 0.153), (3.23, 0.186)]:
                g.post(
                    (t, z), rad, y - 0.066, y + 0.066, GILT if y > 3 else STONE, CLOSE
                )
        # Keep the fanlights below the lintels in the covered cross passages.
        fan(h, 0, (r - l) / 2 - 0.175, 3.342, 1.02, 0.049, IVORY if col else CORNICE)
        if i % 2 == 0:
            z = side * (f.width - 0.376)
            g.beam((centre, s, 3.55), (centre, z, 3.423), 0.044, IRON, CLOSE)
            lantern(g, centre, z, 3.18)
    for y, m in [(3.28, CORNICE), (4.415, LIME)]:
        g.beam(
            (a, side * (f.width - 0.072), y),
            (b, side * (f.width - 0.072), y),
            0.095,
            m,
            FAR,
        )


# The zinc liner ends exactly at the cut. Seat the stone inside the first rib
# and extend the soffit to meet it, including under the short cross galleries.
GABLE_INSET = 0.024


def roof(g, f, a, b, ridge, drop):
    w = f.width
    f.glass = (a, b)
    f.ridge = ridge
    # The long Vivienne barrel has finer transverse framing than the low west hall.
    barrel = f.i == 0 and a == 43.8
    section = [
        (w * x, ridge - drop * (1 - (max(0.0, 1 - x * x) ** 0.5) if barrel else abs(x)))
        for x in (np.sin(np.linspace(-pi / 2, pi / 2, 11)) if barrel else (-1, 0, 1))
    ]
    cuts = np.linspace(a, b, max(2, round((b - a) / 4.13) + 1))
    _roof(g, f, section, cuts)
    curb = ridge - drop
    for side in (-1, 1):
        v = w * side
        g.quad(
            (a, v, f.soffit),
            (b, v, f.soffit),
            (b, v, curb - f.floor(b)),
            (a, v, curb - f.floor(a)),
            SAGE if f.i < 3 else IVORY,
        )
        for t in (0, -0.16):
            g.beam(
                (a, v, curb - f.floor(a) + t),
                (b, v, curb - f.floor(b) + t),
                0.115,
                LIME,
                FAR,
            )
        for x, y in pairwise(cuts):
            z = v - side * 0.055
            top = curb - f.floor(x) - 0.27
            if top < 5.24:
                continue
            u = (x + y) / 2
            g.wall((x + 0.38, z), (y - 0.38, z), 4.72, top, GLASS)
            for j in np.linspace(x + 0.38, y - 0.38, 5):
                g.beam((j, z, 4.71), (j, z, top), 0.065, IVORY, CLOSE)
            for h in (4.72, (4.72 + top) / 2, top):
                g.beam((x + 0.34, z, h), (y - 0.34, z, h), 0.058, IVORY, CLOSE)
            g.box(u - 0.15, min(z, v), u + 0.15, max(z, v), 4.48, 4.66, CORNICE, CLOSE)
            g.post((x, z), 0.133, 4.44, top + 0.23, LIME, FAR)
    for u, sign in ((a + GABLE_INSET, 1), (b - GABLE_INSET, -1)):
        for (v, h), (q, k) in pairwise(section):
            g.quad(
                (u, v, f.soffit),
                (u, q, f.soffit),
                (u, q, k - f.floor(u)),
                (u, v, h - f.floor(u)),
                IVORY,
            )
        fan_mesh = Mesh(lambda p: p)
        fan(
            fan_mesh,
            0,
            w - 0.12,
            f.soffit,
            min(1.14, ridge - f.floor(u) - f.soffit - 0.18),
            0.034,
            BRONZE,
        )

        def rotate(p):
            p[:, :, 0] = u + sign * p[:, :, 0]

        place(g, fan_mesh, rotate)
    for u in cuts[1:-1:2]:
        h = 5.38 if f.i < 3 else 6.10
        if ridge - f.floor(u) < h + 0.42:
            continue
        g.beam((u, 0, ridge - f.floor(u)), (u, 0, h + 0.25), 0.027, BRONZE, FAR)
        lantern(g, u, 0, h, 0.238)


def vitrine(g):
    # The open-air book tables at the corner are part of the collision mesh.
    for u in (L - 1.42, L + 0.39):
        for x in (u - 0.66, u + 0.66):
            g.box(x - 0.034, 1.47, x + 0.034, 2.14, 0.02, 0.78, UMBER)
        g.box(u - 0.83, 1.42, u + 0.83, 2.16, 0.77, 0.867, UMBER, bottom=True)
        for j in range(7):
            x = u - 0.78 + 0.223 * j
            for k in range(2):
                v = 1.48 + k * 0.325
                g.box(x, v, x + 0.191, v + 0.285, 0.87, 0.913, IVORY, CLOSE)
                g.box(
                    x - 0.004,
                    v - 0.005,
                    x + 0.194,
                    v + 0.287,
                    0.913,
                    0.926,
                    (ROSE, INK, GILT, SAGE, UMBER)[(j + 2 * k) % 5],
                    TRIM,
                )


def corridor(f):
    g = Mesh(lambda p: p)
    for end in f.fronts:
        entrance(g, f, end)
    w = f.width
    for side in (-1, 1):
        a, b = f.start, f.end
        ranges = []
        if f.i == 0:
            if side < 0:
                b = L - 2.35
            else:
                ranges.append((a, J - 2.01))
                a = J + 2.01
        ranges.append((a, b))
        for lo, hi in ranges:
            l = lo + (0.65 if lo == f.start and 0 in f.fronts else 0.21)
            r = hi - (0.65 if hi == f.end and 1 in f.fronts else 0.21)
            row(g, f, side, l, r)
            for x, y in ((lo - 0.07, l), (r, hi + 0.07)):
                g.wall((x, w * side), (y, w * side), -0.1, f.soffit, LIME)
    if f.i == 0:
        g.wall((f.end, -w), (f.end, w), -0.1, f.soffit, IVORY)
        # The south and west arms meet in the bookseller's square.
        vitrine(g)
    for light in f.lights:
        roof(g, f, *light)
    for a, b in zip(
        [f.start] + [q[1] - GABLE_INSET for q in f.lights],
        [q[0] + GABLE_INSET for q in f.lights] + [f.end],
    ):
        if b - a < 0.01:
            continue
        g.quad(
            (a, -w, f.soffit),
            (b, -w, f.soffit),
            (b, w, f.soffit),
            (a, w, f.soffit),
            IVORY,
        )
        for u in np.linspace(a + 0.19, b - 0.19, max(2, 1 + round((b - a) / 3.3))):
            g.beam((u, -w, 4.397), (u, w, 4.397), 0.116, CORNICE, FAR)
    out = Mesh(f.world)

    def lift(p):
        p[:, :, 2] += f.floor(p[:, :, 0])

    place(out, g, lift)
    return out


def eurydice(g):
    # A small draped bronze study on a square limestone plinth.
    for r, a, b in (
        (0.69, -0.02, 0.16),
        (0.60, 0.16, 0.24),
        (0.51, 0.24, 1.37),
        (0.59, 1.37, 1.48),
    ):
        g.box(-r, -r, r, r, a, b, LIME)
    lathe(g, 0, 0, [(1.48, 0.46), (1.54, 0.46), (1.58, 0.38)], DARK, FAR, 24, True)

    def oval(p, r, mat):
        x, z, h = p
        lathe(
            g,
            x,
            z,
            [
                (h + r[1] * sin(t), max(0.01, r[0] * cos(t)))
                for t in np.linspace(-pi / 2, pi / 2, 9)
            ],
            mat,
            FAR,
            12,
            True,
        )

    lathe(
        g,
        0.045,
        0.02,
        [
            (1.54, 0.275),
            (1.82, 0.22),
            (2.12, 0.25),
            (2.31, 0.178),
            (2.57, 0.196),
            (2.79, 0.138),
            (3.04, 0.186),
            (3.12, 0.083),
        ],
        BRONZE,
        FAR,
        16,
        True,
    )
    for i in range(12):
        t = i * tau / 12
        g.strips(
            [
                (r * cos(t) + 0.045, r * sin(t) + 0.02, y)
                for r, y in ((0.27, 1.56), (0.202, 1.86), (0.232, 2.1), (0.191, 2.45))
            ],
            0.033,
            DARK,
            CLOSE,
        )
    oval((0.02, -0.04, 3.16), (0.09, 0.134), BRONZE)
    oval((-0.052, -0.08, 3.31), (0.133, 0.181), BRONZE)
    oval((0.014, -0.04, 3.414), (0.135, 0.115), DARK)
    oval((0.056, 0.058, 3.455), (0.082, 0.083), DARK)
    for p, q, r in [
        ((0, -0.153, 3.01), (-0.24, -0.26, 2.77), (-0.21, -0.19, 2.45)),
        ((0.075, 0.20, 3.01), (-0.18, 0.37, 2.83), (-0.40, 0.19, 2.98)),
    ]:
        g.beam(p, q, 0.112, BRONZE, FAR)
        g.beam(q, r, 0.085, BRONZE, FAR)
        for t in (p, q, r):
            oval(t, (0.063, 0.084), BRONZE)


def rotunda(f):
    g = Mesh(lambda p: p)
    eurydice(g)
    # Twelve bays, including the two perpendicular corridors. The radial
    # bars meet the twelve straight chords at the springing of the dome.
    w = f.width
    for i in range(12):
        wall = Mesh(lambda p: p)
        if i not in (6, 9):
            wall.wall((0, -w), (0, w), -0.08, 4.46, GLASS)
            for z in np.linspace(-w, w, 5):
                wall.box(-0.07, z - 0.032, 0.02, z + 0.032, 0.0, 3.55, DARK)
            wall.box(-0.08, -w, 0, w, 0.0, 0.49, ROSE)
            wall.box(-0.09, -w, 0.05, w, 3.18, 3.36, UMBER)
        # Line the drum inside its zinc flashing, just like the gables.
        wall.wall((-GABLE_INSET, -w), (-GABLE_INSET, w), 4.46, 9.82, IVORY)
        fan(wall, 0, w - 0.20, 4.47, 1.71, -0.045 - GABLE_INSET, CREAM)
        for y, r, m in [
            (4.35, 0.17, IVORY),
            (6.38, 0.23, LIME),
            (6.64, 0.11, CORNICE),
            (9.46, 0.17, IVORY),
            (9.72, 0.24, CORNICE),
        ]:
            if i in (6, 9) and y == 4.35:
                continue
            wall.box(-r, -w, 0.04, w, y - 0.084, y + 0.084, m, bottom=True)
        for z in (-0.58, 0.58):
            wall.wall((-0.06, z - 0.435), (-0.06, z + 0.435), 6.95, 9.18, GLASS)
            for u in (-0.435, 0, 0.435):
                wall.beam((-0.09, z + u, 6.95), (-0.09, z + u, 9.18), 0.068, LIME, FAR)
            for y in (6.95, 7.99, 8.64, 9.18):
                wall.beam(
                    (-0.09, z - 0.435, y), (-0.09, z + 0.435, y), 0.062, IVORY, FAR
                )
        wall.post((-0.195, -w + 0.036), 0.194, -0.03, 6.39, ROSE, FAR, 14)
        for y in (0.22, 0.42, 4.05, 4.24, 6.12):
            wall.post(
                (-0.195, -w + 0.036),
                0.265,
                y - 0.09,
                y + 0.09,
                GILT if y > 4 else STONE,
                FAR,
                14,
            )
        if i not in (6, 9):
            wall.beam((-0.05, 0, 4.31), (-0.88, 0, 4.17), 0.058, BRONZE, FAR)
            for z in (-0.25, 0, 0.25):
                wall.beam((-0.88, 0, 4.17), (-0.88, z, 4.48), 0.04, BRONZE, CLOSE)
                lantern(wall, -0.88, z, 4.57 + 0.17 * (not z), 0.133)
        t = i * tau / 12

        def swing(p):
            x, z = p[:, :, 0] + NECK, p[:, :, 1].copy()
            p[:, :, 0] = x * cos(t) - z * sin(t)
            p[:, :, 1] = x * sin(t) + z * cos(t)

        place(g, wall, swing)

    def rib(i):
        t = i * tau / 48 - pi / 12
        return [
            (r * cos(t), r * sin(t), 9.78 + 4.71 * sin(a))
            for a in np.linspace(0, pi / 2 - 0.051, 10)
            for r in [R * cos(a)]
        ]

    for i in range(48):
        a, b = rib(i), rib(i + 1)
        g.strips(a, 0.105 if i % 4 == 0 else 0.058, IRON, FAR)
        for j, ((p, q), (u, v)) in enumerate(pairwise(zip(a, b))):
            g.quad(p, q, v, u, CLEAR)
            if j % 2 == 0:
                g.beam(p, q, 0.064, BRONZE, FAR)
        g.tri(a[-1], b[-1], (0, 0, 14.49), CLEAR)
    lathe(g, 0, 0, [(14.44, 0.40), (14.6, 0.40), (14.78, 0.09)], GILT, FAR, 24, True)
    out = Mesh(lambda p: f.world(p + [D, 0]))

    def lift(p):
        p[:, :, 2] += 9.47

    place(out, g, lift)
    return out


def galleries(arcs):
    for f in arcs:
        yield corridor(f)
    yield rotunda(arcs[3])
