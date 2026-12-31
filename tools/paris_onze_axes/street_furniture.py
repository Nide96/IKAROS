"""Public furniture at OSM point locations, plus enamel plaques near street corners."""

import math
from collections import Counter

import numpy as np
import shapely as s
from paris_halles_mesh import IRON, Mesh, circle
from paris_montorgueil_marche import _letters
from shops import HI, LO, MED
from terrain import within

BLACK = (32, (42, 55, 50))
GREEN = (48, (44, 84, 66))
STONE = (21, (166, 151, 131))
GLASS = (14, (157, 138, 103))
WHITE = (0, (234, 228, 203))
BLUE = (0, (21, 46, 87))


def lantern(g):
    # Paris cast iron standard with an octagonal, tapered lamp housing.
    for r, low, high, level in (
        (0.179, -0.115, 0.143, LO),
        (0.138, 0.141, 0.472, LO),
        (0.155, 0.461, 0.519, MED),
        (0.105, 0.51, 0.73, MED),
        (0.074, 0.467, 3.98, LO),
        (0.094, 1.05, 1.12, MED),
        (0.107, 3.67, 3.728, MED),
        (0.156, 3.9, 4.007, LO),
    ):
        g.post((0, 0), r, low, high, BLACK, level, 8)

    def ring(r, z):
        return [(*p, z) for p in circle((0, 0), r, 6)]

    for low, high, mat, spines in [
        ((0.145, 3.997), (0.265, 4.49), GLASS, True),
        ((0.298, 4.483), (0.295, 4.544), BLACK, False),
        ((0.295, 4.544), (0.048, 4.725), BLACK, False),
    ]:
        a, b = ring(*low), ring(*high)
        for k in range(6):
            g.quad(a[k - 1], a[k], b[k], b[k - 1], mat, LO)
            if spines:
                g.beam(a[k], b[k], 0.024, BLACK, MED)
    g.post((0, 0), 0.044, 4.695, 4.804, BLACK, MED, 6)


def bench(g):
    # Double-sided green Paris bench, cast legs and central slatted back.
    for x in (-0.655, 0.655):
        g.box(x - 0.08, -0.28, x + 0.08, 0.28, -0.109, 0.392, BLACK, MED)
        g.box(x - 0.057, -0.445, x + 0.057, 0.445, 0.357, 0.431, BLACK, MED)
        g.beam((x, 0, 0.4), (x, 0, 0.911), 0.055, BLACK, MED)
    for sign in (-1, 1):
        for j in (0, 1):
            z = sign * (0.134 + 0.204 * j)
            g.box(
                -0.981,
                z - 0.092,
                0.981,
                z + 0.092,
                0.421,
                0.477,
                GREEN,
                MED,
                bottom=True,
            )
    for j in (0, 1):
        g.box(
            -1,
            -0.03,
            1,
            0.03,
            0.631 + 0.144 * j,
            0.754 + 0.144 * j,
            GREEN,
            MED,
            bottom=True,
        )


def rack(g):
    for x in (-0.493, 0.493):
        g.strips(
            [
                (x, -0.367, -0.121),
                (x, -0.367, 0.691),
                (x, -0.25, 0.78),
                (x, 0.25, 0.78),
                (x, 0.367, 0.691),
                (x, 0.367, -0.121),
            ],
            0.046,
            IRON,
            MED,
        )
        for sign in (-1, 1):
            g.post((x, 0.367 * sign), 0.07, -0.074, 0.039, IRON, HI, 6)


def post(g):
    g.post((0, 0), 0.061, -0.113, 0.941, IRON, MED, 6)
    g.box(
        -0.222,
        -0.167,
        0.222,
        0.167,
        0.815,
        1.467,
        (0, (205, 151, 43)),
        MED,
        bottom=True,
    )
    g.box(-0.198, -0.181, 0.198, -0.165, 1.32, 1.377, BLACK, MED)
    g.box(-0.104, -0.172, 0.104, -0.165, 1.039, 1.184, WHITE, HI)


def bin_frame(g):
    g.post((0, 0), 0.17, -0.082, 0.071, BLACK, MED, 8)
    g.post((0, 0), 0.153, 0.068, 0.736, (0, (79, 94, 83)), MED, 8)
    for x, z in circle((0, 0), 0.175, 9):
        g.beam((x, z, 0.056), (1.24 * x, 1.24 * z, 0.792), 0.019, BLACK, HI)
    g.post((0, 0), 0.224, 0.778, 0.832, BLACK, MED, 9)
    g.post((0, 0), 0.201, 0.831, 0.84, (0, (28, 33, 32)), HI, 9)


def plaque(g, name):
    header, value = name.upper().split(" ", 1)
    # The green reveal, blue enamel, cream keyline and hand-drawn legends
    # are all in progressively shallower planes of the same assembly.
    w = max(0.393, min(0.61, 0.025 * len(value) + 0.146))
    for height, wide, depth, paint in [
        (0.249, w, 0.034, GREEN),
        (0.224, w - 0.029, 0.044, WHITE),
        (0.21, w - 0.042, 0.051, BLUE),
    ]:
        g.box(
            -0.013 if depth < 0.04 else depth - 0.011,
            -wide,
            depth,
            wide,
            2.883 - height,
            2.883 + height,
            paint,
            HI,
        )
    _letters(g, header, 0.059, 0, 2.971, 1.54 * w, 0.012, HI, WHITE)
    _letters(g, value, 0.06, 0, 2.806, 1.79 * w, 0.018, HI, WHITE)


def fittings(m, taken, c):
    specs = {
        "street_lamp": (lantern, 0.205, 0.205),
        "bench": (bench, 1.012, 0.47),
        "bicycle_parking": (rack, 0.592, 0.44),
        "post_box": (post, 0.229, 0.191),
        "waste_basket": (bin_frame, 0.26, 0.26),
    }
    old = s.STRtree([shape for _, _, shape in taken])
    stats = Counter()
    occupied = []
    for p, kind, _, id in m.entries:
        if kind not in specs or not within(p):
            continue
        pos = np.asarray(p)
        road, t, n, typ, _ = m.road(p)
        if math.dist(p, road) > (
            21
            if n == "Boulevard Richard-Lenoir"
            else 17
            if n.startswith(("Boulevard", "Avenue"))
            else 8.6
        ):
            continue
        if typ != "pedestrian" and math.dist(road, p) < 2.06:
            continue
        if m.near(m.walls, s.LineString([p, road]), 0.26):
            continue
        if kind == "street_lamp" and m.near(m.trees, s.Point(pos), 1.566):
            continue
        draw, half, r = specs[kind]
        normal = t[::-1] * [-1, 1]
        if normal @ (pos - road) < 0:
            normal = -normal
            t = -t
        corners = np.array(
            [
                pos + t * u * half + normal * v * r
                for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))
            ]
        )
        if m.distance(corners).max() > -0.275:
            continue
        area = s.Polygon(corners)
        if m.occupied(area) or m.near(old, area, 0.4):
            continue
        if any(
            s.distance(area, obj) < 0.43
            for x, z, obj in occupied
            if abs(x - pos[0]) < 4 and abs(z - pos[1]) < 4
        ):
            continue
        y = m.ground.height(*p)
        if y < 0.15 or max(abs(m.ground.height(*q) - y) for q in corners) > 0.066:
            continue
        g = Mesh(lambda x: x)
        draw(g)
        c.add(g, pos, t, normal, y, n, id, kind)
        occupied.append((*p, area))
        stats[kind] += 1
    # Sample the frontage nearest each crossing rather than placing a sign at
    # every building. Stay clear of façades with an existing commercial bay.
    near = s.STRtree([q for _, _, q in occupied])
    seen = []
    legends = set()
    for p, id in m.crossings:
        if not within(p):
            continue
        for f in sorted(m.frontage.query(s.Point(p), predicate="dwithin", distance=18)):
            a, b, t, u, r = m.faces[f]
            street = r["nom"]
            if any(math.dist(p, q) < (84 if n == street else 26) for q, n in seen):
                continue
            if (np.asarray(p) - a) @ u < 0.1:
                continue
            for edge in (a + t * 0.82, b - t * 0.82):
                if math.dist(p, edge) > 19:
                    continue
                center = edge + u * 0.068
                if (
                    m.near(m.walls, s.LineString([center, p]), 0.01)
                    or m.near(old, s.Point(center), 0.94)
                    or m.near(near, s.Point(center), 0.61)
                    or m.near(m.prior, s.Point(center), 3.22)
                ):
                    continue
                y = m.ground.height(*center)
                if y < 0.15 or y + 3.16 > r["haut"]:
                    continue
                g = Mesh(lambda x: x)
                plaque(g, street)
                c.add(g, edge, u, -t, y, street, id, "plaque")
                stats["plaque"] += 1
                seen.append((p, street))
                legends.add(street)
                break
            else:
                continue
            break
    print("Furniture", stats, "plaques for", len(legends), "streets")
