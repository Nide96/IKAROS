"""Street cuts under Bellefond, the railway at Dareau and the métro at Santé.

Intersections in local metres. The lower axes follow IGN BD TOPO lines. Skew
and extent of the upper spans come from BD TOPO (Bellefond) and ORTHO HR
(railways). Fit separate grades to the 1 m MNT on the exposed approaches.
The LiDAR terrain alone has just one height at each crossing. The bearings,
stairs, rails and ironwork are approximations, not measured clearance data.
"""

from dataclasses import dataclass

import numpy as np


@dataclass(frozen=True)
class Crossing:
    origin: tuple
    street: tuple
    bridge: tuple
    street_y: float
    grade: float
    deck_y: float
    slope: float
    half_width: float
    opening: float  # centre to inside face of abutment
    tracks: int


# Axes are oblique. The first is positive towards the NE, the second towards
# the SE. Heights above the game datum.
SPANS = (
    # Rue Pierre Semard × rue Marie-Éléonore de Bellefond
    Crossing(
        (4222.41, -2294.42),
        (0.51993, -0.85421),
        (0.93672, 0.35009),
        14.16,
        0.046,
        21.62,
        -0.028,
        4.65,
        3.52,
        0,
    ),
    # Rue Dareau
    Crossing(
        (3287.14, 2982.50),
        (0.87474, -0.48460),
        (0.57668, 0.81697),
        29.00,
        -0.021,
        36.68,
        0.012,
        8.10,
        4.6,
        4,
    ),
    # Rue de la Santé, between the two boulevard carriageways
    Crossing(
        (3722.72, 2811.16),
        (0.42747, -0.90403),
        (0.91915, 0.39392),
        19.70,
        -0.005,
        26.00,
        -0.002,
        4.08,
        10.65,
        2,
    ),
)


def level(ground, offset):
    """Keep the MNT outside the portals. Join levels behind the masonry."""
    for span in SPANS:
        origin = np.asarray(span.origin) + offset
        x, z = np.floor(origin).astype(int)
        region = np.s_[z - 64 : z + 64, x - 64 : x + 64]
        patch = ground[region]
        j, i = np.mgrid[region]
        local = np.stack((i + 0.5, j + 0.5), -1) - origin
        a, b = (local @ np.linalg.inv([span.street, span.bridge])).transpose(2, 0, 1)
        s, d = abs(a), abs(b) - span.opening
        low = span.street_y + a * span.grade
        high = span.deck_y + b * span.slope
        # The last few metres overlap at the same grade. Keep a slight
        # vertical offset so no triangle is coplanar with the running deck.
        shoulder = np.clip((span.half_width + 1.3 - s) / 1.7, 0, 1)
        crest = patch + shoulder * (high - 0.06 - patch)
        ramp = np.clip((d - 1.6) / 2.5, 0, 1)
        cut = low + ramp * (crest - low)
        use = np.clip((span.half_width + 8 - s) / 4, 0, 1)
        if not span.tracks:
            # Bellefond's two flights start at Semard, south of the bridge.
            steps = (a < 0) * np.clip((27 + a) / 3, 0, 1) * np.clip(3.2 - d, 0, 1)
            use = np.maximum(use, steps)
        if span.tracks == 2:
            # The métro continues along the central reservation. Its long,
            # narrow crest is lost in the terrain spike filter to the west.
            # MNT on the axis measures 25.9-26.1 m for the next 40 m.
            d = np.where(b < 0, d - 28, d)
        patch += (cut - patch) * use * np.clip((9 - d) / 3, 0, 1)


def _span(span, mesh, boxes):
    # Build in street/deck coordinates with the deck at y=0. Transform
    # positions, then recompute normals for the skew and longitudinal fall.
    parts = []
    steel = [68, 87, 88]
    iron = [91, 109, 110]
    stone = [179, 167, 146]
    w, r = span.half_width, span.opening
    length = 2 * (r + 5.3)
    base = span.street_y - span.deck_y - 1.25

    def add(a, y, b, width, height, depth, colour, kind=18):
        parts.append(([a, y, b], [width, height, depth], colour, kind))

    add(0, -0.26, 0, w * 2, 0.52, length, [104, 100, 92], 23)
    for a in np.linspace(-w + 0.48, w - 0.48, round(w * 1.5)):
        add(a, -0.73, 0, 0.14, 0.43, 2 * r + 0.28, steel)
        add(a, -0.96, 0, 0.29, 0.08, 2 * r + 0.24, iron)
    for sign in (-1, 1):
        # The masonry spans the transition between the two DEM profiles.
        add(
            0,
            (base - 0.51) / 2,
            sign * (r + 2.55),
            2 * w - 0.05,
            -0.51 - base,
            5.1,
            stone,
            8,
        )
        add(0, -1.08, sign * (r + 0.10), 2 * w + 0.2, 0.32, 0.56, [195, 184, 162], 8)
        edge = sign * (w - 0.12)
        add(edge, -0.63, 0, 0.29, 0.80, 2 * r + 0.74, steel)
        for b in np.linspace(-r, r, round(2 * r) + 1):
            add(edge, -0.64, b, 0.34, 0.82, 0.083, iron)
        # Stop the parapet where the stairs join the southern sidewalk.
        rail = 2 * r if not span.tracks and sign < 0 else length
        add(edge, 0.1, 0, 0.32, 0.21, rail, stone, 8)
        add(edge, 1.07, 0, 0.105, 0.092, rail, steel)
        add(edge, 0.49, 0, 0.058, 0.042, rail, iron)
        for b in np.linspace(-rail / 2 + 0.1, rail / 2 - 0.1, round(rail / 0.81)):
            add(edge, 0.62, b, 0.074, 0.86, 0.064, steel)
        if not span.tracks:
            # Paired narrow staircases flanking Semard. Adjacent steps have
            # disjoint footprints, with their bases buried in the cut.
            n = 46
            tread = (24 - w) / n
            start = span.street_y - 24 * span.grade - span.deck_y
            for i in range(n):
                y = start * (1 - (i + 1) / n)
                add(
                    -24 + (i + 0.5) * tread,
                    (base - 1 + y) / 2,
                    sign * (r + 0.85),
                    tread,
                    y - base + 1,
                    1.7,
                    stone,
                    8,
                )
    if span.tracks:
        for b in np.arange(-length / 2 + 0.32, length / 2, 0.68):
            add(0, 0.042, b, 2 * w - 0.96, 0.098, 0.20, [88, 75, 67])
        for track in range(span.tracks):
            centre = (track - (span.tracks - 1) * 0.5) * 3.58
            for gap in (-0.7175, 0.7175):
                add(centre + gap, 0.145, 0, 0.083, 0.14, length, [143, 138, 130])

    v = boxes(*zip(*parts)).reshape(-1, 3)
    p = v["pos"].astype(float)
    p[..., 1] += span.deck_y + p[..., 2] * span.slope
    p[..., [0, 2]] = span.origin + p[..., [0, 2]] @ [span.street, span.bridge]
    return mesh(p, v["id"][:, :1], v["rgb"][:, :1])


def blocks(mesh, boxes, sectors):
    """Use solid layer 1 so the tops, undersides and abutments all collide."""
    yield from sectors(1, np.concatenate([_span(span, mesh, boxes) for span in SPANS]))
