"""Entrances at Place Jules Joffrin and rue Ordener. Coordinates from OSM."""

from math import cos, sin, tau

import numpy as np
import shapely as sh
from paris_cite_letters import GLYPHS
from paris_halles_mesh import CLOSE, FAR, MID, STONE, Mesh, pieces
from paris_onze_places.mairie import BRASS, IRON, ring

GREEN = (43, (51, 81, 62))
ENAMEL = (21, (178, 113, 62))
OCHRE = (21, (222, 157, 86))
BROWN = (21, (131, 84, 54))
CREAM = (21, (223, 194, 139))
RED = (0, (187, 21, 32))
NAVY = (0, (24, 56, 119))
PAPER = (0, (240, 232, 206))
BULB = (14, (244, 212, 162))
LIGHT = (14, (230, 226, 194))
STEEL = (43, (149, 153, 154))
STEP = (36, (141, 139, 131))
SHADE = (0, (28, 29, 31))
# Center of open edge, inward direction, length, clear half-width, pavement elevation
GATES = [
    ((4050.66, -3940.35), (5.70, 2.39), 6.17, 1.305, 31.063),
    ((4009.79, -3929.82), (-7.87, -1.76), 8.05, 0.873, 31.98),
]


def local(pt, vec):
    x, z = vec
    matrix = np.array([[-z, x], [-x, -z]]) / np.hypot(x, z)
    return lambda v: v @ matrix + pt


def open_stairs(q):
    """Split only intersected faces, preserving their source UV and slope.
    Both dry, capped cavities fit tile 111. Walls and stairs overlap the cut
    in plan by at least 5 cm. The two opaque lower doors terminate the descent.
    """
    wells = []
    for pt, vec, length, w, h in GATES:
        f = local(pt, vec)
        wells.append(
            (
                sh.Polygon(f(np.array([[-w, 0], [w, 0], [w, -length], [-w, -length]]))),
                h - 3.61,
            )
        )
    cut = sh.union_all([p for p, h in wells])
    triangles = sh.polygons(q["p"][:, :, ::2].astype(float))
    active = sh.intersects(triangles, cut)
    new = []
    for face, poly in zip(q[active], triangles[active]):
        p = face["p"].astype(float)
        basis = np.column_stack((p[:, ::2], np.ones(3)))
        values = np.column_stack((p[:, 1], face["uv"]))
        proj = np.linalg.solve(basis, values)
        for area, y in [
            (poly.difference(cut), None),
            *((poly.intersection(r), h) for r, h in wells),
        ]:
            for coords in pieces(area):
                r = face.copy()
                r["p"][:, ::2] = coords
                interp = np.column_stack((coords, np.ones(3))) @ proj
                r["p"][:, 1] = interp[:, 0] if y is None else y
                r["uv"] = interp[:, 1:]
                a, b, c = r["p"].astype(float)
                up = np.cross(b - a, c - a)[1]
                if abs(up) > 1e-8:
                    new.append(r if up > 0 else r[::-1])
    out = np.concatenate((q[~active], np.array(new, dtype=q.dtype)))
    rings = sh.polygons(out["p"][:, :, ::2].astype(float))
    assert abs(sh.union_all(rings).area - 128**2) < 1e-5
    assert abs(sh.area(rings).sum() - 128**2) < 1e-5
    return out


def inscription(g, words, d, y, width, h, color, face=1):
    for i, letter in enumerate(words):
        for path in ("34 31 20 10 01",) if letter == "J" else GLYPHS.get(letter, ()):
            x = i - len(words) * 0.5
            g.strips(
                [
                    (
                        face * (x + 0.13 + 0.74 * int(t[0]) / 3) * width / len(words),
                        d,
                        y + h * int(t[1]) / 4,
                    )
                    for t in path.split()
                ],
                h * 0.11,
                color,
                CLOSE,
            )


def cartouche(g, z, h):
    for x in (-0.39, 0.39):
        g.box(
            x - 0.034, z - 0.034, x + 0.034, z + 0.034, h + 0.42, h + 3.46, GREEN, MID
        )
        for s in (-1, 1):
            g.strips(
                [
                    (
                        x + s * (0.135 - (0.135 - 0.012 * i) * cos(0.78 * i)),
                        z,
                        h + 3.39 + (0.135 - 0.012 * i) * sin(0.78 * i),
                    )
                    for i in range(10)
                ],
                0.031,
                GREEN,
                CLOSE,
            )
    for w, a, b, d, mat in [
        (0.845, 0.96, 2.47, 0.078, GREEN),
        (0.88, 2.38, 2.45, 0.12, GREEN),
        (0.99, 2.72, 3.33, 0.047, GREEN),
        (0.931, 2.766, 3.288, 0.057, RED),
    ]:
        g.box(-w, z - d, w, z + d, h + a, h + b, mat, FAR)
    for s in (-1, 1):
        for w, a, b, col in [
            (0.776, 2.15, 2.366, NAVY),
            (0.769, 1.034, 2.092, PAPER if s < 0 else (0, (62, 75, 77))),
        ]:
            g.wall((-w, z + s * 0.092), (w, z + s * 0.092), h + a, h + b, col, MID)
        inscription(
            g, "METROPOLITAIN", z + s * 0.086, h + 2.883, 1.714, 0.273, LIGHT, s
        )
        inscription(
            g, "12 JULES JOFFRIN", z + s * 0.116, h + 2.198, 1.434, 0.13, LIGHT, s
        )
        ring(g, -0.659 * s, z + s * 0.104, h + 2.265, 0, 0.101, (0, (19, 118, 92)), 16)
        for t in (-1, 1):
            g.beam(
                (t * 0.953, z + s * 0.058, h + 3.329),
                (t * 0.953, z + s * 0.058, h + 2.7),
                0.028,
                GREEN,
                CLOSE,
            )
    # Abstract rail map on the outward side, pictorial panel over the stair.
    for i, m in enumerate([RED, NAVY, GREEN, BRASS, IRON]):
        pts = [
            (
                (j - 4) * 0.154,
                z - 0.106 - i * 0.007,
                h + 1.57 + 0.39 * sin(i * 2.7 + j * 0.79),
            )
            for j in range(9)
        ]
        g.strips(pts, 0.012, m, CLOSE)
        for x, d, y in pts[::2]:
            ring(g, x, d - 0.025, y, 0, 0.017, m, 7, reach=CLOSE)
    ring(g, 0, z + 0.118, h + 1.64, 0.21, 0.23, BRASS, 24, reach=CLOSE)
    inscription(g, "PARIS", z + 0.147, h + 1.56, 0.54, 0.138, PAPER)
    inscription(g, "MONTMARTRE", z + 0.144, h + 1.16, 1.265, 0.096, PAPER)


def railing(g, x, z, A, h):
    """A repeated wrought iron spiral in a glazed stoneware frame."""
    # Three rails, with narrow loops replacing the straight verticals.
    L = np.hypot(*A)
    for dy in (0.21, 0.45, 1.02, 1.21):
        g.beam((x, z, h + dy), (x + A[0], z + A[1], h + dy), 0.041, GREEN, MID)
    n = round(L / 0.52)
    for k in range(n):
        pos = (k + 0.5) / n
        cx, cz = x + pos * A[0], z + pos * A[1]
        g.beam((cx, cz, h + 0.2), (cx, cz, h + 1.21), 0.029, GREEN, MID)
        for sign in (-1, 1):
            pts = []
            for j in range(10):
                a = j * 0.69
                r = 0.14 - j * 0.011
                off = sign * (0.103 - r * cos(a))
                pts.append(
                    (
                        cx + A[0] * off / L,
                        cz + A[1] * off / L,
                        h + 0.769 + r * 1.72 * sin(a),
                    )
                )
            g.strips(pts, 0.022, GREEN, CLOSE)
        if k % 3 == 0:
            g.strips(
                [
                    (
                        cx + 0.088 * cos(a) * A[0] / L,
                        cz + 0.088 * cos(a) * A[1] / L,
                        h + 1.295 + 0.088 * sin(a),
                    )
                    for a in np.linspace(0, tau, 13)
                ],
                0.025,
                GREEN,
                CLOSE,
            )


def entrance(i):
    pt, vec, length, w, h = GATES[i]
    g = Mesh(local(pt, vec))
    d = -length
    steps = 19 if not i else 24
    stride = (length - 0.56) / steps
    dh = 3.21 / steps
    for k in range(steps):
        y = h - (k + 1) * dh
        z = -k * stride
        # Horizontal treads and risers are part of the collision shell.
        g.quad(
            (-w - 0.05, z, y),
            (w + 0.05, z, y),
            (w + 0.05, z - stride, y),
            (-w - 0.05, z - stride, y),
            STEP if not i else STEEL,
        )
        if k:
            g.wall((-w - 0.05, z), (w + 0.05, z), y, y + dh, STONE if not i else SHADE)
        else:
            g.wall((-w - 0.05, z), (w + 0.05, z), y, h + 0.104, STEEL)
            g.beam(
                (-w, 0.03, h + 0.099),
                (w, 0.03, h + 0.099),
                0.086,
                STEEL,
                MID,
                depth=0.018,
            )
        g.beam(
            (-w, z - 0.046, y + 0.006),
            (w, z - 0.046, y + 0.006),
            0.068,
            CREAM if not i else BRASS,
            MID,
            depth=0.014,
        )
        g.beam(
            (-w, z - 0.113, y + 0.006),
            (w, z - 0.113, y + 0.006),
            0.046,
            (0, (66, 68, 65)),
            MID,
            depth=0.015,
        )
    g.box(-w - 0.09, d - 0.1, w + 0.09, d + 0.59, h - 3.67, h - 3.21, SHADE)
    g.box(-w - 0.14, d - 0.12, w + 0.14, d + 0.047, h - 3.57, h + 0.1, SHADE)
    g.box(-w - 0.19, d - 0.132, w + 0.19, d + 0.086, h - 0.72, h + 0.2, ENAMEL)
    g.box(-w - 0.13, d + 0.014, w + 0.13, d + 0.14, h - 0.83, h - 0.7, STEEL, MID)
    for x in np.linspace(-w * 0.8, w * 0.8, 5 if not i else 3):
        ring(g, x, d + 0.124, h - 0.4, 0, 0.124, GREEN, 12)
        ring(g, x, d + 0.139, h - 0.4, 0, 0.093, BULB, 12)
    for s in (-1, 1):
        x = s * (w + 0.033)
        a, b = sorted([x - s * 0.096, x + s * 0.118])
        g.box(a, d - 0.15, b, 0.018, h - 3.715, h + 0.129, CREAM if not i else STEEL)
        g.box(a - 0.036, d - 0.15, b + 0.036, 0.11, h - 0.23, h + 0.184, ENAMEL)
        g.box(a - 0.052, d - 0.18, b + 0.052, 0.158, h + 0.18, h + 0.227, OCHRE, MID)
        for y in range(1, 8):
            g.beam(
                (s * (w - 0.065), d, h - 0.4 * y),
                (s * (w - 0.065), min(0, 0.15 - y * 0.4) * 1.5, h - 0.4 * y),
                0.015,
                BROWN,
                CLOSE,
            )
        g.beam(
            (s * (w - 0.173), -0.012, h + 0.89),
            (s * (w - 0.173), d + 0.27, h - 2.33),
            0.066,
            IRON,
            FAR,
        )
        if i:
            g.beam(
                (s * (w - 0.166), -0.02, h + 0.36),
                (s * (w - 0.166), d + 0.28, h - 2.85),
                0.11,
                STEEL,
                FAR,
                depth=0.84,
            )
        for t in np.linspace(d, -0.82, 4):
            g.box(
                x - 0.118, t - 0.118, x + 0.118, t + 0.118, h + 0.11, h + 1.275, ENAMEL
            )
            for y in [0.31, 0.574, 0.838, 1.102, 1.274]:
                r = 0.15 if y > 1.24 else 0.125
                g.box(x - r, t - r, x + r, t + r, h + y, h + y + 0.048, OCHRE, MID)
        railing(g, x, d, (0, length - 0.82), h)
    railing(g, -w, d, (2 * w, 0), h)
    if not i:
        cartouche(g, d, h)
        for t in range(8):
            dx = (t + 0.5) * (2 * w / 8) - w
            g.beam(
                (dx, d + 0.089, h - 0.23),
                (dx, d + 0.089, h + 0.216),
                0.016,
                BROWN,
                CLOSE,
            )
        for s in (-1, 1):
            # Swept lead-ins at the open end and green curls under the top rail.
            x = s * (w + 0.033)
            g.strips(
                [
                    (x, -0.811, 1.195 + h),
                    (x, -0.664, 1.186 + h),
                    (x, -0.401, 0.699 + h),
                    (x, -0.053, 0.392 + h),
                    (x, -0.057, 0.267 + h),
                ],
                0.032,
                GREEN,
                MID,
            )
            g.strips(
                [
                    (
                        x,
                        -0.348 + 0.17 * cos(j * 0.74) * (1 - j * 0.066),
                        h + 0.5 + 0.17 * sin(j * 0.74) * (1 - j * 0.066),
                    )
                    for j in range(12)
                ],
                0.022,
                GREEN,
                CLOSE,
            )
            for k in range(10):
                dz = d + 0.41 + k * 0.55
                g.beam(
                    (x - 0.126, dz, h - 0.24),
                    (x + 0.126, dz, h - 0.24),
                    0.029,
                    BROWN,
                    CLOSE,
                )
    return g
