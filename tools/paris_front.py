"""Pedestrian terraces over the Front de Seine and the two Expo roofs."""

from math import sin, cos, pi
import shapely as sh
from paris_halles_mesh import FAR, MID, STONE, WARM
from paris_grenelle import FRONTS, LEVELS
from paris_industrial import lathe, WHITE, STEEL
from paris_campus import perimeter, plans, TOWER
from paris_ordres import LEAD, SKY
from paris_paroisses import course
from paris_quais import band, glass_grid, PANEL, GIRDER, SOOT, CONCRETE

CORAL = (43, (176, 63, 46))
BRONZE = (43, (117, 99, 81))
DOVE = (43, (197, 203, 202))
MATT = (4, (150, 159, 165))
GRASS = (31, (103, 140, 68), 22)
LEAVES = (0, (87, 128, 63))
SLATS = (43, (78, 95, 96))


def volume(g, shape, b, t, wall, cap, under=False):
    g.slab(shape, t, cap)
    if under:
        g.slab(shape, b, CONCRETE, FAR, True)
    for a, c, f, w in perimeter(shape):
        g.wall(a, c, b, t, wall)


def highrise(g, shape, b, roof, top, outer, number, vent):
    """Use the original tower shader, plus distinct trim and rooftop equipment."""
    # Keep the existing identity of the block (especially the red Nikko
    # panels) and use the exact same bay spacing for glass and metalwork.
    style, pitch, n = FRONTS.get(f"BATIMENT{number:016d}", (0, 2.7, 16))
    outline = shape.simplify(0.35)
    g.slab(outline, roof, MATT)
    for a, c, f, w in perimeter(outline):
        bays = max(1, round(w / pitch))
        g.quad(
            f(0, b),
            f(w, b),
            f(w, roof),
            f(0, roof),
            (3, (177, 175, 169), style),
            FAR,
            ((0, 0), (bays, 0), (bays, n), (0, n)),
        )
        if w < 1.53:
            continue
        for j in range(n):
            y = b + (roof - b) * j / n
            band(g, f, 0, w, y, y + 0.256, outer, 0.114, MID)
            if j % 3 == 0:
                course(g, f, 0.03, w - 0.03, y + 0.127, 0.092, 0.225, outer, MID)
        for i in range(bays + 1):
            u = 0.084 + (w - 0.168) * i / bays
            width = 0.173 if outer == CORAL else 0.091
            # Keep slim mullions in the relief layer. The façade remains
            # one continuous collision surface at the edge of each panel.
            band(g, f, u - width, u + width, b + 0.16, roof - 0.073, outer, 0.193, MID)
            g.beam(f(u, b + 0.12, 0.166), f(u, roof - 0.092, 0.166), 0.136, outer, MID, 0.241)
        course(g, f, 0.051, w - 0.051, roof - 0.089, 0.226, 0.312, outer)
    # A few high returns come from small rooftop volumes. Keep the
    # adjacent landing area at the median level of the measured patch.
    if top - roof > 0.13:
        x, z = vent
        plant = outline.buffer(-1.01, join_style="mitre").intersection(
            sh.box(x - 1.42, z - 2.67, x + 1.42, z + 2.67)
        )
        volume(g, plant, roof - 0.092, top, SLATS, LEAD)


def beaugrenelle(g, h, site):
    p = plans(site)

    def take(n):
        return p["00001652" + str(n)]

    b = LEVELS["BATIMENT0000000000165276"][1]
    # The published polygon describes a podium shared by several
    # structures, including two open shafts below the higher blocks.
    plots = [take(i) for i in (49, 78, 79, 80, 89, 90)]
    podium = (
        sh.union_all([take(76), take(77), take(81), *plots])
        .buffer(0.18, join_style="mitre")
        .buffer(-0.18, join_style="mitre")
    )
    podium = podium.simplify(0.17)
    volume(g, podium, 2.1, b, CONCRETE, (10, (171, 162, 149), 6))
    for shape, tag, trim, key, vent in zip(
        plots,
        ("tower_e", "tower_w", "tower_s", "tower_n", "tower_r", "tower_a"),
        (DOVE, BRONZE, CORAL, SLATS, WARM, DOVE),
        (165249, 165278, 165279, 165280, 165289, 165290),
        (
            (75.28, -40.23),
            (-72.21, 56.64),
            (-39.1, 101.82),
            (-30.35, -33.67),
            (41.29, 14.58),
            (14.77, 71.73),
        ),
        strict=True,
    ):
        highrise(g, shape, b - 0.09, site["controls"][tag][1], h[tag], trim, key, vent)
    # First-storey galleries are lower than the roofs of the road-side
    # frontage. Keep the east-west walk naturally open between the rows.
    roofs = (
        sh.union_all([take(77), take(81), sh.box(-75.48, -69.42, 71.43, -6.34)])
        .intersection(podium)
        .difference(sh.union_all(plots).buffer(0.04))
        .simplify(0.17)
    )
    t = h["plinth"] - 0.61
    volume(g, roofs, b, t, STONE, MATT)
    for a, c, f, w in perimeter(roofs):
        if w < 2:
            continue
        glass_grid(
            g, f, 0.21, w - 0.21, b + 0.16, t - 1.42, max(1, round(w / 2.63)), 3, PANEL, DOVE
        )
        course(g, f, 0, w, t - 0.63, 0.84, 0.42, SLATS)
    for i in range(5):
        x = -9.2 + 14.43 * i
        for j in range(3):
            z = -60 + 17.25 * j
            if not sh.contains_xy(roofs, x, z):
                continue
            g.box(
                x - 5.73,
                z - 6.95,
                x + 5.73,
                z + 6.95,
                t - 0.22,
                t + 0.44,
                STONE,
                cap=(10, (118, 139, 92), 5),
            )
            for k in range(4):
                g.beam(
                    (x - 4.9, z - 5 + 3 * k, t + 0.58),
                    (x + 4.9, z - 5 + 3 * k, t + 0.58),
                    0.37,
                    LEAVES,
                    MID,
                )
    # The separate high chimney belongs to the district heating plant.
    # Its LiDAR signature is distinct from the top of the office towers.
    x, z, t = 36.08, -84.02, h["chimney"]
    lathe(
        g,
        x,
        z,
        [
            (b - 0.1, 4.78),
            (b + 4.64, 4.58),
            (t - 1.17, 4.14),
            (t, 4.15),
            (t, 3.54),
            (t - 2.37, 3.5),
        ],
        DOVE,
        FAR,
        40,
    )
    g.post((x, z), 3.49, t - 3.1, t - 2.34, SOOT, FAR, 32)
    for j in range(28):
        a = 2 * pi * j / 28
        g.beam(
            (x + 4.57 * cos(a), z + 4.57 * sin(a), b + 4.64),
            (x + 4.17 * cos(a), z + 4.17 * sin(a), t - 0.83),
            0.105,
            WHITE,
            FAR,
        )
    for j in range(7):
        y = b + 8.07 + j * 19.39
        r = 4.64 - j * 0.067
        lathe(g, x, z, [(y, r), (y + 0.128, r)], WHITE, MID, 32)
    for x, z in ((-49, 49), (-47, 75), (-31, 61), (-19, 61), (3, 104), (15, 103)):
        if not sh.contains_xy(podium, x, z):
            continue
        g.box(x - 2.57, z - 3.3, x + 2.57, z + 3.3, b, b + 0.45, WARM, cap=GRASS)
        for i in range(6):
            lathe(
                g,
                x + 1.48 * cos(i),
                z + 1.9 * sin(i),
                [(b + 0.28, 0.67), (b + 1.11, 1.22), (b + 1.48, 0.61)],
                LEAVES,
                MID,
                8,
                True,
            )


def expo(g, h, site):
    p = plans(site)
    east = p["2496154866"].simplify(0.37)
    west = p["0253237890"].simplify(0.29)
    y = h["street"]
    b = site["controls"]["court_center"][1]
    t = h["canopy_main"]
    # Preserve the sloping approaches on the perimeter. The exterior
    # faces extend below both the upper esplanade and the western road.
    for shape, top, level in ((west, h["canopy_west"], b), (east, t, y)):
        volume(g, shape, b - 2, top, MATT, LEAD)
        for a, c, f, w in perimeter(shape):
            if w < 1.65:
                continue
            n = max(1, round(w / 3.62))
            glass_grid(g, f, 0.06, w - 0.06, level + 0.35, level + 5.83, n, 3, PANEL, STEEL)
            for i in range(n):
                u = (i + 0.5) * w / n
                band(g, f, u - 0.19, u + 0.19, level, top, WHITE, 0.23, MID)
            course(g, f, 0, w, level + 6.08, 0.61, 1.08, WHITE)
            course(g, f, 0, w, top - 0.312, 0.621, 0.42, DOVE)
    # Segmented agricultural roof, 3 rows of circular skylights.
    for i, x in enumerate((-28.75, 1, 30.5)):
        for j in range(6):
            z = -56.2 + j * 28.17
            island = sh.box(x - 13.4, z - 12.14, x + 13.4, z + 12.14).intersection(
                east.buffer(-3.42)
            )
            if island.area < 31:
                continue
            material = GRASS if j < 3 else MATT
            volume(g, island, t - 0.03, t + 0.38, SLATS, material)
            if j < 3:
                for k in range(-4, 5):
                    a = z + k * 2.52
                    if sh.contains_xy(island, x - 11, a) and sh.contains_xy(island, x + 11, a):
                        g.beam(
                            (x - 11, a, t + 0.65), (x + 11, a, t + 0.65), 0.74, LEAVES, MID, 0.51
                        )
            if sh.contains_xy(island, x, z):
                lathe(
                    g, x, z, [(t + 0.32, 4.09), (t + 1.16, 4.09), (t + 1.22, 3.29)], DOVE, FAR, 16
                )
                g.post((x, z), 3.32, t + 1.01, t + 1.16, SKY, FAR, 16)
                for k in range(4):
                    a = pi * k / 4
                    g.beam(
                        (x - 3.4 * cos(a), z - 3.4 * sin(a), t + 1.21),
                        (x + 3.4 * cos(a), z + 3.4 * sin(a), t + 1.21),
                        0.12,
                        GIRDER,
                        MID,
                    )
    # Alternating folded front canopy, open below the saw-tooth edge.
    for i in range(13):
        x = -34.7 + i * 5.19
        z = -86.44 - 0.28 * x
        t0 = h["roof_entry"] - 2.46
        a, c = (x, z, t0), (x + 5.19, z - 1.4532, t0)
        q = (x + 1.23, z - 6.11, t0 + 2.45)
        u = (x + 2.66, z + 14.63, t - 0.26)
        g.tri(a, q, u, SKY)
        g.tri(q, c, u, WHITE)
        for r in (a, c, u):
            g.beam(r, q, 0.21, DOVE, FAR)
        g.beam((x, z + 1.34, y - 0.72), a, 0.31, WHITE, FAR)
    # Transverse glazed monitors over the lower hall.
    for j, z in enumerate((-121, -85, -49, -13, 23, 59)):
        z1 = z - 4.18
        z2 = z + 4.18
        x1, x2 = -161 + (j * 1.3), -75 + j * 0.73
        e = h["canopy_west"]
        high = e + 6.34
        for v in (z1, z2):
            col = SKY if v == z1 else MATT
            g.quad((x1, v, e), (x2, v, e), (x2, z, high), (x1, z, high), col)
            for k in range(20):
                u = x1 + (x2 - x1) * k / 19
                g.beam((u, v, e), (u, z, high), 0.165, WHITE, MID)
        for u in (x1, x2):
            g.tri((u, z1, e), (u, z2, e), (u, z, high), DOVE)
        g.beam((x1, z, high), (x2, z, high), 0.231, WHITE, FAR)
    # Keep grade-separated rail and road crossings on their existing paths.
    for u in (-153, -139, -125, -111, -97, -83):
        for j in range(5):
            z = -99 + j * 36
            if not sh.contains_xy(west, u, z):
                continue
            g.box(
                u - 5.67,
                z - 6.83,
                u + 5.67,
                z + 6.83,
                h["canopy_west"] + 0.05,
                h["canopy_west"] + 0.43,
                STEEL,
                cap=TOWER,
            )
