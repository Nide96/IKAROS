"""Street elevations for three surveyed Paris landmarks, in local metres."""

from math import cos, pi, sin, tau

import numpy as np
from paris_halles_mesh import CLOSE, LIME, MID, SHADE, STONE, VITRAIL, WARM
from paris_statues import block, frame, panel

CREAM = (21, (228, 219, 201))
BRONZE = (43, (94, 65, 43))
OAK = (43, (89, 49, 37))
DARK = (43, (45, 50, 56))
PALE = (21, (200, 190, 174))


def arch(g, f, u, base, spring, r, depth, width, pointed=False, door=False):
    """Inset aperture, sloping reveal and proud stone surround in a façade frame."""

    def curve(rad):
        if pointed:
            # Two circular sectors centred at the opposite springing.
            return [
                (-rad + 2 * rad * cos(t), spring + 2 * rad * sin(t))
                for t in np.linspace(0, pi / 3, 6)
            ] + [
                (rad - 2 * rad * cos(t), spring + 2 * rad * sin(t))
                for t in np.linspace(pi / 3, 0, 6)[1:]
            ]
        return [(rad * cos(t), spring + rad * sin(t)) for t in np.linspace(0, pi, 13)]

    def rim(rad, at):
        points = [(rad, base), *curve(rad), (-rad, base)]
        return [f(u + x, at, y) for x, y in points]

    inner = rim(r, depth)
    bevel = rim(r + width * 0.48, depth + width * 0.82)
    border = rim(r + width, depth + width * 0.82)
    centre = f(u, depth, spring)
    panel(g, f, u - r, u + r, depth, base, spring, DARK if door else VITRAIL)
    for i in range(1, len(inner) - 2):
        g.tri(centre, inner[i], inner[i + 1], DARK if door else VITRAIL, MID)
    for i in range(1, len(inner)):
        g.quad(inner[i - 1], bevel[i - 1], bevel[i], inner[i], SHADE, MID)
        g.quad(
            bevel[i - 1],
            border[i - 1],
            border[i],
            bevel[i],
            LIME if i % 3 else STONE,
            MID,
        )
    if door:
        for sign in (-1, 1):
            x = u + sign * r * 0.43
            panel(
                g,
                f,
                x - r * 0.405,
                x + r * 0.405,
                depth + 0.045,
                base,
                spring - 0.08,
                OAK,
            )
            panel(
                g,
                f,
                x - r * 0.31,
                x + r * 0.31,
                depth + 0.08,
                base + 0.30,
                spring - 0.38,
                BRONZE,
                CLOSE,
            )
            panel(
                g,
                f,
                x - r * 0.27,
                x + r * 0.27,
                depth + 0.12,
                base + 0.42,
                spring - 0.5,
                OAK,
                CLOSE,
            )
        for t in (-0.7, -0.35, 0, 0.35, 0.7):
            h = r * ((4 - (1 + abs(t)) ** 2) ** 0.5 if pointed else (1 - t * t) ** 0.5)
            g.beam(
                f(u, depth + 0.05, spring),
                f(u + r * t, depth + 0.05, spring + h),
                0.095,
                WARM,
                CLOSE,
            )
    elif r > 0.65:
        for x in (-0.35, 0.35):
            panel(
                g,
                f,
                u + (x - 0.055) * r,
                u + (x + 0.055) * r,
                depth + 0.05,
                base,
                spring,
                STONE,
            )
        panel(g, f, u - r, u + r, depth + 0.06, spring - 0.12, spring + 0.02, STONE)


def rose(g, f, u, y, depth, r):
    """Opaque stained glass with radial stone tracery and recessed concentric rings."""

    def point(radius, t, d):
        return f(u + cos(t) * radius, depth + d, y + sin(t) * radius)

    for i in range(32):
        a, b = i * tau / 32, (i + 1) * tau / 32
        g.tri(f(u, depth, y), point(r, a, 0), point(r, b, 0), VITRAIL, MID)
        for ri, ro, di, do, mat in [
            (0.89, 1.0, 0.04, 0.35, SHADE),
            (1.0, 1.095, 0.35, 0.35, LIME),
            (0.64, 0.69, 0.14, 0.14, STONE),
            (0.20, 0.27, 0.15, 0.15, LIME),
        ]:
            g.quad(
                point(ri * r, a, di),
                point(ro * r, a, do),
                point(ro * r, b, do),
                point(ri * r, b, di),
                mat,
                MID,
            )
        if i % 2 == 0:
            g.quad(
                point(0.22 * r, a - 0.081, 0.13),
                point(0.91 * r, a - 0.028, 0.13),
                point(0.91 * r, a + 0.028, 0.13),
                point(0.22 * r, a + 0.081, 0.13),
                LIME,
                MID,
            )
        g.quad(
            point(0.72 * r, a + 0.024, 0.06),
            point(0.86 * r, a + 0.06, 0.06),
            point(0.86 * r, b - 0.06, 0.06),
            point(0.72 * r, b - 0.024, 0.06),
            (43, (103, 63, 60) if i % 2 else (59, 88, 122)),
            CLOSE,
        )


def sainte_clotilde(g):
    # The three portal bays are recessed between four buttresses. Depth is
    # positive towards the square, along the negative local Z axis.
    f = frame(pi)
    block(g, f, -12.95, 12.95, 3.55, 4.62, 5.98, 33.6, STONE)
    for u in (-8.73, 8.73):
        block(g, f, u - 4.1, u + 4.1, 3.27, 4.55, 33.5, 44.86, STONE)
    for u in (-12.0, -5.22, 5.22, 12.0):
        for bottom, top, rad, d in [
            (6.0, 23.4, 1.005, 6.80),
            (23.4, 32.8, 0.94, 6.64),
            (32.8, 43.8, 0.88, 6.32),
        ]:
            block(g, f, u - rad, u + rad, 3.66, d, bottom, top, LIME)
            block(
                g,
                f,
                u - rad - 0.11,
                u + rad + 0.11,
                4.15,
                d + 0.15,
                top - 0.39,
                top + 0.015,
                WARM,
                MID,
            )
            panel(g, f, u - 0.26, u + 0.26, d + 0.035, bottom + 1.0, top - 0.72, STONE)
    for u in (-8.73, 0.0, 8.73):
        central = u == 0.0
        block(
            g,
            f,
            u - (4.36 if central else 2.45),
            u + (4.36 if central else 2.45),
            4.52,
            5.48,
            6.03,
            20.72 if central else 19.45,
            LIME,
        )
        arch(
            g,
            f,
            u,
            6.78,
            13.07 if central else 13.95,
            3.37 if central else 1.85,
            5.57,
            0.79 if central else 0.46,
            True,
            True,
        )
        a = 4.23 if central else 2.44
        h = 23.55 if central else 21.67
        g.tri(f(u + a, 5.51, 18.55), f(u, 5.51, h), f(u - a, 5.51, 18.55), STONE, MID)
        g.strips(
            [f(u - a, 5.78, 18.55), f(u, 5.78, h), f(u + a, 5.78, 18.55)],
            0.26,
            LIME,
            MID,
        )
        if central:
            rose(g, f, 0.0, 27.04, 4.72, 3.72)
        else:
            arch(g, f, u, 22.0, 28.06, 1.82, 4.73, 0.41, True)
            for x in (-0.86, 0.86):
                arch(g, f, u + x, 34.94, 40.86, 0.62, 4.63, 0.19, True)
    g.tri(f(4.85, 4.68, 33.52), f(0, 4.68, 40.28), f(-4.85, 4.68, 33.52), STONE)
    g.strips(
        [f(-4.85, 4.83, 33.52), f(0, 4.83, 40.28), f(4.85, 4.83, 33.52)], 0.28, LIME
    )
    for u in range(-2, 3):
        arch(g, f, u, 33.87, 37.14 - abs(u) * 1.12, 0.32, 4.8, 0.11, True)
    for h in (21.28, 32.66):
        block(g, f, -12.95, 12.95, 4.25, 4.96, h, h + 0.33, LIME, MID)


def saint_pierre(g):
    # The main front faces avenue Marceau (local +X), with the bell tower
    # at its right. The top of the relief sits below the original roof.
    f = frame(-pi / 2, (0, -18.54, 0))
    block(g, f, -13.63, 13.63, 4.04, 6.92, 16.3, 36.8, PALE)
    block(g, f, -13.91, 13.91, 4.15, 7.23, 36.68, 37.07, LIME, MID)
    for u in (-8.81, 0.0, 8.81):
        r = 4.43 if u == 0 else 2.87
        arch(g, f, u, 19.51, 24.34, r, 7.05, 0.81, door=True)
    for u in (-12.98, -5.27, 5.27, 12.98):
        block(g, f, u - 0.38, u + 0.38, 6.32, 7.47, 18.0, 24.42, LIME, MID)
    for u in (-12.0, 12.0):
        for i in range(-2, 3):
            x = u + i * 0.47
            panel(g, f, x - 0.115, x + 0.115, 7.06, 29.0, 35.32, DARK)
    # Low relief made of large facets for legibility during a banked pass.
    for i in range(-9, 10):
        u = i * 1.01
        high = 35.92 - abs(i) * 0.45
        low = 30.12 - abs(i) * 0.22
        c = f(u, 7.55, high - 0.48)
        ring = [
            f(u - 0.48, 6.97, low),
            f(u + 0.48, 6.97, low),
            f(u + 0.42, 7.03, high),
            f(u - 0.42, 7.03, high),
        ]
        for j in range(4):
            g.tri(c, ring[j - 1], ring[j], STONE if j % 2 else LIME, MID)
    for u in (-1.0, 1.0):
        g.beam(f(0, 7.17, 36.48), f(u * 10.24, 7.17, 31.89), 0.26, LIME)
    g.box(-4.57, -4.58, 4.82, 4.94, 17.2, 36.62, PALE)
    for i in (0, -1):
        p = frame(i * pi / 2)
        for u in (-2.05, 0, 2.05):
            panel(g, p, u - 0.38, u + 0.38, 5.01, 24.0, 34.71, DARK)


def trinite(g):
    # Four corner masses surround the narrower arms of the Greek cross.
    for i in range(4):
        f = frame(i * pi / 2)
        for sign in (-1, 1):
            u = sign * 7.62
            for du in (-0.93, 0, 0.93):
                x = u + du
                arch(g, f, x, 10.2, 19.66, 0.25, 11.67, 0.092)
        if i == 3:
            # Lower apse on the east wall.
            for u in (-1.68, 0, 1.68):
                arch(g, f, u, 9.7, 19.08, 0.40, 9.99, 0.12)
        else:
            arch(g, f, 0, 5.74, 11.14, 2.56, 9.99, 0.52, door=True)
            for u in (-0.81, 0, 0.81):
                arch(g, f, u, 15.77, 20.32, 0.19, 9.99, 0.10)
