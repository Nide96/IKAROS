"""Shared carved stone, slate hips and recessed openings for rue Saint-Antoine."""

from itertools import pairwise
from math import cos, pi, sin

from paris_eustache import arc, arch
from paris_halles_mesh import CLOSE, FAR, LIME, MID, SHADE, STONE, TRIM, WARM
from paris_industrial import pipe
from paris_ordres import LEAD, SLATE, SOFFIT, vault
from paris_paroisses import course
from paris_quais import band
from paris_statues import bulb, head

OAK = (0, (92, 64, 46))
GREEN = (0, (154, 164, 146))
GLAZE = (34, (65, 88, 91), 4)
JOINT = (21, (167, 148, 123))
PALE = (21, (226, 211, 183))


def front(z, sign=1, center=0):
    return lambda x, y, d=0: (center + x, z + sign * d, y)


def side(x, sign=1):
    return lambda z, y, d=0: (x + sign * d, z, y)


def hip(g, x0, z0, x1, z1, eave, crest, inset, along_z=False):
    """Four slate slopes around the long axis. Keep the cap on the building."""

    def pt(x, z, h):
        return (z, x, h) if along_z else (x, z, h)

    if along_z:
        x0, z0, x1, z1 = z0, x0, z1, x1
    a, b = pt(x0 + inset, (z0 + z1) / 2, crest), pt(x1 - inset, (z0 + z1) / 2, crest)
    for z in (z0, z1):
        g.quad(pt(x0, z, eave), pt(x1, z, eave), b, a, SLATE)
    for x, p in ((x0, a), (x1, b)):
        g.tri(pt(x, z0, eave), pt(x, z1, eave), p, SLATE)
        for z in (z0, z1):
            g.beam(pt(x, z, eave), p, 0.084, LEAD, MID)
    g.beam(a, b, 0.136, LEAD, FAR)


def pediment(g, f, x, y, r, lift, curved=False, depth=0.34):
    pts = [(x - r, y), (x, y + lift), (x + r, y)]
    if curved:
        pts = [
            (x - r * cos(i * pi / 12), y + lift * sin(pi * i / 12)) for i in range(13)
        ]
    for (a, b), (u, v) in pairwise(pts):
        g.tri(f(x, y, depth), f(a, b, depth), f(u, v, depth), WARM)
        g.quad(f(a, b), f(u, v), f(u, v, depth), f(a, b, depth), LEAD)
    g.strips([f(u, v, depth + 0.025) for u, v in pts], min(0.34, r * 0.127), LIME, FAR)
    course(
        g,
        f,
        x - r - 0.08,
        x + r + 0.08,
        y,
        min(0.28, r * 0.135),
        depth + 0.074,
        LIME,
        MID,
    )


def portal(g, x0, x1, back, face, x, r, spring, rise, cap, base=4.8):
    """Between the jambs only the arch intrados is solid."""
    g.box(x0, back, x - r, face, base, cap, STONE)
    g.box(x + r, back, x1, face, base, cap, STONE)
    g.quad(
        (x - r, back, cap),
        (x - r, face, cap),
        (x + r, face, cap),
        (x + r, back, cap),
        STONE,
    )
    vault(g, front(face), x, spring, r, rise, cap, face - back, STONE, 12)
    arc(g, front(back, -1), x, spring, r, 0.22, 0.164, LIME, MID, 12, rise=rise)
    for z, s in [(face, 1), (back, -1)]:
        f = front(z, s)
        for k in (-1, 1):
            u = x + k * (r + 0.18)
            g.beam(f(u, base, 0.06), f(u, spring, 0.06), 0.36, LIME, FAR, 0.39)
            course(g, f, u - 0.26, u + 0.26, spring, 0.21, 0.33)
            for i in range(1, 8):
                y = spring - 0.5 * i
                band(
                    g, f, u - 0.17, u + 0.17, y - 0.018, y + 0.018, JOINT, 0.272, CLOSE
                )
    for d in (0.33, face - back - 0.33):
        a = front(face - d)
        g.strips(
            [
                a(
                    x - r * 0.98 * cos(t * pi / 14),
                    spring + (rise - 0.08) * sin(t * pi / 14),
                )
                for t in range(15)
            ],
            0.128,
            SOFFIT,
            MID,
        )


def casement(g, f, x, b, t, w=0.91, rows=7, mould=True):
    """Two sashes and the heavier cross-frame distinct from the fine muntins."""
    band(g, f, x - w - 0.16, x + w + 0.16, b - 0.15, t + 0.15, SHADE, 0.034, FAR)
    band(g, f, x - w, x + w, b, t, GLAZE, 0.069, FAR)
    for i in (-1, 1):
        u = x + i * (w + 0.092)
        g.beam(f(u, b - 0.11, 0.128), f(u, t + 0.1, 0.128), 0.162, LIME, MID, 0.165)
    course(g, f, x - w - 0.23, x + w + 0.23, b - 0.09, 0.18, 0.285, PALE, MID)
    course(g, f, x - w - 0.21, x + w + 0.21, t + 0.115, 0.206, 0.231, STONE, MID)
    band(g, f, x - 0.052, x + 0.052, b, t, GREEN, 0.158, MID)
    for i in (-1, 1):
        j = x + w * i / 2
        band(g, f, j - 0.022, j + 0.022, b, t, GREEN, 0.13, CLOSE)
    for j in range(1, rows):
        y = b + (t - b) * j / rows
        size = 0.065 if j == rows - 2 else 0.022
        band(
            g,
            f,
            x - w,
            x + w,
            y - size,
            y + size,
            GREEN,
            0.18 if size > 0.05 else 0.145,
            MID if size > 0.05 else CLOSE,
        )
    if mould:
        pediment(g, f, x, t + 0.76, w + 0.52, 0.51)
        for k in (-1, 1):
            g.strips(
                [
                    f(x + k * w * j / 6, t + 0.64 - 0.245 * sin(j * pi / 6), 0.17)
                    for j in range(7)
                ],
                0.064,
                LIME,
                TRIM,
            )
        bulb(
            g,
            lambda u, d, h: f(u, h, d),
            (x, 0.181, t + 0.54),
            (0.14, 0.138, 0.169),
            LIME,
            CLOSE,
            6,
            4,
        )


def niche(g, f, x, y, height, mirror):
    """Bas-relief on a shallow shadow bed. Head and drapery remain stylised."""
    w = height * 0.19
    arch(g, f, x, y, y + height - w, w, SHADE, 0.061, frame=False)
    arc(g, f, x, y + height - w, w, 0.108, 0.188, PALE, MID, 10)
    for s in (-1, 1):
        g.beam(
            f(x + s * (w + 0.054), y, 0.101),
            f(x + s * (w + 0.054), y + height - w, 0.101),
            0.118,
            LIME,
            MID,
        )
    course(g, f, x - w - 0.14, x + w + 0.14, y, 0.18, 0.32)
    k = height / 3.3

    def p(i, d, h):
        return f(x + i * k * mirror, y + h * k, 0.09 + d * k)

    head(g, p, -0.052, 0.228, 2.69, 0.195, PALE, STONE, CLOSE)
    pipe(
        g,
        [
            p(-0.06, 0.124, 0.07),
            p(0.08, 0.14, 0.95),
            p(-0.07, 0.15, 1.51),
            p(0, 0.16, 2.12),
            p(-0.03, 0.15, 2.51),
        ],
        [k * r for r in (0.429, 0.28, 0.315, 0.337, 0.108)],
        STONE,
        MID,
        8,
        True,
    )
    for s in (-1, 1):
        points = [
            p(0.235 * s, 0.15, 2.22),
            p(0.42 * s, 0.171, 1.83),
            p(0.15 * s, 0.47, 1.58) if s < 0 else p(0.37, 0.31, 2.46),
        ]
        pipe(g, points, [k * r for r in (0.136, 0.115, 0.084)], PALE, CLOSE, 6, True)
    for i in (-2, -1, 0, 1, 2):
        g.strips(
            [
                p(0.129 * i, 0.397, 0.1),
                p(0.107 * i + 0.062, 0.365, 0.81),
                p(0.11 * i - 0.086, 0.35, 1.48),
                p(0.083 * i + 0.07, 0.396, 2.05),
            ],
            0.057 * k,
            LIME,
            TRIM,
        )
