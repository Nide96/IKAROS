"""Pavillon de Rohan, from rue de Rivoli to the Carrousel.

Survey in the Louvre frame, metres above the Seine. The portal axes use
OpenStreetMap's six building_passage ways. Roof heights and projections
follow IGN LiDAR HD, including the lantern above the classified roof.
The two elevations are interpreted from Tangopaso's « Guichets du Louvre
nord » views on Commons and the 2022 detail views at
https://visites-guidees.net/les-guichets-du-louvre-2/ .
"""

from itertools import pairwise
from math import cos, pi, sin

import numpy as np
import shapely as sh
from paris_cite_letters import inscription
from paris_halles_mesh import (
    BRONZE,
    CLOSE,
    FAR,
    GLASS,
    GOLD,
    IRON,
    IVORY,
    LIME,
    MID,
    SHADE,
    STONE,
    TRIM,
    WARM,
    circle,
    pieces,
    sides,
)
from paris_industrial import ZINC, Industrial, disc, lathe
from paris_statues import robed

# West to east, x on the Rivoli elevation, dx per metre of depth, half span.
# OSM 104212963, 137692706, 53818822, 137693860, 53818823, 137692719.
_PASSAGES = (
    (-130.8265, -0.104578, 1.62),
    (-122.0277, -0.105357, 1.92),
    (-113.8974, -0.107445, 2.14),
    (-107.2229, -0.045080, 1.92),
    (-98.0556, -0.023391, 1.92),
    (-89.6049, -0.028735, 1.62),
)
_WEST, _EAST = -146.02, -86.72
# Limit, courtyard projection, cornice height, portal indices
_BAYS = (
    (_WEST, -135.35, 21.22, 26.98, ()),
    (-135.35, -110.46, 25.75, 26.98, (0, 1, 2)),
    (-110.46, -102.16, 23.28, 35.20, (3,)),
    (-102.16, _EAST, 20.60, 32.55, (4, 5)),
)
_BASE, _SPRING, _BAND = 6.50, 14.27, 17.94
_RECESS = (21, (98, 91, 82))
_LEAD = (43, (80, 88, 98))
_ASHLAR = (21, (211, 199, 175))


def _place(g, model):
    # The six vaults fan out towards the court. Keep their widths constant
    # and shear only the masonry between them, pinning the two wing joints.
    guide = [(_WEST, 0.0)]
    for x, slope, radius in _PASSAGES:
        guide.extend(((x - radius, slope), (x + radius, slope)))
    guide.append((_EAST, 0.0))
    xs, slopes = zip(*guide)
    for reach, faces in model.batches.items():
        p = np.array([face[0] for face in faces], dtype=float)
        s, t = p[..., 0], p[..., 1]
        s += t * np.interp(s, xs, slopes)
        t += -150.425 + 0.094 * (s + 107.223)
        g.batches[reach].extend((points, *face[1:]) for points, face in zip(p, faces))


def _arc(x, spring, r, rise, n=12):
    return [(x - r * cos(i * pi / n), spring + rise * sin(i * pi / n)) for i in range(n + 1)]


def _barrel(g, x, r, start, end, cross=False):
    """Continuous soffit and both spandrels, also for the transverse galleries."""
    spring, top = (11.54, _SPRING) if cross else (_SPRING, _BAND)
    profile = _arc(x, spring, r, r, 8 if cross else 14)

    def quad(a, b, c, d, material):
        points = (a, b, c, d)
        if cross:
            points = tuple((v, u, h) for u, v, h in reversed(points))
        g.quad(*points, material, FAR)

    for (a, ha), (b, hb) in pairwise(profile):
        quad((a, start, ha), (b, start, hb), (b, end, hb), (a, end, ha), WARM)
        quad((a, start, ha), (a, start, top), (b, start, top), (b, start, hb), STONE)
        quad((a, end, ha), (b, end, hb), (b, end, top), (a, end, top), STONE)


def _pier(g, a, b, end):
    for v, side in ((0.0, -1), (end, 1)):
        lo, hi = (b, a) if side < 0 else (a, b)
        g.wall((lo, v), (hi, v), _BASE, _BAND, STONE)
        for k in range(10):
            h = 7.98 + k * 0.61
            g.wall((lo, v + side * 0.012), (hi, v + side * 0.012), h, h + 0.028, SHADE, TRIM)


def _divider(g, a, b, left_end, right_end, cross):
    """Keep the connecting galleries open even across two stepped bays."""
    cursor = 0.0
    for depth in (5.70, 14.74) if cross else ():
        r = 2.40
        g.wall((a, cursor), (a, depth - r), _BASE, _SPRING, WARM)
        g.wall((b, depth - r), (b, cursor), _BASE, _SPRING, WARM)
        g.wall((a, depth - r), (b, depth - r), _BASE, 11.54, WARM)
        g.wall((b, depth + r), (a, depth + r), _BASE, 11.54, WARM)
        _barrel(g, depth, r, a, b, cross=True)
        cursor = depth + r
    g.wall((a, cursor), (a, left_end), _BASE, _BAND if a == _WEST else _SPRING, WARM)
    g.wall((b, right_end), (b, cursor), _BASE, _BAND if b == _EAST else _SPRING, WARM)


def _band(g, a, b, v, side, bottom, top, depth, mat, reach=MID):
    # Omit the buried face of each stone moulding.
    face = v + side * depth
    near, far = sorted((v, face))
    l, r = (a, b) if side > 0 else (b, a)
    g.wall((l, face), (r, face), bottom, top, mat, reach)
    g.wall((a, near), (a, far), bottom, top, mat, reach)
    g.wall((b, far), (b, near), bottom, top, mat, reach)
    g.quad((a, near, top), (a, far, top), (b, far, top), (b, near, top), mat, reach)
    g.quad((a, near, bottom), (b, near, bottom), (b, far, bottom), (a, far, bottom), mat, reach)


def _ring(g, x, v, side, h, r, rise, width, depth, reach, n=12):
    inner = _arc(x, h, r, rise, n)
    outer = _arc(x, h, r + width, rise + width, n)
    face = v + depth * side

    def quad(a, b, c, d, mat):
        g.quad(*((a, b, c, d) if side > 0 else (d, c, b, a)), mat, reach)

    for i, ((a, ha), (b, hb)) in enumerate(pairwise(inner)):
        c, hc = outer[i]
        d, hd = outer[i + 1]
        quad(
            (a, face, ha),
            (b, face, hb),
            (d, face, hd),
            (c, face, hc),
            _ASHLAR if i % 2 else LIME,
        )
        quad((a, v, ha), (b, v, hb), (b, face, hb), (a, face, ha), SHADE)
        quad((c, v, hc), (c, face, hc), (d, face, hd), (d, v, hd), STONE)


def _arch(g, x, v, side, r):
    # Continuous plinth, coursed jambs, projecting impost and key.
    for sign in (-1, 1):
        a, b = sorted((x + sign * r, x + sign * (r + 0.52)))
        _band(g, a, b, v, side, _BASE, 8.00, 0.30, WARM)
        _band(g, a, b, v, side, 8.00, 13.95, 0.18, _ASHLAR)
        _band(g, a, b, v, side, 13.95, _SPRING, 0.36, LIME)
        for k in range(9):
            h = 8.12 + k * 0.64
            _band(g, a + 0.018, b - 0.018, v + side * 0.17, side, h, h + 0.57, 0.068, STONE, CLOSE)
    _ring(g, x, v, side, _SPRING, r, r, 0.50, 0.23, MID, 14)
    _ring(g, x, v, side, _SPRING, r + 0.46, r + 0.46, 0.10, 0.32, CLOSE, 14)
    _band(g, x - 0.26, x + 0.26, v, side, _SPRING + r + 0.02, _SPRING + r + 0.75, 0.43, LIME)
    _band(
        g, x - 0.35, x + 0.35, v, side, _SPRING + r + 0.73, _SPRING + r + 0.87, 0.50, STONE, CLOSE
    )
    if r > 1.8:
        _cartouche(g, x, v + side * 0.46, side, _SPRING + r + 0.57)


def _cartouche(g, x, v, side, h):
    outline = [(-0.38, 0.36), (0.38, 0.36), (0.33, -0.16), (0.0, -0.47), (-0.33, -0.16)]
    for (a, y), (b, z) in sides(outline):
        g.tri(
            (x, v + side * 0.25, h),
            (x + a, v + side * 0.09, h + y),
            (x + b, v + side * 0.09, h + z),
            LIME,
            CLOSE,
        )
        g.quad(
            (x + a, v + side * 0.09, h + y),
            (x + b, v + side * 0.09, h + z),
            (x + b, v - side * 0.10, h + z),
            (x + a, v - side * 0.10, h + y),
            WARM,
            CLOSE,
        )
    for sign in (-1, 1):
        curls = [
            (x + sign * u, v + side * 0.02, h + y)
            for u, y in ((0.33, -0.31), (0.68, 0.01), (0.63, 0.33), (0.44, 0.23), (0.53, 0.10))
        ]
        g.strips(curls, 0.113, STONE, CLOSE, depth=0.15)
        g.beam(
            (x + sign * 0.17, v, h - 0.42),
            (x + sign * 0.71, v - 0.22 * side, h - 0.29),
            0.12,
            LIME,
            TRIM,
        )


def _passages(g):
    previous, depth = _WEST, _BAYS[0][2]
    for j, (a, b, end, _, openings) in enumerate(_BAYS):
        cursor = a
        for index in openings:
            x, _, r = _PASSAGES[index]
            _pier(g, cursor, x - r, end)
            _divider(g, previous, x - r, depth, end, index != 0)
            _barrel(g, x, r, 0.0, end)
            _arch(g, x, 0.0, -1, r)
            _arch(g, x, end, 1, r)
            # Run the impost through the vault, clear of the lower transverse arches.
            for dx in (-r, r):
                g.beam((x + dx, 0.0, 14.14), (x + dx, end, 14.14), 0.23, LIME, MID, depth=0.22)
            # Fine recessed stone joints divide each barrel into four bays.
            for f in (0.25, 0.50, 0.75):
                v = f * end
                _ring(g, x, v, 1, _SPRING, r - 0.055, r - 0.055, 0.065, 0.18, CLOSE, 14)
            cursor = x + r
            previous, depth = cursor, end
        _pier(g, cursor, b, end)
        if j + 1 < len(_BAYS):
            g.wall((b, end), (b, _BAYS[j + 1][2]), _BASE, _BAND, STONE)
    _divider(g, previous, _EAST, depth, _BAYS[-1][2], False)


def _shell(g, a, b, end, cornice, openings):
    # The long western gallery has a lower eave on the Carrousel side.
    # Roof, soffits and unbroken upper walls remain in the collision layer.
    front = 32.44
    if openings == (3,):
        profile = [(0.0, front), (4.72, 39.85), (16.15, 39.85), (20.0, cornice), (end, cornice)]
    elif cornice < 30:
        profile = [
            (0.0, front),
            (10.35, 35.2),
            (11.05, 35.2),
            (15.8, 32.65),
            (20.36, cornice),
            (end, cornice),
        ]
    else:
        profile = [(0.0, front), (10.35, 35.2), (11.05, 35.2), (end, cornice)]
    g.wall((b, 0.0), (a, 0.0), _BAND, front, STONE)
    g.wall((a, end), (b, end), _BAND, cornice, STONE)
    for (v, h), (w, k) in pairwise(profile):
        g.quad((a, v, h), (a, w, k), (b, w, k), (b, v, h), ZINC)
    for v, side, height in ((0.0, -1, front), (end, 1, cornice)):
        for y, depth, width in ((18.33, 0.50, 0.46), (25.69, 0.37, 0.30), (height, 0.60, 0.46)):
            _band(g, a, b, v, side, y - width, y, depth, LIME)
            _band(g, a, b, v, side, y - width - 0.13, y - width, depth - 0.09, WARM, CLOSE)
    return sh.Polygon([(0.0, _BAND), *profile, (end, _BAND)])


def _lantern(g):
    x, v = -106.30, 10.77
    # Open belfry. The scans end just short of 50 m above the Seine.
    lathe(
        g,
        x,
        v,
        [(39.73, 2.45), (42.68, 2.23), (42.97, 2.48), (43.15, 1.77), (45.32, 1.36)],
        ZINC,
        FAR,
        12,
        cap=True,
    )
    lathe(g, x, v, [(45.27, 1.38), (45.52, 1.52)], _LEAD, MID, 12, cap=True)
    for center in circle((x, v), 1.12, 8):
        g.post(center, 0.11, 45.30, 48.10, _LEAD, FAR, n=5)
    lathe(
        g,
        x,
        v,
        [(47.95, 1.50), (48.19, 1.51), (48.80, 1.04), (49.04, 0.36), (49.28, 0.12)],
        ZINC,
        FAR,
        12,
        cap=True,
    )
    lathe(
        g,
        x,
        v,
        [(49.25, 0.08), (49.48, 0.20), (49.64, 0.07), (49.94, 0.04)],
        GOLD,
        MID,
        8,
        cap=True,
    )
    for u, w in circle((x, v), 2.29, 10):
        g.post((u, w), 0.115, 39.80, 42.77, _LEAD, CLOSE, n=5)
    for a, b in sides([(-110.5, 4.7), (-102.2, 4.7), (-102.2, 16.15), (-110.5, 16.15)]):
        g.beam((*a, 40.12), (*b, 40.12), 0.088, IRON, MID)
        for f in np.linspace(0.0, 1.0, 9, endpoint=False):
            u, w = (1 - f) * np.array(a) + f * np.array(b)
            g.beam((u, w, 39.77), (u, w, 40.17), 0.053, IRON, CLOSE)


def _roofs(g):
    # Cap only the exposed portion of each gable. Shared walls inside the
    # solid wing would otherwise overlap on exactly the same plane.
    previous = sh.Polygon()
    for bay in _BAYS:
        section = _shell(g, *bay)
        for tri in pieces(section.symmetric_difference(previous)):
            g.tri(*[(bay[0], v, h) for v, h in tri], STONE)
        previous = section
    for tri in pieces(previous):
        g.tri(*[(_EAST, v, h) for v, h in tri], STONE)
    for x in (-142.7, -134.6, -126.33, -118.12, -93.5, -87.7):
        for v in (6.0, 15.36):
            h = 37.72 if x > -100 and v > 10 else 36.06
            g.box(x - 0.82, v - 0.65, x + 0.82, v + 0.65, 31.7, h - 0.30, STONE, FAR)
            g.box(x - 0.99, v - 0.79, x + 0.99, v + 0.79, h - 0.30, h, LIME, MID, cap=ZINC)
            for dx in (-0.48, 0.0, 0.48):
                g.post((x + dx, v), 0.13, h, h + 0.27, BRONZE, CLOSE, n=6)
    for x in (-110.25, -102.35):
        for v in (5.46, 15.55):
            g.box(x - 0.81, v - 0.74, x + 0.81, v + 0.74, 34.76, 40.20, STONE)
            g.box(x - 0.93, v - 0.86, x + 0.93, v + 0.86, 40.20, 40.40, LIME, MID, cap=ZINC)
    for x in (-140.5, -136.7, -130.83, -122.03, -113.9):
        # Dormers recessed halfway up the western mansard.
        g.box(x - 0.96, 15.8, x + 0.96, 19.6, 27.1, 30.92, WARM, MID, cap=ZINC)
        g.wall((x - 0.67, 19.63), (x + 0.67, 19.63), 28.12, 30.7, GLASS, MID)
        _band(g, x - 1.10, x + 1.10, 19.6, 1, 30.88, 31.12, 0.17, LIME, CLOSE)
        for dx in (-0.88, 0.88):
            g.beam((x + dx, 19.65, 27.33), (x + dx, 19.65, 31.01), 0.20, STONE, CLOSE)
    _lantern(g)


def _panel(g, x, v, side, bottom, top, half, mat, reach=MID):
    g.wall((x - side * half, v), (x + side * half, v), bottom, top, mat, reach)


def _window(g, x, v, side, low=19.24, top=24.58, r=1.02):
    _panel(g, x, v + 0.026 * side, side, low - 0.06, top + 0.08, r + 0.17, _RECESS)
    _panel(g, x, v + 0.061 * side, side, low, top, r, GLASS)
    _band(g, x - r - 0.36, x + r + 0.36, v, side, low - 0.26, low - 0.03, 0.32, LIME)
    _band(g, x - r - 0.28, x + r + 0.28, v, side, top + 0.04, top + 0.25, 0.26, LIME)
    for dx in (-r - 0.16, r + 0.16):
        _band(g, x + dx - 0.09, x + dx + 0.09, v, side, low - 0.03, top + 0.05, 0.18, STONE, CLOSE)
    for dx in (-r * 0.5, 0.0, r * 0.5):
        g.beam((x + dx, v + 0.09 * side, low), (x + dx, v + 0.09 * side, top), 0.047, BRONZE, CLOSE)
    for t in (0.26, 0.50, 0.72):
        y = low + (top - low) * t
        g.beam((x - r, v + 0.10 * side, y), (x + r, v + 0.10 * side, y), 0.062, BRONZE, CLOSE)


def _column(g, x, v, side, low, high, r, round_shaft=False):
    for y, h, width, depth in (
        (low, 0.55, 1.48, 1.9),
        (low + 0.55, 0.22, 1.26, 1.72),
        (high - 0.67, 0.42, 1.26, 1.78),
        (high - 0.25, 0.25, 1.54, 2.0),
    ):
        _band(g, x - width * r, x + width * r, v, side, y, y + h, depth * r, LIME)
    if round_shaft:
        lathe(
            g, x, v + 0.80 * r * side, [(low + 0.75, r), (high - 0.64, 0.83 * r)], _ASHLAR, MID, 10
        )
    else:
        _band(g, x - r, x + r, v, side, low + 0.73, high - 0.66, 1.42 * r, _ASHLAR)
        for dx in (-0.6 * r, 0.0, 0.6 * r):
            _panel(g, x + dx, v + 1.43 * r * side, side, low + 0.9, high - 0.82, 0.038, WARM, CLOSE)
    for dx in (-0.76 * r, 0.76 * r):
        disc(
            g,
            (x + dx, v + 1.82 * r * side, high - 0.47),
            (0.0, side, 0.0),
            0.42 * r,
            STONE,
            TRIM,
            8,
        )


def _niche(g, x, v, side, y, index):
    # Stylised reliefs using the existing sculptural vocabulary. The
    # elevation and poses are indicative, not individual portrait scans.
    w, h = v + 0.034 * side, y + 2.94
    _panel(g, x, w, side, y, h, 0.82, _RECESS)
    for (a, ha), (b, hb) in pairwise(_arc(x, h, 0.82, 0.82, 8)):
        arc = ((a, w, ha), (b, w, hb))
        g.tri((x, w, h), *arc[::-side], _RECESS, MID)
    _ring(g, x, v, side, h, 0.82, 0.82, 0.15, 0.16, CLOSE, 8)
    _band(g, x - 0.87, x + 0.87, v, side, y - 0.16, y + 0.01, 0.43, LIME)
    for dx in (-0.89, 0.89):
        _band(g, x + dx - 0.078, x + dx + 0.078, v, side, y, h, 0.16, _ASHLAR, CLOSE)
    _band(g, x - 0.56, x + 0.56, v, side, y, y + 0.24, 0.56, _ASHLAR, CLOSE)
    origin = (x, v + side * 0.31, y + 0.21)
    style = ("saint", "allegory", "pascal", "saint", "pascal")[index % 5]
    robed(
        g, origin, 2.71, pi if side < 0 else 0.0, style, lean=(-1) ** index, depth=0.66, reach=CLOSE
    )


def _lamp(g, x):
    # The paired faceted lanterns hang from wrought brackets on Rivoli.
    g.beam((x, 0.0, 10.74), (x, -0.76, 11.5), 0.12, IRON, CLOSE)
    g.beam((x, -0.76, 11.5), (x, -0.76, 12.22), 0.092, IRON, CLOSE)
    for sign in (-1, 1):
        u = x + sign * 0.53
        g.strips([(x, -0.76, 11.46), (u, -0.76, 11.86), (u, -0.76, 12.12)], 0.083, IRON, CLOSE)
        lathe(g, u, -0.76, [(12.05, 0.17), (12.68, 0.28)], IVORY, CLOSE, 6)
        lathe(g, u, -0.76, [(12.65, 0.34), (12.95, 0.088), (13.11, 0.047)], IRON, CLOSE, 6, True)
        for a, b in circle((u, -0.76), 0.28, 6):
            g.beam(
                (u + 0.58 * (a - u), -0.76 + 0.58 * (b + 0.76), 12.04),
                (a, b, 12.68),
                0.037,
                IRON,
                TRIM,
            )


def _balcony(g, a, b, v, h, side=1):
    _band(g, a - 0.15, b + 0.15, v, side, h - 0.23, h, 0.90, LIME)
    near, far = sorted((v + side * 0.61, v + side * 0.85))
    g.box(a - 0.09, near, b + 0.09, far, h + 0.86, h + 1.01, _ASHLAR, MID, bottom=True)
    for x in np.linspace(a, b, max(2, round((b - a) / 0.33))):
        g.beam((x, v + side * 0.72, h), (x, v + side * 0.72, h + 0.88), 0.14, STONE, CLOSE)
    for x in (a, b):
        _band(g, x - 0.18, x + 0.18, v, side, h, h + 0.91, 0.88, _ASHLAR)


def _pediment(g, x, v, h, width, rise):
    base = _arc(x, h, width, rise, 16)
    for (a, ha), (b, hb) in pairwise(base):
        g.tri((x, v, h), (b, v, hb), (a, v, ha), _ASHLAR, MID)
        g.quad((a, v - 0.83, ha), (b, v - 0.83, hb), (b, v, hb), (a, v, ha), WARM, MID)
    g.strips([(u, v + 0.06, y) for u, y in base], 0.17, LIME, MID, depth=0.27)
    g.strips(
        [(u, v + 0.09, y) for u, y in _arc(x, h - 0.17, width - 0.65, rise - 0.28, 16)],
        0.13,
        WARM,
        CLOSE,
        depth=0.17,
    )


def _rivoli(g):
    for x in (-142.45, -137.95):
        _window(g, x, 0.0, -1, 8.67, 14.93)
    for x in (-142.45, -137.95, *(p[0] for p in _PASSAGES)):
        _window(g, x, 0.0, -1)
        _window(g, x, 0.0, -1, 26.42, 30.39, 0.87)
        g.strips(
            [(x - 1.42, -0.22, 24.79), (x, -0.22, 25.32), (x + 1.42, -0.22, 24.79)],
            0.19,
            LIME,
            CLOSE,
        )
    for i, x in enumerate((-144.94, -140.2, -134.43, -126.43, -117.85, -110.49, -102.61, -93.83)):
        _niche(g, x, 0.0, -1, 19.86, i)
        if i >= 2:
            _column(g, x, 0.0, -1, 7.24, 17.82, 0.64)
        _band(g, x - 0.37, x + 0.37, 0.0, -1, 26.03, 31.56, 0.28, _ASHLAR)
        _band(g, x - 0.61, x + 0.61, 0.0, -1, 31.56, 31.87, 0.40, LIME)
    for x, _, _ in _PASSAGES:
        _balcony(g, x - 1.59, x + 1.59, 0.0, 18.59, -1)
    inscription(
        g, lambda u, d, h: (-107.223 - u, -d, h), "PAVILLON DE ROHAN", 17.948, 0.526, 0.068, SHADE
    )
    for x in (-126.43, -117.85, -110.49, -102.61, -93.83):
        _lamp(g, x)


def _courtyard(g):
    end = _BAYS[0][2]
    for x in (-142.45, -137.95):
        _window(g, x, end, 1, 8.67, 14.93)
        _window(g, x, end, 1)
    _pediment(g, -140.68, end + 0.24, 26.81, 4.65, 1.77)

    # Lower western gallery, with its segmental fronton and grouped pilasters.
    end = _BAYS[1][2]
    for x, _, _ in _PASSAGES[:3]:
        _window(g, x, end, 1, r=1.28)
        _balcony(g, x - 1.51, x + 1.51, end, 18.76)
    for x in (-134.64, -133.52, -127.19, -125.86, -118.64, -117.25, -111.32):
        _column(g, x, end, 1, 18.38, 25.40, 0.37)
    _pediment(g, -122.03, end + 0.34, 26.73, 6.78, 2.34)
    _cartouche(g, -122.03, end + 0.43, 1, 27.77)

    # Projecting pavilion with an oculus, two orders and paired columns.
    end = _BAYS[2][2]
    x = -106.78
    for pier in (-109.93, -103.95):
        _band(g, pier - 0.51, pier + 0.51, end, 1, _BASE, 8.04, 0.53, WARM)
        _band(g, pier - 0.54, pier + 0.54, end, 1, 17.50, 17.86, 0.51, LIME)
        for i in range(15):
            low = 8.04 + i * 0.63
            _band(g, pier - 0.43, pier + 0.43, end, 1, low, low + 0.595, 0.39, _ASHLAR, CLOSE)
    _window(g, x, end, 1, 19.13, 24.72, 1.31)
    _balcony(g, x - 1.64, x + 1.64, end, 18.72)
    for sign in (-1, 1):
        for dx in (2.18, 3.11):
            a = x + sign * dx
            _column(g, a, end, 1, 18.39, 25.56, 0.34, True)
            _column(g, a, end, 1, 26.11, 33.25, 0.31, True)
        _band(g, x + sign * 2.7 - 0.98, x + sign * 2.7 + 0.98, end, 1, 25.63, 26.13, 0.80, LIME)
    _band(g, x - 3.49, x + 3.49, end, 1, 33.14, 33.7, 0.74, LIME)
    _pediment(g, x, end + 0.61, 33.55, 3.71, 2.74)
    g.strips(
        [(x - 2.27, end + 0.39, 25.90), (x, end + 0.39, 27.18), (x + 2.27, end + 0.39, 25.90)],
        0.42,
        LIME,
        MID,
        depth=0.27,
    )
    for y, radius, mat, offset in (
        (30.0, 1.67, WARM, 0.11),
        (30.0, 1.42, LIME, 0.14),
        (30.0, 1.13, GLASS, 0.15),
        (34.44, 0.54, STONE, 0.72),
    ):
        disc(g, (x, end + offset, y), (0.0, 1.0, 0.0), radius, mat, MID, 18)
    for u, y in ((1.12, 0.0), (0.0, 1.12), (0.79, 0.79), (0.79, -0.79)):
        g.beam((x - u, end + 0.21, 30.0 - y), (x + u, end + 0.21, 30.0 + y), 0.079, BRONZE, CLOSE)
    _ring(g, x, end, 1, 30.0, 1.36, 1.36, 0.21, 0.29, MID)
    _band(g, x - 0.38, x + 0.38, end, 1, 31.32, 31.97, 0.44, LIME, CLOSE)

    end = _BAYS[3][2]
    for x in (-98.06, -90.11):
        _window(g, x, end, 1, r=0.92)
        _window(g, x, end, 1, 26.66, 29.68, 0.87)
    for i, x in enumerate((-100.99, -93.83, -87.76)):
        _niche(g, x, end, 1, 19.86, i)
    _balcony(g, -101.96, -86.99, end, 30.72)


def rohan(g):
    """Add the Rohan wing in the Louvre frame, leaving all floors to the street mesh."""
    model = Industrial(lambda p: p)
    _passages(model)
    _roofs(model)
    _rivoli(model)
    _courtyard(model)
    _place(g, model)
