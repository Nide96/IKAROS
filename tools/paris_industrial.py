"""Parametric pieces for the exposed steel, ducts and circulation at Beaubourg."""

import itertools
import math

import numpy as np
from paris_halles_mesh import CLOSE, MID, Mesh, circle, sides

WHITE = (43, (214, 218, 210))
STEEL = (43, (158, 168, 168))
DARK = (43, (55, 62, 65))
BLACK = (43, (30, 34, 39))
RED = (43, (201, 39, 38))
BLUE = (44, (99, 164, 196))
NAVY = (44, (43, 111, 154))
GREEN = (44, (38, 135, 105))
YELLOW = (44, (224, 179, 49))
SILVER = (44, (211, 217, 215))
MESH = (42, (54, 60, 62))
WINDOW = (39, (59, 76, 80))
SKIN = (24, (147, 177, 190), 241)
CLEAR = (24, (144, 178, 191), 242)
PAVERS = (41, (174, 170, 161))
ROOF = (4, (136, 146, 150))
ZINC = (4, (81, 91, 108))
CONCRETE = (0, (156, 154, 145))
PAPER = (0, (224, 214, 190))
METAL = (43, (181, 176, 159))


def loft(g, rings, mat, reach=MID, closed=True, cap=False):
    """Join equally sampled profiles, with a continuous longitudinal UV."""
    count = len(rings[0])
    stop = count if closed else count - 1
    for i, (aa, bb) in enumerate(itertools.pairwise(rings)):
        for j in range(stop):
            k = (j + 1) % count
            t, s = i / (len(rings) - 1), (i + 1) / (len(rings) - 1)
            u, v = j / stop, (j + 1) / stop
            g.quad(
                aa[j], aa[k], bb[k], bb[j], mat, reach, ((u, t), (v, t), (v, s), (u, s))
            )
    if cap:
        finish = (43, mat[1]) if mat[0] == 44 else mat
        for ring in (rings[0][::-1], rings[-1]):
            for k in range(1, count - 1):
                g.tri(ring[0], ring[k + 1], ring[k], finish, reach)


def pipe(g, points, radius, mat, reach=MID, n=10, cap=False):
    """Parallel transport avoids twisting the bore through a vertical bend."""
    p = np.asarray(points, dtype=float)
    vectors = np.diff(p, axis=0)
    lengths = np.linalg.norm(vectors, axis=1)
    if np.min(lengths) < 0.0001:
        raise ValueError(f"Zero length pipe at {p[0]}")
    tangent = vectors / lengths[:, None]
    t = np.vstack((tangent[0], tangent[:-1] + tangent[1:], tangent[-1]))
    t /= np.linalg.norm(t, axis=1)[:, None]
    a = np.eye(3)[np.argmin(abs(t[0]))]
    angles = np.arange(n) * math.tau / n
    radii = np.broadcast_to(radius, (len(p),))
    loops = []
    for center, axis, r in zip(p, t, radii):
        a = a - axis * np.dot(a, axis)
        a /= np.linalg.norm(a)
        b = np.cross(axis, a)
        loops.append(
            center + r * (np.outer(np.cos(angles), a) + np.outer(np.sin(angles), b))
        )
    loft(g, loops, mat, reach, cap=cap)


def lathe(g, u, v, profiles, mat, reach=MID, n=16, cap=False):
    rings = [[(*p, h) for p in circle((u, v), r, n)] for h, r in profiles]
    loft(g, rings, mat, reach, cap=cap)


def disc(g, p, normal, r, mat, reach=MID, n=16):
    axis = np.asarray(normal, dtype=float)
    axis /= np.linalg.norm(axis)
    a = np.eye(3)[np.argmin(abs(axis))]
    a -= axis * np.dot(axis, a)
    a /= np.linalg.norm(a)
    b = np.cross(axis, a)

    def at(x, y):
        return np.asarray(p) + r * (a * x + b * y)

    for (x, y), (xx, yy) in sides(circle((0, 0), 1, n)):
        g.tri(
            p,
            at(x, y),
            at(xx, yy),
            mat,
            reach,
            ((0.5, 0.5), (0.5 + x / 2, 0.5 + y / 2), (0.5 + xx / 2, 0.5 + yy / 2)),
        )


def cowl(g, u, v, base, r, height, angle, reach=MID):
    """White air intake with a curved elbow, a flared lip and recessed grid."""
    du, dv = math.cos(angle), math.sin(angle)
    radius = r * 1.52

    def pos(t):
        k = radius * (1 - math.cos(t))
        return (u + du * k, v + dv * k, base + height - radius + radius * math.sin(t))

    path = [(u, v, base - 0.12), *(pos(t) for t in np.linspace(0, math.pi / 2, 7))]
    last = np.array(path[-1])
    direction = np.array([du, dv, 0])
    end = last + direction * r * 0.52
    pipe(g, [*path, end], [r] * len(path) + [r * 1.09], SILVER, reach, 18)
    pipe(
        g,
        [end - 0.015 * direction, end + 0.095 * direction],
        r * 1.115,
        WHITE,
        reach,
        18,
    )
    pipe(
        g, [end - 0.24 * direction, end + 0.095 * direction], r * 1.017, DARK, reach, 18
    )
    disc(g, end - 0.228 * direction, direction, r * 1.021, MESH, reach, 18)
    for j in (-1, 0, 1):
        p = end - 0.212 * direction + np.array([-dv, du, 0]) * r * 0.50 * j
        dy = r * math.sqrt(1.0 - (0.50 * j) ** 2)
        g.beam(p - [0, 0, dy], p + [0, 0, dy], 0.044, STEEL, CLOSE)
    g.beam(
        end - np.array([-dv, du, 0]) * r,
        end + np.array([-dv, du, 0]) * r,
        0.044,
        STEEL,
        CLOSE,
    )


class Industrial(Mesh):
    def box(self, x0, z0, x1, z1, low, top, mat, reach=0, cap=None, bottom=False):
        # Folded ducts and machine housings retain a sharp crease even
        # when they share the paint of the round ventilation pipes.
        def folded(material):
            return (43, *material[1:]) if material and material[0] == 44 else material

        super().box(x0, z0, x1, z1, low, top, folded(mat), reach, folded(cap), bottom)

    def emit(self):
        for layer, detail, mesh in super().emit():
            # Folded zinc roofs can be wound in either direction. Keep
            # structural soffits (43) distinct from landable roofing (4).
            roof = (mesh["id"][:, 0] == 4) & (mesh["n"][:, 0, 1] < 0)
            mesh[roof] = mesh[roof, ::-1]
            mesh["n"][roof] *= -1
            # Only round tubing shares normals. Folded fins and beams keep
            # their sharp cross section. Preserve the normal on end caps.
            which = mesh["id"][:, 0] == 44
            if np.any(which):
                v = mesh[which].reshape(-1)
                _, ids = np.unique(v["p"], axis=0, return_inverse=True)
                ns = np.zeros((int(ids.max()) + 1, 3))
                np.add.at(ns, ids, v["n"].astype(float))
                norm = np.linalg.norm(ns, axis=1)
                ok = norm[ids] > 0.5
                v["n"][ok] = np.rint(ns[ids[ok]] * 127 / norm[ids[ok], None])
                mesh[which] = v.reshape(-1, 3)
            yield layer, detail, mesh
