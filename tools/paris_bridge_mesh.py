"""Section sweeps for the Seine. Local coordinates are station, offset, height (m).

The deck, vaults, bearings and through trusses remain physical at every
distance. Only ironwork, joints, mouldings and other small relief use the
existing distance budget. No part of a pier is a billboard.
"""

from itertools import pairwise
from math import atan2, ceil, cos, hypot, pi, sin, sqrt

import numpy as np
from paris_beaubourg_frame import Frame
from paris_bridge_levels import _PROFILES
from paris_halles_mesh import CLOSE, FAR, LIME, MID, STONE, WARM
from paris_industrial import Industrial, lathe

BASE = (21, (125, 119, 105))
BED = (21, (164, 151, 129))
FACING = (21, (211, 199, 177))
TREAD = (41, (161, 155, 143))
ROAD = (8, (97, 98, 96))
DARK = (43, (46, 60, 59))
VERDIGRIS = (43, (52, 94, 77))
GREEN = (43, (72, 113, 92))
BLUE = (43, (78, 105, 117))
CLOUD = (43, (200, 206, 201))
TIN = (43, (150, 164, 166))
CAST = (43, (73, 84, 87))
BRASS = (43, (185, 143, 74))
COPPER = (43, (155, 95, 62))
WOOD = (4, (158, 125, 94))
IVORY = (43, (221, 214, 193))
NEAR = 90
BOTH = (-1, 1)


def cuts(a, b, step):
    return np.linspace(a, b, max(1, ceil((b - a) / step)) + 1)


def offset(profile, delta):
    return lambda x: profile(x) + delta


def sample(f, x):
    return f(x) if callable(f) else f


def strip(
    g, stations, z0, z1, low, high, mat, reach=FAR, *, cap=None, base=None, ends=True
):
    """Variable rectangular section with single, continuous top and soffit."""

    def section(x):
        a, b = sample(z0, x), sample(z1, x)
        y, h = sample(low, x), sample(high, x)
        if a >= b or y >= h:
            raise ValueError(
                f"{g.name}: invalid cross section at {x} ({a},{b},{y},{h})"
            )
        return (x, a, y), (x, b, y), (x, b, h), (x, a, h)

    first = start = section(stations[0])
    for x in stations[1:]:
        last = section(x)
        # Walk the ring in Y-up world order.
        g.quad(first[1], first[0], last[0], last[1], base or mat, reach)
        g.quad(first[0], first[3], last[3], last[0], mat, reach)
        g.quad(first[3], first[2], last[2], last[3], cap or mat, reach)
        g.quad(first[2], first[1], last[1], last[2], mat, reach)
        first = last
    if ends:
        g.quad(*start, mat, reach)
        g.quad(*reversed(last), mat, reach)


class Bridge(Industrial):
    def __init__(self, name, a, b, width, profile=None, alignment=None):
        self.name = name
        self.w = width / 2
        if alignment is None:
            frame = Frame(*a, atan2(b[1] - a[1], b[0] - a[0]))
            super().__init__(frame.world)
            self.length = hypot(b[0] - a[0], b[1] - a[1])
            profile = profile or _PROFILES[a]
        else:
            path = np.asarray(alignment)
            d = np.r_[
                0, np.cumsum(np.linalg.norm(np.diff(path[:, ::2], axis=0), axis=1))
            ]
            tangent = np.gradient(path[:, ::2], d, axis=0)
            tangent /= np.linalg.norm(tangent, axis=1)[:, None]

            def world(p):
                s, z = p[..., 0], p[..., 1]
                x = np.interp(s, d, path[:, 0]) - z * np.interp(s, d, tangent[:, 1])
                y = np.interp(s, d, path[:, 2]) + z * np.interp(s, d, tangent[:, 0])
                return np.stack((x, y), axis=-1)

            super().__init__(world)
            self.length = d[-1]
            profile = list(zip(d, path[:, 1]))
        self.station, self.level = np.asarray(profile, dtype=float).T
        self.start, self.end = self.station[[0, -1]]
        self.mid = self.length * 0.5
        self.seams = set(self.station)

    def h(self, x):
        return float(np.interp(x, self.station, self.level))

    def xs(self, a=None, b=None):
        a = self.start if a is None else a
        b = self.end if b is None else b
        return [a, *sorted(x for x in self.seams if a + 0.001 < x < b - 0.001), b]

    def edge(self, a, b, z, w, bottom, top, mat, reach=FAR):
        strip(
            self,
            self.xs(a, b),
            lambda x: sample(z, x) - w * 0.5,
            lambda x: sample(z, x) + w * 0.5,
            lambda x: self.h(x) + bottom,
            lambda x: self.h(x) + top,
            mat,
            reach,
        )

    def rails(self, a, b, z, mat, floor=0.14, style="rail", profile=None):
        h = profile if profile else self.h
        stations = self.xs(a, b)
        if profile:
            stations = sorted(set(stations).union(cuts(a, b, 1.1)))

        def band(w, y, depth, finish, reach=FAR):
            strip(
                self,
                stations,
                lambda x: sample(z, x) - w * 0.5,
                lambda x: sample(z, x) + w * 0.5,
                lambda x: h(x) + floor + y,
                lambda x: h(x) + floor + y + depth,
                finish,
                reach,
            )

        if style == "wall":
            band(0.41, 0, 0.91, mat)
            band(0.52, 0.9, 0.16, FACING)
            band(0.51, 0.035, 0.16, WARM, MID)
            return
        band(0.115, 1, 0.095, mat)
        band(0.082, 0.109, 0.068, mat, MID)
        band(0.076, 0.77, 0.051, mat, MID)
        points = cuts(a + 0.06, b - 0.06, 2.1 if style != "baluster" else 1.65)
        for x in points:
            y = h(x) + floor
            lateral = sample(z, x)
            self.box(
                x - 0.052,
                lateral - 0.064,
                x + 0.052,
                lateral + 0.064,
                y - 0.018,
                y + 1.035,
                mat,
                MID,
            )
        for i, (l, r) in enumerate(pairwise(points)):
            yl, yr = h(l) + floor, h(r) + floor
            if style == "cross":
                for y0, y1 in ((0.17, 0.77), (0.77, 0.17)):
                    self.beam(
                        (l, sample(z, l), yl + y0),
                        (r, sample(z, r), yr + y1),
                        0.044,
                        mat,
                        CLOSE,
                    )
            elif style == "baluster":
                for x in np.linspace(l, r, 5)[:-1]:
                    y = h(x) + floor
                    lathe(
                        self,
                        x,
                        sample(z, x),
                        [
                            (y + 0.12, 0.109),
                            (y + 0.26, 0.068),
                            (y + 0.43, 0.128),
                            (y + 0.77, 0.069),
                        ],
                        mat,
                        NEAR,
                        5,
                    )
            else:
                # Slender pickets. Two crossing faces, not a solid wall.
                for x in np.linspace(l, r, 9)[1:-1]:
                    y = h(x) + floor
                    lateral = sample(z, x)
                    for dx, dz in ((0.016, 0), (0, 0.018)):
                        self.wall(
                            (x - dx, lateral - dz),
                            (x + dx, lateral + dz),
                            y + 0.14,
                            y + 1.012,
                            mat,
                            NEAR,
                        )

    def deck(self, fascia, walk, rail=DARK, style="rail", surface=ROAD, depth=0.54):
        """One load-bearing surface. Pavements stop inside the parapet."""
        w = self.w
        strip(
            self,
            self.xs(),
            -w,
            w,
            lambda x: self.h(x) - depth,
            self.h,
            fascia,
            cap=surface,
            base=BED if fascia[0] == 21 else CAST,
        )
        for s in BOTH:
            if walk:
                self.edge(
                    self.start, self.end, s * (w - walk / 2), walk, -0.042, 0.145, TREAD
                )
                self.edge(
                    self.start, self.end, s * (w - walk), 0.16, 0.01, 0.16, FACING, MID
                )
            self.edge(self.start, self.end, s * w, 0.245, -0.205, 0.03, fascia)
            self.edge(
                self.start,
                self.end,
                s * (w + 0.006),
                0.163,
                -depth - 0.067,
                -depth + 0.058,
                fascia,
            )
            self.rails(
                self.start, self.end, s * (w - 0.24), rail, 0.145 if walk else 0, style
            )
        if surface == WOOD:
            for i, (l, r) in enumerate(pairwise(cuts(self.start, self.end, 0.34))):
                self.quad(
                    (l, -w + 0.07, self.h(l) + 0.014),
                    (l, w - 0.07, self.h(l) + 0.014),
                    (r, w - 0.07, self.h(r) + 0.014),
                    (r, -w + 0.07, self.h(r) + 0.014),
                    (
                        4,
                        [
                            (151, 118, 86),
                            (147, 114, 86),
                            (162, 128, 95),
                            (170, 140, 110),
                        ][(i * 7 + i // 5) % 4],
                    ),
                    NEAR,
                )

    def pier(self, x, width, top, shape="round", w=None, mat=STONE):
        """Cutwaters extend beyond the fascia on both faces."""
        r = width * 0.5
        w = self.w - 0.1 if w is None else w

        def rim(q, d):
            if shape == "point":
                return [
                    (x + q, -w),
                    (x + q, w),
                    (x, w + d),
                    (x - q, w),
                    (x - q, -w),
                    (x, -w - d),
                ]
            return [
                (x + s * q * cos(t), s * (w + d * sin(t)))
                for s in (1, -1)
                for t in np.linspace(0, pi, 9)
            ]

        for y, h, db, dd, t in [
            (-1.0, 0.51, 0.19, 0.24, BASE),
            (0.51, 0.89, 0.075, 0.15, BED),
            (0.89, top - 0.29, 0, 0, mat),
            (top - 0.29, top - 0.14, 0.083, 0.15, WARM),
            (top - 0.14, top, 0.16, 0.28, FACING),
        ]:
            if h <= y:
                continue
            self.solid(rim(r + db, min(r, 2.1) + dd), y, h, t)
        # Fill the spandrel only between neighbouring openings.
        strip(
            self,
            self.xs(x - r, x + r),
            -w + 0.005,
            w - 0.005,
            top - 0.02,
            lambda u: self.h(u) - 0.54,
            mat,
        )

    def backwall(self, l, r, mat=STONE, w=None):
        w = self.w - 0.13 if w is None else w
        if r - l > 0.02:
            strip(self, self.xs(l, r), -w, w, -1.0, lambda x: self.h(x) - 0.54, mat)

    def vault(
        self,
        a,
        b,
        rise,
        shape="ellipse",
        mat=STONE,
        ring=FACING,
        drop=1.38,
        band=0.74,
        offset=0,
        width=None,
    ):
        """An exposed intrados, curved arch ring and real masonry spandrels."""
        w = self.w - 0.105 if width is None else width / 2
        r = (b - a) / 2
        center = (a + b) / 2
        spring = self.h(center) - drop - rise
        steps = 2 * max(9, ceil(r * 0.86))
        radius = (r * r + rise * rise) / (2 * rise)

        def arc(x):
            if shape == "ellipse":
                return spring + rise * sqrt(max(0.0, 1 - ((x - center) / r) ** 2))
            return (
                spring
                + rise
                - radius
                + sqrt(max(0.0, radius * radius - (x - center) ** 2))
            )

        stations = [center - r * cos(angle) for angle in np.linspace(0, pi, steps + 1)]
        stations[0], stations[-1] = a, b
        # The outer edge follows the deck kinks. Do not introduce a
        # sawtooth gap between the underside and the edge at each seam.
        stations = sorted(
            stations
            + [
                x
                for x in self.xs(a, b)[1:-1]
                if min(abs(s - x) for s in stations) > 0.002
            ]
        )
        for i, (l, u) in enumerate(pairwise(stations)):
            y, z = arc(l), arc(u)
            hi0, hi1 = self.h(l) - 0.54, self.h(u) - 0.54
            if min(hi0 - y, hi1 - z) <= 0.04:
                raise ValueError(f"{self.name}: crown breaks through the pavement")
            self.quad(
                (l, offset + w, y),
                (l, offset - w, y),
                (u, offset - w, z),
                (u, offset + w, z),
                mat,
            )
            for s in BOTH:
                v = offset + s * w
                self.quad((l, v, y), (l, v, hi0), (u, v, hi1), (u, v, z), mat)

                # Raised archivolt with limestone voussoirs. Its bottom
                # only extends outside the barrel, never a second intrados.
                def voussoir(x, depth, v=v, s=s):
                    dx = (center - x) / r
                    thickness = min(band * 1.12, self.h(x) - 0.57 - arc(x))
                    run = dx * band * (0.68 if shape == "ellipse" else 0.28)
                    return (x - run * depth, v + s * 0.115, arc(x) + thickness * depth)

                p, q, t, k = (
                    voussoir(l, 0),
                    voussoir(u, 0),
                    voussoir(u, 1),
                    voussoir(l, 1),
                )
                finish = (ring, WARM, ring, STONE, FACING)[(i * 7 + i // 4) % 5]
                self.quad(p, q, t, k, finish, MID)
                self.quad((l, v, y), p, q, (u, v, z), WARM, MID)
                self.quad(
                    k,
                    t,
                    (t[0], v - 0.03 * s, t[2]),
                    (k[0], v - 0.03 * s, k[2]),
                    ring,
                    MID,
                )
                if i and i + 1 < len(stations):
                    self.beam(p, k, 0.025, BED, CLOSE)
                # End bands and a darker keystone on the coffered underside.
                self.quad(
                    (l, v, y),
                    (l, v - s * 0.57, y - 0.024),
                    (u, v - s * 0.57, z - 0.024),
                    (u, v, z),
                    finish,
                    CLOSE,
                )
        return spring

    def medallion(self, x, y, radius, letter=True):
        """Recessed wreath and raised imperial monogram, seen from the river."""
        for s in BOTH:
            z = s * (self.w - 0.066)

            def p(t, f, depth, z=z, s=s):
                return (x + cos(t) * f * radius, z + s * depth, y + sin(t) * radius * f)

            for i, (u, v) in enumerate(pairwise(np.linspace(0, 2 * pi, 29))):
                self.tri((x, z, y), p(u, 0.82, 0.025), p(v, 0.82, 0.025), BED, MID)
                for q, r, d, e, mat in (
                    (0.8, 0.85, 0, 0.24, WARM),
                    (0.85, 1, 0.24, 0.31, LIME),
                    (1, 1.08, 0.31, 0.16, FACING),
                    (1.08, 1.14, 0.16, -0.19, STONE),
                ):
                    finish = WARM if letter and i % 2 == 1 and q == 0.85 else mat
                    self.quad(
                        p(u, q, d), p(u, r, e), p(v, r, e), p(v, q, d), finish, MID
                    )
            if letter:

                def pt(t, h, z=z, s=s):
                    # Looking upstream reverses screen-right along the deck.
                    return x + s * t * radius, z + s * 0.125, y + h * radius

                for a, b in [
                    ((-0.37, -0.52), (-0.37, 0.52)),
                    ((0.37, -0.52), (0.37, 0.52)),
                    ((-0.37, 0.52), (0.37, -0.52)),
                ]:
                    self.beam(pt(*a), pt(*b), 0.134 * radius, FACING, MID, ends=True)
                for t in (-0.37, 0.37):
                    for h in (-0.52, 0.52):
                        self.beam(
                            pt(t - 0.16, h),
                            pt(t + 0.16, h),
                            0.09 * radius,
                            FACING,
                            MID,
                            ends=True,
                        )

    def lamps(self, stations, mat=DARK, height=3.9):
        for x in stations:
            y = self.h(x) + 0.14
            for s in BOTH:
                z = s * (self.w - 0.55)
                lathe(
                    self,
                    x,
                    z,
                    [
                        (y, 0.19),
                        (y + 0.55, 0.146),
                        (y + 0.66, 0.085),
                        (y + height - 0.46, 0.058),
                        (y + height - 0.31, 0.14),
                    ],
                    mat,
                    MID,
                    6,
                )
                lathe(
                    self,
                    x,
                    z,
                    [(y + height - 0.31, 0.14), (y + height + 0.1, 0.217)],
                    (14, (247, 228, 190)),
                    MID,
                    6,
                )
                lathe(
                    self,
                    x,
                    z,
                    [
                        (y + height + 0.1, 0.25),
                        (y + height + 0.27, 0.05),
                        (y + height + 0.39, 0.013),
                    ],
                    mat,
                    MID,
                    6,
                    True,
                )

    def iron(
        self,
        a,
        b,
        rise,
        mat,
        count,
        style="posts",
        arch_width=0.34,
        depth=0.68,
        panels=20,
    ):
        """Open arch ribs, transverse struts and haunch bracing below the footway."""
        mid = (a + b) / 2
        w = self.w - 0.32

        def k(x):
            return ((x - mid) / ((b - a) * 0.5)) ** 2

        def top(x):
            return self.h(x) - 0.54 - rise * k(x) + 0.032

        def foot(x):
            return top(x) - depth * (1 + 0.35 * k(x))

        xs = np.linspace(a, b, panels + 1)
        for i, z in enumerate(np.linspace(-w, w, count)):
            side = i in (0, count - 1)
            width = arch_width if side else 0.71 * arch_width
            strip(self, xs, z - width / 2, z + width / 2, foot, top, mat)
            if side:
                for surf, thickness in [(top, -0.046), (foot, 0.046)]:
                    strip(
                        self,
                        xs,
                        z - width * 0.83,
                        z + width * 0.83,
                        offset(surf, -thickness - 0.055),
                        offset(surf, -thickness + 0.055),
                        mat,
                        MID,
                        ends=False,
                    )
            for j, (l, r) in enumerate(pairwise(xs)):
                if not side and j % 2:
                    continue
                if self.h(l) - top(l) > 0.69:
                    self.beam(
                        (l, z, top(l) - 0.06),
                        (l, z, self.h(l) - 0.44),
                        0.17 if side else 0.124,
                        mat,
                        FAR if side else MID,
                        depth=0.21,
                    )
                if side and style == "x" and max(k(l), k(r)) > 0.09:
                    self.beam((l, z, top(l)), (r, z, self.h(r) - 0.55), 0.115, mat, MID)
                    self.beam((l, z, self.h(l) - 0.55), (r, z, top(r)), 0.115, mat, MID)
                if side and style == "curved" and max(k(l), k(r)) > 0.14:
                    for side_x, m in ((l, 1), (r, -1)):
                        y = self.h(side_x) - 0.54
                        self.beam(
                            (side_x, z, max(top(side_x), y - 0.7)),
                            (side_x + m * 0.74, z, y),
                            0.144,
                            mat,
                            MID,
                        )
        for i, x in enumerate(xs[1:-1], 1):
            self.beam(
                (x, -w, self.h(x) - 0.635),
                (x, w, self.h(x) - 0.635),
                0.18,
                mat,
                MID,
                depth=0.29,
            )
            if i % 2 == 0:
                self.beam(
                    (x, -w, foot(x) + 0.21),
                    (x, w, foot(x) + 0.21),
                    0.17,
                    mat,
                    MID,
                    depth=0.2,
                )
                if i > 2:
                    left = xs[i - 2]
                    for s in BOTH:
                        self.beam(
                            (left, s * w, foot(left) + 0.17),
                            (x, -s * w, foot(x) + 0.17),
                            0.106,
                            mat,
                            CLOSE,
                        )
        return min(foot(a), foot(b))


def masonry(
    g,
    openings,
    rises,
    pier,
    walk,
    style="rail",
    shape="ellipse",
    drop=1.38,
    mat=STONE,
    face=FACING,
    cutwater="round",
    emblem=None,
    center=None,
):
    """Use clear spans, not distances between centres of piers."""
    span = sum(openings) + pier * (len(openings) - 1)
    first = (center if center is not None else g.mid) - span / 2
    g.backwall(g.start, first, mat)
    g.backwall(first + span, g.end, mat)
    springs = []
    posts = []
    for i, (width, rise) in enumerate(zip(openings, rises, strict=True)):
        if i:
            posts.append(first - pier / 2)
        springs.append(g.vault(first, first + width, rise, shape, mat, face, drop))
        first += width + pier
    for i, x in enumerate(posts):
        y = max(1.48, min(springs[i : i + 2]) + 0.05)
        g.pier(x, pier, y, cutwater, mat=mat)
        if emblem:
            h = g.h(x) - 0.59 - y
            g.medallion(x, y + h * 0.51, min(1.68, h * 0.41), emblem == "N")
    g.deck(face, walk, face if style in ("wall", "baluster") else DARK, style)
    return posts
