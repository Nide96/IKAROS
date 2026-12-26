"""Street fronts, coffered vestibules, the Chopin / Grévin landing and two elbows."""

from itertools import pairwise
from math import cos, sin, pi
import numpy as np
import shapely as sh
from paris_boulevards_boutiques import boutiques
from paris_boulevards_haut import nave
from paris_halles_mesh import (
    Mesh,
    STONE,
    LIME,
    SHADE,
    IRON,
    GLASS,
    FAR,
    CLOSE,
    TRIM,
    ZINC,
)
from paris_montorgueil_marche import _letters

IVORY = (0, (234, 219, 192))
GILT = (49, (219, 175, 95))
MAHOGANY = (48, (96, 56, 35))
ROUGE = (48, (157, 31, 24))
BROWN = (48, (63, 38, 26))
INK = (0, (31, 37, 43))
BULB = (14, (244, 207, 148))


def place(g, source, transform):
    for reach, faces in source.batches.items():
        p = np.array([face[0] for face in faces], float)
        transform(p)
        g.batches[reach].extend((pts, *face[1:]) for pts, face in zip(p, faces))


def entrance(g, f, end):
    origin, slope = f.fronts[end]
    s = end * 2 - 1
    w = f.width
    i = f.index
    title = getattr(f, "title", [
        "PASSAGE DES PANORAMAS",
        "PASSAGE JOUFFROY",
        None,
        "PASSAGE JOUFFROY",
        "PASSAGE VERDEAU",
        "PASSAGE VERDEAU",
    ][i])
    h = 4.23 if i == 1 else f.soffit
    face = Mesh(lambda p: p)
    shaft = (21, (145, 144, 142)) if i == 0 and end else LIME
    for side in (-1, 1):
        m = side * (w + 0.207)
        face.box(-0.16, m - 0.22, 0.19, m + 0.22, -0.13, h + 0.09, shaft)
        for low, top, r, mat in [
            (-0.08, 0.54, 0.27, SHADE),
            (0.54, 0.65, 0.295, STONE),
            (h - 0.24, h - 0.13, 0.26, STONE),
            (h - 0.13, h, 0.294, LIME),
        ]:
            face.box(-0.075, m - r, 0.289, m + r, low, top, mat, bottom=True)
        for dv in (-0.123, -0.041, 0.041, 0.123):
            face.beam(
                (0.197, m + dv, 0.72), (0.197, m + dv, h - 0.29), 0.032, IVORY, CLOSE
            )
        if i in (0, 1, 3):
            face.beam((0.21, m, 2.77), (0.51, m, 2.94), 0.057, IRON, CLOSE)
            face.box(
                0.398, m - 0.106, 0.622, m + 0.106, 2.92, 3.35, BULB, CLOSE, bottom=True
            )
            for y in (2.92, 3.35):
                face.box(
                    0.36, m - 0.15, 0.66, m + 0.15, y - 0.032, y + 0.032, IRON, CLOSE
                )
    # The projecting lintel has its own underside below the vestibule ceiling.
    face.box(-0.21, -w - 0.48, 0.26, w + 0.48, h - 0.018, h + 0.5, STONE, bottom=True)
    face.box(-0.12, -w - 0.57, 0.385, w + 0.57, h + 0.484, h + 0.64, LIME, bottom=True)
    for v in np.linspace(-w - 0.24, w + 0.24, 15):
        face.box(
            0.243,
            v - 0.052,
            0.344,
            v + 0.052,
            h + 0.421,
            h + 0.501,
            IVORY,
            CLOSE,
            bottom=True,
        )
    _letters(face, title, 0.272, 0, h + 0.222, 2 * w + 0.73, 0.066, CLOSE, INK)
    if i in (1, 3):
        # Curved soffit at the two ends of Jouffroy.
        span = [
            (w * cos(t), h - 0.048 - 1.11 * (1 - sin(t)))
            for t in np.linspace(0, pi, 25)
        ]
        for (v, y), (q, z) in pairwise(span):
            face.quad((0.09, v, y), (0.09, q, z), (0.09, q, h), (0.09, v, h), LIME)
            face.quad((-0.2, q, z), (-0.2, v, y), (-0.2, v, h), (-0.2, q, h), STONE)
            face.quad((0.09, q, z), (0.09, v, y), (-0.2, v, y), (-0.2, q, z), SHADE)
            face.beam((0.12, v, y), (0.12, q, z), 0.081, LIME, FAR)
    elif i in (4, 5):
        face.box(-0.055, -w, 0.064, w, h - 0.56, h, INK, bottom=True)
        _letters(face, title, 0.079, 0, h - 0.172, 2 * w - 0.215, 0.05, CLOSE, IVORY)
        _letters(
            face,
            "FAUBOURG MONTMARTRE" if not end else "GRANGE BATELIÈRE",
            0.079,
            0,
            h - 0.418,
            2 * w - 0.53,
            0.036,
            CLOSE,
            IVORY,
        )

    def orient(p):
        p[:, :, 1] *= s
        p[:, :, 0] = origin + p[:, :, 1] * slope + s * p[:, :, 0]

    place(g, face, orient)


def vestibule(g, f, end):
    origin, slope = f.fronts[end]
    w, h = f.width, f.soffit
    a = f.glass[end]
    # At Verdeau the passage continues under the faubourg corner.
    for sign in (-1, 1):
        v = w * sign
        u = origin + v * slope
        g.wall((u, v), (f.shop[end], v), -0.12, 3.35, STONE)
        for x, z in pairwise(
            [u, *[t for t in f.us[1:-1] if min(u, a) < t < max(u, a)], a]
        ):
            g.wall((x, v), (z, v), 3.35, h, LIME)
            g.beam((x, 0.985 * v, 3.44), (z, 0.985 * v, 3.44), 0.08, GILT, CLOSE)
    # The Panoramas axis changes very slightly at Galerie Montmartre.
    cuts = (
        [origin] + [t for t in f.us[1:-1] if min(a, origin) < t < max(a, origin)] + [a]
    )
    for j, (u, v) in enumerate(pairwise(cuts)):
        skew = 0 if j else slope * w
        g.quad((u - skew, -w, h), (v, -w, h), (v, w, h), (u + skew, w, h), IVORY)
    stations = np.linspace(origin, a, max(2, round(abs(a - origin) / 2.86) + 1))
    for j, (x, z) in enumerate(pairwise(stations)):
        u = (x + z) * 0.5
        g.beam((u, -w, h - 0.067), (u, w, h - 0.067), 0.109, STONE, FAR)
        g.beam((u, 0, h - 0.1), (u, 0, h - 0.46), 0.026, IRON, CLOSE)
        g.post((u, 0), 0.146, h - 0.68, h - 0.43, BULB, FAR)
        g.post((u, 0), 0.173, h - 0.43, h - 0.39, IRON, CLOSE)
        g.post((u, 0), 0.152, h - 0.715, h - 0.68, GILT, CLOSE)


def doors(g, hotel):
    # Built facing local +u. Frame, transom and lettering stay in front
    # of the surrounding wall. The two doors are deliberately shut.
    oak = BROWN if hotel else ROUGE
    w = 1.69
    g.box(-0.08, -w, 0.036, w, 0, 4.59, oak)
    for s in (-1, 1):
        v = s * 1.41
        g.box(0.024, v - 0.12, 0.167, v + 0.12, 0.03, 2.96, MAHOGANY if hotel else GILT)
        for y in (0.16, 2.7):
            g.box(0.08, v - 0.18, 0.208, v + 0.18, y, y + 0.094, GILT, CLOSE)
        v = s * 0.58
        g.wall(
            (0.06, v - 0.54),
            (0.06, v + 0.54),
            0.18,
            2.52,
            GLASS if hotel else (0, (76, 22, 25)),
        )
        g.beam((0.1, s * 0.12, 0.91), (0.1, s * 0.12, 1.52), 0.042, GILT, CLOSE)
        if hotel:
            g.beam(
                (0.075, v - 0.56, 1.97), (0.075, v + 0.56, 1.97), 0.042, MAHOGANY, CLOSE
            )
            g.post((0.32, s * 1.39), 0.204, 0, 0.49, IRON, FAR)
            for t in np.linspace(0, 2 * pi, 9, endpoint=False):
                g.beam(
                    (0.32, s * 1.39, 0.45),
                    (
                        0.32 + 0.233 * cos(t),
                        s * 1.39 + 0.233 * sin(t),
                        1 + 0.2 * cos(3 * t),
                    ),
                    0.119,
                    (0, (52, 94, 57)),
                    CLOSE,
                )
    g.box(0.012, -w, 0.214, w, 2.78, 3.38, oak, bottom=True)
    _letters(
        g,
        "HÔTEL CHOPIN" if hotel else "MUSÉE GRÉVIN",
        0.229,
        0,
        3.067,
        2.94,
        0.075,
        CLOSE,
        IVORY if hotel else GILT,
    )
    for y in (2.79, 3.33):
        g.beam((0.231, -w, y), (0.231, w, y), 0.033, GILT, CLOSE)
    g.wall((0.05, -1.62), (0.05, 1.62), 3.44, 4.56, IVORY)
    if hotel:
        for i in (-1, 0, 1):
            v = i * 0.348
            g.wall((0.09, v - 0.134), (0.09, v + 0.134), 3.51, 4.46, GLASS)
            for k in range(1, 4):
                g.beam(
                    (0.1, v - 0.14, 3.52 + 0.22 * k),
                    (0.1, v + 0.14, 3.52 + 0.22 * k),
                    0.023,
                    IVORY,
                    CLOSE,
                )
    else:
        # Painted and gilded proscenium, stylised medallions.
        for i in range(-2, 3):
            v = i * 0.57
            g.beam((0.09, v, 3.49), (0.09, v, 4.49), 0.066, GILT, CLOSE)
            for a, b in pairwise(np.linspace(0, 2 * pi, 17)):

                def point(t):
                    return 0.14, v + 0.225 * cos(t), 4 + 0.413 * sin(t)

                g.tri(
                    (0.14, v, 4.0),
                    point(a),
                    point(b),
                    [ROUGE, GLASS, MAHOGANY][abs(i)],
                    CLOSE,
                )
                g.beam(point(a), point(b), 0.025, GILT, CLOSE)


def landing(g, f):
    top = f.length + 1.68
    hotel = Mesh(lambda p: p)
    doors(hotel, True)

    def front(p):
        p[:, :, 0] = top - p[:, :, 0]
        p[:, :, 1] *= -1

    place(g, hotel, front)
    museum = Mesh(lambda p: p)
    doors(museum, False)

    def side(p):
        p[:, :, 0], p[:, :, 1] = (
            f.length + p[:, :, 1].copy(),
            f.width - p[:, :, 0].copy(),
        )

    place(g, museum, side)
    g.wall((top, -f.width), (top, f.width), -0.16, f.soffit, STONE)
    g.wall((f.shop[1], f.width), (top, f.width), -0.15, f.soffit, MAHOGANY)
    g.quad(
        (f.glass[1], -f.width, f.soffit),
        (top, -f.width, f.soffit),
        (top, f.width, f.soffit),
        (f.glass[1], f.width, f.soffit),
        IVORY,
    )


def stairs(g, f):
    # Real risers belong to the ground mesh. The post feet meet its treads.
    def hand(u):
        return u, 0, f.floor(u) + 0.883

    for j in range(6):
        u = 3.35 + j * 0.72
        g.post((u, 0), 0.032, f.floor(u) - 0.042, f.floor(u) + 0.882, IRON, FAR)
        g.post((u, 0), 0.048, f.floor(u) + 0.77, f.floor(u) + 0.858, GILT, CLOSE)
    g.strips([hand(u) for u in (2.94, 3.35, 6.95, 7.36)], 0.081, MAHOGANY, FAR)
    for u in (2.94, 7.36):
        g.post((u, 0), 0.069, f.floor(u) + 0.822, f.floor(u) + 0.93, GILT, CLOSE)
    for a, b in pairwise([1.66, 3.35, 6.95, 8.52]):
        for s in (-1, 1):
            v = f.width * s
            g.beam(
                (a, v * 0.945, f.floor(a) + 0.98),
                (b, v * 0.945, f.floor(b) + 0.98),
                0.047,
                GILT,
                FAR,
            )
    for x in (2.7, 5.2, 7.69):
        g.beam(
            (x, -1.52, f.floor(x) + 4.47),
            (x, 1.52, f.floor(x) + 4.47),
            0.1,
            MAHOGANY,
            FAR,
        )
        g.post((x, 0), 0.148, f.floor(x) + 4.19, f.floor(x) + 4.42, BULB, FAR)


def crossing(f, v, q, r):
    # Intersection of the two longitudinal walls, in station coordinates of f.
    a, b = f.local(q.world([[0, r], [1, r]]))
    return a[0] + (v - a[1]) * (b[0] - a[0]) / (b[1] - a[1])


def engraving(g, w, h, edition):
    """Small framed prints. Outer edge at x=0, image looks towards +x."""
    paper = (0, (228, 205, 158))
    sky = (0, [(150, 157, 150), (192, 145, 111), (146, 172, 174)][edition % 3])

    def rect(x, a, b, lo, hi, mat):
        g.wall((x, a), (x, b), lo, hi, mat, CLOSE)

    rect(0.015, -w, w, -h, h, BROWN)
    rect(0.027, -w + 0.025, w - 0.025, -h + 0.025, h - 0.025, GILT)
    rect(0.035, -w + 0.045, w - 0.045, -h + 0.045, h - 0.045, paper)
    a = w - 0.096
    b = h - 0.12
    rect(0.042, -a, a, -b, b, sky)
    # Quais, rooftops and a bridge over the Seine. Vary each composition.
    count = 9 if w < 0.6 else 21
    for i in range(count):
        v = a * (2 * i / count - 1)
        u = a * (2 * (i + 1) / count - 1)
        y = b * (0.13 + 0.078 * ((i * i + 17 * i + edition * 3) % 6))
        rect(0.048, v, u, -b * 0.21, y, MAHOGANY)
        g.tri(
            (0.048, v, y),
            (0.048, u, y),
            (0.048, (v + u) * 0.5, y + b * (0.45 if i == count // 3 else 0.11)),
            MAHOGANY,
            CLOSE,
        )
    rect(0.055, -a, a, -b * 0.23, -b * 0.13, INK)
    for i in range(3):
        m = a * (i - 1) * 2 / 3
        for t, k in pairwise(np.linspace(0, pi, 9)):

            def edge(angle):
                return 0.055, m + a * 0.33 * cos(angle), b * (-0.57 + 0.32 * sin(angle))

            p, q = edge(t), edge(k)
            g.quad(p, q, (0.055, q[1], -b * 0.23), (0.055, p[1], -b * 0.23), INK, CLOSE)
        rect(0.058, m - 0.2 * a, m + 0.19 * a, -b * 0.79, -b * 0.74, paper)


def landing_sign(g, f, n):
    # View from the top of the stairs, facing the west wall of Jouffroy.
    frame = Mesh(lambda p: p)
    engraving(frame, 1.53, 0.68, 1)
    frame.wall((0.031, -1.62), (0.031, 1.62), 0.82, 1.27, INK)
    _letters(frame, "PASSAGE JOUFFROY", 0.042, 0, 1.05, 3.0, 0.043, CLOSE, GILT)
    _letters(
        frame,
        "RUE DE LA GRANGE BATELIÈRE",
        0.049,
        0.18,
        -0.97,
        2.77,
        0.024,
        CLOSE,
        IVORY,
    )
    for y in (0.832, 1.254):
        frame.beam((0.047, -1.62, y), (0.047, 1.62, y), 0.02, GILT, CLOSE)
    for y in (-1.069, -0.871):
        frame.beam((0.054, -1.32, y), (0.054, -1.5, -0.97), 0.032, GILT, CLOSE)
    frame.beam((0.054, -1.21, -0.97), (0.054, -1.5, -0.97), 0.03, GILT, CLOSE)

    def orient(p):
        x, v = p[:, :, 0].copy(), p[:, :, 1].copy()
        p[:, :, :2] = f.local(n.world(np.stack([0.3 - v, -n.width + x], -1)))
        p[:, :, 2] += f.high + 1.69

    place(g, frame, orient)


def elbow(arcs):
    # Work in the horizontal frame of the stairs. Both returns are oblique.
    j, f, n = arcs[1:4]
    g = Mesh(f.world)
    stairs(g, f)
    landing_sign(g, f, n)
    sides = []
    for s in (-1, 1):
        v = f.width * s
        l = crossing(f, v, j, -j.width)
        r = crossing(f, v, n, n.width * s)
        a, b = f.local(j.world([[j.shop[1], -j.width], [j.length + 1.68, -j.width]]))
        c = f.local(n.world([n.shop[0], n.width * s]))
        d = f.local(n.world([n.glass[0], n.width * s]))
        e = (l, v)
        h = (r, v)
        start = b if s > 0 else a
        g.wall(start, e, j.high - 0.22, j.high + j.soffit + 0.025, LIME)
        g.wall(h, c, n.low - 0.2, n.low + 3.35, MAHOGANY)
        g.wall(h, d, n.low + 3.35, n.low + n.soffit, LIME)
        path = [e, (3.35, v), (6.95, v), h]
        for p, q in pairwise(path):

            def wall_point(x, height, shift=0):
                return x[0], x[1] - s * shift, float(f.floor(x[0])) + height

            for low, high, mat in [
                (-0.22, 0.47, MAHOGANY),
                (0.47, 2.77, GLASS),
                (2.77, 3.35, BROWN),
                (3.35, 4.62, LIME),
            ]:
                g.quad(
                    wall_point(p, low),
                    wall_point(q, low),
                    wall_point(q, high),
                    wall_point(p, high),
                    mat,
                )
            for y in (0.49, 2.78, 3.34):
                g.beam(
                    wall_point(p, y, 0.02), wall_point(q, y, 0.02), 0.046, GILT, CLOSE
                )
            posts = np.linspace(p[0], q[0], 1 + max(1, round((q[0] - p[0]) / 1.03)))
            for i, (before, after) in enumerate(pairwise(posts)):
                if after > 8.80 or (i % 2 and len(posts) > 2):
                    continue
                frame = Mesh(lambda p: p)
                engraving(
                    frame,
                    min(0.35, (after - before) * 0.37),
                    0.445,
                    i + int(before) + s,
                )
                center = (before + after) * 0.5

                def orient(x):
                    x[:, :, 0], x[:, :, 1] = (
                        center + s * x[:, :, 1].copy(),
                        v - s * x[:, :, 0].copy(),
                    )
                    x[:, :, 2] += f.floor(center) + 1.773

                place(g, frame, orient)
            for u in posts[:-1]:
                g.beam(
                    wall_point((u, v), 0, 0.05),
                    wall_point((u, v), 3.35, 0.05),
                    0.096,
                    MAHOGANY,
                    FAR,
                )
        sides.append((start, *path, d))
    # Three ceiling sections leave the full height of the first nave open.
    for left, right in ((0, 3), (2, 4), (3, 6)):
        outline = list(sides[0][left:right]) + list(reversed(sides[1][left:right]))
        if left == 0:
            outline = [tuple(f.local(j.world([j.glass[1], -j.width]))), *outline[1:]]
        g.slab(
            sh.Polygon(outline),
            lambda u, v: f.floor(u) + f.soffit,
            IVORY,
            underside=True,
        )
    return g


def exit_hall(arcs):
    v, f = arcs[4:]
    g = Mesh(f.world)
    ends = []
    for s in (-1, 1):
        w = f.width * s
        m = crossing(f, w, v, s * v.width)
        a, b = f.local(v.world([[v.glass[1], s * v.width], [v.shop[1], s * v.width]]))
        o, skew = f.fronts[1]
        end = o + w * skew
        g.wall(b, (m, w), v.high - 0.22, v.high + 3.35, MAHOGANY)
        g.wall(a, (m, w), v.high + 3.35, v.floor(v.glass[1]) + v.soffit, IVORY)
        for low, high, mat in [
            (-0.12, 0.55, SHADE),
            (0.55, 3.2, LIME),
            (3.2, f.soffit, STONE),
        ]:
            g.quad(
                (m, w, f.low + low),
                (end, w, f.high + low),
                (end, w, f.high + high),
                (m, w, f.low + high),
                mat,
            )
        for u in (1.7, 4.5, 7.3):
            y = f.floor(u)
            g.beam((u, w * 0.975, y), (u, w * 0.975, y + 4.51), 0.14, STONE, FAR)
            left = max(m + 0.12, u - 1.94)
            g.wall(
                (left, w * 0.992), (u - 0.18, w * 0.992), y + 0.69, y + 2.86, MAHOGANY
            )
            g.wall(
                (left + 0.09, w * 0.985),
                (u - 0.27, w * 0.985),
                y + 0.78,
                y + 2.77,
                GLASS,
            )
            for h in (1.03, 1.52, 2.01):
                g.beam(
                    (left + 0.10, w * 0.968, y + h),
                    (u - 0.28, w * 0.968, y + h),
                    0.047,
                    GILT,
                    CLOSE,
                )
        ends.append(
            [
                (*a, v.floor(v.glass[1]) + v.soffit),
                (m, w, f.low + f.soffit),
                (end, w, f.high + f.soffit),
            ]
        )
    for i in range(2):
        g.quad(ends[0][i], ends[0][i + 1], ends[1][i + 1], ends[1][i], IVORY)
    for u in (1.7, 4.5, 7.3):
        y = f.floor(u) + f.soffit
        g.beam((u, -f.width, y - 0.08), (u, f.width, y - 0.08), 0.175, MAHOGANY, FAR)
        g.post((u, 0), 0.17, y - 0.48, y - 0.18, BULB, FAR)
    return g


def galleries(arcs):
    for f in arcs:
        if f.index == 2:
            continue
        g = Mesh(lambda p: p)
        if f.glass:
            boutiques(g, f)
            nave(g, f)
        for end in f.fronts:
            entrance(g, f, end)
            if f.glass:
                vestibule(g, f, end)
        if f.index == 1:
            landing(g, f)
        out = Mesh(f.world)

        def lift(p):
            p[:, :, 2] += f.floor(p[:, :, 0])

        place(out, g, lift)
        yield out
    yield elbow(arcs)
    yield exit_hall(arcs)
