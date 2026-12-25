"""Plant market on quai de la Mégisserie, street level only.

Positive v faces the Seine. The existing upper storeys, trees, street lights,
traffic and kerbs remain in place. The frontages are shallow shop displays,
not interiors. All fittings are modelled here, including the lettering.
"""

from math import cos, sin, tau

import numpy as np
from paris_cite_letters import inscription
from paris_eustache import arc
from paris_halles import nearby
from paris_halles_mesh import CLOSE, FAR, GLASS, IRON, LIME, MID, STONE, TRIM, Mesh
from paris_industrial import disc, lathe
from paris_marais_hotels import Face
from paris_quais import pitch
from paris_rivedroite_survey import QUAI

FIR = (0, (27, 68, 58))
CANVAS = (0, (33, 83, 67))
IVORY = (0, (244, 228, 184))
BRASS = (32, (192, 156, 87))
TERRA = (0, (172, 91, 58))
TEAL = (0, (49, 71, 72))
INK = (0, (37, 41, 43))
TIMBER = (0, (136, 82, 52))
COPPER = (32, (144, 96, 55))
PETALS = [
    (0, rgb)
    for rgb in (
        (230, 68, 59),
        (222, 158, 55),
        (180, 111, 182),
        (255, 241, 185),
        (193, 63, 90),
    )
]
LEAVES = [
    (0, rgb)
    for rgb in (
        (59, 100, 47),
        (97, 134, 54),
        (37, 87, 56),
        (111, 148, 69),
        (90, 110, 48),
    )
]


def replace_shades(root, patch):
    # The two original red canopies were inserted by the street generator.
    # Require both ends of each slope and its hem, never a whole street tile.
    expected = {9467: 4, 11630: 4}
    for i, layer, detail, size, _, mesh in nearby(root, (4033, -91, 4067, -73)):
        if i not in expected:
            continue
        uv = QUAI.local(mesh["p"][:, :, ::2])
        u, v = uv.transpose(2, 0, 1)
        slots = ((u.min(1) > -21.4) & (u.max(1) < -15.98)) | (
            (u.min(1) > -3.4) & (u.max(1) < 6.31)
        )
        mask = slots & (v.min(1) > 4.65) & (v.max(1) < 6.56)
        if (
            layer != 2
            or detail
            or i in patch.claimed
            or mask.sum() != expected.pop(i)
            or not np.all(mesh["id"][mask] == 28)
            or not np.all(mesh["tag"][mask] == 0)
        ):
            raise ValueError(f"Unexpected street detail in {i}")
        patch.replace(i, len(mesh), size, layer, detail, mesh[~mask])
    if expected:
        raise ValueError(f"Missing original canopies {expected}")


def text(g, title, u, v, y, scale, mat=IVORY):
    inscription(g, lambda x, z, h: (x + u, z, h), title, y, v, scale, mat, CLOSE)


def shade(g, x, v, b, width, title, cloth, d=1.94):
    a, c = x - width / 2, x + width / 2
    y = b + 3.16
    g.quad((a, v, b + 3.82), (c, v, b + 3.82), (c, v + d, y), (a, v + d, y), cloth, FAR)
    g.quad(
        (a, v + d, y),
        (c, v + d, y),
        (c, v + d, y - 0.31),
        (a, v + d, y - 0.31),
        cloth,
        MID,
    )
    for u in (a + 0.086, c - 0.086):
        g.strips(
            [(u, v, b + 2.32), (u, v + d - 0.04, y - 0.045), (u, v, b + 3.76)],
            0.046,
            IRON,
            CLOSE,
        )
    for h in (y - 0.28, y - 0.025):
        g.beam((a, v + d + 0.01, h), (c, v + d + 0.01, h), 0.019, IVORY, TRIM)
    text(g, title, x, v + d + 0.021, y - 0.237, 0.040)
    if title == "MEGIE":
        g.beam(
            (x - 0.219, v + d + 0.026, y - 0.061),
            (x - 0.167, v + d + 0.026, y - 0.042),
            0.012,
            IVORY,
            CLOSE,
        )


def frontage(g, x, v, b, width, sign, paint, cloth, *, top=True):
    f = Face(g, (0, v), (1, v))
    a, c = x - width / 2, x + width / 2
    g.box(a, v - 0.22, c, v + 0.035, b - 0.27, b + (5.22 if top else 4.29), paint, FAR)
    for k in (a + 0.12, c - 0.12):
        g.box(
            k - 0.132, v + 0.024, k + 0.132, v + 0.255, b - 0.17, b + 3.96, paint, MID
        )
        f.panel(k, 0.046, b + 0.15, b + 3.82, 0.262, BRASS, TRIM)
    n = round(width / 1.26)
    pitch_ = (width - 0.57) / n
    for i in range(n):
        u = a + 0.285 + (i + 0.5) * pitch_
        f.panel(u, pitch_ - 0.07, b + 0.16, b + 3.15, 0.079, GLASS)
        f.panel(u, pitch_ - 0.07, b + 0.2, b + 0.46, 0.11, paint, CLOSE)
        f.panel(u, pitch_ - 0.07, b + 2.28, b + 2.35, 0.122, paint)
        f.panel(u, 0.036, b + 0.46, b + 3.12, 0.113, paint, TRIM)
        f.panel(u, pitch_ - 0.09, b + 2.57, b + 2.6, 0.139, (14, (239, 183, 91)), TRIM)
        if top:
            f.panel(u, pitch_ - 0.12, b + 4.14, b + 5.06, 0.062, TEAL)
            for k in (-1, 0, 1):
                f.panel(
                    u + k * pitch_ * 0.22,
                    0.029,
                    b + 4.14,
                    b + 5.06,
                    0.098,
                    paint,
                    CLOSE,
                )
            f.panel(u, pitch_ - 0.12, b + 4.79, b + 4.83, 0.112, paint, CLOSE)
    f.band(x, width + 0.04, b + (5.22 if top else 4.29), 0.135, 0.24, LIME)
    f.band(x, width + 0.09, b + 3.98, 0.12, 0.27, paint)
    shade(g, x, v + 0.175, b, width - 0.17, sign, cloth, 1.58 if not top else 1.94)
    if top:
        text(g, sign, x, v + 0.086, b + 3.36, 0.068)


def flower(g, x, v, y, r, i, blooms=True):
    # Low polygon folded leaves and an occasional flower cluster.
    h = r * (1.56 if blooms else 2.64)
    for k in range(7):
        a = i * 1.27 + k * 2.398
        dx, dv = cos(a), sin(a)
        reach = r * (1.09 + 0.29 * sin(3 * i + k))
        z = h * (0.57 + 0.064 * k)
        foot = (x, v, y - 0.03)
        tip = (x + dx * reach, v + dv * reach, y + z)
        mid = (x + dx * reach * 0.54, v + dv * reach * 0.54, y + z * 0.82)
        leaf = LEAVES[(i + k) % len(LEAVES)]
        for s in (-1, 1):
            g.tri(
                foot,
                (
                    mid[0] + s * dv * r * 0.31,
                    mid[1] - s * dx * r * 0.31,
                    mid[2] - 0.033,
                ),
                tip,
                leaf,
                CLOSE,
            )
        if k % 2 == 0 and blooms:
            u = x + dx * r * 0.69
            q = v + dv * r * 0.69
            t = y + z + r * 0.18
            color = PETALS[i % len(PETALS)]
            for j in range(4):
                angle = a + j * tau / 4
                d, e = cos(angle) * r * 0.38, sin(angle) * r * 0.38
                g.tri(
                    (u, q, t - 0.22 * r),
                    (u + d, q + e, t + 0.08 * r),
                    (u - e, q + d, t),
                    color,
                    TRIM,
                )


def pot(g, x, v, y, r, i, blooms=True):
    clay = (TERRA, TIMBER, INK, TEAL, STONE)[i % 5]
    t = y + r * 1.47
    lathe(
        g,
        x,
        v,
        [(y, 0.68 * r), (t - 0.047, r * 0.91), (t - 0.045, r), (t, r)],
        clay,
        CLOSE,
        7,
        True,
    )
    flower(g, x, v, t, r, i, blooms)


def plant_stand(g, x, v, b, width, seed):
    a, c = x - width / 2, x + width / 2
    g.box(a, v - 0.38, c, v + 0.38, b + 0.59, b + 0.69, TEAL, FAR)
    for u in (a + 0.17, c - 0.17):
        for k in (-1, 1):
            g.beam(
                (u, v + k * 0.28, b - 0.14),
                (u, v + k * 0.28, b + 0.61),
                0.043,
                IRON,
                MID,
            )
        g.beam((u, v - 0.28, b + 0.15), (u, v + 0.28, b + 0.15), 0.041, IRON, CLOSE)
    for k in (-1, 1):
        g.box(
            a,
            v + 0.36 * k - 0.013,
            c,
            v + 0.36 * k + 0.013,
            b + 0.69,
            b + 0.745,
            BRASS,
            CLOSE,
        )
    n = int(width / 0.37)
    for i in range(n):
        u = a + (i + 0.5) * width / n
        for j in (-1, 1):
            p = seed + 3 * i + j
            pot(
                g,
                u,
                v + 0.176 * j,
                b + 0.69,
                0.143 + 0.022 * cos(p),
                p,
                j > 0 or i % 3 != 0,
            )


def seed_rack(g, x, v, b):
    # Coloured seed packets hanging under the folded awnings.
    g.box(x - 1.42, v, x + 1.42, v + 0.075, b + 0.4, b + 2.07, FIR, MID)
    for row in range(5):
        h = b + 0.51 + 0.30 * row
        for col in range(12):
            u = x - 1.276 + 0.232 * col
            z = v + 0.087
            g.quad(
                (u - 0.092, z, h),
                (u + 0.092, z, h),
                (u + 0.092, z, h + 0.261),
                (u - 0.092, z, h + 0.261),
                IVORY,
                CLOSE,
            )
            g.quad(
                (u - 0.078, z + 0.012, h + 0.024),
                (u + 0.078, z + 0.012, h + 0.024),
                (u + 0.078, z + 0.012, h + 0.2),
                (u - 0.078, z + 0.012, h + 0.2),
                PETALS[(row + col // 2) % 5],
                TRIM,
            )
        g.beam(
            (x - 1.4, v + 0.091, h - 0.018),
            (x + 1.4, v + 0.091, h - 0.018),
            0.036,
            BRASS,
            CLOSE,
        )


def door(g, x, b):
    v = 4.94
    f = Face(g, (0, v), (1, v))
    g.box(x - 1.28, v - 0.35, x + 1.28, v + 0.16, b - 0.2, b + 5.33, LIME, FAR)
    pitch(g, f.p, x, b - 0.1, 0.944, b + 3.69, 0.99, TEAL, FIR, 10, 0.21)
    arc(g, f.p, x, b + 3.69, 0.99, 0.14, 0.42, STONE, MID, 12, rise=1.04)
    f.panel(x, 1.84, b + 3.07, b + 3.42, 0.352, FIR)
    text(g, "VILMORIN", x, v + 0.368, b + 3.128, 0.049)
    # A botanical medallion over the portal.
    disc(g, (x, v + 0.394, b + 4.014), (0, 1, 0), 0.499, BRASS, CLOSE, 24)
    disc(g, (x, v + 0.412, b + 4.014), (0, 1, 0), 0.456, FIR, CLOSE, 24)
    for k in range(9):
        a = tau * k / 9
        disc(
            g,
            (x + 0.241 * cos(a), v + 0.423, b + 4.014 + 0.241 * sin(a)),
            (0, 1, 0),
            0.118,
            PETALS[(k + 3) % 5],
            CLOSE,
            7,
        )
    disc(g, (x, v + 0.44, b + 4.014), (0, 1, 0), 0.125, IVORY, CLOSE, 8)
    for sign in (-1, 1):
        f.panel(x + 0.115 * sign, 0.048, b + 1.02, b + 1.43, 0.37, BRASS, CLOSE)
        f.band(x + 1.127 * sign, 0.32, b + 3.69, 0.16, 0.44, STONE)
    f.band(x, 2.77, b + 5.28, 0.17, 0.41, STONE)


def cafe(g, x, v, b):
    g.post((x, v), 0.205, b - 0.096, b + 0.035, IRON, CLOSE, 8)
    g.post((x, v), 0.045, b, b + 0.742, IRON, CLOSE, 8)
    g.post((x, v), 0.333, b + 0.74, b + 0.785, COPPER, MID, 14)
    g.post((x, v), 0.321, b + 0.785, b + 0.8, TIMBER, CLOSE, 14)
    for d in (-1, 1):
        u = x + d * 0.612
        g.box(
            u - 0.193, v - 0.188, u + 0.193, v + 0.188, b + 0.40, b + 0.44, TIMBER, MID
        )
        for k in (-1, 1):
            for j in (-1, 1):
                g.beam(
                    (u + 0.189 * j, v + 0.169 * k, b - 0.13),
                    (u + 0.148 * j, v + 0.157 * k, b + 0.41),
                    0.031,
                    IRON,
                    CLOSE,
                )
            g.beam(
                (u + d * 0.171, v + 0.152 * k, b + 0.428),
                (u + d * 0.218, v + 0.175 * k, b + 0.86),
                0.032,
                IRON,
                CLOSE,
            )
        for h in (0.63, 0.765):
            g.box(
                u + 0.193 * d - 0.018,
                v - 0.185,
                u + 0.193 * d + 0.018,
                v + 0.185,
                b + h,
                b + h + 0.078,
                TIMBER,
                CLOSE,
            )


def build(root, patch, readings):
    replace_shades(root, patch)
    g = Mesh(QUAI.world)
    samples = sorted((int(x), p["y"]) for x, p in readings["shops"].items())

    def level(x):
        return float(np.interp(x, *zip(*samples)))

    # Labels and awnings face the water. Position of the passage and trees
    # follows the May IGN panorama. No racks on the pedestrian centre line.
    b = level(0)
    for x, w in [(-3.78, 4.98), (4.33, 6.04), (10.69, 6.37)]:
        frontage(g, x, 4.863, b, w, "VILMORIN", FIR, CANVAS)
    door(g, 0, b)
    for x in (-3.82, 3.8, 10.64):
        seed_rack(g, x, 5.04, b)
    frontage(g, -18.48, 4.82, level(-19), 5.91, "CASA NOVA", TEAL, TEAL)
    for i, (x, v, width) in enumerate(
        [
            (-18.5, 5.87, 3.42),
            (-18.65, 8.94, 3.3),
            (-4.2, 5.82, 3.28),
            (-4.92, 9.13, 2.77),
            (0.22, 9.18, 4.28),
            (4.71, 5.87, 4.42),
            (6.14, 9.09, 3.54),
            (10.74, 5.8, 4.14),
            (11.57, 9.13, 3.57),
        ]
    ):
        plant_stand(g, x, v, level(x) - 0.042, width, i * 5)
    for i, u in enumerate((-20.99, -16.04, -6.49, -1.92, 2.04, 7.77, 13.43)):
        pot(g, u, 5.79, level(u) - 0.121, 0.37, i, False)
    b = level(39)
    frontage(g, 39.17, 4.491, b, 8.32, "MEGIE", TEAL, INK, top=False)
    for i, u in enumerate((35.52, 37.74, 40.86, 42.84)):
        pot(g, u, 5.46 if i % 2 else 5.18, b - 0.12, 0.315, i + 1, False)
    for u in (36.65, 42.13):
        cafe(g, u, 6.42, level(u) + 0.016)
    patch.add(g)
