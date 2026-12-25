"""Astronomical observatory and the Jussieu university grid."""

from itertools import pairwise
from math import cos, sin, pi
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles_mesh import FAR, MID, WARM, LIME, STONE, plane
from paris_industrial import lathe, WHITE, STEEL
from paris_ordres import LEAD, SKY, RIB, PANE, drum, panel_door
from paris_paroisses import course, bays
from paris_quais import band, glass_grid, PANEL, GIRDER, CONCRETE, PAVE

TOWER = (34, (52, 83, 103), 5)
GLAZING = (34, (97, 128, 140), 4)
STEEL_BLUE = (43, (88, 103, 114))


def plans(site):
    frame = Frame(*site["frame"])
    return {
        key: sh.transform(sh.from_wkt(text), frame.local) for key, text in site["plots"].items()
    }


def perimeter(outline):
    """Orient every elevation toward the outside, including internal courts."""
    for poly in sh.get_parts(sh.orient_polygons(outline, exterior_cw=True)):
        if poly.geom_type != "Polygon":
            continue
        for line in (poly.exterior, *poly.interiors):
            for a, c in pairwise(line.coords):
                yield a, c, *plane(a, c)


def telescope(g, x, z, b, t, r):
    foot = t - r * 0.964
    lathe(
        g,
        x,
        z,
        [
            (b, r * 0.94),
            (foot - 0.31, r * 0.94),
            (foot - 0.29, r * 1.013),
            (foot + 0.01, r * 1.013),
        ],
        LIME,
        FAR,
        32,
    )
    drum(g, x, z, r, foot, t - foot, WHITE, 16, True)
    # Parallel tracks over the closed observation slit.
    for sign in (-1, 1):
        g.strips(
            [
                (
                    x + sign * 0.16 * r,
                    z + 0.989 * r * cos(a * pi / 24),
                    foot + 0.984 * r * sin(a * pi / 24),
                )
                for a in range(25)
            ],
            0.093,
            STEEL,
            MID,
        )


def observatoire(g, h, site):
    plans_by_id = plans(site)
    b = h["street"]
    for key, top in (
        ("0241913483", h["main"]),
        ("0241913481", h["west"]),
        ("0241913482", h["east"]),
    ):
        shape = plans_by_id[key]
        main = key == "0241913483"
        g.slab(shape, top - 0.84, LEAD)
        for a, c, f, w in perimeter(shape):
            g.wall(a, c, h["court_north"] - 1.42, top - 0.84, STONE if main else WARM)
            course(g, f, -0.02, w + 0.02, top - 0.95, 0.59, 0.45)
            course(g, f, -0.01, w + 0.01, top - 0.35, 0.73, 0.11, WARM)
            course(g, f, -0.04, w + 0.04, top, 0.16, 0.27)
            if w < 2.1:
                continue
            if main:
                n = max(1, round(w / 4.64))
                for y in (b + 1.12, b + 8.92, top - 2.37):
                    course(g, f, 0, w, y, 0.33, 0.29)
                bays(g, f, 0.26, w - 0.26, n, b + 9.91, top - 3.54, min(0.99, w * 0.19))
                for j in range(n):
                    u = 0.26 + (j + 0.5) * (w - 0.52) / n
                    if j == n // 2 and n >= 5 and abs(a[1] - c[1]) < 0.38:
                        panel_door(g, f, u, b - 0.18, b + 5.73, 1.52)
                    else:
                        glass_grid(g, f, u - 0.79, u + 0.79, b + 2.18, b + 6.85, 3, 4, PANE, RIB)
                    for x in (u - 1.25, u + 1.25):
                        g.beam(f(x, b + 1.26, 0.081), f(x, top - 2.4, 0.081), 0.23, LIME, MID, 0.19)
            else:
                glass_grid(
                    g,
                    f,
                    0.32,
                    w - 0.32,
                    top - 4.12,
                    top - 1.95,
                    max(2, round(w / 1.76)),
                    2,
                    PANE,
                    STONE,
                )
    # Eight-sided base and the large white eastern dome, small dome set
    # back on the north-west roof. The west octagon has an open terrace.
    telescope(g, 18.16, 9.33, h["main"] - 0.88, h["cupola"], 5.84)
    telescope(g, -11.63, -5.17, h["main"] - 0.85, h["dome"], 2.81)
    for x, z, label in ((-43.98, 9.1, "west"), (42.66, 10.33, "east")):
        telescope(g, x, z, h[label] - 0.83, h[label] + 3.4, 2.95)
    g.box(-0.11, -21.38, 0.11, 12.41, h["main"] - 0.836, h["main"] - 0.78, RIB, MID)
    for x in (-19, 21):
        g.post((x, 8.2 if x < 0 else 3.99), 0.058, h["main"] - 0.86, h["main"] + 3.72, RIB, MID)


def zamansky(g, outline, b, h):
    t = h["zamansky"]
    g.slab(outline, t - 0.7, GIRDER)
    for a, c, f, w in perimeter(outline.simplify(0.35)):
        g.wall(a, c, b - 0.46, t - 0.71, TOWER)
        if w < 3:
            continue
        glass_grid(g, f, 0.09, w - 0.09, b + 4.1, t - 1.31, 13, 23, TOWER, STEEL_BLUE)
        for i in range(14):
            x = 0.09 + (w - 0.18) * i / 13
            g.beam(f(x, b + 3.95, 0.28), f(x, t - 0.51, 0.28), 0.19, STEEL, FAR, 0.33)
        for i in range(23):
            y = b + 4.1 + (t - b - 5.41) * i / 23
            band(g, f, 0, w, y, y + 0.39, STEEL_BLUE, 0.24, FAR)
        for y in (b + 3.9, t - 1.55, t - 0.19):
            course(g, f, 0, w, y, 0.34, 0.61, STEEL)
        glass_grid(g, f, 0.31, w - 0.31, b, b + 3.81, 8, 2, PANEL, STEEL)
    g.box(-35.6, 123, -26.4, 133, t - 0.74, t - 0.03, STEEL_BLUE, cap=STEEL)


def jussieu(g, h, site):
    footprints = plans(site)
    b = site["controls"]["court_plaza"][1]
    zamansky(g, footprints.pop("0241932202"), b, h)
    footprints.pop("2496152869")
    # Keep the open patios. Unify touching BD TOPO surveys before
    # detailing the walls, so interior joints cannot leave twin faces.
    grid = (
        sh.union_all(list(footprints.values()))
        .buffer(0.4, join_style="mitre")
        .buffer(-0.4, join_style="mitre")
        .simplify(0.78)
    )
    bottom = b + 4.36
    eave = site["controls"]["roofside"][1]
    g.slab(grid, eave, LEAD)
    g.slab(grid, bottom, CONCRETE, FAR, True)
    for a, c, f, w in perimeter(grid):
        g.wall(a, c, bottom, eave, PANEL)
        if w < 1.53:
            continue
        glass_grid(
            g,
            f,
            0.11,
            w - 0.11,
            bottom + 0.12,
            eave - 0.07,
            max(1, round(w / 2.09)),
            1,
            GLAZING,
            STEEL_BLUE,
        )
        for i in range(6):
            y = bottom + (eave - bottom) * i / 5
            band(g, f, 0, w, y - 0.016, y + 0.82, STEEL, 0.33, FAR)
            course(g, f, 0.03, w - 0.03, y + 0.19, 0.165, 0.49, WHITE, MID)
        n = max(1, round(w / 7.87))
        for j in range(n):
            x = (j + 0.5) * w / n
            u, v, _ = f(x, 0, -0.96)
            g.post((u, v), 0.47, 1.95, bottom + 0.06, CONCRETE, FAR, 8)
            band(g, f, x - 0.062, x + 0.062, bottom + 0.24, eave, WHITE, 0.394, MID)
    # Regular stair cores emerge above the gril. Intermediate spans
    # between these cores are physically open to a pilot on the plaza.
    for i, x in enumerate((-157.4, -94.5, -31.19, 32.13, 95.46, 158.28)):
        for j, z in enumerate((-24.72, 25.97, 76.94, 127.6, 178.97)):
            if (i, j) in ((2, 3), (2, 4), (4, 0), (5, 0), (5, 1), (5, 2)):
                continue
            if not sh.contains_xy(grid, x, z):
                continue
            t = h["roof"] - 0.17 * ((i + j) % 3)
            lathe(
                g,
                x,
                z,
                [(2, 5.23), (bottom - 0.6, 5.23), (bottom, 6.81), (eave, 6.81), (t, 6.37)],
                CONCRETE,
                FAR,
                16,
                True,
            )
            for y in (b + 1.22, eave + 0.13, t - 0.45):
                lathe(
                    g,
                    x,
                    z,
                    [(y, 6.89 if y > eave else 5.34), (y + 0.41, 6.89 if y > eave else 5.34)],
                    STEEL_BLUE,
                    MID,
                    16,
                )
    g.box(-90, 80, 28, 173, 2.01, b - 0.09, CONCRETE, cap=PAVE)
    drum(g, 0, 0, 9.43, h["hall"] - 4.68, 4.68, SKY, 16)
    lathe(g, 0, 0, [(3, 9.35), (h["hall"] - 4.65, 9.35)], STEEL_BLUE, FAR, 32)
    for x, z, dx, dz, base in (
        (-125, 102, 23, 16, eave),
        (-125, 154, 23, 17, eave),
        (63, 102, 22, 16, b),
    ):
        g.box(x - dx, z - dz, x + dx, z + dz, base - 0.5, base + 0.24, GIRDER, cap=SKY)
        for j in range(-4, 5):
            g.beam(
                (x - dx, z + j * dz / 4, base + 0.31),
                (x + dx, z + j * dz / 4, base + 0.31),
                0.16,
                STEEL,
                MID,
            )
        for j in range(-6, 7):
            g.beam(
                (x + j * dx / 6, z - dz, base + 0.31),
                (x + j * dx / 6, z + dz, base + 0.31),
                0.15,
                STEEL,
                MID,
            )
