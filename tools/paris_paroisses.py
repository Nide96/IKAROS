"""Masonry components for the second group of Paris churches.

Coordinates in metres. The heading of each building is given by its own
survey frame. The southwest corner of a block is not assumed to be orthogonal.
"""

from math import cos, sin, pi
from itertools import pairwise
from paris_halles_mesh import FAR, MID, CLOSE, TRIM, LIME, STONE, WARM, SHADE
from paris_eustache import arch
from paris_eglises import roof, effigy
from paris_auxerrois import glass
from paris_ordres import LEAD, SLATE, STAINED, RIB, SHUTTER, west, side

CHALK = (21, (222, 213, 198))
SAND = (21, (198, 177, 142))
CLEAR = (35, (91, 101, 109), 3)
BASALT = (21, (112, 107, 99))
BRASS = (43, (195, 155, 73))
PAINT = (0, (46, 67, 66))
DARK = (43, (43, 47, 51))
ZINC = (4, (126, 134, 144))


def offset(f, c=0, d=0):
    return lambda v, h, out=0: f(v + c, h, out + d)


def walls(x, z, rx, rz=None):
    """Faces of an isolated rectangular tower, with outward ornaments."""
    rz = rx if rz is None else rz
    return (
        offset(west(x - rx), z),
        lambda u, y, d=0: (x + rx + d, z - u, y),
        lambda u, y, d=0: (x + u, z - rz - d, y),
        lambda u, y, d=0: (x - u, z + rz + d, y),
    )


def step(g, start, stop, z, r, low, top, n, cheeks=0.31):
    # A continuous solid stepped upper surface. No coplanar caps or risers.
    dz = (stop - start) / n
    dy = (top - low) / n
    for i in range(n):
        a, b = start + dz * i, start + dz * (i + 1)
        h = low + dy * i
        g.quad(
            (a, z - r, h + dy), (a, z + r, h + dy), (b, z + r, h + dy), (b, z - r, h + dy), CHALK
        )
        g.wall((a, z - r), (a, z + r), h if i else h - 1, h + dy, WARM)
        for t in (z - r, z + r):
            g.wall((a, t), (b, t), low - 1, h + dy, SAND)
        g.beam((a, z - r, h + dy), (a, z + r, h + dy), 0.052, LIME, CLOSE, 0.062)
    if cheeks:
        for t in (z - r - cheeks / 2, z + r + cheeks / 2):
            for d in (-1, 1):
                u = t + cheeks * d / 2
                g.quad(
                    (start, u, low - 1),
                    (stop, u, low - 1),
                    (stop, u, top + 0.37),
                    (start, u, low + 0.37),
                    WARM,
                )
            g.beam(
                (start, t, low + 0.39), (stop, t, top + 0.39), cheeks * 1.21, LIME, FAR, 0.19, True
            )
            for x, h in ((start, low), (stop, top)):
                g.box(
                    x - cheeks * 0.63,
                    t - cheeks * 0.64,
                    x + cheeks * 0.63,
                    t + cheeks * 0.64,
                    low - 0.6,
                    h + 0.62,
                    STONE,
                )


def course(g, f, a, b, h, width=0.29, projection=0.19, mat=LIME, reach=FAR):
    g.beam(
        f(a, h, projection * 0.4),
        f(b, h, projection * 0.4),
        projection * 1.41,
        mat,
        reach,
        width,
        True,
    )


def balusters(g, f, a, b, y, h):
    course(g, f, a, b, y, 0.19, 0.34)
    course(g, f, a, b, y + h, 0.21, 0.39)
    n = max(1, round((b - a) / 0.45))
    for j in range(n + 1):
        p = a + j * (b - a) / n
        heavy = j % 7 == 0 or j == n
        g.beam(
            f(p, y, 0.11),
            f(p, y + h, 0.11),
            0.33 if heavy else 0.15,
            STONE,
            MID if heavy else CLOSE,
        )
        if not heavy:
            g.beam(f(p, y + h * 0.35, 0.11), f(p, y + h * 0.56, 0.11), 0.22, LIME, TRIM, 0.22, True)


def slit(g, f, u, b, t, r, reach=MID):
    arch(g, f, u, b, t - r, r, DARK, divisions=1, reach=reach, tracery=False)
    n = max(3, round((t - b) / 0.38))
    for j in range(1, n):
        y = b + (t - b - r * 0.68) * j / n
        g.beam(f(u - r * 0.95, y, 0.102), f(u + r * 0.95, y, 0.102), 0.14, SHUTTER, CLOSE, 0.145)


def niche(g, f, c, b, h):
    r = 0.37 * h
    arch(g, f, c, b - 0.12, b + h * 1.14, r, SHADE, divisions=1, tracery=False, reach=MID)
    course(g, f, c - r - 0.15, c + r + 0.15, b - 0.05, 0.22, 0.59)
    effigy(g, f, c, b + 0.06, h)
    for sign in (-1, 1):
        g.beam(
            f(c + sign * (r + 0.18), b + h * 1.19, 0.25),
            f(c, b + h * 1.44, 0.25),
            0.26,
            LIME,
            MID,
            0.18,
        )


def bays(g, f, a, b, n, bottom, top, r, gothic=False, sub=2):
    dx = (b - a) / n
    for i in range(n):
        x = a + (i + 0.5) * dx
        if gothic:
            glass(g, f, x, bottom, top, r * 2, sub)
        else:
            arch(g, f, x, bottom, top - r, r, STAINED, divisions=sub, tracery=False)
        course(g, f, x - r - 0.21, x + r + 0.21, bottom - 0.03, 0.16, 0.17, CHALK, MID)
        if i:
            g.beam(
                f(x - dx / 2, bottom - 1.6, 0.11),
                f(x - dx / 2, top + 0.74, 0.11),
                0.47,
                STONE,
                MID,
                0.42,
                True,
            )
    course(g, f, a, b, top + 0.75, 0.32, 0.29)
    course(g, f, a, b, bottom - 0.64, 0.19, 0.18, WARM, MID)


def aisle(g, s, x0, x1, inner, outer, ground, eave, high, n, *, gothic=False, r=1.42, low=None):
    """One shed roof. Opposite aisles may have different depths."""
    z = outer * s
    a, b = sorted(((inner - 0.12) * s, z))
    g.box(x0, a, x1, b, ground - 2, eave, STONE)
    g.quad((x0, s * inner, high), (x0, z, eave), (x1, z, eave), (x1, s * inner, high), ZINC)
    for u in (x0, x1):
        g.tri((u, s * inner, high), (u, z, eave), (u, s * inner, eave), WARM)
    bottom = low or max(ground + 3.26, eave - 7.26)
    bays(g, side(z), x0, x1, n, bottom, eave - 0.96, r, gothic)
    for j in range(n + 1):
        x = x0 + (x1 - x0) * j / n
        g.beam((x, s * inner, high + 0.022), (x, z, eave + 0.03), 0.109, RIB, MID)


def basilica(
    g, x0, x1, r, ground, eave, top, n, glass_bottom, *, gothic=False, shade=SLATE, window=1.59
):
    g.box(x0, -r, x1, r, ground - 2, eave, CHALK)
    roof(g, True, x0, x1, r + 0.18, eave, top, mat=shade)
    for s in (-1, 1):
        bays(g, side(s * r), x0, x1, n, glass_bottom, eave - 1.1, window, gothic)
        for i in range(2 * n + 1):
            x = x0 + (x1 - x0) * i / (2 * n)
            g.beam((x, 0, top + 0.028), (x, s * r, eave + 0.14), 0.078, RIB, CLOSE)


def apse(g, x, z, r, b, eave, top, n, *, gothic=False, shade=SLATE, height=None, outer=0):
    """Segmented eastern hemicycle with a radial roof and one real bay per facet."""
    loop = [(x + r * cos(a), z + r * sin(a)) for a in (pi * (j / n - 0.5) for j in range(n + 1))]
    g.solid(loop, b, eave, STONE, cap=LEAD)
    for j, ((ax, az), (bx, bz)) in enumerate(pairwise(loop)):
        g.tri((ax, az, eave), (bx, bz, eave), (x, z, top), shade)
        g.beam((ax, az, eave), (bx, bz, eave), 0.24, LIME, FAR)
        g.beam((ax, az, eave + 0.07), (x, z, top + 0.04), 0.101, RIB, MID)
        a = pi * ((j + 0.5) / n - 0.5)
        radius = r * cos(pi / (2 * n))

        def f(u, y, d=0):
            return (
                x + cos(a) * (radius + d) - u * sin(a),
                z + sin(a) * (radius + d) + u * cos(a),
                y,
            )

        w = r * sin(pi / (2 * n)) * 0.64
        if height:
            if gothic:
                glass(g, f, 0, eave - height, eave - 1, 2 * w, 2)
            else:
                arch(g, f, 0, eave - height, eave - w - 0.84, w, STAINED, divisions=2, tracery=False)
        if outer:
            g.beam((ax, az, b), (ax, az, eave), outer, WARM, FAR, outer, True)
