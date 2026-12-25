"""Cycle underpass beneath the Etoile. Profile inside the bore is inferred.

IGN resolves both lips and open cuts. The interior plan follows OSM way
14163844, bent around the Arc. Clearance from the Paris technical sheet.
"""
from itertools import pairwise

import numpy as np
from paris_champs_plan import world
from paris_halles_mesh import FAR, CLOSE, MID, TRIM, LIME
from paris_industrial import Industrial, STEEL, DARK, BLACK

# s, centre across the avenue, invert elevation, clear half-width.
# At both ends meet the inner face of the bevelled retaining wall.
CONTROL = np.array([
    [-181.44, -20.675, 24.97, 3.725], [-93.83, -21.86, 24.24, 3.74],
    [-78.21, -23.28, 24.10, 3.74], [-13.28, -34.69, 23.89, 3.74],
    [12.39, -35.84, 23.86, 3.74], [41.07, -31.23, 23.82, 3.74],
    [59.80, -27.28, 23.79, 3.74], [85.04, -23.47, 23.75, 3.74],
    [154.47, -21.52, 23.70, 3.68], [194.80, -21.11, 23.66, 2.99],
])
HEIGHT = 2.40
DECK = (20, (78, 80, 83), 226)
TILE = (43, (185, 183, 162), 227)
CROWN = (43, (136, 133, 119), 228)
TRIMSTONE = (21, (178, 173, 159))


def sections():
    for a, b in pairwise(CONTROL):
        yield from np.linspace(a, b, int(np.ceil((b[0] - a[0]) / 5)), endpoint=False)
    yield CONTROL[-1]


def bore(g, a, b):
    # Shared edges at every section. World station keeps lighting, tiles
    # and paint continuous across the streamed chunks on both renderers.
    def side(q, sign, h):
        s, t, y, w = q
        return s, t + sign * w, y + h

    for k in (-1, 1):
        ps = [side(a, k, 0), side(b, k, 0), side(b, k, HEIGHT), side(a, k, HEIGHT)]
        uv = [(a[0], 0), (b[0], 0), (b[0], HEIGHT), (a[0], HEIGHT)]
        g.quad(*ps[::k], TILE, FAR, uv[::k])
    for h, material, winding in ((0, DECK, 1), (HEIGHT, CROWN, -1)):
        ps = [side(a, -1, h), side(a, 1, h), side(b, 1, h), side(b, -1, h)]
        uv = [(a[0], -a[3]), (a[0], a[3]), (b[0], b[3]), (b[0], -b[3])]
        g.quad(*ps[::winding], material, FAR, uv[::winding])


def railing(g, a, b):
    a, b = np.array(a), np.array(b)
    g.beam(a, b, .24, TRIMSTONE, FAR, depth=.19, ends=True)
    for h in (.18, .66, 1.02):
        g.beam(a + [0, 0, h], b + [0, 0, h], .052, DARK, MID, ends=True)
    n = max(1, int(np.ceil(np.linalg.norm(b - a) / 2.15)))
    for s, t, y in np.linspace(a, b, n, endpoint=False):
        g.box(s - .044, t - .044, s + .044, t + .044, y - .12, y + 1.05, DARK, MID)
    for s, t, y in np.linspace(a, b, n * 9, endpoint=False):
        g.beam((s, t, y + .17), (s, t, y + 1.03), .023, DARK, TRIM)


def entrance(g, floor, portal, sign):
    s, t, y, w = portal
    face = s + .09 * sign
    lip = floor(s - sign * .1, t)
    # Roof and cheeks close only the gap above and beside the clear bore.
    x0, x1 = sorted([s - sign * .45, face])
    g.box(x0, t - w - .49, x1, t + w + .49, y + HEIGHT, lip + .16,
          TRIMSTONE, FAR, bottom=True)
    for k in (-1, 1):
        p = t + k * w
        z0, z1 = sorted([p, p + k * .49])
        g.box(x0, z0, x1, z1, y - .12, y + HEIGHT, TRIMSTONE, FAR)
        g.beam((face, p, y + .02), (face, p, y + HEIGHT), .061, BLACK, MID)
    g.beam((face, t - w, y + HEIGHT + .08), (face, t + w, y + HEIGHT + .08), .116, STEEL)
    railing(g, (s - .30 * sign, t - w - .31, lip + .20), (s - .30 * sign, t + w + .31, lip + .20))
    for k in (-1, 1):
        if sign == 1:
            edge = ([(194.8, -24.39), (224, -24.38), (249.9, -24.33), (262, -23.47)]
                    if k < 0 else [(194.8, -17.79), (224, -17.75), (249.5, -17.68), (263, -14.87)])
        else:
            edge = [(-181.44, -24.7 if k < 0 else -16.66), (-210, -24.7 if k < 0 else -16.66),
                    (-240, -24.7 if k < 0 else -16.66)]
        for a, b in pairwise(edge):
            # Follow the grade of the raised pavement, independently of
            # the lower cycle track. Do not span the sloping entrance.
            samples = np.linspace(a, b, 5)
            path = [(x, v, floor(x, v) + .061) for x, v in samples]
            for first, last in pairwise(path):
                railing(g, first, last)


def tunnel(patch, floor):
    points = list(sections())
    for i in range(0, len(points) - 1, 20):
        g = Industrial(world)
        for a, b in pairwise(points[i:i + 21]):
            bore(g, a, b)
        patch.add(g)
    for sign, portal in ((-1, CONTROL[0]), (1, CONTROL[-1])):
        g = Industrial(world)
        entrance(g, floor, portal, sign)
        patch.add(g)
