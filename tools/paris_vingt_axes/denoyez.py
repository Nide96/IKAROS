"""Original paint for rue Dénoyez. A single cut surface rather than layered decals."""

import random

import numpy as np
import shapely as s
from paris_halles_mesh import Mesh
from paris_montorgueil_marche import TYPE, _letters
from shapely import affinity as af

INK = (35, 29, 47)
CHALK = (241, 222, 181)
SUN = (235, 159, 47)
RUST = (195, 59, 51)
BLUE = (54, 95, 159)
MINT = (62, 183, 166)
PINK = (204, 74, 106)
TEAL = (34, 84, 99)
SETS = [
    (TEAL, MINT, SUN, RUST),
    (RUST, SUN, BLUE, PINK),
    (BLUE, PINK, MINT, SUN),
    (INK, SUN, RUST, MINT),
    (TEAL, PINK, SUN, MINT),
]


def strokes(word):
    # Forward-slanting compressed caps in a single large throw-up.
    paths = []
    for i, char in enumerate(word):
        for line in TYPE[char]:
            pts = [
                ((int(p[0]) + 4.1 * i) * 0.225 + int(p[1]) * 0.055, int(p[1]) * 0.29)
                for p in line.split()
            ]
            paths.append(s.LineString(pts))
    return s.union_all(paths)


def mural(g, width, height, seed, avoid=()):
    rng = random.Random(seed)
    dark, accent, contrast, light = SETS[seed % len(SETS)]
    bounds = s.box(0, -0.13, width, height)
    layers = [(bounds, dark)]

    def dab(shape, color):
        layers.append((shape, color))

    def disk(x, y, r):
        return s.Point(x, y).buffer(r, quad_segs=5)

    # Overpaint from several generations remains visible at the edges.
    for i in range(round(2.4 * width)):
        x, y = rng.uniform(0, width), rng.uniform(0, height)
        c = rng.choice((INK, accent, contrast, light, dark))
        if i % 4:
            dab(disk(x, y, rng.uniform(0.14, 0.74)), c)
        else:
            dab(s.Polygon([(x - 1, y + 1), (x + 0.8, y + 0.18), (x, y - 0.5)]), c)
    variant = rng.randrange(9)
    while variant in avoid and len(avoid) < 9:
        variant = (variant + 1) % 9
    x = width * 0.5
    if variant == 1:
        # Pale moon above a continuous cut-paper skyline.
        dab(disk(x - 0.51, 1.81, 0.78), CHALK)
        for ii in range(round(width * 1.9) + 1):
            d = ii * 0.54
            h = rng.uniform(0.45, 1.3)
            dab(s.box(d - 0.06, -0.2, d + 0.54, h), INK)
            dab(
                s.Polygon(
                    [(d - 0.06, h - 0.06), (d + 0.33, h + 0.32), (d + 0.54, h - 0.06)]
                ),
                INK,
            )
            for k in range(2):
                dab(
                    s.box(d + 0.08 + 0.24 * k, h - 0.29, d + 0.19 + 0.24 * k, h - 0.08),
                    rng.choice((SUN, accent, light)),
                )
    elif variant == 2:
        # Swallow with angular wings.
        points = [
            (-1.65, 1.82),
            (-1.28, 1.9),
            (-0.49, 1.91),
            (0.65, 2.77),
            (0.35, 2.02),
            (0.12, 1.67),
            (0.95, 1.29),
            (1.61, 1.52),
            (1.15, 0.88),
            (1.5, 0.51),
            (0.77, 0.85),
            (0.3, 1.14),
            (0.39, 0.66),
            (0.69, 0.31),
            (-0.42, 0.97),
            (-0.95, 1.5),
        ]
        shape = s.Polygon([(x + sx, y) for sx, y in points])
        dab(shape.buffer(0.092), CHALK)
        dab(shape, INK)
        dab(disk(x - 1.11, 1.78, 0.057), CHALK)
        dab(s.Polygon([(x - 0.11, 1.39), (x + 0.79, 1.14), (x + 0.38, 1.11)]), RUST)
    elif variant == 3:
        # Screen-printed flower heads.
        for j in range(3):
            cx = x + (j - 1) * width * 0.299
            h = rng.uniform(1.05, 2.18)
            dab(s.box(cx - 0.035, 0, cx + 0.035, h), INK)
            for i in range(7):
                theta = 2 * np.pi * i / 7
                dab(
                    disk(cx + 0.345 * np.cos(theta), h + 0.345 * np.sin(theta), 0.191),
                    (CHALK, light, accent)[j],
                )
            dab(disk(cx, h, 0.213), INK)
            dab(disk(cx, h, 0.117), SUN)
    elif variant == 4:
        # A cat following a painted paper plane.
        dab(disk(x - 0.56, 1.37, 0.708), INK)
        for sign in (-1, 1):
            cx = x - 0.56 + sign * 0.514
            dab(
                s.Polygon(
                    [(cx - 0.23, 1.65), (cx + 0.23, 1.65), (cx + 0.103 * sign, 2.43)]
                ),
                INK,
            )
            dab(disk(x - 0.56 + sign * 0.29, 1.49, 0.157), SUN)
            dab(disk(x - 0.497 + sign * 0.29, 1.524, 0.083), INK)
            for j in (0, 1, 2):
                dab(
                    s.LineString(
                        [
                            (x - 0.56 + sign * 0.278, 1.18),
                            (x - 0.56 + sign * 1.03, 1.42 - 0.16 * j),
                        ]
                    ).buffer(0.015),
                    CHALK,
                )
        dab(s.Polygon([(x + 0.47, 1.93), (x + 1.62, 2.42), (x + 0.86, 1.64)]), CHALK)
        dab(s.Polygon([(x + 0.69, 1.76), (x + 1.62, 2.42), (x + 0.86, 1.64)]), BLUE)
    elif variant == 5:
        # A fan of angular rays meets the stylised sun.
        cx = rng.uniform(0.31, 0.69) * width
        for j in range(11):
            a = 2 * np.pi * j / 11
            dab(
                s.Polygon(
                    [
                        (cx, 1.41),
                        (cx + width * np.cos(a), 1.41 + width * np.sin(a)),
                        (
                            cx + width * np.cos(a + 0.235),
                            1.41 + width * np.sin(a + 0.235),
                        ),
                    ]
                ),
                light,
            )
        for r, c in [(0.94, INK), (0.81, SUN), (0.62, RUST)]:
            dab(disk(cx, 1.41, r), c)
    elif variant == 0:
        # Gaze of an owl on the walls of the eastern slope.
        x = width * 0.5
        for direction in (-1, 1):
            cx = x + direction * 0.698
            for r, c in ((0.73, INK), (0.625, CHALK), (0.47, accent), (0.318, INK)):
                dab(disk(cx, 1.48, r), c)
            dab(disk(cx - 0.114, 1.63, 0.085), CHALK)
            dab(
                s.Polygon(
                    [
                        (x, 1.67),
                        (x + 1.66 * direction, 2.52),
                        (x + 0.34 * direction, 2.17),
                    ]
                ),
                INK,
            )
            dab(
                s.Polygon([(x, 1.41), (x + 0.25 * direction, 1.26), (x, 0.61)]),
                SUN if direction == 1 else RUST,
            )
            for i in range(3):
                px = x + direction * (0.17 + i * 0.285)
                dab(
                    s.Polygon([(px, 0.77), (px + direction * 0.22, 0.85), (px, 0.37)]),
                    light,
                )
    else:
        word = (
            rng.choice(["VOL", "ART", "XX", "AIR", "EST", "MUR", "VUE", "ICI", "RUE"])
            if width > 3.64
            else "XX"
        )
        path = strokes(word)
        dx = (width - path.bounds[2]) * 0.5
        path = af.translate(path, xoff=dx, yoff=0.86)
        for radius, color, x, y in (
            (0.273, CHALK, 0.09, -0.109),
            (0.226, INK, 0.05, -0.05),
            (0.131, accent, 0, 0),
            (0.044, CHALK, -0.033, 0.05),
        ):
            dab(af.translate(path, xoff=x, yoff=y).buffer(radius, quad_segs=3), color)
    # Thin paint drips and spray dots.
    for _ in range(round(width * 1.6)):
        x = rng.uniform(0.06, width - 0.06)
        y = rng.uniform(0.11, 0.77)
        c = rng.choice((accent, contrast, light, INK))
        dab(s.box(x - 0.015, y, x + 0.015, y + rng.uniform(0.09, 0.36)), c)
        dab(disk(x, y, 0.031), c)
        dab(disk(x - 0.13, y + 0.015, 0.048), c)
    # Quantised clipping means neighbouring colours share the same vertices.
    unpainted = s.set_precision(bounds, 0.006)
    colors = {}
    for shape, color in reversed(layers):
        paint = s.set_precision(shape, 0.006)
        overlap = s.intersection(unpainted, paint)
        if not overlap.is_empty:
            colors.setdefault(color, []).append(overlap)
            unpainted = s.difference(unpainted, paint)
    mirror = variant < 6 and rng.random() < 0.5
    for color, shapes in colors.items():
        patch = s.union_all(shapes)
        if mirror:
            patch = af.scale(patch, xfact=-1, origin=(x, 0))
        tris = s.get_parts(s.constrained_delaunay_triangles(patch))
        for tr in s.orient_polygons(tris):
            points = [(0.046, -x, y) for x, y in list(tr.exterior.coords)[:3]]
            g.tri(*points, (0, color), 95)
    return variant


def denoyez(m, chosen, catalog):
    total = panels = 0
    painted = []
    for a, b, t, u, r in m.faces:
        if r["nom"] != "Rue Dénoyez":
            continue
        length = np.linalg.norm(b - a)
        spans = s.LineString([(0.12, 0), (length - 0.12, 0)])
        for street, oid, kind, title, x, z, y, w, depth, _ in chosen:
            p = np.array([x, z])
            if abs((p - a) @ u) > 0.6:
                continue
            center = (p - a) @ t
            spans = spans.difference(
                s.box(center - w * 0.5 - 0.14, -1, center + w * 0.5 + 0.14, 1)
            )
        for piece in s.get_parts(spans):
            if piece.length < 3.12:
                continue
            start = piece.bounds[0]
            count = max(1, round(piece.length / 5.24))
            for j in range(count):
                width = piece.length / count
                p = a + t * (start + j * width)
                floors = [
                    m.ground.height(*(p + u * 0.16 + t * k))
                    for k in (0, width * 0.5, width)
                ]
                if min(floors) < 0 or max(floors) - min(floors) > 0.31:
                    continue
                floor = min(floors)
                height = min(
                    3.12,
                    r["base"]
                    + 1.11 * (r["haut"] - r["base"]) / r["etages"]
                    - floor
                    - 0.14,
                )
                if height < 2.34:
                    continue
                g = Mesh(lambda x: x)
                seed = round(p[0] * 1000) + round(p[1] * 100)
                midpoint = p + t * width * 0.5
                avoid = {k for pt, k in painted if np.linalg.norm(pt - midpoint) < 10}
                variant = mural(g, width, height, seed, avoid)
                painted.append((midpoint, variant))
                catalog.add(g, p, u, -t, floor, r["nom"], seed, "fresque")
                total += width
                panels += 1
    print("Dénoyez", panels, "fresques sur", round(total, 1), "m")


def neon(m, chosen, catalog):
    for street, oid, kind, title, x, z, y, w, depth, _ in chosen:
        if title != "AUX FOLIES":
            continue
        p = np.array([x, z])
        _, _, t, u, r = m.faces[m.frontage.nearest(s.Point(p))]
        h = np.clip(
            r["base"] + 1.14 * (r["haut"] - r["base"]) / r["etages"] - y - 0.111,
            2.875,
            3.415,
        )
        g = Mesh(lambda x: x)
        for v in np.linspace(-w * 0.45, w * 0.45, 5):
            g.box(0.118, v - 0.018, 0.152, v + 0.018, h + 0.02, h + 0.48, (0, INK), 95)
        for low in (0.115, 0.392):
            g.box(
                0.149,
                -w * 0.45,
                0.174,
                w * 0.45,
                h + low,
                h + low + 0.021,
                (0, INK),
                95,
            )
        _letters(
            g, title, 0.208, 0, h + 0.269, w * 0.95, 0.115, 95, (14, (239, 41, 38))
        )
        catalog.add(g, p, u, -t, y, street, oid, "néon")
