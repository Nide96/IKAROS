"""Logis, stair tower and connected slate roofscape of the bibliothèque Forney."""

from itertools import pairwise
from math import cos, sin

import numpy as np
import shapely as sh
from paris_halles_mesh import (
    CLOSE,
    FAR,
    IRON,
    LIME,
    MID,
    STONE,
    WARM,
    circle,
    plane,
    sides,
)
from paris_industrial import lathe, loft
from paris_montmartre import lettering
from paris_ordres import LEAD, SLATE
from paris_paroisses import course
from paris_quais import band
from paris_sens_detail import (
    ASHLAR,
    CHISEL,
    LIGHT,
    PIPE,
    REVEAL,
    SHINGLE,
    cornice,
    door,
    dormer,
    facade,
    gable,
    ogive,
    pin,
    shifted,
    turret,
    window,
)
from paris_sens_porch import EAVE

BRICK = (0, (151, 90, 66))
CAP = (43, (64, 70, 80))


def pitch(g, tri, mat):
    """The lower ranges have a nearly level strip astride the ridge.
    Split each slope at shared eave-to-ridge stations. Use the same
    interpolation on either side of every hip and valley."""
    low = [np.asarray(p) for p in tri if p[2] == EAVE]
    high = [np.asarray(p) for p in tri if p[2] != EAVE]
    if not low or not high:
        g.tri(*tri, mat, FAR, uv=[p[:2] for p in tri])
        return
    a, b = low[0], low[-1]
    c, d = high[0], high[-1]
    for t, extra in ((0.22, 0.065), (0.52, 0.56), (0.79, 1.008), (1.0, 0.0)):

        def point(u, v, t=t, extra=extra):
            p = u * (1 - t) + v * t
            p[2] += extra * (1.0 if 24.7 < v[2] < 25 else 0.31 if v[2] < 24.7 else 0.05)
            return p

        i, j = point(low[0], c), point(low[-1], d)
        if not np.array_equal(a, b):
            g.tri(a, b, j, mat, FAR, uv=[v[:2] for v in (a, b, j)])
        if not np.array_equal(i, j):
            g.tri(a, j, i, mat, FAR, uv=[v[:2] for v in (a, j, i)])
        a, b = i, j


def roofs(g, h):
    """Continuous hips and valleys. Every elevation belongs to the same
    eave ring. Shared ridge endpoints avoid cracks between oblique wings."""
    w = h.outline
    heights = h.top

    def roof(i):
        return (*w[i], EAVE)

    f, _ = plane(w[6], w[0])
    joint = f(24.55, EAVE)
    nw = f(4.74, heights["logis"], -4.505)
    west = f(24.52, heights["logis"], -4.57)
    sw = (-15.505, 14.119, heights["south"])
    south = (5.877, 17.488, heights["south"])
    se = (19.91, 17.575, heights["south"])
    ne = (19.842, 6.746, heights["porch"])
    east = (15.36, -0.79, heights["porch"])
    lower = (1.34, -14.12, heights["north"])
    end = (9.44, -17.176, heights["north"])
    # The eave is one ring. The order here follows successive outside,
    # then inside slopes of each of the four wings.
    facets = [
        (6, joint, west, nw),
        (6, nw, 7),
        (7, nw, lower, 8),
        (8, lower, end, 9),
        (9, end, 11),
        (11, end, lower, 12),
        (12, lower, nw, 16),
        (16, nw, west, 17),
        (17, west, sw, 22),
        (joint, 0, sw, west),
        (0, 38, sw),
        (38, 35, south, sw),
        (35, 33, se, south),
        (22, sw, south),
        (22, south, se, 23),
        (33, 29, ne, se),
        (29, 27, east, ne),
        (27, 26, east),
        (26, 25, east),
        (25, 24, ne, east),
        (24, 23, se, ne),
    ]
    footprint = []
    for j, facet in enumerate(facets):
        loop = [roof(p) if isinstance(p, int) else p for p in facet]
        mat = SHINGLE if j in (1, 5, 8, 11, 14, 17, 19) else SLATE
        for a, b in pairwise(loop[1:]):
            tri = [loop[0], a, b]
            footprint.append(sh.Polygon([p[:2] for p in tri]))
            pitch(g, tri, mat)
    target = sh.Polygon(
        [
            w[i]
            for i in (
                0,
                6,
                7,
                8,
                9,
                11,
                12,
                16,
                17,
                22,
                23,
                24,
                25,
                26,
                27,
                29,
                33,
                35,
                38,
            )
        ]
    )
    if (
        sh.union_all(footprint).symmetric_difference(target).area > 1e-5
        or abs(sum(p.area for p in footprint) - target.area) > 1e-5
    ):
        raise ValueError("Check Sens roof seams")
    for chain in (
        (nw, west, sw, south, se, ne, east),
        (nw, lower, end),
        (roof(9), end, roof(11)),
        (roof(6), nw, roof(16)),
        (roof(0), sw, roof(22)),
        (roof(33), se, roof(23)),
        (roof(29), ne, roof(24)),
        (roof(26), east, roof(27)),
    ):
        g.strips(chain, 0.122, LEAD, FAR, 0.139)
    # Three gables rise above the principal pitches on the end walls.
    for a, b, x, r, peak, length in (
        (6, 0, 32.42, 4.41, "gable_w", 7.75),
        (33, 29, 4.1, 3.126, "gable_se", 5.91),
        (25, 24, 2.60, 2.835, "gable_e", 4.174),
    ):
        f, _ = plane(w[a], w[b])
        crown = heights[peak]
        for s in (-1, 1):
            g.quad(
                f(x + r * s, EAVE - 0.15, 0.165),
                f(x, crown, 0.165),
                f(x, crown - 1.09, -length),
                f(x + r * s, EAVE - 0.16, -length),
                SHINGLE,
            )
        g.beam(f(x, crown, 0.06), f(x, crown - 1.09, -length), 0.132, LEAD, FAR)
    for name, angle, length, finish in [
        ("chimney_w", 0.162, 1.94, ASHLAR),
        ("chimney_s", 0.159, 1.86, BRICK),
        ("chimney_e", -0.373, 1.32, ASHLAR),
    ]:
        x, z, t, *_ = h.data["peaks"][name]
        direction = np.array([cos(angle), sin(angle)])
        f, _ = plane(
            np.array([x, z]) - 0.5 * direction, np.array([x, z]) + 0.5 * direction
        )
        for width, depth, b, high, mat in [
            (length * 0.5, 0.34, 21.52, t - 0.13, finish),
            (length * 0.5 + 0.119, 0.446, t - 0.19, t, LEAD),
            (length * 0.5 + 0.063, 0.39, t - 1.445, t - 1.323, CHISEL),
        ]:
            loop = [
                f(0.5 + u, 0, d)[:2]
                for u, d in (
                    (-width, -depth),
                    (width, -depth),
                    (width, depth),
                    (-width, depth),
                )
            ]
            g.solid(loop, b, high, mat, FAR)
        for i in range(3):
            g.post(
                f(0.5 + (i - 1) * length * 0.28, 0)[:2],
                0.113,
                t - 0.012,
                t + 0.054,
                CAP,
                MID,
                8,
            )


def rear(g, h):
    w = h.outline
    # Façade on the lower garden. Five high windows, a small wicket,
    # carved and painted dormers alternating, then the end gable.
    f, n = facade(g, w[6], w[0], EAVE, LIGHT)
    course(g, f, 0, 27.23, 12.611, 0.154, 0.251, STONE)
    course(g, f, 0, 27.25, 16.79, 0.142, 0.133, WARM)
    cornice(g, f, 27.967, EAVE)
    for j, x in enumerate((6.363, 10.957, 16.767, 20.889, 24.877)):
        window(g, f, x, 13.114, 17.976, 0.834)
        if j < 4:
            window(g, f, x, 9.24, 11.86, 0.881, True, True)
        else:
            door(g, f, x, 8.593, 0.623, 10.455, 0.443)
            pin(g, f, x, 11.13, 0.855, STONE)
        dormer(g, f, x, EAVE, "wood" if j % 2 == 0 else "stone", 0.893)
    gable(g, f, 32.42, EAVE, 4.41, h.top["gable_w"])
    for b in (12.725, 16.515, 19.239):
        course(g, f, 27.82, n, b, 0.172, 0.213, STONE)
    for x in (30.42, 33.307):
        window(g, f, x, 13.393, 15.971, 0.709)
        window(g, f, x, 16.821, 18.79, 0.728)
        window(g, shifted(f, 0, 0.177), x, 20.475, 21.964, 0.337, False)
        window(g, f, x, 9.77, 11.47, 0.582, True, True)
    x, z, t, *_ = h.data["peaks"]["turret_w"]
    turret(g, x, z, 1.327, t, 13.37, 0.314)
    f, n = facade(g, w[7], w[6], EAVE)
    cornice(g, f, n, EAVE, (12.48, 16.716))
    f, n = facade(g, w[8], w[7], EAVE)
    cornice(g, f, n, EAVE, (12.307, 16.596))
    window(g, f, n * 0.49, 13.226, 15.866, 0.386, False)
    f, n = facade(g, w[9], w[8], EAVE)
    cornice(g, f, n, EAVE, (12.297, 16.596))
    for x in (1.69, 5.468, 9.271):
        window(g, f, x, 10.165, 11.63, 0.457, False, True)
        window(g, f, x, 13.216, 15.832, 0.761)
        window(g, f, x, 17.19, 18.762, 0.614)
        dormer(g, f, x, EAVE, "small", 0.608)
    f, n = facade(g, w[11], w[9], EAVE)
    cornice(g, f, n, EAVE, (12.307, 16.596))
    window(g, f, n * 0.5, 13.169, 15.89, 0.776)
    window(g, f, n * 0.5, 9.691, 11.571, 0.568, True, True)
    for side in (0.611, n - 0.611):
        for j in range(4):
            course(
                g,
                f,
                side - 0.364,
                side + 0.364,
                9.27 + 0.817 * j,
                0.465,
                0.126,
                STONE,
                MID,
            )


def court(g, h):
    w = h.outline
    f, n = facade(g, w[23], w[22], EAVE)
    cornice(g, f, n, EAVE, (11.17,))
    for j, x in enumerate((1.993, 5.404, 9.278, 13.224, 17.458)):
        if j != 3:
            window(g, f, x, 8.755, 10.545, 0.659, j == 0, j > 0)
        else:
            door(g, f, x, 7.886, 1.498, 10.137, 0.557, True)
            course(g, f, x - 1.759, x + 1.759, 11.388, 0.237, 0.302, LIME)
        window(g, f, x, 12.021, 14.636, 0.664 if j != 1 else 0.371, j != 1)
        window(g, f, x, 16.421, 18.287, 0.638 if j != 1 else 0.345, j != 1)
        dormer(
            g,
            f,
            x,
            EAVE,
            "small" if j in (1, 3) else "wood",
            0.542 if j in (1, 3) else 0.805,
        )
    door(g, f, 20.13, 7.871, 0.417, 9.983, 0.17)
    window(g, f, 20.13, 10.65, 11.331, 0.278, False)
    # Principal range opposite the entrance.
    f, n = facade(g, w[17], w[16], EAVE, LIGHT)
    cornice(g, f, n, EAVE, (12.59, 16.881))
    for j, x in enumerate((2.29, 6.62, 10.99, 15.126, 18.303)):
        if j == 2:
            door(g, f, x, 8.041, 1.172, 10.883, 0.374, True)
            course(g, f, x - 1.456, x + 1.456, 11.663, 0.194, 0.308, LIGHT)
            lettering(g, shifted(f, x, 0), "FORNEY", 11.897, 0.08, 0.063, PIPE)
        else:
            window(g, f, x, 8.987, 11.799, 0.849, True, True)
        window(g, f, x, 13.355, 17.919, 0.845)
        dormer(g, f, x, EAVE, "stone" if j in (1, 3) else "wood", 0.817)
    f, n = facade(g, w[12], w[11], EAVE)
    cornice(g, f, n, EAVE, (12.449, 16.633))
    for x in (1.832, 5.74):
        door(g, f, x, 8.237, 0.691, 10.577, 0.386)
        window(g, f, x, 13.207, 15.895, 0.704)
        window(g, f, x, 17.196, 18.589, 0.528)
        dormer(g, f, x, EAVE, "small", 0.576)
    f, n = facade(g, w[16], w[12], EAVE)
    # Fit the observed round drum separately from its eccentric summit.
    tx, tz, t, *_ = h.data["peaks"]["turret_n"]
    x, z = 5.70, -11.81
    lathe(g, x, z, [(7.63, 1.731), (21.937, 1.731), (22.071, 1.88)], ASHLAR, FAR, 10)
    for y in (8.471, 12.386, 16.677, 19.388, 21.784):
        lathe(
            g,
            x,
            z,
            [(y - 0.114, 1.677), (y, 1.847), (y + 0.131, 1.742)],
            STONE,
            MID,
            10,
        )
    rings = []
    for y, r, taper in [
        (22.065, 1.981, 0),
        (22.535, 1.702, 0.08),
        (t - 0.24, 0.11, 0.95),
        (t, 0.041, 1.0),
    ]:
        centre = (x + (tx - x) * taper, z + (tz - z) * taper)
        rings.append([(*p, y) for p in circle(centre, r, 10)])
    loft(g, rings, SHINGLE, FAR, cap=True)
    for a in (0.28, 0.95, 1.62, 2.29):
        f, _ = plane(
            (x + 1.685 * cos(a) - 0.5 * sin(a), z + 1.685 * sin(a) + 0.5 * cos(a)),
            (x + 1.685 * cos(a) + 0.5 * sin(a), z + 1.685 * sin(a) - 0.5 * cos(a)),
        )
        for b in (9.267, 13.245, 17.226, 20.082):
            window(g, f, 0.5, b, b + 1.161, 0.245, False)


def figuier(g, h):
    w = h.outline
    # Street elevations: deep red service gate, barred openings, vents and
    # unequal bays below the changing roof direction on rue du Figuier.
    for i, (left, right, positions) in enumerate(
        (
            (0, 38, [3.06, 5.944]),
            (38, 35, [2.421, 6.534, 15.396, 18.523]),
            (35, 33, [2.612, 6.843, 11.28, 14.42]),
        )
    ):
        f, n = facade(g, w[left], w[right], EAVE)
        cornice(g, f, n, EAVE, (11.526, 16.302))
        for j, x in enumerate(positions):
            if (i + j) % 3 != 0:
                window(g, f, x, 9.066, 10.873, 0.369, False, True)
            for off in (-0.471, 0.427):
                band(
                    g,
                    f,
                    x + off - 0.254,
                    x + off + 0.254,
                    8.302,
                    8.59,
                    REVEAL,
                    0.04,
                    MID,
                )
                band(
                    g,
                    f,
                    x + off - 0.26,
                    x + off + 0.26,
                    8.406,
                    8.443,
                    IRON,
                    0.079,
                    CLOSE,
                )
            window(g, f, x, 12.892, 15.608, 0.672 if j % 2 == 0 else 0.418, j % 2 == 0)
            window(g, f, x, 17.166, 18.71, 0.499, False)
            if j % 2 == 1 or i == 1:
                dormer(
                    g,
                    f,
                    x,
                    EAVE,
                    "small" if j % 2 == 0 else "wood",
                    0.617 if j % 2 == 0 else 0.817,
                )
        if i == 1:
            door(g, f, 10.83, 7.973, 1.669, 10.833, 0.918)
            ogive(g, f, 10.83, 11.164, 1.944, 3.667, 0.144, 0.186, STONE)
            ogive(g, f, 10.83, 11.164, 2.197, 3.882, 0.131, 0.079, LIME)
            window(g, f, 10.83, 17.164, 18.682, 0.413, False)
            dormer(g, f, 10.83, EAVE, "wood", 0.864)
        x = n - 0.151
        g.beam(f(x, 7.81, 0.247), f(x, EAVE, 0.247), 0.094, PIPE, MID)


def stairs(g, h):
    """Octagonal stair, return balcony, projecting bartizan and steep spire."""
    w = h.outline
    x, z, t, *_ = h.data["peaks"]["tower"]
    line = [
        w[17],
        w[19],
        w[20],
        w[22],
        (-8.14, 11.31),
        (-9.57, 9.662),
        (-9.55, 7.35),
        (-8.515, 5.973),
    ]
    cap = 26.87
    for i, (a, b) in enumerate(sides(line)):
        f, n = facade(g, b, a, cap, ASHLAR)
        cornice(g, f, n, cap, (19.825, 23.137))
        if i in (0, 2):
            for j, y in enumerate((10.413, 14.515, 17.792, 20.968, 24.187)):
                base = y + (1.035 if i == 0 else -0.465)
                window(
                    g,
                    f,
                    0.5 * n,
                    base,
                    base + (1.594 if j < 4 else 0.844),
                    0.364 if j < 4 else 0.245,
                    False,
                )
        if i == 1:
            u = n * 0.5
            door(g, f, u, 7.949, 0.812, 10.356, 0.177)
            for s in (-1, 1):
                g.beam(
                    f(u + s * 1.022, 8.07, 0.154),
                    f(u + s * 1.022, 13.314, 0.154),
                    0.161,
                    LIGHT,
                    MID,
                    0.258,
                )
                course(
                    g,
                    f,
                    u + s * 1.022 - 0.17,
                    u + s * 1.022 + 0.17,
                    11.171,
                    0.202,
                    0.275,
                    STONE,
                )
            for r, d, mat in (
                (0.845, 0.125, CHISEL),
                (0.957, 0.242, LIME),
                (1.095, 0.133, STONE),
            ):
                ogive(g, f, u, 12.911, r, 1.181, d, 0.117, mat)
            course(g, f, 0.002, n - 0.003, 14.588, 0.203, 0.36, STONE)
            for s in (-1, 1):
                pin(g, f, u + s * 1.022, 14.44, 0.704, CHISEL)
            # Corbels carrying the small chamber above the entry.
            for j, offset in enumerate((-0.851, 0, 0.851)):
                for k in range(4):
                    d = 0.11 + k * 0.14
                    y = 21.468 + 0.368 * k
                    g.beam(
                        f(u + offset, y, d * 0.55),
                        f(u + offset, y + 0.298, d * 0.55),
                        0.271,
                        STONE,
                        MID,
                        d + 0.17,
                        True,
                    )
            for y, width, depth in ((22.903, 0.215, 0.74), (24.406, 0.166, 0.81)):
                course(g, f, 0.011, n - 0.011, y, width, depth, STONE)
            frame = shifted(f, 0, 0.72)
            band(g, frame, 0.025, n - 0.025, 22.93, 24.34, ASHLAR, 0, FAR)
            for u0 in (0.025, n - 0.025):
                g.quad(
                    f(u0, 22.93),
                    frame(u0, 22.93),
                    frame(u0, 24.34),
                    f(u0, 24.34),
                    ASHLAR,
                )
            for offset in (-0.69, 0, 0.69):
                window(g, frame, u + offset, 23.53, 23.97, 0.145, False)
            g.tri(frame(0.028, 24.48), frame(n - 0.028, 24.48), f(u, 24.863), LIME)
            for side, u0 in enumerate((0.028, n - 0.028)):
                v0 = 0 if side == 0 else n
                g.tri(frame(u0, 24.48), f(u, 24.863), f(v0, 24.48), STONE)
            dormer(g, f, u, cap, "small", 0.476)
        if i in (4, 6):
            window(g, f, n * 0.49, 24.731, 25.957, 0.279, False)
    rings = []
    for y, scale in (
        (cap - 0.042, 1.105),
        (cap + 0.395, 0.985),
        (t - 6.02, 0.504),
        (t - 1.11, 0.115),
        (t - 0.231, 0.040),
    ):
        rings.append([(x + (a - x) * scale, z + (b - z) * scale, y) for a, b in line])
    loft(g, rings, SHINGLE, FAR, cap=True)
    for i in range(len(line)):
        g.strips([r[i] for r in rings], 0.064, LEAD, MID)
    lathe(
        g,
        x,
        z,
        [(t - 0.325, 0.144), (t - 0.163, 0.179), (t + 0.097, 0.037)],
        CAP,
        FAR,
        10,
        True,
    )
    g.post((x, z), 0.034, t - 0.038, t + 0.733, LEAD, MID, 6)
    g.beam((x - 0.22, z, t + 0.473), (x + 0.22, z, t + 0.473), 0.045, LEAD, MID)
    a, b, tip, *_ = h.data["peaks"]["satellite"]
    lathe(g, a, b, [(23.664, 0.715), (28.393, 0.728), (28.787, 0.873)], ASHLAR, FAR, 12)
    lathe(
        g,
        a,
        b,
        [(28.787, 0.973), (29.214, 0.817), (tip, 0.045)],
        SHINGLE,
        FAR,
        12,
        True,
    )
    # Quarter-round balcony in the angle of the tower and south range.
    a, b = -4.729, 10.559
    lathe(
        g,
        a,
        b,
        [
            (14.713, 0.059),
            (15.14, 0.381),
            (15.245, 0.534),
            (15.62, 0.625),
            (15.78, 0.803),
            (15.957, 0.844),
            (16.113, 0.984),
        ],
        STONE,
        MID,
        12,
        True,
    )
    lathe(
        g,
        a,
        b,
        [(16.959, 0.958), (17.078, 0.991), (17.217, 0.891)],
        LIME,
        MID,
        12,
        True,
    )
    for p, q in sides(circle((a, b), 0.856, 8)):
        g.beam((*p, 16.062), (*p, 17.114), 0.118, LIME, MID)
        f, n = plane(p, q)
        for s in (-1, 1):
            g.beam(
                f(0.015, 16.549 - 0.31 * s),
                f(n - 0.015, 16.549 + 0.31 * s),
                0.052,
                STONE,
                CLOSE,
            )


def hotel(g, h):
    roofs(g, h)
    rear(g, h)
    court(g, h)
    figuier(g, h)
    stairs(g, h)
