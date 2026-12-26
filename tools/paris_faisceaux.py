"""Extend the five terminus models along the actual simulation axes.

From the project root, using the Paris Python environment:
c++ -std=c++20 -Isrc tools/rail_paths.cpp -lglm -o /tmp/rail_paths
/tmp/rail_paths | python tools/paris_faisceaux.py
"""

import re
import sys
from itertools import groupby, pairwise
from pathlib import Path

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_boulevards import cut
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import CLOSE, FAR, MID, Mesh

BALLAST = (36, (101, 94, 88))
SLEEPER = (43, (84, 73, 65))
HEAD = (43, (142, 149, 149))
STEEL = (43, (64, 81, 87))
WALL = (21, (118, 114, 108))


class Track:
    def __init__(self, row):
        site, x, z, y, dx, dz, self.junction, length, *self.heights = map(
            float, row.split()
        )
        self.site = int(site)
        self.start = np.array([x, z])
        self.direction = np.array([dx, dz])
        self.side = np.array([-dz, dx])
        self.frame = Frame(x, z, np.arctan2(dz, dx))
        self.length = int(length)
        self.sidings = np.array(self.heights[self.length + 1 :]).reshape(-1, 2)
        self.heights = np.array(self.heights[: self.length + 1])
        self.distances = np.arange(self.length + 1)
        assert len(self.heights) == self.length + 1 and self.heights[0] == y

    def point(self, d, u=0.0, h=0.0):
        xy = self.start + d * self.direction + u * self.side
        return (*xy, h + np.interp(d, self.distances, self.heights))

    def outline(self, start, end, width):
        return [
            self.point(d, u)[:2]
            for d, u in [(start, -width), (end, -width), (end, width), (start, width)]
        ]


class Cutting:
    """Lower the ground under running lines and keep the deck above a cutting."""

    def __init__(self, tracks, g, distance):
        self.tracks, self.g = tracks, g
        self.spans = [min(distance, r.length) for r in tracks]
        rims = [sh.Polygon(r.outline(0.2, d, 2.25)) for r, d in zip(tracks, self.spans)]
        self.inside = sh.union_all(rims)
        self.extent = self.inside.buffer(0.85, join_style="mitre")
        self.edges = sh.union_all([self.inside.boundary, self.extent.boundary])

    def profile(self, xy, y):
        new = y.copy()
        self.deck = {}
        self.changed = set()
        for r, end in zip(self.tracks, self.spans):
            rel = xy - r.start
            d = rel @ r.direction
            select = (d >= 0.199) & (d <= end + 0.001) & (abs(rel @ r.side) <= 2.251)
            target = np.interp(d[select], range(len(r.heights)), r.heights)
            new[select] = np.minimum(y[select], target - 0.28)
            # Restore the complete upper surface right up to the uncut
            # edges, including the narrow slope beside each retaining wall.
            self.changed.update(map(tuple, xy[select]))
            edge = (d > -2.0) & (d < end + 2.0) & (abs(rel @ r.side) < 4.0)
            for x, h, rail in zip(
                xy[edge], y[edge], np.interp(d[edge], r.distances, r.heights)
            ):
                if h > rail + 4.3:
                    self.deck[tuple(x)] = h
        return new

    def label(self, st, result):
        # Put back the surveyed bridge or slab surface above the lowered bed.
        for points, face in zip(st, result):
            if any(tuple(p) in self.changed for p in points) and all(
                tuple(p) in self.deck for p in points
            ):
                tri = [(*p, self.deck[tuple(p)]) for p in points]
                self.g.tri(*tri, (int(face[0]["id"]), tuple(face[0]["rgb"])), FAR)


def montparnasse(patch, tracks):
    # The base city facades and the newer roof pass extend down to the
    # terrain under the slab. Open only the two narrow train envelopes.
    area = sh.union_all([sh.Polygon(r.outline(3, 188, 2.2)) for r in tracks])
    for i, layer, detail, size, _, mesh in nearby(
        ROOT, area.bounds, include_relief=False
    ):
        if layer != 1:
            continue
        if i in patch.structures:
            mesh = patch.building(i)
        new = mesh
        for r in tracks:
            for a, b in pairwise([3, 40, 80, 120, 160, 188]):
                new = cut(new, r, a, b, 2.2, r.point(b)[2] + 4.5)
        if new is not mesh:
            if i in patch.structures:
                patch.rebuild_structure(i, new)
            else:
                patch.replace(i, len(mesh), size, layer, detail, new)


def passage(g, r, start, end):
    p = r.point
    for a in range(start, end, 5):
        b = min(end, a + 5)
        for u in (-2.05, 2.05):
            g.quad(p(a, u, -0.9), p(b, u, -0.9), p(b, u, 4.55), p(a, u, 4.55), WALL)
        g.beam(p(a, 0, 4.55), p(b, 0, 4.55), 6.4, WALL, FAR, 0.45, ends=True)


def sidings(g, r):
    # Visual turnouts only. Keep the two running lines independent so a
    # pair of opposing trains can never enter the same switch together.
    def branch(a, b, offset, loop=False):
        def point(d, u, h):
            t = (d - a) / (b - a)
            t = max(0.0, 1.0 - 2.8 * min(t, 1.0 - t)) if loop else t
            shift = offset * (1.0 - t * t * (3.0 - 2.0 * t))
            # Slightly raised ballast on the irregular forecourt.
            lift = min(1.0, max(0.0, abs(shift) - 3.5) / 4.0) * (
                0.0 if loop else min(0.41, 0.011 * (d - a))
            )
            return r.point(d, u + shift, h + lift)

        steps = np.linspace(a, b, int((b - a) / 4.0) + 1)
        for start, end in pairwise(steps):
            for u in (-0.7175, 0.7175):
                g.beam(
                    point(start, u, -0.069),
                    point(end, u, -0.069),
                    0.083,
                    HEAD,
                    MID,
                    0.127,
                )
            if (
                abs((np.array(point((start + end) * 0.5, 0, 0)[:2]) - r.start) @ r.side)
                < 2.75
            ):
                continue
            g.quad(
                point(start, -1.6, -0.22),
                point(end, -1.6, -0.22),
                point(end, 1.6, -0.22),
                point(start, 1.6, -0.22),
                BALLAST,
            )
            for u in (-1.6, 1.6):
                g.quad(
                    point(start, u, -0.22),
                    point(end, u, -0.22),
                    point(end, 1.35 * u, -1.45),
                    point(start, 1.35 * u, -1.45),
                    BALLAST,
                )
            for d in np.linspace(start + 0.2, end - 0.5, 3):
                g.quad(
                    point(d, -1.24, -0.16),
                    point(d, 1.24, -0.16),
                    point(d + 0.28, 1.24, -0.16),
                    point(d + 0.28, -1.24, -0.16),
                    SLEEPER,
                    CLOSE,
                )

    for start, offset in r.sidings:
        branch(start, 52.0 + abs(offset) * 1.95, offset)
    if r.length > 400:
        for i in (-1, 1, 2, 3):
            branch(247.0 - 12.0 * abs(i), 390.0 + 16.0 * abs(i), i * 4.85, True)


def build(g, r):
    p = r.point
    steps = [0, r.length]
    if r.site == 3:
        steps[1:1] = range(5, 195, 5)
    for a, b in pairwise(steps):
        g.quad(
            p(a, -1.6, -0.21),
            p(b, -1.6, -0.21),
            p(b, 1.6, -0.21),
            p(a, 1.6, -0.21),
            BALLAST,
        )
        for side in (-1, 1):
            g.quad(
                p(a, 1.6 * side, -0.21),
                p(b, 1.6 * side, -0.21),
                p(b, 2.3 * side, -3.2),
                p(a, 2.3 * side, -3.2),
                BALLAST,
            )
            u = 0.7175 * side
            g.beam(p(a, u, -0.065), p(b, u, -0.065), 0.087, HEAD, MID, 0.13)
    for d in range(r.length):
        g.quad(
            p(d + 0.1, -1.27, -0.15),
            p(d + 0.1, 1.27, -0.15),
            p(d + 0.39, 1.27, -0.15),
            p(d + 0.39, -1.27, -0.15),
            SLEEPER,
            CLOSE,
        )
    for end in [r.length, -r.junction - 6.0] if r.site == 3 else [r.length]:
        y = p(end)[2]
        g.solid(
            r.outline(
                end - 0.9 if end > 0 else end + 0.36,
                end - 0.36 if end > 0 else end + 0.9,
                1.21,
            ),
            y - 0.22,
            y + 0.81,
            STEEL,
            MID,
        )


def main():
    names = Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0]
    files = re.findall(r'"([a-z]+\.ikh)"', names)
    patch = Overlay(ROOT, files[: files.index("faisceaux.ikh")])
    tracks = list(map(Track, sys.stdin))
    assert len(tracks) == 12
    for site, lines in groupby(tracks, lambda r: r.site):
        group = list(lines)
        g = Mesh(np.asarray)
        distance = [76, 0, 226, 206, 0][site]
        if distance:
            cut = Cutting(group, g, distance)
            recut(
                ROOT,
                patch,
                cut,
                np.asarray,
                np.asarray,
                str(site),
                materials=(5, 20, 36, 41),
            )
        if site == 3:
            montparnasse(patch, group)
            for r in group:
                passage(g, r, 5, 184)
        if site == 2:
            passage(g, group[0], 123, 194)
            passage(g, group[1], 125, 220)
        for r in group:
            build(g, r)
            if site == 2:
                sidings(g, r)
        patch.add(g)
    patch.save(ROOT / "faisceaux.ikh")


if __name__ == "__main__":
    main()
