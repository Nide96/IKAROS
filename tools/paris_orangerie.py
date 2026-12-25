"""Musée de l'Orangerie. Twin pediments, south winter-garden bays and skylight."""

from itertools import pairwise
import numpy as np
from paris_halles_mesh import FAR, MID, CLOSE, STONE, WARM, LIME
from paris_eglises import BED, PALE, effigy
from paris_eustache import arc, arch
from paris_ordres import LEAD, SLATE
from paris_ordres import RIB, column, tympanum
from paris_cite_letters import inscription
from paris_industrial import disc

GLAZING = (34, (125, 156, 158), 4)
FRAME = (43, (168, 186, 177))
GREEN = (43, (84, 122, 110))
FROSTED = (34, (147, 156, 163), 5)
METAL = (43, (62, 76, 80))
LETTERS = (0, (234, 216, 157))
PEARL = (21, (214, 204, 182))


def entrance(g, s, h):
    """The channeled shafts are paired on either side of the glazed recess."""
    b = h["street"]
    apex = h["east_door" if s > 0 else "pediment"]
    x = 50.43
    f = lambda u, y, d=0: ((x + d) * s, -s * u, y)

    def slab(a, c, y, t, w, m):
        u, v = sorted((s * a, s * c))
        g.box(u, -w, v, w, y, t, m)

    for k in range(3):
        slab(49.82, 53.42 - 0.33 * k, b - 1.11, b + 0.134 * (k + 1), 5.41, BED if k == 0 else STONE)
    arch(g, f, 0, b + 0.402, 14.04, 2.4, PALE, divisions=1, tracery=False)
    arc(g, f, 0, 14.03, 2.47, 0.24, 0.31, LIME, MID, n=20)
    g.quad(
        f(-1.85, b + 0.41, 0.164),
        f(1.85, b + 0.41, 0.164),
        f(1.85, 13.43, 0.164),
        f(-1.85, 13.43, 0.164),
        GLAZING,
        FAR,
        ((0, 0), (3.7, 0), (3.7, 4.5), (0, 4.5)),
    )
    for u in (-2.02, -1.82, 0, 1.82, 2.02):
        g.beam(f(u, b + 0.39, 0.216), f(u, 13.38, 0.216), 0.143, GREEN if abs(u) < 2 else LIME, MID)
    for y in (11.42, 13.46, 13.63):
        g.beam(f(-2.01, y, 0.21), f(2.01, y, 0.21), 0.179, LIME if y > 13 else FRAME, MID)
    for u in (-4.03, -2.91, 2.91, 4.03):
        center = f(u, 0, 0.98)
        column(g, *center[:2], b + 0.38, 17.41, 0.379, FAR, 2, 14)
        for i in range(6):
            y = 10.14 + i * 1.163
            g.post(center[:2], 0.431, y, y + 0.36, LIME, MID, 14)
    for y, w, th in ((17.61, 4.69, 0.55), (18.16, 4.5, 0.57), (18.54, 4.95, 0.31)):
        slab(49.51, 52.07, y - th * 0.5, y + th * 0.5, w, WARM if y < 18 else PEARL)
    # Separate roof of the portico, set slightly forward of the long gable.
    tympanum(g, lambda u, y, d=0: f(u, y, d + 1.01), 18.56, 5.04, apex - 18.56, 0.68)
    for j in range(-3, 4):
        effigy(g, lambda u, y, d=0: f(u, y, 1.29 + d), j * 0.87, 18.64, 1.68 - abs(j) * 0.39)
    inscription(g, lambda u, d, y: f(u, y, d), "ORANGERIE", 17.768, 1.705, 0.127, LETTERS)
    for sign in (-1, 1):
        for y in np.arange(9.25, 17.35, 0.648):
            g.beam(f(sign * 4.68, y, 0.04), f(sign * 7.39, y, 0.04), 0.13, STONE, CLOSE, 0.074)
        g.beam(f(sign * 7.06, b + 0.03, 0.031), f(sign * 7.06, 18.81, 0.031), 0.65, WARM, FAR)
    g.beam(f(0, 16.22, 0.19), f(0, 16.92, 0.31), 0.41, STONE, MID)
    if s < 0:
        disc(g, f(0, 14.95, 0.22), (-1, 0, 0), 0.472, (0, (229, 138, 52)), MID, 16)
        g.beam(f(-0.09, 15.46, 0.22), f(0.46, 15.61, 0.22), 0.19, GREEN, CLOSE)


def orangerie(g, h):
    b = h["street"]
    eave = (h["eave"] + h["north_eave"]) * 0.5
    ridge = h["ridge"]
    # Recessed winter-garden glazing looks towards the Seine. The long
    # north wall, beside the terrace, is solid ashlar.
    g.box(-50.43, -7.41, 50.43, 7.17, b - 4.01, eave + 0.018, PEARL, cap=LEAD)
    g.box(-50.6, -7.52, 50.61, 7.57, b - 1.81, b + 0.57, BED, cap=LIME)
    g.box(-50.69, -7.71, 50.64, 7.63, 18.37, eave - 0.11, WARM, cap=LEAD, bottom=True)
    for s in (-1, 1):
        entrance(g, s, h)  # twin ends on the garden terrace
        for y, w in [(9.3, 0.28), (17.96, 0.21), (18.39, 0.38), (18.99, 0.23)]:
            g.beam((-50.61, 7.52 * s, y), (50.62, 7.52 * s, y), w, LIME, FAR, w * 0.68, True)
        a, bx = (-50.53, 50.53)
        for t, v in ((a, a + 6.32), (bx, bx - 6.32)):
            g.tri((t, s * 7.54, eave), (v, s * 7.54, eave), (v, 0, ridge), SLATE)
            if s > 0:
                g.tri((v, 0, ridge), (t, 7.54, eave), (t, -7.54, eave), SLATE)
            g.beam((v, 0, ridge), (t, 7.56 * s, eave), 0.198, LEAD, FAR)
        for v, w in pairwise(np.linspace(a + 6.32, bx - 6.32, 25)):
            g.quad(
                (v, s * 7.54, eave),
                (w, s * 7.54, eave),
                (w, 0, ridge),
                (v, 0, ridge),
                FROSTED,
                FAR,
                ((0, 0), (w - v, 0), (w - v, 8.6), (0, 8.6)),
            )
        for v in np.linspace(a + 6.3, bx - 6.3, 49):
            g.beam((v, s * 7.61, eave + 0.025), (v, 0, ridge + 0.031), 0.126, RIB, MID)
        for t in (0.235, 0.481, 0.744, 0.982):
            z = s * 7.54 * t
            y = ridge + (eave - ridge) * t + 0.04
            g.beam((a + 6.29, z, y), (bx - 6.29, z, y), 0.116, RIB, MID)
        g.beam((a, s * 7.55, eave - 0.09), (bx, s * 7.55, eave - 0.09), 0.33, LEAD, FAR)
    g.beam((-44.22, 0, ridge), (44.22, 0, ridge), 0.29, LEAD, FAR, 0.19)
    grid = np.linspace(-49.75, 49.75, 14)
    for a, c in pairwise(grid):
        x0, x1 = a + 0.37, c - 0.37
        z = 7.237
        g.quad(
            (x0, z, 9.21),
            (x1, z, 9.21),
            (x1, z, 17.91),
            (x0, z, 17.91),
            GLAZING,
            FAR,
            ((0, 0), (x1 - x0, 0), (x1 - x0, 8.7), (0, 8.7)),
        )
        for x in np.linspace(x0, x1, 8):
            g.beam((x, 7.356, 9.15), (x, 7.356, 18.06), 0.124, FRAME, MID)
            g.beam((x, 7.412, 9.15), (x, 7.412, 18.06), 0.043, GREEN, CLOSE)
        for y in (9.13, 11.35, 13.49, 15.64, 17.88):
            g.beam((x0, 7.364, y), (x1, 7.364, y), 0.131, FRAME, MID)
        for x in (x0, x1):
            g.beam((x, 7.45, 9.14), (x, 7.45, 18.26), 0.226, LIME, MID)
    for x in grid:
        g.box(x - 0.36, 7.06, x + 0.36, 7.68, b + 0.19, 18.43, WARM)
        g.box(x - 0.31, -7.72, x + 0.31, -7.32, b + 0.17, 18.43, WARM)
        for s in (-1, 1):
            for y in (9.63, 17.73, 18.03):
                g.beam(
                    (x - 0.48, s * 7.55, y), (x + 0.48, s * 7.55, y), 0.55, LIME, MID, 0.221, True
                )
