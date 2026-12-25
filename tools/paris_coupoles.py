"""Crossings, west fronts and court portico of the two Left Bank domes."""

from math import cos, sin, pi, tau
from itertools import pairwise
import numpy as np
from paris_eglises import roof, cross, effigy, BRASS, PALE, BED, trim
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, SHADE, LIME, plane
from paris_antin_decor import LETTER
from paris_cite_letters import inscription
from paris_statues import frame, robed
from paris_eustache import arc, arch
from paris_industrial import lathe, disc
from paris_ordres import (
    SLATE,
    LEAD,
    RIB,
    COPPER,
    STAINED,
    PANE,
    SHUTTER,
    west,
    side,
    column,
    tympanum,
    drum,
    engaged,
    panel_door,
)
from paris_clochers import hipped, vent

ZINC = (4, (141, 152, 165))
RIM = (43, (187, 192, 185))
LANTERN = (43, (75, 82, 89))


def octagon(g, h, *, grace):
    """Eight bays over the crossing. The upper ribs follow the LiDAR profile."""
    r = 10.36 if grace else 8.12
    b = 53.95 if grace else 44.26
    cap = 66.36 if grace else 52.13
    # Distinct surveyed sections. Each pair is elevation, then radius.
    if grace:
        profile = [
            (cap - 0.11, 10.36),
            (67.86, 10.5),
            (h["shoulder"], 10),
            (72.99, 9.43),
            (75.46, 8.05),
            (77.16, 6.83),
            (h["dome"], 5.11),
            (79.81, 3.52),
            (80.14, 2.38),
        ]
    else:
        profile = [
            (cap - 0.11, 8.07),
            (53.54, 8.09),
            (55.43, 7.77),
            (h["shoulder"], 7.03),
            (58.99, 6.04),
            (60.26, 4.87),
            (h["dome"], 2.99),
            (61.85, 2.06),
        ]
    lathe(
        g,
        0,
        0,
        [(b - 2, r - 0.38), (b, r + 0.55), (b + 0.54, r + 0.54), (b + 0.78, r - 0.2)],
        STONE,
        FAR,
        32,
        True,
    )
    # The upper row of windows is recessed between raised pilasters.
    for i in range(8):
        a = i * pi / 4

        def face(w, y, d=0):
            return ((r + d) * cos(a) - w * sin(a), (r + d) * sin(a) + w * cos(a), y)

        span = r * np.tan(pi / 8)
        g.wall(face(-span, b)[:2], face(span, b)[:2], b, cap, PALE)
        x, z, _ = face(0, b, 0)
        width = 1.65 if grace else 1.16
        lintel = cap - 4.39 if grace else cap - 3.06
        arch(g, face, 0, b + 1.11, lintel, width, STAINED, divisions=2)
        for s in (-1, 1):
            t = s * (span - 0.74)
            p, q, _ = face(t, b, 0.29)
            column(g, p, q, b + 0.35, cap - 1.42, 0.51 if grace else 0.39, FAR, 2)
            engaged(g, face, t, b, cap - 1, 0.69)
        for y in (b + 0.56, cap - 1.47, cap - 0.63):
            g.beam(
                face(-span - 0.74, y, 0.57), face(span + 0.74, y, 0.57), 1.26, LIME, FAR, 0.39, True
            )
        if i % 2 == 0:
            tympanum(g, face, lintel + width + 0.18, width + 1.04, 1.15, 0.59)
        else:
            arc(
                g,
                face,
                0,
                lintel + width + 0.02,
                width + 0.89,
                0.36,
                0.83,
                LIME,
                FAR,
                16,
                rise=1.27,
            )
        if grace:
            # Raised stone figures above the eight buttress heads.
            t = i * pi / 4 + pi / 8
            px, pz = 11.42 * cos(t), 11.42 * sin(t)
            g.post((px, pz), 0.76, cap - 0.29, cap + 0.81, LIME, FAR, 8)
            robed(g, (px, pz, cap + 0.75), 2.82, t - pi / 2, "saint", (-1) ** i, 0.91, CLOSE)
    for y, r0 in [(cap - 1.07, r + 0.84), (cap - 0.04, r + 1.32)]:
        lathe(g, 0, 0, [(y - 0.22, r0 - 0.21), (y - 0.11, r0), (y + 0.21, r0)], LIME, FAR, 40)
    # The annulus closes the gap to the shell without a second bottom
    # disc through the inside of the lantern or the chapel roof.
    lathe(g, 0, 0, [(cap + 0.162, r + 1.29), (cap + 0.17, r - 0.07)], LEAD, FAR, 40)
    lathe(g, 0, 0, profile, ZINC if grace else LEAD, FAR, 48, True)
    for i in range(24):
        t = i * tau / 24
        rb = 0.178 if i % 3 == 0 else 0.079
        g.strips(
            [((a + 0.055) * cos(t), (a + 0.055) * sin(t), y + 0.08) for y, a in profile],
            rb,
            RIM,
            MID,
        )
        if i % 3 == 0:
            # Dormers set into the lower third of the outer lead roof.
            center = cap + (4.5 if grace else 3.11)
            rim = 9.98 if grace else 7.72

            def window(u, y, d=0):
                return (rim + d) * cos(t) - u * sin(t), (rim + d) * sin(t) + u * cos(t), y

            disc(g, window(0, center, 0.26), (cos(t), sin(t), 0), 0.61, SHUTTER, MID, 18)
            arc(g, window, 0, center, 0.63, 0.18, 0.37, RIM, MID, n=18, full=True)
    for j in range(4):
        # Four lower turrets at the corners, below the main cornice.
        angle = (2 * j + 1) * pi / 4
        offset = 13.75 if grace else 10.49
        x, z = cos(angle) * offset, sin(angle) * offset
        w = 1.9 if grace else 1.26
        base = b - 0.61
        high = 62.01 if grace else 48.64
        lathe(
            g,
            x,
            z,
            [
                (base - 3, w),
                (base, w + 0.21),
                (base + 0.41, w + 0.06),
                (high - 0.71, w),
                (high, w + 0.34),
            ],
            STONE,
            FAR,
            12,
            True,
        )
        for k in range(8):
            t = angle + k * pi / 4

            def pane(u, y, d=0):
                return x + (w + d) * cos(t) - u * sin(t), z + (w + d) * sin(t) + u * cos(t), y

            arch(
                g, pane, 0, base + 1.05, high - 1.63, w * 0.215, SHUTTER, divisions=1, tracery=False
            )
        drum(g, x, z, w + 0.28, high - 0.04, 2.24 if grace else 1.85, LEAD, 8, True)
        g.post((x, z), 0.14, high + 1.79, high + 3.16, BRASS, MID)
    lantern(g, profile[-1][0], h["lantern"], 2.3 if grace else 1.83)


def lantern(g, b, top, r):
    h = top - 4.45
    lathe(
        g,
        0,
        0,
        [
            (b - 0.37, r * 0.92),
            (b + 0.22, r * 1.13),
            (b + 0.52, r * 1.07),
            (b + 0.81, r * 0.73),
            (h - 0.41, r * 0.72),
            (h, r * 1.04),
        ],
        LANTERN,
        FAR,
        24,
        True,
    )
    for i in range(8):
        a = i * pi / 4
        x, z = r * 0.9 * cos(a), r * 0.9 * sin(a)
        column(g, x, z, b + 0.43, h - 0.03, r * 0.09, FAR, 0, 8)
        g.beam((x, z, h - 0.05), (x * 0.73, z * 0.73, h + 1.23), 0.22, RIM, MID)
    drum(g, 0, 0, r * 0.98, h, 2.13, LEAD, 8, True)
    lathe(g, 0, 0, [(h + 2.01, 0.37), (h + 2.57, 0.49), (h + 2.89, 0.2)], COPPER, FAR, 12, True)
    cross(g, 0, 0, top - 1.72, 2.79)


def order(g, front, base, span, ledge, peak, *, grace):
    """Two storeys and two pediments, distinct from the north court portico."""
    f = west(front)
    # The church backs onto the abbey on the south. The university
    # chapel has two flanking bays with statues above the main cornice.
    top = peak - (3.86 if grace else 3.21)
    g.box(front, -span, front + 4.91, span, base - 3, ledge, WARM)
    g.box(front - 0.21, -span * 0.697, front + 5.23, span * 0.697, ledge - 0.04, top, PALE)
    center = 6.01 if grace else 5.79
    for s in (-1, 1):
        for v in (span * 0.92, span * 0.51):
            engaged(g, f, s * v, base, ledge - 0.75, 0.97)
        end = s * span * 0.773
        if grace:
            vent(g, f, end, base + 3.42, 2.17, 3.11, STAINED)
            arc(g, f, end, base + 7.13, 1.33, 0.23, 0.47, LIME, MID, n=16, rise=0.65)
        else:
            arch(g, f, end, base + 1.87, ledge - 4.29, 1.29, SHADE, divisions=1, tracery=False)
            effigy(g, f, end, base + 2.13, 3.25)
        for u in (-0.68, 0.68):
            column(
                g,
                front - 1.84,
                s * (center * 0.79 + u),
                base,
                ledge - 1.12,
                0.64 if grace else 0.51,
                FAR,
                2,
            )
        g.box(
            front - 2.8,
            s * 4.68 - 1.32,
            front + 0.18,
            s * 4.68 + 1.32,
            ledge - 1.16,
            ledge + 0.72,
            STONE,
            bottom=True,
        )
        for v in (span * 0.32, span * 0.58):
            column(g, front - 0.9, v * s, ledge + 0.76, top - 0.94, 0.49, FAR, 2)
        if grace:
            arch(
                g,
                west(front - 0.21),
                s * span * 0.463,
                ledge + 1.52,
                top - 4.74,
                1.0,
                SHADE,
                divisions=1,
                tracery=False,
            )
        else:
            arch(
                g,
                west(front - 0.21),
                s * span * 0.453,
                ledge + 1.06,
                top - 3.19,
                0.97,
                SHADE,
                divisions=1,
                tracery=False,
            )
            effigy(g, west(front - 0.21), s * span * 0.453, ledge + 1.23, 2.91)
        chain = [
            (
                front - 0.17,
                s * span * (0.684 + 0.267 * q),
                ledge + 0.41 + (top - ledge) * 0.64 * (1 - q) ** 2,
            )
            for q in np.linspace(0, 1, 16)
        ]
        g.strips(chain, 0.49, LIME, FAR)
        for p, q in pairwise(chain):
            g.quad(p, q, (q[0], q[1], ledge), (p[0], p[1], ledge), STONE)
        arc(
            g,
            west(front - 0.18),
            s * span * 0.871,
            ledge + 1.41,
            0.84,
            0.18,
            0.32,
            LIME,
            MID,
            15,
            True,
        )
    panel_door(g, f, 0, base + 0.04, ledge - 4.63, 2.31)
    arch(g, west(front - 0.21), 0, ledge + 1.23, top - 3.63, 1.86, STAINED, divisions=3)
    for y in [ledge - 0.86, ledge + 0.07, ledge + 0.47, top - 0.88, top - 0.15]:
        width = span + 0.21 if y < top - 1 else span * 0.694
        trim(g, front - 1.41, front + 2.01, width, y)
    g.box(front - 2.83, -6.27, front + 0.26, 6.27, ledge - 1.34, ledge + 0.83, LIME, bottom=True)
    if grace:
        inscription(
            g,
            frame(pi / 2, (front - 2.86, 0, 0)),
            "IESU NASCENTI VIRGINIQ MATRI",
            ledge - 0.73,
            0.042,
            0.083,
            LETTER,
        )
    tympanum(g, west(front - 2.38), ledge + 0.78, 6.46, 2.39, 0.7)
    tympanum(g, west(front - 1.11), top - 0.11, span * 0.712, peak - top, 1.17)
    for i in range(-4, 5):
        effigy(g, west(front - 2.31), 1.27 * i, top + 0.11, 2.87 - 0.48 * abs(i))
    if grace:
        cross(g, front - 1.14, 0, peak - 0.22, 1.91)


def grace(g, h):
    b = h["street"]
    for i in range(12):
        g.box(-46.9 + 0.38 * i, -10.51, -37.3, 10.51, b - 1.11, b + (0.19 * (i + 1)), BED)
    g.box(-37.1, -16.72, -6, 16.58, b - 1.9, 42.57, STONE, cap=LEAD)
    g.box(-36.84, -7.84, -4, 7.74, 42.41, 50.43, WARM)
    roof(g, True, -36.54, -2.36, 8.11, 50.31, h["ridge"])
    for s in (-1, 1):
        for x in (-31.56, -24.49, -17.42):
            arch(g, side(s * 7.8), x, 43.58, 47.41, 1.58, STAINED, divisions=2)
            engaged(g, side(s * 7.8), x - 2.99, 42.54, 50.17, 0.82)
            arch(g, side(s * 16.72), x, 31.9, 38.62, 1.65, STAINED, divisions=2)
        for y in [32.11, 41.77, 42.66]:
            g.beam((-35, 16.7 * s, y), (-7, 16.7 * s, y), 0.71, LIME, FAR, 0.43)
        g.box(
            -36.59,
            min(s * 14.1, s * 21.57),
            -29.28,
            max(s * 14.1, s * 21.57),
            b - 1.98,
            39.68,
            WARM,
            cap=LEAD,
        )
        hipped(g, -36.97, -29.03, 17.87 * s, 4.11, 39.59, 43.81, 3.55, SLATE)
        for u in (-1, 1):
            vent(g, west(-36.59), s * 17.84 + u * 1.57, 32.62, 1.84, 3.62, STAINED)
    # North and south arms lead to different extremities.
    g.box(-12.29, -16.49, 16.42, 15.97, b - 2.43, 42.24, STONE, cap=LEAD)
    g.box(-10.61, -12.48, 11.31, 11.62, 40.93, 53.97, PALE, cap=LEAD)
    g.box(-6.19, -24.14, 6.11, 34.81, b - 1.84, 42.11, WARM)
    roof(g, False, -24.26, 34.83, 6.49, 42.09, h["transept"])
    g.box(-5.41, 34.76, 4.99, 45.49, b - 2.34, 41.73, PALE, cap=LEAD)
    hipped(g, -5.56, 5.19, 40.12, 5.58, 41.73, 46.15, 5.11, LEAD)
    g.box(-8.37, 16.17, 8.22, 34.97, b - 2.48, 34.84, WARM, cap=LEAD)
    for x in (-8.37, 8.22):
        for z in np.linspace(18.64, 32.65, 5):
            arch(
                g,
                lambda u, y, d=0: (x + np.sign(x) * d, u, y),
                z,
                28,
                32.47,
                1.04,
                STAINED,
                divisions=2,
            )
    for x in (-3.82, 0, 3.82):
        arch(g, side(-24.14), x, 31.1, 38.74, 1.32, STAINED, divisions=2)
    g.box(10.73, -6.69, 26.01, 6.12, b - 2.43, 42.94, WARM)
    hipped(g, 10.46, 26.25, -0.28, 6.77, 42.9, h["choir"], 4.06, LEAD)
    for v in (-4.17, 0, 4.17):
        arch(g, lambda u, y, d=0: (26.01 + d, u, y), v, 31.05, 39.95, 1.43, STAINED, divisions=2)
    order(g, -38.22, b + 2.28, 15.35, 42.92, h["portico"], grace=True)
    # East and south walls above the side galleries.
    for z in (-12.48, 11.62):
        f = side(z)
        for u in (-7.23, -3.61, 0, 3.61, 7.23):
            arch(g, f, u, 44.73, 50.17, 1.03, STAINED, divisions=2)
            engaged(g, f, u - 1.65, 42.34, 53.64, 0.52)
        for y in (43.21, 52.86, 53.64):
            g.beam(f(-10.74, y), f(11.57, y), 0.6, LIME, FAR, 0.43)
    for u in (-11.51, 11.51):
        arch(g, lambda u, y, d=0: (16.42 + d, u, y), u, 31.28, 39.12, 1.76, STAINED, divisions=2)
    octagon(g, h, grace=True)


def north_portico(g, b, height):
    for j in range(13):
        g.box(-7.42, -26.11 + j * 0.48, 7.42, -12.71, b - 2, b + 0.16 * (j + 1), BED)
    g.box(-7.12, -19.58, 7.12, -12.67, b - 0.17, b + 2.18, PALE)
    for u in (-5.85, -3.54, -1.23, 1.23, 3.54, 5.85):
        column(g, u, -18.54, b + 2.11, height - 1.28, 0.478, FAR, 2)
    for u in (-5.85, 5.85):
        column(g, u, -15.86, b + 2.11, height - 1.28, 0.478, FAR, 2)
    g.box(-6.89, -19.46, 6.89, -12.61, height - 1.31, height + 0.29, WARM, cap=LEAD, bottom=True)
    for y in (height - 1.21, height - 0.13, height + 0.26):
        g.box(-7.02, -19.71, 7.02, -12.45, y - 0.12, y + 0.09, LIME)
    tympanum(g, side(-19.42), height + 0.21, 7.28, 3.38, 0.69)
    for i in range(-4, 5):
        effigy(g, side(-20.26), 1.27 * i, height + 0.29, 2.44 - 0.43 * abs(i))
    panel_door(g, side(-13.08), 0, b + 2.12, height - 4.02, 2.08)
    for u in (-5.97, -3.58, 3.58, 5.97):
        engaged(g, side(-13.08), u, b + 2.16, height - 1.09, 0.86)
    arc(g, side(-13.08), 0, height - 0.41, 4.08, 0.41, 0.69, LIME, FAR, n=24, rise=3.92)
    for s in (-1, 1):
        x, z = 6.1 * s, -12.04
        g.post((x, z), 0.89, height + 6.21, height + 9.56, LIME, FAR, 10)
        for j in range(4):
            t = j * pi / 2
            g.beam(
                (x + 0.73 * cos(t), z + 0.73 * sin(t), height + 6.32),
                (x + 0.73 * cos(t), z + 0.73 * sin(t), height + 9.17),
                0.25,
                WARM,
                MID,
            )
        drum(g, x, z, 1.08, height + 9.5, 1.32, LEAD, 8, True)
        g.post((x, z), 0.081, height + 10.71, height + 11.52, BRASS, MID)
    for y in (height + 5.88, height + 6.2):
        g.beam((-7.22, -13.21, y), (7.22, -13.21, y), 0.58, LIME, FAR, 0.32)
    from paris_eglises import dial

    dial(g, f=side(-13.08), r=1.09, h=height + 4.91)


def sorbonne(g, h):
    b = h["street"]
    for i in range(9):
        g.box(-31.03 + i * 0.38, -9.6, -22.87, 9.6, b - 1.71, b + 0.161 * (i + 1), BED)
    g.box(-23.81, -12.58, 23.54, 11.06, b - 3.54, 33.42, WARM, cap=LEAD)
    g.box(-23.94, -5.84, 22.94, 5.21, 32.99, 41.26, PALE)
    for a, c, peak in [(-23.67, 0, h["ridge"]), (0, 23.48, h["choir"])]:
        roof(g, True, a, c, 5.91, 41.21, peak, -0.28, LEAD)
    g.box(-6.78, -13.08, 6.89, 11.79, b - 1.55, 41.14, STONE)
    roof(g, False, -13.21, 12.00, 6.96, 41.13, h["transept"], mat=LEAD)
    g.box(-8.22, -8.25, 8.22, 8.25, 33.22, 44.38, WARM, cap=LEAD)
    for side_no, z in [(-1, -12.58), (1, 11.06)]:
        f = side(z)
        for x in (-20.86, -15.31, -9.76, 9.76, 15.31, 20.86):
            arch(g, f, x, b + 3.58, 30.18, 1.48, STAINED, divisions=2)
            engaged(g, f, x - 2.34, b + 1.69, 33.23, 0.74)
            high = side(-5.84 if z < 0 else 5.21)
            arch(g, high, x, 34.46, 38.28, 1.39, STAINED, divisions=2)
            engaged(g, high, x - 2.08, 33.42, 41.22, 0.75)
        g.beam(f(-23.9, 33.42), f(23.61, 33.42), 0.77, LIME, FAR, 0.49)
    for a, c in pairwise(np.linspace(-pi / 2, pi / 2, 10)):
        x, z = 22.36 + 5.7 * cos(a), -0.46 + 5.29 * sin(a)
        u, v = 22.36 + 5.7 * cos(c), -0.46 + 5.29 * sin(c)
        g.wall((x, z), (u, v), b - 2.17, 39.32, STONE)
        g.tri((x, z, 39.32), (u, v, 39.32), (22.36, -0.46, h["choir"]), LEAD)
        g.beam((x, z, 39.32), (u, v, 39.32), 0.43, LIME, FAR)
        f, w = plane((u, v), (x, z))
        arch(g, f, w / 2, b + 6.43, 36.64, w * 0.31, STAINED, divisions=1)
    order(g, -24.26, b + 1.45, 12.13, 32.65, h["ridge"] + 1.25, grace=False)
    north_portico(g, h["court_upper"], h["portico"])
    octagon(g, h, grace=False)
    observatory(g, h)


def observatory(g, h):
    """The astronomical tower on rue Saint-Jacques, distinct from the chapel."""
    x, z = 58.33, -47.27
    cap = h["observatory"]
    terrace = h["terrace"]
    r = 3.97
    g.box(48.31, -51.41, 59.02, -44.22, 17.05, terrace, PALE, cap=LEAD)
    g.box(x - r, z - r, x + r, z + r, 17.04, cap - 6.57, STONE, cap=RIB)
    for t in (0, pi / 2, pi, 3 * pi / 2):

        def f(u, y, d=0):
            return (x + (r + d) * cos(t) - u * sin(t), z + (r + d) * sin(t) + u * cos(t), y)

        for u in (-2.28, 0, 2.28):
            arch(g, f, u, 53.42, 56.97, 0.59, SHUTTER, divisions=1, tracery=False)
        for u in np.linspace(-3.69, 3.69, 10):
            g.beam(f(u, 50.57, 0.08), f(u, 52.13, 0.37), 0.29, LIME, MID)
        for y in (52.42, 53.23, 58.4, 59.21):
            g.beam(f(-4.37, y, 0.18), f(4.37, y, 0.18), 0.81, LIME, FAR, 0.39, True)
        vent(g, f, 0, 46.67, 0.43, 1.31)
        g.beam(f(-4.22, 60.65, 0.21), f(4.22, 60.65, 0.21), 0.085, LANTERN, MID)
        for u in np.linspace(-4.13, 4.13, 21):
            g.beam(f(u, 59.31, 0.21), f(u, 60.66, 0.21), 0.064, LANTERN, CLOSE)
    for s in (-1, 1):
        for u in (49.74, 52.57):
            arch(
                g,
                side(-51.41 if s < 0 else -44.22),
                u,
                45.72,
                50.63,
                0.69,
                PANE,
                divisions=1,
                tracery=False,
            )
    for v in (-50.06, -47.84, -45.62):
        for y in (39.14, 46.19):
            arch(g, west(48.31), v, y, y + 4.25, 0.62, PANE, divisions=1, tracery=False)
    for y in (45.02, 52.86, 54.59):
        g.box(47.94, -51.68, 54.56, -43.97, y - 0.13, y + 0.19, LIME, bottom=True)
    for d in (-50.88, -48.95, -46.71, -44.71):
        g.beam((48.23, d, 50.98), (48.03, d, 52.74), 0.251, WARM, MID)
    lathe(g, x, z, [(59.49, 3.83), (61.49, 3.95), (61.73, 4.33)], PALE, FAR, 28, True)
    drum(g, x, z, 4.17, 61.71, cap - 61.71, COPPER, 16, True)
    # The roof slot is modelled on the outer profile, perpendicular to
    # the rail ring, never a solid black rectangle through the dome.
    for u, material, w in [(0, LANTERN, 0.47), (-0.28, RIB, 0.11), (0.28, RIB, 0.11)]:
        chain = []
        for t, s in (
            (0, 1),
            (0.26, 0.967),
            (0.55, 0.834),
            (0.79, 0.596),
            (0.94, 0.337),
            (1, 0.122),
        ):
            chain.append((x + 4.23 * s, z + u, 61.77 + (cap - 61.71) * t))
        g.strips(chain, w, material, MID, 0.11)
