"""Cheminements et paliers du Forum des Halles. Voir docs/v91/canopee.md."""

import argparse
from pathlib import Path
import re
import zlib

import numpy as np
import shapely as sh

from paris_cite_letters import inscription
from paris_canopee import WALL_LIGHT, UPPER, railing, window
from paris_forum_plan import level
from paris_guichets_sol import recut
from paris_halles import Overlay, ROOT, VERTEX, encode, local, world
from paris_halles_mesh import (
    BRONZE,
    CLOSE,
    GOLD,
    IRON,
    IVORY,
    MID,
    rectangle,
    FAR,
    LIME,
    PAVING,
    STONE,
    Mesh,
    plane,
    sides,
)
from paris_mandela import PATIO

DECK = 9.2
# The path bends between the shop piers and the guardrail, then opens
# out into the larger entrance on rue Pierre-Lescot. Same as the test.
AXIS = [
    (-8, 35.4),
    (23, 35.4),
    (37, 33.65),
    (45, 31.0),
    (50, 29),
    (59, 23.2),
    (82, 8.6),
    (97, 8.6),
    (113, 8.6),
]
EDGE = (36, (133, 125, 111))
PATH = (36, (178, 169, 153))
SEAM = (36, (112, 107, 100))


class Walks:
    """Split the actual paving along the walks. Preserve height and texture phase."""

    def __init__(self):
        paths = []
        for sign in (-1, 1):
            points = [(u, 6 + sign * v) for u, v in AXIS]
            paths.append(sh.LineString(points))

        def band(width):
            return sh.union_all(
                [p.buffer(width, cap_style="flat", join_style="mitre") for p in paths]
            )

        self.outer = band(1.59)
        self.inside = band(1.42)
        self.lescot = sh.box(113, -9.1, 124.3, 21.3)
        self.extent = self.outer.union(self.lescot)
        self.joints = sh.union_all(
            [sh.box(u, -9.1, u + 0.16, 21.3) for u in (114.85, 119.24)]
        )
        self.edges = sh.union_all(
            [
                self.outer.boundary,
                self.inside.boundary,
                self.lescot.boundary,
                self.joints.boundary,
            ]
        )
        if self.extent.intersects(sh.Polygon(PATIO)):
            raise ValueError("Access band crosses the patio")

    @staticmethod
    def profile(_, height):
        return height

    def label(self, coords, mesh):
        # A triangular remnant of material 5 fell between the Halles and
        # Châtelet patches. Restore the same metric grid across the seam.
        apron = sh.contains_xy(self.lescot, *coords.mean(1).T)
        seam = apron & (mesh["id"][:, 0] == 5)
        mesh["id"][seam] = 36
        mesh["tag"][seam] = 0
        mesh["uv"][seam] = coords[seam]
        mesh["rgb"][apron & (mesh["tag"][:, 0] == 0)] = (161, 151, 137)
        for shape, mat in [
            (self.outer, EDGE),
            (self.inside, PATH),
            (self.joints, SEAM),
        ]:
            use = sh.contains_xy(shape, *coords.mean(1).T)
            if not np.all(mesh["id"][use] == 36):
                raise ValueError("Expected the original Halles flagstones")
            mesh["rgb"][use] = mat[1]


def bridge(g, across):
    # The deck is level under the pedestrians. Only its last two metres
    # slope to the measured floor. No overlay plate on the old cap.
    if across:
        stations = [-25, -24.85, -23, 35, 36.85, 37]
        sides_ = [12, 12.22, 17.38, 17.6]
        bottom, mat = DECK - 0.63, LIME

        def point(s, t):
            h = DECK + (level(t) - DECK) * max(0, abs(s - 6) - 29) / 2
            return t, s, h

    else:
        stations = [17.6, 57, 58.85, 59]
        sides_ = [-1.14, -0.92, 3.64, 3.86]
        bottom, mat = DECK - 0.54, STONE

        def point(s, t):
            return s, t, DECK + (level(59) - DECK) * max(0, s - 57) / 2

    for a, b in zip(stations, stations[1:]):
        for i, (x, y) in enumerate(zip(sides_, sides_[1:])):
            pts = [point(a, x), point(a, y), point(b, y), point(b, x)]
            cap = SEAM if b - a < 0.2 else PAVING if i == 1 else EDGE
            g.quad(*pts, cap, uv=[p[:2] for p in pts])
    # End faces and soffit. The head of the east-west arm sits against
    # the transverse span, with no second wall coinciding at the joint.
    for t in (sides_[0], sides_[-1]):
        for a, b in zip(stations, stations[1:]):
            p, q = point(a, t), point(b, t)
            g.quad(p, q, (*q[:2], bottom), (*p[:2], bottom), mat)
    for s in (stations[0], stations[-1]) if across else (stations[-1],):
        # Float32 rounding on a long rotated slab edge can leave a
        # submillimetre crack at the threshold. Tuck a bevel under the
        # paving and recess the closing face off the vertical glass.
        step = np.array([0.0, np.sign(s), 0.0]) if across else np.array([1.0, 0.0, 0.0])
        for x, y in zip(sides_, sides_[1:]):
            p, q = point(s, x), point(s, y)
            tuck = 0.03 * step - [0.0, 0.0, 0.003]
            rim = [p, q, q + tuck, p + tuck]
            g.quad(*rim, SEAM, uv=[a[:2] for a in rim])
            pa, pb = p - 0.018 * step, q - 0.018 * step
            g.quad(p, q, (*pb[:2], bottom), (*pa[:2], bottom), mat)
    corners = [
        point(s, t)[:2]
        for s in (stations[0], stations[-1])
        for t in (sides_[0], sides_[-1])
    ]
    g.slab(sh.MultiPoint(corners).convex_hull, bottom, mat, underside=True)


def landings(old, new):
    # Match the original patio() calls, including both detail distances.
    old.box(12.0, -25.0, 17.6, 37.0, DECK - 0.63, DECK, LIME, cap=PAVING, bottom=True)
    old.box(17.6, -0.25, 59.0, 3.86, DECK - 0.54, DECK, STONE, cap=PAVING, bottom=True)
    # The low historical FPV route passes just north of the old railing,
    # through its open end. Keep it over the deck with a continuous rail.
    railing(old, (17.63, -0.25), (58.94, -0.25), DECK)
    railing(old, (17.58, -17.44), (17.58, -0.23), DECK)
    railing(old, (17.63, 3.86), (58.94, 3.86), DECK)
    railing(new, (17.58, -17.44), (17.58, -1.14), DECK)
    for v in (-1.14, 3.86):
        rail = Mesh(world)
        for a, b in [(17.61, 57), (57, 58.98)]:
            railing(rail, (a, v), (b, v), DECK)
        for reach, faces in rail.batches.items():
            for points, kind, color, tag, uv in faces:
                pts = [
                    (u, z, h + (level(59) - DECK) * max(0, u - 57) / 2)
                    for u, z, h in points
                ]
                new.tri(*pts, (kind, color, tag), reach, uv)
    bridge(new, True)
    bridge(new, False)
    for a, b in sides(PATIO):
        if not (a[0] == b[0] == 59 or a[1] == b[1]):
            continue
        p, length = plane(a, b)
        n = round(length / 5.5)
        knots = np.linspace(0, length, n + 1)
        if a[0] == b[0]:
            start, end, left, right = 1, 4, 11.56, 16.56
            # The old transom reached 5.5 mm above the Lescot pavement.
            window(old, a, b, 5.18, DECK - 0.08, UPPER)
            window(new, a, b, 5.18, level(59) - 0.01, UPPER)
        else:
            start, end = 1, 4
            left, right = (14, 19.6) if a[0] < b[0] else (4.4, 10)
            if a[0] > b[0]:
                start, end = 0, 3

        def at(x):
            return p(x, DECK)[:2]

        for j in (start, end - 1):
            railing(old, at(knots[j]), at(knots[j + 1]), DECK)
        old.beam((*a, DECK - 0.11), (*b, DECK - 0.11), 0.96, LIME, FAR, 0.42)
        for u, v in [(0, left - 0.015), (right + 0.015, length)]:
            new.beam(p(u, DECK - 0.11), p(v, DECK - 0.11), 0.96, LIME, FAR, 0.42, True)
        railing(new, at(knots[start]), at(left), DECK)
        railing(new, at(right), at(knots[end]), DECK)


def remove(patch, original):
    # Delete whole original triangles, checking their packed attributes.
    # The adjacent Forum v83 repairs in the same blocks stay byte-for-byte.
    expected = {
        49239,
        49240,
        49241,
        49242,
        49244,
        49245,
        49247,
        49248,
        49252,
        49253,
        49254,
        49255,
        49256,
    }
    pending = {
        (layer, d, face.tobytes()) for layer, d, m in original.emit() for face in m
    }
    for idx in sorted(expected):
        if idx in patch.structures:
            layer, detail, mesh = 1, 0, patch.building(idx)
        else:
            src, offset, count, packed, _, detail = patch.accessories[idx]
            layer = 2
            with src.open("rb") as f:
                f.seek(offset)
                mesh = np.frombuffer(zlib.decompress(f.read(packed)), VERTEX).reshape(
                    count, 3
                )
        cut = np.zeros(len(mesh), bool)
        for k, face in enumerate(mesh):
            key = (layer, detail, face.tobytes())
            if key in pending:
                pending.remove(key)
                cut[k] = True
        if not cut.any():
            raise ValueError(f"No match in bridge block {idx}")
        if layer == 1:
            patch.rebuild_structure(idx, mesh[~cut])
        else:
            patch.records[idx] = (count, packed, *encode(258, detail, mesh[~cut]))
    if pending:
        raise ValueError(f"Missing {len(pending)} original landing triangles")


def lescot(g):
    # Panoramax and unclassified LiDAR returns show two rows of 17 low
    # blocks. Keep them solid, with a legible bevel at grazing angles.
    for u, heights in [
        (116.87, [8.55] * 5 + [8.56, 8.57, 8.58, 8.59, 8.57, 8.56] + [8.55] * 6),
        (
            124.83,
            [
                8.47,
                8.48,
                8.48,
                8.48,
                8.48,
                8.48,
                8.47,
                8.47,
                8.47,
                8.47,
                8.47,
                8.48,
                8.48,
                8.47,
                8.46,
                8.46,
                8.45,
            ],
        ),
    ]:
        for i, y in enumerate(heights):
            v = 6.37 + 1.70 * (i - 8)
            mat = (21, [(177, 166, 153), (170, 161, 148), (174, 165, 155)][i % 3])
            base = rectangle(u - 0.46, v - 0.27, u + 0.46, v + 0.27)
            cap = rectangle(u - 0.439, v - 0.249, u + 0.439, v + 0.249)
            for (a, b), (c, d) in zip(sides(base), sides(cap)):
                g.wall(a, b, y - 0.07, y + 0.37, mat)
                g.quad(
                    (*a, y + 0.37),
                    (*b, y + 0.37),
                    (*d, y + 0.391),
                    (*c, y + 0.391),
                    mat,
                )
            g.quad(*[(*x, y + 0.391) for x in reversed(cap)], mat, uv=cap[::-1])
    # Slender double-faced direction boards. Their text and outlines are
    # inferred, not a tracing of logos. One faces Lescot, the other is
    # read from the side. The two pedestrian aisles remain unobstructed.
    for u, v, h, across in [(121, 16, 8.535, True), (122.55, 6.35, 8.51, False)]:

        def point(d, x, y):
            if across:
                return u + d, v + x, h + y
            return u - x, v + d, h + y

        def slab(depth, half, low, top, material):
            loop = [
                point(d, x, 0)[:2] for d, x in rectangle(-depth, -half, depth, half)
            ]
            g.solid(loop, h + low, h + top, material, bottom=low > 0)

        slab(0.153, 0.916, -0.08, 0.12, IRON)
        slab(0.097, 0.856, 0.115, 3.54, IVORY)
        slab(0.117, 0.879, 1.77, 3.57, (32, (44, 55, 53)))
        for face in [-1, 1]:

            def p(x, d, y):
                return point(face * d, -face * x, y)

            title, second = (
                ("FORUM", "LES HALLES") if across or face > 0 else ("PORTE", "LESCOT")
            )
            inscription(g, p, title, 2.95, 0.139, 0.054, WALL_LIGHT, CLOSE)
            inscription(g, p, second, 2.59, 0.138, 0.029, WALL_LIGHT, CLOSE)
            g.beam(p(-0.724, 0.133, 2.35), p(0.724, 0.133, 2.35), 0.021, GOLD, CLOSE)
            inscription(g, p, "PARIS", 1.985, 0.138, 0.029, IVORY, CLOSE)
            for sign in (-1, 1):
                g.beam(
                    p(0.802 * sign, 0.105, 0.15),
                    p(0.802 * sign, 0.105, 1.74),
                    0.036,
                    BRONZE,
                    CLOSE,
                )
            g.wall(
                p(-0.707, 0.101, 0)[:2],
                p(0.707, 0.101, 0)[:2],
                h + 0.265,
                h + 1.596,
                (0, (116, 138, 130)),
                CLOSE,
            )
            for j in range(5):
                g.beam(
                    p(-0.56, 0.116, 0.529 + j * 0.19),
                    p(0.56 - 0.157 * (j % 3), 0.116, 0.529 + j * 0.19),
                    0.042,
                    IVORY,
                    CLOSE,
                    0.074,
                )


def survey(path):
    """Report each inferred station, even where returns are sparse."""
    import laspy

    bounds = laspy.copc.Bounds(
        np.array([652120.0, 6862520.0, 34.0]), np.array([652200.0, 6862650.0, 44.0])
    )
    with laspy.CopcReader.open(path) as src:
        points = src.query(bounds=bounds)
    u, v = local(
        np.column_stack((np.asarray(points.x) - 647900, 6862100 - np.asarray(points.y)))
    ).T
    y = np.asarray(points.z) - 26.9
    for axis, h in [(116.87, 8.60), (124.83, 8.45)]:
        selected = (
            (abs(u - axis) < 0.58)
            & (abs(v - 6.37) < 14.02)
            & (y >= h + 0.2)
            & (y < h + 0.72)
            & (np.asarray(points.classification) == 1)
        )
        slots = np.rint((v[selected] - 6.37) / 1.70)
        numbers = np.unique(slots, return_counts=True)[1]
        print(
            "Pierre-Lescot, median u, v0, y",
            np.round(
                [
                    np.median(u[selected]),
                    np.median(v[selected] - slots * 1.70),
                    np.median(y[selected]),
                ],
                3,
            ),
            int(selected.sum()),
            "returns",
            numbers,
        )
        if len(numbers) != 17:
            raise ValueError("Verify the access furniture")


def fins(g):
    """Repeated upright blades on the two east returns, beneath the curved eaves."""
    import gzip, json
    from paris_canopee import Roof

    roof = Roof(
        json.loads(
            gzip.decompress(
                Path(__file__).with_name("paris_halles.json.gz").read_bytes()
            )
        )["canopy"]
    )
    # Match the pillars and the glazing heights emitted by paris_canopee.wings().
    curve = [
        (83, 12.6),
        (89, 11.6),
        (98, 11.6),
        (103.1, 12.7),
        (106.0, 16.0),
        (109.0, 23.0),
        (112.0, 32.0),
    ]
    for sign in (-1, 1):
        previous = None
        for (u, v), (x, z) in zip(curve, curve[1:]):
            a, b = (u, 6 + sign * v), (x, 6 + sign * z)
            p, length = plane(a, b)
            count = max(1, round(length / 5.45))
            for k in range(count + 1):
                u0, v0, _ = p(k * length / count, 0)
                h = min(
                    22.78, roof.sample(u0, v0, 21.3, 15.1, 23.62, 2, 1, 0.34) - 0.06
                )
                if k:
                    for t in (0.25, 0.5, 0.75):
                        d = (k - 1 + t) * length / count
                        top = previous + (h - previous) * t - 0.14
                        if top < 14.82:
                            continue
                        loop = [
                            p(d + s, 0, -sign * r)[:2]
                            for s, r in rectangle(-0.048, 0.006, 0.048, 0.29)
                        ]
                        g.solid(loop, 14.12, top, IVORY, MID)
                        g.beam(
                            p(d, 14.11, -sign * 0.29),
                            p(d, top, -sign * 0.29),
                            0.119,
                            GOLD,
                            MID,
                        )
                previous = h


def build(root, output):
    header = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([a-z]+\.ikh)"', header.split("districtFiles{")[1].split("};")[0]
    )
    patch = Overlay(root, after=order[: order.index("marais.ikh") + 1])
    if patch.base != 53806:
        raise ValueError("Expected Paris v90")
    old, new = Mesh(world), Mesh(world)
    landings(old, new)
    remove(patch, old)
    recut(
        root, patch, Walks(), local, world, "Passage de la Canopée", materials=(36, 5)
    )
    lescot(new)
    fins(new)
    patch.add(new)
    patch.save(output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--out", type=Path, required=True)
    cli.add_argument(
        "--lidar",
        type=Path,
        help="Optional verification against the IGN 0652_6863 tile",
    )
    opt = cli.parse_args()
    if opt.lidar:
        survey(opt.lidar)
    build(opt.source, opt.out)
