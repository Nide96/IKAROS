"""Model the Madeleine pediment as reliefs welded into the IKP2 planes.

The photo studies and the limits of the aerial measurements are documented
in docs/v53. Coordinates below are hand-set control points, not a photo texture.
"""

import itertools
from math import cos, sin

import numpy as np


class Relief:
    """Carve a continuous height surface with tapered elliptical strokes.

    Only emit cells touching the silhouette. The last ring goes just inside
    the substrate. No rectangle of stone over the original facade.
    """

    def __init__(self, x0, x1, y0, y1, step):
        self.x = np.arange(x0, x1, step)
        self.y = np.arange(y0, y1, step)
        self.field = np.zeros((len(self.y), len(self.x)))

    def stroke(self, a, b, radius, height, base=0.0):
        # A rounded ridge, optionally layered onto the robe or hair beneath.
        x, y = a
        dx, dy = b[0] - x, b[1] - y
        length = dx * dx + dy * dy
        ix = slice(
            *np.searchsorted(
                self.x, [min(a[0], b[0]) - radius, max(a[0], b[0]) + radius]
            )
        )
        iy = slice(
            *np.searchsorted(
                self.y, [min(a[1], b[1]) - radius, max(a[1], b[1]) + radius]
            )
        )
        u, v = self.x[None, ix] - x, self.y[iy, None] - y
        t = np.clip((u * dx + v * dy) / max(1.0e-10, length), 0, 1)
        d = ((u - dx * t) ** 2 + (v - dy * t) ** 2) / radius**2
        f = np.sqrt(np.maximum(0, 1 - d))
        shape = base * np.minimum(1, 2.4 * f) + (height - base) * f
        view = self.field[iy, ix]
        np.maximum(view, shape, out=view)

    def line(self, points, radius, height, base=0.0):
        # A Catmull-Rom centre line keeps the folds continuous across bends.
        padded = np.array([points[0], *points, points[-1]])
        for i in range(len(points) - 1):
            a, b, c, d = padded[i : i + 4]
            t = np.linspace(0, 1, 7)[:, None]
            path = b + 0.5 * t * (
                (c - a) + t * ((2 * a - 5 * b + 4 * c - d) + t * (3 * (b - c) + d - a))
            )
            for first, last in itertools.pairwise(path):
                self.stroke(first, last, radius, height, base)

    def head(self, x, y, size, turn):
        def p(u, v):
            return x + turn * u * size, y + v * size

        self.stroke(p(0.02, -0.26), p(0, 0.15), size * 0.74, 0.83, 0.43)
        self.stroke(p(0.16, -0.52), p(0.29, -0.73), 0.323 * size, 0.84, 0.59)
        self.stroke(p(0.41, 0.14), p(0.74, -0.20), 0.153 * size, 0.942, 0.73)
        self.stroke(p(-0.04, -0.23), p(0.21, -0.19), 0.192 * size, 0.872, 0.6)
        self.stroke(p(0.29, -0.58), p(0.46, -0.57), 0.097 * size, 0.9, 0.74)
        self.stroke(p(0.17, 0.33), p(0.55, 0.28), 0.106 * size, 0.91, 0.74)
        for k in range(7):
            a = k * 0.43
            self.stroke(
                p(0.69 * cos(a + 1.01), 0.68 * sin(a + 1.01)),
                p(0.91 * cos(a + 1.16), 0.83 * sin(a + 1.16)),
                0.217 * size,
                0.88 + 0.045 * cos(a * 3),
                0.45,
            )

    def feathers(self, root, shoulder, tip, count):
        a, b, c = map(np.asarray, (root, shoulder, tip))
        self.line([a, b], 0.31, 0.48)
        for i in range(count):
            t = i / (count - 1)
            start = (1 - t) * a + t * b
            end = (1 - t) * c + t * b
            end[0] += (b[0] - a[0]) * 0.37
            self.stroke(start, end, 0.126, 0.58 + 0.085 * t, 0.24)
            self.stroke(start, start * 0.58 + end * 0.42, 0.105, 0.694, 0.5)
            self.stroke(
                start * 0.51 + end * 0.49,
                start * 0.19 + end * 0.81,
                0.050,
                0.708,
                0.604,
            )

    def emit(self, g, archive, vertex, depth, scale, sign, reach):
        h = self.field
        # Between neighbouring samples, smooth the carved edges across a
        # fraction of a cell. Preserve the layered folds and the outline.
        pad = np.pad(h, 1)
        h = 0.72 * h + 0.07 * (
            pad[2:, 1:-1] + pad[:-2, 1:-1] + pad[1:-1, 2:] + pad[1:-1, :-2]
        )
        x, y = np.meshgrid(sign * self.x, self.y)
        z = depth - 0.038 + scale * h
        world = np.stack([x, y, z], axis=-1) @ g.basis + g.origin
        dy, dx = np.gradient(z, self.y, sign * self.x)
        n = np.stack([-dx, -dy, np.ones_like(h)], axis=-1)
        n = n @ g.basis / np.linalg.norm(n, axis=2, keepdims=True)
        grid = np.zeros(h.shape, dtype=vertex)
        grid["p"] = world
        grid["n"] = np.rint(n * 127)
        grid["id"] = 21
        grid["tag"] = 250  # Carved limestone, without the regular masonry joints.
        # Darken creases only. Direct illumination and shadows remain dynamic.
        cavity = np.clip(
            (
                h
                - 0.25
                * (
                    np.roll(h, 2, 0)
                    + np.roll(h, -2, 0)
                    + np.roll(h, 2, 1)
                    + np.roll(h, -2, 1)
                )
            ),
            -0.42,
            0.16,
        )
        grid["rgb"] = np.rint(
            np.array([214, 201, 181]) * (0.91 + 0.1 * h + 0.54 * cavity)[:, :, None]
        )
        j, i = np.nonzero(
            np.maximum.reduce([h[:-1, :-1], h[:-1, 1:], h[1:, :-1], h[1:, 1:]]) > 0
        )
        q = np.stack(
            [grid[j, i], grid[j, i + 1], grid[j + 1, i + 1], grid[j + 1, i]], axis=1
        )
        indices = [[0, 1, 2], [2, 3, 0]] if sign > 0 else [[0, 2, 1], [2, 0, 3]]
        archive.setdefault(reach, []).append(q[:, indices].reshape(-1, 3))


def pediment():
    """Central drapery, angels and kneeling figure in Lemaire's composition."""
    r = Relief(-9.28, 9.28, 38.52, 44.38, 0.043)
    floor = 38.74
    # Different attitudes on either side of the central group. The figures
    # at the ends turn or kneel to follow the diminishing triangular space.
    for side in (-1, 1):
        for i, (x, y, lean, sway) in enumerate(
            (
                (1.74, 42.84, 0.12, 0.19),
                (3.68, 42.43, -0.22, 0.11),
                (5.49, 41.96, 0.28, -0.38),
                (7.43, 41.26, -0.46, 0.29),
            )
        ):
            x *= side
            y += side * (0.04, -0.12, 0.09, 0.04)[i]
            hip = x + side * lean
            r.stroke((hip, floor + 0.49), (x, y - 0.62), 0.494, 0.581)
            r.head(x, y, 0.347 if i < 2 else 0.309, side if i == 2 else -side)
            for k in range(6):
                offset = (k - 2.5) * 0.212
                r.line(
                    [
                        (x + 0.72 * offset, y - 0.48),
                        (hip + 0.91 * offset, y - 1.11),
                        (
                            hip + side * sway + 0.96 * offset,
                            floor + 0.73 + 0.17 * cos(k * 0.89),
                        ),
                        (
                            x + side * lean + 1.39 * offset,
                            floor + 0.091 + 0.068 * sin(k),
                        ),
                    ],
                    0.146 + 0.02 * cos(k),
                    0.681 + 0.065 * sin(k + i),
                    0.41,
                )
            if i == 0:
                r.feathers(
                    (x - 0.22 * side, 42.15),
                    (x + 0.58 * side, 42.65),
                    (x + 0.92 * side, 41.08),
                    6,
                )
                if side < 0:
                    r.line(
                        [(x - 0.31, 42.36), (x - 0.73, 41.78), (x - 1.03, 42.63)],
                        0.158,
                        0.86,
                        0.54,
                    )
                    r.stroke((x - 1.08, 42.95), (x - 0.69, 40.31), 0.072, 0.924, 0.62)
                else:
                    r.line(
                        [(x - 0.25, 42.39), (x - 0.79, 42.86), (x - 0.06, 43.06)],
                        0.158,
                        0.86,
                        0.54,
                    )
                    r.line(
                        [(x + 0.26, 42.32), (x + 0.76, 41.62), (x + 0.93, 41.26)],
                        0.175,
                        0.811,
                    )
            elif i == 1:
                for s in (-1, 1):
                    r.line(
                        [
                            (x + s * 0.37, y - 0.48),
                            (x + s * 0.55, y - 1.11),
                            (x - s * 0.19, y - 0.66 + 0.09 * s),
                        ],
                        0.157,
                        0.854,
                        0.45,
                    )
            elif i == 2:
                r.line(
                    [(x + 0.18, y - 0.4), (x + 0.45, y - 1.15), (x + 0.81, y - 1.09)],
                    0.151,
                    0.798,
                    0.43,
                )
                r.line(
                    [(x - 0.3, y - 0.54), (x - 0.72, y - 1.32), (x - 0.41, y - 1.74)],
                    0.154,
                    0.812,
                    0.44,
                )
                r.line(
                    [(x - 0.48, y - 0.46), (x - 0.04, y - 0.98), (x + 0.46, y - 1.22)],
                    0.145,
                    0.84,
                    0.41,
                )
            else:
                r.line(
                    [
                        (x, y - 0.52),
                        (x - 0.84 * side, floor + 1.14),
                        (x + 0.53 * side, floor + 0.79),
                        (x + side, floor + 0.23),
                    ],
                    0.29,
                    0.784,
                    0.37,
                )
                r.line(
                    [
                        (x - 0.36 * side, y - 0.38),
                        (x - 0.43 * side, y - 0.97),
                        (x + 0.51 * side, floor + 0.97),
                    ],
                    0.132,
                    0.857,
                    0.39,
                )
                r.line(
                    [
                        (x + 0.28 * side, y - 0.49),
                        (x + 0.88 * side, y - 0.89),
                        (x + 1.35 * side, y - 0.62),
                    ],
                    0.145,
                    0.788,
                    0.41,
                )
                r.feathers(
                    (x + 0.38 * side, y - 0.47),
                    (x + 0.79 * side, y + 0.08),
                    (x + 1.04 * side, y - 0.95),
                    5,
                )
    # The central robe spreads from the shoulders, with a diagonal sash.
    r.stroke((0, 39.46), (0, 42.25), 0.737, 0.69)
    for k in range(9):
        u = (k - 4) * 0.194
        r.line(
            [
                (u * 0.71, 42.28),
                (u * 0.94 + 0.086 * sin(k * 0.62), 41.21),
                (u * 1.07 + 0.19 * cos(k * 0.58) - 0.12, 39.7),
                (u * 1.16 + 0.14, 38.85 + 0.117 * cos(k)),
            ],
            0.141,
            0.804 + 0.065 * cos(k),
            0.463,
        )
    for side in (-1, 1):
        r.line(
            [(side * 0.405, 42.4), (side * 0.93, 41.658), (side * 1.33, 41.21)],
            0.212,
            0.777,
            0.418,
        )
        r.stroke((side * 1.28, 41.25), (side * 1.529, 41.11), 0.108, 0.831)
    for k in range(4):
        r.line(
            [
                (-0.616, 42.7 - 0.144 * k),
                (0.035, 42.39 - 0.186 * k),
                (0.7, 41.72 - 0.191 * k),
            ],
            0.105,
            0.97 - 0.029 * k,
            0.702,
        )
    r.stroke((0, 42.34), (0, 43.02), 0.3, 0.792)
    r.head(0, 43.204, 0.426, 1)
    # Kneeling figure to the right of centre.
    r.line(
        [(1.29, 39.12), (0.895, 39.31), (1.72, 39.76), (1.676, 40.44)],
        0.308,
        0.886,
        0.5,
    )
    r.head(1.64, 40.689, 0.26, -1)
    for k in range(4):
        r.line(
            [
                (1.89, 39.81 - 0.12 * k),
                (1.1, 39.38 - 0.093 * k),
                (2.15, 38.87 + 0.081 * k),
            ],
            0.104,
            0.967 - 0.028 * k,
            0.707,
        )
    return r
