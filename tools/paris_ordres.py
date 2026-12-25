"""Masonry, openings and roof details for the Paris landmark sectors.

All arguments use metres. The elevation mapping f(horizontal,height,depth)
has positive depth toward the observer. Structural surfaces live at full
range. Small mouldings use the same distance classes as Les Halles.
"""

from math import cos, sin, pi
from itertools import pairwise
from paris_halles_mesh import FAR, MID, CLOSE, TRIM, STONE, WARM, LIME, SHADE
from paris_industrial import lathe
from paris_eustache import arc

LEAD = (4, (96, 107, 123))
SLATE = (4, (77, 86, 102))
SOFFIT = (21, (145, 132, 110))
TRIMSTONE = (21, (232, 220, 195))
WOOD = (0, (81, 57, 42))
SHUTTER = (43, (51, 57, 59))
COPPER = (43, (85, 117, 108))
# Reserve the ruby and cobalt material for stained glass.
STAINED = (35, (67, 84, 93), 3)
PANE = (34, (77, 102, 117), 4)
RIB = (43, (114, 126, 133))
SKY = (34, (143, 170, 174), 3)


def west(x):
    return lambda v, h, d=0: (x - d, v, h)


def side(z):
    sign = 1 if z > 0 else -1
    return lambda u, h, d=0: (u, z + sign * d, h)


def column(g, x, z, b, t, r, reach=FAR, order=0, n=12):
    """Tapered shaft, square plinth, torus, echinus and abacus."""
    a = r * 1.29
    g.box(x - a, z - a, x + a, z + a, b, b + r * 0.50, WARM, reach)
    h = t - r * 1.37
    lathe(
        g,
        x,
        z,
        [(b + r * 0.45, r * 1.12), (b + r * 0.74, r), (h, 0.84 * r), (t - 0.31 * r, a)],
        STONE,
        reach,
        n,
    )
    g.box(x - a, z - a, x + a, z + a, t - 0.33 * r, t, LIME, reach, bottom=True)
    for y, t0 in [(b + r * 0.62, r * 1.21), (h, 0.99 * r), (t - 0.46 * r, r * 1.27)]:
        lathe(
            g,
            x,
            z,
            [(y - r * 0.11, t0 * 0.90), (y, t0), (y + r * 0.12, t0 * 0.91)],
            TRIMSTONE,
            CLOSE,
            n,
        )
    if order:
        for s in (-1, 1):
            g.beam(
                (x - r * 1.03, z + s * r * 0.82, t - 0.52 * r),
                (x - r * 1.08, z + s * r * 0.74, h + 0.18 * r),
                r * 0.45,
                LIME,
                CLOSE,
                r * 0.44,
                True,
            )
        if order == 2:
            for j in range(8):
                a = j * pi / 4
                g.beam(
                    (x + 0.85 * r * cos(a), z + 0.85 * r * sin(a), h),
                    (x + 1.23 * r * cos(a), z + 1.23 * r * sin(a), t - 0.67 * r),
                    0.38 * r,
                    LIME,
                    CLOSE,
                    0.29 * r,
                    True,
                )


def vault(g, f, x, b, r, rise, top, depth, mat=STONE, n=14):
    """Open arch and intrados, with no plane across the passage."""
    path = [(x - r * cos(i * pi / n), b + rise * sin(i * pi / n)) for i in range(n + 1)]
    for (a, y), (c, h) in pairwise(path):
        for d in (0, -depth):
            g.quad(f(a, y, d), f(c, h, d), f(c, top, d), f(a, top, d), mat)
        g.quad(f(a, y), f(c, h), f(c, h, -depth), f(a, y, -depth), SOFFIT)
    arc(g, f, x, b, r, 0.23, 0.145, LIME, MID, n, rise=rise)


def tympanum(g, f, base, r, lift, out=0.6):
    for d in (0, out):
        g.tri(f(-r, base, d), f(r, base, d), f(0, base + lift, d), WARM)
    chain = [(-r, base), (0, base + lift), (r, base)]
    for (a, p), (b, q) in pairwise(chain):
        g.quad(f(a, p), f(a, p, out), f(b, q, out), f(b, q), LEAD)
    for depth, dy, cap, mat, reach in [
        (out, 0.04, 0.48, LIME, FAR),
        (out + 0.11, -0.57, 0.14, SHADE, MID),
        (out + 0.25, 0.32, 0.18, TRIMSTONE, MID),
    ]:
        g.strips([f(z, y + dy, depth) for z, y in chain], cap, mat, reach)
    g.beam(f(-r, base, out), f(r, base, out), 0.48, LIME, FAR, 0.43, True)
    g.beam(f(-r, base), f(r, base), out * 1.9, WARM, FAR, 0.23)
    for j in range(-int(r), int(r) + 1):
        if abs(j) > r - 0.59:
            continue
        y = base + lift * (1 - abs(j) / r) - 0.34
        g.beam(f(j, y, out), f(j, y, out + 0.25), 0.19, LIME, TRIM, 0.26, True)


def drum(g, x, z, r, b, h, mat, radials=16, steep=False):
    """Ribbed round dome with a distinct eaves ring and summit."""
    levels = [(0, 1), (0.26, 0.967), (0.55, 0.834), (0.79, 0.596), (0.94, 0.337), (1, 0.122)]
    if not steep:
        levels = [(0, 1), (0.24, 0.91), (0.52, 0.74), (0.78, 0.48), (1, 0.115)]
    lathe(g, x, z, [(b + h * t, r * s) for t, s in levels], mat, FAR, radials * 2, True)
    for j in range(radials):
        a = j * 2 * pi / radials
        g.strips(
            [
                (x + (r * s + 0.04) * cos(a), z + (r * s + 0.04) * sin(a), b + h * t + 0.045)
                for t, s in levels
            ],
            0.12,
            RIB,
            MID,
        )
    lathe(g, x, z, [(b - 0.20, r * 1.015), (b + 0.06, r * 1.015)], COPPER, FAR, radials * 2)


def longroof(g, x, z, zmax, width, base, peak, mat=SKY):
    """Glazed longitudinal roof with real ridge and transverse steel bows."""
    profile = [
        (-width, base),
        (-width * 0.73, base + (peak - base) * 0.43),
        (0, peak),
        (width * 0.73, base + (peak - base) * 0.43),
        (width, base),
    ]
    n = max(1, round((zmax - z) / 3.7))
    for (u, y), (v, h) in pairwise(profile):
        g.quad(
            (x + u, z, y),
            (x + u, zmax, y),
            (x + v, zmax, h),
            (x + v, z, h),
            mat,
            FAR,
            [(z, u), (zmax, u), (zmax, v), (z, v)],
        )
        for end in (z, zmax):
            g.quad((x + u, end, base), (x + v, end, base), (x + v, end, h), (x + u, end, y), WARM)
    for j in range(1, n):
        v = z + (zmax - z) * j / n
        g.strips([(x + u, v, y + 0.06) for u, y in profile], 0.105, COPPER, MID)
    for u, h in [profile[0], profile[2], profile[-1]]:
        g.beam((x + u, z, h), (x + u, zmax, h), 0.24, COPPER, FAR)


def panel_door(g, f, u, b, spring, r, *, fan=True):
    """Two oak leaves, set into the stone arch, with a fanlight or panelled head."""
    from paris_eustache import arch
    import math

    oak = (0, (118, 74, 45))
    ridge = (0, (151, 108, 66))
    forged = (43, (73, 66, 54))
    brass = (44, (189, 145, 78), 221)
    arch(g, f, u, b, spring, r, WOOD, divisions=1, tracery=False)
    span = spring - b
    for side in (-1, 1):
        cx = u + side * r * 0.50
        for offset in (-0.406, 0.406):
            g.beam(
                f(cx + offset * r, b, 0.085),
                f(cx + offset * r, spring, 0.085),
                0.075 * r,
                oak,
                CLOSE,
            )
        for t, y in ((0, 0.307), (0.307, 0.669), (0.669, 1)):
            a = b + span * t + 0.17
            z = b + span * y - 0.17
            left, right = cx - r * 0.313, cx + r * 0.313
            g.quad(
                f(left, a, 0.09), f(right, a, 0.09), f(right, z, 0.09), f(left, z, 0.09), oak, CLOSE
            )
            g.strips(
                [
                    f(w, h, 0.115)
                    for w, h in ((left, a), (right, a), (right, z), (left, z), (left, a))
                ],
                0.049 * r,
                ridge,
                CLOSE,
            )
        for y in (0.158, 0.54, 0.905):
            v = b + y * span
            g.beam(
                f(u + 0.92 * side * r, v, 0.17),
                f(u + 0.41 * side * r, v, 0.17),
                0.064 * r,
                forged,
                TRIM,
                0.036 * r,
            )
        center = u + side * 0.157 * r
        g.beam(f(center, b + 1.01, 0.18), f(center, b + 1.52, 0.18), 0.079 * r, brass, TRIM)
    g.beam(f(u, b, 0.13), f(u, spring, 0.13), 0.082 * r, oak, MID)
    g.beam(f(u - r, spring, 0.11), f(u + r, spring, 0.11), 0.111 * r, ridge, MID)
    if fan:
        for i in range(-4, 5):
            phi = i * math.pi / 10
            a, dh = math.sin(phi), math.cos(phi)
            g.beam(
                f(u + 0.26 * r * a, spring + 0.26 * r * dh, 0.129),
                f(u + r * a, spring + r * dh, 0.129),
                0.027 * r,
                ridge,
                CLOSE,
            )
        for rad in (0.28, 0.72):
            arc(g, f, u, spring, r * rad, 0.063 * r, 0.161, ridge, CLOSE, n=14)


def engaged(g, f, c, b, t, width):
    """Pilaster with a projecting foot and two bands at the capital."""
    for lo, hi, w, d, mat, reach in [
        (b, t, 1, 0.21, STONE, FAR),
        (b, b + 0.49, 1.32, 0.37, WARM, MID),
        (b + 0.48, b + 0.74, 1.19, 0.33, LIME, MID),
        (t - 0.79, t - 0.43, 1.13, 0.37, STONE, MID),
        (t - 0.48, t, 1.37, 0.4, LIME, MID),
    ]:
        g.beam(f(c, lo, d), f(c, hi, d), width * w, mat, reach, width * w, True)
