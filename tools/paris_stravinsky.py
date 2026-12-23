"""The surveyed Stravinsky basin, jets, and the west edge of the square.

These are stylised, original mechanical and polychrome arrangements. The
survey caught the dry basin during restoration and does not resolve them.
"""

import math

import numpy as np
import shapely as sh
from paris_beaubourg_frame import merri
from paris_halles_mesh import CLOSE, FAR, MID, pieces, sides
from paris_industrial import (
    BLACK,
    DARK,
    METAL,
    PAPER,
    ROOF,
    STEEL,
    WINDOW,
    ZINC,
    cowl,
    lathe,
    pipe,
)

POOL = (29, (48, 108, 116), 1)
SPRAY = (30, (171, 207, 220), 1)
RIM = (0, (222, 218, 210))
INK = (44, (26, 28, 29))
ENAMEL = [
    (44, rgb)
    for rgb in [
        (238, 41, 38),
        (254, 185, 16),
        (15, 126, 207),
        (103, 185, 31),
        (235, 235, 227),
        (215, 30, 111),
        (23, 51, 156),
        (255, 106, 11),
    ]
]
BRICK = (0, (169, 110, 82))
SHUTTER = (0, (76, 80, 84))
# Position, diameter factor and type: seven mechanical pieces, six in
# colour and three mixed. Keep clear gaps to fly low above the water.
PIECES = [
    (12.1, -74.55, 0.96, "wheel"),
    (17.25, -75.12, 1.12, "plume"),
    (22.13, -73.82, 0.82, "orbit"),
    (14.63, -69.1, 1.19, "loop"),
    (20.3, -68.37, 1.06, "mobile"),
    (11.98, -63.82, 0.9, "mobile"),
    (17.21, -62.33, 1.10, "wave"),
    (22.44, -63.69, 1.07, "bloom"),
    (13.7, -58.56, 1.02, "orbit"),
    (20.47, -58.37, 0.96, "wheel"),
    (11.88, -53.6, 0.93, "plume"),
    (16.88, -53.9, 0.94, "wheel"),
    (22.39, -52.52, 1.21, "loop"),
    (12.9, -47.47, 1.26, "bloom"),
    (17.64, -46.71, 0.97, "mobile"),
    (22.26, -46.73, 0.79, "wave"),
]


def wheel(g, point, center, radius, spokes):
    x, z, y = center
    angles = np.linspace(0, math.tau, 21)
    path = [
        point(x + radius * math.cos(t), z, y + radius * math.sin(t)) for t in angles
    ]
    pipe(g, path, 0.083, INK, MID, 6)
    p = point(*center)
    for t in np.arange(spokes) * math.tau / spokes:
        g.beam(
            p,
            point(x + radius * math.cos(t), z, y + radius * math.sin(t)),
            0.053,
            BLACK,
            CLOSE,
        )
    pipe(g, [point(x, z - 0.23, y), point(x, z + 0.23, y)], 0.137, INK, MID, 8, True)


def sculpture(g, i, piece, water):
    u, v, s, kind = piece
    rot = 0.62 * math.sin(i * 1.63) - 0.32
    co, si = math.cos(rot), math.sin(rot)

    def p(x, z, y):
        return u + s * (co * x - si * z), v + s * (si * x + co * z), water + s * y

    def paint(k):
        return ENAMEL[(k + i * 3) % len(ENAMEL)]

    def band(curve, width, count=8):
        for j in range(count):
            path = [p(*curve(t)) for t in np.linspace(j / count, (j + 1) / count, 4)]
            pipe(g, path, width * s, paint(j), MID, 8)

    def bulge(x, z, y, r, h, mat):
        a, b, c = p(x, z, y)
        lathe(
            g,
            a,
            b,
            [
                (c + h * s * math.sin(t), s * r * math.cos(t))
                for t in np.linspace(-1.54, 1.54, 7)
            ],
            mat,
            MID,
            10,
        )

    # Anchor and hollow steel tube supporting each arrangement.
    lathe(
        g,
        u,
        v,
        [(water - 0.08, 0.49 * s), (water + 0.16, 0.44 * s), (water + 0.28, 0.24 * s)],
        INK,
        FAR,
        8,
        True,
    )
    g.beam(p(0, 0, 0.2), p(0, 0, 1.21), 0.151, BLACK, FAR)
    if kind in ("wheel", "mobile", "orbit"):
        k = 9 + i % 4
        wheel(g, p, (0.0, 0.0, 1.24), 0.83, k)
        if kind == "wheel":
            wheel(g, p, (0.52, 0.25, 1.83), 0.54, 6)
            g.beam(p(-0.71, 0.03, 0.43), p(0.18, 0.04, 2.4), 0.15, BLACK)
            g.beam(p(0.18, 0.04, 2.37), p(1.43, 0.04, 2.02), 0.088, BLACK)
        elif kind == "mobile":
            g.beam(p(-1.51, -0.15, 1.68), p(1.57, 0.15, 1.15), 0.14, BLACK)
            for x in (-1.18, 0.92):
                height = 1.93 + 0.37 * math.cos(x * 3 + i)
                g.beam(
                    p(x, 0.08 * x, 1.42 - 0.17 * x), p(x, 0.08 * x, height), 0.06, BLACK
                )
                bulge(x, 0.08 * x, height, 0.3, 0.38, INK)
        else:
            band(
                lambda t: (
                    1.2 * math.sin(t * math.tau),
                    -0.23 * math.cos(t * math.tau),
                    1.25 + 0.84 * math.cos(t * math.tau),
                ),
                0.18,
            )
            bulge(0.39, 0.09, 2.25, 0.44, 0.47, paint(1))
    elif kind == "plume":
        bulge(0, 0, 0.95, 0.62, 0.57, paint(1))
        band(
            lambda t: (0.27 * math.sin(t * 5), 0.23 * math.sin(t * 8), 0.9 + 1.95 * t),
            0.24,
        )
        for j in range(7):
            a = math.tau * j / 7
            end = p(0.89 * math.cos(a) - 0.19, 0.25, 2.72 + 0.82 * math.sin(a))
            pipe(g, [p(-0.19, 0.24, 2.72), end], [0.14, 0.067], paint(j), MID, 7, True)
        bulge(-0.19, 0.24, 2.7, 0.44, 0.47, paint(4))
    elif kind == "wave":
        band(
            lambda t: (
                -1.42 + 2.84 * t,
                0.37 * math.cos(7 * t),
                1.2 + 0.63 * math.sin(9 * t),
            ),
            0.25,
        )
        for j in range(4):
            bulge(
                -0.81 + j * 0.58,
                -0.18,
                0.75 + 0.17 * math.sin(7 * j),
                0.375,
                0.37,
                paint(3 + j),
            )
    elif kind == "loop":
        band(
            lambda t: (
                1.11 * math.sin(t * math.tau),
                0.34 * math.sin(t * math.tau * 2),
                1.68 + 1.12 * math.cos(t * math.tau),
            ),
            0.247,
        )
        bulge(0, 0, 0.52, 0.52, 0.47, paint(6))
        if i == 12:
            wheel(g, p, (0, 0, 1.64), 0.64, 8)
    else:
        for j in range(5):
            angle = math.tau * j / 5
            cx, cy = math.cos(angle), math.sin(angle)
            band(
                lambda t, cx=cx, cy=cy: (
                    cx * t,
                    cy * t,
                    0.91 + 0.47 * math.sin(2.6 * t) + 0.64 * t,
                ),
                0.15,
                3,
            )
            bulge(cx, cy, 1.84, 0.27, 0.39, paint(j))
        bulge(0, 0, 1.2, 0.43, 0.65, paint(3))
    # A sampled ballistic arc. The V coordinate carries time from the
    # nozzle to the impact point through all sections of the bent mesh.
    x0, z0, y0 = p(0.0, -0.12, 1.08)
    x1, z1 = u + (-1.9 if u > 17 else 1.9), v + 0.68 * math.cos(i * 1.45)
    dy = 0.61 + 0.37 * math.sin(i * 1.2)
    ts = np.linspace(0, 1, 13)
    path = [
        (
            x0 + (x1 - x0) * t,
            z0 + (z1 - z0) * t,
            y0 * (1 - t) + (water - 0.011) * t + 4 * dy * t * (1 - t),
        )
        for t in ts
    ]
    pipe(g, path, 0.051 + 0.042 * ts**2, SPRAY, MID, 5)
    return x1, z1


def fountain(g, survey):
    basin = sh.transform(sh.from_wkt(survey["basin"]), merri.local)
    ground = survey["piazza"]["basin"][1]
    water = survey["piazza"]["basin"][0] + 0.095

    for a, b, lo, hi, mat in [
        (0, 0.52, ground - 0.1, water + 0.218, RIM),
        (0.52, 0.75, ground - 0.10, water - 0.044, METAL),
    ]:
        outer = basin.buffer(b, join_style="mitre")
        inner = basin.buffer(a, join_style="mitre")
        g.slab(outer.difference(inner), hi, mat)
        for shape in (outer, inner) if a == 0 else (outer,):
            for x, z in sides(list(shape.exterior.coords)[:-1]):
                g.wall(x, z, lo, hi, mat)
    # Bake the nearest landing point into the pool UVs. Waves on the
    # surface can follow all the jets with one distance query per pixel.
    ends = [sculpture(g, i, piece, water) for i, piece in enumerate(PIECES)]
    water_plane(g, basin, water, ends, POOL)


def water_plane(g, basin, water, ends, material):
    impacts = sh.MultiPoint(ends)
    cells = sh.voronoi_polygons(impacts, extend_to=basin)
    area = 0.0
    for cell in cells.geoms:
        (end,) = [e for e in ends if cell.contains(sh.Point(e))]
        part = cell.intersection(basin)
        area += part.area
        for tri in pieces(part):
            if sh.is_ccw(sh.LinearRing(tri)):
                tri.reverse()
            g.tri(*[(*p, water) for p in tri], material, uv=np.asarray(tri) - end)
    if abs(area - basin.area) > 1e-6:
        raise ValueError("Incomplete basin")


def panel(g, x, a, b, lo, hi, mat, reach=MID):
    # Viewed from the east, south is on the left.
    g.quad((x, b, hi), (x, a, hi), (x, a, lo), (x, b, lo), mat, reach)


def ircam(g, plots):
    # Music institute. Terracotta tower, glazed connector and four school
    # bays seen in the street image from the north side of the fountain.
    for name, height, mat in [
        ("ircam_tip", 32.66, BRICK),
        ("ircam_n", 25.26, WINDOW),
        ("ircam", 24.96, BRICK),
        ("west", 27.32, PAPER),
    ]:
        shape = sh.transform(sh.from_wkt(plots[name]), merri.local)
        g.solid(list(shape.exterior.coords)[:-1], 8.3, height, mat, FAR, ZINC)
    g.box(-10.56, -97.42, -4.73, -90.39, 9.23, 32.61, BRICK, FAR, ROOF)
    for v in [-97.31, -94.1, -90.74]:
        g.box(-4.78, v, -4.66, v + 0.14, 9.4, 32.88, DARK, MID)
    for y in np.arange(10.3, 32.51, 0.92):
        g.beam((-4.687, -97.28, y), (-4.687, -90.61, y), 0.031, DARK, CLOSE)
    g.box(-6.48, -90.32, -5.58, -82.56, 9.23, 25.15, WINDOW, FAR, STEEL)
    for v in np.linspace(-90.27, -82.61, 6):
        g.beam((-5.52, v, 9.36), (-5.52, v, 25.26), 0.072, DARK)
    for y in np.arange(10.0, 25.0, 1.53):
        g.beam((-5.51, -90.27, y), (-5.51, -82.61, y), 0.075, DARK)
    # Pitch over the old school. The 28 m ridge is above the photographed
    # brick wall, not above the contemporary glass extension.
    for x in (-16.71, -5.54):
        g.quad(
            (x, -82.51, 24.96),
            (x, -62.46, 24.96),
            (-11.1, -62.46, 28.22),
            (-11.1, -82.51, 28.22),
            (4, (135, 77, 52)),
        )
    for v in (-82.51, -62.46):
        g.tri((-16.71, v, 24.94), (-5.54, v, 24.94), (-11.1, v, 28.22), BRICK)
    # Part of the western lot is a courtyard. Only enclose the front 4.5 m.
    for i in range(4):
        a = -82.51 + 5.0 * i
        b = a + 5
        panel(g, -5.69, a, b, 9.36, 24.94, BRICK, FAR)
        panel(g, -5.62, a + 0.43, b - 0.43, 14.55, 24.36, (40, (183, 159, 137), 2), FAR)
        g.box(-5.79, a, -5.48, a + 0.42, 9.37, 25.06, PAPER, MID)
        for j in range(3):
            y = 14.75 + 3.16 * j
            g.box(-5.82, a + 0.39, -5.43, b - 0.25, y - 0.23, y, PAPER, MID)
            for v in np.linspace(a + 0.49, b - 0.34, 5):
                g.beam((-5.559, v, y), (-5.559, v, y + 2.62), 0.068, PAPER, CLOSE)
        panel(g, -5.55, a + 0.92, b - 0.82, 10.38, 13.43, WINDOW)
        for v in (a + 0.94, a + 2.07, a + 3.14, b - 0.82):
            g.beam((-5.46, v, 10.39), (-5.46, v, 13.55), 0.14, PAPER)
        for y in (10.35, 12.57, 13.47):
            g.beam((-5.45, a + 0.84, y), (-5.45, b - 0.77, y), 0.104, PAPER)
    for y in (9.94, 13.91, 14.31, 24.82):
        g.box(-6.03, -82.55, -5.25, -62.4, y, y + 0.175, PAPER, FAR)
    for v in [-81.66, -79.95, -78.24]:
        cowl(g, -3.86, v, 9.46, 0.75, 3.54, 0, FAR)
    for v in [-61.5, -59.58, -57.66, -55.74]:
        cowl(g, -4.11, v, 9.45, 0.876, 9.12, 0, FAR)
    cowl(g, -3.94, -40.68, 9.47, 0.65, 3.61, 0, FAR)
    # Stepped volume behind the mural walls, with its own slate cap.
    g.box(-15.53, -49.3, -8.51, -35.92, 27.24, 29.3, PAPER, FAR, ZINC)
    g.box(-13.96, -47.45, -11.2, -37.4, 29.26, 31.42, ZINC, FAR, ROOF)
    for i in range(4):
        v = -54.78 + 9.13 * i
        x = -5.97 - 0.368 * i
        g.box(x - 1.46, v, x, v + 8.99, 9.13, 27.58, (0, (198, 191, 173)), FAR, ZINC)
        for h in (13.58, 16.79, 19.92, 23.01):
            for j in (1, 4, 7):
                panel(g, x + 0.054, v + j - 0.53, v + j + 0.53, h, h + 2.13, SHUTTER)
                g.beam(
                    (x + 0.091, v + j, h),
                    (x + 0.091, v + j, h + 2.13),
                    0.089,
                    PAPER,
                    CLOSE,
                )
        g.box(
            x - 0.04,
            v + 0.26,
            x + 1.76,
            v + 8.68,
            12.49,
            12.66,
            (0, (109, 45, 36)),
            MID,
            STEEL,
            True,
        )
        panel(g, x + 0.075, v + 0.36, v + 8.61, 9.82, 12.39, WINDOW, MID)
    # Abstract painted panels on the two tall blind walls. These use no
    # photograph of the street artwork, lettering, advertising or faces.
    for x, v, tone in [(-5.46, -51.42, (44, 80, 101)), (-6.17, -40.1, (203, 195, 170))]:
        g.box(x - 0.84, v, x, v + 7.86, 9.13, 29.32, (0, tone), FAR, ZINC)
        for j in range(3):
            path = [
                (
                    x + 0.04,
                    v + 3.88 + math.cos(t) * (3.22 - 0.68 * j),
                    19.85 + math.sin(t * 2 + j * 0.64) * (7.25 - j),
                )
                for t in np.linspace(0.0, math.tau, 42)
            ]
            g.strips(
                path,
                0.145,
                (43, [(228, 206, 149), (66, 138, 143), (165, 61, 44)][j]),
                MID,
                0.051,
            )
