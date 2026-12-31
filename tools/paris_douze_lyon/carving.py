"""Mouldings in a local elevation plane. Directions are right, outward, up."""

from math import cos, pi, sin, tau

from paris_halles_mesh import FAR
from paris_statues import panel

MILK = (0, (187, 218, 231), 229)
GLOW = (0, (78, 100, 115), 230)
SLATE = (10, (68, 73, 82), 128)
ZINC = (10, (103, 111, 118), 128)
RIB = (0, (77, 85, 91))
EDGE = (0, (133, 141, 143))
SOOT = (0, (34, 38, 43))
NAVY = (0, (14, 42, 82))
COPPER = (44, (179, 143, 65), 221)
PEARL = (21, (235, 223, 198))
NIGHT = (0, (24, 37, 48))
BLUE = (0, (44, 77, 122))
IRON = (0, (61, 65, 68))
NEAR = 118
MID = 195


def ellipse(g, p, x, d, y, r, h, mat, reach=FAR, n=24):
    def point(j):
        a = tau * j / n
        return p(x + r * cos(a), d, y + h * sin(a))

    for j in range(n):
        g.tri(p(x, d, y), point(j), point(j + 1), mat, reach)


def mould(g, p, x, d, y, r, h, width, mat, reach=FAR, arc=tau, n=24, depth=0.0):
    """Annular bevel from recessed inner moulding to exterior lip."""

    def point(j, s):
        a = arc * j / n
        return p(
            x + (r - s * width) * cos(a), d - s * depth, y + (h - s * width) * sin(a)
        )

    for j in range(n):
        g.quad(point(j, 0), point(j + 1, 0), point(j + 1, 1), point(j, 1), mat, reach)


def fan(g, p, x, d, y, r, h, bottom, mat, reach=FAR, n=15):
    panel(g, p, x - r, x + r, d, bottom, y, mat, reach)

    def point(j):
        return p(x + r * cos(pi * j / n), d, y + h * sin(pi * j / n))

    for j in range(n):
        g.tri(p(x, d, y), point(j), point(j + 1), mat, reach)


def casing(g, p, x, d, y, r, h, bottom, w, mat, reach=FAR, depth=0.0, n=15):
    mould(g, p, x, d, y, r, h, w, mat, reach, pi, n, depth)
    for s in (-1, 1):
        a, b = x + s * r, x + s * (r - w)
        g.quad(
            p(a, d, bottom),
            p(a, d, y),
            p(b, d - depth, y),
            p(b, d - depth, bottom),
            mat,
            reach,
        )


def line(g, p, x0, y0, x1, y1, d, w, mat, reach=FAR):
    dx = x1 - x0
    dy = y1 - y0
    f = 0.5 * w / (dx * dx + dy * dy) ** 0.5
    i, j = -dy * f, dx * f
    g.quad(
        p(x0 - i, d, y0 - j),
        p(x1 - i, d, y1 - j),
        p(x1 + i, d, y1 + j),
        p(x0 + i, d, y0 + j),
        mat,
        reach,
    )
