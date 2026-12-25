"""The west wing of the Grand Palais. Preserve the existing glass nave."""

from math import cos, sin, tau
import numpy as np
from paris_eustache import arch, arc
from paris_halles_mesh import FAR, MID, STONE, WARM, SHADE, LIME
from paris_industrial import lathe
from paris_antin_decor import gate, group, cartouche
from paris_ordres import COPPER, LEAD, SKY, SHUTTER, TRIMSTONE, west, column, longroof, drum, vault

BRONZE = (44, (71, 89, 80))
BASALT = (21, (159, 145, 128))
DARK = (43, (51, 68, 71))


def entrance(g, base):
    # The deep archivolt opens onto recessed bronze doors.
    for j in range(13):
        g.box(-34 + j * 0.39, -5.7, -28.05, 5.7, base - 0.5, base + 0.14 * (j + 1), BASALT)
    g.box(-24.63, -6, -22, 6, base - 0.5, 32.43, SHADE)
    for s in (-1, 1):
        a, b = sorted((s * 5.7, s * 15.25))
        g.box(-26.8, a, -21.95, b, base - 0.75, 30.75, STONE)
        g.box(-28.45, a, -26.35, b, base - 0.65, 11.86, WARM)
        for h in np.arange(6.52, 11.74, 0.61):
            g.box(-28.59, a, -28.43, b, h, h + 0.092, LIME, MID)
        for v in (6.6, 8.48, 12.83, 14.6):
            column(g, -27.42, s * v, 11.83, 25.89, 0.60, FAR, 2)
        u = s * 10.66
        g.box(-29.35, u - 1.6, -26.4, u + 1.6, base - 0.46, 11.12, BASALT)
        g.box(-29.52, u - 1.67, -26.32, u + 1.67, 10.94, 11.37, LIME)
        group(g, u, s)
        g.box(-28.58, a, -21.67, b, 25.84, 27.1, LIME)
        g.box(-28.72, a, -21.54, b, 27.02, 27.49, TRIMSTONE)
    f = west(-26.78)
    vault(g, f, 0, 18.36, 5.71, 5.69, 26.35, 2.38)
    arch(g, west(-24.63), 0, base + 1.55, 15.92, 4.14, DARK, divisions=5, tracery=False)
    gate(g, base + 1.55)
    cartouche(g)
    for r in (5.82, 6.35):
        arc(g, f, 0, 18.36, r, 0.19, 0.28, LIME, MID, 24)
    g.box(-27.53, -6.1, -21.08, 6.1, 26.33, 30.66, STONE)
    g.box(-28.04, -15.31, -20.56, 15.31, 30.56, 31.29, LIME)
    g.box(-25.73, -5.21, -20.59, 5.21, 31.16, 33.31, WARM, cap=LEAD)
    g.box(-27.61, -4.88, -27.48, 4.88, 27.28, 30.08, (21, (164, 174, 165)), MID)
    for y in [27.2, 30.08]:
        g.beam((-27.7, -5, y), (-27.7, 5, y), 0.25, LIME, MID)


def palace(g, h):
    base = h["street"]
    # Central drum and two long glazed galleries. Avoid a false circular
    # apartment block forced through the middle by the old footprint.
    g.box(-22.15, -70.93, 21.82, 71.17, base - 1.55, 25.95, STONE, cap=LEAD)
    for sign, cap in [(-1, h["north"]), (1, h["south"])]:

        def span(a, b):
            return sorted((sign * a, sign * b))

        lo, hi = span(15.1, 70.95)
        g.box(-23.69, lo, -21.23, hi, base - 1.41, 12.37, WARM)
        g.box(-23.95, lo, -21.87, hi, 12.12, 12.62, LIME)
        g.box(-23.79, lo, -21.21, hi, 24.32, 27.38, STONE, cap=LEAD)
        g.box(-24.14, lo, -21.27, hi, 25.88, 26.47, LIME)
        for s in (-1, 1):
            # The gallery returns around both corners up to the cupolas.
            end = lambda u, y, d=0: (u, sign * (71.18 + d), y)
            for x1 in (14.33, 18.42):
                arch(g, end, s * x1, 12.92, 21.82, 1.52, DARK, divisions=2, tracery=False)
                column(g, s * (x1 - 1.91), sign * 71.56, 12.31, 24.08, 0.41, FAR, 1)
            for y in (12.36, 24.26, 25.58):
                g.beam(end(s * 11.88, y), end(s * 21.84, y), 0.6, LIME, FAR, 0.39)
        for y in (6.2, 8.9, 11.82, 24.84, 27.11):
            g.beam((-23.82, lo, y), (-23.82, hi, y), 0.24, LIME, MID)
        for j, z in enumerate(np.linspace(15.95, 68.95, 12)):
            v = sign * z
            column(g, -23.14, v, 12.61, 24.58, 0.59, FAR, 1)
            if j < 11:
                c = v + sign * 2.41
                g.box(-22.32, c - 1.75, -22.12, c + 1.75, 13.07, 23.68, DARK)
                for col in [-1, 0, 1]:
                    g.beam(
                        (-22.51, c + col * 0.93, 13.1),
                        (-22.51, c + col * 0.93, 23.71),
                        0.095,
                        COPPER,
                        MID,
                    )
                for y in [14.2, 19.92, 22.17]:
                    g.beam((-22.51, c - 1.75, y), (-22.51, c + 1.75, y), 0.106, COPPER, MID)
                g.box(-23.83, c - 1.24, -23.66, c + 1.24, 7.19, 10.72, SHUTTER, MID)
        lo, hi = span(11.5, 53.35)
        longroof(g, 0, lo, hi, 19.74, 25.95, h["ridge"])
        lo, hi = span(51.5, 74.07)
        z = sign * 63.1
        g.box(-11.81, lo, 11.93, hi, base - 0.93, 28.27, LIME, cap=LEAD)
        for y in (12.51, 25.16, 27.93):
            g.box(-12.28, lo - 0.39, 12.31, hi + 0.38, y - 0.45, y, WARM)
        for x in (-9.8, -5.1, 0, 5.1, 9.8):
            arch(
                g,
                lambda u, y, d: (u, sign * (74.08 + d), y),
                x,
                13.24,
                21.66,
                1.52,
                DARK,
                divisions=2,
                tracery=False,
            )
        lathe(g, 0, z, [(28, 10.85), (29.98, 10.85), (30.16, 10.63)], WARM, FAR, 24)
        drum(g, 0, z, 10.75, 30.1, cap - 31.88, SKY, 12)
        g.post((0, z), 0.94, cap - 1.97, cap - 0.93, COPPER, FAR)
        g.post((0, z), 0.22, cap - 0.94, cap, LIME, FAR)
        # Recessed links to the resident nave. The two exterior courts
        # beyond their ends remain outside the collision mesh.
        a, b = span(24.67, 50.77)
        ring = [(20, a), (55.25, a + 3.46), (55.25, b + 3.46), (20, b)]
        top = 30.25 if sign < 0 else 31.32
        g.solid(ring, base - 0.5, top, STONE, cap=LEAD)
        for x in np.linspace(23, 51, 8):
            v = 50.77 * sign + 0.098 * (x - 20)
            f = lambda u, y, d: (u, v + 0.098 * (u - x) + d * sign, y)
            arch(g, f, x, 13.71, 22.5, 1.34, DARK, divisions=2, tracery=False)
        g.beam((20, 50.77 * sign, top - 0.97), (55.25, 50.77 * sign + 3.46, top - 0.97), 0.66, LIME)
    # Centre of the connecting gallery sits underneath the end of the nave.
    g.box(19.73, -26.4, 34.3, 28.9, base - 1, 31.24, WARM, cap=LEAD)
    longroof(g, 36.98, -21.17, 28.29, 12, 31.32, h["central"])
    g.box(-20.02, -18.95, 19.41, 19.21, 25.82, 32.23, STONE, cap=LEAD)
    lathe(
        g,
        0,
        0,
        [
            (31.9, 17.33),
            (33.38, 17.33),
            (36.62, 14.48),
            (38.84, 13.45),
            (39.11, 14.02),
            (39.83, 13.94),
        ],
        STONE,
        FAR,
        40,
    )
    for j in range(28):
        a = tau * j / 28
        g.beam(
            (17.36 * cos(a), 17.36 * sin(a), 33.4),
            (13.75 * cos(a), 13.75 * sin(a), 38.84),
            0.41,
            LIME,
            MID,
        )
    drum(g, 0, 0, 13.96, 39.81, h["dome"] + 1.12 - 39.81, SKY, 20)
    g.post((0, 0), 1.69, h["dome"] + 0.97, 43.53, COPPER, FAR, 16)
    g.post((0, 0), 0.38, 43.5, h["lantern"], COPPER, FAR, 10)
    entrance(g, base)
