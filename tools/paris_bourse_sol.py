"""Rebuild Porte du Louvre, between the Médicis column and the Halles.

All treads, planted terraces and both pavements replace the inherited
terrain in tile 1774. Vertical faces, rails and doors are collision geometry
in the same patch. See docs/v85/bourse.md for controls and photo references.
"""

import hashlib
from itertools import pairwise
from math import ceil, cos, sin

import numpy as np
import shapely as sh
from paris_cite_letters import inscription
from paris_halles import nearby
from paris_halles_mesh import (
    CLOSE,
    FAR,
    GLASS,
    IRON,
    LIME,
    MID,
    PAVING,
    TRIM,
    Mesh,
    circle,
    sides,
)
from paris_industrial import CLEAR, STEEL

TILE = 1774
BEFORE = "bcda5ff5137c5a50a76d72525c735727655e6adbc963db6237fc612d8dcefc98"
UPPER, LOWER = 8.92, 0.91
LANDING = (36, (124, 128, 132))
STONE = (36, (191, 186, 178))
WALL = (21, (147, 133, 129))
BAND = (0, (222, 214, 203))
GLOW = (14, (245, 208, 137))
SOIL = (31, (72, 96, 53), 22)
DARK = (32, (42, 48, 48))
# From the corner above the rising escalator to the broad stone steps.
# OSM 626482707. Retain the facets of the curved stone wall at the entrance.
CURVE = [
    (3915.68, -592.12),
    (3936.12, -584.96),
    (3934.07, -581.83),
    (3933.40, -580.80),
    (3932.39, -579.95),
    (3931.23, -579.24),
    (3927.43, -577.87),
    (3924.96, -575.90),
    (3924.36, -575.55),
    (3923.67, -575.31),
    (3922.84, -575.12),
    (3921.73, -575.03),
    (3920.94, -575.04),
    (3912.39, -576.14),
    (3910.96, -576.52),
]


class Flight:
    """Distance from street, XZ centreline, then left and right tread edges."""

    def __init__(self, x, z, angle, half, runs):
        self.origin = np.array([x, z])
        self.along = np.array([cos(angle), sin(angle)])
        self.across = np.array([-sin(angle), cos(angle)])
        self.width = half
        self.runs = runs
        self.stations = [0.0]
        self.heights = []
        self.edges = []
        start, top = 0.0, UPPER
        for stop, level, count in runs:
            for j in range(1, count + 1):
                self.stations.append(start + (stop - start) * j / count)
                self.heights.append(top + (level - top) * j / count)
            start, top = stop, level
        for w in (-half, half):
            self.edges.append([self.at(s, w) for s in self.stations])

    def at(self, s, w, h=None):
        p = tuple(self.origin + self.along * s + self.across * w)
        return p if h is None else (*p, h)

    def mesh(self, floor, g, escalator):
        prev = UPPER
        for i, h in enumerate(self.heights):
            a, b = self.stations[i : i + 2]
            left, right = self.edges
            pts = [left[i], right[i], right[i + 1], left[i + 1]]
            floor.quad(*[(*p, h) for p in pts], IRON if escalator else STONE, uv=pts)
            if prev > h:
                g.wall(*pts[:2], h, prev, DARK if escalator else WALL)
                # Anti-slip nosings project onto the tread, not across the landing.
                x = self.width - 0.09
                g.quad(
                    *(
                        self.at(s, w, h + 0.006)
                        for s, w in [
                            (a + 0.008, -x),
                            (a + 0.008, x),
                            (a + 0.032, x),
                            (a + 0.032, -x),
                        ]
                    ),
                    (0, (198, 170, 90)) if escalator else IRON,
                    TRIM,
                )
            prev = h
        for w in (-self.width + 0.11, self.width - 0.11, *(() if escalator else (0.0,))):
            a, hi = 0.0, UPPER
            for b, lo, _ in self.runs:
                if escalator:
                    g.quad(
                        self.at(a, w, hi - 0.22),
                        self.at(b, w, lo - 0.22),
                        self.at(b, w, lo + 0.85),
                        self.at(a, w, hi + 0.85),
                        CLEAR,
                    )
                    g.beam(
                        self.at(a, w, hi - 0.05), self.at(b, w, lo - 0.05), 0.20, STEEL, FAR, 0.51
                    )
                else:
                    for s in np.linspace(a, b, ceil((b - a) / 1.8) + 1)[:-1]:
                        y = hi + (lo - hi) * (s - a) / (b - a)
                        g.beam(self.at(s, w, y - 0.20), self.at(s, w, y + 0.85), 0.047, IRON, FAR)
                g.beam(
                    self.at(a, w, hi + 0.85),
                    self.at(b, w, lo + 0.85),
                    0.115 if escalator else 0.067,
                    DARK if escalator else STEEL,
                    FAR,
                )
                a, hi = b, lo
            if not escalator:
                g.beam(self.at(a, w, hi), self.at(a, w, hi + 0.85), 0.047, IRON, FAR)


def flights():
    # OSM ways 569285574, 1051141241 and 1051141243 give 20 + 15 + 15
    # stone steps. Heights and landing positions follow the IGN sections.
    steps = Flight(
        3896.75,
        -589.17,
        0.588,
        2.38,
        [
            (5.66, 5.73, 20),
            (7.10, 5.73, 1),
            (11.57, 3.34, 15),
            (13.34, 3.34, 1),
            (17.92, LOWER, 15),
        ],
    )
    # OSM 626482711 and 626482712. Both travel directions are modelled
    # at rest, from top to bottom here. Their inclines start 1.2 m apart.
    down = Flight(3910.58, -589.95, 0.699, 0.92, [(14.41, LOWER, 40), (15.46, LOWER, 1)])
    up = Flight(
        3914.67, -590.49, 0.52, 0.92, [(1.22, UPPER, 1), (15.52, LOWER, 40), (16.62, LOWER, 1)]
    )
    return steps, down, up


def bushes(g, polygon, h, rng):
    """Irregular low planting. Leave the two walking lines clear."""
    extent = polygon.buffer(-0.29)
    if extent.is_empty:
        return
    x, z, xx, zz = extent.bounds
    for _ in range(round(2.4 * (xx - x) * (zz - z))):
        u, v = rng.uniform(x, xx), rng.uniform(z, zz)
        if not sh.contains_xy(extent, u, v):
            continue
        r = rng.uniform(0.22, 0.40)
        cap = h + rng.uniform(0.30, 0.64)
        col = (6, [(77, 113, 62), (61, 97, 54), (98, 127, 61), (113, 132, 64)][rng.integers(4)])
        edge = circle((u, v), r, 5, rng.uniform(0.0, 2.0))
        for a, b in sides(edge):
            c = (u + 0.78 * (a[0] - u), v + 0.78 * (a[1] - v), cap - 0.14)
            d = (u + 0.78 * (b[0] - u), v + 0.78 * (b[1] - v), cap - 0.14)
            g.quad((*a, h - 0.06), (*b, h - 0.06), d, c, col, CLOSE)
            g.tri(c, d, (u, v, cap), col, CLOSE)


def garden(floor, g, first, second, rng):
    """Plant alternating terraces between the two non-parallel flights.

    Sew the entire tread edges into each slab before float32 conversion.
    Otherwise every tread end can round a fraction beyond the planter.
    """
    west, east = first.edges[0], second.edges[1]
    n = 6
    iw = np.rint(np.linspace(0, len(west) - 1, n + 1)).astype(int)
    ie = np.rint(np.linspace(0, len(east) - 1, n + 1)).astype(int)
    for i in range(n):
        a, b = iw[i : i + 2]
        c, d = ie[i : i + 2]
        area = sh.Polygon(west[a : b + 1] + east[c : d + 1][::-1])
        h = UPPER - i * (UPPER - LOWER) / n
        floor.slab(area, h, SOIL)
        bushes(g, area, h, rng)
        next_y = UPPER - (i + 1) * (UPPER - LOWER) / n
        g.wall(west[b], east[d], next_y, h, WALL)
        g.beam((*west[b], h), (*east[d], h), 0.12, LIME, MID, 0.13)
        for f, edge, start, end in ((first, west, a, b), (second, east, c, d)):
            for j in range(start, end):
                y = f.heights[j]
                if abs(h - y) > 0.0001:
                    g.wall(edge[j], edge[j + 1], min(y, h), max(y, h), WALL)


def perimeter(g, wall):
    """Portal glazing, banded retaining wall, coping, guard and handrails."""
    for i, (a, b) in enumerate(pairwise(wall)):
        d = np.subtract(b, a)
        length = np.linalg.norm(d)
        axis = d / length
        normal = axis[::-1] * [-1, 1]

        def p(s, w, h):
            return (*(np.asarray(a) + s * axis + w * normal), h)

        portal = 3 <= i <= 8
        g.wall(a, b, 4.35 if portal else LOWER, UPPER, WALL)
        if portal:
            g.wall(a, b, LOWER, 4.35, GLASS)
            count = ceil(length / 1.26)
            for x in np.linspace(0, length, count + 1)[:-1]:
                g.beam(p(x, 0.03, LOWER), p(x, 0.03, 4.35), 0.084, IRON, FAR)
            for y in (1.07, 3.55, 4.33):
                g.beam(p(0, 0.04, y), p(length, 0.04, y), 0.11, IRON, FAR)
            g.beam(p(0.05, 0.12, 4.40), p(length - 0.05, 0.12, 4.40), 0.06, GLOW, MID)
        for h in (1.45, 2.54, 3.63, 4.72, 5.81, 6.90, 7.99):
            if portal and h < 4.4:
                continue
            g.beam(p(0, 0.02, h), p(length, 0.02, h), 0.066, BAND, MID, 0.092)
        if i == 6:

            def sign(s, w, y):
                return p(length * 0.5 + s, w, y)

            inscription(g, sign, "PORTE DU LOUVRE", 5.09, 0.064, 0.05, DARK, CLOSE)
        if i in (2, 9, 10, 11, 12, 13, 14, 15, 16):
            for x in np.linspace(0, length, ceil(length / 2.6) + 1)[:-1]:
                g.beam(p(x, 0.02, 5.6), p(x, 0.16, 5.6), 0.21, IRON, MID, 0.28)
                g.beam(p(x, 0.17, 5.6), p(x, 0.22, 5.6), 0.17, GLOW, MID, 0.21, True)
        g.beam(p(0, 0, UPPER), p(length, 0, UPPER), 0.29, LIME, FAR, 0.19)
        g.beam(p(0, 0, UPPER + 1.05), p(length, 0, UPPER + 1.05), 0.068, IRON, FAR)
        for j in range(ceil(length / 0.155)):
            x = length * j / ceil(length / 0.155)
            g.beam(p(x, 0, UPPER + 0.09), p(x, 0, UPPER + 1.05), 0.032, IRON, MID)
        g.wall(a, b, UPPER + 0.08, UPPER + 1.023, CLEAR)


def build(root, patch):
    _, _, _, size, box, base = next(
        record
        for record in nearby(root, (3917, -583, 3918, -582), include_relief=False)
        if record[0] == TILE
    )
    size, _, mesh = patch.terrain(TILE, size, box, base)
    if hashlib.sha256(mesh).hexdigest() != BEFORE:
        raise ValueError("Check prior Bourse/Mandela tile before cutting Porte du Louvre")
    floor, g = Mesh(lambda p: p), Mesh(lambda p: p)
    steps, down, up = flights()
    s, t = steps.edges
    d, e = down.edges
    u, v = up.edges
    # All three heads and the curved rim meet the existing square flush.
    # Preserve the complete outer edge of every original neighbouring face.
    wall = [u[0], *CURVE, t[-1]]
    pit = sh.Polygon([s[0], e[0], d[0], v[0], *wall, *t[-2::-1]])
    faces = sh.polygons(mesh["p"][:, :, ::2].astype(float))
    cut = sh.intersects(faces, pit.buffer(1.1))
    cut |= (mesh["p"][:, :, 1].min(1) < 8.6) & sh.intersects(faces, pit.buffer(3.0))
    cut |= (mesh["id"][:, 0] == 20) & sh.intersects(faces, pit.buffer(2.0))
    area = sh.union_all(faces[cut])
    if not isinstance(area, sh.Polygon) or not area.contains(pit):
        raise ValueError("Discontinuous Bourse surroundings")
    old = {(x, z): h for x, h, z in mesh["p"][cut].reshape(-1, 3).astype(float)}
    rim = {p: old[p] for p in area.exterior.coords}
    floor.slab(area.difference(pit), lambda x, z: rim.get((x, z), UPPER), PAVING)
    for f in (steps, down, up):
        f.mesh(floor, g, f is not steps)
    rng = np.random.default_rng(5914444314)
    garden(floor, g, steps, down, rng)
    garden(floor, g, down, up, rng)
    # Terrace above the outer escalator. Its lower edge faces the concourse.
    end = (3933.25, -585.04)
    bed = sh.Polygon([*u, end, CURVE[1], CURVE[0]])
    floor.slab(bed, UPPER, SOIL)
    bushes(g, bed, UPPER, rng)
    for j, y in enumerate(up.heights):
        if UPPER - y > 0.001:
            g.wall(u[j], u[j + 1], y, UPPER, WALL)
    for a, b in pairwise([u[-1], end, CURVE[1]]):
        g.wall(a, b, LOWER, UPPER, WALL)
    plaza = sh.Polygon([t[-1], s[-1], e[-1], d[-1], v[-1], u[-1], end, *CURVE[1:]])
    floor.slab(plaza, LOWER, LANDING)
    perimeter(g, [*wall, t[0]])
    ((_, _, packed),) = floor.emit()
    joined = np.concatenate([mesh[~cut], packed])
    triangles = sh.polygons(joined["p"][:, :, ::2].astype(float))
    if (
        sh.union_all(triangles).symmetric_difference(sh.box(3840, -640, 3968, -512)).area > 1e-7
        or abs(sh.area(triangles).sum() - 128**2) > 1e-7
    ):
        raise ValueError("Gap or overlap in packed Porte du Louvre surface")
    print(
        f"Porte du Louvre: {int(cut.sum())} faces replaced on {area.area:.2f} m², {len(packed)} new floor triangles"
    )
    patch.replace(TILE, len(mesh), size, 0, 0, joined)
    patch.add(g)
