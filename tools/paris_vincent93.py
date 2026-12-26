"""Parvis Saint-Vincent, métro Jaurès et ponts de la Chapelle. Voir docs/v93/vincent.md."""

import argparse
import math
import re
from hashlib import sha256
from itertools import pairwise
from pathlib import Path

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_boulevards import cut
from paris_carrousel import CURB, GUTTER, ROAD
from paris_foy89 import Paving, Strip
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import (
    CLOSE,
    FAR,
    GLASS,
    IRON,
    LIME,
    MID,
    SHADE,
    STONE,
    WARM,
    Mesh,
    circle,
    sides,
)
from paris_hallespie import Ground

STEEL = (32, (102, 117, 118))
ZINC = (32, (154, 164, 164))
SETTS = (36, (169, 160, 149))
VINCENT = Frame(4559.73, -2378.545, -1.3823)


def parvis(patch):
    # The long cheek walls had been continued through the upper crossing.
    # Preserve the carved ends, original plinths, stairs and entire portico.
    old = patch.building(49828)
    if (
        sha256(old).hexdigest()
        != "30fab2f4d80a5f6e68c16928962934cd502b84fa26e1e21dd4fdefe562ab63c9"
    ):
        raise ValueError("Check Saint-Vincent")
    uv = VINCENT.local(old["p"][:, :, ::2])
    u, v = uv.transpose(2, 0, 1)
    wall = (
        (abs(u.min(1) + 13.89) < 0.002)
        & (abs(u.max(1) + 1.41) < 0.002)
        & (abs(v).min(1) > 10.2)
    )
    if wall.sum() != 12:
        raise ValueError(f"Check cheek walls: {wall.sum()}")
    g = Mesh(VINCENT.world)
    for side in (-10.86, 10.86):
        # Remove the old transverse end triangles too, before reinstating the two returns.
        wall |= ((abs(u + 13.89).max(1) < 0.002) | (abs(u + 1.41).max(1) < 0.002)) & (
            abs(v - side).max(1) < 0.652
        )
        for a, b in [(-13.89, -12.97), (-6.74, -1.41)]:
            g.box(a, side - 0.65, b, side + 0.65, 22.33, 27.56, LIME)
            g.box(a - 0.04, side - 0.71, b + 0.04, side + 0.71, 27.56, 27.68, STONE)
    patch.rebuild_structure(49828, np.concatenate((old[~wall], next(g.emit())[2])))
    s = Strip(
        VINCENT.world([0, 0]),
        VINCENT.world([1, 0]),
        (-12.9, -16, -6.8, 16),
        [(-13, 25.39), (-7, 25.39)],
    )
    # Blend back to the old footway over the last four metres on both ends.
    for z in (-11.21, 11.21):
        s.edges.append(sh.LineString(s.world([(-13, z), (-6.7, z)])))
    return s


def stairs(a, b, n, top, base, half):
    # OSM length includes both transitions. IGN constrains the rise.
    length = np.linalg.norm(np.subtract(b, a))
    pitch = (length - 0.20) / (n - 1)
    s = Strip(
        a,
        b,
        (-3, -half, length + 3, half),
        [(-3, top + 0.08), (0.10, top), (length, top), (length + 3, top - 0.10)],
        (0.10, pitch, n, (base - top) / n),
        (-half + 0.08, -half + 0.25, half - 0.25, half - 0.08),
    )
    g = Mesh(s.world)
    for v in (-half + 0.14, half - 0.14):
        g.beam(
            (-0.2, v, top + 0.98),
            (length + 0.2, v, base + 0.98),
            0.06,
            IRON,
            FAR,
            0.073,
            True,
        )
        g.beam(
            (-0.10, v, top + 0.05),
            (length + 0.10, v, base + 0.05),
            0.19,
            WARM,
            FAR,
            0.35,
            True,
        )
        for u in np.linspace(0.05, length - 0.05, 5):
            g.post(
                (u, v),
                0.036,
                s.floor(u) - 0.09,
                top + 0.97 + (base - top) * (u + 0.20) / (length + 0.40),
                IRON,
                FAR,
            )
    return s, g


def jaures(patch):
    # OSM 784328603, aerial station. Retain the split roof and the open slot
    # above the tracks. Recess the underside between the actual masonry piers.
    s = Strip(
        (5901.36, -2692.73),
        (5919.05, -2692.27),
        (3.30, -5.24, 22.3, 6.43),
        [(-4, 24.67), (0, 24.52), (8, 24.24), (18, 24.0), (27, 23.96)],
        gutters=(-3.59, -3.41, -3.25, 3.25, 3.41, 3.59),
    )
    f = Strip((5905, -2691.6), (5920, -2691.6), (0, -24, 18, 24), [(0, 24)])
    for i, layer, detail, size, _, m in nearby(ROOT, (5907, -2700, 5922, -2682)):
        if i != 13595:
            continue
        if (
            sha256(m).hexdigest()
            != "b999f0fc9006e2b803f5ec5cf503a727f580a75d25bb0027f146af1cb659904e"
        ):
            raise ValueError("Check Jaurès")
        result = cut(m, f, 0, 18, 21.82, 31.05)
        patch.replace(i, len(m), size, layer, detail, result)
        break
    else:
        raise ValueError("Missing station")
    g = Mesh(f.world)
    g.box(2.62, -21.84, 16.79, 21.84, 30.77, 31.15, IRON, bottom=True)
    for z in (-22.50, -7.54, 7.53, 21.88):
        for x in (2.53, 16.68):
            g.box(x - 0.82, z - 0.94, x + 0.82, z + 0.94, 22.44, 30.79, STONE)
            g.box(x - 0.98, z - 1.10, x + 0.98, z + 1.10, 22.42, 24.94, SHADE)
            g.box(x - 1.02, z - 1.15, x + 1.02, z + 1.15, 30.13, 30.62, WARM)
            for y in np.arange(25.28, 30.1, 0.55):
                g.box(
                    x - 0.85, z - 0.97, x + 0.85, z + 0.97, y, y + 0.045, SHADE, CLOSE
                )
    for z in np.linspace(-21, 21, 15):
        g.box(2.48, z - 0.12, 16.86, z + 0.12, 30.48, 30.79, STEEL, bottom=True)
    for x, side in [(2.32, -1), (16.93, 1)]:
        g.box(x - 0.32, -22.2, x + 0.32, 22.2, 30.63, 32.53, IRON, bottom=True)
        for y in (30.63, 32.43):
            g.box(x - 0.43, -22.3, x + 0.43, 22.3, y, y + 0.14, STEEL)
        g.box(x - 0.31, -22.2, x + 0.31, 22.2, 32.51, 37.31, GLASS)
        for a, b in pairwise(np.linspace(-22.2, 22.2, 31)):
            edge = x + side * 0.36
            g.beam((edge, a, 30.74), (edge, (a + b) / 2, 32.45), 0.093, STEEL, MID)
            g.beam((edge, (a + b) / 2, 32.45), (edge, b, 30.74), 0.093, STEEL, MID)

            g.box(x - 0.36, a - 0.055, x + 0.36, a + 0.055, 32.51, 37.64, IRON, MID)
        g.box(x - 0.4, -22.3, x + 0.4, 22.3, 36.98, 37.67, IRON)
    return s, g


# Coordinates follow the southern carriageways (OSM 13987719, 31297649).
# Heights: longitudinal distance, roadway south, roadway north, metro rail, truss crest.
NORD = [
    (0, 31.31, 30.75, 36.79, 44.08),
    (10, 31.36, 31.02, 36.80, 44.8),
    (25, 31.46, 31.14, 36.8, 45.0),
    (40, 31.41, 31.15, 36.78, 44.5),
    (50, 31.35, 31.14, 36.78, 43.6),
    (61, 31.27, 31.08, 36.76, 42.15),
    (80, 31.0, 30.90, 36.26, 43.82),
    (95, 30.77, 30.73, 35.84, 44.1),
    (110, 30.46, 30.44, 35.40, 43.55),
    (122, 30.22, 30.20, 35.05, 42.41),
    (132, 30.03, 30.01, 34.75, 40.86),
]
EST = [
    (0, 26.58, 26.37, 32.70, 38.50),
    (10, 26.52, 26.36, 32.58, 39.6),
    (20, 26.48, 26.31, 32.5, 40.30),
    (32, 26.41, 26.25, 32.37, 40.6),
    (40, 26.32, 26.19, 32.29, 40.51),
    (52, 26.20, 26.02, 32.15, 39.94),
    (60, 26.06, 25.94, 32.04, 39.3),
    (67, 25.97, 25.80, 31.94, 38.4),
]


class Deck:
    def __init__(self, a, b, profile, left, right, skew, span):
        self.axis = Strip(a, b, (-10, left, span + 20, right), [(0, 0)])
        self.profile = np.array(profile).T
        self.left, self.right, self.skew, self.span = left, right, skew, span
        self.gutters = [
            left,
            -28.65,
            -28.48,
            -28.32,
            -21,
            -20.82,
            -20.68,
            -4.10,
            -3.96,
            -3.78,
            4.52,
            4.68,
            4.85,
            right,
        ]
        self.material = [
            SETTS,
            CURB,
            GUTTER,
            ROAD,
            GUTTER,
            CURB,
            SETTS,
            CURB,
            GUTTER,
            ROAD,
            GUTTER,
            CURB,
            SETTS,
        ]

    def road(self, u, v):
        x, s, n, _, _ = self.profile
        y = np.interp(u, x, s) + (np.interp(u, x, n) - np.interp(u, x, s)) * np.clip(
            -v / 24, 0, 1
        )
        return (
            y
            + 0.11
            * (np.clip((-v - 28.48) / 0.17, 0, 1) + np.clip((v - 4.68) / 0.17, 0, 1))
            + 0.29 * np.clip(np.minimum(v + 20.82, -3.96 - v) / 0.14, 0, 1)
        )

    def approach(self, east):
        # Oblique abutments. Only recut the approach and the first metre
        # under each end. Never project the deck all the way down on the railway.
        k = self.skew if east else -0.455
        end = self.span if east else 0
        sign = -1 if east else 1

        def at(t, z):
            return self.axis.world((t * sign + end + k * z, z))

        s = Strip(at(0, 0), at(1, 0), (-6, self.left, 1, self.right), [(0, 0)])
        s.area = sh.Polygon(
            [
                at(t, z)
                for t, z in [
                    (-6, self.left),
                    (-6, self.right),
                    (1, self.right),
                    (1, self.left),
                ]
            ]
        )
        s.edges = [s.area.boundary] + [
            sh.LineString([at(t, self.left), at(t, self.right)])
            for t in (-3, -0.05, 0.08, 0.54)
        ]
        s.edges.extend(sh.LineString([at(-6, z), at(1, z)]) for z in self.gutters[1:-1])
        s.join = (self, k, end, sign)
        return s

    def bridge(self):
        g = Mesh(self.axis.world)

        def point(t, v):
            x = -0.455 * v + t * (self.span + (self.skew + 0.455) * v)
            return x, v, self.road(x, v)

        ts = np.linspace(0, 1, 1 + round(self.span / 8))
        for t, r in pairwise(ts):
            for (v, w), mat in zip(pairwise(self.gutters), self.material):
                q = [point(t, v), point(t, w), point(r, w), point(r, v)]
                g.quad(*q, mat, uv=[p[:2] for p in q])
            edge = [
                point(t, self.left),
                point(t, self.right),
                point(r, self.right),
                point(r, self.left),
            ]
            g.quad(*[(x, z, y - 0.79) for x, z, y in reversed(edge)], SHADE)
            for z in (self.left, self.right):
                a, _, h = point(t, z)
                b, _, y = point(r, z)
                g.quad((a, z, h), (b, z, y), (b, z, y - 0.79), (a, z, h - 0.79), WARM)
                for lift, width in ((0.1, 0.18), (0.61, 0.055), (1.17, 0.085)):
                    g.beam((a, z, h + lift), (b, z, y + lift), width, IRON, FAR)
                for j in np.linspace(a, b, 9, endpoint=False):
                    base = self.road(j, z)
                    g.box(
                        j - 0.033,
                        z - 0.033,
                        j + 0.033,
                        z + 0.033,
                        base + 0.03,
                        base + 1.18,
                        IRON,
                        MID,
                    )
        for z in (self.left, self.right):
            for t in (0, 1):
                u, _, h = point(t, z)
                g.box(u - 0.32, z - 0.32, u + 0.32, z + 0.32, h - 0.33, h + 1.22, WARM)
        # Small transverse girders below the roadway, leaving the railway clear.
        for t in ts[1:-1]:
            a, b = point(t, self.left + 0.19), point(t, self.right - 0.19)
            g.beam(
                (*a[:2], a[2] - 0.90),
                (*b[:2], b[2] - 0.90),
                0.43,
                STEEL,
                FAR,
                0.39,
                True,
            )
        self.viaduct(g)
        return g

    def viaduct(self, g):
        stations, _, _, track, crest = self.profile
        count = round(self.span / 3)
        ends = [2, 61, 132] if self.span == 132 else [2, 56]
        for x in ends:
            h = np.interp(x, stations, track)
            for v in (-15.96, -8.22):
                b = self.road(x, v)
                g.box(x - 0.98, v - 0.82, x + 0.98, v + 0.82, b - 0.67, h - 1.07, SHADE)
                g.box(x - 1.26, v - 1.10, x + 1.26, v + 1.10, b - 0.41, b + 0.42, WARM)
                g.box(x - 1.3, v - 1.1, x + 1.3, v + 1.1, h - 1.66, h - 0.97, STONE)
        for a, b in pairwise(np.linspace(ends[0] - 0.95, ends[-1] + 0.95, count + 1)):
            y, z = np.interp([a, b], stations, track)
            h, j = np.interp([a, b], stations, crest)
            g.beam((a, -12.09, y - 0.68), (b, -12.09, z - 0.68), 8.36, IRON, FAR, 1.14)
            if a == ends[0] - 0.95:
                g.wall((a, -16.27), (a, -7.91), y - 1.25, y - 0.11, IRON)
            if b == ends[-1] + 0.95:
                g.wall((b, -7.91), (b, -16.27), z - 1.25, z - 0.11, IRON)
            for v in (-14.83, -13.40, -10.78, -9.35):
                g.beam((a, v, y - 0.05), (b, v, z - 0.05), 0.08, ZINC, MID, 0.15)
            for v in (-16.18, -8.0):
                g.beam((a, v, y - 0.37), (b, v, z - 0.37), 0.42, STEEL, FAR, 1.13)
                g.beam((a, v, h - 0.14), (b, v, j - 0.14), 0.41, ZINC, FAR, 0.34)
                g.box(a - 0.14, v - 0.14, a + 0.14, v + 0.14, y - 0.25, h - 0.08, STEEL)
                g.beam((a, v, y), (b, v, j - 0.12), 0.20, STEEL, FAR, 0.23)
                g.beam((b, v, z), (a, v, h - 0.14), 0.105, ZINC, MID)
            g.beam((a, -16.18, h - 0.23), (a, -8, h - 0.23), 0.17, STEEL, FAR, 0.23)
        for v in (-16.18, -8.0):
            g.box(b - 0.14, v - 0.14, b + 0.14, v + 0.14, z - 0.25, j - 0.08, STEEL)


class Pavements(Paving):
    def __init__(self, parvis, maubeuge, quai, stairs, joins):
        self.parvis, self.maubeuge, self.quai = parvis, maubeuge, quai
        self.joins = joins
        super().__init__([parvis, maubeuge, quai, *stairs, *joins])

    def profile(self, coords, initial):
        pts = coords.astype(np.float32).astype(float)
        for s in self.strips:
            d = sh.distance(s.area, sh.points(pts))
            use = d < 0.72
            u, v = s.local(pts[use]).T
            if s in self.joins:
                deck, k, end, sign = s.join
                u, v = deck.axis.local(pts[use]).T
                t = (u - end - k * v) * sign
                y = deck.road(u, v) + np.interp(
                    t, [-0.05, 0.08, 0.54, 1], [0.012, -0.08, -0.39, -0.62]
                )
            elif s is self.parvis:
                # The limestone landing at 25.66 stays just above this apron.
                y = 25.36 + np.clip((16 - abs(v)) / 4.79, 0, 1) * 0.267
            else:
                y = s.floor(u)
                if s in (self.maubeuge, self.quai):
                    y += 0.108 * (
                        np.clip((s.gutters[1] - v) / 0.175, 0, 1)
                        + np.clip((v - s.gutters[4]) / 0.175, 0, 1)
                    )
            initial[use] += (y - initial[use]) * (1 - d[use] / 0.72)
        return initial

    def label(self, coords, mesh):
        super().label(coords, mesh)
        for s in (self.maubeuge, self.quai, *self.joins):
            inside = sh.contains_xy(s.area, *coords.mean(1).T)
            if s in self.joins:
                deck = s.join[0]
                uv = deck.axis.local(coords[inside])
                edges, materials = deck.gutters, deck.material
            else:
                uv = s.local(coords[inside])
                edges = [-100, *s.gutters, 100]
                materials = [SETTS, CURB, GUTTER, ROAD, GUTTER, CURB, SETTS]
            part = mesh[inside]
            part["uv"] = uv
            v = uv.mean(1)[:, 1]
            for (a, b), m in zip(pairwise(edges), materials):
                take = (a <= v) & (v < b)
                part["id"][take] = m[0]
                part["rgb"][take] = m[1]
                part["tag"][take] = m[2] if len(m) > 2 else 0
            mesh[inside] = part


def lariboisiere(patch, s):
    # Hospital boundary 24026124, parallel sidewalk 1192945529.
    # The nearest lamp had been snapped to the excavation below the wall.
    for i, layer, detail, size, _, m in nearby(ROOT, (4817, -2938, 4825, -2928)):
        if i != 48071:
            continue
        if (
            sha256(m).hexdigest()
            != "e90991bfde88f7aebf1d6ef8fed2990f5f0bcce350c2f36bb7e0ec025d5aca08"
        ):
            raise ValueError("Check Maubeuge lanterns")
        result = m.copy()
        u, v = s.local(m["p"][:, :, ::2]).mean(1).T
        for x in (10.3, 39.15):
            near = (abs(u - x) < 0.5) & (abs(v - 7.44) < 0.5)
            if near.sum() != 48:
                raise ValueError("Check lantern survey")
            y = m["p"][near, :, 1].min()
            result["p"][near, :, 1] += s.floor(x) - y - 0.07
        patch.replace(i, len(m), size, layer, detail, result)
        break
    else:
        raise ValueError("Missing lanterns")
    g = Mesh(s.world)
    for a, b in pairwise(np.linspace(-9, 43, 14)):
        y, z = s.floor(a), s.floor(b)
        g.quad(
            (a, 7.87, 17.4),
            (b, 7.87, 17.4),
            (b, 7.87, z + 0.47),
            (a, 7.87, y + 0.47),
            WARM,
        )
        g.beam((a, 7.87, y + 0.29), (b, 7.87, z + 0.29), 0.39, STONE, FAR, 0.43)
        g.beam((a, 7.87, y + 0.52), (b, 7.87, z + 0.52), 0.46, LIME, FAR, 0.11)
        g.beam((a, 7.87, y + 1.57), (b, 7.87, z + 1.57), 0.085, IRON, FAR)
        g.box(a - 0.09, 7.78, a + 0.09, 7.96, y + 0.51, y + 1.72, IRON)
        for t in np.linspace(a, b, 13, endpoint=False)[1:]:
            g.box(
                t - 0.02,
                7.85,
                t + 0.02,
                7.89,
                s.floor(t) + 0.54,
                s.floor(t) + 1.58,
                IRON,
                CLOSE,
            )
    return g


def canopies(patch):
    # These are crown maxima on the one-metre grid, not surveyed tree roots.
    # Follow the adjacent municipal row, preserving size, species and colour.
    adjustments = {
        40793: (
            "b30f861df4fc472cf81c6041b1d2dda7e08986e31bc1a403bec0f2018106142f",
            4603.5,
            -2446.5,
            4599.65,
            25.764,
            -2446.51,
        ),
        42242: (
            "85a5d09030b9f9129a0fd266097d332df78be3034251fd9988e4e2d76f52ecd6",
            5436.5,
            -1829.5,
            5431.46,
            13.297,
            -1826.90,
        ),
    }
    for i, layer, detail, size, _, m in nearby(
        ROOT, (4590, -2450, 5440, -1825), include_relief=False
    ):
        if i not in adjustments:
            continue
        digest, x, z, u, y, v = adjustments[i]
        if sha256(m).hexdigest() != digest or layer != 3:
            raise ValueError("Check tree row")
        result = m.copy()
        pick = (m[:, 0] == x) & (m[:, 2] == z)
        if pick.sum() != 1:
            raise ValueError("Check crown")
        result[pick, :3] = u, y - 0.34, v
        patch.replace(i, len(m), size, layer, detail, result)


def menars(patch):
    """Rue Ménars, contrôle transversal du 2e. Voir docs/v93/inspection-2-3.md."""
    rows = None
    floors = []
    for i, layer, _, size, box, mesh in nearby(ROOT, (3588, -1377, 3591, -1374)):
        if layer == 0:
            floors.append(patch.terrain(i, size, box, mesh)[-1])
        if i == 38601:
            rows, packed = mesh.copy(), size
    if (
        38601 in patch.claimed
        or rows is None
        or sha256(rows).hexdigest()
        != "b05a3a75b3371454998e7f20538d90b6d06c53253f7dea1f757969fefa564f17"
    ):
        raise ValueError("Check Ménars tree group")
    ground = Ground(floors)
    (row,) = np.flatnonzero(np.hypot(rows[:, 0] - 3589.74, rows[:, 2] + 1375.94) < 0.05)
    assert row == 2 and int(rows[row, 8]) == 7
    g = Mesh(np.asarray)
    grade = ground(*rows[row, [0, 2]])
    # IGN classe 5 P95 moins classe 2 médiane, coupe d'un mètre sur cinq.
    # Modèle 7 de metro.iks. Raccorder le fût au prototype de même section et teinte.
    r = rows[row]
    r[3] = (9.43 - 3.40) / (9.829 - 2.395)
    r[1] = grade + 9.43 - 9.829 * r[3]
    foot = r[1] - np.float32(0.4) * r[3]
    loop = circle((r[0], r[2]), 0.16 * r[3] * math.sqrt(2.0), 4, math.pi / 4.0 - r[4])
    color = tuple((np.array([81, 70, 57]) * r[5:8]).astype(int))
    for a, b in sides(loop):
        g.wall(a, b, grade - 0.16, foot, (0, color))
    patch.replace(38601, len(rows), packed, 3, 0, rows)
    patch.add(g)


def build(dest):
    files = re.findall(
        r'"([a-z]+\.ikh)"',
        (ROOT.parents[1] / "src/metro.hpp")
        .read_text()
        .split("districtFiles{")[1]
        .split("};")[0],
    )
    patch = Overlay(ROOT, files[: files.index("garesnouveau.ikh") + 1])
    if patch.base != 53990:
        raise ValueError("Check preceding districts")
    liszt = parvis(patch)
    quay, station = jaures(patch)
    # OSM 29700407 and 52245761, high to low.
    fenelon, f = stairs(
        (4524.79, -2384.57), (4524.06, -2377.22), 22, 25.15, 21.88, 1.55
    )
    bossuet, b = stairs(
        (4595.78, -2369.55), (4593.98, -2363.64), 21, 25.04, 21.90, 1.48
    )
    maubeuge = Strip(
        (4824.7, -2943.67),
        (4815.1, -2917.93),
        (-9, -5.6, 43, 7.77),
        [
            (-9, 28.47),
            (-1, 28.16),
            (8, 27.94),
            (12, 27.85),
            (25, 27.59),
            (34, 27.38),
            (43, 27.19),
        ],
        gutters=(-2.61, -2.43, -2.27, 1.93, 2.09, 2.27),
    )
    wall = lariboisiere(patch, maubeuge)
    canopies(patch)
    decks = [
        Deck((4908.78, -2993.0), (4987.89, -3001.14), NORD, -33.5, 10.6, 0.0, 132),
        Deck((5352.85, -3008.06), (5404.59, -3007.06), EST, -33.02, 8.52, -0.425, 52),
    ]
    plan = Pavements(
        liszt,
        maubeuge,
        quay,
        [fenelon, bossuet],
        [d.approach(side) for d in decks for side in (False, True)],
    )
    recut(
        ROOT, patch, plan, np.asarray, np.asarray, "Vincent", (0, 5, 20, 21, 32, 36, 41)
    )
    print("Replacements", sorted(patch.records))
    for g in [station, f, b, wall, *[d.bridge() for d in decks]]:
        patch.add(g)
    menars(patch)
    patch.save(dest)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    build(parser.parse_args().output)
