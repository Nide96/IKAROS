"""Bonne-Nouvelle et passage Sainte-Foy, à partir de Vivienne. Sources dans docs/v89/foy.md."""

import argparse
import hashlib
from math import atan2, dist, tan
from pathlib import Path
import re
import numpy as np
import shapely as sh

from paris_beaubourg_frame import Frame
from paris_boulevards import Flashing, cut
from paris_galeries import trim
from paris_guichets_sol import recut
from paris_halles import Overlay, ROOT, VERTEX, nearby

# OSM 25765679. The end nodes in the road are outside the two portals.
DENIS, CORNER, FOY = (4553.40, -1239.78), (4492.35, -1266.57), (4485.90, -1275.96)
L = dist(DENIS, CORNER)
WIDTH = 0.725
# IGN returns on the courtyard floors, between the high building returns.
WELLS = ((12.35, 24.26), (31.48, 38.70), (49.43, 55.22))
SHA = {
    14212: "311677d4084042ffeb4894d63956f3fc50a99de38cb783b9d763c914f473d9b9",
    15537: "c9aab921966e46610dff5f0006197500ec448e98d8872b9b0837ae72bed6e83b",
    14185: "b58c3afa3515b3824caf907c7bf9ddc39ed0d40003fe01a075f9459a331c8ef3",
}


class Strip:
    """One local survey frame, including landings on either side of the steps."""

    def __init__(self, a, b, bounds, profile, flight=None, gutters=()):
        d = np.subtract(b, a)
        self.angle = atan2(d[1], d[0])
        self.frame = Frame(*a, self.angle)
        self.world, self.local = self.frame.world, self.frame.local
        self.bounds, self.profile = bounds, profile
        self.gutters = gutters
        start, left, end, right = bounds
        self.area = sh.transform(sh.box(*bounds), self.world)
        self.risers, self.rise = [], 0
        if flight:
            u, pitch, n, self.rise = flight
            self.risers = u + pitch * np.arange(n)
        stations = [u for u, y in profile if start < u < end]
        for u in self.risers:
            stations.extend((u, u + 0.008, u + 0.055))
        self.edges = [self.area.boundary]
        for u in stations:
            self.edges.append(
                sh.LineString(self.world([(u, left - 0.05), (u, right + 0.05)]))
            )
        for v in gutters:
            self.edges.append(
                sh.LineString(self.world([(start - 0.05, v), (end + 0.05, v)]))
            )

    def floor(self, u):
        y = np.interp(u, *zip(*self.profile))
        for r in self.risers:
            y += self.rise * np.clip((u - r) / 0.008, 0, 1)
        return y


def survey():
    # Elevations below are local metres, net of any preceding riser heights.
    return [
        Strip(
            DENIS,
            CORNER,
            (-0.72, -0.94, L + 0.40, 0.94),
            [(-0.72, 8.07), (12, 8.24), (31, 8.41), (49, 8.61), (55, 8.71), (65, 8.71)],
            (58.18, 0.32, 13, 0.18),
            (-0.61, -0.52, 0.52, 0.61),
        ),
        Strip(
            CORNER,
            FOY,
            (-0.4, -0.94, 11.6, 0.94),
            [(0, 11.05), (3, 11.05), (11.6, 10.985)],
            gutters=(-0.61, -0.52, 0.52, 0.61),
        ),
        # OSM 29991880 and 1097575941. The narrow west stair starts further south.
        Strip(
            (4401.06, -1439.14),
            (4401.24, -1435.24),
            (-3.35, -2.54, 10, 0.91),
            [(-3.35, 14.08), (0, 14.16), (4, 14.16), (10, 14.61)],
            (0.12, 0.286, 14, 0.16),
        ),
        Strip(
            (4397.08, -1427.35),
            (4396.95, -1423.68),
            (-5.25, -0.79, 4.12, 0.79),
            [(-5.25, 14.70), (0, 15.18), (3.67, 15.18), (4.12, 15.26)],
            (0.08, 0.31, 12, 0.15),
        ),
        # Continuation of pedestrian way 29991865 above both stair landings.
        Strip(
            (4400.95, -1431.17),
            (4398.75, -1401.11),
            (8.35, -2.16, 28.70, 2.52),
            [(8.35, 17.04), (14, 17.31), (20, 17.72), (28.7, 18.24)],
            gutters=(-1.95, -1.84, 2.19, 2.30),
        ),
        # Rue de la Lune. Six reconstructed steps, then the recessed porch.
        Strip(
            (4416.07, -1395.42),
            (4415.18, -1383),
            (-3.55, -6.25, 4.66, 6.25),
            [(-3.55, 18.51), (-0.69, 18.54), (4.66, 18.54)],
            (-0.56, 0.28, 6, 0.15),
        ),
    ]


class Paving:
    def __init__(self, strips):
        self.strips = strips
        self.extent = sh.union_all(
            [s.area.buffer(0.72, join_style="mitre") for s in strips]
        )
        self.edges = sh.union_all(
            [self.extent.boundary, *(e for s in strips for e in s.edges)]
        )

    def profile(self, coords, initial):
        # Use the same height on all occurrences of each packed vertex.
        coords = coords.astype(np.float32).astype(float)
        for s in self.strips:
            d = sh.distance(s.area, sh.points(coords))
            use = d < 0.72
            u = s.local(coords[use])[:, 0]
            initial[use] += (s.floor(u) - initial[use]) * (1 - d[use] / 0.72)
        return initial

    def label(self, coords, mesh):
        for s in self.strips:
            use = sh.contains_xy(s.area, *coords.mean(1).T)
            uv = s.local(coords[use])
            u, v = uv.mean(1).T
            mesh["uv"][use] = uv
            mesh["id"][use] = 36
            mesh["tag"][use] = 0
            mesh["rgb"][use] = (158, 150, 139) if s.gutters else (184, 176, 161)
            color = mesh["rgb"][use]
            if s.gutters:
                color[
                    ((v > s.gutters[0]) & (v < s.gutters[1]))
                    | ((v > s.gutters[2]) & (v < s.gutters[3]))
                ] = (103, 99, 91)
            for r in s.risers:
                color[(r < u) & (u < r + 0.008)] = (121, 112, 98)
                color[(r + 0.008 < u) & (u < r + 0.055)] = (213, 203, 180)
            mesh["rgb"][use] = color


def crop_tower(mesh, church):
    # Replace the ragged cap of the LiDAR reconstruction, preserving every
    # adjoining roof surface and the actual lower part of the bell tower.
    u, v = np.moveaxis(church.local(mesh["p"][:, :, ::2]), -1, 0)
    y = mesh["p"][:, :, 1]
    sel = (
        (u.min(1) > 37)
        & (u.max(1) < 44)
        & (v.min(1) > 6)
        & (v.max(1) < 13)
        & (y.max(1) > 30)
    )
    clips = [
        part for face in mesh[sel] for part in trim(face, [face["p"][:, 1] - 29.76])
    ]
    if not clips or not np.any(y[sel] > 45):
        raise ValueError("Check original bell tower")
    return np.concatenate([mesh[~sel], np.array(clips, dtype=VERTEX)])


def build(out):
    order = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, order[: order.index("vivienne.ikh") + 1])
    strips = survey()
    main, bend, _, _, _, porch = strips
    lining = Flashing(np.asarray)
    for i, layer, _, size, _, mesh in nearby(
        ROOT, (4390, -1446, 4557, -1235), include_relief=False
    ):
        if i not in SHA:
            continue
        if layer != 1 or hashlib.sha256(mesh).hexdigest() != SHA[i]:
            raise ValueError(f"Check source facade {i}")
        if i == 14185:
            result = cut(crop_tower(mesh, porch), porch, -1, 4.5, 6.05, 29.61)
        else:
            result = mesh
            for a, b in WELLS:
                result = cut(
                    result, main, a - 0.02, b + 0.02, 1.14, None, (lining, 11.34)
                )
            result = cut(result, main, -0.1, 55.4, WIDTH + 0.012, 11.65)
            result = cut(result, main, 55.4, L + 0.35, WIDTH + 0.012, 14.05)
            result = cut(result, bend, -0.35, 11.55, WIDTH + 0.012, 14.05)
        patch.replace(i, len(mesh), size, layer, 0, result)
    if patch.records.keys() != SHA.keys():
        raise ValueError("Missing wall")
    recut(
        ROOT,
        patch,
        Paving(strips),
        np.asarray,
        np.asarray,
        "Sainte-Foy",
        materials=(5, 36),
    )
    patch.add(lining)
    from paris_foy89_detail import passage, church, railings, tower

    joint = tan((bend.angle - main.angle) / 2)
    for g in passage(main, bend, L, joint, WIDTH, WELLS):
        patch.add(g)
    for s in strips[2:4]:
        patch.add(railings(s))
    patch.add(church(porch))
    patch.add(tower(porch))
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
