"""Châtelet stage fronts and the open RER canopy. Repack after guichets.ikh."""

import argparse
import json
import math
import re
from itertools import pairwise
from pathlib import Path

import numpy as np
import shapely as sh
from paris_architecture import ROOT
from paris_beaubourg_frame import Frame
from paris_cite_letters import inscription
from paris_halles import Overlay, nearby, retile
from paris_halles_mesh import CLOSE, FAR, GLASS, IRON, LIME, MID, SLATE, STONE, TRIM, Mesh
from paris_mandela import TerrainCut

DATA = Path(__file__).with_suffix(".json")
NAV = Frame(4149.65, -361.30, -0.282)
WEST = Frame(4173.0, -54.4, -1.176)
EAST = Frame(4245.66, -22.15, 1.955)
PAVEMENT = (36, (166, 162, 158))
LANDING = 8.67
BOTTOM = 3.27
LENGTH = 10.8
CENTRE = 0.65
HALF = 3.8


def previous():
    header = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(r'"([a-z]+\.ikh)"', header.split("districtFiles{")[1].split("};")[0])
    return names[: names.index("guichets.ikh") + 1]


class Well(TerrainCut):
    """The terrain is the actual incline under the individual escalator steps."""

    def __init__(self):
        self.local, self.world = NAV.local, NAV.world
        self.rim = {}
        self.inside = sh.box(CENTRE - HALF, -16, CENTRE + HALF, -1.4)
        self.cutout = sh.transform(self.inside.buffer(0.72, join_style="mitre"), self.world)

    def height(self, u, v):
        return LANDING

    def floor(self, root, patch):
        tiles = []
        for i, layer, _, size, bounds, original in nearby(root, self.cutout.bounds):
            if layer != 0:
                continue
            size, bounds, mesh = patch.terrain(i, size, bounds, original)
            kept = self.cut(mesh)
            if kept is not None:
                tiles.append((i, len(mesh), size, bounds, kept))
        if [t[0] for t in tiles] != [1904]:
            raise ValueError("Navarre terrain cell changed")
        g = Mesh(self.world)
        self.transition(g, PAVEMENT)
        # A continuous field of dry triangles also covers the bottom and
        # the narrow strip underneath the vertical back wall.
        for (z, y), (v, h) in pairwise(
            [
                (-16, LANDING),
                (-15.6, BOTTOM),
                (-1.6 - LENGTH, BOTTOM),
                (-1.6, LANDING),
                (-1.4, LANDING),
            ]
        ):
            a, b = CENTRE - HALF, CENTRE + HALF
            g.quad((a, z, y), (a, v, h), (b, v, h), (b, z, y), IRON)
        retile(g, tiles, patch)


def remove_shell(root, patch):
    # This building spans the edge of two source blocks. One was already
    # modified by the city roof pass. Use the last packed geometry.
    for i, layer, _, size, _, mesh in nearby(root, (4137, -388, 4159, -357)):
        if i not in (15422, 15423):
            continue
        if i in patch.structures:
            mesh = patch.building(i)
        u, v = NAV.local(mesh["p"][:, :, ::2]).mean(axis=1).T
        drop = (abs(u) < 10) & (v > -27) & (v < 5)
        if int(drop.sum()) != {15422: 7, 15423: 35}[i]:
            raise ValueError("Unexpected canopy shell")
        if i in patch.structures:
            patch.rebuild_structure(i, mesh[~drop])
        else:
            patch.replace(i, len(mesh), size, layer, 0, mesh[~drop])


CEDAR = (0, (162, 102, 62))
BRASS = (43, (185, 151, 98))
STEEL = (43, (131, 133, 128))
DARK = (43, (48, 51, 55))
BLUE = (0, (33, 58, 100))
WHITE = (0, (242, 239, 214))
CLEAR = (24, (152, 183, 184), 242)


def letters(g, x, z, y, text, step, mat=WHITE, lod=CLOSE):
    inscription(g, lambda a, b, h: (a + x, b, h), text, y, z, step, mat, lod)


def concourse(g, a, b):
    # The far end represents the next corridor in forced perspective. Keep
    # the passenger turning area clear in front of this shallow relief.
    lamp = (14, (246, 235, 197))
    tile = (0, (194, 204, 202))
    band = (0, (33, 99, 111))
    g.box(a, -16, b, -15.51, BOTTOM, LANDING + 0.21, DARK)
    g.box(a, -15.56, b, -15.45, 6.3, LANDING + 0.21, tile)
    for x in (a, b):
        g.wall((x, -15.78), (x, -1.6), BOTTOM, LANDING, tile)
        s = 1 if x == a else -1
        g.wall((x + s * 0.013, -15.45), (x + s * 0.013, -5.4), 7.92, 8.15, band, MID)
        g.beam((x + s * 0.05, -15.25, 8.38), (x + s * 0.05, -4.45, 8.38), 0.104, lamp, MID)
    for j in range(8):
        for i in range(17):
            x = a + 0.03 + (b - a) * i / 17
            z = -15.426
            h = 6.30 + j * 0.311
            g.wall(
                (x, z),
                (x + 0.421, z),
                h,
                h + 0.288,
                (0, ((224, 228, 222), (204, 214, 209), (217, 223, 213))[(j * 2 + i) % 3]),
                CLOSE,
            )
    g.box(a, -15.46, b, -15.29, 6.46, 7.44, BLUE)
    letters(g, CENTRE, -15.246, 6.89, "CHATELET LES HALLES", 0.069, lamp)
    for u, label, col in ((-1.6, "METRO", (0, (243, 187, 45))), (1.6, "RER", (0, (70, 202, 183)))):
        x = CENTRE + u
        letters(g, x, -15.246, 6.55, label, 0.054, lamp)
        g.tri(
            (x - 0.98, -15.235, 6.78),
            (x - 0.82, -15.235, 6.78),
            (x - 0.9, -15.235, 6.54),
            col,
            CLOSE,
        )
    for x in (a + 0.24, CENTRE, b - 0.24):
        g.box(x - 0.21, -15.5, x + 0.21, -15.01, BOTTOM, 6.42, tile)
        g.box(x - 0.23, -15.51, x + 0.23, -14.99, BOTTOM, BOTTOM + 0.28, band)
    for x in (CENTRE - 1.79, CENTRE + 1.79):
        for i in range(5):
            depth = -15.04 - i * 0.102
            w = 1.38 - i * 0.193
            low = BOTTOM + 0.032 + i * 0.17
            hi = 6.22 - i * 0.296
            g.beam((x - w, depth, hi), (x + w, depth, hi), 0.107, lamp, MID)
            if i == 4:
                g.wall((x - w, depth), (x + w, depth), low, hi, GLASS)
                continue
            for s in (-1, 1):
                u = x + s * w
                v = x + s * (w - 0.193)
                g.quad(
                    (u, depth, low),
                    (u, depth, hi),
                    (v, depth - 0.102, hi - 0.296),
                    (v, depth - 0.102, low + 0.17),
                    STEEL,
                    MID,
                )
            g.quad(
                (x - w, depth, low),
                (x + w, depth, low),
                (x + w - 0.193, depth - 0.102, low + 0.17),
                (x - w + 0.193, depth - 0.102, low + 0.17),
                PAVEMENT,
            )
    g.box(a, -15.42, b, -14.75, 7.86, 8.01, STEEL, bottom=True)
    g.box(a + 0.2, -14.85, b - 0.2, -14.71, 7.8, 7.94, lamp)


def entrance(g, controls):
    # A shallow barrel with a rounded back, tapered width and a projecting
    # wooden fascia. Its true surface is the contact roof from below too.
    rows = [(-24.68, 0.37, 1.64, 12.42, 12.48), *controls["ribs"]]
    rings = []
    for z, lo, hi, edge, crown in rows:
        ring = [
            (lo + (hi - lo) * s, z, edge + 4 * s * (1 - s) * (crown - edge))
            for s in np.linspace(0, 1, 9)
        ]
        rings.append(ring)
        g.strips([(x, v, y - 0.135) for x, v, y in ring], 0.14, CEDAR, FAR, 0.235)
    for lower, upper in pairwise(rings):
        for j in range(8):
            g.quad(lower[j], upper[j], upper[j + 1], lower[j + 1], CLEAR)
    for k in (0, -1):
        for a, b in pairwise([r[k] for r in rings]):
            g.beam(a, b, 0.113, STEEL, FAR)
            for s in (0, 0.5):
                x, z, y = np.array(a) * (1 - s) + np.array(b) * s
                g.box(x - 0.055, z - 0.066, x + 0.055, z + 0.066, 8.85, y - 0.13, CEDAR)
            g.beam((*a[:2], 8.87), (*b[:2], 8.87), 0.26, STEEL, FAR, 0.43)
            g.wall(a[:2], b[:2], 7.9, 8.74, PAVEMENT)
    a, b = rings[0][0], rings[0][-1]
    g.wall(a[:2], b[:2], 8.45, 12.38, CEDAR)
    # A transom over four bays, with wide jambs separating the entries.
    for j in range(5):
        x = CENTRE + 3.46 * (j - 2)
        g.box(x - 0.23, -0.88, x + 0.23, -0.14, 8.12, 12.54, STEEL)
    g.box(-6.56, -0.88, 7.88, -0.14, 11.925, 12.54, DARK, bottom=True)
    for j, word in enumerate(("M", "CHATELET", "LES HALLES", "RER")):
        x = CENTRE + 3.46 * (j - 1.5)
        g.box(x - 1.38, -0.144, x + 1.38, -0.105, 12, 12.46, BLUE, MID)
        letters(g, x, -0.084, 12.085, word, 0.055)
    # The portal's bottom flight is deliberately terminated behind a screen.
    a, b = CENTRE - HALF, CENTRE + HALF
    concourse(g, a, b)
    # Four escalator channels. The incline underneath has continuous collision.
    for j in range(5):
        x = a + (b - a) * j / 4
        profile = [
            (x, -0.995, LANDING + 0.92),
            (x, -1.6, LANDING + 0.92),
            (x, -1.6 - LENGTH, BOTTOM + 0.92),
            (x, -12.65, BOTTOM + 0.92),
        ]
        g.strips(profile, 0.102, DARK, FAR, 0.108)
        for p, q in pairwise(profile):
            g.quad(p, q, (*q[:2], q[2] - 0.924), (*p[:2], p[2] - 0.924), CLEAR)
            g.beam((*p[:2], p[2] - 0.82), (*q[:2], q[2] - 0.82), 0.19, STEEL, FAR, 0.26)
        g.box(x - 0.075, -1.10, x + 0.075, -0.96, LANDING - 0.04, LANDING + 0.91, DARK)
    for i in range(30):
        z = -1.60 - i * 0.36
        y = LANDING - i * 0.18 + 0.012
        g.quad((a, z, y), (b, z, y), (b, z - 0.36, y), (a, z - 0.36, y), STEEL, FAR)
        g.wall((a, z - 0.36), (b, z - 0.36), y - 0.18, y, IRON)
        g.beam((a, z - 0.314, y + 0.01), (b, z - 0.314, y + 0.01), 0.035, BRASS, TRIM, 0.019)
    # Station map kiosk east of the canopy.
    g.box(8.82, 2.52, 10.05, 2.80, 8.25, 10.78, DARK)
    g.box(8.88, 2.78, 10.0, 2.83, 9.0, 10.37, WHITE, MID)
    for r in range(4):
        g.beam(
            (8.96, 2.85, 9.12 + r * 0.21),
            (9.90, 2.85, 9.66 + r * 0.18),
            0.024,
            (DARK, BLUE, CEDAR, BRASS)[r],
            TRIM,
        )
    letters(g, 9.44, 2.84, 10.47, "M RER", 0.044)


def stage_cut(root, patch, frame, back, region, ids):
    """Cut only the front portion of the building and protruding balconies.

    Some triangles continue all the way to the stage house. Clip those in
    place and carry their own UVs to the seam instead of dropping the roof.
    """
    touched = set()
    for i, layer, detail, size, _, mesh in nearby(root, region):
        if i not in ids:
            continue
        if i in patch.structures:
            mesh = patch.building(i)
        uv = frame.local(mesh["p"][:, :, ::2])
        select = (
            (np.abs(uv[:, :, 0].mean(axis=1)) < 26)
            & (uv[:, :, 1].max(axis=1) > back)
            & (uv[:, :, 1].mean(axis=1) < 5)
        )
        if not select.any():
            raise ValueError(f"No stage at {i}")
        clipped = []
        for tri, points in zip(mesh[select], uv[select]):
            ring = []
            for j in range(3):
                a, b = points[j - 1, 1] - back, points[j, 1] - back
                if a * b < 0:
                    t = a / (a - b)
                    vertex = tri[j].copy()
                    for key in ("p", "uv"):
                        vertex[key] = (1 - t) * tri[j - 1][key].astype(float) + t * tri[j][
                            key
                        ].astype(float)
                    ring.append(vertex)
                if b <= 0:
                    ring.append(tri[j])
            for j in range(2, len(ring)):
                face = np.array([ring[0], ring[j - 1], ring[j]], dtype=mesh.dtype)
                a, b, c = face["p"].astype(float)
                if np.linalg.norm(np.cross(b - a, c - a)) > 1.0e-6:
                    clipped.append(face)
        kept = np.concatenate([mesh[~select], np.array(clipped, dtype=mesh.dtype).reshape(-1, 3)])
        if i in patch.structures:
            patch.rebuild_structure(i, kept)
        else:
            patch.replace(i, len(mesh), size, layer, detail, kept)
        touched.add(i)
    if touched != set(ids):
        raise ValueError(f"Stage sectors changed {set(ids)-touched}")


def arc(g, x, z, y, w, h, glass, radius=0.18, material=LIME):
    # Recessed glazing and a deep arch, not a cutout painted on the front.
    r = w / 2
    spring = h - r
    curve = [
        (x + r * math.cos(t), z, spring + r * math.sin(t)) for t in np.linspace(0, math.pi, 15)
    ]

    def back(p):
        return (p[0], z - 0.39, p[2])

    if spring > y:
        g.wall((x - r, z - 0.39), (x + r, z - 0.39), y, spring, glass)
        for u in (x - r, x + r):
            g.wall((u, z - 0.39), (u, z), y, spring, STONE)
            g.beam((u, z, y), (u, z, spring), radius, material, MID)
    for p, q in pairwise(curve):
        g.tri((x, z - 0.39, spring), back(p), back(q), glass)
        g.quad(p, q, back(q), back(p), STONE)
    g.strips(curve, radius, material, FAR, 0.19)
    for a in range(-1, 2):
        u = x + a * w / 4
        g.beam((u, z - 0.355, y), (u, z - 0.355, spring), 0.06, STEEL, CLOSE)
    g.beam((x - r, z - 0.34, spring), (x + r, z - 0.34, spring), 0.065, STEEL, CLOSE)


def roundel(g, x, z, y, r, mat):
    ring = [(x + r * math.cos(t), z, y + r * math.sin(t)) for t in np.linspace(0, math.tau, 17)]
    for p, q in pairwise(ring):
        g.tri((x, z, y), p, q, mat)
    g.strips(ring, 0.17, LIME, MID, 0.1)


def theatre(g, controls, west):
    base = controls["base"][1]
    wall = controls["ledge"][1]
    crown = controls["attic"][1]
    drum = controls["sill"][1]
    ridge = controls["crest"][1]
    back = -13 if west else -8.5
    face = 0.11 if west else -0.14
    extent = 21.4 if west else 21.05
    # Retain the old back-stage volume. The flat attic on the west is
    # set back from the colonnade, in contrast to the east loggia.
    # The two projecting wings cover the ends. Stop the central block
    # inside each wing so their visible return walls are not coplanar.
    g.box(-12.72, back - 0.08, 12.72, face - 0.53, 7.37, wall - 0.08, STONE)
    if west:
        g.box(-12.95, back - 0.1, 12.95, -4.88, wall - 0.12, crown - 0.42, STONE)
        for i in range(-2, 3):
            u = i * 4.89
            g.box(u - 0.95, -5.0, u + 0.95, -4.81, wall + 0.33, crown - 1.42, GLASS)
            for s in (-1, 1):
                g.beam((u + s, -4.78, wall + 0.28), (u + s, -4.78, crown - 1.33), 0.13, LIME, MID)
        for u in (-8.0, -3.0, 3.0, 8.0):
            g.post((u, -1.34), 0.35, wall, wall + 1.53, LIME, MID, 8)
            g.post((u, -1.34), 0.18, wall + 1.53, wall + 2.01, STONE, MID, 8)
    else:
        for i in range(-4, 5):
            u = i * 2.7
            g.box(u - 1.01, face - 0.59, u + 1.01, face - 0.49, 25.05, 28.28, GLASS)
            g.post((u, face - 0.19), 0.115, 25, 28.46, LIME, MID)
            for j in range(-2, 3):
                g.post((u + j * 0.37, face - 0.05), 0.067, 25.02, 25.81, STONE, CLOSE, 6)
    # The seven circular lights and the zinc forehead above the attic
    # meet the existing ridge behind the new section.
    plane = back + 1.04
    g.box(-13.73, back - 0.21, 13.73, plane, crown - 0.54, drum, STONE)
    for i in range(-3, 4):
        roundel(g, i * 3.75, plane + 0.035, (drum + crown) / 2, 0.83, DARK)
    g.box(-14.11, back - 0.2, 14.11, plane + 0.27, drum - 0.33, drum + 0.14, LIME)
    half = 13.84
    line = [
        (x, drum + 0.115 + (ridge - drum) * (0.99 - (x / half) ** 2))
        for x in np.linspace(-half, half, 23)
    ]
    for (a, y), (b, h) in pairwise(line):
        g.quad(
            (a, plane, y), (b, plane, h), (b, plane, drum - 0.08), (a, plane, drum - 0.08), SLATE
        )
        g.quad((a, plane, y), (a, back - 2.42, y), (b, back - 2.42, h), (b, plane, h), SLATE)
        # A short apron behind the new section meets the uneven original
        # roof. The cut is otherwise visible from above the stage house.
        g.quad(
            (a, back - 2.42, y),
            (b, back - 2.42, h),
            (b, back - 2.42, drum - 0.74),
            (a, back - 2.42, drum - 0.74),
            SLATE,
        )
        g.beam((a, plane, y), (a, back - 2.42, y), 0.072, STEEL, MID)
    # Sloped zinc roof of the attic, with stone parapets at each end.
    near = -4.92 if west else face - 0.6
    g.quad(
        (-12.78, near, wall + (0.12 if not west else 4.59)),
        (12.78, near, wall + (0.12 if not west else 4.59)),
        (12.78, plane, crown),
        (-12.78, plane, crown),
        SLATE,
    )
    bay = 4.90
    roofline = wall if west else 24.44
    for i in range(-2, 3):
        x = i * bay
        arc(g, x, face, base - 0.5, 3.54, base + 5.73, GLASS, 0.25)
        arc(g, x, face, base + 6.32, 3.92, roofline - 1.48, GLASS, 0.32)
        for k in (-1, 1):
            u = x + 0.89 * k
            g.beam((u, face - 0.28, base), (u, face - 0.28, base + 3.06), 0.078, BRASS, MID)
            g.beam(
                (u - 0.17 * k, face - 0.22, base + 1.03),
                (u - 0.17 * k, face - 0.22, base + 1.62),
                0.041,
                BRASS,
                TRIM,
            )
        g.beam(
            (x - 1.72, face - 0.265, base + 3.15),
            (x + 1.72, face - 0.265, base + 3.15),
            0.14,
            BRASS,
            MID,
        )
        for k in range(-5, 6):
            g.post((x + 0.355 * k, face + 0.08), 0.068, base + 6.12, base + 7.13, LIME, CLOSE, 6)
    for i in range(6):
        x = (i - 2.5) * bay
        g.box(x - 0.41, face - 0.58, x + 0.41, face + 0.12, base - 0.43, base + 6.31, LIME)
        g.post((x, face - 0.08), 0.32, base + 6.2, roofline - 3.34, LIME, FAR, 12)
        for h in (base + 6.3, roofline - 3.57):
            g.box(x - 0.54, face - 0.59, x + 0.54, face + 0.44, h, h + 0.27, LIME)
        if i in (1, 2, 3, 4):
            g.box(x - 0.35, face + 0.13, x + 0.35, face + 0.19, base + 0.95, base + 2.27, DARK, MID)
            g.box(
                x - 0.27,
                face + 0.17,
                x + 0.27,
                face + 0.21,
                base + 1.07,
                base + 2.19,
                BRASS if i % 2 else BLUE,
                MID,
            )
    for y, h in (
        (base + 6.1, 0.34),
        (base + 7.12, 0.145),
        (roofline - 0.35, 0.4),
        (wall - 0.23, 0.22),
    ):
        if west and h == 0.22:
            continue
        g.box(-12.94, face - 0.64, 12.94, face + 0.38, y, y + h, LIME)
    if west:
        for x in np.linspace(-12.0, 12.0, 76):
            g.post((x, face - 0.06), 0.08, wall, wall + 0.94, LIME, MID, 6)
        g.box(-12.63, face - 0.46, 12.63, face + 0.13, wall + 0.92, wall + 1.08, LIME)
    else:
        g.box(-12.15, face - 0.46, 12.15, face + 0.10, 25.79, 25.96, LIME)
        g.box(-12.15, face - 0.50, 12.15, face + 0.07, 28.36, 28.64, LIME)
    g.box(-6.19, face - 0.58, 6.19, face + 0.027, roofline - 1.16, roofline - 0.37, LIME)
    letters(
        g,
        0,
        face + 0.08,
        roofline - 0.95,
        "THEATRE DU CHATELET" if west else "THEATRE DE LA VILLE",
        0.12,
        DARK,
        MID,
    )
    for s in (-1, 1):
        wing = (extent + 12.62) / 2 * s
        lip = 1.25 if west else 0.45
        a, b = sorted((12.6 * s, extent * s))
        g.box(a, back - 0.09, b, lip, 7.4, crown - 0.72, STONE)
        for h in (base + 5.7, roofline - 0.34, crown - 1.02):
            g.box(a - 0.18, back - 0.05, b + 0.18, lip + 0.32, h, h + 0.39, LIME)
        roundel(g, wing, lip + 0.04, 26.64, 1.05, LIME)
        g.box(a, back - 0.09, b, lip, crown - 0.70, crown - 0.58, SLATE)
        for u in np.linspace(a + 0.2, b - 0.2, 15):
            g.box(
                u - 0.095, lip - 0.05, u + 0.095, lip + 0.28, crown - 1.27, crown - 1.04, LIME, MID
            )
        for side in (-1, 1):
            g.beam(
                (wing + side * 1.72, lip + 0.22, 23.12), (wing, lip + 0.22, 23.94), 0.20, LIME, MID
            )
        g.beam((wing - 1.72, lip + 0.22, 23.1), (wing + 1.72, lip + 0.22, 23.1), 0.18, LIME, MID)
        for j in (-1, 1):
            u = wing + j * 3.29
            g.box(u - 0.25, lip - 0.13, u + 0.25, lip + 0.19, base - 0.4, roofline - 0.42, LIME)
        g.box(wing - 2, lip, wing + 2, lip + 0.045, base + 0.03, base + 4.43, GLASS)
        for k in (0, 1):
            y = base + 6.7 + 3.8 * k
            g.box(wing - 1.32, lip, wing + 1.32, lip + 0.055, y, y + 3.12, GLASS)
            g.beam((wing, lip + 0.1, y), (wing, lip + 0.1, y + 3.12), 0.095, BRASS, CLOSE)
            g.beam((wing - 1.6, lip + 0.12, y), (wing + 1.6, lip + 0.12, y), 0.21, LIME, MID)
        if west:
            g.quad(
                (wing - 3.84, lip, base + 3.66),
                (wing + 3.84, lip, base + 3.66),
                (wing + 3.84, lip + 2.12, base + 2.97),
                (wing - 3.84, lip + 2.12, base + 2.97),
                (0, (126, 44, 39)),
            )
            g.box(
                wing - 3.85,
                lip + 2.09,
                wing + 3.85,
                lip + 2.18,
                base + 2.78,
                base + 2.98,
                (0, (96, 36, 32)),
            )
        # Retain punched openings along the first several metres of return.
        for depth in np.arange(lip - 2, back + 1.4, -3.3):
            for h in (base + 0.2, base + 6.19, base + 10.59):
                u = extent * s
                g.wall((u + 0.04 * s, depth - 1.0), (u + 0.04 * s, depth + 1.0), h, h + 3.58, GLASS)
                g.beam((u + 0.09 * s, depth, h), (u + 0.09 * s, depth, h + 3.58), 0.11, STEEL, MID)
                g.beam(
                    (u + 0.08 * s, depth - 1.17, h), (u + 0.08 * s, depth + 1.17, h), 0.2, LIME, MID
                )


def stages(root, patch, controls):
    stage_cut(
        root, patch, WEST, -13, (4145, -86, 4188, -33), [14143, 15424, 33614, 35104, 36595, 38083]
    )
    stage_cut(
        root,
        patch,
        EAST,
        -8.5,
        (4234, -48, 4261, 5),
        [14168, 14169, 20906, 20907, 24492, 24493, 28077, 28078, 31662, 31663],
    )
    left, right = Mesh(WEST.world), Mesh(EAST.world)
    theatre(left, controls["west"], True)
    theatre(right, controls["east"], False)
    return left, right


# OSM station nodes. Shift the stanchion to the side of each flight,
# leaving its centreline and the surrounding walking routes unobstructed.
SIGNS = (
    (4194.28, -268.35, 8.921, -0.47),
    (4205.44, -165.68, 8.981, 0.19),
    (4183.17, -78.04, 9.269, -1.17),
    (4216.71, -55.98, 9.470, 0.37),
    (4255.66, -47.18, 9.283, 1.97),
)


def metro_signs():
    def markers(rows):
        out = Mesh(lambda p: p)
        for x, z, h, a in rows:
            frame = Frame(x, z, a)
            centre = frame.world(np.array([1.51, 0.0]))
            out.post(centre, 0.097, h - 0.34, h + 3.36, IRON, FAR, 8)
            out.post(centre, 0.185, h - 0.28, h + 0.53, DARK, FAR, 8)
            for theta in (a, a + math.pi):
                f = Frame(*centre, theta)

                def point(u, v, y):
                    return *f.world(np.array([u, v])), y

                def face(w, lo, hi, mat, reach):
                    out.quad(
                        point(-w, 0.108, lo),
                        point(w, 0.108, lo),
                        point(w, 0.108, hi),
                        point(-w, 0.108, hi),
                        mat,
                        reach,
                    )

                face(0.73, h + 2.24, h + 2.59, BLUE, FAR)
                gold = (0, (248, 194, 41))
                ring = [
                    point(0.421 * math.cos(t), 0.11, h + 3.28 + 0.421 * math.sin(t))
                    for t in np.linspace(0, math.tau, 21)
                ]
                for b, c in pairwise(ring):
                    out.tri(point(0, 0.11, h + 3.28), b, c, DARK, FAR)
                out.strips(ring, 0.065, gold, MID)
                inscription(out, point, "M", h + 3.04, 0.134, 0.12, gold, MID)
                inscription(out, point, "CHATELET", h + 2.34, 0.126, 0.032, WHITE, CLOSE)
        return out

    return markers(SIGNS[:2]), markers(SIGNS[2:])


def append_groups(patch, builders):
    # Stable append count for the following pavement overlay, even if a
    # previous accessory block is completely replaced by the new portico.
    parts = [entry for builder in builders for entry in builder.emit()]
    target = 22 + len(patch.empty)
    if len(parts) > target:
        raise ValueError(f"Too many LOD groups: {len(parts)}")
    while len(parts) < target:
        i = max(range(len(parts)), key=lambda i: len(parts[i][2]))
        layer, detail, mesh = parts.pop(i)
        p = mesh["p"].mean(axis=1)
        order = np.argsort(p[:, np.argmax(np.ptp(p, axis=0))], kind="stable")
        for section in np.array_split(order, 2):
            parts.append((layer, detail, mesh[section]))
    for layer, detail, mesh in parts:
        if len(mesh) > 7000:
            raise ValueError(f"Oversized batch {len(mesh)}")
        if patch.empty:
            i, n, size = patch.empty.pop()
        else:
            i, n, size = patch.next, 0, 0
            patch.next += 1
        patch.replace(i, n, size, layer, detail, mesh)
    print(f"{len(parts)} groups, {sum(len(m) for _,_,m in parts)} faces, next {patch.next}")


def build(root, output):
    controls = json.loads(DATA.read_text())
    patch = Overlay(root, after=previous())
    Well().floor(root, patch)
    remove_shell(root, patch)
    portal = Mesh(NAV.world)
    entrance(portal, controls)
    append_groups(patch, [portal, *stages(root, patch, controls), *metro_signs()])
    patch.save(output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--output", type=Path, default=ROOT / "navarre.ikh")
    build(ROOT, cli.parse_args().output)
