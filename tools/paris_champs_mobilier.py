"""Details along the two promenades and around the six branching fountains."""
from itertools import pairwise
from math import ceil, cos, sin, tau

import numpy as np
import shapely as sh
from paris_champs_plan import world
from paris_fontaines import POOL, VERTICAL, rim
from paris_halles_mesh import FAR, MID, CLOSE, TRIM, LIME, STONE, BALUSTRADE, circle
from paris_industrial import Industrial, STEEL, DARK, BLACK, CLEAR, disc, lathe, pipe
from paris_stravinsky import water_plane

GILT = (44, (199, 157, 85))
PALE = (44, (216, 224, 218))
CAST = (43, (37, 53, 56))
BRASS = (43, (163, 126, 67))
SLAB = (21, (154, 146, 132))
EMERALD = (43, (43, 82, 67))
WINE = (43, (100, 39, 39))
BEIGE = (0, (220, 198, 164))
TREAD = (21, (119, 116, 111))
NOSING = (43, (224, 212, 188))
DUSK = (0, (33, 36, 34))


def fountain(g, floor, basin, phase):
    s, t, radius = basin
    circle64 = circle((s, t), radius, 64)
    boundary = sh.Polygon(circle64)
    heights = [floor(x, z) for x, z in circle64]
    base = max(heights) + .01
    water = base + .104
    inside = rim(g, boundary, .328, min(heights) - .21, water + .119, LIME, .055)
    # Bronze centre, three asymmetrical crystal hangers and three
    # descending jets. Reference poses at different angles, fixed to
    # the collision mesh. Water and impact ripples animate independently.
    lathe(g, s, t, [(water - .22, .39), (water + .12, .39), (water + .26, .197),
                    (base + 12.64, .104), (base + 13., .086)], GILT, FAR, 16, True)
    strikes = []
    for j in range(3):
        a = phase + j * tau / 3.
        ca, sa = cos(a), sin(a)

        def at(r, h):
            return np.array([s + ca * r, t + sa * r, base + h])

        reach = (3.17, 3.01, 2.92)[j]
        shoulder = (7.21, 8.38, 6.61)[j]
        spout = (2.12, 1.65, 2.53)[j]
        path = [at(.06, 12.94), at(.217, 12.825), at(reach - .058, shoulder + .19),
                at(reach, shoulder), at(reach, spout)]
        pipe(g, path, .071, PALE, FAR, 8)
        for h in (shoulder, spout + 1.21):
            pipe(g, [at(.091, h), at(reach, h)], .034, GILT, MID, 6)
        for a1, a2 in [(path[1], path[2]), (path[3], path[4])]:
            line = a2 - a1
            direction = line / np.linalg.norm(line)
            # Faceted ferrules are local trim. No overlapping cylinders
            # along the whole arm and no transmission layer at distance.
            for p in np.linspace(a1, a2, round(np.linalg.norm(line) / .226)):
                pipe(g, [p - .009 * direction, p + .009 * direction], .077, BRASS, TRIM, 5)
        pipe(g, [at(reach, spout - .065), at(reach, spout + .162)], .084, GILT, CLOSE, 7)
        x, z, _ = at(reach, 0)
        strikes.append((x, z))
        lathe(g, x, z, [(base + spout, .049), (base + .9, .063), (water + .073, .082),
                        (water - .032, .195)], VERTICAL, MID, 10)
    water_plane(g, inside, water, strikes, POOL)


def entrance(g, floor, stair):
    a, b, t, r = stair
    direction = np.sign(b - a)
    length = abs(b - a)
    h = floor(a - .015 * direction, t)
    # Keep the risers above the common sloping substrate. Heights at the
    # two open ends follow the crown of the street, not a city-wide datum.
    count = int(ceil(length / .32))
    depth = min(3., length * .485)
    for k in range(count):
        x1 = a + k * (b - a) / count
        x2 = a + (k + 1) * (b - a) / count
        y = h - depth * k / count
        if k:
            g.wall((x1, t - r + .112), (x1, t + r - .112), y, y + depth / count, SLAB, FAR)
        g.quad((x1, t - r + .112, y), (x1, t + r - .112, y),
               (x2, t + r - .112, y), (x2, t - r + .112, y), TREAD)
        g.beam((x2, t - r + .112, y), (x2, t + r - .112, y), .035, NOSING, CLOSE)
    for k in (-1, 1):
        z = t + k * r
        x0, x1 = sorted([a, b])
        # Stone side wall and dark folded lip frame the stair cut.
        g.box(x0, z - .143, x1, z + .143, h - depth - .16, h + .205, SLAB, FAR, LIME)
        g.beam((a, z - k * .192, h + .97), (b, z - k * .192, h + .94 - depth),
               .061, BRASS, MID, ends=True)
        for y in (.321, .87, 1.10):
            g.beam((a, z, h + y), (b, z, h + y), .063, CAST, FAR)
        for x in np.linspace(a, b, 5):
            g.post((x, z), .076, h + .202, h + 1.24, CAST, FAR, 7)
            g.post((x, z), .082, h + 1.16, h + 1.202, GILT, CLOSE, 7)
        for x in np.linspace(a, b, round(length * 6))[1:-1]:
            g.beam((x, z, h + .31), (x, z, h + 1.09), .022, CAST, TRIM)
    g.box(b - .18, t - r - .14, b + .18, t + r + .14, h - depth - .19, h + .215, DUSK, FAR, SLAB)
    for y in (.37, .98, 1.1):
        g.beam((b, t - r, h + y), (b, t + r, h + y), .061, CAST, MID)
    for z in np.linspace(t - r, t + r, round(r * 11))[1:-1]:
        g.beam((b, z, h + .34), (b, z, h + 1.07), .025, CAST, TRIM)
    # Round yellow metro marker with a stroked M. No imported artwork.
    z = t - np.sign(t) * r
    centre = np.array([a, z, h + 3.25])
    g.post((a, z), .074, h + .18, h + 2.98, CAST, FAR)
    pipe(g, [centre - [.067, 0, 0], centre + [.067, 0, 0]], .436, EMERALD, FAR, 18, True)
    for k in (-1, 1):
        face = centre + [k * .069, 0, 0]
        disc(g, face, (k, 0, 0), .394, (43, (249, 203, 54)), MID, 24)
        points = [(-.184, -.208), (-.184, .194), (0, -.048), (.184, .194), (.184, -.208)]
        g.strips([(a + k * .091, z + off, h + 3.25 + up) for off, up in points], .058, CAST, CLOSE)


def counters(rows):
    # A single physical terrace can have several authorisations. Merge
    # adjoining limits first, then fit independent roof modules to the slope.
    for side in (-1, 1):
        spans = []
        for s, t, length, width in rows:
            if side * t < 0:
                continue
            start, end = s - length * .5, s + length * .5
            if spans and start < spans[-1][1] + .6:
                spans[-1][1] = max(spans[-1][1], end)
            else:
                spans.append([start, end])
        for a, b in spans:
            yield a + .46, b - .46, side * 20.48


def canopy(g, floor, span, tables):
    a, b, t = span
    n = max(1, ceil((b - a) / 5.84))
    line = np.linspace(a, b, n + 1)
    cover = (0, (51, 84, 70))
    lining = (0, (181, 174, 143))
    edging = (0, (226, 205, 166))
    for k, s in enumerate(line):
        h = floor(s, t)
        for side in (-1, 1):
            z = t + side * 2.26
            g.box(s - .044, z - .048, s + .044, z + .048, h - .18, h + 2.61, CAST, FAR)
            g.post((s, z), .093, h + .045, h + .215, BRASS, CLOSE)
            g.beam((s, z, h + 2.53), (s, t, h + 2.91), .075, CAST, MID)
            if k in (0, n):
                # Waist-high windshields. Leave the central aisle open.
                end = t + side * .74
                g.wall((s, z), (s, end), h + .185, h + 1.20, CLEAR, MID)
                g.beam((s, z, h + 1.21), (s, end, h + 1.21), .044, BRASS, MID)
                g.beam((s, end, h + .02), (s, end, h + 1.21), .044, CAST, MID)
    for k, (left, right) in enumerate(pairwise(line)):
        h0 = floor(left, t)
        h1 = floor(right, t)
        for side in (-1, 1):
            z = t + side * 2.405
            # Pitched canvas, bronze ribs, cream valance and glazed ends.
            outline = [(left, t, h0 + 2.985), (left, z, h0 + 2.61),
                       (right, z, h1 + 2.61), (right, t, h1 + 2.985)]
            g.quad(*outline[::side], cover)
            g.quad(*[(x, y, h - .031) for x, y, h in outline[::-side]], lining)
            g.quad((left, z, h0 + 2.41), (right, z, h1 + 2.41), (right, z, h1 + 2.61),
                   (left, z, h0 + 2.61), edging)
            for x, h in [(left, h0), (right, h1)]:
                if x in (a, b):
                    g.tri((x, t, h + 2.985), (x, z, h + 2.61), (x, t, h + 2.61), cover)
            z = t + side * 2.26
            g.beam((left, z, h0 + 1.17), (right, z, h1 + 1.17), .058, BRASS, MID)
            g.beam((left, z, h0 + .156), (right, z, h1 + .156), .097, CAST, MID)
            g.quad((left, z, h0 + .16), (right, z, h1 + .16), (right, z, h1 + 1.15),
                   (left, z, h0 + 1.15), CLEAR, MID)
            g.beam((left, z, h0 + 2.385), (right, z, h1 + 2.385), .054, BRASS, CLOSE)
            # Alternate the occupied side, with a second row in longer bays.
            if side == 1 - (k % 2) * 2 or right - left > 4.65:
                s, z = (left + right) * .5, t + side * 1.236
                slope = (floor(s + .78, z) - floor(s - .78, z)) / 1.56
                tables.append((s, z, floor(s, z), slope))
        g.beam((left, t, h0 + 2.987), (right, t, h1 + 2.987), .051, CAST, CLOSE)
        for side in (-1, 1):
            s = (left + right) * .5
            h = (h0 + h1) * .5
            z = t + side * 1.236
            g.post((s, z), .018, h + 2.44, h + 2.789, CAST, TRIM, 5)
            lathe(g, s, z, [(h + 2.45, .186), (h + 2.561, .071)], BRASS, CLOSE, 10)
            g.post((s, z), .067, h + 2.406, h + 2.493, BEIGE, TRIM, 7)


def arcades(patch, plan, floor, output):
    tables = []
    zones = list(counters(plan.data["terraces"]))
    for a, b, t in zones:
        if plan.road.intersects(sh.box(a, t - 2.26, b, t + 2.26)):
            raise ValueError(f"Terrace above a side street at {a}, {t}")
        g = Industrial(world)
        canopy(g, floor, (a, b, t), tables)
        patch.add(g)
    # Share the surveyed positions with the animated café and its collision
    # tests. A small contiguous span query replaces a scan of all tables.
    with output.open("w") as f:
        print("// Generated by paris_champs.py. See docs/v77. Sorted along the avenue.", file=f)
        print("// clang-format off\ninline constexpr Table champsTables[]{", file=f)
        for i, (s, t, h, slope) in enumerate(sorted(tables)):
            x, z = world((s, t))
            print(f"    {{{{{x:.5f}f, {h:.5f}f, {z:.5f}f}}, champs::axis, "
                  f"{60131 + 137 * i}, false, {slope:.6f}f}},", file=f)
        print("};\n// clang-format on", file=f)
    print(f"{len(zones)} terraces, {len(tables)} tables")
