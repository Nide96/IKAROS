"""Panoramas transverse galleries. See docs/v90/sentier.md for survey limits."""

from argparse import ArgumentParser
import hashlib
from itertools import pairwise
from math import atan2, dist
from pathlib import Path
import re
import zlib

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_boulevards import Flashing
from paris_galeries import trim
from paris_boulevards_survey import axes
from paris_boulevards_boutiques import Front, _bay
from paris_boulevards_detail import place
from paris_guichets_sol import recut
from paris_halles import ROOT, VERTEX, Overlay, encode, nearby
from paris_halles_mesh import (
    Mesh,
    IRON,
    GLASS,
    GOLD,
    BRONZE,
    LIME,
    STONE,
    FAR,
    TRIM,
    CLOSE,
)
from paris_industrial import CLEAR
from paris_montorgueil_marche import _letters

# IKAROS x, z, floor elevation. Floors join the existing two Panoramas
# crossings and the four LHD thresholds. Indoor gradients are interpolated.
WEST = (3785.23, -1501.44, 10.02)
EAST = (3827.55, -1493.77, 9.66)
CORNER = (3832.43, -1525.0, 10.02)
ROUTES = {
    "mont": (WEST, (3801.14, -1498.36, 10.052), EAST, (3874.22, -1486.80, 8.86)),
    "var": ((3781.53, -1536.85, 10.1), (3807.55, -1530.88, 10.278), CORNER),
    "fey": ((3780.51, -1476.15, 9.91), WEST, (3791.89, -1534.48, 10.171)),
    "marc": ((3823.44, -1469.07, 9.32), EAST, CORNER),
}
# Station along the last/first segment, du/dv of the facade, outward sign.
DOORS = {
    "mont2": (48.5, -0.2, 1, "GALERIE MONTMARTRE"),
    "var0": (1.224, -0.1263, -1, "GALERIE DES VARIÉTÉS"),
    "fey0": (-0.835, 0.0209, -1, "GALERIE FEYDEAU"),
    "marc0": (-0.842, 0.0013, -1, "GALERIE SAINT MARC"),
}
# Low ridge stations only. Never open a roof below the high cross-buildings.
RIDGES = {
    "mont1": [(3.0, 24.7, 18.22, 19.75)],
    "mont2": [(2.0, 8.5, 18.22, 19.7), (9.5, 33.25, 17.45, 18.65)],
    "var0": [(13.0, 23.6, 18.2, 19.86)],
    "var1": [(3.0, 23.0, 17.8, 19.2)],
    "marc1": [(10.0, 28.4, 17.8, 19.24)],
}
W, CEILING = 1.24, 13.79
MAIN = axes()[0]
INPUTS = {
    14038: "db059ba863c4726a16cf2365688136c87016f088aaeaf37d4bec7a8a974b50aa",
    14039: "6fccd306659103aa3a3357bf5758fb3fd55d1512d512d146be502902576ac3e9",
    14070: "7dd226260c5ad5f965323b15561b796e592722256cdd323af1e9ff88bd71aa10",
    53372: "8e3db8fe21d3ee4462133a6446c9d10c9dc8f86d5198548e52e1cc22c197113e",
    53374: "e57cd3e72e0d049138c9e8729b31bae70b099d6af30f3118f593364f2374531e",
    53387: "59043b8d2a0383070b2b713eeda1420c14c8121f5152e8505496ef95e8eb4a5e",
    53390: "edf7a3b30cde57fe75ec47f3584375f8f14a2258c3baa5c5a8ccaa04bf9bb8fa",
}


class Leg:
    def __init__(self, key, a, b):
        self.key = key
        self.frame = Frame(*a[:2], atan2(b[1] - a[1], b[0] - a[0]))
        self.length = dist(a[:2], b[:2])
        self.low, self.high = a[2], b[2]
        self.start, self.end = -0.1, self.length + 0.1
        if key in DOORS:
            u, slope, sign, _ = DOORS[key]
            if sign < 0:
                self.start = u - 0.31
            else:
                self.end = u + 0.36
        if key in ("marc1", "var1"):
            self.end = self.length + W
        self.glass = RIDGES.get(key, ())

    def strip(self, a, b, w):
        return sh.transform(sh.box(a, -w, b, w), self.frame.world)

    def floor(self, u):
        return self.low + (self.high - self.low) * np.clip(u / self.length, 0, 1)


def legs():
    return [
        Leg(name + str(i), a, b)
        for name, points in ROUTES.items()
        for i, (a, b) in enumerate(pairwise(points))
    ]


def central(width, start, end):
    return sh.Polygon(
        MAIN.world(
            [
                (u, v)
                for v, stations in (
                    (-width, [start, MAIN.us[1], end]),
                    (width, [end, MAIN.us[1], start]),
                )
                for u in stations
            ]
        )
    )


class Walk:
    def __init__(self, paths):
        self.paths = paths
        self.side = sh.union_all(
            [f.strip(f.start - 0.09, f.end + 0.09, W) for f in paths]
        )
        self.border = self.side.buffer(-0.19, join_style="mitre")
        self.band = self.side.buffer(-0.26, join_style="mitre")
        # Carry the flat shop floors beyond the primary wall to prevent a
        # spike in the window recesses without disturbing the old inlays.
        self.walk = sh.union_all(
            [self.side.buffer(1.00, join_style="mitre"), central(2.29, 0.25, 101.0)]
        )
        self.extent = self.walk.buffer(1.65, join_style="mitre")
        self.edges = sh.union_all(
            [
                p.boundary
                for p in (self.extent, self.walk, self.side, self.border, self.band)
            ]
        )

    def profile(self, coords, initial):
        delta = sh.distance(sh.points(coords), self.walk)
        inside = delta < 1.64999
        at = coords[inside]
        u, v = MAIN.local(at).T
        heights = MAIN.floor(u)
        best = v**2
        for f in self.paths:
            x, z = f.frame.local(at).T
            d = z * z + (x - np.clip(x, f.start, f.end)) ** 2
            use = (d < best) & (abs(v) > 1.68)
            heights[use] += np.clip((abs(v[use]) - 1.68) / 0.62, 0, 1) * (
                f.floor(x[use]) - heights[use]
            )
            best[use] = d[use]
        initial[inside] += (heights - initial[inside]) * (1 - delta[inside] / 1.65)
        return initial

    def label(self, coords, mesh):
        center = coords.mean(1)
        use = sh.contains_xy(self.side, *center.T) & (
            abs(MAIN.local(center)[:, 1]) > 1.62
        )
        pos = center[use].T
        dark = sh.contains_xy(self.border, *pos) & ~sh.contains_xy(self.band, *pos)
        mesh["id"][use] = 0
        mesh["tag"][use] = 0
        mesh["rgb"][use] = np.where(dark[:, None], [94, 66, 47], [212, 201, 179])[
            :, None, :
        ]
        mesh["uv"][use] = coords[use] - [3800, -1500]


def cut(mesh, f, a, b, w, top, lining=None):
    """Same clipping as boulevards, also handling fully removed faces of a grille."""
    u, v = np.moveaxis(f.frame.local(mesh["p"][:, :, ::2]), -1, 0)
    fields = [u - a, b - u, w + v, w - v]
    if top is not None:
        fields.append(top - mesh["p"][:, :, 1])
    keys = np.flatnonzero(np.all(np.max(fields, axis=2) >= 0, axis=0))
    if not len(keys):
        return mesh
    parts = [
        piece for k in keys for piece in trim(mesh[k], [d[k] for d in fields], lining)
    ]
    return np.concatenate(
        [np.delete(mesh, keys, axis=0), np.array(parts, dtype=VERTEX).reshape(-1, 3)]
    )


def modify(patch, paths):
    size, base = next(
        (s, m)
        for i, _, _, s, _, m in nearby(
            ROOT, (3860, -1495, 3880, -1476), include_relief=False
        )
        if i == 14070
    )
    lining = Flashing(np.asarray)
    for i, digest in INPUTS.items():
        if i in patch.structures:
            m = patch.building(i)
        elif i in patch.accessories:
            src, at, n, packed, _, detail = patch.accessories[i]
            with src.open("rb") as file:
                file.seek(at)
                m = np.frombuffer(zlib.decompress(file.read(packed)), VERTEX).reshape(
                    n, 3
                )
        else:
            m = base
        if hashlib.sha256(m).hexdigest() != digest:
            raise ValueError(f"Check Panoramas predecessor {i}")
        result = m
        for f in paths:
            if i > 50000:
                # The grilles retain the original uprights and gilded labels.
                if f.key in ("mont0", "var0"):
                    result = cut(
                        result, f, f.length - 2.33, f.length + 0.1, W, f.high + 2.635
                    )
                if f.key in ("mont1", "var1"):
                    result = cut(result, f, -0.1, 2.33, W, f.low + 2.635)
                continue
            for a, b, curb, _ in f.glass:
                result = cut(result, f, a, b, W, None, (lining, curb))
            result = cut(
                result, f, f.start - 0.1, f.end + 0.1, W + 0.012, CEILING + 0.01
            )
            for x, _, _, _ in SHOPS.get(f.key, ()):
                result = cut(result, f, x - 2.03, x + 2.03, W + 0.50, CEILING)
        print(i, len(m), len(result))
        if i in patch.structures:
            patch.rebuild_structure(i, result)
        elif i in patch.accessories:
            patch.records[i] = (n, packed, *encode(258, detail, result))
        else:
            patch.replace(i, len(m), size, 1, 0, result)
    patch.add(lining)


def current():
    header = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([a-z]+\.ikh)"', header.split("districtFiles{")[1].split("};")[0]
    )
    return Overlay(ROOT, order[: order.index("templecour.ikh") + 1])


# Centres, sides, labels and display types. Most displays are deliberately
# unsigned. These galleries are quieter than the main dining arcade.
SHOPS = {
    "mont0": [(5, -1, "ESTAMPES", "art"), (9.1, -1, "", "art"), (10.3, 1, "", "cafe")],
    "mont1": [
        (6, 1, "", "cafe"),
        (10.1, 1, "", "art"),
        (14.2, 1, "TIRAGES", "frames"),
        (14, -1, "CULOTTÉE CAFÉ", "cafe"),
        (18.1, -1, "", "cafe"),
        (22.2, -1, "NOUILLES PANDA", "cafe"),
    ],
    "mont2": [
        (4.6, -1, "BO BUN", "cafe"),
        (9, -1, "", "cafe"),
        (13.1, -1, "", "cafe"),
        (13.0, 1, "", "art"),
        (17.1, 1, "OBJETS", "pots"),
        (23, -1, "", "cafe"),
        (28, 1, "", "frames"),
        (38, 1, "", "cafe"),
        (42.1, 1, "LE SALON", "cafe"),
    ],
    "var0": [(15, -1, "", "cafe"), (19.1, -1, "", "cafe"), (20.0, 1, "", "frames")],
    "var1": [
        (5, 1, "", "cafe"),
        (9.1, 1, "", "art"),
        (8.0, -1, "", "art"),
        (16.0, 1, "", "cafe"),
        (20.1, 1, "", "cafe"),
    ],
    "marc0": [(5.0, -1, "COPIES", "frames"), (15.0, 1, "", "art")],
    "marc1": [
        (9.0, 1, "", "stamp"),
        (13.1, 1, "", "stamp"),
        (18.0, -1, "", "art"),
        (22.1, -1, "", "frames"),
    ],
    "fey0": [(8.0, 1, "", "art"), (14.0, -1, "", "frames")],
    "fey1": [
        (5.0, -1, "ATELIER", "camera"),
        (11.0, 1, "", "art"),
        (21.0, 1, "", "frames"),
    ],
}

ENAMEL = (48, (43, 67, 65))
LAMP = (14, (250, 220, 171))
PANEL = (48, (107, 67, 48))
BASE = (0, (77, 64, 59))


def skylight(g, a, b, curb, ridge):
    """Single glass per pitch, framed above and below by the same solid ribs."""
    stations = np.linspace(a, b, round((b - a) / 2.8) + 1)
    g.beam((a, 0, ridge), (b, 0, ridge), 0.075, IRON, FAR)
    for v in [-W, W]:
        g.quad((a, 0, ridge), (a, v, curb), (b, v, curb), (b, 0, ridge), CLEAR)
        g.beam((a, v, curb), (b, v, curb), 0.128, IRON, FAR)
        g.wall((a, v), (b, v), CEILING, curb, LIME)
        g.beam((a, v, CEILING + 0.13), (b, v, CEILING + 0.13), 0.125, BRONZE, FAR)
        for x in stations:
            g.beam((x, v, curb), (x, 0, ridge), 0.066, IRON, FAR)
            g.beam((x, v, CEILING), (x, v, curb), 0.105, ENAMEL, FAR)
        for x, y in pairwise(stations):
            u = (x + y) / 2
            g.beam((u, v, curb), (u, 0, ridge), 0.036, IRON, CLOSE)
            # Upper timber windows, set back from the sill moulding.
            lo, hi = CEILING + 0.68, curb - 0.41
            z = v * 0.977
            g.wall((x + 0.38, z), (y - 0.38, z), lo, hi, GLASS)
            for h in (lo, hi - 0.54, hi):
                g.beam((x + 0.34, z, h), (y - 0.34, z, h), 0.063, PANEL, CLOSE)
            for at in (x + 0.38, u, y - 0.38):
                g.beam((at, z, lo), (at, z, hi), 0.052, PANEL, CLOSE)
    for x in stations[1:-1]:
        g.beam((x, -W, curb - 0.14), (x, W, curb - 0.14), 0.055, IRON, FAR)
        g.beam((x, 0, curb - 0.14), (x, 0, ridge), 0.043, IRON, CLOSE)
    for x in [a + 0.018, b - 0.018]:
        g.wall((x, -W), (x, W), CEILING, curb, STONE)
        g.tri((x, -W, curb), (x, W, curb), (x, 0, ridge), ENAMEL)


def portal(g, f):
    station, slope, sign, title = DOORS[f.key]
    board = Mesh(np.asarray)
    board.box(
        -0.09, -1.58, 0.075, 1.58, CEILING - 0.045, CEILING + 0.54, ENAMEL, bottom=True
    )
    for y in (CEILING + 0.01, CEILING + 0.49):
        board.beam((0.08, -1.57, y), (0.08, 1.57, y), 0.035, GOLD, CLOSE)
    _letters(board, title, 0.087, 0, CEILING + 0.25, 2.81, 0.048, TRIM, GOLD)
    for side in (-1, 1):
        z = side * (W + 0.095)
        board.box(
            -0.11,
            z - 0.132,
            0.072,
            z + 0.132,
            f.floor(station) - 0.28,
            CEILING - 0.026,
            STONE,
        )
        board.box(
            -0.12, z - 0.16, 0.091, z + 0.16, CEILING - 0.24, CEILING - 0.06, BRONZE
        )
        board.box(
            -0.12,
            z - 0.15,
            0.088,
            z + 0.15,
            f.floor(station) - 0.31,
            f.floor(station) + 0.39,
            BASE,
        )

    def transform(p):
        p[:, :, 1] *= sign
        p[:, :, 0] = station + slope * p[:, :, 1] + p[:, :, 0] * sign

    place(g, board, transform)


def architecture(paths):
    main = central(1.59, 12.0, 73.0)
    outline = sh.union_all([f.strip(f.start, f.end, W) for f in paths])
    ceiling = outline.difference(main)
    walls = outline.boundary.difference(main)
    # Close the thickness between the historic grille and the new arcade.
    # This leaves the high shop lettering, jambs and roof untouched.
    shell = Mesh(np.asarray)
    for u, h in ((MAIN.us[1], 10.052), (58.424, 10.278)):
        patch = sh.Polygon(
            MAIN.world([(u - 2, -2.39), (u + 2, -2.39), (u + 2, 2.39), (u - 2, 2.39)])
        )
        shell.slab(ceiling.intersection(patch), h + 2.635, ENAMEL, underside=True)
        for edge in sh.get_parts(patch.boundary.intersection(ceiling)):
            for a, b in pairwise(edge.coords):
                shell.wall(a, b, h + 2.635, CEILING, STONE)
        ceiling = ceiling.difference(patch)
    for j, f in enumerate(paths):
        g = Mesh(f.frame.world)
        if f.key in DOORS:
            portal(g, f)
            u, slope, sign, _ = DOORS[f.key]
            # Trim the jambs and soffit on the actual oblique frontage.
            # A square overhang hides the lettering when approaching from below.
            outside = sh.Polygon(
                f.frame.world(
                    [
                        (u + slope * v + sign * d, v)
                        for d, v in (
                            (0.025, -1.5),
                            (0.025, 1.5),
                            (1.0, 1.5),
                            (1.0, -1.5),
                        )
                    ]
                )
            )
            walls = walls.difference(outside)
            ceiling = ceiling.difference(outside)
        for a, b, curb, ridge in f.glass:
            skylight(g, a, b, curb, ridge)
            ceiling = ceiling.difference(f.strip(a, b, W + 0.005))
        rows = Mesh(np.asarray)
        shops = SHOPS[f.key]
        for k, (x, side, title, kind) in enumerate(shops):
            _bay(Front(rows, x, side, W), 2.0, title, kind, 11 * j + k, "panoramas")
            # Leave a jamb at each edge, and the spandrel above the window.
            inset = sh.box(x - 1.995, W * side - 0.09, x + 1.995, W * side + 0.09)
            walls = walls.difference(sh.transform(inset, f.frame.world))
            g.quad(
                (x - 2, W * side, f.floor(x - 2) + 3.33),
                (x + 2, W * side, f.floor(x + 2) + 3.33),
                (x + 2, W * side, CEILING),
                (x - 2, W * side, CEILING),
                STONE,
            )
        for x in np.arange(3.38, f.length - 2.45, 3.55):
            if f.key == "var0" and abs(x - 10.63) < 1.9:
                continue
            if not any(a - 0.16 < x < b + 0.16 for a, b, _, _ in f.glass):
                g.beam(
                    (x, -W, CEILING - 0.067),
                    (x, W, CEILING - 0.067),
                    0.129,
                    ENAMEL,
                    FAR,
                )
                g.box(
                    x - 0.133,
                    -0.22,
                    x + 0.133,
                    0.22,
                    CEILING - 0.25,
                    CEILING - 0.14,
                    BRONZE,
                    bottom=True,
                )
                g.box(
                    x - 0.118,
                    -0.2,
                    x + 0.118,
                    0.2,
                    CEILING - 0.305,
                    CEILING - 0.24,
                    LAMP,
                    bottom=True,
                )
            for side in (-1, 1):
                if any(s == side and abs(x - u) < 2.78 for u, s, _, _ in shops):
                    continue
                z = side * (W - 0.036)
                rows.wall((x - 0.58, z), (x + 0.58, z), 0.14, 2.89, ENAMEL)
                rows.wall((x - 0.47, z * 0.98), (x + 0.47, z * 0.98), 0.82, 2.68, GLASS)
                rows.beam(
                    (x, z * 0.97, 0.82), (x, z * 0.97, 2.68), 0.044, BRONZE, CLOSE
                )
                rows.beam(
                    (x - 0.53, z * 0.97, 2.22),
                    (x + 0.53, z * 0.97, 2.22),
                    0.049,
                    BRONZE,
                    CLOSE,
                )
                for t in (x - 0.655, x + 0.655):
                    rows.beam((t, z, -0.11), (t, z, 3.29), 0.105, PANEL, FAR)

        def lift(p):
            # Sink glassware and crockery 3 mm into the bistro counter.
            bases = (
                np.isclose(p[:, :, 2], 0.956)
                & (np.min(p[:, :, 2], axis=1)[:, None] >= 0.956)
                & (np.ptp(p[:, :, 0], axis=1)[:, None] < 1.0)
            )
            p[:, :, 2][bases] -= 0.003
            p[:, :, 2] += f.floor(p[:, :, 0])

        place(g, rows, lift)
        yield g
    shell.slab(ceiling, CEILING, LIME, underside=True)
    for line in sh.get_parts(walls):
        for a, b in pairwise(line.coords):
            shell.wall(a, b, 8.4, CEILING, STONE)
            if dist(a, b) > 0.1:
                shell.beam(
                    (*a, CEILING - 0.23), (*b, CEILING - 0.23), 0.118, BRONZE, FAR
                )
    yield shell


if __name__ == "__main__":
    cli = ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    opt = cli.parse_args()
    patch = current()
    paths = legs()
    recut(
        ROOT,
        patch,
        Walk(paths),
        np.asarray,
        np.asarray,
        "Sentier",
        materials=(0, 5, 36),
    )
    modify(patch, paths)
    for g in architecture(paths):
        patch.add(g, limit=2450)
    print(sorted(i for i in patch.records if i < patch.base))
    patch.save(opt.out)
