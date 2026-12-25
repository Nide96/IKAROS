"""Grands Guichets, between the Pont du Carrousel and the Place du Carrousel.

Local metres in the Louvre frame, elevation above the Seine. IGN LiDAR HD
sections constrain the roofs, cornices and lanterns. OpenStreetMap centre
lines and photographs constrain the lower bays. Arch profiles and carvings
are interpretations, not a reconstruction of individual stones from LiDAR.
Reference photographs on Commons, used for visual comparison only:
  Guichets du Louvre, Paris 25 June 2011.jpg
  South facade of the Grands Guichets, Louvre Museum, Paris 9 December 2014.jpg
  Paris 75001 Place du Carrousel 20060829 Guichets du Louvre.jpg
"""

from itertools import pairwise
from math import cos, pi, sin, sqrt

from paris_halles_mesh import (
    CLOSE,
    FAR,
    GOLD,
    IRON,
    LIME,
    MID,
    SHADE,
    SLATE,
    STONE,
    TRIM,
    ZINC,
    circle,
    rectangle,
)
from paris_industrial import Industrial, disc, lathe, loft, pipe
from paris_statues import PATINA, robed

ROAD = (-148.55, -137.95, -127.70)
FOOT = (-161.60, -114.40)
AXIS, CENTRE = ROAD[1], 135.20
GALLERY = (127.65, 142.76)
PAVILION = (125.82, 144.90)
RADIUS, SPRING = 3.82, 11.95
BASE, LEDGE = 6.50, 18.10
PIER = 5.25  # Half width of a lantern pavilion.
WALL = (21, (218, 204, 179))
EDGE = (21, (236, 220, 193))
CARVED = (21, (202, 183, 153))
VAULT = (21, (158, 144, 123))
GLASS = (19, (61, 76, 84))
COPPER = (44, (63, 96, 90))


def _panel(g, x, t, w, lo, hi, mat, reach=MID):
    g.wall((x - w / 2, t), (x + w / 2, t), lo, hi, mat, reach)


def _trim(g, x, t, w, depth, lo, hi, mat, reach=MID):
    """Project a band from the appropriate face, with a visible underside."""
    end = t + (depth if t > CENTRE else -depth)
    g.box(
        x - w / 2, min(t, end), x + w / 2, max(t, end), lo, hi, mat, reach, bottom=True
    )


def _arc(x, t, h, r, count):
    return [
        (x - r * cos(pi * k / count), t, h + r * sin(pi * k / count))
        for k in range(count + 1)
    ]


def _passages(g, openings, radius, spring, faces):
    """Solid abutments and barrel vaults with genuine transverse openings.

    The two internal piers stop at a cross barrel. Sample both intrados at
    the same heights up to their common arris. Thus even the permanent
    collision mesh has neither a partition nor an invisible lintel inside.
    Pavement, islands and kerbs are supplied with the street.
    """
    back, front = faces
    left, right = (
        (FOOT[0] + PIER, FOOT[1] - PIER)
        if len(openings) > 1
        else (openings[0] - PIER, openings[0] + PIER)
    )
    for a, b in ((left, openings[0] - radius), (openings[-1] + radius, right)):
        g.box(a, back, b, front, BASE, LEDGE, WALL)
    # First six segments per quadrant meet the transverse vault. Two
    # more carry the full-width crown across the passage.
    cross = 3.55
    rise = radius * sin(6 * pi / 16)
    arris = []
    for k in range(9):
        w = radius * cos(pi * k / 16)
        dy = radius * sin(pi * k / 16)
        v = cross * sqrt(max(0, 1 - (dy / rise) ** 2))
        arris.append((w, spring + dy, v))
    for a, b in pairwise(openings):
        x0, x1 = a + radius, b - radius
        for lo, hi in ((back, CENTRE - cross), (CENTRE + cross, front)):
            g.box(x0, lo, x1, hi, BASE, spring, WALL)
        for t in faces:
            g.wall((x0, t), (x1, t), spring, LEDGE, WALL)
        for side in (-1, 1):
            rings = [
                [(a + w, CENTRE + side * v, h), (b - w, CENTRE + side * v, h)]
                for w, h, v in arris[:7]
            ]
            loft(g, rings, VAULT, FAR, closed=False)
    for i, x in enumerate(openings):
        for side, cut in ((-1, i > 0), (1, i + 1 < len(openings))):
            # Continue the moulding around each return but leave the
            # transverse barrel clear. All stones stay on the pier.
            u = x + side * radius
            bays = (
                ((back, CENTRE - cross), (CENTRE + cross, front))
                if cut
                else ((back, front),)
            )
            for z0, z1 in bays:
                for h, material in ((7.70, STONE), (spring - 0.26, LIME)):
                    g.beam((u, z0, h), (u, z1, h), 0.18, material, MID, depth=0.25)
                for k in range(1, int((spring - BASE) / 0.72)):
                    h = BASE + 0.72 * k
                    g.wall(
                        (u - side * 0.025, z0),
                        (u - side * 0.025, z1),
                        h,
                        h + 0.042,
                        SHADE,
                        CLOSE,
                    )
            for t, sign in ((back, -1), (front, 1)):
                profile = [(x + side * w, t, h) for w, h, _ in arris]
                for a, b in pairwise(profile):
                    g.quad(a, b, (*b[:2], LEDGE), (*a[:2], LEDGE), WALL)
                rings = [
                    [p, (p[0], CENTRE + sign * (v if cut else 0), p[2])]
                    for p, (_, _, v) in zip(profile, arris)
                ]
                loft(g, rings, VAULT, FAR, closed=False)
        _arch_trim(g, x, radius, spring, faces)


def _arch_trim(g, x, r, spring, faces):
    """Radiating voussoirs, keystone, imposts and two inset barrel ribs."""
    big = r > 3
    band = 0.73 if big else 0.46
    for t, s in zip(faces, (-1, 1)):
        lip = t + s * 0.20
        inner, outer = _arc(x, lip, spring, r, 16), _arc(x, lip, spring, r + band, 16)
        for k, (a, b) in enumerate(pairwise(inner)):
            g.quad(a, b, outer[k + 1], outer[k], EDGE if k % 2 else LIME, MID)
        for radius, pts in ((r, inner), (r + band, outer)):
            loft(g, [pts, _arc(x, t, spring, radius, 16)], CARVED, MID, closed=False)
        pipe(g, _arc(x, lip, spring, r + band, 16), 0.095, EDGE, CLOSE, 5)
        # Keystone wider at the head, projecting clear of the arch moulding.
        apex = spring + r
        rings = [
            [(*p, h) for p in rectangle(x - w, lip - d, x + w, lip + d)]
            for w, h, d in ((0.25, apex - 0.02, 0.22), (0.50, apex + band + 0.30, 0.34))
        ]
        loft(g, rings, EDGE, MID, cap=True)
        for side in (-1, 1):
            p = x + side * (r + band / 2)
            _trim(g, p, t, band, 0.20, BASE, spring, LIME)
            _trim(g, p, t, band + 0.12, 0.34, spring - 0.34, spring, EDGE)
            for k in range(1, int((spring - BASE) / 0.72)):
                h = BASE + 0.72 * k
                _panel(g, p, lip + s * 0.023, band, h, h + 0.04, SHADE, CLOSE)
        rib = t - s * 1.45
        loft(
            g,
            [
                _arc(x, rib + k, spring, r + d, 16)
                for k, d in (
                    (-0.29, 0.025),
                    (-0.22, -0.085),
                    (0.22, -0.085),
                    (0.29, 0.025),
                )
            ],
            STONE,
            CLOSE,
            closed=False,
        )


def _pediment(g, x, t, w, h, rise):
    """A tympanum set between two moulded rakes."""
    sign = 1 if t > CENTRE else -1
    a, b = x - w / 2, x + w / 2
    rings = [[(a, z, h), (b, z, h), (x, z, h + rise)] for z in (t, t + sign * 0.26)]
    loft(g, rings, CARVED, MID, cap=True)
    for u in (a, b):
        g.beam(
            (u, t + sign * 0.32, h),
            (x, t + sign * 0.32, h + rise),
            0.30,
            EDGE,
            MID,
            depth=0.16,
        )
    _trim(g, x, t, w + 0.16, 0.44, h - 0.17, h, EDGE)
    disc(
        g,
        (x, t + sign * 0.28, h + rise * 0.37),
        (0, sign, 0),
        rise * 0.20,
        STONE,
        CLOSE,
        10,
    )


def _window(g, x, t, w, low, high, arched=False):
    """Glazing in the permanent mesh, stone reveals at intermediate range."""
    sign = 1 if t > CENTRE else -1
    pane, bar = t + sign * 0.065, t + sign * 0.11
    top = high - w / 2 if arched else high
    _panel(g, x, pane, w, low, top, GLASS, FAR)
    _trim(g, x, t, w + 0.78, 0.32, low - 0.22, low, EDGE)
    for side in (-1, 1):
        _trim(g, x + side * (w / 2 + 0.12), t, 0.24, 0.25, low, top, LIME)
    _panel(g, x, bar, 0.105, low, high, STONE, MID)
    rows = 3 if high - low > 4 else 2
    for j in range(1, rows):
        h = low + (top - low) * j / rows
        _panel(g, x, bar + sign * 0.025, w, h, h + 0.095, STONE, MID)
    if arched:
        centre = (x, pane, top)
        for a, b in pairwise(_arc(x, pane, top, w / 2, 10)):
            g.tri(a, b, centre, GLASS)
        loft(
            g,
            [_arc(x, t + sign * 0.25, top, r, 10) for r in (w / 2, w / 2 + 0.27)],
            LIME,
            MID,
            closed=False,
        )
        _panel(g, x, bar + sign * 0.025, w, top, top + 0.12, STONE, MID)
        _trim(g, x, t, 0.41, 0.33, high, high + 0.43, EDGE, CLOSE)
    else:
        _trim(g, x, t, w + 0.64, 0.34, high, high + 0.24, EDGE)


def _balcony(g, left, right, t):
    """Continuous balcony with wrought iron pickets and stone brackets."""
    side = 1 if t > CENTRE else -1
    mid, w = (left + right) / 2, right - left
    edge = t + side * 0.84
    _trim(g, mid, t, w, 0.52, 17.46, 17.84, CARVED, FAR)
    _trim(g, mid, t, w, 0.96, 17.84, 18.20, EDGE, FAR)
    for h in (18.35, 19.19):
        g.beam((left, edge, h), (right, edge, h), 0.095, IRON)
    count = round(w / 0.28)
    for k in range(count):
        x = left + (k + 0.5) * w / count
        if k % 5 == 2:
            _trim(g, x, t, 0.36, 0.67, 17.12, 17.78, LIME, CLOSE)
            g.beam((x, edge, 18.18), (x, edge, 19.22), 0.085, IRON)
        else:
            _panel(g, x, edge, 0.052, 18.20, 19.19, IRON, CLOSE)


def _wing(g, lo, hi, count):
    """Short runs of the Grande Galerie up to the retained resident mesh."""
    width, mid = hi - lo, (lo + hi) / 2
    back, front = GALLERY
    g.box(lo, back, hi, front, BASE, 33.65, WALL, cap=ZINC)
    # Continuous convex slate roof, with a slight roll at the ridge.
    profile = (
        (back, 33.64),
        (128.48, 35.67),
        (130.85, 37.37),
        (133.42, 38.05),
        (136.70, 38.09),
        (139.62, 37.52),
        (141.91, 35.81),
        (front, 33.64),
    )
    rings = [[(x, t, h) for t, h in profile] for x in (lo, hi)]
    loft(g, rings, SLATE, FAR, closed=False)
    for outline in rings:
        for j in range(1, len(outline) - 1):
            g.tri(outline[0], outline[j], outline[j + 1], SLATE)
    for t, side in zip(GALLERY, (-1, 1)):
        for y, h, mat in (
            (7.7, 0.26, CARVED),
            (17.82, 0.46, EDGE),
            (25.28, 0.33, CARVED),
            (31.08, 0.50, EDGE),
            (33.35, 0.38, LIME),
        ):
            _trim(g, mid, t, width, 0.4, y, y + h, mat)
        for k in range(count):
            x = lo + width * (k + 0.5) / count
            _window(g, x, t, 2.45, 8.35, 16.25, arched=True)
            _window(g, x, t, 2.23, 18.91, 24.00)
            _window(g, x, t, 1.90, 26.46, 29.81)
            _pediment(g, x, t, 3.64, 24.53, 0.75)
            for sign in (-1, 1):
                u = x + sign * (width / count / 2 - 0.42)
                _trim(g, u, t, 0.58, 0.21, 7.82, 17.82, STONE)
                _trim(g, u, t, 0.58, 0.24, 18.28, 30.82, LIME)
                _trim(g, u, t, 0.75, 0.35, 30.70, 31.08, EDGE, CLOSE)
            _panel(g, x, t + side * 0.09, 3.12, 31.97, 32.92, CARVED)
            _panel(g, x, t + side * 0.12, 2.84, 32.12, 32.77, WALL, CLOSE)
            # Narrow zinc standing seams on either slope.
            for a, b in pairwise(profile[:4] if side < 0 else profile[4:]):
                g.beam(
                    (x, a[0], a[1] + 0.03), (x, b[0], b[1] + 0.03), 0.074, ZINC, CLOSE
                )


def _lantern(g, x):
    """Octagonal gallery under the cupola, open between the columns."""
    z = CENTRE
    lathe(
        g,
        x,
        z,
        [(39.85, 2.05), (40.21, 1.88), (40.72, 1.42), (41.02, 1.59)],
        ZINC,
        FAR,
        12,
        cap=True,
    )
    for u, t in circle((x, z), 1.22, 8, pi / 8):
        g.post((u, t), 0.175, 41.02, 43.69, LIME, FAR, 6)
        g.post((u, t), 0.25, 43.42, 43.70, EDGE, CLOSE, 6)
    lathe(
        g,
        x,
        z,
        [
            (43.63, 1.52),
            (43.91, 1.63),
            (44.22, 1.32),
            (44.93, 1.18),
            (45.54, 0.85),
            (46.01, 0.34),
            (46.33, 0.24),
        ],
        ZINC,
        FAR,
        12,
        cap=True,
    )
    lathe(
        g,
        x,
        z,
        [(46.24, 0.18), (46.53, 0.39), (46.85, 0.19), (48.93, 0.048)],
        GOLD,
        FAR,
        8,
        cap=True,
    )
    for u, t in circle((x, z), 1, 8):
        path = [
            (x + (u - x) * r, z + (t - z) * r, h)
            for r, h in ((1.38, 44.16), (1.22, 44.93), (0.90, 45.54), (0.37, 46.01))
        ]
        g.strips(path, 0.07, SLATE, CLOSE)


def _pavilion(g, x):
    lo, hi = x - PIER, x + PIER
    back, front = PAVILION
    _passages(g, (x,), 1.65, 14.25, PAVILION)
    g.box(lo, back, hi, front, LEDGE, 28.38, WALL, cap=ZINC)
    for t, side in zip(PAVILION, (-1, 1)):
        _balcony(g, lo, hi, t)
        # Return the guardrail around both corners of the projecting bay.
        z0 = (GALLERY[0] if side < 0 else GALLERY[1]) + side * 0.84
        z1 = t + side * 0.84
        for u in (lo, hi):
            g.box(
                u - 0.26,
                min(z0, z1),
                u + 0.26,
                max(z0, z1),
                17.86,
                18.20,
                EDGE,
                FAR,
                bottom=True,
            )
            for h in (18.35, 19.19):
                g.beam((u, z0, h), (u, z1, h), 0.095, IRON)
            for k in range(8):
                v = z0 + k * (z1 - z0) / 7
                g.beam((u, v, 18.20), (u, v, 19.19), 0.064, IRON, CLOSE)
        _trim(g, x, t, 2 * PIER, 0.58, 25.31, 25.82, EDGE)
        _trim(g, x, t, 2 * PIER, 0.43, 27.88, 28.44, LIME, FAR)
        _panel(g, x, t + side * 0.074, 5.67, 26.10, 27.66, CARVED)
        _panel(g, x, t + side * 0.12, 5.32, 26.25, 27.51, WALL, CLOSE)
        for d in (-1.84, 0.0, 1.84):
            disc(
                g, (x + d, t + side * 0.17, 26.90), (0, side, 0), 0.52, LIME, CLOSE, 10
            )
        _window(g, x, t, 2.80, 18.84, 24.84)
        # Paired shafts on either flank of the tall upper opening.
        for sign in (-1, 1):
            for d in (2.54, 4.12):
                u = x + sign * d
                _trim(g, u, t, 1.19, 0.45, BASE, 17.60, STONE)
                _trim(g, u, t, 1.39, 0.68, BASE, 7.98, CARVED)
                _trim(g, u, t, 1.39, 0.68, 16.64, 17.20, EDGE)
                _trim(g, u, t, 1.10, 0.77, 18.20, 19.05, CARVED)
                lathe(
                    g,
                    u,
                    t + side * 0.36,
                    [(19.04, 0.48), (19.34, 0.38), (24.63, 0.33), (25.00, 0.50)],
                    LIME,
                    MID,
                    10,
                )
                _trim(g, u, t, 1.10, 0.80, 24.99, 25.31, EDGE)
                for k in range(11):
                    h = 8.14 + k * 0.74
                    _panel(g, u, t + side * 0.48, 1.19, h, h + 0.044, SHADE, CLOSE)
            _trim(g, x + sign * 4.08, t, 1.62, 0.64, 25.82, 27.88, CARVED)
            lathe(
                g,
                x + sign * 4.10,
                t - side * 0.61,
                [(28.36, 0.52), (28.85, 0.40), (29.18, 0.52), (29.92, 0.13)],
                EDGE,
                MID,
                8,
                cap=True,
            )
        _pediment(g, x, t, 7.32, 28.46, 2.08)
        disc(g, (x, t + side * 0.32, 29.18), (0, side, 0), 0.38, GLASS, MID, 16)
    profiles = (
        (5.21, 7.03, 28.31),
        (4.71, 5.96, 34.22),
        (3.85, 4.54, 38.71),
        (3.26, 3.74, 39.97),
    )
    rings = [
        [(*p, h) for p in rectangle(x - w, CENTRE - d, x + w, CENTRE + d)]
        for w, d, h in profiles
    ]
    loft(g, rings, SLATE, FAR, cap=True)
    for a, b, c, d in zip(*rings):
        g.strips([a, b, c, d], 0.15, ZINC, MID)
    for sign in (-1, 1):
        for shift in (-0.66, -0.33, 0, 0.33, 0.66):
            g.strips(
                [
                    (x + w * shift, CENTRE + sign * (d + 0.024), h)
                    for w, d, h in profiles
                ],
                0.081,
                ZINC,
                CLOSE,
            )
    _lantern(g, x)


def _central_roof(g, lo, hi):
    """Asymmetric slate slopes behind the two different attic storeys."""
    back = GALLERY[0]
    profile = (
        (131.20, 31.52),
        (132.20, 37.75),
        (135.14, 37.34),
        (138.42, 36.64),
        (139.90, 27.80),
    )
    # Stone attic and a slate cap rising behind the parapet.
    g.box(lo, back, hi, 131.20, 27.80, 31.52, WALL, cap=ZINC)
    spans = [[(lo, t, h), (hi, t, h)] for t, h in profile]
    loft(g, spans, SLATE, FAR, closed=False)
    for x in (lo, hi):
        pts = [(x, 131.20, 27.80)] + [(x, t, h) for t, h in profile]
        for k in range(1, len(pts) - 1):
            g.tri(pts[0], pts[k], pts[k + 1], SLATE)
    # Round attic lights project parallel to the slope.
    for a, b in ((profile[0], profile[1]), (profile[4], profile[3])):
        slope = (b[0] - a[0]) / (b[1] - a[1])
        sign = 1 if slope < 0 else -1
        normal = (0, sign, abs(slope))
        for k in range(7):
            x = lo + (hi - lo) * (k + 0.5) / 7
            t, h = a[0] + 2.71 * slope, a[1] + 2.71
            disc(g, (x, t + sign * 0.09, h), normal, 0.83, ZINC, MID)
            disc(g, (x, t + sign * 0.16, h), normal, 0.58, GLASS, MID)
            g.beam(
                (x, t + sign * 0.20 - 0.62 * slope, h - 0.62),
                (x, t + sign * 0.20 + 0.62 * slope, h + 0.62),
                0.064,
                ZINC,
                CLOSE,
            )
        if sign > 0:
            for k in range(6):
                x = lo + (hi - lo) * (k + 1) / 7
                t, h = a[0] + 6.02 * slope, a[1] + 6.02
                disc(g, (x, t + 0.09, h), normal, 0.54, ZINC, MID, 12)
                disc(g, (x, t + 0.15, h), normal, 0.36, GLASS, MID, 12)
        for k in range(1, 21):
            x = lo + (hi - lo) * k / 21
            g.beam((x, *a), (x, *b), 0.068, ZINC, CLOSE)
    for t, h in (profile[1], profile[3]):
        g.beam((lo, t, h + 0.61), (hi, t, h + 0.61), 0.09, IRON)
        for i in range(46):
            x = lo + (hi - lo) * (i + 0.5) / 46
            _panel(g, x, t, 0.073, h, h + 0.68, IRON, CLOSE)


def _central(g):
    lo, hi = FOOT[0] + PIER, FOOT[1] - PIER
    w, mid = hi - lo, (lo + hi) / 2
    back, front = GALLERY
    _passages(g, ROAD, RADIUS, SPRING, GALLERY)
    g.box(lo, back, hi, front, LEDGE, 27.80, WALL, cap=ZINC)
    _central_roof(g, lo, hi)
    for t, sign in zip(GALLERY, (-1, 1)):
        _balcony(g, lo, hi, t)
        for u, direction in ((lo, 1), (hi, -1)):
            x = u + direction * 1.49
            _trim(g, x, t, 2.44, 0.32, BASE, 17.45, STONE)
            _trim(g, x, t, 2.73, 0.56, BASE, 7.85, CARVED)
            _trim(g, x, t, 2.73, 0.54, 16.61, 17.02, EDGE)
            for k in range(12):
                h = 8.04 + k * 0.73
                _panel(g, x, t + sign * 0.35, 2.44, h, h + 0.055, SHADE, CLOSE)
            _trim(g, x, t, 1.80, 0.45, 18.20, 25.11, LIME)
            _trim(g, x, t, 2.02, 0.56, 24.62, 25.11, EDGE)
        for k in range(42):
            _trim(g, lo + w * (k + 0.5) / 42, t, 0.30, 0.46, 24.85, 25.11, EDGE, TRIM)
        _trim(g, mid, t, w, 0.58, 25.11, 25.45, EDGE, FAR)
        _trim(g, mid, t, w, 0.36, 25.54, 25.83, CARVED)
        _trim(g, mid, t, w, 0.45, 27.56, 27.97, EDGE, FAR)
        if sign < 0:
            _trim(g, mid, t, w, 0.52, 31.12, 31.64, EDGE, FAR)
        for x in ROAD:
            _window(g, x, t, 2.52, 18.87, 24.44)
            _panel(g, x, t + sign * 0.07, 6.03, 26.11, 27.36, CARVED)
            _panel(g, x, t + sign * 0.13, 5.67, 26.25, 27.22, WALL, CLOSE)
            if sign < 0:
                _window(g, x, t, 1.86, 28.41, 30.69)
                _pediment(g, x, t, 4.65, 25.94, 1.45)
            for side in (-1, 1):
                u = x + side * 2.17
                _trim(g, u, t, 0.86, 0.39, 18.22, 24.69, LIME)
                for h in (18.35, 24.66):
                    _trim(g, u, t, 1.16, 0.51, h, h + 0.43, EDGE)
                if sign > 0:
                    p = x + side * 3.79
                    _panel(g, p, t + 0.04, 1.79, 19.17, 24.19, CARVED)
                    _trim(g, p, t, 1.90, 0.24, 19.05, 19.36, EDGE)
                    _trim(g, p, t, 1.90, 0.24, 24.08, 24.34, EDGE)
                    _relief(g, p, t, side)
    for a, b in pairwise(ROAD):
        x = (a + b) / 2
        _marine(g, x, front, -1 if x < AXIS else 1)
        for offset in (-0.55, 0.55):
            _trim(g, x + offset, back, 0.87, 0.52, BASE, 17.45, STONE)
            _trim(g, x + offset, back, 1.04, 0.68, 16.61, 17.08, EDGE)
    _genie(g, AXIS, front)


def _relief(g, x, t, side):
    """Shallow carved figures in the six narrow panels."""

    def stem(points, sizes, mat):
        pipe(g, [(x + side * u, t + v, h) for u, v, h in points], sizes, mat, CLOSE, 6)

    stem(
        [
            (0, 0.13, 19.42),
            (-0.08, 0.14, 20.21),
            (0.13, 0.13, 21.22),
            (0, 0.13, 21.63),
            (-0.03, 0.14, 22.30),
            (0, 0.11, 22.55),
        ],
        [0.46, 0.38, 0.32, 0.26, 0.41, 0.17],
        LIME,
    )
    lathe(
        g,
        x,
        t + 0.22,
        [(22.48, 0.13), (22.81, 0.24), (23.09, 0.11)],
        EDGE,
        CLOSE,
        7,
        cap=True,
    )
    for sign in (-1, 1):
        stem(
            [
                (sign * 0.24, 0.30, 22.24),
                (sign * 0.56, 0.30, 21.86),
                (sign * 0.62, 0.36, 22.31 + sign * 0.55),
            ],
            [0.13, 0.10, 0.08],
            LIME,
        )
        g.beam(
            (x + sign * 0.51, t + 0.13, 23.41), (x, t + 0.12, 23.78), 0.17, EDGE, TRIM
        )


def _marine(g, x, t, side):
    """Jouffroy's allegorical groups on the bridge side, in pale limestone."""
    for lo, hi, w, depth, mat in (
        (BASE, 7.28, 2.92, 1.65, CARVED),
        (7.28, 10.37, 2.60, 1.45, WALL),
        (10.37, 10.75, 2.97, 1.62, STONE),
        (10.75, 11.02, 3.18, 1.79, EDGE),
    ):
        _trim(g, x, t, w, depth, lo, hi, mat, FAR)
    _panel(g, x, t + 1.49, 2.05, 7.77, 9.91, CARVED)
    _panel(g, x, t + 1.53, 1.83, 7.90, 9.78, WALL, CLOSE)
    # Prow, reclining attendants and the standing figure above them.
    rings = [
        [
            (x + w * u, t + d * v, h)
            for u, v in ((-1, 0.10), (1, 0.10), (0.72, 0.70), (0, 1), (-0.72, 0.70))
        ]
        for h, w, d in ((10.97, 1.08, 1.21), (11.54, 1.29, 1.94), (11.88, 1.36, 2.11))
    ]
    loft(g, rings, CARVED, MID, cap=True)
    robed(g, (x, t + 0.79, 11.72), 5.38, style="allegory", lean=side, depth=0.83)
    for sign in (-1, 1):
        q = sign * side
        pipe(
            g,
            [
                (x + q * u, t + v, h)
                for u, v, h in (
                    (0.09, 1.74, 11.65),
                    (0.57, 1.43, 12.02),
                    (1.25, 1.24, 11.95),
                    (1.04, 1.25, 12.48),
                    (1.16, 1.17, 12.77),
                )
            ],
            [0.12, 0.18, 0.28, 0.34, 0.14],
            LIME,
            MID,
            7,
        )
        lathe(
            g,
            x + q * 1.17,
            t + 1.17,
            [(12.65, 0.10), (13.01, 0.23), (13.23, 0.12)],
            EDGE,
            MID,
            7,
            cap=True,
        )
        for k in range(5):
            # Spreading carved feathers behind the shoulders.
            pipe(
                g,
                [
                    (x + q * 0.32, t + 0.44, 15.44),
                    (x + q * 1.15, t + 0.47, 16.48 - k * 0.26),
                    (x + q * (2.12 - 0.13 * k), t + 0.23, 16.98 - k * 0.48),
                ],
                [0.18, 0.19, 0.04],
                STONE if k % 2 else LIME,
                CLOSE,
                5,
            )


def _genie(g, x, t):
    """Rounded frontispiece, gilded recess and a stylised green bronze group."""
    crown, radius = 29.26, 4.12
    _trim(g, x, t, 8.24, 0.68, 25.89, crown, WALL, FAR)
    # Solid back to the pediment above the attic. The base sits on the cornice.
    g.box(x - radius, t - 1.32, x + radius, t, 27.8, crown, WALL)
    arcs = [_arc(x, z, crown, radius, 20) for z in (t - 1.32, t + 0.68)]
    loft(g, arcs, WALL, FAR, closed=False)
    for row in arcs:
        for a, b in pairwise(row):
            g.tri(a, b, (x, a[1], crown), WALL)
    pipe(g, arcs[1], 0.29, EDGE, MID, 8)
    _trim(g, x, t, 2.75, 0.91, 32.67, 33.65, CARVED)
    lathe(
        g,
        x,
        t + 0.24,
        [(33.57, 0.29), (34.15, 0.53), (34.46, 0.16)],
        EDGE,
        MID,
        8,
        cap=True,
    )
    for sign in (-1, 1):
        u = x + sign * 3.62
        _trim(g, u, t, 0.93, 1.05, 26.10, 29.97, EDGE)
        _trim(g, u, t, 1.26, 1.16, 29.37, 29.78, LIME)
        # Reclining stone figures at the foot of the arch.
        pipe(
            g,
            [
                (x + sign * a, t + d, h)
                for a, d, h in (
                    (8.61, 0.04, 28.11),
                    (7.26, 0.05, 28.53),
                    (6.14, 0.09, 28.27),
                    (5.43, 0.07, 28.52),
                    (4.78, 0.06, 29.36),
                    (4.72, 0.12, 29.80),
                )
            ],
            [0.17, 0.30, 0.44, 0.35, 0.52, 0.17],
            LIME,
            MID,
            7,
        )
        lathe(
            g,
            x + sign * 4.76,
            t + 0.20,
            [(29.63, 0.18), (30.10, 0.34), (30.42, 0.16)],
            EDGE,
            MID,
            7,
            cap=True,
        )
    for r, d, mat in ((3.14, 0.71, SHADE), (2.81, 0.76, GOLD)):
        disc(g, (x, t + d, crown), (0, 1, 0), r, mat, FAR, 32)
    for r, d, section, mat in ((3.15, 0.86, 0.20, EDGE), (2.92, 0.82, 0.08, CARVED)):
        rim = [(x + u, t + d, crown + v) for u, v in circle((0, 0), r, 32)]
        pipe(g, rim + [rim[0]], section, mat, CLOSE, 6)

    def bronze(path, widths, mat=COPPER, reach=FAR):
        pipe(
            g, [(x + u, t + d, h) for u, d, h in path], widths, mat, reach, 8, cap=True
        )

    # Pegasus, in profile with raised forelegs and a swept, feathered wing.
    bronze(
        [
            (-1.34, 1.17, 27.93),
            (-0.89, 1.21, 28.46),
            (0.08, 1.29, 28.74),
            (0.89, 1.31, 29.00),
            (1.19, 1.30, 29.75),
            (1.57, 1.33, 30.14),
            (2.07, 1.36, 29.90),
            (2.48, 1.35, 29.41),
        ],
        [0.22, 0.63, 0.59, 0.61, 0.40, 0.33, 0.26, 0.14],
    )
    bronze(
        [
            (-1.12, 1.16, 28.52),
            (-1.84, 1.11, 28.22),
            (-1.87, 1.02, 27.39),
            (-2.67, 1.24, 27.21),
        ],
        [0.15, 0.25, 0.20, 0.035],
        PATINA,
    )
    for k in (0, 1):
        d = 1.01 + k * 0.55
        bronze(
            [
                (0.78, d, 29.03),
                (1.73 - k * 0.25, d, 28.61 - k * 0.53),
                (2.02 - k * 0.35, d, 28.96 - k * 0.83),
                (2.39 - k * 0.44, d, 28.85 - k * 0.96),
            ],
            [0.22, 0.14, 0.088, 0.126],
        )
        bronze(
            [
                (-0.88, d, 28.51),
                (-0.61 + k * 0.44, d, 27.83),
                (-1.08 + k * 0.63, d, 27.37),
                (-1.01 + k * 0.75, d, 26.62),
            ],
            [0.31, 0.20, 0.085, 0.13],
        )
    for k in range(9):
        bronze(
            [
                (0.62, 1.06, 29.02),
                (-1.52, 0.98, 30.31 - k * 0.17),
                (-2.14 - k * 0.14, 1.03, 31.32 - k * 0.37),
            ],
            [0.21, 0.14, 0.026],
            PATINA if k % 2 else COPPER,
            MID if k % 2 else FAR,
        )
    # Rider with lifted arm, bent knee and reins.
    bronze(
        [
            (-0.17, 1.41, 28.98),
            (-0.32, 1.44, 29.49),
            (-0.54, 1.38, 30.15),
            (-0.64, 1.32, 30.56),
        ],
        [0.29, 0.23, 0.34, 0.13],
        PATINA,
    )
    bronze(
        [(-0.66, 1.33, 30.45), (-0.62, 1.35, 30.82), (-0.66, 1.31, 31.09)],
        [0.12, 0.24, 0.13],
    )
    bronze(
        [
            (-0.22, 1.53, 29.12),
            (0.46, 1.96, 28.67),
            (0.14, 1.94, 27.82),
            (0.43, 1.92, 27.73),
        ],
        [0.24, 0.18, 0.09, 0.09],
        PATINA,
    )
    bronze(
        [(-0.66, 1.35, 30.16), (-1.15, 1.56, 30.76), (-1.38, 1.33, 31.59)],
        [0.15, 0.12, 0.09],
        PATINA,
    )
    bronze(
        [(-0.32, 1.44, 30.11), (0.08, 1.59, 29.73), (0.65, 1.69, 29.95)],
        [0.15, 0.11, 0.09],
        PATINA,
    )
    bronze(
        [(0.62, 1.67, 29.95), (1.42, 1.79, 29.38), (2.31, 1.48, 29.46)],
        0.038,
        COPPER,
        TRIM,
    )


def _louvre(p):
    """Survey yaw of the gates, blended out at the two existing wings."""
    x, t, h = p
    # Keep both ends on their original seam. The western neighbour has
    # a deeper return. To the east the gallery narrows to 13.86 metres.
    west, east = FOOT[0] - PIER, FOOT[1] + PIER
    blend = min(1.0, (x + 186.0) / (west + 186.0), (-79.0 - x) / (-79.0 - east))
    offset = -0.017 * (min(east, max(west, x)) - AXIS)
    seam = (
        t if x < AXIS else 126.14 + (t - GALLERY[0]) * 13.86 / (GALLERY[1] - GALLERY[0])
    )
    return (
        x + blend * 0.017 * (t - CENTRE),
        blend * (t + offset) + (1 - blend) * seam,
        h,
    )


def guichets(g):
    """Append the complete south entrance, with no slab across the five ways."""
    local = Industrial(g.to_world)
    _wing(local, -186.0, FOOT[0] - PIER, 4)
    _wing(local, FOOT[1] + PIER, -79.0, 6)
    for x in FOOT:
        _pavilion(local, x)
    _central(local)
    for reach, faces in local.batches.items():
        for points, kind, color, tag, uv in faces:
            g.tri(*map(_louvre, points), (kind, color, tag), reach, uv)
