"""Two neoclassical porticoes, on different slopes and column grids."""

from math import pi
from paris_halles_mesh import FAR, MID, CLOSE, TRIM, STONE, WARM, SHADE, LIME
from paris_industrial import lathe
from paris_ordres import LEAD, west, column, tympanum
from paris_eglises import cross, dial
from paris_cite_letters import inscription
from paris_statues import robed
from paris_clochers import vent
from paris_paroisses import (
    BRASS,
    CHALK,
    SHUTTER,
    DARK,
    ZINC,
    aisle,
    walls,
    step,
    course,
    balusters,
    basilica,
    slit,
    apse,
)


def leaves(g, f, u, b, h, r):
    vent(g, f, u, b, r * 2, h, DARK)
    for s in (-1, 1):
        for i in range(3):
            low = b + i * h / 3 + 0.16
            high = b + (i + 1) * h / 3 - 0.16
            a = u + r * s * 0.1
            q = u + r * s * 0.9
            g.quad(
                f(a, low, 0.11), f(q, low, 0.11), f(q, high, 0.11), f(a, high, 0.11), SHUTTER, MID
            )
        g.beam(
            f(u + 0.134 * s, b + h * 0.33, 0.19),
            f(u + 0.134 * s, b + h * 0.47, 0.19),
            0.065,
            BRASS,
            TRIM,
        )
    course(g, f, u - 1.22 * r, u + 1.22 * r, b + h + 0.38, 0.35, 0.67)
    for s in (-1, 1):
        g.beam(
            f(u + s * (r + 0.19), b, 0.12),
            f(u + s * (r + 0.19), b + h + 0.28, 0.12),
            0.36,
            CHALK,
            MID,
        )


def relief(g, x, b, r, lift, count):
    # Small figures are in shallow relief outside the collision shell.
    for j in range(-count, count + 1):
        z = j * r / (count + 1.46)
        h = 0.82 * (lift - 0.45) * (1 - abs(z) / r)
        robed(
            g,
            (x - 0.19, z, b + 0.19),
            h,
            pi / 2 + ((j * 5) % 4 - 2) * 0.103,
            lean=-1 if j < 0 else 1,
            depth=0.46,
            reach=CLOSE,
        )
        if abs(j) > count // 2:
            g.beam(
                (x - 0.14, z * 0.86, b + 0.17), (x - 0.21, z * 1.14, b + 0.79), 0.19, CHALK, CLOSE
            )


def porch(g, r, back, b, e, top, n, w, order):
    z0 = r - 1.51
    step(g, -1.84, 0.06, 0, r - 0.15, b - 0.76, b, 5, 0.24)
    g.box(0.06, -r, back + 0.19, r, b - 4.9, b, STONE, cap=CHALK)
    for x in (0.92, back - 0.28):
        for j in range(n):
            z = z0 * (2 * j / (n - 1) - 1)
            column(g, x, z, b, e, w, FAR, order, 16)
    for j in range(4):
        x = 0.55 + j * (back - 1.12) / 3
        g.beam((x, -r, e - 0.12), (x, r, e - 0.12), 0.64, STONE, MID, 0.42)
    g.box(0.01, -r, back + 0.17, r, e, e + 1.98, STONE, bottom=True)
    for y, width in ((e + 0.2, 0.36), (e + 1.5, 0.15), (e + 1.96, 0.29)):
        g.box(
            -0.34, -r - 0.28, back + 0.19, r + 0.28, y - width / 2, y + width / 2, LIME, bottom=True
        )
    t = e + 2.06
    tympanum(g, west(0.23), t, r + 0.35, top - t, 0.53)
    for s in (-1, 1):
        g.quad(
            (0, 0, top),
            (0.01, s * (r + 0.25), t),
            (back + 0.25, s * (r + 0.25), t),
            (back + 0.25, 0, top),
            ZINC,
        )
    relief(g, -0.31, t, r, top - t, n - 1)


def lorette(g, h):
    b = h["street"] + 0.97
    r = 7.06
    porch(g, r, 6.41, b, 21.46, h["ridge"], 4, 0.748, 2)
    g.box(5.96, -12.24, 10.38, 12.24, b - 3, 18.48, STONE, cap=LEAD)
    g.box(6.41, -6.56, 10.47, 6.56, b, 24.55, WARM)
    f = west(5.96)
    leaves(g, f, 0, b, 5.32, 1.52)
    for s in (-1, 1):
        for z in (8.02, 11.67):
            g.box(5.56, s * z - 0.44, 6.16, s * z + 0.44, b - 0.44, 18.33, CHALK)
        leaves(g, f, s * 9.7, b - 0.49, 3.54, 1.05)
        for k in range(12):
            course(g, f, 7.63 * s, 11.9 * s, b + 0.72 + k * 0.81, 0.052, 0.118, WARM, TRIM)
    course(g, f, -12.61, 12.61, 18.38, 0.49, 0.59)
    inscription(
        g,
        lambda u, d, y: (-d, u, y),
        "BEATAE MARIAE VIRGINI LAURETANAE",
        22.13,
        0.061,
        0.084,
        SHADE,
    )
    for s in (-1, 0, 1):
        top = h["ridge"] - abs(s) * 2.51
        g.box(0.14, s * 5.79 - 0.52, 1.36, s * 5.79 + 0.52, top - 0.86, top + 0.46, CHALK)
        robed(
            g,
            (0.76, s * 5.79, top + 0.41),
            2.88 if not s else 2.19,
            pi / 2,
            lean=-1 if s < 0 else 1,
            reach=MID,
        )
    basilica(g, 6.23, 63.89, 6.94, b, 24.56, h["ridge"], 9, 19.92, window=1.27, shade=ZINC)
    for s in (-1, 1):
        aisle(g, s, 8.52, 53.79, 6.92, 16.18, b, 17.74, 18.88, 8, r=1.22)
        aisle(g, s, 53.78, 63.99, 6.92, 13.69, b, 17.66, 18.86, 2, r=1.1)
    apse(g, 63.72, 0, 5.37, b - 3, 19.97, h["apse"], 7, height=5.81)
    # A single square belfry sits at the opposite end from the pediment.
    x = 57.38
    g.box(x - 3.63, -3.61, x + 3.63, 3.61, 23.68, 40.31, CHALK)
    for f in walls(x, 0, 3.63, 3.61):
        course(g, f, -3.82, 3.82, 29.24, 0.46, 0.39)
        for j in (-1, 0, 1):
            slit(g, f, j * 1.43, 31.12, 38.43, 0.57, FAR)
        for j in (-1, 1):
            column(g, *f(3.21 * j, 30, 0.19)[:2], 29.43, 39.17, 0.29, FAR, 1, 8)
    g.box(x - 3.98, -3.98, x + 3.98, 3.98, 39.55, h["base"], LIME, bottom=True)
    for s in (-1, 1):
        g.tri((x - s * 4, -4, h["base"]), (x, 0, h["tower"]), (x - s * 4, 4, h["base"]), LEAD)
        g.tri((x - 4, s * 4, h["base"]), (x, 0, h["tower"]), (x + 4, s * 4, h["base"]), LEAD)
    cross(g, x, 0, h["tower"] - 0.15, 1.46)


def belltower(g, x, z, b, t):
    g.box(x - 3.46, z - 3.42, x + 3.46, z + 3.42, b, t - 1.36, CHALK)
    for f in walls(x, z, 3.46, 3.42):
        for sign in (-1, 1):
            slit(g, f, sign * 1.06, t - 10.95, t - 3.21, 0.78, FAR)
            column(g, *f(sign * 2.85, b, 0.16)[:2], t - 11.94, t - 2.37, 0.25, MID, 1, 8)
        dial(g, f, 1.28, t - 14.64)
        for y in (t - 16.6, t - 12.31, t - 11.8, t - 2.34):
            course(g, f, -3.55, 3.55, y, 0.31, 0.43)
        balusters(g, f, -3.51, 3.51, t - 1.18, 0.97)
    g.box(x - 3.99, z - 3.99, x + 3.99, z + 3.99, t - 1.89, t - 1.11, LIME, cap=ZINC, bottom=True)
    for s in (-1, 1):
        for v in (-1, 1):
            g.post((x + s * 3.47, z + v * 3.46), 0.28, t - 1.18, t + 0.3, LIME, FAR)


def vincent(g, h):
    b = h["court_top"] + 2.45
    # Three flights with landings. The lowest flight follows the fall of
    # square Aristide Cavaillé-Coll rather than a single ground level.
    # Leave the old municipal lanterns and tree beds on both margins.
    step(g, -47.81, -35.29, 1.03, 5.19, h["court_bottom"] - 0.76, 22.09, 19, 0.74)
    g.box(-35.31, -4.9, -32.12, 6.96, 17.24, 22.09, STONE)
    step(g, -32.12, -26.43, 1.03, 5.19, 22.09, h["street"] + 0.29, 10, 0.74)
    g.box(-26.43, -4.9, -19.81, 6.96, 19.71, h["street"] + 0.29, STONE)
    step(g, -19.81, -13.83, 1.03, 5.19, h["street"] + 0.29, h["court_top"] + 0.19, 10, 0.74)
    g.box(-13.84, -4.9, -13.53, 6.96, 21.64, h["court_top"] + 0.19, STONE)
    g.box(-13.53, -11.21, -6.01, 11.21, 21.66, h["court_top"] + 0.19, STONE, cap=CHALK)
    step(g, -6.01, -1.84, 0, 10.47, h["court_top"] + 0.19, b - 0.76, 9, 0.59)
    for s in (-1, 1):
        g.box(-13.89, s * 10.86 - 0.65, -1.41, s * 10.86 + 0.65, 22.33, b - 0.36, LIME)
        for x, y in [
            (-47.74, 20.06),
            (-32, 23.08),
            (-19.83, 24.72),
            (-13.75, 26.9),
            (-5.96, 27.56),
        ]:
            z = 1.03 + s * 5.49 if x < -14 else s * 10.27
            g.box(x - 0.61, z - 0.61, x + 0.61, z + 0.61, y - 2.23, y + 0.72, WARM)
            g.box(x - 0.74, z - 0.74, x + 0.74, z + 0.74, y + 0.69, y + 0.98, CHALK)
            lathe(
                g, x, z, [(y + 0.97, 0.32), (y + 1.32, 0.42), (y + 1.65, 0.21)], LIME, MID, 10, True
            )
    porch(g, 11.17, 12.89, b, 39.56, h["portico"], 6, 0.72, 1)
    g.box(12.51, -11.69, 20.37, 11.69, b - 5, 49.71, CHALK)
    f = west(12.51)
    for z in (-7.66, 0, 7.66):
        leaves(g, f, z, b, 6.74, 1.88)
    # Polychrome wall panels within the deep porch.
    for i in (-1, 0, 1):
        for j in range(3):
            a = 35.37 + j * 1.14
            m = (21, [(78, 105, 143), (168, 106, 65), (89, 134, 143)][(i + j) % 3])
            g.quad(
                f(7.66 * i - 2.26, a, 0.08),
                f(7.66 * i + 2.26, a, 0.08),
                f(7.66 * i + 2.26, a + 1.03, 0.08),
                f(7.66 * i - 2.26, a + 1.03, 0.08),
                m,
                MID,
            )
    g.box(12.29, -18.46, 21.27, 18.46, 49.56, 50.31, LIME, bottom=True)
    for z in (-7.65, -2.53, 2.53, 7.65):
        g.box(12.37, z - 0.63, 14.23, z + 0.63, 50.3, 50.95, STONE)
        robed(g, (13.08, z, 50.9), 2.92, pi / 2, lean=(-1 if z < 0 else 1))
    for s in (-1, 1):
        belltower(g, 16.56, s * 14.64, b - 4.4, h["scaffold"] - 1.65)
    basilica(g, 20.08, 81.56, 11.22, b - 4.13, 52.16, h["ridge"], 9, 43.04, window=1.95, shade=ZINC)
    for s in (-1, 1):
        aisle(
            g, s, 20.12, 74.9, 11.16, 18.1, b - 4.66, 41.08, h["aisle"] + 1.22, 8, r=1.75, low=30.68
        )
    apse(g, 81.28, 0, 8.93, b - 5.31, 41.27, h["choir"], 7, height=9.76)
    apse(g, 90.01, 0, 4.14, b - 5.31, 36.73, 38.73, 5, height=6.75)
