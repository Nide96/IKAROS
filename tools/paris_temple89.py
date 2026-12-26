"""Passage Vendôme and the Temple / Arts et Métiers pavements, after vivienne.ikh."""

import argparse
import hashlib
from itertools import pairwise
from math import atan2, pi
from pathlib import Path
import re
from types import SimpleNamespace

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_boulevards import Flashing, cut
from paris_boulevards_boutiques import Front, _bay
from paris_boulevards_detail import entrance, place, IVORY, INK, GILT
from paris_boulevards_haut import _roof
from paris_guichets_sol import recut
from paris_halles import Overlay, ROOT, nearby
from paris_halles_mesh import Mesh, STONE, LIME, IRON, GLASS, FAR, CLOSE
from paris_vivienne_detail import lantern, fan

# OSM 56983282 then 372486667 (down), 372486666. Local metre stations.
FRAME = Frame(5421.73, -999.22, atan2(-14.59, 34.59))
DOORS = ((-0.16, -0.026), (56.932, 0.46571))
# Station interval, crown, springline, curved.
LIGHTS = ((11.42, 25.89, 22.94, 21.69, False), (35.36, 42.66, 21.46, 18.77, True))
SHA = {
    14384: "e3050f1c0041b867934df8caa04dc0a2dcce03699958671a95dbebc53a02524d",
    14385: "a08ae6d805d261320ed4615e5848292ebda6a8e304824239b7285d3317ddc61c",
}
STAIRS = 49.745 + np.arange(6) * 0.336
HIGH, LOW = 11.40, 10.35
W = 2.0
TOP = 15.78


def height(u):
    # Height change over one centimetre keeps the terrain single-valued.
    return HIGH - (HIGH - LOW) / 6 * sum(np.clip((u - t) / 0.010, 0, 1) for t in STAIRS)


def carve(mesh, lining):
    f = SimpleNamespace(frame=FRAME)
    for a, b, _, eaves, _ in LIGHTS:
        mesh = cut(mesh, f, a, b, W, None, (lining, eaves))
    mesh = cut(mesh, f, -0.36, 58.17, W + 0.012, TOP + 0.04)
    return cut(mesh, f, 0.39, 48.55, W + 0.48, 14.81)


class Passage:
    def __init__(self):
        # The Republic pavement joins the oblique wall before the first tree.
        self.walk = sh.Polygon(
            FRAME.world([(-0.27, -2.14), (-0.27, 2.14), (58.03, 2.14), (56.04, -2.14)])
        )
        self.extent = self.walk.buffer(0.84, join_style="mitre")
        lines = [self.walk.boundary, self.extent.boundary]
        for u in [
            -0.1,
            10.7,
            26.2,
            35.2,
            43.2,
            49,
            52.3,
            55.8,
            *[t + d for t in STAIRS for d in (-0.045, 0, 0.01, 0.063)],
        ]:
            lines.append(sh.LineString(FRAME.world([(u, -2.35), (u, 2.35)])))
        for v in [-1.77, -1.69, 1.69, 1.77]:
            lines.append(
                sh.LineString(FRAME.world([(-0.28, v), (57.1 + 0.466 * v, v)]))
            )
        # East sidewalk, rue Béranger. The threshold is raised by one
        # shallow step (OSM 710888143). Fade the ends into the street.
        self.pavement = sh.Polygon(
            FRAME.world([(-2.18, -19), (0.12, -19), (-0.66, 19), (-2.96, 19)])
        )
        self.curb = sh.LineString(FRAME.world([(-2.18, -19), (-2.96, 19)]))
        self.lip = self.curb.buffer(0.14, cap_style="flat")
        self.extent = sh.union_all([self.extent, self.pavement.buffer(0.5)])
        self.edges = sh.union_all(
            [
                *lines,
                self.pavement.boundary,
                self.curb,
                self.lip.boundary,
                self.extent.boundary,
            ]
        )

    def profile(self, coords, y):
        coords = coords.astype(np.float32).astype(float)
        pts = sh.points(coords)
        d = sh.distance(self.walk, pts)
        u, v = FRAME.local(coords).T
        p = sh.distance(self.pavement, pts)
        adjustment = np.clip((0.46 - p) / 0.46, 0, 1) * np.clip(19 - abs(v), 0, 1)
        y += adjustment * 0.048
        y += (height(u) - y) * np.clip(1 - d / 0.84, 0, 1)
        return y

    def label(self, coords, m):
        c = coords.mean(1)
        inner = sh.contains_xy(self.walk, *c.T)
        outer = sh.contains_xy(self.pavement, *c.T)
        sel = inner | outer
        m["uv"][sel] = FRAME.local(coords[sel])
        m["id"][sel] = m["tag"][sel] = 0
        m["rgb"][outer] = (140, 137, 132)
        m["rgb"][sh.contains_xy(self.lip, *c.T)] = (187, 180, 167)
        u, v = FRAME.local(c[inner]).T
        edge = (abs(v) > 1.69) & (abs(v) < 1.77)
        step = (u > 49.69) & (u < 51.51)
        edge |= step & (((u - STAIRS[0] + 0.045) % 0.336) < 0.055)
        rgb = np.where(edge[:, None], (87, 86, 79), (181, 172, 156))
        rgb[step & ~edge] = (155, 150, 144)
        m["rgb"][inner] = rgb[:, None, :]


def skylight(g, a, b, ridge, curb, arched):
    # Absolute heights throughout. The curved roof has near-vertical
    # shoulders while the longer skylight has a sharp longitudinal ridge.
    f = SimpleNamespace(glass=(a, b), floor=lambda u: 0.0, name="vendome")
    t = np.linspace(-pi / 2, pi / 2, 13) if arched else [-pi / 2, 0, pi / 2]
    section = [(W * np.sin(q), curb + (ridge - curb) * np.cos(q)) for q in t]
    stations = np.linspace(a, b, 4 if arched else 6)
    _roof(g, f, section, stations)
    for sign in (-1, 1):
        v = sign * (W - 0.024)
        g.wall((a, v), (b, v), TOP, curb, IVORY)
        for h in (TOP + 0.13, curb - 0.13):
            g.beam((a, v, h), (b, v, h), 0.143, STONE, FAR)
        for x, z in pairwise(stations):
            off = v - 0.052 * sign
            g.wall((x + 0.22, off), (z - 0.22, off), TOP + 0.36, curb - 0.31, GLASS)
            for u in np.linspace(x + 0.22, z - 0.22, 5):
                g.beam((u, off, TOP + 0.36), (u, off, curb - 0.31), 0.057, IVORY, CLOSE)
            for y in np.linspace(TOP + 0.36, curb - 0.31, 4):
                g.beam((x + 0.2, off, y), (z - 0.2, off, y), 0.053, IVORY, CLOSE)
            g.post(((x + z) / 2, v - 0.32 * sign), 0.025, TOP - 0.52, TOP, IRON, CLOSE)
            g.beam(
                ((x + z) / 2, v, TOP),
                ((x + z) / 2, v - 0.32 * sign, TOP),
                0.058,
                IRON,
                FAR,
            )
            lantern(g, (x + z) / 2, v - 0.32 * sign, TOP - 0.61)
    for u, s in ((a + 0.026, 1), (b - 0.026, -1)):
        for (v, y), (q, h) in pairwise(section):
            g.quad((u, v, TOP), (u, q, TOP), (u, q, h), (u, v, y), LIME)
        fan(g, 0, W - 0.16, TOP + 0.16, 1.67, u + s * 0.061, IRON)


def interior():
    g = Mesh(FRAME.world)
    for i, (u, slope) in enumerate(DOORS):
        # Republic gate is narrower than its oblique entrance porch.
        f = SimpleNamespace(
            fronts={i: (u, slope)},
            width=1.50 if i else W,
            index=3,
            title="PASSAGE VENDÔME",
            soffit=TOP - (LOW if i else HIGH),
        )
        face = Mesh(np.asarray)
        entrance(face, f, i)

        def raise_face(p):
            p[:, :, 2] += LOW if i else HIGH

        place(g, face, raise_face)
    for a, b, r, c, arched in LIGHTS:
        skylight(g, a, b, r, c, arched)
    for a, b, skew in (
        (-0.16, 11.446, 0),
        (25.864, 35.386, 0),
        (42.634, 56.932, 0.46571),
    ):
        g.quad(
            (a, -W, TOP),
            (b - skew * W, -W, TOP),
            (b + skew * W, W, TOP),
            (a, W, TOP),
            IVORY,
        )
        for u in np.arange(a + 1.62, b - 1, 2.98):
            g.beam((u, -W, TOP - 0.081), (u, W, TOP - 0.081), 0.122, LIME, FAR)
            g.beam((u, 0, TOP - 0.1), (u, 0, TOP - 0.38), 0.031, IRON, CLOSE)
            lantern(g, u, 0, TOP - 0.49, 0.17)
    shops = Mesh(np.asarray)
    for side in (-1, 1):
        v = W * side
        g.wall((-0.21, v), (0.53, v), HIGH - 0.25, TOP, LIME)
        g.wall((48.37, v), (56.932 + 0.46571 * v, v), LOW - 0.12, TOP, LIME)
        # Recessed doors beneath the curved clerestory. No invented brands.
        for j, (a, b) in enumerate(pairwise(np.linspace(0.53, 48.37, 13))):
            h = Front(shops, (a + b) / 2, side, W)
            name = "CORDONNERIE" if j == 2 and side == 1 else ""
            _bay(
                h,
                (b - a) / 2,
                name,
                ("cloth", "frames", "pots", "art")[(j + side) % 4],
                j + side,
                "vendome",
            )
            shops.wall((a, v), (b, v), 3.29, TOP - HIGH, IVORY)
            fan(h, 0, (b - a) / 2 - 0.2, 3.376, 0.88, 0.064, IRON)
            shops.post((a, v - side * 0.07), 0.13, -0.04, 3.37, LIME, FAR)
            for y in (0.16, 3.22):
                shops.post(
                    (a, v - side * 0.07), 0.159, y - 0.07, y + 0.07, STONE, CLOSE
                )
        # Side rails with returns. The centre of the stairs stays open.
        r = side * 1.78
        for u, y in ((49.38, HIGH), (51.99, LOW)):
            g.post((u, r), 0.039, y - 0.04, y + 0.89, IRON, FAR)
        g.strips(
            [
                (49.31, r, HIGH + 0.91),
                (49.74, r, HIGH + 0.91),
                (51.53, r, LOW + 0.91),
                (52.06, r, LOW + 0.91),
            ],
            0.069,
            IRON,
            FAR,
        )
        for u in (53.42, 55.08):
            g.wall(
                (u - 0.72, v - 0.045 * side),
                (u + 0.72, v - 0.045 * side),
                LOW,
                TOP - 0.57,
                INK,
            )
            for y in np.arange(LOW + 0.26, TOP - 0.6, 0.19):
                g.beam(
                    (u - 0.72, v - 0.077 * side, y),
                    (u + 0.72, v - 0.077 * side, y),
                    0.032,
                    IRON,
                    CLOSE,
                )
        g.beam(
            (48.37, v - side * 0.06, TOP - 0.14),
            (56.932 + 0.46571 * v, v - side * 0.06, TOP - 0.14),
            0.12,
            GILT,
            FAR,
        )

    def lift(p):
        p[:, :, 2] += HIGH

    place(g, shops, lift)
    return g


def build(out):
    files = Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0]
    order = re.findall(r'"([a-z]+\.ikh)"', files)
    patch = Overlay(ROOT, order[: order.index("vivienne.ikh") + 1])
    lining = Flashing(np.asarray)
    for i, l, _, size, _, m in nearby(
        ROOT, (5410, -1038, 5493, -986), include_relief=False
    ):
        if i not in SHA:
            continue
        if l != 1 or hashlib.sha256(m).hexdigest() != SHA[i]:
            raise ValueError(f"Check wall {i}")
        patch.replace(i, len(m), size, l, 0, carve(m, lining))
    if patch.records.keys() != SHA.keys():
        raise ValueError("Missing wall")
    patch.add(lining)
    recut(ROOT, patch, Passage(), np.asarray, np.asarray, "Vendôme", materials=(5, 36))
    patch.add(interior(), limit=2400)
    from paris_temple89_sol import pavements

    pavements(patch)
    print("Replaced", sorted(i for i in patch.records if i < patch.base))
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
