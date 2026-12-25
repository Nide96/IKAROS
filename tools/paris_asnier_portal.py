"""Rue Geoffroy-l'Asnier portal, fan tympanum and hinged carriage doors."""

from itertools import pairwise
from math import cos, pi, sin, tau

import numpy as np
from paris_asnier_detail import block, flower, panel
from paris_cite_letters import GLYPHS
from paris_eustache import arc
from paris_halles_mesh import CLOSE, FAR, IRON, LIME, MID, STONE, TRIM, WARM
from paris_montmartre import lettering
from paris_paroisses import course
from paris_quais import band
from paris_sens_detail import CHISEL, LIGHT, REVEAL, shifted
from paris_statues import head

ENAMEL = (0, (46, 63, 59))
MOULD = (0, (68, 83, 74))
HOLLOW = (0, (34, 48, 44))
BRASS = (43, (201, 167, 108))
PLAQUE = (0, (59, 53, 48))
ENTRY_R = 1.34
SPRING = 12.32
LINTEL = 14.061
WIDTH = 1.505
RECESS = 0.267
HINGE = 1.274
LEAF = 1.247
BACK = 0.504


def number(g, f, text, y, s, d, mat):
    glyphs = {
        **GLYPHS,
        "5": ("34 04 02 22 31 20 00",),
        "6": ("34 14 03 01 10 20 31 22 02",),
    }
    for j, ch in enumerate(text):
        for line in glyphs[ch]:
            offset = (j - 0.5 * len(text)) * 5 + 1
            g.strips(
                [f((offset + int(u)) * s, y + int(v) * s, d) for u, v in line.split()],
                s * 0.49,
                mat,
                TRIM,
            )


def scroll(g, f, x, y, r, out, side=1, mat=LIGHT, width=0.037):
    angles = np.linspace(0, 1.71 * pi, 12)
    g.strips(
        [
            f(
                x + side * r * cos(a) * (1 - a / tau),
                y + r * sin(a) * (1 - a / tau),
                out + 0.005 * a,
            )
            for a in angles
        ],
        width,
        mat,
        CLOSE,
    )


def swing(x, d, side, angle):
    return side * (HINGE - x * np.cos(angle) - d * np.sin(angle)), -BACK - x * np.sin(
        angle
    ) + d * np.cos(angle)


def leaf(g, f, side, opened):
    # Work in hinge distances so that both curved heads, back panels and
    # knocker share a single rigid transformation for the full travel.
    angle = pi / 2 if opened else 0
    points = []

    def p(x, y, d=0):
        points.append((x, d, y))
        u, v = swing(x, d, side, angle)
        return f(u, y, v)

    b = 10.018
    for d in (-0.047, 0.047):
        band(g, p, 0, LEAF, b, SPRING, ENAMEL, d, FAR)

    def crown(a, d):
        return p(HINGE * (1 - cos(a)), SPRING + HINGE * sin(a), d)

    angles = np.linspace(0, np.arccos(1 - LEAF / HINGE), 13)
    for a, c in pairwise(angles):
        for d in (-0.047, 0.047):
            g.tri(p(LEAF, SPRING, d), crown(a, d), crown(c, d), ENAMEL)
        g.quad(
            crown(a, 0.047), crown(c, 0.047), crown(c, -0.047), crown(a, -0.047), MOULD
        )
    for x, t in ((0, SPRING), (LEAF, SPRING + HINGE * sin(angles[-1]))):
        g.quad(p(x, b, -0.047), p(x, b, 0.047), p(x, t, 0.047), p(x, t, -0.047), HOLLOW)
    g.quad(
        p(0, b, -0.047), p(LEAF, b, -0.047), p(LEAF, b, 0.047), p(0, b, 0.047), HOLLOW
    )
    for x in (0.064, LEAF - 0.065):
        t = SPRING + (0.24 if x < 0.3 else 1.217)
        g.beam(p(x, b + 0.043, 0.059), p(x, t, 0.059), 0.085, ENAMEL, MID, 0.062)
    for y, h in (
        (10.253, 0.187),
        (10.545, 0.24),
        (11.074, 0.624),
        (11.713, 0.327),
        (12.147, 0.169),
    ):
        c = 0.586
        for sign in (-1, 1):
            panel(g, p, c, y, y + h, 0.411, MOULD, sign * 0.066, 0.026, MID)
        band(g, p, c - 0.366, c + 0.366, y + 0.036, y + h - 0.036, HOLLOW, 0.058, CLOSE)
        if h > 0.6:
            arc(g, p, c, y + 0.318, 0.173, 0.033, 0.073, MOULD, CLOSE, 16, True)
            flower(g, p, c, y + 0.318, 0.145, 0.089, MOULD)
        elif h > 0.2:
            for i in (-1, 0, 1):
                panel(
                    g,
                    p,
                    c + i * 0.251,
                    y + 0.038,
                    y + h - 0.038,
                    0.088,
                    MOULD,
                    0.079,
                    0.014,
                )
    g.strips(
        [
            p(HINGE - 1.071 * cos(a), SPRING + 1.068 * sin(a), 0.068)
            for a in np.linspace(0.055, 1.327, 12)
        ],
        0.044,
        MOULD,
        MID,
    )
    flower(g, p, 0.801, 12.747, 0.248, 0.08, MOULD)
    for y in (10.384, 11.882, 12.294):
        g.beam(p(0.05, y, -0.089), p(0.58, y, -0.089), 0.054, IRON, CLOSE)
    if side == 1:
        arc(g, p, 0.589, 11.31, 0.099, 0.031, 0.159, IRON, CLOSE, 12, True)
        g.beam(p(0.589, 11.42, 0.066), p(0.589, 11.42, 0.164), 0.073, IRON, MID)
    # Verify both half-leaves can be swung through all 90 degrees inside
    # the reveal. Evaluate every control point incl. handles and hinges.
    x, d, y = np.asarray(points).T
    u, v = swing(x, d, side, np.linspace(0, pi / 2, 91)[:, None])
    if (
        np.max(abs(u)) > WIDTH - 0.053
        or np.max(v) > -RECESS - 0.063
        or np.min(u * side) < 0.01
        or np.max(y) > LINTEL - 0.05
    ):
        raise ValueError("Carriage door cannot swing freely")


def opening(g, f, w, cap, back, bw):
    # The round opening only pierces the street stonework. Behind it the
    # taller square soffit and the court portal leave space for the leaves.
    for sign in (-1, 1):
        a, b = sorted((sign * ENTRY_R, sign * w))
        band(g, f, a, b, 8.885, cap, LIME, 0, FAR)
        a, b = sorted((sign * WIDTH, sign * bw))
        band(g, back, a, b, 8.885, cap, LIGHT, 0, FAR)
        g.quad(
            f(sign * ENTRY_R, 8.88),
            f(sign * ENTRY_R, 8.88, -RECESS),
            f(sign * ENTRY_R, SPRING, -RECESS),
            f(sign * ENTRY_R, SPRING),
            WARM,
        )
        a, b = sorted((sign * ENTRY_R, sign * WIDTH))
        band(g, f, a, b, 8.885, LINTEL, STONE, -RECESS, FAR)
        g.quad(
            f(sign * WIDTH, 8.885, -RECESS),
            back(-sign * WIDTH, 8.885),
            back(-sign * WIDTH, LINTEL),
            f(sign * WIDTH, LINTEL, -RECESS),
            STONE,
        )
        for t in (10.295, 13.708):
            g.beam(
                f(sign * (WIDTH - 0.037), t, -1.982),
                back(-sign * (WIDTH - 0.037), t, -0.021),
                0.084,
                WARM,
                MID,
            )
    band(g, back, -WIDTH, WIDTH, LINTEL, cap, LIGHT, 0, FAR)
    g.quad(
        f(-WIDTH, LINTEL, -RECESS),
        f(WIDTH, LINTEL, -RECESS),
        back(-WIDTH, LINTEL),
        back(WIDTH, LINTEL),
        WARM,
    )
    for a, b in pairwise(np.linspace(0, pi, 21)):
        x = ENTRY_R * cos(a)
        u = ENTRY_R * cos(b)
        y = SPRING + ENTRY_R * sin(a)
        v = SPRING + ENTRY_R * sin(b)
        g.quad(f(x, y), f(u, v), f(u, cap), f(x, cap), LIME)
        g.quad(f(x, y), f(u, v), f(u, v, -RECESS), f(x, y, -RECESS), WARM)
        g.quad(
            f(x, y, -RECESS),
            f(u, v, -RECESS),
            f(u, LINTEL, -RECESS),
            f(x, LINTEL, -RECESS),
            STONE,
        )
    # Entrance, stone reveals and paving remain live physical boundaries.
    leaf(g, f, -1, False)
    leaf(g, f, 1, True)
    for d in (2.426, 5.697, 8.912):
        g.beam(
            f(-1.616, LINTEL - 0.062, -d),
            f(1.462, LINTEL - 0.062, -d),
            0.163,
            STONE,
            MID,
        )
        for side in (-1, 1):
            g.beam(
                f(side * 1.478 - d * 0.015, 10.052, -d),
                f(side * 1.478 - d * 0.015, LINTEL, -d),
                0.12,
                LIME,
                MID,
            )
    for d in (4.031, 7.608):
        block(
            g,
            f,
            -0.176,
            0.176,
            -d - 0.159,
            -d + 0.159,
            13.823,
            13.981,
            LIGHT,
            MID,
            True,
        )
        for side in (-1, 1):
            g.beam(
                f(-0.183, 13.801, -d + 0.141 * side),
                f(0.184, 13.801, -d + 0.141 * side),
                0.034,
                IRON,
                CLOSE,
            )
    for side in (-1, 1):
        p = lambda u, y, d=0, side=side: f(
            -0.012 * (6.122 - u) + side * (WIDTH - d), y, u - 6.122
        )
        band(g, p, -0.713, 0.713, 9.997, 12.648, REVEAL, 0.04, FAR)
        panel(g, p, 0, 10.129, 12.571, 0.655, MOULD, 0.063, 0.041)
        for u in (-0.313, 0.313):
            panel(g, p, u, 10.415, 12.344, 0.242, ENAMEL, 0.085, 0.033)


def tympanum(g, f):
    """Fan of scallops and drapes behind the lettered black marble."""
    y0 = 14.768
    r = 2.118
    for radius, width, out, mat in (
        (ENTRY_R, 0.146, 0.119, STONE),
        (1.49, 0.059, 0.174, LIGHT),
    ):
        arc(g, f, 0, SPRING, radius, width, out, mat, FAR, 20)
    for radius, width, out, mat, lod in (
        (r, 0.159, 0.319, STONE, FAR),
        (r + 0.158, 0.075, 0.366, LIGHT, MID),
        (r + 0.233, 0.397, 0.255, CHISEL, FAR),
        (r + 0.627, 0.101, 0.409, STONE, MID),
        (r + 0.722, 0.201, 0.45, LIGHT, FAR),
        (r + 0.912, 0.056, 0.489, REVEAL, MID),
    ):
        arc(g, f, 0, y0, radius, width, out, mat, lod, 28)
    for a in np.linspace(0.05, pi - 0.05, 23):
        flower(g, f, 2.533 * cos(a), y0 + 2.533 * sin(a), 0.187, 0.302, LIGHT)
        scroll(g, f, 2.518 * cos(a), y0 + 2.518 * sin(a), 0.101, 0.327, 1, STONE, 0.023)
    for side in (-1, 1):
        for x in (2.406, 3.126):
            p = shifted(f, x * side, 0)
            block(g, p, -0.301, 0.301, -0.035, 0.328, 9.655, y0 - 0.112, STONE)
            band(g, p, -0.265, 0.265, 10.36, y0 - 0.287, LIGHT, 0.339, FAR)
            for y, w, h, out in [
                (10.003, 0.332, 0.635, 0.454),
                (10.358, 0.323, 0.126, 0.397),
                (y0 - 0.269, 0.319, 0.121, 0.386),
                (y0 - 0.127, 0.404, 0.173, 0.493),
                (y0 + 0.059, 0.438, 0.116, 0.525),
            ]:
                course(g, p, -w, w, y, h, out, LIME, MID)
            for s in (-1, 1):
                scroll(g, p, 0.213 * s, y0 - 0.145, 0.134, 0.563, s, LIGHT, 0.044)
                g.beam(
                    p(0.252 * s, y0 - 0.364, 0.417),
                    p(0.252 * s, y0 - 0.181, 0.456),
                    0.092,
                    LIME,
                    CLOSE,
                )
            flower(g, p, 0, y0 - 0.106, 0.113, 0.52, LIGHT)
        p = shifted(f, side * 1.436, 0)
        block(g, p, -0.093, 0.093, -0.012, 0.154, 9.855, SPRING, LIGHT)
        course(g, p, -0.139, 0.139, SPRING, 0.104, 0.239, LIGHT, MID)
        # Iron chasse-roues curve into the inner part of the jamb.
        g.strips(
            [
                f(side * 1.244, 9.819, 0.141),
                f(side * 1.244, 10.307, 0.141),
                f(side * 1.259, 10.401, 0.097),
                f(side * 1.413, 10.401, 0.089),
            ],
            0.071,
            IRON,
            MID,
        )
        for k in range(5):
            phi = 0.091 + k * 0.244
            x = 1.896 * side * cos(phi)
            y = 14.511 + 1.915 * sin(phi)
            scroll(g, f, x, y, 0.164, 0.149, side, LIGHT, 0.058)
            g.strips(
                [
                    f(0.376 * side, 14.861, 0.16),
                    f(0.919 * side, 14.632 + k * 0.19, 0.112),
                    f(x, y + 0.135, 0.114),
                ],
                0.029,
                STONE,
                CLOSE,
            )
        for j in range(3):
            g.strips(
                [
                    f(
                        side * (0.527 + 1.31 * t),
                        14.432 + 0.191 * t - 0.442 * sin(pi * t) - j * 0.056,
                        0.177 + j * 0.027,
                    )
                    for t in np.linspace(0, 1, 14)
                ],
                0.044,
                LIGHT,
                CLOSE,
            )
        scroll(g, f, side * 0.553, 14.472, 0.213, 0.282, side, LIGHT, 0.066)
        g.quad(
            f(0, 13.547, 0.167),
            f(side * 0.392, 13.547, 0.167),
            f(side * 0.631, 14.43, 0.167),
            f(0, 14.43, 0.167),
            STONE,
        )
    # Bronze letters lie on the stone tablet, separate from the carving.
    y = 15.364
    for a, b in pairwise(np.linspace(0, tau, 29)):
        g.tri(
            f(0, y, 0.263),
            f(0.49 * cos(a), y + 0.49 * sin(a), 0.263),
            f(0.49 * cos(b), y + 0.49 * sin(b), 0.263),
            PLAQUE,
        )
    arc(g, f, 0, y, 0.483, 0.066, 0.297, LIGHT, MID, 28, True)
    arch = lambda u, v, h: f(u, h, v)
    head(g, arch, 0, 0.291, y + 0.763, 0.212, LIGHT, STONE, CLOSE)
    for side in (-1, 1):
        for j in range(5):
            scroll(
                g,
                f,
                side * (0.21 + j * 0.072),
                y + 0.813 - 0.131 * j,
                0.149,
                0.268,
                side,
                LIME,
                0.05,
            )
    for text, offset, scale in [
        ("HOTEL", 0.239, 0.0125),
        ("DE CHALONS", 0.113, 0.0121),
        ("1625", -0.006, 0.0126),
        ("DE LUXEMBOURG", -0.119, 0.011),
        ("1659", -0.232, 0.0126),
    ]:
        if text.isdigit():
            number(g, f, text, y + offset, scale, 0.281, BRASS)
        else:
            lettering(g, f, text, y + offset, scale, 0.281, BRASS)
    # Enamel street number to the right of the portal.
    p = shifted(f, 3.741, 0)
    band(g, p, -0.183, 0.183, 13.903, 14.134, LIGHT, 0.049, MID)
    number(g, p, "26", 13.951, 0.033, 0.074, REVEAL)
