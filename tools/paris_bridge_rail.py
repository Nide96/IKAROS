"""Paris footbridges and railway bridges. Profiles in local metres."""

from itertools import pairwise

import numpy as np
from paris_bridge_levels import rouelle_path
from paris_bridge_mesh import (
    BASE,
    BED,
    BOTH,
    CAST,
    CLOUD,
    FACING,
    GREEN,
    TIN,
    WOOD,
    Bridge,
    cuts,
    offset,
    strip,
)
from paris_bridge_statues import anchor
from paris_halles_mesh import CLOSE, FAR, LIME, MID, STONE, WARM
from paris_industrial import lathe

BONE = (43, (215, 219, 210))
SLATE = (43, (97, 117, 127))
STEEL = (43, (116, 132, 142))
SLEEPER = (43, (90, 79, 67))
BALLAST = (43, (107, 102, 97))


def through(g, l, r, z, crown, foot, depth, panels, colour, kind):
    """Two articulated arches. Hangers follow the traverses. The diagonal
    webs stay on the ribs, leaving the space between the arches flyable."""
    center = (l + r) / 2
    radius = (r - l) / 2
    viaduct = kind == "austerlitz"
    rouelle = kind == "rouelle"
    half = 0.29 if viaduct else 0.224

    def top(x):
        t = ((x - center) / radius) ** 2
        return crown - (crown - foot) * (t + 0.096 * t * (t - 1))

    def mid(x):
        return top(x) - depth * 0.5

    def bottom(x):
        return top(x) - depth

    xs = np.linspace(l, r, panels + 1)
    for s in BOTH:
        v = s * z
        if viaduct or rouelle:
            for low in (top, bottom):
                strip(
                    g,
                    xs,
                    v - half,
                    v + half,
                    offset(low, -0.19),
                    offset(low, 0.08),
                    colour,
                )
            for i, (a, b) in enumerate(pairwise(xs)):
                m = (a + b) / 2
                for d in BOTH:
                    u = v + d * half * 0.73
                    g.beam((a, u, bottom(a)), (m, u, top(m) - 0.16), 0.177, colour, MID)
                    g.beam((m, u, top(m) - 0.16), (b, u, bottom(b)), 0.177, colour, MID)
                g.beam(
                    (a, v, bottom(a)),
                    (a, v, top(a)),
                    0.28,
                    colour,
                    FAR,
                    depth=half * 1.67,
                )
        else:
            strip(g, xs, v - half, v + half, bottom, top, colour)
            for f in (top, bottom):
                strip(
                    g,
                    xs,
                    v - half - 0.096,
                    v + half + 0.096,
                    offset(f, -0.069),
                    offset(f, 0.042),
                    colour,
                    MID,
                )
        for i, x in enumerate(xs[1:-1], 1):
            y = g.h(x) - 0.38
            if abs(mid(x) - y) < 0.12:
                continue
            g.beam(
                (x, v, y),
                (x, v, mid(x)),
                0.166 if viaduct else 0.134,
                colour,
                FAR,
                depth=0.194,
            )
            if viaduct:
                g.beam((x + 0.38, v, y), (x + 0.38, v, mid(x)), 0.087, STEEL, MID)
                for h in (y + 0.49, mid(x) - 0.42):
                    g.box(
                        x - 0.18, v - 0.23, x + 0.56, v + 0.23, h, h + 0.44, STEEL, MID
                    )
        for i, (a, b) in enumerate(pairwise(xs)):
            if (
                viaduct
                and i % 3 == 0
                or rouelle
                and i in (0, 1, panels - 1, panels - 2)
            ) and abs(mid(a) - g.h(a)) > 1.3:
                u, vx = (a, b) if a < center else (b, a)
                g.beam((u, v, mid(u)), (vx, v, g.h(vx) - 0.34), 0.15, STEEL, MID)
    for i, x in enumerate(xs):
        g.beam(
            (x, -z, g.h(x) - 0.47),
            (x, z, g.h(x) - 0.47),
            0.285,
            STEEL,
            FAR,
            depth=0.41,
            ends=True,
        )
        if i == 0:
            continue
        prev = xs[i - 1]
        if min(bottom(x) - g.h(x), bottom(prev) - g.h(prev)) > (
            5.08 if viaduct or rouelle else 3.62
        ):
            g.beam((x, -z, mid(x)), (x, z, mid(x)), 0.212, colour, FAR, depth=0.264)
            for s in BOTH:
                g.beam(
                    (prev, -s * z, mid(prev)), (x, s * z, mid(x)), 0.136, colour, MID
                )
        if i % 2:
            for s in BOTH:
                g.beam(
                    (prev, -s * z, g.h(prev) - 0.51),
                    (x, s * z, g.h(x) - 0.51),
                    0.112,
                    SLATE,
                    MID,
                )


def debilly():
    g = Bridge("debilly", (488, -694), (551, -571), 8)
    g.deck(CLOUD, 0, TIN, "cross", WOOD, 0.41)
    # The centre of the rib lies at station 60.1, not at the middle
    # of the ramps (69.1). Two separate bearings flank the waterway.
    a, b = 22.6, 97.6
    through(g, a, b, 4.62, 17.74, 2.77, 0.68, 24, BONE, "debilly")
    for x, d in ((a, -1), (b, 1)):
        for s in BOTH:
            v = s * 4.62
            lathe(
                g,
                x,
                v,
                [(-1, 1.08), (0.67, 1.02), (0.99, 0.88), (1.35, 0.86), (1.68, 0.78)],
                BED,
                FAR,
                10,
                True,
            )
            lathe(
                g,
                x,
                v,
                [(1.66, 0.77), (1.82, 0.82), (1.97, 0.64)],
                (43, (68, 111, 118)),
                FAR,
                10,
                True,
            )
            g.box(x - 0.47, v - 0.45, x + 0.47, v + 0.45, 1.91, 2.52, SLATE)

            def low(u, x=x):
                t = abs(u - x) / 22.5
                return 1.99 + 4.99 * (1 - (1 - t) ** 2)

            steps = np.linspace(min(x, x + d * 22.5), max(x, x + d * 22.5), 11)
            strip(g, steps, v - 0.24, v + 0.24, low, lambda u: low(u) + 0.54, BONE)
            for u in steps[1:-1]:
                g.beam((u, v, low(u) + 0.22), (u, v, g.h(u) - 0.42), 0.163, TIN, FAR)
                g.beam(
                    (u, 0, g.h(u) - 0.43),
                    (u, v, g.h(u) - 0.43),
                    0.21,
                    STEEL,
                    MID,
                    depth=0.31,
                )
            for u in (x, x + d * 22.5):
                g.beam((u, v, low(u) + 0.22), (u, v, g.h(u) - 0.29), 0.246, BONE, FAR)
        g.beam((x, -4.64, 1.73), (x, 4.64, 1.73), 0.48, TIN, MID, depth=0.28)
    for l, r in ((-2, 0.24), (120.05, 123.4)):
        g.backwall(l, r)
    return g


def senghor():
    # The upper deck flares towards the centre and the old city axis lies
    # 47 cm to one side. Fit the outer edges separately from the staircases.
    # Station, upper deck and half width from IGN cross sections.
    sections = [
        (-4, 6.43, 6.38),
        (-2, 6.59, 6.41),
        (0, 7.33, 6.49),
        (8, 7.86, 6.85),
        (16, 8.32, 7.04),
        (24, 8.74, 7.26),
        (32, 9.07, 7.48),
        (40, 9.29, 7.61),
        (52, 9.49, 7.77),
        (62, 9.53, 7.84),
        (72, 9.47, 7.77),
        (80, 9.34, 7.69),
        (88, 9.12, 7.58),
        (100, 8.64, 7.21),
        (108, 8.20, 6.99),
        (116, 7.71, 6.77),
        (128, 6.93, 6.29),
        (140, 6.23, 5.85),
        (145, 6.16, 5.74),
    ]
    g = Bridge(
        "senghor",
        (2586.421, -592.791),
        (2524.421, -467.791),
        15.68,
        [(x, y) for x, y, _ in sections],
    )
    widths = [w for _, _, w in sections]

    def rim(x):
        return float(np.interp(x, g.station, widths))

    a, b = 8.12, 114.12
    center = (a + b) * 0.5

    def lower(x):
        return 9.535 - 0.00246 * (x - center) ** 2

    def soffit(x):
        return lower(x) - 0.55 - 0.5 * ((x - center) / 53) ** 2

    # The jump in the centreline laser returns marks the lip of each
    # opening. The lower stairs continue underneath to the towpaths.
    first, last = 20.48, 101.74
    left, right = 55.8, 66.44
    g.seams.update([a, first, left, right, last, b])
    for s in BOTH:
        for i in [3.84, 4.65]:
            z = s * i
            xs = cuts(a, b, 1.65)
            strip(g, xs, z - 0.105, z + 0.105, soffit, lambda x: lower(x) - 0.03, STEEL)
            for curve in (soffit, lower):
                strip(
                    g,
                    xs,
                    z - 0.25,
                    z + 0.25,
                    offset(curve, -0.11),
                    offset(curve, -0.01),
                    TIN,
                    MID,
                )

        def edge(x, s=s):
            return s * rim(x)

        l, r = (2.15, edge) if s == 1 else (edge, -2.15)
        strip(g, g.xs(), l, r, lambda x: g.h(x) - 0.33, g.h, STEEL, cap=WOOD)
        g.edge(g.start, g.end, edge, 0.21, -0.37, 0.014, CLOUD)
        g.rails(g.start, g.end, offset(edge, -s * 0.58), TIN, 0.0)
        for t in (a, b):
            g.box(t - 1.06, s * 4.27 - 0.89, t + 1.06, s * 4.27 + 0.89, -1.0, 2.05, BED)
    for l, r in ((g.start, first), (left, right), (last, g.end)):
        strip(g, g.xs(l, r), -2.15, 2.15, lambda x: g.h(x) - 0.33, g.h, STEEL, cap=WOOD)
    for x in (first, last):
        # Return the guardrail around the void without blocking the
        # walkway underneath or fencing off the landings at either end.
        h = g.h(x)
        for y in (0.14, 0.79, 1.05):
            g.beam((x, -2.34, h + y), (x, 2.34, h + y), 0.08, TIN, MID)
        for z in np.linspace(-2.31, 2.31, 25):
            g.beam((x, z, h), (x, z, h + 1.05), 0.033, TIN, MID)

    def walk(x):
        return min(g.h(x), lower(x) + 0.06)

    for l, r in [(4.08, left), (right, 117.88)]:
        path = cuts(l, r, 1.1)
        strip(g, path, -2.15, 2.15, lambda x: walk(x) - 0.32, walk, TIN, cap=WOOD)
        for s in BOTH:
            g.rails(l, r, s * 2.03, TIN, 0.0, profile=walk)
            g.rails(max(l, first), min(r, last), s * 2.34, TIN, 0.0)
        for u, v in pairwise(cuts(l, r, 0.49)):
            h = max(walk(u), walk(v)) + 0.013
            g.box(
                u,
                -2.16,
                v,
                2.16,
                min(walk(u), walk(v)) - 0.055,
                h,
                (4, (149, 117, 87)),
                CLOSE,
            )
    for x in cuts(a, b, 2.92):
        h = lower(x) - 0.38
        g.beam((x, -4.76, h), (x, 4.76, h), 0.225, TIN, FAR, depth=0.31)
        for s in BOTH:
            for z in [2.28, rim(x) - 0.41]:
                g.beam(
                    (x, s * 4.28, h),
                    (x, s * z, g.h(x) - 0.24),
                    0.22,
                    TIN,
                    FAR,
                    depth=0.29,
                )
    return g


def track(g, l, r, spread, bed=0.23):
    """Timber sleepers with a continuous running surface under both wheelsets."""
    for x in cuts(l + 0.1, r - 0.1, 0.83):
        y = g.h(x)
        for s in BOTH:
            v = s * spread
            g.box(
                x - 0.126,
                v - 1.26,
                x + 0.126,
                v + 1.26,
                y - 0.014,
                y + bed - 0.123,
                SLEEPER,
                CLOSE,
            )
    for s in BOTH:
        for delta in (-0.7175, 0.7175):
            z = s * spread + delta
            g.edge(l, r, z, 0.139, 0.034, bed, CAST)
            g.edge(l, r, z, 0.201, bed - 0.071, bed - 0.003, TIN, MID)


def railway_approach(g, a, b, width, shade, supports):
    for sign in BOTH:
        g.edge(a, b, sign * width, 0.32, -1.34, -0.51, shade)
        g.edge(a, b, sign * width, 0.45, -1.4, -1.33, shade, MID)
    for x in supports:
        h = g.h(x) - 1.31
        for sign in BOTH:
            z = sign * width
            lathe(
                g,
                x,
                z,
                [(-0.95, 0.79), (h * 0.45, 0.67), (h - 0.98, 0.4), (h - 0.1, 0.77)],
                BED,
                FAR,
                8,
            )
            g.box(x - 0.94, z - 0.9, x + 0.94, z + 0.9, h - 0.21, h + 0.03, STONE)
            for d in BOTH:
                g.beam(
                    (x, z, h - 1.58),
                    (x + d * 2.7, z, h + 0.17),
                    0.36,
                    shade,
                    MID,
                    depth=0.34,
                )
        g.beam((x, -width, h), (x, width, h), 0.77, shade, FAR, depth=0.51)


def rouelle():
    path = rouelle_path()
    g = Bridge("rouelle", None, None, 10, alignment=path)
    g.deck(CAST, 0, STEEL, "cross", BALLAST)
    track(g, 0, g.length, 2.14)

    def station(x):
        return float(np.interp(x, path[:, 0], g.station))

    center = station(-572.5)
    a, b = center - 42.85, center + 42.85
    through(g, a, b, 5.08, 15.78, 4.41, 1.22, 20, CLOUD, "rouelle")
    # Three masonry bays on the right-bank approach and a portal on
    # the island. The rail deck keeps the existing surveyed curvature.
    g.backwall(0, 6)
    points = [6, station(-674), station(-650), a]
    for i, (l, r) in enumerate(pairwise(points)):
        stop = r - (4.8 if i == 2 else 1.65)
        start = l + (1.65 if i else 0)
        g.vault(start, stop, 2.33, "circle")
        if i != 2:
            g.pier(r, 3.3, 4.04)
    for x, s in [(a, -1), (b, 1)]:
        g.pier(x + s * 2.35, 4.7, 3.21, "point", 5.55)
        for sign in BOTH:
            z = sign * 5.31
            g.box(
                x - 2.36 + s * 2.35,
                z - 0.55,
                x + 2.36 + s * 2.35,
                z + 0.55,
                2.82,
                g.h(x) + 0.89,
                STONE,
            )
            g.box(
                x - 2.71 + s * 2.35,
                z - 0.71,
                x + 2.71 + s * 2.35,
                z + 0.71,
                g.h(x) + 0.83,
                g.h(x) + 1.15,
                LIME,
                MID,
            )
    g.vault(b + 4.7, station(-509) - 2.0, 3.47, drop=1.8)
    g.pier(station(-509), 4, 3.46, "point")
    # The small arm has two narrow piers. Keep the existing island
    # access and towpath clear at x = -495 and -420.
    for x in (-478, -438, -398, -365):
        g.pier(station(x), 3.05, 4.25, w=5.1)
    for l, r in [(-509, -478), (-478, -438), (-438, -398), (-398, -365)]:
        a, b = station(l) + 1.5, station(r) - 1.5
        g.iron(a, b, 2.15, GREEN, 5, "x", depth=0.46, panels=10)
    return g


def viaduct():
    from pathlib import Path

    raw = (Path(__file__).resolve().parents[1] / "src/paris_m5.inc").read_text()
    path = np.array(
        [
            [float(v) for v in line.strip(" {},").split(",")]
            for line in raw.splitlines()
            if line.lstrip().startswith("{")
        ]
    )
    # Rail heads in the common file. Stop before the existing station mesh.
    path[:, 1] -= 0.2295
    g = Bridge("viaduc", None, None, 8.5, alignment=path)
    g.end = g.station[-2]
    a, b = g.station[11:13]
    if abs(b - a - 140) > 0.15:
        raise ValueError("Metro span is no longer 140 metres")
    g.deck(STEEL, 0, SLATE, "cross", BALLAST)
    track(g, 0, g.end, 2.26, 0.2295)
    through(g, a, b, 4.54, 25.39, 5.12, 1.59, 32, STEEL, "austerlitz")
    for x, d in ((a, -1), (b, 1)):
        for s in BOTH:
            anchor(g, x, -d, s)
            z = s * 5.85
            # A stone shoe for each arch and a rising buttress clear of
            # the track. The towpath continues between the two bents.
            for reach, height, depth, finish in [
                (0, 0.81, 0.92, BASE),
                (0.81, 3.12, 0.64, WARM),
                (3.12, 3.79, 0.83, FACING),
                (3.79, 11.31, 0.45, STONE),
                (11.31, 11.99, 0.74, FACING),
                (11.99, 15.23, 0.25, STONE),
                (15.23, 15.81, 0.53, FACING),
            ]:
                u = x + 4.14 * d
                g.box(
                    u - 4.1 - depth,
                    z - 1.21 - depth,
                    u + 4.1 + depth,
                    z + 1.21 + depth,
                    reach if reach else -0.9,
                    height,
                    finish,
                )
            lathe(
                g,
                x + d * 4.14,
                z,
                [(15.79, 1.14), (16.47, 0.74), (17.38, 0.29)],
                WARM,
                MID,
                8,
                True,
            )
        g.beam(
            (x + d * 4.1, -5.51, 10.82),
            (x + d * 4.1, 5.51, 10.82),
            6.36,
            BED,
            FAR,
            depth=1.6,
        )
    g.backwall(0, 5.25)
    railway_approach(g, g.start, a, 3.48, SLATE, [g.station[j] for j in (3, 6, 9)])
    railway_approach(g, b, g.end, 3.48, SLATE, [g.station[j] for j in (16, 20, 24, 27)])
    return g
