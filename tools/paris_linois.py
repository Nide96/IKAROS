"""Glazed shopping-centre footbridge above rue Linois, Paris 15e.

The IGN orthophoto and BD TOPO walls give the skew and landing points.
Structural envelope from the Beaugrenelle footbridge calculation, Nemetschek
Structural User Contest 2013, p. 125 (31 m span, 5.3 m wide, 8.3 m high).
The transparent midspan is missing from MNT + MNH. Approximate the bearing
levels from the shop floors and the surveyed street at 4.8 m above the Seine.
"""

from itertools import pairwise

import numpy as np


def blocks(boxes, mesh, sectors):
    start = np.array([-537.47, 887.80])
    axis = np.array([-547.02, 917.43]) - start
    span = np.linalg.norm(axis)
    axis /= span
    right = axis[::-1] * [1, -1]
    frame = np.array([[right[0], 0, right[1]], [0, 1, 0], [axis[0], 0, axis[1]]])
    origin = np.array([start[0], 0, start[1]])
    steel, trim = [203, 208, 206], [136, 155, 162]
    parts = []
    quad = [0, 1, 2, 0, 2, 3]

    # Skew both ends into the actual storefronts. Local x is across the
    # gallery, z follows its centreline from Magnetic to Panoramic.
    def world(points):
        p = np.array(points, float)
        p[..., 2] += 0.525 * p[..., 0]
        return p @ frame + origin

    # A closed deck with narrow aluminium fascia bands.
    for y, h, width, tint in [(13.23, 0.42, 4.35, trim), (13.53, 0.18, 4.54, steel)]:
        deck = boxes([[0, y, span / 2]], [[width, h, span + 1.6]], [tint], [18])
        p = world(deck["pos"])
        parts.append(mesh(p, 18, tint))

    # Inner glass gallery, vertical glazing merging into a barrel vault.
    a = np.linspace(0, np.pi, 11)
    profile = np.array(
        [
            [-2.06, 13.61],
            *zip(-2.06 * np.cos(a), 15.67 + 2.06 * np.sin(a)),
            [2.06, 13.61],
        ]
    )
    for i, ((x, y), (u, v)) in enumerate(pairwise(profile)):
        p = world([[x, y, -0.7], [x, y, span + 0.7], [u, v, span + 0.7], [u, v, -0.7]])
        if i in (0, len(profile) - 2):
            st = np.array([[0, 0], [20, 0], [20, 1], [0, 1]])
            parts.append(mesh(p[quad], 3, [94, 135, 150], st[quad], 7))
        else:
            parts.append(mesh(p[quad], 19, [101, 147, 165]))

    # Twin side arches and a diamond lattice of round tubes. Each rib is
    # continuous over the crown, with no free ends in the traffic clearance.
    def tube(x, y, z, r):
        path = world(np.stack(np.broadcast_arrays(x, y, z), axis=-1))
        tangent = np.gradient(path, axis=0)
        tangent /= np.linalg.norm(tangent, axis=1)[:, None]
        side = np.cross(tangent, frame[0])
        side /= np.linalg.norm(side, axis=1)[:, None]
        normal = np.cross(side, tangent)
        t = np.arange(6) * np.pi / 3
        ring = path[:, None] + r * (
            np.cos(t)[:, None] * normal[:, None] + np.sin(t)[:, None] * side[:, None]
        )
        adj = np.roll(ring, -1, axis=1)
        faces = np.stack([ring[:-1], adj[:-1], adj[1:], ring[1:]], axis=2)
        parts.append(mesh(faces[:, :, [0, 1, 2, 0, 2, 3]], 18, steel))

    def bearing(z):
        return 10.83 + 2.19 * np.maximum(0, 1 - (2 * z / span - 1) ** 2)

    z = np.linspace(-0.75, span + 0.75, 13)
    for s in (-1, 1):
        tube(s * 2.50, bearing(z), z, 0.145)
        tube(s * 2.47, 13.33, z[[0, -1]], 0.095)
        tube(s * 2.50, 16.33, z[[0, -1]], 0.085)

    # Offset the two helical families so their end nodes meet on the arches.
    step = span / 6
    for s in (-1, 1):
        for j in range(-2, 6):
            lo, hi = max(-0.5, j * step), min(span + 0.5, (j + 3) * step)
            z = np.linspace(lo, hi, 1 + round((hi - lo) * 4 / step))
            t = (z / step - j) / 3
            angle = np.pi * np.clip((t - 0.25) * 2, 0, 1)
            x = -s * 2.50 * np.cos(angle)
            y = bearing(z) + (16.33 - bearing(z)) * np.minimum(
                1, 4 * np.minimum(t, 1 - t)
            )
            tube(x, y + 2.50 * np.sin(angle), z, 0.095)
    yield from sectors(1, np.concatenate(parts))
