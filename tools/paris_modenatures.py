"""Cook Paris facade elevations from shipped IKS3/IKF1 surveys. No network."""

import argparse
import hashlib
import struct
import tempfile
import zlib
from pathlib import Path

import numpy as np
from paris_architecture import (
    BOX,
    BRASS,
    EDGE,
    FINE,
    INDEX,
    RAILING,
    ROOT,
    STONE,
    STREET,
    VERTEX,
    Geometry,
    frame,
    pack,
    survey,
    unit,
)

CHALK = (8, (222, 215, 201))
SHADE = (8, (177, 162, 136))
FRAME = (0, (187, 184, 169))

# Same distribution chunks as metro.iks. The loader still reads one IKA1.
PART_BYTES = 11_520_000
# The CMake reassembler accepts two-digit suffixes .part00 through .part99.
MAX_PARTS = 100
TRIM_PATH = ROOT / "modenatures.ikd"


def window_trim(g, x, lo, hi, half, detail):
    # Splayed frame, leaving the underlying photograph / glass shader visible.
    for sign in (-1, 1):
        p = x + sign * (half + 0.071)
        g.box((p, (hi + lo) / 2, 0.044), (0.143, hi - lo, 0.102), STONE, detail)
        g.box(
            (p + sign * 0.055, (hi + lo) / 2, 0.102),
            (0.041, hi - lo, 0.042),
            EDGE,
            FINE,
        )
    g.box((x, hi + 0.057, 0.053), (half * 2 + 0.32, 0.114, 0.125), STONE, detail)
    g.box((x, lo - 0.067, 0.107), (half * 2 + 0.44, 0.134, 0.24), EDGE, detail)


def balcony(g, left, right, y, depth):
    x = (left + right) * 0.5
    width = right - left
    g.profile(
        left,
        right,
        [
            (y - 0.22, 0.085),
            (y - 0.189, depth - 0.08),
            (y - 0.132, depth + 0.025),
            (y - 0.055, depth + 0.025),
            (y, depth),
            (y, -0.012),
        ],
        EDGE,
        STREET,
    )
    z = depth - 0.062
    for h, t in ((0.09, 0.043), (0.795, 0.033), (0.935, 0.068)):
        g.box((x, y + h, z), (width - 0.07, t, t + 0.018), RAILING, STREET)
        for end in (left + 0.04, right - 0.04):
            g.box((end, y + h, z * 0.5), (t + 0.014, t, z), RAILING, STREET)
    for end in (left + 0.04, right - 0.04):
        for d in np.linspace(0.035, z, 5):
            g.box((end, y + 0.468, d), (0.041, 0.936, 0.04), RAILING, STREET)
    panels = round(width / 1.49)
    step = (width - 0.08) / panels
    for j in range(panels):
        centre = left + 0.04 + (j + 0.5) * step
        if j:
            g.box(
                (centre - step * 0.5, y + 0.467, z),
                (0.057, 0.934, 0.067),
                RAILING,
                STREET,
            )
        # Rhombus flanked by pickets. Keep a single continuous handrail.
        for sign in (-1, 1):
            for m in (-1, 1):
                g.bar(
                    (centre + 0.245 * sign, y + 0.44, z),
                    (centre, y + 0.44 + m * 0.343, z),
                    0.037,
                    0.038,
                    RAILING,
                    FINE,
                )
            for u in (0.34, 0.50, 0.65):
                if u < step / 2 - 0.05:
                    g.box(
                        (centre + sign * u, y + 0.44, z),
                        (0.035, 0.68, 0.038),
                        RAILING,
                        FINE,
                    )
        # Tie the brass boss into the two horizontal rails through the diamond.
        # The iron sits behind both faces of the boss and inside the top rail.
        g.box((centre, y + 0.44, z), (0.026, 0.710, 0.024), RAILING, FINE)
        g.box((centre, y + 0.44, z), (0.082, 0.082, 0.054), BRASS, FINE)


def haussmann(g, w, h):
    pitch = w / 18
    g.profile(
        0.02,
        w - 0.02,
        [
            (6 * h - 0.50, 0.13),
            (6 * h - 0.39, 0.31),
            (6 * h - 0.24, 0.34),
            (6 * h - 0.18, 0.55),
            (6 * h - 0.05, 0.56),
            (6 * h, 0.46),
            (6 * h, -0.012),
        ],
        EDGE,
        STREET,
    )
    for floor in range(1, 6):
        base = floor * h
        mid = base + 0.5 * h
        half = 0.216 * pitch
        lo, hi = mid - 0.339 * h, mid + 0.339 * h
        if floor in (2, 5):
            balcony(g, 0.26, w - 0.26, base + 0.355, 0.86 if floor == 2 else 0.67)
        else:
            g.box((w / 2, base, 0.061), (w - 0.13, 0.146, 0.148), EDGE, STREET)
        for j in range(18):
            x = (j + 0.5) * pitch
            window_trim(g, x, lo, hi, half, STREET)
            g.box((x, mid, 0.031), (0.068, hi - lo, 0.075), FRAME, FINE)
            g.box((x, mid + h * 0.127, 0.046), (2 * half, 0.061, 0.092), FRAME, FINE)
            if floor in (2, 3, 4):
                g.profile(
                    x - half - 0.31,
                    x + half + 0.31,
                    [
                        (hi + 0.14, 0.129),
                        (hi + 0.211, 0.243),
                        (hi + 0.267, 0.292),
                        (hi + 0.337, 0.292),
                        (hi + 0.337, -0.012),
                    ],
                    CHALK,
                    STREET,
                )
                g.box((x, hi + 0.089, 0.127), (0.202, 0.28, 0.085), EDGE, FINE)
            if floor not in (2, 5):
                # Small guard in front of low sills, clear of the glass.
                for dy in (0.05, 0.58):
                    g.box(
                        (x, lo + dy, 0.213),
                        (2 * half + 0.15, 0.048, 0.057),
                        RAILING,
                        FINE,
                    )
                for dx in np.linspace(-half - 0.048, half + 0.048, 9):
                    g.box(
                        (x + dx, lo + 0.31, 0.213), (0.034, 0.557, 0.036), RAILING, FINE
                    )
            if j < 17:
                u = x + pitch * 0.5
                if floor == 1 or j in (0, 5, 7, 9, 11, 16):
                    g.box((u, mid, 0.036), (0.536, h - 0.152, 0.104), STONE, STREET)
                    g.box(
                        (u, base + h - 0.327, 0.108),
                        (0.638, 0.171, 0.218),
                        EDGE,
                        STREET,
                    )
                if floor in (1, 4):
                    g.box(
                        (u, base + h - 0.045, 0.254), (0.285, 0.48, 0.56), SHADE, STREET
                    )
                    g.box(
                        (u, base + h + 0.047, 0.336), (0.34, 0.168, 0.707), EDGE, STREET
                    )
            if floor == 5:
                for dx in (-0.99, 0, 0.99):
                    g.box(
                        (x + dx, 6 * h - 0.46, 0.18), (0.183, 0.224, 0.403), CHALK, FINE
                    )


# Inside edges of each opening in the rectified 500 x 390 Panoramax previews
# (left, right, head, sill). The photo already includes shutters; a second
# projecting pair exposes duplicates from oblique views, notably on layer 18.
OPENINGS = {
    18: (
        (
            (25, 85, 286, 373),
            (149, 215, 285, 373),
            (280, 345, 283, 373),
            (410, 471, 280, 372),
        ),
        (
            (25, 67, 133, 214),
            (158, 200, 131, 212),
            (292, 334, 129, 210),
            (428, 468, 126, 207),
        ),
    ),
    19: (
        (
            (24, 78, 284, 373),
            (154, 209, 284, 373),
            (285, 339, 282, 373),
            (415, 469, 281, 372),
        ),
        (
            (24, 65, 128, 214),
            (156, 200, 126, 211),
            (291, 333, 124, 209),
            (425, 468, 122, 207),
        ),
    ),
    20: (
        ((41, 110, 284, 373), (212, 282, 282, 373), (384, 453, 280, 372)),
        ((39, 96, 124, 210), (218, 276, 121, 206), (399, 454, 119, 204)),
    ),
    21: (
        (
            (24, 79, 284, 373),
            (156, 210, 282, 373),
            (285, 342, 282, 373),
            (419, 472, 279, 372),
        ),
        (
            (23, 71, 118, 207),
            (159, 207, 117, 207),
            (291, 337, 117, 207),
            (425, 473, 117, 207),
        ),
    ),
}


def rivoli(g, w, h, layer):
    for upper, row in enumerate(OPENINGS[layer]):
        for left, right, top, bottom in row:
            x = (left + right) * w / 1000
            half = (right - left) * w / 1000
            lo, hi = h * (1 - bottom / 390), h * (1 - top / 390)
            window_trim(g, x, lo, hi, half, FINE)
            if upper:
                for dy in (0.08, 0.68):
                    g.box(
                        (x, lo + dy, 0.205),
                        (2 * half + 0.086, 0.055, 0.058),
                        RAILING,
                        FINE,
                    )
                    for side in (-1, 1):
                        g.box(
                            (x + side * (half + 0.02), lo + dy, 0.13),
                            (0.044, 0.055, 0.15),
                            RAILING,
                            FINE,
                        )
                for dx in np.linspace(-half, half, 9):
                    g.box(
                        (x + dx, lo + 0.375, 0.205),
                        (0.037, 0.616, 0.039),
                        RAILING,
                        FINE,
                    )


# IKS3 wall anchors in local metres. Endpoints are ordered along increasing U.
# Columns: first lower corner x,z, last lower corner x,z, pattern, bays, floors,
# first level with relief, palette. Ground-floor fronts and existing level-two
# and attic balcony slabs and iron masks are left untouched.
QUARTER = (
    # Rue Montorgueil. Keep the market signs clear on the first floor.
    (4147.9, -730.705, 4150.7, -744.205, 18, 5, 5, 2, "plaster"),
    (4173.1, -795.305, 4170.3, -783.505, 1, 4, 7, 2, "pediment"),
    # Two neighbouring houses on rue Montmartre, with staggered storeys.
    (4060.9, -816.205, 4058.0, -824.405, 1, 3, 5, 1, "ivory"),
    (4058.0, -824.405, 4054.7, -833.905, 1, 3, 6, 1, "ochre"),
    # Rue Rambuteau, Canopée then Quincampoix.
    (4154.1, -634.905, 4164.584, -631.146, 1, 3, 6, 1, "ribbon"),
    (4164.584, -631.146, 4174.182, -627.706, 1, 3, 6, 1, "loggia"),
    (4174.182, -627.706, 4186.613, -623.249, 1, 4, 6, 1, "loggia"),
    (4451.0, -534.505, 4474.8, -526.105, 17, 8, 6, 1, "cream"),
)

# Dressed stone, drip moulding and painted wood.
FINISH = {
    "plaster": ((218, 204, 184), (228, 218, 198), (230, 229, 218)),
    "pediment": ((220, 207, 181), (238, 225, 203), (231, 228, 217)),
    "ivory": ((235, 227, 210), (245, 237, 220), (235, 235, 228)),
    "ochre": ((218, 189, 154), (235, 213, 184), (223, 219, 211)),
    "cream": ((221, 213, 192), (240, 231, 210), (234, 229, 216)),
}


def wall_noise(tag):
    # Mirror parisNoise in paris_render.hpp. The mask is constant per bay.
    return (52.982 * ((tag @ [0.06711, 0.005837]) % 1.0)) % 1.0


def cut_stone(g, x, lo, hi, foot, head, material, reach=STREET):
    """Closed ashlar with separate (width, projection) at foot and head."""
    dx, dy, dz = BOX.transpose(2, 0, 1)
    top = dy + 0.5
    width = foot[0] + (head[0] - foot[0]) * top
    depth = foot[1] + (head[1] - foot[1]) * top
    faces = np.stack(
        (x + dx * width, lo + top * (hi - lo), (dz + 0.5) * (depth + 0.012) - 0.012),
        axis=-1,
    )
    g.add(faces, material, reach)


def joinery(g, x, lo, hi, half, material):
    # Leave the glass visible. Recess the rails slightly
    # behind the stiles, with housed ends to avoid coplanar faces.
    stile = 0.044
    rail = 0.052
    for sign in (-1, 1):
        g.box(
            (x + sign * (half - stile / 2), (hi + lo) / 2, 0.022),
            (stile, hi - lo, 0.061),
            material,
            FINE,
        )
    centres = [lo + rail / 2 + 0.003, hi - rail / 2 - 0.003]
    for y in centres:
        g.box((x, y, 0.019), (2 * (half - stile + 0.006), rail, 0.05), material, FINE)


def canopy(g, width, h, first, floors, bays, half, drop, recessed):
    """North side of rue Rambuteau opposite the Canopée.

    Panoramax a0a9f255-dbd7-45fb-b1a1-20e5ea9ee202 and
    6abf4472-d2cd-458b-90c1-8f7d3b12407e, visual references only.
    Keep the IKS3 glazing for reflections and night lights. The opaque
    spandrels cover the procedural shutters, stone trim and window guards.
    """
    pitch = width / bays
    # The panels already have geometric joints. Material 8 would stamp
    # staggered limestone courses over them and the projecting surrounds.
    aluminium = (32, (44, 49, 53))
    reveal = (32, (68, 72, 76))
    grout = (0, (151, 139, 127))
    rose = (0, (203, 183, 170))
    panels = [rose, (0, (198, 180, 166)), (0, (207, 187, 174))]
    cap = (32, (134, 135, 137))

    def slab(left, right, low, high, depth, material, reach=STREET, back=-0.009):
        g.box(
            ((left + right) / 2, (low + high) / 2, (back + depth) / 2),
            (right - left, high - low, depth - back),
            material,
            reach,
        )
        return g.batches[reach][-1][0]

    def dress(low, high, roof=False, rows=1):
        # The reveal behind each open joint hides the old decorative mask.
        # Taper the top course to the surveyed roof without tilting the glass.
        def fit(faces):
            if roof:
                top = faces[:, :, 1] > (low + high) / 2
                faces[:, :, 1][top] -= drop * (1 - faces[:, :, 0][top] / width)

        fit(slab(0.005, width - 0.005, low, high, 0.026, grout))
        step = pitch / 3
        row_height = (high - low) / rows
        for row in range(rows):
            for j in range(3 * bays):
                fit(
                    slab(
                        step * j + 0.009,
                        step * (j + 1) - 0.009,
                        low + row * row_height + 0.008,
                        low + (row + 1) * row_height - 0.008,
                        0.079,
                        panels[(j + j // 3 + row) % 3],
                        back=0.015,
                    )
                )

    def loggia(low, high):
        # Keep the entire shopfront open below the surveyed first-floor seam.
        slab(0.016, width - 0.016, low + 0.004, low + 0.155, 0.519, rose)
        slab(0.022, width - 0.022, high - 0.16, high - 0.008, 0.51, rose)
        for k in range(bays + 1):
            u = k * pitch
            slab(
                max(0.023, u - 0.13),
                min(width - 0.023, u + 0.13),
                low + 0.139,
                high - 0.14,
                0.487,
                rose,
            )
        for j in range(bays):
            left, right = j * pitch + 0.10, (j + 1) * pitch - 0.10
            # Opaque dark metal parapet with a recessed infill and open top.
            slab(left, right, low + 0.217, low + 0.823, 0.415, reveal, back=0.382)
            for y in (0.212, 0.824, 1.066):
                slab(
                    left - 0.013,
                    right + 0.013,
                    low + y - 0.025,
                    low + y + 0.025,
                    0.454,
                    aluminium,
                    back=0.374,
                )
            for u in np.linspace(left + 0.055, right - 0.055, 4):
                slab(
                    u - 0.024,
                    u + 0.024,
                    low + 0.144,
                    low + 1.054,
                    0.441,
                    aluminium,
                    back=0.388,
                )

    y = first * h + 0.002
    for level in range(first, floors):
        mid = (level + 0.5) * h
        loge = recessed and level == first
        bow = recessed and level == floors - 1
        lo, hi = mid - 0.139 * h, mid + (0.291 if bow or loge else 0.247) * h
        # The sill starts just above parisWall's painted rail at -.159.
        dress(y, lo, rows=1 if level == first else 2)
        if loge:
            loggia(level * h, (level + 1) * h)
        y = hi
        edge = 0.244 if bow else 0.113
        # Only the glazed oriel on the top storey has a continuous rail.
        # The different heights on either side meet a stone jamb, never a
        # row of glass interrupted by the neighbouring storey's spandrel.
        for j in range(1 if bow else bays):
            a = 0.009 if bow else j * pitch + 0.157 * pitch
            b = width - 0.009 if bow else (j + 1) * pitch - 0.157 * pitch
            slab(a, b, lo - 0.047, lo + 0.048, edge, aluminium)
            slab(a + 0.002, b - 0.002, hi - 0.048, hi + 0.032, edge - 0.005, aluminium)
        # Recessed ribbon windows with anthracite caps. Keep the centre
        # mullion and transom on their original UVs at every elevation.
        for j in range(bays):
            x = (j + 0.5) * pitch
            proj = 0.074
            slab(
                x - 0.012 * pitch,
                x + 0.012 * pitch,
                lo + 0.02,
                hi - 0.02,
                proj,
                aluminium,
            )
            transom = mid + 0.127 * h
            slab(
                x - half,
                x + half,
                transom - 0.011 * h,
                transom + 0.011 * h,
                proj + 0.008,
                aluminium,
            )
            for side in (-1, 1):
                left, right = sorted(
                    (x + side * (half - 0.013), x + side * (0.5 * pitch - 0.005))
                )
                # Join neighbouring bays with a deliberate recessed seam.
                wing = slab(left, right, lo - 0.004, hi + 0.005, 0.046, reveal)
                if not bow:
                    # Flush stone returns between windows, independent of
                    # the survey's procedural painted window surrounds.
                    edges = sorted((x + side * 0.343 * pitch, x + side * (0.5 * pitch - 0.009)))
                    slab(*edges, lo - 0.002, hi + 0.003, 0.081, rose, back=0.034)
                if bow:
                    front = wing[:, :, 2] > 0
                    distance = abs(wing[:, :, 0][front] - x)
                    wing[:, :, 2][front] += (
                        0.144 * (0.5 * pitch - distance) / (0.5 * pitch - half + 0.013)
                    )
                u = x + side * half
                slab(
                    u - 0.039,
                    u + 0.039,
                    lo + 0.016,
                    hi - 0.016,
                    0.21 if bow else 0.083,
                    aluminium,
                )
                u = x + side * 0.355 * pitch
                slab(
                    u - 0.016,
                    u + 0.016,
                    lo + 0.033,
                    hi - 0.033,
                    0.131 if bow else 0.062,
                    aluminium,
                    FINE,
                )
        if bow:
            for j in range(1, bays):
                u = j * pitch
                slab(u - 0.06, u + 0.06, lo + 0.012, hi - 0.012, 0.096, aluminium)
    dress(y, floors * h - 0.067, roof=True)
    coping = slab(0.01, width - 0.01, floors * h - 0.08, floors * h - 0.004, 0.112, cap)
    coping[:, :, 1] -= drop * (1 - coping[:, :, 0] / width)
    # Continuous returns make the step between surveys legible. Leave
    # both the shop openings and the sloped coping free of overlap.
    for a, b in ((0.006, 0.225), (width - 0.225, width - 0.006)):
        height = floors * h - 0.09 - drop * (1 - a / width)
        slab(a, b, first * h + 0.019, height, 0.273, panels[2])
        slab(a + 0.011, b - 0.011, first * h + 0.025, height - 0.005, 0.299, rose, back=0.221)


def rustication(g, x, y, h, half, stone, lip):
    # No. 15 rue Montorgueil. Raised blocks step out from two continuous
    # piers. The shallow lozenge and rays interpret the central relief.
    for sign in (-1, 1):
        u = x + sign * (half + 0.406)
        g.box((u, y - h / 2, 0.055), (0.27, h - 0.012, 0.15), stone)
        for k in range(7):
            size = 0.352 if k in (0, 6) else 0.303
            g.box(
                (u, y - h + (k + 0.5) * h / 7, 0.142),
                (size, h / 7 - 0.025, 0.082),
                stone,
                FINE,
            )
    g.box((x, y - 0.45, 0.083), (2 * half + 0.21, 0.239, 0.193), stone)
    g.bar(
        (x - 0.068, y - 0.517, 0.196), (x + 0.068, y - 0.381, 0.196), 0.151, 0.062, lip
    )
    for sign in (-1, 1):
        for dy in (-0.05, 0.05):
            g.bar(
                (x + sign * 0.146, y - 0.45 + dy * 0.25, 0.179),
                (x + sign * (half - 0.051), y - 0.45 + dy, 0.179),
                0.041,
                0.039,
                lip,
            )


def window_guard(g, x, mid, lo, h, half, pitch, curved):
    # Register the six uprights to parisWall's grille. The rails curve
    # back to the jambs at No. 15 rue Montorgueil only.
    iron = (32, (42, 44, 46))
    extent = half + 0.034 * pitch

    def curve(u):
        return 0.055 + 0.096 * (1 - (u / extent) ** 2) if curved else 0.086

    bottom, top = lo + 0.034, mid - 0.159 * h
    for y in (bottom, top):
        if not curved:
            g.box((x, y, curve(0)), (2 * extent, 0.047, 0.054), iron, FINE)
            continue
        for k in range(4):
            u = (k - 1.5) * extent * 0.5
            w = extent * 0.5 + 0.004
            faces = BOX * (w, 0.042 + 0.004 * (k % 2), 0.036) + (x + u, y, 0.0)
            faces[:, :, 2] += curve(faces[:, :, 0] - x)
            g.add(faces, iron, FINE)
    for k in (-5, -3, -1, 1, 3, 5):
        u = k * pitch / 26
        g.box(
            (x + u, (bottom + top) / 2, curve(u)),
            (0.031, top - bottom, 0.03),
            iron,
            FINE,
        )


def pediment(g, x, hi, span, stone, lip):
    # No. 40 rue Montorgueil. Four shallow pediments above the main balcony.
    cut_stone(g, x, hi + 0.173, hi + 0.49, (span + 0.136, 0.151), (0.015, 0.151), stone)
    for side in (-1, 1):
        faces = BOX * ((span + 0.184) / 2, 0.063, 0.234) + (
            x + side * (span + 0.184) / 4,
            hi + 0.488,
            0.103,
        )
        faces[:, :, 1] -= 0.319 * abs(faces[:, :, 0] - x) * 2 / (span + 0.184)
        # Mitre the apex. A narrow central cap conceals the joint.
        inside = abs(faces[:, :, 0] - x) < 0.001
        faces[:, :, 0][inside] += side * 0.004
        g.add(faces, lip, STREET)
    g.box((x, hi + 0.483, 0.12), (0.069, 0.083, 0.237), lip)


def montmartre(g, width, h, first, floors, bays, ivory, stone, lip):
    # The lighter frontage has four bays in the reference. Keep three to
    # register the pilasters to the actual IKS3 glazing and ceiling heights.
    shaft, projection = (0.285, 0.112) if ivory else (0.414, 0.176)
    edge = shaft / 2 + 0.055
    low = max(first * h + 0.04, 10.655 - g.origin[1])
    for level in (2, floors - 1, floors):
        # Leave space for the two baked balcony slabs on each wall.
        high = level * h - (0.245 if level == floors else 0.18)
        for j in range(bays + 1):
            x = np.clip(j * width / bays, edge, width - edge)
            g.box(
                (x, (low + high) / 2, (projection - 0.014) / 2),
                (shaft, high - low, projection + 0.014),
                stone,
            )
            for y in (low + 0.079, high - 0.079):
                g.box((x, y, projection), (shaft + 0.093, 0.155, 0.079), lip)
        low = level * h + 0.003
    if ivory:
        count = round(width / 0.249)
        for j in range(count):
            g.box(
                ((j + 0.5) * width / count, floors * h - 0.302, 0.111),
                (0.121, 0.145, 0.248),
                lip,
                FINE,
            )


def reface(g, width, h, first, floors, pitch, bays, half, rise, material):
    # Cover all procedural shutters on the surveyed elevations. Keep the
    # original glass, the street-level shop and the balcony meshes intact.
    low = max(first * h + 0.012, 10.648 - g.origin[1])
    for level in range(first, floors):
        mid = (level + 0.5) * h
        lo, hi = mid - rise, mid + rise
        g.box(
            (width / 2, (low + lo) / 2, 0.012),
            (width - 0.013, lo - low + 0.012, 0.042),
            material,
        )
        for j in range(bays + 1):
            left = max(0.009, j * pitch - pitch / 2 + half - 0.009)
            right = min(width - 0.009, j * pitch + pitch / 2 - half + 0.009)
            g.box(
                ((left + right) / 2, mid, 0.009),
                (right - left, 2 * rise + 0.008, 0.037),
                material,
            )
        low = hi
    top = floors * h - 0.124
    g.box(
        (width / 2, (low + top) / 2, 0.012),
        (width - 0.013, top - low + 0.012, 0.042),
        material,
    )


def quarter_wall(pair, spec):
    t, other = pair
    ax, az, bx, bz, pattern, bays, floors, first, finish = spec
    a, b, c = t["p"].astype(float)
    uv = t["uv"].astype(float)
    width = np.linalg.norm(b - a)
    if not (
        np.allclose([a[0], a[2], b[0], b[2]], [ax, az, bx, bz], atol=0.002, rtol=0.0)
        and np.array_equal(t["id"], [15] * 3)
        and (t["tag"] == pattern).all()
        and a[1] == b[1]
        and np.array_equal(b[[0, 2]], c[[0, 2]])
        and np.array_equal(uv, [[0, uv[0, 1]], [bays, uv[0, 1]], [bays, floors]])
        and uv[0, 1] <= first
    ):
        raise ValueError(f"Unregistered elevation {spec}")
    h = (c[1] - a[1]) / (floors - uv[0, 1])
    y0 = c[1] - h * floors
    pitch = width / bays
    n = unit(np.cross(b - a, c - a))
    if not (
        2.55 < h < 4.2 and 2.7 < pitch < 3.8 and (t["n"] == np.rint(n * 127)).all()
    ):
        raise ValueError(f"Check bay spacing or wall normals {spec}")
    # Reproduce parisWall's per-wall width from the packed tint and normal.
    tag = np.floor(t["rgb"][0, :2].astype(float) * (127.0 / 255.0))
    tag += np.floor(unit(t["n"][0].astype(float))[[0, 2]] * 4.0 + 0.001)
    noise = wall_noise(tag)
    half = pitch * (0.197 if finish == "plaster" else 0.204 + 0.028 * noise)
    rise = h * (0.308 if finish == "plaster" else 0.339)
    g = Geometry([a[0], y0, a[2]], frame(n))
    drop = float(c[1] - other["p"][2, 1])
    if finish in ("ribbon", "loggia"):
        if not (0 < drop <= 0.36 and uv[0, 1] == first):
            raise ValueError(f"Check Canopée roof or shop survey at {spec}")
        canopy(g, width, h, first, floors, bays, half, drop, finish == "loggia")
        result = {}
        g.emit(result)
        return result
    if drop:
        raise ValueError(f"Check slope of roof at {spec}")
    colour, drip, paint = FINISH[finish]
    # The fine window profiles use unjointed stone and painted joinery.
    # A full block texture here cuts straight through capitals and lintels.
    stone, lip, wood = (0, colour), (0, drip), (32, paint)
    span = 2 * (half + 0.044 * pitch)
    g.box((width / 2, h * floors - 0.181, 0.088), (width - 0.12, 0.179, 0.22), stone)
    g.box((width / 2, h * floors - 0.052, 0.141), (width - 0.07, 0.096, 0.32), lip)
    reface(g, width, h, first, floors, pitch, bays, half, rise, stone)
    if finish in ("ivory", "ochre"):
        montmartre(g, width, h, first, floors, bays, finish == "ivory", stone, lip)
    balconies = finish != "plaster" and uv[0, 1] < 0
    for level in range(first, floors):
        mid = h * (level + 0.5)
        lo, hi = mid - rise, mid + rise
        balcony_row = balconies and level in (2, floors - 1)
        if level == 2 and not balconies:
            g.box((width / 2, level * h, 0.065), (width - 0.11, 0.16, 0.166), lip)
        elif level > first and not balcony_row:
            # Thin horizontal string course with an overhanging drip edge.
            g.box((width / 2, level * h - 0.054, 0.043), (width - 0.05, 0.124, 0.122), stone)
            g.box((width / 2, level * h + 0.016, 0.064), (width - 0.048, 0.055, 0.159), lip)
        for j in range(bays):
            x = pitch * (j + 0.5)
            if finish == "plaster":
                window_guard(g, x, mid, lo, h, half, pitch, curved=True)
                if j == bays // 2:
                    rustication(g, x, (level + 1) * h, h, half, stone, lip)
            elif finish == "ivory" and not balcony_row:
                window_guard(g, x, mid, lo, h, half, pitch, curved=False)
            jamb = pitch * 0.044
            for sign in (-1, 1):
                g.box(
                    (x + sign * (half + jamb / 2), mid, 0.029),
                    (jamb + 0.008, 2 * rise, 0.079),
                    stone,
                )
            g.box((x, hi + 0.069, 0.051), (span + 0.04, 0.148, 0.131), stone)
            # An inclined throat below the projecting sill, tied back into
            # the wall. Keep the existing minimum clearance above shops.
            cut_stone(
                g,
                x,
                lo - 0.109,
                lo - 0.037,
                (span - 0.04, 0.081),
                (span + 0.036, 0.156),
                stone,
            )
            g.box((x, lo - 0.022, 0.079), (span + 0.08, 0.054, 0.193), lip)
            joinery(g, x, lo + 0.001, hi - 0.001, half + 0.007, wood)
            # The mullion and transom widths are defined in UV, not metres.
            g.box((x, mid, 0.026), (0.024 * pitch, 2 * rise - 0.09, 0.076), wood, FINE)
            g.box(
                (x, mid + h * 0.127, 0.034),
                (2 * half - 0.06, 0.022 * h, 0.091),
                wood,
                FINE,
            )
            if finish != "plaster" and level in (2, 3):
                cut_stone(
                    g,
                    x,
                    hi + 0.119,
                    hi + 0.187,
                    (span + 0.055, 0.154),
                    (span + 0.134, 0.205),
                    lip,
                )
                if finish == "pediment" and level == 2:
                    pediment(g, x, hi, span, stone, lip)
                elif finish != "cream" or j in (0, bays - 1):
                    cut_stone(
                        g,
                        x,
                        hi + 0.013,
                        hi + 0.203,
                        (0.128, 0.18),
                        (0.244, 0.233),
                        stone,
                        FINE,
                    )
            if balcony_row and j and not (finish == "ivory" and level == 2):
                # The original slabs project .81 m and .59 m. A console
                # and capital sit under the slab, between the windows below.
                u, y = j * pitch, level * h
                depth = 0.56 if level == 2 else 0.41
                cut_stone(
                    g,
                    u,
                    y - 0.562,
                    y - 0.26,
                    (0.168, 0.123),
                    (0.238, depth - 0.084),
                    stone,
                )
                g.box((u, y - 0.224, depth / 2 - 0.022), (0.28, 0.143, depth), lip)
            if level == floors - 1 and finish == "pediment":
                for dx in (-pitch / 3, 0, pitch / 3):
                    g.box(
                        (x + dx, floors * h - 0.288, 0.104),
                        (0.14, 0.152, 0.249),
                        stone,
                        FINE,
                    )
    result = {}
    g.emit(result)
    return result


def append_quarter(pilot, anchors):
    # Preserve the first 34 directory entries and all their payloads. Keep each
    # new level of detail on one page per wall, so a sash never loses one side.
    old_count = struct.unpack_from("<I", pilot, 4)[0]
    split = 8 + old_count * INDEX.size
    entries, data = [pilot[8:split]], [pilot[split:]]
    for spec in QUARTER:
        groups = quarter_wall(anchors[spec], spec)
        for reach in (STREET, FINE):
            (mesh,) = groups[reach]
            if not 0 < len(mesh) <= 6500:
                raise ValueError("Quarter page budget exceeded")
            lo, hi = mesh["p"].min((0, 1)), mesh["p"].max((0, 1))
            payload = zlib.compress(mesh.tobytes(), 6)
            entries.append(INDEX.pack(reach, len(mesh), len(payload), *lo, *hi))
            data.append(payload)
    return struct.pack("<4sI", b"IKA1", old_count + len(entries) - 1) + b"".join(
        entries + data
    )


def corrected_roof():
    # The roof pass raises the western Montorgueil frontage by 3.31 m.
    # Retrieve its actual vertex heights and UVs from the replacement block.
    with (ROOT / "toits.ikh").open("rb") as f:
        magic, _, count = struct.unpack("<4sII", f.read(12))
        if magic != b"IKH1" or not 1 <= count <= 2048:
            raise ValueError("Invalid Paris roof survey")
        headers = [struct.unpack("<7I6f", f.read(52)) for _ in range(count)]
        for index, _, _, layer, _, n, size, *_ in headers:
            if index == 15420 and layer == 257:
                return np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(
                    n, 3
                )
            f.seek(size, 1)
    raise ValueError("Missing Montorgueil roof correction")


def survey_walls():
    """Collect the 10 pilot triangles and the eight complete IKS3 wall pairs."""
    walls = []
    anchors = {}

    def register(mesh, specs):
        pos = mesh["p"]
        for spec in specs:
            x, z, end_x, end_z, *_ = spec
            selected = (
                (mesh["id"][:, 0] == 15)
                & (abs(pos[:, 0, 0] - x) < 0.002)
                & (abs(pos[:, 0, 2] - z) < 0.002)
                & (abs(pos[:, 1, 0] - end_x) < 0.002)
                & (abs(pos[:, 1, 2] - end_z) < 0.002)
            )
            if not selected.any():
                continue
            if spec in anchors or selected.sum() != 2:
                raise ValueError(f"Ambiguous elevation {spec}")
            pair = mesh[selected]
            a, b = pair["p"]
            if not (
                a[0, 1] == a[1, 1]
                and np.array_equal(a[[0, 2]], b[:2])
                and np.array_equal(a[0, [0, 2]], b[2, [0, 2]])
            ):
                raise ValueError(f"Discontinuous wall at {spec}")
            anchors[spec] = pair

    register(corrected_roof(), QUARTER[:1])
    for mesh in survey(ROOT):
        pos = mesh["p"]
        keep = (
            (mesh["id"][:, 0] == 26) & np.isin(mesh["tag"][:, 0], list(OPENINGS))
        ) | (
            (mesh["id"][:, 0] == 15)
            & (abs(pos[:, 0, 0] - 3327.2) < 0.002)
            & (abs(pos[:, 1, 0] - 3266.4) < 0.002)
            & (mesh["tag"][:, 0] == 22)
        )
        walls.extend(mesh[keep])
        register(mesh, QUARTER[1:])
    if len(walls) != 10:
        raise ValueError("Check IKS3 wall anchors before rebuilding")
    if set(anchors) != set(QUARTER):
        raise ValueError("Missing IKS3 street facade")
    return walls, anchors


def cook():
    archive = {}
    walls, anchors = survey_walls()
    used = set()
    for t in walls:
        a, b, c = t["p"].astype(float)
        if b[1] != a[1]:
            continue
        layer = int(t["tag"][0])
        if layer in used:
            raise ValueError("Duplicate wall anchor")
        used.add(layer)
        w = np.linalg.norm(b - a)
        n = unit(np.cross(b - a, c - a))
        if t["id"][0] == 15:
            if t["uv"][1, 0] != 18 or t["uv"][2, 1] != 6 or abs(w - 62.238) > 0.02:
                raise ValueError("Check Haussmann bays and floor count")
            h = (c[1] - a[1]) / (float(t["uv"][2, 1]) - float(t["uv"][0, 1]))
            g = Geometry([a[0], c[1] - 6 * h, a[2]], frame(n))
            haussmann(g, w, h)
        else:
            g = Geometry(a, frame(n))
            if not np.array_equal(t["uv"], [[0, 1], [1, 1], [1, 0]]):
                raise ValueError("Check Rivoli projection registration")
            rivoli(g, w, c[1] - a[1], layer)
        g.emit(archive)
    if used != set(OPENINGS) | {22}:
        raise ValueError("Missing pilot wall")
    from paris_serie import append_series
    return append_series(append_quarter(pack(archive), anchors))


def replace_bytes(p, buf):
    """Readers must never see a partially written index or truncated payload."""
    if p.is_symlink():
        raise ValueError("No symlink output")
    with tempfile.TemporaryDirectory(dir=p.parent) as temp:
        draft = Path(temp) / p.name
        draft.write_bytes(buf)
        if p.exists():
            draft.chmod(p.stat().st_mode & 0o777)
        draft.replace(p)


def publish_parts(buf):
    """Write the two-digit fragments and checksums read by tools/maps.cmake."""
    assets = ROOT.parent
    parts = assets / "parts"
    name = TRIM_PATH.relative_to(assets).as_posix()
    manifest = parts / "SHA256SUMS"
    lines = manifest.read_text(encoding="ascii").splitlines()
    lines = [line for line in lines if not line.endswith("  " + name)]
    digest = hashlib.sha256(buf).hexdigest()
    lines.append(f"{digest}  {name}")
    lines.sort(key=lambda line: line.split("  ")[1])
    pieces = [
        parts / f"{name}.part{i:02d}"
        for i in range((len(buf) + PART_BYTES - 1) // PART_BYTES)
    ]
    if set(parts.glob(name + ".part[0-9][0-9]")) - set(pieces):
        raise ValueError("Unexpected trailing trim fragments in assets/parts")
    combined = hashlib.sha256()
    for i, piece in enumerate(pieces):
        start = i * PART_BYTES
        replace_bytes(piece, memoryview(buf)[start : start + PART_BYTES])
        combined.update(piece.read_bytes())
    if combined.hexdigest() != digest:
        raise ValueError("Trim fragments do not reproduce the cooked archive")
    replace_bytes(TRIM_PATH.with_suffix(".ikd.sha256"), digest.encode("ascii"))
    replace_bytes(manifest, ("\n".join(lines) + "\n").encode("ascii"))
    print(f"{len(pieces)} parts, reassembled SHA-256 {digest}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument(
        "--parts", action="store_true", help="also refresh map fragments and SHA256SUMS"
    )
    args = parser.parse_args()
    if args.parts and args.out.resolve() != TRIM_PATH:
        parser.error("--parts requires assets/paris/modenatures.ikd as output")
    buf = cook()
    if len(buf) > MAX_PARTS * PART_BYTES:
        raise ValueError(f"Trim archive exceeds the {MAX_PARTS}-part budget")
    replace_bytes(args.out, buf)
    print(args.out, len(buf), hashlib.sha256(buf).hexdigest())
    if args.parts:
        publish_parts(buf)
