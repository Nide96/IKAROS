"""Palais de Chaillot and the Fontaine de Varsovie in the Paris metric frame.

The IGN reservoir is 24 m across with a 40 m round end. The grid below fits
its two long sides, the upper wings and the MNT outside the arena. All basin
heights are relative to the Seine. The MNT inside the reservoir includes a
temporary platform, so those cells cannot be used as the finished elevation.
"""

from itertools import pairwise

import numpy as np
import shapely as sh

# u points northeast, v downhill towards Pont d'Iéna. (u, y, v) is right-handed.
ORIGIN = np.array([-127.66195, -616.82026])
DOWN = np.array([0.70861696, 0.70559337])
RIGHT = DOWN[::-1] * [1, -1]
FRAME = np.stack([RIGHT, DOWN], 1)
WATER, SPRAY, GRASS = 29, 30, 31
STONE = [203, 191, 170]
TRIM = [231, 218, 191]
GREY = [157, 151, 141]
PAVING = [181, 174, 158]
BRONZE = [77, 89, 80]
JET = [218, 239, 242]
TURQUOISE = [56, 149, 151]
LEVEL = 10.14
DECK = 10.52


def palace_roofs(triangles):
    """Project the actual roof triangles, preserving the gap between the wings."""
    pieces = triangles("palais-de-chaillot", "near")
    roof = np.vstack([v[:, :, [0, 2]] for name, _, v in pieces if name == "roof"])
    return sh.union_all(sh.polygons(roof))


def clear_facades(trees, roofs):
    """Reject trunks inside Chaillot and trim crowns which pierce its walls."""
    x, z = trees[:, 0], trees[:, 2]
    near = (abs(x - ORIGIN[0]) < 260) & (abs(z - ORIGIN[1]) < 260)
    if not near.any():
        return trees
    gap = sh.distance(roofs, sh.points(x[near], z[near]))
    # All three crown meshes extend just under four metres at scale 1.
    trees[near, 3] = np.minimum(trees[near, 3], gap / 4.0)
    return trees[~near | (trees[:, 3] >= 0.24)]


def palace(material, triangles):
    """Keep both wings, statues and parvis. Replace the old sloping pool."""
    if material in ("garden", "spray", "water"):
        return None
    if material == "stone":
        uv = (triangles[:, :, [0, 2]] - ORIGIN) @ FRAME
        # The old central stair flights and planters are separate boxes.
        replace = (
            (np.abs(uv[:, :, 0]).max(1) < 61)
            & (uv[:, :, 1].min(1) > 55)
            & (triangles[:, :, 1].max(1) < 11.9)
        )
        triangles = triangles[~replace]
    # The source parvis is at local y=12. Keep walls and windows rigid.
    triangles[:, :, 1] += 22.1
    return triangles


def excavate(ground, openings, offset):
    """Lower the terrain *under* the built platforms, leaving the roads intact."""
    x0, z0 = offset + [-150, -622]
    xx, zz = np.meshgrid(np.arange(-150, 106), np.arange(-622, -378))
    u, v = ((np.stack([xx, zz], 2) - ORIGIN) @ FRAME).transpose(2, 0, 1)
    u = np.abs(u)
    patch = ground[z0 : z0 + len(zz), x0 : x0 + xx.shape[1]]
    clear = openings[z0 : z0 + len(zz), x0 : x0 + xx.shape[1]]
    # The layer under the terraces is never the visible finish. Extend each
    # cut beyond its rim by a terrain sample to cover diagonal grid edges.
    for width, start, end, bed in [
        (50, 55, 96, 18.5),
        (34, 111, 267, 9.0),
    ]:
        d = np.maximum.reduce([u - width, start - v, v - end])
        ease = np.clip((3.3 - d) / 3.0, 0, 1)
        if start == 111:
            # Follow the outer walks with a solid strip under the curb.
            # Inside the broad upper wings the last water step is much
            # lower, so taper the cut under the lateral coping.
            outer = np.interp(
                v,
                [110, 122, 140, 151, 200, 234, 240, 268],
                [18.25, 17.1, 16.85, 16.1, 13.45, 11.63, 10.0, 10.0],
            )
            shoulder = np.interp(v, [130, 140, 151, 158], [21.0, 31.0, 31.0, 22.0])
            deep = np.interp(
                v,
                [110, 117, 129, 136, 140, 150, 158],
                [17.95, 16.55, 15.9, 12.5, 8.6, 6.0, 9.0],
            )
            bed = deep + (outer - deep) * np.clip(
                (u - shoulder) / (34.0 - shoulder), 0.0, 1.0
            )
        else:
            # The staircase is solid. Avoid a trench outside its side wall.
            outer = np.interp(v, [55, 66, 96], [33.4, 33.15, 18.96])
            bed = bed + (outer - bed) * np.clip((u - 41.0) / 8.0, 0.0, 1.0)
            bed = np.maximum(
                bed,
                np.interp(v, [55, 59, 63, 90, 96], [33.15, 32.8, 18.5, 18.5, 18.96]),
            )
        patch -= np.maximum(patch - bed, 0) * ease
        clear |= d < 0.8


def blocks(mesh, boxes, sectors):
    """Author masonry, water and transparent jets as independent draw batches."""
    solids, surfaces, water, jets = [], [], [], []
    quad = [0, 1, 2, 0, 2, 3]

    def world(p):
        p = np.array(p, float)
        p[..., [0, 2]] = p[..., [0, 2]] @ FRAME.T + ORIGIN
        return p

    def box(a, b, v, w, y, h, color=STONE, mat=8):
        # Input is the two opposite plan corners, then bottom and top levels.
        assert a != b and w > v and h > y
        solids.append(
            (
                [(a + b) / 2, (y + h) / 2, (v + w) / 2],
                [abs(b - a), h - y, w - v],
                color,
                mat,
            )
        )

    def face(corners, color=STONE, mat=8, up=False, st=None, tag=0):
        batch = water if mat == WATER else jets if mat == SPRAY else surfaces
        points = np.asarray(corners, float)[quad]
        uv = points[:, [0, 2]] if st is None else np.array(st)[quad]
        batch.append(mesh(world(points), mat, color, uv, tag, up=up))

    def panel(a, b, v, w, h, l=None, mat=8, color=PAVING):
        if l is None:
            l = h
        face([[a, h, v], [a, l, w], [b, l, w], [b, h, v]], color, mat, True)

    def pool(a, b, v, w, h):
        panel(a, b, v, w, h, mat=WATER, color=TURQUOISE)

    def stairs(a, b, start, end, upper, lower, count):
        # Individual risers make the same silhouette in the collision mesh.
        run = (end - start) / count
        rise = (upper - lower) / count
        for i in range(count):
            v = start + i * run
            h = upper - (i + 1) * rise
            box(a, b, v, v + run, lower - 1.6, h, TRIM if i % 10 == 0 else PAVING)

    def segment(points, radii, color, kind, tag=0, sides=8):
        # A continuous tube, with transported cross-section along a planar
        # parabola. The second texture coordinate is flight time.
        points = np.asarray(points)
        delta = np.gradient(points, axis=0)
        tangent = delta / np.linalg.norm(delta, axis=1)[:, None]
        side = np.cross(tangent, [1.0, 0.0, 0.0])
        side /= np.linalg.norm(side, axis=1)[:, None]
        normal = np.cross(side, tangent)
        t = np.linspace(0, 1, len(points))
        u = np.linspace(0, 1, sides + 1)
        a = u[None, :, None] * 2 * np.pi
        radius = np.broadcast_to(radii, (len(points),))
        loop = points[:, None] + radius[:, None, None] * (
            np.cos(a) * normal[:, None] + np.sin(a) * side[:, None]
        )
        ix = (
            np.arange(loop.shape[0] * loop.shape[1])
            .reshape(loop.shape[:2])[:-1, :-1]
            .ravel()
        )
        ix = ix[:, None] + np.array([0, 1, sides + 2, sides + 1])[quad]
        st = np.stack(np.meshgrid(u, t), axis=2).reshape(-1, 2)
        batch = jets if kind == SPRAY else surfaces
        batch.append(mesh(world(loop.reshape(-1, 3)[ix]), kind, color, st[ix], tag))

    # Theatre frontage below the open parvis. The paths around it retain
    # the cross-street at v=106 instead of burying it in the fountain.
    box(-50, 50, 54.8, 66.0, 17.65, 33.94)
    box(-50, 50, 65.96, 66.65, 33.36, 33.96, TRIM)
    box(-40, 40, 66.0, 78, 17.65, 20.44, PAVING)
    stairs(-40, 40, 78, 84.0, 20.44, 19.52, 6)
    for i in range(-5, 6):
        x = i * 6.5
        box(x - 2.67, x + 2.67, 66.0, 66.12, 20.44, 25.9, [58, 76, 80], 19)
        for k in (-1, 0, 1):
            box(
                x + k * 1.35 - 0.055,
                x + k * 1.35 + 0.055,
                66.12,
                66.18,
                20.44,
                25.9,
                BRONZE,
                18,
            )
        box(x - 2.67, x + 2.67, 66.12, 66.18, 24.05, 24.18, BRONZE, 18)
        box(x - 2.64, x + 2.64, 66.0, 66.3, 25.9, 26.24, TRIM)
    for x in np.linspace(-35.75, 35.75, 12):
        box(x - 0.46, x + 0.46, 66, 66.81, 20.44, 31.72, TRIM)
    box(-39.7, 39.7, 66.0, 67.05, 31.72, 32.13, TRIM)
    for s in (-1, 1):
        stairs(40 * s, 50 * s, 66.0, 96.0, 33.94, 19.35, 80)
        box(39.4 * s, 40 * s, 66, 78.0, 20.44, 21.0, TRIM)
    # A lower forecourt runs into the natural grade before the road.
    panel(-40, 40, 84, 98.5, 19.52, 19.07)
    for s in [-1, 1]:
        face(
            [
                [40 * s, 19.52, 84],
                [40 * s, 19.07, 98.5],
                [40 * s, 17.3, 98.5],
                [40 * s, 17.3, 84],
            ]
        )
    box(-34, 34, 110.5, 112.3, 15.0, 18.63, PAVING)
    stairs(-34, 34, 112.3, 118.0, 18.63, 17.53, 7)
    box(-34, 34, 118.0, 121.9, 8.5, 17.53, PAVING)
    box(-11.6, 11.6, 121.9, 129.5, 8.5, 17.53, PAVING)

    # Central spillway, five groups of four bronze cannons. Throw 50 m.
    box(-11.6, 11.6, 129.5, 134.0, 8.5, 15.92, GREY)
    box(-11.6, 11.6, 129.5, 129.98, 15.92, 17.72, TRIM)
    pool(-11.6, 11.6, 129.98, 134.0, 16.12)
    box(-11.6, 11.6, 134.0, 140.5, 8.5, 14.4, GREY)
    pool(-11.6, 11.6, 134.0, 140.5, 14.79)
    box(-11.6, 11.6, 140.5, 151.12, 8.5, 9.12, GREY)
    pool(-11.6, 11.6, 140.5, 151.12, LEVEL)
    for x in np.arange(-2, 3) * 4.45:
        box(x - 1.73, x + 1.73, 130.3, 133.7, 15.92, 16.57, STONE)
        box(x - 1.8, x + 1.8, 131.65, 133.3, 16.57, 16.82, GREY)
        for j in range(4):
            u = x + (j - 1.5) * 0.8

            def gun(v, u=u):
                return [u, 17.3 + 0.599 * (v - 134.0), v]

            segment(
                [gun(132.95), gun(133.12), gun(133.62), gun(133.93), gun(134.0)],
                [0.29, 0.312, 0.164, 0.177, 0.154],
                BRONZE,
                18,
            )
            t = np.linspace(0, 1, 25)
            path = np.column_stack(
                [
                    np.full_like(t, u),
                    17.3 + (LEVEL - 17.3) * t + 37.0 * t * (1 - t),
                    134 + 50 * t,
                ]
            )
            segment(path, 0.109 + 0.16 * t + 0.34 * t * t, JET, SPRAY, 1)

    def fall(xa, xb, v, upper, lower, reach=0.6):
        # Parameterisation shared with cylindrical jets, but planar water.
        for i in range(5):

            def lip(u, t):
                return [u, upper - (upper - lower) * t * t, v + reach * t]

            a, b = i / 5, (i + 1) / 5
            face(
                [lip(xa, a), lip(xb, a), lip(xb, b), lip(xa, b)],
                JET,
                SPRAY,
                st=[[0, a], [1, a], [1, b], [0, b]],
                tag=4,
            )

    fall(-11.6, 11.6, 134.0, 16.12, 14.79)
    fall(-11.6, 11.6, 140.5, 14.79, LEVEL, 1.3)

    # The reservoir outline widens on both sides behind the main pool.
    # Eight water stairs feed the low pool. Level boundaries are horizontal,
    # including the wing pools, independent of the site's terrain normals.
    for s in (-1, 1):
        box(s * 11.6, s * 12.16, 121.9, 134.25, 8.5, 17.79, TRIM)
        box(s * 11.6, s * 12.16, 134.25, 140.5, 8.5, 16.63, TRIM)
        box(s * 12.16, s * 24.1, 121.9, 134.25, 8.5, 16.36, GREY)
        pool(s * 12.16, s * 24.1, 121.9, 134.25, 16.81)
        box(s * 24.1, s * 34, 121.9, 134.25, 8.5, 17.53, PAVING)
        box(s * 24.1, s * 24.68, 121.9, 134.25, 17.53, 17.79, TRIM)
        box(s * 17.3, s * 34, 134.25, 140.5, 8.5, 17.44, PAVING)
        box(s * 17.3, s * 17.86, 134.25, 140.5, 17.44, 17.73, TRIM)
        box(s * 17.86, s * 24.1, 134.25, 134.85, 17.44, 17.73, TRIM)
        # Neck between the upper reservoir and its wider return.
        box(s * 12.16, s * 17.3, 134.25, 140.5, 8.5, 15.87, GREY)
        pool(s * 12.16, s * 17.3, 134.25, 140.5, 16.21)
        fall(s * 12.16, s * 17.3, 134.25, 16.81, 16.21)
        box(s * 30.25, s * 34, 140.5, 151.12, 8.5, 17.15, PAVING)
        for i in range(4):
            h = 16.21 - (i + 1) * (16.21 - LEVEL) / 5
            v = 140.5 + i * 2.5
            if i < 3:
                box(s * 11.6, s * 12.16, v, v + 2.5, 8.5, h + 0.5, TRIM)
            box(s * 12.16, s * 30.25, v, v + 2.5, 8.5, h - 0.2, GREY)
            pool(s * 12.16, s * 30.25, v, v + 2.5, h)
            fall(
                s * 12.16,
                s * (17.3 if i == 0 else 30.25),
                v,
                h + (16.21 - LEVEL) / 5,
                h,
                0.81,
            )
        # Upper wings end over the lower promenade. Drain the inner ends
        # into the water rather than over the footpath.
        box(s * 11.6, s * 30.25, 150.5, 151.12, 8.5, 11.71, TRIM)
        box(s * 11.6, s * 12.16, 148.0, 150.5, 8.5, 11.154, GREY)
        pool(s * 11.6, s * 12.16, 148.0, 150.5, 11.354)
        face(
            [
                [s * 11.6, 11.354, 148.0],
                [s * 11.6, 11.354, 150.5],
                [s * 10.88, LEVEL, 150.5],
                [s * 10.88, LEVEL, 148.0],
            ],
            JET,
            SPRAY,
            st=[[0, 0], [1, 0], [1, 1], [0, 1]],
            tag=4,
        )

    # Lower reflecting pool and the half-round end facing Place de Varsovie.
    pool(-12.0, 12.0, 151.12, 240.25, LEVEL)
    box(-12.0, 12.0, 151.12, 240.25, 8.2, 9.12, GREY)
    for s in (-1, 1):
        box(s * 12, s * 12.69, 151.12, 239.56, 8.35, DECK, STONE)
        box(s * 11.91, s * 12.79, 151.12, 239.56, DECK, 10.70, TRIM)
        box(s * 12.69, s * 17.0, 151.12, 239.56, 8.35, DECK, PAVING)
        box(s * 12.0, s * 34.0, 239.56, 240.25, 8.35, DECK, STONE)
        box(s * 11.91, s * 19.75, 239.56, 240.25, DECK, 10.70, TRIM)
    corner = np.arctan2(26.0, 34.0)
    angles = np.sort(np.r_[np.linspace(0, np.pi, 49), corner, np.pi - corner])
    center = [0, LEVEL, 240.25]
    for a, b in pairwise(angles):

        def arc(angle, r, h):
            return [r * np.cos(angle), h, 240.25 + r * np.sin(angle)]

        def edge(angle, h):
            reach = 1 / max(abs(np.cos(angle)) / 34.0, np.sin(angle) / 26.0)
            return arc(angle, reach, h)

        # A fan for the water, a continuous curved coping and the outer apron.
        water.append(
            mesh(
                world([center, arc(a, 19.75, LEVEL), arc(b, 19.75, LEVEL)]),
                WATER,
                TURQUOISE,
                [
                    [0, 240.25],
                    np.array(arc(a, 19.75, LEVEL))[[0, 2]],
                    np.array(arc(b, 19.75, LEVEL))[[0, 2]],
                ],
                up=True,
            )
        )
        face(
            [
                arc(a, 19.75, 8.22),
                arc(a, 19.75, 10.7),
                arc(b, 19.75, 10.7),
                arc(b, 19.75, 8.22),
            ]
        )
        face(
            [
                arc(a, 19.75, 10.7),
                arc(a, 20.44, 10.7),
                arc(b, 20.44, 10.7),
                arc(b, 19.75, 10.7),
            ],
            TRIM,
            up=True,
        )
        face(
            [
                arc(a, 20.44, 10.7),
                arc(a, 20.44, 8.22),
                arc(b, 20.44, 8.22),
                arc(b, 20.44, 10.7),
            ]
        )
        face(
            [arc(a, 20.44, DECK), edge(a, DECK), edge(b, DECK), arc(b, 20.44, DECK)],
            PAVING,
            up=True,
        )
        face([edge(a, DECK), edge(a, 8.22), edge(b, 8.22), edge(b, DECK)], GREY)
    # Vertically planted jets, 6 tall columns and 28 smaller sheaves per bank.
    for s in [-1, 1]:
        for count, u, height, tag, radius in [
            (6, 8.35, 7.0, 2, 0.39),
            (28, 10.58, 4.0, 3, 0.22),
        ]:
            for v in np.linspace(156.0, 235.0, count):
                t = np.array([0.0, 0.11, 0.48, 0.76, 0.93, 1.0])
                path = np.column_stack(
                    [np.full_like(t, s * u), LEVEL + height * t, np.full_like(t, v)]
                )
                segment(
                    path,
                    radius * np.array([0.59, 0.48, 0.78, 1.13, 1.25, 0.04]),
                    JET,
                    SPRAY,
                    tag,
                )
                segment(
                    [[s * u, 9.1, v], [s * u, LEVEL + 0.028, v]],
                    radius * 0.63,
                    BRONZE,
                    18,
                )

    # Sloping lawns. A continuous coping, paved upper and lower walks and
    # stone steps connect the reservoir to the flanking avenues.
    def grade(v):
        return np.interp(v, [151.12, 200, 240.25], [16.61, 13.93, 11.78])

    for s in [-1, 1]:
        a, b, c = s * 17, s * 29.4, s * 34
        cuts = [151.12, 155.0, 180.0, 199.0, 211.0, 215.0, 239.56]
        for j, (v, w) in enumerate(pairwise(cuts)):
            h, l = grade(v), grade(w)
            panel(b, c, v, w, h, l)
            face([[c, h, v], [c, l, w], [c, 8.35, w], [c, 8.35, v]], STONE)
            if j in (0, 4):
                n = round((h - DECK) / 0.177)
                for i in range(n):
                    x = a + (b - a) * i / n
                    box(
                        x,
                        x + (b - a) / n,
                        v,
                        w,
                        8.35,
                        DECK + (h - DECK) * (i + 0.5) / n,
                        PAVING,
                    )
            else:
                # The narrow limestone edging follows the lawn on both sides.
                panel(a, a + s * 0.33, v, w, DECK + 0.19, DECK + 0.19, color=TRIM)
                face(
                    [
                        [a, DECK, v],
                        [a, DECK + 0.19, v],
                        [a, DECK + 0.19, w],
                        [a, DECK, w],
                    ],
                    STONE,
                )
                face(
                    [
                        [a + s * 0.33, DECK + 0.19, v],
                        [a + s * 0.33, DECK + 0.19, w],
                        [b - s * 0.25, l, w],
                        [b - s * 0.25, h, v],
                    ],
                    [92, 130, 54],
                    GRASS,
                    True,
                )
                panel(b - s * 0.25, b, v, w, h, l, color=STONE)
                for z, top in [(v, h), (w, l)]:
                    if z not in [155.0, 211.0, 215.0, 239.56]:
                        continue
                    face(
                        [[a, DECK + 0.19, z], [b, top, z], [b, 8.35, z], [a, 8.35, z]],
                        STONE,
                    )
        # Retaining curb across the short ends of the high walks.
        for z, top in [(151.12, grade(151.12)), (239.56, grade(239.56))]:
            face([[b, top, z], [c, top, z], [c, 8.35, z], [b, 8.35, z]], STONE)
        # A tall lamp is inappropriate directly on the low walk. Pairs of
        # low bronze rail sections mark its limits without closing access.
        for v in np.arange(157.0, 237.0, 6):
            if 206 < v < 217:
                continue
            for z in [v, v + 2.6, v + 5.2]:
                box(s * 16.64, s * 16.71, z, z + 0.08, DECK, DECK + 0.82, BRONZE, 18)
            for hi in (0.41, 0.8):
                box(
                    s * 16.64,
                    s * 16.71,
                    v,
                    v + 5.28,
                    DECK + hi - 0.032,
                    DECK + hi + 0.032,
                    BRONZE,
                    18,
                )

    centers, sizes, colors, materials = zip(*solids)
    surfaces.append(
        boxes(
            world(centers), sizes, colors, materials, np.tile(DOWN, (len(centers), 1))
        )
    )
    for layer, batch in [(1, surfaces), (1, water), (2, jets)]:
        yield from sectors(layer, np.concatenate(batch))
