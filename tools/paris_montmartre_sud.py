"""Rue Montmartre, from the Florida corner to the ribbon shop.

Measured facade coordinates on the 101-layer map, metres east/south. Only
the generic Florida canopies are replaced. No cuts in the building shells
or terrain. The existing church, market stands and walkers stay in place.
"""

import hashlib
from math import cos, pi, sin

import numpy as np
from paris_galeries_boutiques import _card, _display
from paris_halles import nearby
from paris_halles_mesh import CLOSE, FAR, GLASS, IRON, TRIM, WOOD, Mesh
from paris_industrial import CLEAR, lathe
from paris_librairies import COLORS
from paris_montorgueil import MarketGround
from paris_montorgueil_marche import BRASS, INK, LIGHT, MILK, _bistrot, _letters

IVORY = (0, (240, 234, 217))
COCOA = (48, (71, 49, 42))
ORANGE = (0, (244, 114, 42))
BLUE = (48, (45, 69, 101))
GOLD = (48, (224, 166, 63))
GREEN = (48, (32, 63, 52))
RED = (48, (142, 40, 39))
PURPLE = (48, (60, 39, 57))
# OSM node, title, X, Z, facade normal, clear bay width and paint.
# The first three entries follow three faces of the same brasserie.
SITES = (
    (681293880, "FLORIDA", 4133.8, -682.4, 0.09334071, 0.99563423, 6.35, GREEN),
    (681293880, "FLORIDA", 4137.7, -685.85, 0.97618706, 0.21693046, 6.29, GREEN),
    (681293880, "FLORIDA", 4128.7, -686.65, -0.99716412, 0.07525767, 4.52, GREEN),
    (
        7995599873,
        "JACK GOMME",
        4121.5953,
        -698.0152,
        -0.91915223,
        0.39390250,
        5.08,
        IVORY,
    ),
    (
        681293905,
        "DÉCO RELIEF",
        4119.4279,
        -703.0729,
        -0.91915223,
        0.39390250,
        5.18,
        COCOA,
    ),
    (7995599798, "JACADI", 4117.2597, -708.1323, -0.91915223, 0.39390250, 5.05, BLUE),
    (
        10814975648,
        "DES PETITS HAUTS",
        4112.1358,
        -720.0882,
        -0.91914683,
        0.39391509,
        4.94,
        IVORY,
    ),
    (
        7995599787,
        "LES BEAUX QUARTIERS",
        4095.6666,
        -719.0633,
        0.93969587,
        -0.34201122,
        4.92,
        INK,
    ),
    (
        10005223529,
        "VOGUE OPTIQUE",
        4093.8707,
        -723.9978,
        0.93969587,
        -0.34201122,
        4.91,
        PURPLE,
    ),
    (
        10089952617,
        "NAT ET NIN",
        4107.4053,
        -731.1255,
        -0.91913132,
        0.39395129,
        4.84,
        IVORY,
    ),
    (
        5955313737,
        "PRESTO FRESCO",
        4103.4929,
        -741.6671,
        -0.94311733,
        0.33246007,
        4.86,
        GOLD,
    ),
    (9671243194, "MOKUBA", 4095.8268, -763.0369, -0.94156493, 0.33683152, 5.09, IVORY),
)
AWNINGS = {
    9511: "673c11fcd9792b0a02e80883938c3447017f2ef36a007004d19876b1efe55f6a",
    11674: "766f6d67525aca80a378189b86d815912c5b99f602a3b1e16cb34001c8feffc7",
}


def _strip_generic_blinds(root, patch):
    matched = set()
    for i, layer, detail, size, _, m in nearby(
        root, (4128, -690, 4140, -680), include_relief=False
    ):
        if i not in AWNINGS:
            continue
        take = [2, 3, 18, 19]
        if layer != 2 or hashlib.sha256(m[take]).hexdigest() != AWNINGS[i]:
            raise ValueError(f"Check the Florida corner fittings in block {i}")
        patch.replace(i, len(m), size, layer, detail, np.delete(m, take, axis=0))
        matched.add(i)
    if matched != set(AWNINGS):
        raise ValueError("Both original awning blocks are required")


def _florida(g, half, index):
    # Recessed glass doors between dark-green folding panels. Keep the
    # centre clear all the way from the street to each pair of doors.
    g.box(0.012, -half, 0.057, half, 0, 3.55, GREEN)
    g.wall((0.064, half - 0.054), (0.064, -half + 0.054), 0.164, 2.77, GLASS)
    for z in (-half + 0.081, -half * 0.56, -0.634, 0, 0.634, half * 0.56, half - 0.081):
        g.box(0.06, z - 0.036, 0.175, z + 0.036, 0, 2.81, GREEN)
        _card(g, 0.181, z, 1.43, 0.013, 2.415, BRASS)
    for z in (-0.084, 0.084):
        g.box(0.07, z - 0.018, 0.224, z + 0.018, 0.891, 1.318, BRASS, TRIM)
    for side in (-1, 1):
        a, b = sorted((side * 0.641, side * (half - 0.04)))
        g.box(0.041, a, 0.165, b, 0, 0.485, GREEN)
        g.box(0.054, a, 0.186, b, 0.459, 0.494, BRASS, TRIM)
        z = side * half * 0.772
        g.box(0.041, z - 0.202, 0.087, z + 0.202, 0.964, 1.532, WOOD, TRIM)
        _card(g, 0.094, z, 1.25, 0.354, 0.527, MILK)
        _letters(g, "MENU", 0.101, z, 1.404, 0.281, 0.014, TRIM, INK)
        for i in range(5):
            _card(g, 0.103, z, 1.313 - i * 0.056, 0.204 + 0.035 * (i % 2), 0.011, COCOA)
    # Double fascia with cream canvas, thin edging, warm bulbs and
    # bracketed top lights. Keep the original sub-3m street clearance.
    g.box(0.021, -half, 0.191, half, 2.713, 3.71, COCOA, bottom=True)
    for h in (3.009, 3.626):
        g.wall((0.201, half), (0.201, -half), h, h + 0.029, BRASS, CLOSE)
    _letters(g, "FLORIDA", 0.211, 0, 3.316, half * 1.35, 0.087, CLOSE, IVORY)
    depth = (1.68, 1.45, 0.99)[index]
    g.quad(
        (0.135, half, 2.953),
        (0.135, -half, 2.953),
        (depth, -half, 2.583),
        (depth, half, 2.583),
        IVORY,
    )
    g.wall((depth, half), (depth, -half), 2.333, 2.583, IVORY)
    _card(g, depth + 0.008, 0, 2.371, 2 * half, 0.022, COCOA)
    _letters(g, "FLORIDA", depth + 0.012, 0, 2.484, 1.537, 0.031, TRIM, GREEN)
    for s in (-1, 1):
        z = s * (half - 0.095)
        g.beam((0.104, z, 2.137), (depth - 0.042, z, 2.558), 0.043, GREEN, FAR)
        g.beam((0.165, z, 3.649), (0.543, z, 3.806), 0.031, IRON, FAR)
        lathe(g, 0.534, z, [(3.678, 0.096), (3.794, 0.041)], COCOA, FAR, 8)
        lathe(g, 0.534, z, [(3.66, 0.081), (3.681, 0.081)], LIGHT, TRIM, 8, True)
        if index < 2:
            a, b = sorted((s * 0.745, s * (half - 0.115)))
            _bistrot(g, 2 + index, a, b, 1.42, RED)
    for z in (-1.6, -0.84, 0, 0.84, 1.6):
        g.beam((0.335, z, 2.669), (0.335, z, 2.917), 0.015, IRON, TRIM)
        lathe(
            g,
            0.335,
            z,
            [(2.523, 0.029), (2.587, 0.075), (2.684, 0.045)],
            LIGHT,
            TRIM,
            6,
            True,
        )
    if index == 2:
        # A street plate visible from the bend at rue de Turbigo.
        z = half - 0.553
        for u, w, h, mat in (
            (0.079, 1.075, 0.612, GREEN),
            (0.087, 0.994, 0.538, IVORY),
            (0.095, 0.959, 0.515, BLUE),
        ):
            _card(g, u, z, 4.176, w, h, mat)
        _letters(g, "RUE", 0.108, z, 4.285, 0.42, 0.026, TRIM, IVORY)
        _letters(g, "MONTMARTRE", 0.108, z, 4.076, 0.889, 0.023, TRIM, IVORY)


def _corner(g, levels):
    # Join the oblique wall planes and carry the two sloping canopies
    # around the corner. Their eaves differ by the actual local pavement grade.
    def edge(i, u, y):
        _, _, x, z, nx, nz, width, _ = SITES[i]
        v = width * (i - 0.5)
        return x + nx * u - nz * v, z + nz * u + nx * v, levels[i] + y

    for u, low, high, paint in (
        (0.058, 0, 2.743, GREEN),
        (0.19, 2.713, 3.71, COCOA),
        (0.202, 3.009, 3.038, BRASS),
        (0.202, 3.626, 3.655, BRASS),
    ):
        g.quad(
            edge(0, u, low), edge(1, u, low), edge(1, u, high), edge(0, u, high), paint
        )
    g.quad(
        edge(0, 0.135, 2.953),
        edge(1, 0.135, 2.953),
        edge(1, 1.45, 2.583),
        edge(0, 1.68, 2.583),
        IVORY,
    )
    for d, low, high, mat in ((0, 2.333, 2.583, IVORY), (0.008, 2.360, 2.382, COCOA)):
        g.quad(
            edge(0, 1.68 + d, low),
            edge(1, 1.45 + d, low),
            edge(1, 1.45 + d, high),
            edge(0, 1.68 + d, high),
            mat,
        )


def _handbags(g, a, b, bright):
    for row, h in enumerate((0.612, 1.222, 1.832)):
        g.box(0.048, a, 0.312, b, h - 0.037, h, MILK, TRIM, bottom=True)
        for i in range(5):
            z = a + (i + 0.5) * (b - a) * 0.2
            k = 5 * row + i + 3 * int(bright)
            material = (0, COLORS[k * 7 % 10])
            w = 0.156 + 0.024 * (k % 4)
            top = h + 0.227 + 0.032 * ((i + row) % 3)
            g.box(0.114, z - w, 0.251, z + w, h, top, material, TRIM)
            _card(g, 0.257, z, top - 0.084, w * 1.78, 0.013, BRASS)
            _card(g, 0.263, z, top - 0.095, 0.043, 0.039, BRASS)
            g.strips(
                [
                    (0.19, z + 0.091 * cos(pi * j / 6), top + 0.125 * sin(pi * j / 6))
                    for j in range(7)
                ],
                0.018,
                material,
                TRIM,
            )


def _ribbon(g, a, b):
    # Alternating ribbons hang in a continuous colour run. Reels are
    # supported by the shelf, clear of the street-facing glass.
    for i in range(24):
        z = a + (b - a) * (i + 0.5) / 24
        _card(g, 0.101, z, 1.68, (b - a) / 28, 1.81, (0, COLORS[i // 2 % 10]))
        for h in (0.551, 0.934):
            lathe(
                g,
                0.222,
                z,
                [(h, 0.059), (h + 0.17, 0.059)],
                (0, COLORS[(i + int(h * 10)) % 10]),
                TRIM,
                8,
                True,
            )
            _card(g, 0.286, z, h + 0.086, 0.102, 0.049, MILK)
    for h in (0.517, 0.9):
        g.box(0.037, a, 0.321, b, h, h + 0.034, INK, TRIM)


def _patisserie(g, a, b):
    for j in range(3):
        h = 0.622 + 0.541 * j
        g.box(0.047, a, 0.312, b, h - 0.031, h, MILK, TRIM)
        for i in range(7):
            z = a + (i + 0.5) * (b - a) / 7
            scale = 0.78 + 0.109 * ((j + i) % 3)
            lathe(
                g,
                0.191,
                z,
                [
                    (h, 0.08 * scale),
                    (h + 0.131 * scale, 0.128),
                    (h + 0.161 * scale, 0.129),
                ],
                BRASS if i % 2 else IVORY,
                TRIM,
                9,
            )
            lathe(
                g,
                0.191,
                z,
                [(h + 0.167 * scale, 0.129), (h + 0.059, 0.063)],
                COCOA,
                TRIM,
                9,
            )
            if j < 2:
                g.box(
                    0.045,
                    z - 0.125,
                    0.062,
                    z + 0.125,
                    h + 0.189,
                    h + 0.386,
                    (0, COLORS[(i * 3 + j) % 10]),
                    TRIM,
                )


def _outfits(g, a, b, small):
    for i in range(3):
        z = a + (i + 0.5) * (b - a) / 3
        y = 1.31 if small else 1.516
        h = 0.357 if small else 0.521
        _card(g, 0.141, z, 1.023, 0.033, 1.325, BRASS)
        g.box(0.069, z - 0.26, 0.281, z + 0.26, 0.372, 0.444, WOOD, TRIM)
        paint = (RED, IVORY, BLUE)[i] if small else ((0, COLORS[1 + i * 3]))
        g.quad(
            (0.214, z - 0.295, y - h),
            (0.214, z + 0.295, y - h),
            (0.214, z + 0.21, y + 0.218),
            (0.214, z - 0.21, y + 0.218),
            paint,
            TRIM,
        )
        for s in (-1, 1):
            g.quad(
                (0.214, z + s * 0.195, y + 0.21),
                (0.214, z + s * 0.352, y + 0.081),
                (0.214, z + s * 0.317, y - 0.093),
                (0.214, z + s * 0.18, y + 0.013),
                paint,
                TRIM,
            )
        _card(g, 0.224, z, y - 0.136, 0.453, 0.047, BRASS)
        for r in range(3):
            _card(g, 0.223, z, y + 0.144 - 0.082 * r, 0.022, 0.023, INK)
        lathe(
            g,
            0.177,
            z,
            [(y + 0.182, 0.071), (y + 0.257, 0.081), (y + 0.275, 0.063)],
            WOOD,
            TRIM,
            7,
            True,
        )


def _front(g, name, half, paint, seed):
    # Real display volumes sit between the measured wall and a closed pane.
    door = half - 0.605 if seed % 2 else 0.605 - half
    a, b = sorted((door - np.sign(door) * 0.512, -np.sign(door) * (half - 0.103)))
    g.box(0.013, -half, 0.044, half, 0, 3.419, paint)
    g.wall(
        (0.053, b),
        (0.053, a),
        0.296,
        2.872,
        MILK if name != "JACADI" else (0, (178, 142, 108)),
    )
    g.wall((0.341, b), (0.341, a), 0.281, 2.934, CLEAR)
    g.wall((0.148, door + 0.462), (0.148, door - 0.462), 0.051, 2.934, GLASS)
    for z in (-half + 0.058, half - 0.058, door - np.sign(door) * 0.492):
        g.box(0.026, z - 0.057, 0.397, z + 0.057, 0, 2.926, paint)
    g.box(0.031, a, 0.38, b, 0, 0.389, paint)
    g.box(0.042, a, 0.426, b, 0.373, 0.414, BRASS)
    g.box(0.132, door - 0.465, 0.331, door + 0.465, 2.276, 2.36, paint)
    z = door - np.sign(door) * 0.316
    g.box(0.144, z - 0.019, 0.263, z + 0.019, 0.91, 1.254, BRASS, TRIM)
    g.box(0.051, a, 0.299, b, 2.628, 2.705, LIGHT, TRIM, bottom=True)
    fascia = {"PRESTO FRESCO": BLUE, "MOKUBA": COCOA}.get(name, paint)
    ink = {"DÉCO RELIEF": ORANGE, "PRESTO FRESCO": MILK}.get(
        name, INK if fascia == IVORY else IVORY
    )
    g.box(0.014, -half, 0.407, half, 2.863, 3.512, fascia, bottom=True)
    g.box(0.015, -half, 0.459, half, 3.482, 3.552, paint)
    _letters(g, name, 0.42, 0, 3.166, 2 * half - 0.414, 0.065, CLOSE, ink)
    if name in ("JACK GOMME", "NAT ET NIN"):
        _handbags(g, a, b, name == "NAT ET NIN")
    elif name == "DÉCO RELIEF":
        _patisserie(g, a, b)
    elif name == "MOKUBA":
        _ribbon(g, a, b)
    elif name in ("JACADI", "DES PETITS HAUTS"):
        _outfits(g, a, b, name == "JACADI")
        g.box(0.314, a, 0.368, b, 2.327, 2.376, paint)
        for j in range(1, 10):
            z = a + j * (b - a) / 10
            _card(g, 0.358, z, 2.622, 0.033, 0.518, paint)
    elif name == "PRESTO FRESCO":
        for i in range(4):
            z = a + (b - a) * (i + 0.5) / 4
            if i:
                _card(g, 0.358, z - (b - a) / 8, 1.626, 0.055, 2.46, paint)
            g.box(0.049, z - 0.223, 0.163, z + 0.223, 0.497, 1.084, BLUE, TRIM)
            _card(g, 0.171, z, 0.805, 0.374, 0.486, MILK)
            for j in range(5):
                _card(
                    g, 0.179, z, 0.954 - 0.074 * j, 0.264 - 0.067 * (j % 2), 0.012, INK
                )
            for j in range(2):
                v = z + (j - 0.5) * 0.263
                lathe(
                    g,
                    0.208,
                    v,
                    [(1.085, 0.087), (1.414, 0.078), (1.513, 0.025), (1.632, 0.025)],
                    GREEN if i % 2 else RED,
                    TRIM,
                    9,
                    True,
                )
                _card(g, 0.296, v, 1.253, 0.138, 0.14, IVORY)
            lathe(g, 0.221, z, [(2.003, 0.129), (2.164, 0.052)], LIGHT, TRIM, 8, True)
            _card(g, 0.213, z, 2.392, 0.021, 0.473, BRASS)
        for h in (2.919, 3.392):
            _card(g, 0.427, 0, h, 2 * half - 0.075, 0.026, BRASS)
        _letters(g, "TRATTORIA", 0.419, 0, 3.432, 1.40, 0.018, TRIM, MILK)
    else:
        # Reuse the arcade cabinet for eyeglasses and framed prints.
        case = Mesh(lambda p: p)
        kind = "optics" if name == "VOGUE OPTIQUE" else "art"
        _display(case, kind, a, b, seed)
        for reach, faces in case.batches.items():
            for pts, *tail in faces:
                p = np.array(pts)
                p[:, 0] = 0.323 + p[:, 0] * 0.726
                g.batches[reach].append((p, *tail))


def build(root, patch):
    _strip_generic_blinds(root, patch)
    ground = MarketGround(
        [
            patch.terrain(i, s, b, m)[-1]
            for i, l, _, s, b, m in nearby(
                root, (4080, -780, 4141, -668), include_relief=False
            )
            if l == 0
        ]
    )
    out = Mesh(lambda p: p)
    levels = []
    for i, (_, name, x, z, nx, nz, width, paint) in enumerate(SITES):
        xy = np.array([x, z])
        frame = np.array([[nx, nz], [-nz, nx]])
        g = Mesh(lambda p: p)
        if name == "FLORIDA":
            _florida(g, width / 2, i)
        else:
            _front(g, name, width / 2, paint, i)
        # Match the apron at sill and chair feet while keeping signs level.
        level = ground(*(xy + 0.33 * frame[0]))
        levels.append(level)
        for reach, faces in g.batches.items():
            p = np.array([pts for pts, *_ in faces], float)
            p[:, :, :2] = xy + p[:, :, :2] @ frame
            h = p[:, :, 2]
            lower = h < 0.39
            if lower.any():
                h[lower] += (ground.sample(p[:, :, :2][lower]) - level - 0.018) * (
                    1 - h[lower] / 0.39
                )
            h += level
            out.batches[reach].extend(
                (pts, *entry[1:]) for pts, entry in zip(p, faces, strict=True)
            )
    _corner(out, levels)
    patch.add(out, limit=2100)
