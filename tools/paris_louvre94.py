"""Trois volées de pierre entre le quai François-Mitterrand et le port du Louvre."""

import argparse
import hashlib
import re
import struct
import zlib
from itertools import pairwise
from math import atan2
from pathlib import Path

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_guichets_sol import recut
from paris_halles import ROOT, VERTEX, Overlay, nearby
from paris_halles_mesh import CLOSE, FAR, IRON, LIME, STONE, Mesh
from paris_quais90 import sections

IRON_GREEN = (32, (46, 70, 65))
RUBBLE = (21, (154, 142, 122))
TREAD = (36, (189, 180, 161))
EDGE = (21, (213, 203, 181))


class Stairs:
    """U follows the embankment, positive V towards the river."""

    def __init__(self, twin):
        self.twin = twin
        if twin:
            self.frame = Frame(3470.919, -231.032, atan2(2.722, 20.91))
            self.start, self.end = -14.0, 14.0
            self.upper, self.lower = 6.81, 2.24
            self.grad = 0.012
            # OSM 54201558, 444342118. Adjust the common landing to the IGN plateau.
            self.flights = [(-1.92, -11.05, 29), (1.51, 10.76, 27)]
            self.width = 0.79
            self.gate = (-1.84, 1.43)
        else:
            self.frame = Frame(3072.044, -357.692, atan2(4.077, 11.352))
            self.start, self.end = -6.0, 16.0
            self.upper, self.lower = 8.08, 2.39
            self.grad = -0.004
            # OSM 444342130. Count estimated from the IGN rise and available run.
            self.flights = [(0.15, 11.65, 35)]
            self.width = 1.015
            self.gate = (-1.98, 0.08)

        self.grade = []
        for top, foot, n in self.flights:
            sign = np.sign(foot - top)
            for k, u in enumerate(np.linspace(top, foot, n)):
                self.grade.extend(
                    [
                        (
                            u - sign * 0.013,
                            self.upper - (self.upper - self.lower) * k / n,
                        ),
                        (
                            u + sign * 0.013,
                            self.upper - (self.upper - self.lower) * (k + 1) / n,
                        ),
                    ]
                )
        if not twin:
            self.grade += [(-2.39, self.lower), (-2.32, self.upper)]
        self.grade = np.array(sorted(self.grade)).T

        # Vertical risers, steps and side walls are part of the ground, not
        # horizontal faces superimposed on an interpolated inclined surface.
        w = self.width
        self.v = np.array(
            [
                -3.48 if twin else -2.135,
                -2.16 if twin else -1.75,
                -w - 0.45,
                -w - 0.085,
                -w,
                -w + 0.08,
                w - 0.12,
                w - 0.085,
                w,
                w + 0.048,
                w + 0.18,
                w + 0.53 if twin else 3.42,
                w + 1.05 if twin else 4.77,
            ]
        )
        self.material = [
            None,
            TREAD,
            TREAD,
            STONE,
            RUBBLE,
            TREAD,
            EDGE,
            STONE,
            STONE,
            RUBBLE,
            TREAD,
            None,
        ]
        self.u = np.unique(
            np.r_[
                self.start,
                self.start + 1.65,
                self.end - 1.65,
                self.end,
                *self.grade[0],
                self.gate[0] - 0.29,
                *self.gate,
                self.gate[1] + 0.29,
            ]
        )
        self.extent = sh.transform(
            sh.box(self.start, self.v[0], self.end, self.v[-1]), self.frame.world
        )
        lines = [sh.LineString([(u, self.v[0]), (u, self.v[-1])]) for u in self.u]
        lines.extend(sh.LineString([(self.start, v), (self.end, v)]) for v in self.v)
        self.edges = sh.transform(sh.union_all(lines), self.frame.world)

    def lip(self, u):
        return self.upper + self.grad * u

    def profile(self, xy, y):
        u, v = self.frame.local(xy).T
        floor = np.interp(u, *self.grade)
        top = self.lip(u)
        a, b = self.gate
        landing = np.clip(np.minimum(u - a, b - u) / 0.28 + 1.0, 0.0, 1.0)
        apron = top + (self.upper - top) * landing
        curb = 0.09 * (1.0 - landing)
        bottom = self.lower - 0.039 * (v - self.width)
        # One continuous contour across the seam between 1895 and 1896.
        # Continuous stone stringer on the river side, independent of the treads.
        edge = np.full_like(u, self.upper)
        for head, toe, _ in self.flights:
            edge -= (self.upper - self.lower) * np.clip(
                (u - head) / (toe - head), 0.0, 1.0
            )
        if not self.twin:
            edge -= (self.upper - self.lower) * np.clip((-u - 2.32) / 0.07, 0.0, 1.0)
        edge += 0.155 + np.clip((edge - self.lower) * 3.0, 0.0, 1.0) * (
            0.06 if self.twin else 0.415
        )
        if not self.twin:
            edge = np.minimum(edge, self.upper + 0.084)
        h = [
            top,
            top,
            apron,
            apron + curb,
            apron + curb,
            floor,
            floor,
            edge,
            edge,
            bottom + 0.082,
            bottom,
            bottom,
            bottom,
        ]
        target = h[0].copy()
        for j, (va, vb) in enumerate(pairwise(self.v)):
            target += (h[j + 1] - h[j]) * np.clip((v - va) / (vb - va), 0.0, 1.0)
        fade = np.minimum.reduce(
            [
                (u - self.start) / 1.65,
                (self.end - u) / 1.65,
                (v - self.v[0]) / (self.v[1] - self.v[0]),
                (self.v[-1] - v) / (self.v[-1] - self.v[-2]),
            ]
        ).clip(0, 1)
        return y + np.where(fade > 1.0e-6, fade, 0.0) * (target - y)

    def label(self, xy, mesh):
        local = self.frame.local(xy)
        u, v = local.mean(1).T
        inside = (u > self.start) & (u < self.end)
        for i, mat in enumerate(self.material):
            if mat is None:
                continue
            idx = np.flatnonzero(inside & (v > self.v[i]) & (v < self.v[i + 1]))
            mesh["id"][idx], mesh["rgb"][idx] = mat
            mesh["tag"][idx] = 0
            uv = local[idx].copy()
            if i in (4, 8):
                uv[:, :, 1] = mesh["p"][idx, :, 1]
            mesh["uv"][idx] = uv
            if i == 5:
                # The riser has a slightly darker stone face than the tread.
                riser = idx[
                    np.abs(
                        np.interp(u[idx] + 0.013, *self.grade)
                        - np.interp(u[idx] - 0.013, *self.grade)
                    )
                    > 0.058
                ]
                mesh["id"][riser], mesh["rgb"][riser] = STONE
                mesh["uv"][riser, :, 0] = local[riser, :, 1]
                mesh["uv"][riser, :, 1] = mesh["p"][riser, :, 1]

    def fittings(self):
        g = Mesh(self.frame.world)
        w = self.width
        # Stone coping and diamond panels on the high quay. Keep the centre
        # of each landing open so the FPV approach is clear in both directions.
        for start, end in (
            (self.start + 1.66, self.gate[0] - 0.30),
            (self.gate[1] + 0.30, self.end - 1.66),
        ):
            v = -w - 0.23

            def point(x, h, v=v):
                return x, v, self.lip(x) + h

            us = np.linspace(start, end, round((end - start) / 1.89) + 1)
            g.beam(point(start, 0.11), point(end, 0.11), 0.33, LIME, FAR, 0.15, True)
            for u in us:
                h = self.lip(u)
                g.box(
                    u - 0.073,
                    v - 0.075,
                    u + 0.073,
                    v + 0.075,
                    h + 0.16,
                    h + 0.31,
                    IRON_GREEN,
                )
                g.beam(point(u, 0.30), point(u, 1.06), 0.068, IRON_GREEN, FAR)
                g.box(
                    u - 0.064,
                    v - 0.065,
                    u + 0.064,
                    v + 0.065,
                    h + 0.91,
                    h + 1.025,
                    IRON,
                    CLOSE,
                )
            for h in (0.35, 1.065):
                g.beam(
                    point(start, h), point(end, h), 0.076, IRON_GREEN, FAR, ends=True
                )
            for a, b in pairwise(us):
                g.beam(point(a, 0.35), point(b, 1.055), 0.044, IRON_GREEN, CLOSE)
                g.beam(point(a, 1.055), point(b, 0.35), 0.044, IRON_GREEN, CLOSE)
                c = (a + b) / 2
                g.box(
                    c - 0.07,
                    v - 0.06,
                    c + 0.07,
                    v + 0.06,
                    self.lip(c) + 0.63,
                    self.lip(c) + 0.775,
                    IRON,
                    CLOSE,
                )
        if self.twin:
            # OSM handrail=yes, both flights share the upper handrail.
            v = w - 0.078
            g.beam(
                (self.flights[0][0], v, self.upper + 0.946),
                (self.flights[1][0], v, self.upper + 0.946),
                0.066,
                IRON_GREEN,
                FAR,
            )
            for top, foot, _ in self.flights:
                g.beam(
                    (top, v, self.upper + 0.946),
                    (foot, v, self.lower + 0.946),
                    0.066,
                    IRON_GREEN,
                    FAR,
                    ends=True,
                )
                for u, h in zip(
                    np.linspace(top, foot, 8), np.linspace(self.upper, self.lower, 8)
                ):
                    g.beam((u, v, h - 0.046), (u, v, h + 0.946), 0.049, IRON_GREEN, FAR)
                    g.beam(
                        (u, v, h + 0.80),
                        (u, v, h + 0.865),
                        0.081,
                        IRON,
                        CLOSE,
                        ends=True,
                    )
        return g


def ramp_parapets():
    """OSM 590769128, 590769129. Independent caps on both descending walls."""
    ramp = sections()[-1]
    g = Mesh(np.asarray)
    for upper in (True, False):
        start, end = (58.0, 83.9) if upper else (53.55, 83.5)
        knots = np.r_[start, ramp.steps[(ramp.steps > start) & (ramp.steps < end)], end]

        def point(u, v, h, upper=upper):
            edge = ramp.at(u, 5 if upper else 3)
            return (*ramp.to_world(u, edge + v), ramp.at(u, 2 if upper else 4) + h)

        for i, (a, b) in enumerate(pairwise(knots)):
            # Use vertical sections at the slope changes to keep every seam
            # closed. Slightly overhanging ashlar caps meet the pilasters.
            for left, right, lo, hi, mat in [
                (-0.395, -0.036, -0.1, 0.68, STONE),
                (-0.444, 0.018, 0.68, 0.84, LIME),
            ]:
                loop = [
                    point(a, left, hi),
                    point(a, right, hi),
                    point(b, right, hi),
                    point(b, left, hi),
                ]
                bottom = [
                    point(a, left, lo),
                    point(a, right, lo),
                    point(b, right, lo),
                    point(b, left, lo),
                ]
                if hi > 0.8:
                    g.quad(*loop, mat)
                    g.quad(*reversed(bottom), STONE)
                for j, k in [(0, 1), (1, 2), (2, 3), (3, 0)]:
                    if (j == 0 and i > 0) or (j == 2 and b < end):
                        continue
                    g.quad(
                        bottom[k],
                        bottom[j],
                        loop[j],
                        loop[k],
                        mat,
                        uv=((0, lo), (b - a, lo), (b - a, hi), (0, hi)),
                    )
        for u in (start, end):
            x, z, y = point(u, -0.212, 0)
            g.box(x - 0.243, z - 0.243, x + 0.243, z + 0.243, y - 0.12, y + 0.91, STONE)
            g.box(
                x - 0.265,
                z - 0.265,
                x + 0.265,
                z + 0.265,
                y + 0.91,
                y + 1.025,
                LIME,
                CLOSE,
                bottom=True,
            )
    return g


def south_railing():
    """OSM 751327844. Follow the southern lip of the v90 cut, clear of the street."""
    trench = sections()[-3]
    g = Mesh(np.asarray)

    def point(u, h):
        return (*trench.to_world(u, trench.at(u, 3) + 0.292), trench.at(u, 2) + h)

    # Keep the coping clear of the adjoining walkway at both transitions.
    for a, b in pairwise([211.0, 235.0, 247.0, 259.0, 271.0, 295.0, 301.0, 304.0]):
        stations = np.linspace(a, b, int(np.ceil((b - a) / 2.0)) + 1)
        for u in stations[:-1]:
            g.beam(point(u, 0.08), point(u, 1.08), 0.073, IRON, FAR)
        g.beam(
            point(a, 0.114),
            point(b, 0.114),
            0.377,
            STONE,
            FAR,
            0.19,
            a == 211 or b == 304,
        )
        for h, width in ((0.327, 0.046), (1.08, 0.081)):
            g.beam(
                point(a, h), point(b, h), width, IRON, FAR, ends=a == 211 or b == 304
            )
        for x, y in pairwise(stations):
            for u in np.linspace(x, y, 10)[1:-1]:
                g.beam(point(u, 0.327), point(u, 1.08), 0.027, IRON, CLOSE)
    g.beam(point(304.0, 0.08), point(304.0, 1.08), 0.073, IRON, FAR)
    return g


def carrousel_tree(patch):
    # The lower port tree overlaps the first treads at 9.55–9.88 m.
    # Rotate its asymmetric crown. Keep its root, model, height and tint.
    for i, layer, detail, size, _, mesh in nearby(
        ROOT, (3071, -352, 3072, -351), include_relief=False
    ):
        if i != 41468:
            continue
        if (
            layer != 3
            or hashlib.sha256(mesh).hexdigest()
            != "d72557a1a31257e55e3fada838a9b8db81b4ba374431e459c355c9f29a9a321b"
        ):
            raise ValueError("Check tree group at the Carrousel stairs")
        trees = mesh.copy()
        trees[12, 4] += np.deg2rad(15.0)
        patch.replace(i, len(mesh), size, layer, detail, trees)
        return
    raise ValueError("Missing tree group at the Carrousel stairs")


def build(dest):
    names = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, names[: names.index("vincentbis.ikh") + 1])
    if patch.base != 54088:
        raise ValueError("Check preceding Paris layers")
    for twin in (False, True):
        stairs = Stairs(twin)
        recut(
            ROOT,
            patch,
            stairs,
            np.asarray,
            np.asarray,
            "Louvre",
            materials=(5, 20, 21, 36),
        )
        for i, layer, _, size, box, mesh in nearby(
            ROOT, stairs.extent.bounds, include_relief=False
        ):
            if layer or i not in patch.records:
                continue
            _, bounds, old = patch.terrain(i, size, box, mesh)
            _, _, info, data = patch.records[i]
            current = np.frombuffer(zlib.decompress(data), dtype=VERTEX).reshape(-1, 3)

            def wet(m):
                return m[m["p"][:, :, 1].min(1) <= 0.01].tobytes()

            if (
                wet(current) != wet(old)
                or tuple(bounds) != struct.unpack("<4I6f", info)[4:]
            ):
                raise ValueError(f"Check wet tile {i}")
        patch.add(stairs.fittings())
    carrousel_tree(patch)
    patch.add(ramp_parapets())
    patch.add(south_railing())
    patch.save(dest)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
