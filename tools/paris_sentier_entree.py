"""Entrance 2 at Sentier and the green trellis at the end of the market.

OSM node 5926169099, steps 54938631. The 2.64 m stair width, risers and
portico are estimates from photos. See docs/v84 for the sources.
"""

import math
import struct
import zlib

import numpy as np
import shapely as sh
from paris_architecture import VERTEX
from paris_cite_letters import inscription
from paris_guichets_sol import boundary
from paris_halles import encode
from paris_halles_mesh import CLOSE, FAR, IRON, MID, Mesh
from paris_sentier_metro import entourage

ENTRY = np.array([4233.36, -1118.66])
DIRECTION = np.array([-5.18, -1.71])
DIRECTION /= np.linalg.norm(DIRECTION)
BASIS = np.array([DIRECTION, DIRECTION[::-1] * [1, -1]])
DARK = (0, (46, 53, 57))
PANEL = (0, (215, 207, 186))
LIGHT = (14, (205, 181, 137))
GREEN = (32, (33, 79, 64))
LEAF = (6, (85, 119, 51))


def descend(patch):
    # Reuse the already recut street tile. The entire shaft lies inside 1521.
    # Preserve the sloping outer lip. The concealed base under the steps
    # keeps the terrain watertight for shoreline and collision queries.
    block = 1521
    n, size, info, data = patch.records[block]
    layer, detail = struct.unpack_from("<II", info)
    old = np.frombuffer(zlib.decompress(data), VERTEX).reshape(-1, 3)
    xy = old["p"][:, :, ::2].astype(float)
    outline = sh.Polygon(
        np.array([(0, -1.34), (5.49, -1.34), (5.49, 1.34), (0, 1.34)]) @ BASIS + ENTRY
    )
    faces = sh.polygons(xy)
    hit = sh.intersects(faces, outline)
    region = faces[hit]
    inner = outline.buffer(-0.032, join_style="mitre")
    network = sh.union_all([outline.boundary, inner.boundary, *sh.boundary(region)])
    fragments = sh.get_parts(sh.polygonize(sh.get_parts(network)))
    tris = sh.get_parts(sh.constrained_delaunay_triangles(fragments))
    coords = sh.get_coordinates(tris).reshape(-1, 4, 2)[:, :3]
    ti, indices = sh.STRtree(region).query(
        sh.points(coords.mean(1)), predicate="within"
    )
    coords = coords[ti]
    sub = old[hit][indices].copy()
    basis = np.concatenate([xy[hit][indices], np.ones((*coords.shape[:2], 1))], axis=2)
    values = np.concatenate((sub["p"][:, :, 1:2], sub["uv"]), axis=2).astype(float)
    q = np.concatenate(
        [coords, np.ones((*coords.shape[:2], 1))], axis=2
    ) @ np.linalg.solve(basis, values)
    local = (coords - ENTRY) @ BASIS.T
    gap = np.minimum.reduce(
        [local[:, :, 0], 5.49 - local[:, :, 0], 1.34 - np.abs(local[:, :, 1])]
    )
    q[:, :, 0] -= np.clip(gap / 0.032, 0, 1) * 3.54
    sub["p"][:, :, ::2] = coords
    sub["p"][:, :, 1] = q[:, :, 0]
    sub["uv"] = q[:, :, 1:]
    a, b, c = np.moveaxis(sub["p"].astype(float), 1, 0)
    normals = np.cross(b - a, c - a)
    flip = normals[:, 1] < 0
    sub[flip] = sub[flip, ::-1]
    normals[flip] *= -1
    sub["n"] = np.rint(
        normals * 127 / np.maximum(np.linalg.norm(normals, axis=1)[:, None], 1.0e-10)
    )[:, None]
    sub = sub[normals[:, 1] > 1.0e-10]
    if not np.array_equal(boundary(old[hit]), boundary(sub)):
        raise ValueError("Broken Sentier street seam")
    patch.records[block] = (
        n,
        size,
        *encode(layer, detail, np.concatenate([old[~hit], sub])),
    )


def stairs(patch, ground):
    descend(patch)
    g = Mesh(lambda p: ENTRY + p @ BASIS)
    entourage(g)
    rise = 0.165
    step = 5.45 / 19
    for i in range(19):
        u = i * step
        h = -rise * (i + 1)
        g.wall((u, -1.32), (u, 1.32), h, h + rise, PANEL)
        g.quad(
            (u, -1.32, h),
            (u, 1.32, h),
            (u + step, 1.32, h),
            (u + step, -1.32, h),
            (0, (137, 132, 120)),
        )
        g.box(
            u + 0.014,
            -1.315,
            u + 0.044,
            1.315,
            h + 0.001,
            h + 0.006,
            LIGHT if i % 5 == 0 else PANEL,
            CLOSE,
        )
    for sign in (-1, 1):
        v = 1.32 * sign
        g.wall((0, v), (5.45, v), -3.23, 0.008, PANEL)
        for j in range(1, 19):
            g.wall(
                (0, v - sign * 0.004),
                (5.445, v - sign * 0.004),
                -j * 0.17,
                -j * 0.17 + 0.008,
                (0, (146, 143, 131)),
                CLOSE,
            )
        g.beam(
            (2.19, sign * 1.351, 0.024), (5.43, sign * 1.207, -1.84), 0.039, IRON, FAR
        )
    g.wall((5.45, 1.32), (5.45, -1.32), -3.18, 0.003, DARK)
    g.wall((5.439, 1.31), (5.439, -1.31), -0.68, -0.08, (0, (30, 49, 73)))
    inscription(
        g, lambda x, d, h: (d, x, h), "SENTIER", -0.506, 5.422, 0.057, PANEL, CLOSE
    )
    for z in (-1.176, 1.176):
        g.beam((5.398, z, -3.15), (5.398, z, -0.75), 0.057, IRON, FAR)
    # Plane under the grille is fitted at the stair corners. Transform local
    # heights together at the very end so the hand rail meets its extension.
    y0 = ground(*ENTRY)
    slope = np.array([(ground(*(ENTRY + v)) - y0) for v in BASIS])
    for key, faces in g.batches.items():
        g.batches[key] = [
            ([(u, v, y0 + h + slope[0] * u + slope[1] * v) for u, v, h in pts], *tail)
            for pts, *tail in faces
        ]
    patch.add(g)


def gateway(patch, ground):
    # Facing the market from Rue Réaumur. The inside of the rounded crown
    # is open. The central lantern and the stone planters stop the aircraft.
    axis = np.array([-0.1223, 0.99249])
    axis /= np.linalg.norm(axis)
    lateral = np.array([axis[1], -axis[0]])
    centre = np.array([4218.95, -1113.25])
    height = ground(*centre)
    g = Mesh(lambda p: centre + p @ np.array([lateral, axis]))

    def pt(x, z, h):
        return x, z, height + h

    for side in (-1, 1):
        x = side * 3.13
        y = ground(*(centre + lateral * x))
        g.box(
            x - 0.47,
            -0.74,
            x + 0.47,
            0.74,
            y - 0.05,
            y + 0.62,
            (21, (161, 151, 134)),
            cap=(0, (77, 62, 46)),
        )
        for j in range(9):
            c = x + 0.203 * math.sin(1.81 * j)
            z = 0.46 * math.cos(1.81 * j)
            g.post(
                (c, z), 0.185, y + 0.62, y + 1.05 + 0.19 * math.sin(j), LEAF, CLOSE, 5
            )
        for z in (-0.188, 0.188):
            for dx in (-0.193, 0.193):
                g.beam(pt(x + dx, z, 0.56), pt(x + dx, z, 4.81), 0.072, GREEN, FAR)
            for i in range(20):
                h = 1.0 + i * 0.197
                g.beam(pt(x - 0.19, z, h), pt(x + 0.19, z, h), 0.042, GREEN, CLOSE)
            for h in (4.39, 4.81):
                g.beam(
                    pt(x + 0.18 * side, z, h), pt(1.59 * side, z, h), 0.076, GREEN, FAR
                )
            for j in range(8):
                t = (1.61 + j * 0.192) * side
                g.beam(pt(t, z, 4.39), pt(t, z, 4.81), 0.044, GREEN, CLOSE)
        for h in (1.3, 2.4, 3.55, 4.6):
            for dx in (-0.19, 0.19):
                g.beam(pt(x + dx, -0.19, h), pt(x + dx, 0.19, h), 0.066, GREEN, MID)

    def polar(theta, z, r):
        return pt(r * math.sin(theta), z, 4.4 + r * math.cos(theta))

    for z in (-0.188, 0.188):
        for j, r in enumerate((1.57, 1.77, 2.46, 2.64)):
            g.strips(
                [polar(t, z, r) for t in np.linspace(-math.pi / 2, math.pi / 2, 45)],
                0.067,
                GREEN,
                FAR if j in (0, 3) else MID,
            )
        for i in range(41):
            t = (i / 40 - 0.5) * math.pi
            g.beam(polar(t, z, 1.57), polar(t, z, 2.64), 0.037, GREEN, MID)
            if z < 0 and i % 2 == 0:  # Each cross tie joins both faces.
                g.beam(
                    polar(t, -0.188, 2.59), polar(t, 0.188, 2.59), 0.041, GREEN, CLOSE
                )
    inscription(
        g,
        lambda x, d, y: polar(-x / 2.1, d, y),
        "MONTORGUEIL",
        1.936,
        -0.249,
        0.097,
        (0, (230, 188, 100)),
        CLOSE,
    )
    g.post((0, 0), 0.027, height + 5.454, height + 5.995, IRON)
    g.post((0, 0), 0.134, height + 5.272, height + 5.488, LIGHT, FAR, 8)
    g.post((0, 0), 0.25, height + 5.49, height + 5.56, GREEN, FAR, 8)
    for i in range(29):
        t = -1.24 + 0.09 * i
        x, z, y = polar(t, 0.13 * math.cos(i * 1.68), 2.673)
        g.post(
            (x, z),
            0.103 + 0.06 * math.sin(i * 1.28),
            y - 0.074,
            y + 0.16 + 0.09 * math.cos(i),
            LEAF,
            CLOSE,
            5,
        )
    patch.add(g)
