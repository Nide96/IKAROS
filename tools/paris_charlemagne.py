"""Enceinte Philippe-Auguste and the open-air Charlemagne sports ground.

Survey in metres, u towards rue Charlemagne and v towards rue des Jardins
Saint-Paul. The footprint follows OSM w56163088. Court layout interpreted
from the NP2F plan and street photographs, not a tracing of an image.
"""

from itertools import pairwise
from math import ceil, cos, hypot, pi, sin, tau

import numpy as np
import shapely as sh
from paris_guichets_sol import recut
from paris_halles import nearby
from paris_halles_mesh import CLOSE, FAR, GLASS, IRON, LIME, MID, STONE, TRIM, Mesh
from paris_industrial import lathe, pipe
from paris_rivedroite_survey import TEP

WHITE = (0, (234, 230, 212))
ENAMEL = (32, (221, 218, 206))
OCHRE = (0, (205, 164, 92))
WIRE = (24, (226, 227, 217), 243)
MORTAR = (21, (164, 148, 128))
ANCHOR = (32, (63, 69, 67))
NET_HEIGHT = 5.86
# Unfolded outer fence, with the recess at the public entrance left open.
FRONT = [
    (-63.72, 19.52),
    (-45.55, 21.5),
    (-36.74, 22.44),
    (-30.29, 23.08),
    (-26.58, 23.20),
    (-25.60, 23.25),
    (-23.41, 23.37),
    (-5.18, 24.24),
    (13.60, 24.81),
    (40.82, 25.65),
    (64.39, 26.36),
]
EXTENT = sh.Polygon(
    [
        (-58.30, -0.30),
        *FRONT,
        (64.79, 14.24),
        (64.56, 1.66),
        (62.08, -0.83),
        (2.57, -0.3),
        (-2.78, -0.36),
        (-25.36, -0.31),
    ]
)
SAND = (36, (195, 175, 148), 5)
LINE = (36, (249, 245, 232), 5)


def markings():
    """Cut paint into the paving so no coplanar decals shimmer at altitude."""
    strokes = []

    def line(*points):
        strokes.append(sh.LineString(points))

    def rectangle(x, z, a, c):
        strokes.append(sh.box(x, z, a, c).boundary)

    def circle(x, z, r):
        strokes.append(sh.Point(x, z).buffer(r, quad_segs=8).boundary)

    def penalty(x, z, r, side):
        line(
            *[
                (x + side * r * cos(a), z + r * sin(a))
                for a in np.linspace(-pi / 2, pi / 2, 25)
            ]
        )

    # Basketball and free throw lines at the rue de l'Ave-Maria end.
    rectangle(-54.59, 1.79, -28.51, 15.39)
    line((-41.55, 1.79), (-41.55, 15.39))
    circle(-41.55, 8.59, 1.81)
    for u, s in ((-54.59, 1), (-28.51, -1)):
        line((u, 6.12), (u + s * 5.8, 6.12), (u + s * 5.8, 11.06), (u, 11.06))
        circle(u + s * 5.8, 8.59, 1.81)
        penalty(u + s * 1.52, 8.59, 6.26, s)
        for z in (2.33, 14.85):
            line((u, z), (u + s * 1.52, z))
    # Racket sports. Two tramlines, service boxes and central net.
    rectangle(-20.67, 4.36, 3.04, 15.21)
    rectangle(-20.67, 5.63, 3.04, 13.94)
    rectangle(-15.27, 5.63, -2.36, 13.94)
    line((-15.27, 9.78), (-2.36, 9.78))
    # The north court has two opposing goals and arcs.
    rectangle(8.97, 1.17, 34.96, 15.06)
    line((21.96, 1.17), (21.96, 15.06))
    circle(21.96, 8.115, 2.77)
    for x, s in ((8.97, 1), (34.96, -1)):
        penalty(x, 8.115, 5.35, s)
        line((x + 5.88 * s, 7.88), (x + 5.88 * s, 8.36))
    for j in range(5):
        line((-22.26, 18.48 + j * 0.894), (52.51, 20.86 + j * 0.894))
    line((-22.26, 18.48), (-22.26, 22.056))
    for x in (47.4, 52.51):
        y = 18.48 + (x + 22.26) * 2.38 / 74.77
        line((x, y), (x, y + 3.576))
    # Circular play cage. Agility ladder with a slightly skewed axis.
    circle(45.12, 8.26, 6.49)
    for i in (-1, 1):
        line((40.08 - 0.2 * i, 7.27 + 0.79 * i), (50.16 - 0.2 * i, 9.25 + 0.79 * i))
    for f in np.linspace(0, 1, 13):
        x, z = 40.08 + f * 10.08, 7.27 + 1.98 * f
        line((x - 0.2, z + 0.79), (x + 0.2, z - 0.79))
    for i in range(6):
        circle(41.8 + 1.28 * i, 4.91 + 0.25 * i, 0.42)
    circle(45.04, 11.46, 1.48)
    return sh.union_all(
        [s.buffer(0.044, cap_style="square", join_style="mitre") for s in strokes]
    )


class Ground:
    def __init__(self, survey):
        self.extent = EXTENT
        # Snap the paint only. It avoids micron slivers at arc/line intersections
        # when world X is packed to float32. Never snap original tile seams.
        self.paint = sh.set_precision(markings(), 0.01)
        if not self.extent.contains(self.paint):
            raise ValueError("Court marking outside the fence")
        self.samples = sorted((int(z), v["y"]) for z, v in survey["court"].items())
        self.edges = sh.union_all([self.extent.boundary, self.paint.boundary])

    def height(self, z):
        return float(np.interp(z, *zip(*self.samples)))

    def profile(self, coords, initial):
        pts = sh.points(coords)
        wet = sh.contains(self.extent, pts)
        fade = np.clip(sh.distance(pts, self.extent.boundary) / 1.32, 0, 1)
        surveyed = np.interp(coords[:, 1], *zip(*self.samples))
        return initial + (surveyed - initial) * wet * fade

    def label(self, uv, mesh):
        center = uv.mean(1).T
        active = sh.contains_xy(self.extent, *center)
        if not np.all(mesh["tag"][active] == 0):
            raise ValueError("Pre-existing specialised paving in TEP Charlemagne")
        for mask, mat in ((active, SAND), (sh.contains_xy(self.paint, *center), LINE)):
            mesh["id"][mask] = mat[0]
            mesh["rgb"][mask] = mat[1]
            mesh["tag"][mask] = mat[2]
            mesh["uv"][mask] = uv[mask]


def remove_balcony(root, patch):
    """The ordinary building generator attached a 32 m balcony to the wall."""
    counts = {21342: (8, 6), 24928: (24, 2)}
    for index, layer, detail, size, _, m in nearby(root, (5129, 424, 5159, 460)):
        if index not in counts:
            continue
        uv = TEP.local(m["p"][:, :, ::2])
        u, v = uv.transpose(2, 0, 1)
        hit = (
            (u.min(1) > -58)
            & (u.max(1) < -25.79)
            & (v.min(1) > -0.36)
            & (v.max(1) < 0.53)
        )
        material, n = counts.pop(index)
        if (
            layer != 2
            or detail
            or index in patch.claimed
            or hit.sum() != n
            or not np.all(m["id"][hit] == material)
            or m["p"][hit, :, 1].min() < 10.98
        ):
            raise ValueError(f"Unrecognised balcony {index}")
        patch.replace(index, len(m), size, 2, detail, m[~hit])
    if counts:
        raise ValueError(f"Missing balcony {counts}")


def stones(g, point, width, base, top, seed, large=False):
    """Staggered limestone courses with individually weathered faces.

    All junctions stay behind the outer faces, leaving the solid backing
    continuous. Near details cannot close a cutout in the collision layer.
    """
    palette = (
        (189, 167, 137),
        (204, 182, 154),
        (188, 169, 147),
        (213, 192, 167),
        (191, 175, 154),
        (201, 179, 156),
        (203, 192, 169),
        (171, 153, 131),
    )
    rng = np.random.default_rng(seed)
    y = base
    while y < top - 0.06:
        weather = (y - base) / (top - base)
        h = min(top - y, float(rng.uniform(0.295, 0.425)) * (1.17 if large else 1.0))
        left = 0.0
        while left < width - 0.045:
            span = min(
                width - left, float(rng.uniform(0.48, 1.14)) * (1.13 if large else 1.0)
            )
            if width - left - span < 0.21:
                span = width - left
            # A separate metric UV rectangle avoids streaks on long courses.
            colour = palette[int(rng.integers(len(palette)))]
            tint = tuple(max(0, c - int(15 * weather**3)) for c in colour)
            bevel = 0.016 if large else 0.021
            d = float(rng.uniform(0.035, 0.081))
            x0, x1 = left + bevel / 2, left + span - bevel / 2
            y0, y1 = y + 0.011, y + h - 0.009
            edge = (
                point(x0, y0, d),
                point(x1, y0, d),
                point(x1, y1, d - 0.007),
                point(x0, y1, d - 0.012),
            )
            g.quad(*edge, (21, tint), CLOSE, ((x0, y0), (x1, y0), (x1, y1), (x0, y1)))
            if (seed + int(left * 14) + int(y * 39)) % 4 == 0:
                g.quad(
                    edge[2],
                    edge[3],
                    point(x0, y1 + 0.007, -0.002),
                    point(x1, y1 + 0.007, -0.002),
                    (21, colour),
                    TRIM,
                )
            left += span
        y += h


def round_ruin(g, u, v, r, a, b, cap, base, seed):
    """Angular span of the surviving tower facing the open court."""

    def face(t, y, d=0):
        theta = a + t / r
        return u + (r + d) * cos(theta), v + (r + d) * sin(theta), y

    length = r * (b - a)
    n = ceil(length / 0.42)
    for i in range(n):
        left, right = i * length / n, (i + 1) * length / n
        t = cap + sin(i * 1.74) * 0.035
        g.quad(
            face(left, base), face(right, base), face(right, t), face(left, t), MORTAR
        )
        g.quad(
            face(left, t),
            face(right, t),
            face(right, t, -0.75),
            face(left, t, -0.75),
            STONE,
        )
        g.quad(
            face(left, t, -0.75),
            face(right, t, -0.75),
            face(right, cap - 0.46, -0.75),
            face(left, cap - 0.46, -0.75),
            MORTAR,
        )
        if i % 4 == 0:
            g.quad(
                face(left, t + 0.098, 0.08),
                face(right, t + 0.105, 0.08),
                face(right, t - 0.083, 0.08),
                face(left, t - 0.08, 0.08),
                STONE,
                MID,
            )
        for h in (base + 1.2, cap - 0.29):
            g.quad(
                face(left, h + 0.134, 0.064),
                face(right, h + 0.134, 0.064),
                face(right, h, 0.061),
                face(left, h, 0.061),
                STONE,
                MID,
            )
    for end in (0, length):
        g.quad(
            face(end, base),
            face(end, cap),
            face(end, cap, -0.75),
            face(end, base, -0.75),
            STONE,
        )
    stones(g, face, length, base + 0.14, cap, seed, large=True)


def rampart(g, h):
    cap = {k: v["y"] for k, v in h["wall"].items()}
    # A stone lining masks only the ordinary windows projected on the
    # medieval curtain. The school and the apartments above stay untouched.
    sections = (
        (-58.26, -25.5, cap["south"]),
        (-25.5, -11.89, cap["wing"]),
        (-11.89, -6.53, cap["wing"]),
        (-6.53, -3.9, cap["tower"]),
        (-3.9, -2.62, cap["tower"]),
        (2.58, 4.76, cap["tower"]),
        (4.76, 29.24, cap["high"]),
        (29.24, 47.6, cap["low"]),
        (47.6, 54.95, cap["step"]),
        (54.95, 62.24, cap["step"]),
    )
    for j, (left, right, top) in enumerate(sections):

        def face(x, y, d=0, left=left):
            u = x + left
            return u, (-0.13 if u < 0 else -0.132 - 0.009 * u) + d, y

        width = right - left
        g.solid(
            [
                face(s, 0, d)[:2]
                for s, d in ((0, 0), (width, 0), (width, -0.5), (0, -0.5))
            ],
            7.59,
            top,
            MORTAR,
            cap=STONE,
        )
        stones(g, face, width, 7.74, top, j + 51)
        n = ceil(width / 0.75)
        for i in range(n):
            x0, x1 = i * width / n, (i + 1) * width / n
            y = top + 0.031 + 0.044 * cos(i * 4.74 + j)
            g.quad(
                face(x0, top - 0.12, 0.089),
                face(x1, top - 0.12, 0.089),
                face(x1, y, 0.089),
                face(x0, y, 0.089),
                STONE,
                MID,
            )
            g.quad(
                face(x0, y, 0.089),
                face(x1, y, 0.089),
                face(x1, y, -0.55),
                face(x0, y, -0.55),
                LIME,
                MID,
            )
    round_ruin(g, -0.064, -0.074, 3.015, -0.112, pi + 0.107, cap["tower"], 7.68, 27)
    # Only the surviving quadrant of the northern tower at rue Charlemagne.
    round_ruin(g, 64.68, -1.03, 2.822, pi * 0.49, pi, cap["north"], 7.62, 89)
    # Blind party wall and the stepped relic at the northern end. A thin
    # stone shoulder hides the modern facade that wrapped the broken tower.
    g.box(55.27, -1.02, 62.07, -0.545, cap["step"] - 0.09, 28.37, STONE)
    g.box(55.31, -0.62, 59.15, -0.41, cap["step"], 17.82, MORTAR)
    g.box(59.15, -0.59, 62.17, -0.37, cap["step"], 20.49, MORTAR)
    for j, (x, end, y) in enumerate(((55.32, 59.14, 17.82), (59.16, 62.16, 20.49))):

        def relief(t, p, d=0, x=x):
            return x + t, -0.345 + d, p

        stones(g, relief, end - x, cap["step"], y, 104 + j, True)
    # Narrow barred lights appear only on the inhabited southern stretch.
    for j, x in enumerate(
        (
            -56.35,
            -53.4,
            -50.5,
            -47.18,
            -43.9,
            -40.38,
            -36.83,
            -33.16,
            -29.82,
            -27.09,
            -22.67,
            -19.88,
            -16.5,
            -13.21,
        )
    ):
        low = 9.14 + 0.027 * sin(j)
        g.box(x - 0.61, -0.12, x + 0.61, 0.023, low - 0.11, low + 2.18, LIME, MID)
        g.quad(
            (x - 0.463, 0.033, low),
            (x + 0.463, 0.033, low),
            (x + 0.463, 0.033, low + 2.01),
            (x - 0.463, 0.033, low + 2.01),
            GLASS,
            MID,
        )
        for dx in np.linspace(-0.412, 0.412, 7):
            g.beam(
                (x + dx, 0.077, low), (x + dx, 0.077, low + 2.03), 0.023, ANCHOR, TRIM
            )
        for y in (low + 0.27, low + 1.57):
            g.beam((x - 0.48, 0.08, y), (x + 0.48, 0.08, y), 0.033, IRON, CLOSE)
        g.box(x - 0.65, -0.035, x + 0.65, 0.134, low - 0.11, low + 0.02, STONE, CLOSE)
    for x in (-25.5, -11.87, 4.74, 29.27, 47.62):
        y = next(t for l, r, t in sections if l <= x < r)
        g.box(x - 0.28, -0.48, x + 0.28, 0.048, 7.74, y - 0.13, STONE)
        for h0 in np.arange(8.35, y - 0.48, 0.53):
            g.box(x - 0.297, -0.04, x + 0.297, 0.09, h0, h0 + 0.116, LIME, CLOSE)


def net(g, a, b, lo, hi, spacing=0.146, *, mat=WIRE, reach=FAR):
    run = round(hypot(a[0] - b[0], a[1] - b[1]) / spacing)
    rise = round((hi - lo) / spacing)
    g.quad(
        (*a, lo),
        (*b, lo),
        (*b, hi),
        (*a, hi),
        mat,
        reach,
        ((0, 0), (run, 0), (run, rise), (0, rise)),
    )


def fence(g, start, end, ground):
    # The outer iron enclosure has a low stone base and no roof. Both the
    # access and the curb break at the change of alignment near the entrance.
    x, z = start
    dx, dz = end[0] - x, end[1] - z
    count = ceil(hypot(dx, dz) / 2.64)

    def p(i, y):
        u, v = x + dx * i / count, z + dz * i / count
        return u, v, ground.height(v) + y

    g.beam(p(0, 0.064), p(count, 0.064), 0.207, STONE, FAR, 0.575, True)
    g.beam(p(0, 0.354), p(count, 0.354), 0.25, LIME, MID, 0.079)
    g.beam(p(0, 2.52), p(count, 2.52), 0.068, IRON, FAR)
    for h in (0.48, 2.31):
        g.beam(p(0, h), p(count, h), 0.049, IRON, MID)
    for i in range(count):
        g.beam(p(i, 0.35), p(i, 2.72), 0.088, ANCHOR, FAR)
        for k in range(1, 14):
            s = i + k / 14
            g.beam(p(s, 0.38), p(s, 2.59), 0.027, IRON, CLOSE)
    g.beam(p(count, 0.35), p(count, 2.72), 0.093, ANCHOR, FAR)
    # The drone cannot fit through the bars, even when the decorative rods
    # are beyond their draw distance. Use an iron grille with real holes.
    net(
        g,
        start,
        end,
        ground.height(z) + 0.39,
        ground.height(end[1]) + 2.48,
        0.182,
        mat=(24, (52, 60, 58), 243),
    )


def equipment(g, ground):
    # Rue des Jardins-Saint-Paul. The southern and northern gate breaks
    # also give access from the street without crossing a glass collider.
    for a, b in pairwise(
        [(-58.2, -0.12), (-63.66, 19.5), *FRONT[1:4], (-27.67, 23.18)]
    ):
        fence(g, a, b, ground)
    for a, b in pairwise([(-24.74, 23.28), *FRONT[6:-1], (53.22, 26.01)]):
        fence(g, a, b, ground)
    for a, b in pairwise([(56.56, 26.105), FRONT[-1], (64.68, 14.22), (64.56, 1.67)]):
        fence(g, a, b, ground)
    for x, z in ((-27.72, 23.14), (-24.72, 23.26), (53.2, 26.03), (56.6, 26.11)):
        y = ground.height(z)
        g.post((x, z), 0.12, y - 0.2, y + 2.86, ANCHOR, FAR, 8)
        g.post((x, z), 0.15, y + 2.78, y + 2.89, IRON, MID, 8)
    for x, z in ((-40, 19.38), (-13.3, 17.4), (22.58, 17.15), (50.5, 17.77)):
        # Benches offset towards the courts, clear of the track.
        y = ground.height(z)
        for j in (-1, 1):
            g.box(
                x + j * 0.92 - 0.076,
                z - 0.177,
                x + j * 0.92 + 0.076,
                z + 0.177,
                y - 0.143,
                y + 0.523,
                ENAMEL,
            )
        for j in range(3):
            g.box(
                x - 1.23,
                z - 0.211 + 0.15 * j,
                x + 1.23,
                z - 0.076 + 0.15 * j,
                y + 0.48,
                y + 0.555,
                WHITE,
                MID,
            )
    for x, z in ((-26.8, 16.26), (5.4, 16.73), (56.89, 15.88)):
        y = ground.height(z)
        g.post((x, z), 0.232, y - 0.12, y + 0.81, ANCHOR, MID, 9)
        g.post((x, z), 0.252, y + 0.81, y + 0.87, IRON, MID, 9)
        g.post((x, z), 0.185, y + 0.86, y + 0.88, (0, (30, 35, 32)), CLOSE, 9)
    # Portable volleyball net crossing the tennis court.
    x = -8.82
    for z in (3.99, 15.57):
        y = ground.height(z)
        g.post((x, z), 0.052, y - 0.19, y + 2.51, ENAMEL, FAR, 8)
        g.post((x, z), 0.19, y - 0.15, y + 0.109, ENAMEL, MID, 8)
    net(g, (x, 3.99), (x, 15.57), 9.16, 10.22, 0.117, mat=(24, (86, 89, 80), 243))
    for y in (9.16, 10.22):
        g.beam((x, 3.99, y), (x, 15.57, y), 0.047, ENAMEL, FAR, 0.081)
    for j in (-1, 1):
        basket(g, ground, -41.55 - j * 13.9, 8.59, j)
        goal(g, ground, 21.965 - j * 13.05, 8.115, j)
    play(g, ground)


def basket(g, ground, u, v, side):
    y = ground.height(v)

    def pt(x, z, h):
        return u + x * side, v + z, y + h

    g.post((u, v), 0.084, y - 0.23, y + 3.45, OCHRE, FAR, 9)
    g.beam(pt(0, 0, 3.36), pt(2.40, 0, 3.36), 0.128, OCHRE, FAR)
    for i in (-1, 1):
        g.beam(pt(0.72, 0, 3.36), pt(2.34, i * 0.81, 3.56), 0.052, IRON, MID)
    a, c = sorted([u + 2.37 * side, u + 2.47 * side])
    g.box(a, v - 0.917, c, v + 0.917, y + 2.884, y + 4.064, WHITE, FAR)
    for w, h, t in ((0.889, 2.93, 4.02), (0.31, 3.07, 3.505)):
        g.strips(
            [pt(2.485, z, p) for z, p in ((-w, h), (-w, t), (w, t), (w, h), (-w, h))],
            0.041,
            IRON,
            CLOSE,
        )
    g.beam(pt(2.46, 0, 3.056), pt(2.64, 0, 3.056), 0.039, IRON, MID)
    x = u + 2.85 * side
    ring = [
        (x + 0.23 * cos(t), v + 0.23 * sin(t), y + 3.056)
        for t in np.linspace(0, tau, 17)
    ]
    pipe(g, ring, 0.014, (0, (178, 68, 31)), CLOSE, n=5)
    for i, a in enumerate(np.linspace(0, tau, 13)[:-1]):
        d = 0.21 * (-1) ** i
        g.strips(
            [
                (x + r * cos(a + t), v + r * sin(a + t), y + h)
                for r, t, h in ((0.23, 0, 3.045), (0.17, d, 2.864), (0.121, 0, 2.66))
            ],
            0.012,
            WHITE,
            TRIM,
        )


def goal(g, ground, x, v, side):
    # Backstops are behind, not across the pitch. The mouths have 3 x 2 m
    # clearances and an actual net on the rear, not an invisible blocker.
    y = ground.height(v)
    z0, z1 = v - 1.55, v + 1.55
    rear = x - side * 1.41
    for z in (z0, z1):
        g.post((x, z), 0.052, y - 0.19, y + 2.09, ENAMEL, FAR, 7)
        g.beam((x, z, y + 2.04), (rear, z, y + 2.04), 0.079, ENAMEL, FAR)
        net(g, (x, z), (rear, z), y, y + 2.04)
    g.beam((x, z0, y + 2.04), (x, z1, y + 2.04), 0.106, ENAMEL, FAR)
    g.quad(
        (x, z0, y + 2.04),
        (rear, z0, y + 2.04),
        (rear, z1, y + 2.04),
        (x, z1, y + 2.04),
        WIRE,
        FAR,
        ((0, 0), (10, 0), (10, 21), (0, 21)),
    )
    h = y + NET_HEIGHT
    for z in np.linspace(1.02, 15.96, 5):
        g.post((rear, z), 0.061, ground.height(z) - 0.23, h + 0.1, ENAMEL, FAR, 8)
    for level in (y + 0.13, y + 2.04, h):
        g.beam((rear, 1.02, level), (rear, 15.96, level), 0.063, ENAMEL, FAR)
    net(g, (rear, 1.02), (rear, 15.96), y - 0.098, h)
    for z in (1.02, 15.96):
        next_x = rear + side * 2.83
        g.post((next_x, z), 0.059, ground.height(z) - 0.09, h, ENAMEL, FAR, 8)
        g.beam((rear, z, h), (next_x, z, h), 0.058, ENAMEL, MID)
        net(g, (rear, z), (next_x, z), ground.height(z) - 0.06, h)


def play(g, ground):
    x, z = 45.12, 8.26
    y = ground.height(z)
    # Open entrance from the running track.
    nodes = [
        (x + 6.85 * cos(t), z + 6.85 * sin(t))
        for t in np.linspace(1.78, tau + 1.36, 17)
    ]
    for a, b in pairwise(nodes):
        net(g, a, b, y - 0.07, y + 4.026)
        for h in (0.08, 2.18, 4.01):
            g.beam((*a, y + h), (*b, y + h), 0.064, ENAMEL, FAR if h > 4 else MID)
    for u, v in nodes:
        g.post((u, v), 0.055, ground.height(v) - 0.19, y + 4.107, ENAMEL, FAR, 7)
    for u, v in ((41.1, 10.82), (41.97, 11.86), (47.44, 11.49), (48.79, 11.46)):
        level = ground.height(v)
        lathe(
            g,
            u,
            v,
            [(level - 0.12, 0.31), (level + 0.36, 0.312), (level + 0.43, 0.278)],
            OCHRE,
            FAR,
            12,
            True,
        )
    # Rubber climbing dome, with its low lip tangent to the new surface.
    lathe(
        g,
        49.57,
        6.27,
        [
            (y - 0.16, 1.46),
            (y + 0.25, 1.27),
            (y + 0.57, 0.99),
            (y + 0.78, 0.58),
            (y + 0.85, 0.17),
        ],
        OCHRE,
        FAR,
        18,
        True,
    )


def build(root, patch, readings):
    remove_balcony(root, patch)
    ground = Ground(readings)
    recut(root, patch, ground, TEP.local, TEP.world, "Charlemagne")
    g = Mesh(TEP.world)
    rampart(g, readings)
    equipment(g, ground)
    patch.add(g)
