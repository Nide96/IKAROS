"""Porches, ground-floor galleries and the courtyard terrace of Saint-Paul."""

from itertools import pairwise
from math import cos, pi, sin

import numpy as np
import shapely as sh
from paris_champs_sol import planes
from paris_cite_letters import inscription
from paris_halles_mesh import (
    BRONZE,
    CLOSE,
    FAR,
    IRON,
    LIME,
    MID,
    SHADE,
    STONE,
    TRIM,
    WOOD,
    circle,
    sides,
)
from paris_marais_hotels import Face

PALE = (21, (221, 209, 187))
SAND = (21, (194, 178, 151))
PLASTER = (21, (208, 202, 183), 250)
DARK = (48, (42, 46, 43))
TIMBER = (48, (99, 70, 49))
TEAL = (48, (42, 79, 79))
BLUE = (48, (36, 51, 80))
OCHRE = (48, (167, 115, 75))
RED = (48, (150, 63, 59))
ENAMEL = (48, (230, 219, 194))
GILT = (49, (195, 155, 83))
LIGHT = (14, (244, 204, 137))
CLOTH = (47, (233, 229, 213), 1)


class Paving:
    """Place pots, jambs and rails on the final packed slopes."""

    def __init__(self, frame, ground):
        triangles = frame.local(ground["p"][:, :, ::2])
        self.tree = sh.STRtree(sh.polygons(triangles))
        self.abc = planes(triangles, ground["p"][:, :, 1].astype(float))

    def __call__(self, u, v):
        indices = self.tree.query(sh.Point(u, v), predicate="intersects")
        if not len(indices):
            raise ValueError(f"No paving at {u},{v}")
        return float(self.abc[indices[0]] @ [u, v, 1.0])


def words(face, centre, name, y, out, scale, colour):
    inscription(
        face.g,
        lambda x, d, h: face.p(centre + x, h, d),
        name,
        y,
        out,
        scale,
        colour,
        TRIM,
    )


def lantern(face, x, y):
    # Wrought bracket and tapered glazed lantern. Dawn and dusk use
    # the existing warm glass material; no additional light source.
    p, g = face.p, face.g
    chain = [
        p(x, y + 0.43, 0.04),
        p(x, y + 0.43, 0.51),
        p(x, y + 0.38, 0.62),
        p(x, y + 0.29, 0.66),
        p(x, y + 0.23, 0.62),
    ]
    g.strips(chain, 0.035, IRON, CLOSE)
    g.beam(p(x, y + 0.19, 0), p(x, y + 0.42, 0.36), 0.029, IRON, TRIM)
    rings = []
    for level, w in [
        (y - 0.19, 0.078),
        (y + 0.124, 0.139),
        (y + 0.144, 0.154),
        (y + 0.23, 0.035),
    ]:
        rings.append(
            [
                p(x + i * w, level, 0.62 + j * w)
                for i, j in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
            ]
        )
    for step, (lo, hi) in enumerate(pairwise(rings)):
        for i in range(4):
            g.quad(
                lo[i - 1], lo[i], hi[i], hi[i - 1], LIGHT if step == 0 else IRON, CLOSE
            )
            if step == 0:
                g.beam(lo[i], hi[i], 0.023, IRON, TRIM)
    g.quad(*rings[0], IRON, CLOSE)


def mouth(g, face, top, y, arch, outer):
    p, w = face.p, face.width
    for x in (-0.115, w + 0.115):
        g.beam(p(x, y - 0.51, 0.016), p(x, top + 0.23, 0.016), 0.278, LIME, FAR)
        g.beam(
            p(x, y - 0.41, 0.033), p(x, y + 0.29, 0.033), 0.334, SAND, FAR, ends=True
        )
        for h in np.arange(y + 0.38, top - 0.12, 0.41):
            face.panel(x, 0.28, h, h + 0.012, 0.16, SHADE, TRIM)
    if arch:
        # A low segmental arch is visible on the Jardins-Saint-Paul side.
        # The curved reveal and its physical soffit share the same rise.
        samples = np.linspace(-1, 1, 16)

        def point(t, dy, d):
            return p((1 + t) * w * 0.5, top - 0.47 * t * t + dy, d)

        for i, (l, r) in enumerate(pairwise(samples)):
            mat = PALE if i % 4 in (0, 1) else STONE
            g.quad(
                point(l, 0, 0.131),
                point(r, 0, 0.131),
                point(r, 0.31, 0.131),
                point(l, 0.31, 0.131),
                mat,
                FAR,
            )
            g.quad(
                point(l, 0, -0.52),
                point(r, 0, -0.52),
                point(r, 0, 0.131),
                point(l, 0, 0.131),
                SAND,
                FAR,
            )
            g.quad(
                point(l, 0, -0.52),
                point(l, 0.51, -0.52),
                point(r, 0.51, -0.52),
                point(r, 0, -0.52),
                SAND,
                FAR,
            )
            g.quad(
                point(l, 0.31, 0.131),
                point(r, 0.31, 0.131),
                point(r, 0.31, -0.02),
                point(l, 0.31, -0.02),
                STONE,
                MID,
            )
            g.beam(point(l, 0, 0.135), point(l, 0.3, 0.135), 0.015, SHADE, TRIM)
        face.band(w * 0.5, 0.34, top + 0.205, 0.39, 0.166, LIME, MID)
    else:
        face.band(w * 0.5, w + 0.52, top + 0.118, 0.27, 0.12, PALE, FAR)
        face.band(w * 0.5, w + 0.57, top + 0.292, 0.066, 0.148, LIME, CLOSE)
    if outer:
        # Red village wayfinding plates at street level.
        face.band(-0.255, 0.45, y + 2.55, 0.46, 0.177, RED, CLOSE)
        for word, dy, s in [("VILLAGE", 0.025, 0.011), ("SAINT PAUL", -0.104, 0.008)]:
            words(face, -0.255, word, y + 2.55 + dy, 0.183, s, ENAMEL)


def inside(g, floor, name, opening, ceiling):
    a, b, c, d = opening
    west = name.endswith("_west")
    g.quad(*[(*x, ceiling) for x in opening], PLASTER)
    for i, (start, end) in enumerate([(b, c), (d, a)]):
        f = Face(g, start, end)
        g.wall(start, end, 6.6, ceiling, SAND if i else STONE)
        u = f.width
        l, r = floor(*start), floor(*end)
        for low, high, depth, mat in [
            (-0.36, 0.27, 0.047, SHADE),
            (0.26, 0.32, 0.067, STONE),
        ]:
            g.quad(
                f.p(0, l + low, depth),
                f.p(u, r + low, depth),
                f.p(u, r + high, depth),
                f.p(0, l + high, depth),
                mat,
                MID,
            )
        # Recessed display panels and two iron gate leaves folded into
        # the jambs. Keep both leaves parallel to the passage.
        if name == "central_west" and i == 0:
            f.panel(u * 0.5, u, l - 0.4, ceiling, 0.053, PLASTER)
            for x in np.linspace(0.25, u - 0.28, 9):
                g.beam(
                    f.p(x, l - 0.38, 0.086), f.p(x, ceiling, 0.086), 0.105, TIMBER, MID
                )
            for x in (2.79, 4.87):
                f.band(x, 1.01, ceiling - 1.91, 2.75, 0.12, WOOD, MID)
                for k in np.arange(x - 0.43, x + 0.48, 0.093):
                    f.panel(
                        k, 0.017, ceiling - 3.18, ceiling - 0.61, 0.13, TIMBER, CLOSE
                    )
            f.band(6.76, 1.48, ceiling - 1.39, 1.17, 0.142, TIMBER, MID)
            for x in (6.44, 7.08):
                for h in (ceiling - 1.76, ceiling - 1.42, ceiling - 1.08):
                    f.panel(x, 0.582, h - 0.15, h + 0.15, 0.15, WOOD, CLOSE)
                    f.panel(x, 0.186, h - 0.031, h + 0.031, 0.158, ENAMEL, TRIM)
                    f.panel(x + 0.213, 0.036, h - 0.018, h + 0.018, 0.158, GILT, TRIM)
        elif name != "central_west" and i == int(west):
            cx = u * 0.54
            f.band(cx, 2.4, ceiling - 1.42, 1.46, 0.079, TIMBER, MID)
            for k in (-1, 0, 1):
                f.panel(
                    cx + k * 0.764,
                    0.683,
                    ceiling - 2.048,
                    ceiling - 0.8,
                    0.087,
                    ENAMEL,
                    CLOSE,
                )
                f.panel(
                    cx + k * 0.764,
                    0.523,
                    ceiling - 1.79,
                    ceiling - 0.91,
                    0.094,
                    (RED, TEAL, OCHRE)[k + 1],
                    CLOSE,
                )
                for j in range(4):
                    f.panel(
                        cx + k * 0.764 - 0.048,
                        0.4 - j * 0.032,
                        ceiling - 1.861 - j * 0.033,
                        ceiling - 1.847 - j * 0.033,
                        0.099,
                        DARK,
                        TRIM,
                    )
        x0 = 0.50 if (west != bool(i)) else u - 1.61
        h = floor(*f.p(x0, 0)[:2])
        for x in np.linspace(x0, x0 + 1.12, 12):
            g.beam(f.p(x, h + 0.16, 0.084), f.p(x, h + 2.34, 0.084), 0.024, IRON, CLOSE)
        for y in (h + 0.16, h + 0.51, h + 2.24):
            g.beam(f.p(x0, y, 0.097), f.p(x0 + 1.12, y, 0.097), 0.051, IRON, CLOSE)
    for t in np.linspace(0.075, 0.925, 17 if name == "central_west" else 6):
        left, right = [
            tuple((1.0 - t) * np.array(x) + t * np.array(y))
            for x, y in [(a, d), (b, c)]
        ]
        g.beam(
            (*left, ceiling - 0.067),
            (*right, ceiling - 0.067),
            0.17,
            TIMBER if west else PLASTER,
            FAR,
            0.16,
        )
        if abs(t - 0.245) < 0.027 or abs(t - 0.755) < 0.027:
            centre = tuple((np.array(left) + right) * 0.5)
            g.post(centre, 0.158, ceiling - 0.218, ceiling - 0.129, IRON, CLOSE)
            g.post(centre, 0.12, ceiling - 0.243, ceiling - 0.201, LIGHT, CLOSE)
            g.quad(
                *[(*x, ceiling - 0.244) for x in circle(centre, 0.12, 4)], LIGHT, CLOSE
            )
    for j, (start, end) in enumerate([(b, a), (d, c)]):
        face = Face(g, start, end)
        y = floor(*face.p(face.width * 0.5, 0)[:2])
        mouth(
            g, face, ceiling, y, name == "rabelais_west" and not j, j == int(not west)
        )


def shop(face, centre, width, y, name, paint, atlas, sign=True):
    """Timber shopfront, stock interior, glazed transom and brass pull."""
    p, g = face.p, face.g
    r = width * 0.5
    x = centre
    left, right = x - r, x + r
    g.quad(
        p(left, y + 0.25, 0.055),
        p(right, y + 0.25, 0.055),
        p(right, y + 2.55, 0.055),
        p(left, y + 2.55, 0.055),
        (45, (55, 70, 72), atlas),
        CLOSE,
        ((0, 1), (1, 1), (1, 0), (0, 0)),
    )
    face.band(x, width, y - 0.03, 0.6, 0.124, paint, FAR)
    face.band(x, width, y + 2.735, 0.41, 0.162, paint, FAR)
    face.band(x, width + 0.048, y + 2.97, 0.086, 0.206, paint, MID)
    face.band(x, width, y + 2.187, 0.059, 0.093, paint, CLOSE)
    for k in (left + 0.069, right - 0.069, x - 0.521, x + 0.521):
        g.beam(p(k, y + 0.205, 0.04), p(k, y + 2.58, 0.04), 0.13, paint, MID)
        face.panel(k, 0.017, y + 0.35, y + 2.47, 0.11, GILT, TRIM)
    for k in (x - 0.074, x + 0.074):
        g.beam(p(k, y + 0.83, 0.111), p(k, y + 1.23, 0.111), 0.033, GILT, CLOSE)
        for h in (y + 0.84, y + 1.22):
            g.beam(p(k, h, 0.054), p(k, h, 0.115), 0.033, GILT, TRIM)
    face.panel(x, 0.043, y + 0.27, y + 2.16, 0.071, paint, CLOSE)
    if sign:
        scale = min(0.043, (width - 0.62) / (5 * len(name)))
        words(
            face,
            x,
            name,
            y + 2.74 - 2 * scale,
            0.18,
            scale,
            ENAMEL if paint != ENAMEL else DARK,
        )
    # Framed art in the side windows, distinct from the door and handle.
    if atlas != 0:
        for i, k in enumerate([x - 0.5 * (r + 0.53), x + 0.5 * (r + 0.53)]):
            for d, material in enumerate((TIMBER, ENAMEL, RED if i else TEAL)):
                face.panel(
                    k,
                    min(0.89, 0.64 * (r - 0.55)) - 0.138 * d,
                    y + 0.66 + 0.095 * d,
                    y + 1.84 - 0.095 * d,
                    0.077 + 0.006 * d,
                    material,
                    TRIM,
                )
            face.panel(k, 0.145, y + 0.97, y + 1.45, 0.098, OCHRE, TRIM)
            face.panel(k + 0.045, 0.21, y + 1.25, y + 1.46, 0.11, ENAMEL, TRIM)


def gallery(g, floor, limits, top):
    start, end = limits
    f = Face(g, start, end)
    w, p = f.width, f.p
    a, b = p(0, 0, -1.62)[:2], p(w, 0, -1.62)[:2]
    # The rear wall is solid. These are shallow loggias, not a way
    # through to the next parcel. The side reveals are real geometry.
    g.wall(start, a, 7.3, top, PLASTER)
    g.wall(a, b, 7.3, top, PLASTER)
    g.wall(b, end, 7.3, top, PLASTER)
    g.quad((*a, top), (*b, top), (*end, top), (*start, top), PLASTER)
    for x in (0.12, w * 0.5, w - 0.12):
        h = floor(*p(x, 0)[:2])
        g.beam(p(x, h - 0.41, -0.14), p(x, top, -0.14), 0.627, PLASTER, FAR)
        for j in range(3 if w < 6 else 1):
            g.beam(
                p(x, h - 0.095 + 0.38 * j, -0.14),
                p(x, h + 0.275 + 0.38 * j, -0.14),
                0.655,
                STONE if j % 2 else PALE,
                FAR,
                ends=True,
            )
    f.band(w * 0.5, w + 0.37, top - 0.176, 0.38, 0.196, LIME, FAR)
    for lo, hi in ((0.42, w * 0.5 - 0.34), (w * 0.5 + 0.34, w - 0.42)):
        box = [
            p(k, 0, d)[:2]
            for k, d in ((lo, -1.62), (hi, -1.62), (hi, 0.23), (lo, 0.23))
        ]
        h = max(floor(*q) for q in box)
        g.solid(box, h - 0.55, h + 0.081, SAND, FAR, PALE)
    back = Face(g, a, b)
    y = floor(*p(w * 0.5, 0, -0.96)[:2])
    shop(back, w * 0.5, w - 0.12, y + 0.083, "ATELIER", TIMBER, 32, sign=False)


def fronts(g, floor):
    # Outside ends use only the clipped jambs. All new displays face
    # the courtyard, fitted to the known IKS3 wall segments.
    locations = [
        (
            (-46.353, -6.245),
            (-45.676, -21.017),
            [(3.47, 5.79, "GALERIE", TEAL, 32), (10.67, 6.11, "ATELIER", DARK, 32)],
        ),
        (
            (-51.48, -21.509),
            (-30.285, -19.657),
            [(9, 5.37, "", TIMBER, 32), (18.14, 4.7, "", ENAMEL, 32)],
        ),
        (
            (-30.285, -19.657),
            (-29.082, -0.777),
            [
                (3.87, 6.88, "GALERIE", ENAMEL, 32),
                (10.1, 4.9, "ATELIER", BLUE, 32),
                (15.89, 4.87, "", TIMBER, 32),
            ],
        ),
        ((-49.988, 3.536), (-48.337, -6.496), [(4.83, 6.71, "", DARK, 32)]),
        (
            (-39.657, 13.187),
            (-52.554, 11.558),
            [(3.97, 5.7, "", TEAL, 32), (9.71, 4.6, "ATELIER", DARK, 32)],
        ),
        ((-24.004, 13.593), (-34.495, 11.743), [(4.02, 6.7, "", DARK, 0)]),
        (
            (-15.702, 1.498),
            (-16.587, -13.995),
            [
                (3.10, 5.77, "GALERIE", TEAL, 32),
                (9.21, 5.36, "", DARK, 32),
                (13.58, 3.23, "", TIMBER, 32),
            ],
        ),
        ((-7.706, -13.759), (-1.691, -13.503), [(3.13, 5.31, "", TIMBER, 32)]),
        ((-3.876, 6.501), (-11.403, 5.61), [(3.93, 6.51, "BISTROT", DARK, 0)]),
        (
            (-11.403, 5.61),
            (-12.485, 16.238),
            [(3.13, 5.67, "", DARK, 0), (8.2, 4.04, "", BLUE, 32)],
        ),
        ((-5.366, 17.017), (-3.876, 6.501), [(3.5, 5.67, "", ENAMEL, 32)]),
        ((3.315, 17.711), (-5.366, 17.017), [(5.94, 4.82, "", ENAMEL, 32)]),
        (
            (9.341, -8.279),
            (9.939, -0.563),
            [(3.81, 6.77, "GALERIE", (48, (76, 85, 73)), 32)],
        ),
    ]
    for j, (a, b, shops) in enumerate(locations):
        f = Face(g, a, b)
        for x, w, name, colour, atlas in shops:
            if x - w * 0.5 < 0 or x + w * 0.5 > f.width:
                raise ValueError("Shop extends beyond wall")
            y = floor(*f.p(x, 0)[:2])
            shop(f, x, w, y, name, colour, atlas, bool(name))
        if j in (0, 2, 4, 6, 8, 11):
            lantern(f, 0.32, floor(*a) + 3.36)
        if j in (1, 3, 7, 9, 10, 12):
            u = f.width - 0.24
            y = floor(*b)
            g.strips(
                [
                    f.p(u, y + 0.02, 0.17),
                    f.p(u, y + 4.1, 0.17),
                    f.p(u, y + 4.35, 0.07),
                    f.p(u, y + 9.81, 0.07),
                ],
                0.107,
                BRONZE,
                CLOSE,
            )
            for h in (1.3, 3.3, 6.3, 8.3):
                g.beam(
                    f.p(u - 0.081, y + h, 0.193),
                    f.p(u + 0.081, y + h, 0.193),
                    0.046,
                    IRON,
                    TRIM,
                )


def timber(g, floor, a, b):
    f = Face(g, a, b)
    w, p = f.width, f.p
    y = floor(*p(w * 0.5, 0)[:2])
    f.panel(w * 0.5, w, y - 0.42, y + 2.9, 0.065, TIMBER, MID)
    f.band(w * 0.5, w, y + 2.98, 0.17, 0.24, BRONZE, FAR)
    f.band(w * 0.5, w, y + 2.32, 0.08, 0.157, TIMBER, MID)
    for x in np.linspace(0.08, w - 0.08, round(w / 0.78) + 1):
        g.beam(p(x, y - 0.41, 0.092), p(x, y + 2.94, 0.092), 0.095, WOOD, MID)
        if x < w - 0.7:
            f.panel(x + 0.36, 0.62, y + 2.407, y + 2.87, 0.095, PLASTER, CLOSE)
    for x in np.arange(0.18, w - 0.11, 0.103):
        f.panel(x, 0.046, y - 0.26, y + 2.26, 0.105, WOOD, CLOSE)


def decorate(g, courts, specs, frame, ground):
    floor = Paving(frame, ground)
    for name, opening, ceiling in specs:
        if name == "gallery":
            gallery(g, floor, opening, ceiling)
        else:
            inside(g, floor, name, opening, ceiling)
    fronts(g, floor)
    timber(g, floor, (7.111, -0.679), (6.418, 7.197))
    timber(g, floor, (6.914, 7.26), (6.536, 11.848))
    timber(g, floor, (4.315, 12.193), (4.073, 16.819))
    garden(g, floor, courts)
    cafes(g, floor)


def shrub(g, u, v, h, r, s, phase, colour):
    # Irregular leafy crowns above the stone rims. Low plants are a
    # visual detail. The high trees remain the original IGN instances.
    lower = circle((u, v), r * 0.63, 7, phase)
    middle = circle((u, v), r, 7, phase + 0.16)
    upper = circle((u + 0.05, v), r * 0.56, 7, phase + 0.35)
    rings = [
        [
            (x, z, h + s * (height + 0.089 * sin(k * 2.7 + phase)))
            for k, (x, z) in enumerate(ring)
        ]
        for ring, height in [(lower, 0.06), (middle, 0.49), (upper, 0.89)]
    ]
    mat = (0, colour)
    for k in range(7):
        for a, b in pairwise(rings):
            g.quad(a[k - 1], a[k], b[k], b[k - 1], mat, CLOSE)
        g.tri(rings[2][k - 1], rings[2][k], (u, v, h + s * 1.03), mat, CLOSE)


def pot(g, floor, u, v, tall, phase):
    y = floor(u, v)
    g.box(
        u - 0.387,
        v - 0.387,
        u + 0.387,
        v + 0.387,
        y - 0.094,
        y + 0.502,
        TIMBER,
        FAR,
        cap=(0, (93, 75, 56)),
    )
    for k in np.arange(-0.33, 0.37, 0.11):
        for i in (-1, 1):
            t = 0.383 * i
            g.beam(
                (u + k, v + t, y + 0.036),
                (u + k, v + t, y + 0.55),
                0.091,
                WOOD,
                CLOSE,
                ends=True,
            )
            g.beam(
                (u + t, v + k, y + 0.036),
                (u + t, v + k, y + 0.55),
                0.091,
                WOOD,
                CLOSE,
                ends=True,
            )
    for k in range(3 if tall else 1):
        a = k * 2.091 + phase
        r = 0.212 if tall else 0
        x, z = u + cos(a) * r, v + sin(a) * r
        if tall:
            g.beam(
                (x, z, y + 0.44),
                (x, z, y + 1.66 + 0.23 * k),
                0.029,
                (0, (117, 119, 72)),
                CLOSE,
            )
        shrub(
            g,
            x,
            z,
            y + (0.76 if tall else 0.44),
            0.328 if tall else 0.435,
            0.831 + 0.34 * k if tall else 0.52,
            a,
            [(76, 109, 66), (93, 126, 69), (113, 133, 78)][k],
        )
    if not tall:
        for i in range(5):
            a = phase + i * 2 * pi / 5
            cx, cz = u + cos(a) * 0.209, v + sin(a) * 0.209
            g.post(
                (cx, cz),
                0.053,
                y + 0.887,
                y + 0.966,
                (0, (235, 194 if i % 2 else 123, 148)),
                TRIM,
                5,
            )


def garden(g, floor, courts):
    for j, bed in enumerate(courts.gardens):
        for a, b in pairwise(bed.buffer(-0.095, quad_segs=2).exterior.coords):
            g.beam(
                (*a, floor(*a) + 0.071),
                (*b, floor(*b) + 0.071),
                0.184,
                STONE,
                FAR,
                0.19,
            )
        border = bed.buffer(-0.58)
        n = round(border.length / 1.26)
        for k in range(n):
            x, z = border.exterior.interpolate(k / n, normalized=True).coords[0]
            y = floor(x, z)
            shrub(
                g,
                x,
                z,
                y - 0.028,
                0.47 + 0.091 * cos(k),
                0.43 + 0.087 * sin(k * 2.7),
                k * 1.22,
                [(103, 124, 80), (134, 117, 72), (99, 111, 71), (125, 137, 81)][
                    (k + j) % 4
                ],
            )
    # Narrow shrub border beside the old timber-fronted passage.
    for i in range(9):
        x, z = -1.53 - 0.064 * i, -2.62 - 0.789 * i
        shrub(
            g,
            x,
            z,
            floor(x, z) - 0.059,
            0.417,
            0.71 + 0.108 * sin(i),
            i,
            [(101, 67, 61), (77, 100, 51), (72, 92, 55)][i % 3],
        )
    for i, (x, z, tall) in enumerate(
        [
            (5.89, 1.22, True),
            (5.83, 2.1, True),
            (5.76, 2.98, True),
            (4.97, 11.06, True),
            (-0.53, 16.53, False),
            (-3.55, 15.92, True),
            (-31.25, 8.35, False),
            (-26.23, 7.87, False),
            (-18.05, 10.47, True),
            (-12.72, 6.03, False),
            (-5.53, 5.48, True),
            (-33.81, -18.68, False),
            (-41.92, -18.92, True),
            (-30.38, -1.47, False),
            (-45.1, -8.19, False),
        ]
    ):
        pot(g, floor, x, z, tall, i * 0.33)


def table(g, floor, u, v, orientation, colour):
    y = floor(u, v)
    g.post((u, v), 0.147, y - 0.047, y + 0.047, IRON, FAR, 7)
    g.post((u, v), 0.043, y + 0.038, y + 0.69, IRON, FAR, 6)
    g.post((u, v), 0.35, y + 0.69, y + 0.742, colour, FAR, 12)
    # Pairs of chairs with crossed feet and slatted backs.
    for side in (-1, 1):

        def p(x, z, h, side=side):
            x = side * (x + 0.588)
            return (
                u + x * cos(orientation) - z * sin(orientation),
                v + x * sin(orientation) + z * cos(orientation),
                h,
            )

        level = floor(*p(0, 0, 0)[:2])
        g.solid(
            [
                p(i * 0.19, j * 0.213, 0)[:2]
                for i, j in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
            ],
            level + 0.41,
            level + 0.454,
            WOOD,
            FAR,
        )
        for z in (-0.185, 0.185):
            for i in (-1, 1):
                g.beam(
                    p(0.178 * i, z, level - 0.047),
                    p(-0.171 * i, z, level + 0.424),
                    0.035,
                    IRON,
                    CLOSE,
                )
            g.beam(
                p(0.17, z, level + 0.44), p(0.227, z, level + 0.832), 0.034, IRON, FAR
            )
        for i in range(2):
            h = level + 0.697 + i * 0.108
            g.beam(
                p(0.208 + i * 0.013, -0.225, h),
                p(0.208 + i * 0.013, 0.225, h),
                0.055,
                WOOD,
                FAR,
                0.081,
            )


def cafes(g, floor):
    # A small canopy sits against the wall to the north of the Rabelais
    # east portal. Leave the entire axial path and its drains free.
    u, v = -28.63, 10.32
    y = floor(u, v)
    corners = [
        (u + i * 2.048, v + j * 1.89) for i, j in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
    ]
    top = y + 2.42
    crown = (u, v, top + 0.827)
    for a, b in sides(corners):
        g.beam((*a, floor(*a) - 0.041), (*a, top + 0.01), 0.059, ENAMEL, FAR)
        g.wall(a, b, top - 0.187, top, CLOTH, FAR)
        g.tri((*b, top), (*a, top), crown, CLOTH, FAR)
        g.beam((*a, top), crown, 0.036, ENAMEL, MID)
        g.beam((*a, top - 0.143), (*b, top - 0.143), 0.053, ENAMEL, CLOSE)
    for x, z, d, col in [
        (-29.62, 9.52, 0.11, RED),
        (-27.66, 9.44, -0.13, BRONZE),
        (-28.71, 11.23, 0.03, TEAL),
        (-10.08, 4.91, 0.039, ENAMEL),
        (-8.13, 5.02, 0.083, ENAMEL),
        (-6.19, 5.31, 0.10, ENAMEL),
        (-13.01, 7.78, 1.67, ENAMEL),
        (-13.23, 10.11, 1.69, ENAMEL),
    ]:
        table(g, floor, x, z, d, col)
