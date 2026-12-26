"""Galerie Véro-Dodat, Bouloi to Jean-Jacques Rousseau. See docs/v93/vero.md."""

import argparse
import hashlib
import re
from itertools import pairwise
from pathlib import Path

import numpy as np
import shapely as sh
from paris_boulevards import Flashing, cut
from paris_boulevards_boutiques import Front, _door, _globe, _window
from paris_boulevards_detail import entrance, place
from paris_boulevards_haut import _roof
from paris_brady import Aisle
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import (
    BRONZE,
    CLOSE,
    FAR,
    GLASS,
    GOLD,
    IRON,
    LIME,
    STONE,
    TRIM,
    Mesh,
)
from paris_industrial import disc, lathe
from paris_montorgueil_marche import _letters

ENDS = ((3658.67, -653.74), (3729.65, -614.96))
# IGN longitudinal sections. Only the three courts receive daylight.
LIGHTS = ((7.94, 20.72, 16.33), (30.96, 45.55, 16.17), (55.72, 69.52, 16.08))
SILL = 14.85
WALLS = {
    14015: "546eb31efaa13e502ebfe122b630002d364f3bcd87d10ca12da0da5d233f37c4",
    14016: "69832197ca8f615cb177f1ea515c065cb6109b60f09b785b30459f37c4f5ad0e",
    14046: "e3133f03bfb0bda9d53c2f08c27ef6e4a8db7c1a4d5d0cea2ab4ce1f0c2cf99e",
}
DARK = (48, (51, 32, 29))
LACQUER = (48, (73, 39, 34))
INK = (0, (34, 38, 44))
SAGE = (0, (89, 122, 118))
GILT = (49, (222, 174, 90))
CREAM = (0, (235, 218, 184))


class Galerie(Aisle):
    title = "GALERIE VÉRO-DODAT"
    name = "vero"
    soffit = 4.72

    def __init__(self):
        super().__init__(
            *ENDS,
            -0.22,
            80.839,
            1.98,
            ([0, 5, 21, 46, 68, 81], [8.22, 8.19, 8.19, 8.22, 8.24, 8.39]),
            {0: (-0.220, -0.444), 1: (80.839, -0.448)},
        )


def open_walls(patch, f):
    zinc = Flashing(lambda p: p)
    for i, layer, detail, size, _, m in nearby(
        ROOT, (3654, -659, 3736, -610), include_relief=False
    ):
        if i in (9323, 11487):
            # Two matched awning strips on rue du Bouloi. Retract the next
            # canopy to the outside of the moulding, keep its valance aligned.
            assert len(m) == 8
            kept = m[[0, 1, 2, 3, 6, 7]].copy()
            p = kept["p"][4:, :, ::2]
            uv = f.frame.local(p)
            delta = np.minimum(-2.63 - uv[:, :, 1], 0)
            uv[:, :, 0] -= 0.444 * delta
            uv[:, :, 1] += delta
            p[:] = f.frame.world(uv)
            patch.replace(i, len(m), size, layer, detail, kept)
        if i not in WALLS:
            continue
        if layer != 1 or hashlib.sha256(m).hexdigest() != WALLS[i]:
            raise ValueError(i)
        part = m
        for a, b, _ in LIGHTS:
            part = cut(part, f, a, b, f.width, None, (zinc, SILL))
        part = cut(part, f, -1.23, 81.89, 2.0, 13.18)
        part = cut(part, f, 1.42, 79.18, 2.46, 11.67)
        patch.replace(i, len(m), size, 1, 0, part)
    assert WALLS.keys() <= patch.records.keys()
    patch.add(zinc)


class Marble:
    """Node the two families of joints into the original terrain triangles."""

    pitch = 0.56

    def __init__(self, f):
        self.f = f

        def limit(j, v):
            x, k = f.fronts[j]
            return x + k * v

        self.walk = sh.Polygon(
            [(limit(j, v), v) for j, v in [(0, -2), (0, 2), (1, 2), (1, -2)]]
        )
        self.extent = self.walk.buffer(0.97, join_style="mitre")
        cuts = [self.walk.boundary, self.extent.boundary]
        field = self.walk.intersection(sh.box(-2, -1.42, 83, 1.42))
        for sign in (-1, 1):
            for v in (1.42, 1.48, 1.61, 1.67):
                cuts.append(
                    self.walk.intersection(
                        sh.LineString([(-2, v * sign), (83, v * sign)])
                    )
                )
            for t in np.arange(-4, 85, self.pitch):
                cuts.append(
                    field.intersection(
                        sh.LineString([(t - 2, -2 * sign), (t + 2, 2 * sign)])
                    )
                )
        self.edges = sh.union_all(cuts)

    def profile(self, coords, base):
        d = sh.distance(self.walk, sh.points(coords))
        return base + (self.f.floor(coords[:, 0]) - base) * np.clip(1 - d / 0.97, 0, 1)

    def label(self, coords, mesh):
        c = coords.mean(1)
        sel = sh.contains_xy(self.walk, *c.T)
        u, v = c[sel].T
        a = np.abs(v)
        odd = (
            np.floor((u + v + 4) / self.pitch) + np.floor((u - v + 4) / self.pitch)
        ) % 2
        dark = np.where(a < 1.42, odd, ((a > 1.48) & (a < 1.61)) | (a > 1.67))
        mesh["id"][sel] = 0
        mesh["tag"][sel] = 0
        mesh["uv"][sel] = coords[sel]
        mesh["rgb"][sel] = np.where(dark[:, None], (44, 43, 44), (231, 223, 204))[
            :, None, :
        ]


# OSM shop anchors, adjoining windows and interpreted artisan displays.
ROWS = (
    (
        ("ESTAMPES", "art"),
        ("", "frames"),
        ("LUTHIER", "guitar"),
        ("", "guitar"),
        ("OBJETS", "pots"),
        ("", "mirrors"),
        ("ATELIER", "cloth"),
        ("GALERIE DU PASSAGE", "lamps"),
        ("", "art"),
        ("", "mirrors"),
        ("LIGNE BLANCHE", "pots"),
        ("PIERRE GONALONS", "lamps"),
        ("DANIEL GREINER", "art"),
        ("ALEXANDRE FRÉDÉRIC", "frames"),
        ("MINUIT MOINS SEPT", "cloth"),
        ("", "cloth"),
        ("", "mirrors"),
        ("", "jewels"),
    ),
    (
        ("LIBRAIRIE", "rare"),
        ("", "rare"),
        ("ESTAMPES", "art"),
        ("", "mirrors"),
        ("PARFUMS", "scent"),
        ("", "scent"),
        ("", "cafe"),
        ("", "cafe"),
        ("LE VÉRO DODAT", "cafe"),
        ("", "cafe"),
        ("ANGELA CAPUTI", "jewels"),
        ("", "jewels"),
        ("", "lamps"),
        ("ATELIER", "frames"),
        ("", "art"),
        ("ANTIQUITÉS", "pots"),
        ("", "mirrors"),
        ("", "cloth"),
    ),
)


def guitars(h, a, b):
    for i, t in enumerate(np.linspace(a + 0.42, b - 0.42, 3)):
        paint = (LACQUER, (0, (186, 107, 48)), DARK)[i]
        h.box(-0.25, t - 0.041, -0.204, t + 0.041, 0.91, 1.96, DARK, CLOSE)
        h.box(-0.26, t - 0.063, -0.188, t + 0.063, 1.91, 2.09, paint, CLOSE)
        for y, r in ((0.8, 0.217), (1.074, 0.167)):
            disc(h, (-0.186 + 0.006 * (y > 1), t, y), (1, 0, 0), r, paint, CLOSE, 16)
        disc(h, (-0.172, t, 1.01), (1, 0, 0), 0.067, GOLD, CLOSE, 12)
        disc(h, (-0.166, t, 1.01), (1, 0, 0), 0.054, INK, CLOSE, 12)
        for v in (-0.021, 0.021):
            h.beam((-0.154, t + v, 0.76), (-0.19, t + v, 1.94), 0.009, GOLD, TRIM)


def shops(g, f):
    for s, row in zip((-1, 1), ROWS):
        for i, (l, r) in enumerate(pairwise(np.linspace(1.46, 79.13, len(row) + 1))):
            name, kind = row[i]
            w = (r - l) * 0.5
            h = Front(g, l + w, s, f.width)
            paint = DARK if i % 3 else LACQUER
            h.wall((-0.447, w), (-0.447, -w), -0.06, 3.35, (0, (172, 137, 103)))
            a, b = -w + 0.092, w - 0.092
            if name:
                _door(h, a + 0.47, -1, paint)
                a += 0.97
            _window(h, kind if kind != "guitar" else "mirrors", a, b, i, paint)
            if kind == "guitar":
                guitars(h, a, b)
            h.box(-0.44, -w + 0.002, 0.049, w - 0.002, 2.65, 3.34, paint, bottom=True)
            for y in (2.711, 3.23):
                h.wall((0.061, -w), (0.061, w), y, y + 0.023, GILT, CLOSE)
            if name:
                _letters(h, name, 0.066, 0, 2.964, 2 * w - 0.61, 0.054, CLOSE, GILT)
            for z in (-w + 0.046, w - 0.046):
                h.box(-0.45, z - 0.045, 0.074, z + 0.045, -0.06, 2.65, DARK)
            lathe(
                h,
                0.105,
                w,
                [
                    (0.01, 0.094),
                    (0.29, 0.094),
                    (0.33, 0.062),
                    (2.47, 0.049),
                    (2.58, 0.096),
                    (2.65, 0.096),
                ],
                BRONZE,
                FAR,
                8,
            )
            _globe(h, w)
            for y in (0.31, 2.52):
                lathe(h, 0.105, w, [(y, 0.082), (y + 0.05, 0.082)], GILT, CLOSE, 8)
            h.box(-0.13, -w + 0.001, 0.17, w - 0.001, 3.325, 3.451, DARK, bottom=True)
            h.wall((0.18, w), (0.18, -w), 3.37, 3.404, GILT)
            h.wall((0, w), (0, -w), 3.44, 4.76, LIME)
            for t in (-1.35, 0, 1.35):
                h.wall((0.018, t + 0.57), (0.018, t - 0.57), 3.54, 4.52, GLASS)
                for v in (-0.59, 0, 0.59):
                    h.beam(
                        (0.058, t + v, 3.52), (0.058, t + v, 4.55), 0.055, DARK, CLOSE
                    )
            for y in (3.53, 4.54):
                h.beam((0.057, -w, y), (0.057, w, y), 0.072, DARK, FAR)


def bouloi_face(p):
    u, v = p[:, :, 0], p[:, :, 1]
    depth = -0.22 - 0.444 * v - u
    u -= np.maximum(0.0, 0.205 - 0.087 * v) * np.clip((depth + 0.075) / 0.16, 0, 1)


def ceiling(g, f):
    w = f.width
    for end, (x, m) in f.fronts.items():
        if end:
            entrance(g, f, end)
        else:
            # Block 14015 steps 36 cm towards the street at v = -1.46.
            # Bring the exposed stone, lamps and lettering onto one plane
            # clear of both walls. Keep the backs embedded in the masonry.
            porch = Mesh(lambda p: p)
            entrance(porch, f, end)
            place(g, porch, bouloi_face)
        for v in (-w, w):
            g.wall((x + m * v, v), ((1.46, 79.13)[end], v), -0.12, 4.72, STONE)
            for u in ((1.38, 79.22)[end], x + m * v):
                g.beam((u, v, 0.01), (u, v, 4.67), 0.133, BRONZE, FAR)
    for a, b, ridge in LIGHTS:
        f.glass = (a, b)
        section = [(-w, SILL), (0, ridge), (w, SILL)]
        bays = np.linspace(a, b, 6)
        _roof(g, f, section, bays)
        for v in (-w, w):
            g.quad(
                (a, v, 4.72),
                (b, v, 4.72),
                (b, v, SILL - f.floor(b)),
                (a, v, SILL - f.floor(a)),
                LIME,
            )
            for p, q in pairwise(bays):
                t = (p + q) * 0.5
                d = np.sign(v)
                h = Front(g, t, d, w)
                h.wall((0.037, -0.79), (0.037, 0.79), 4.97, 6.32, GLASS)
                for z in (-0.81, 0, 0.81):
                    h.beam((0.08, z, 4.95), (0.08, z, 6.34), 0.066, DARK, CLOSE)
                for y in (4.96, 5.91, 6.33):
                    h.beam((0.08, -0.83, y), (0.08, 0.83, y), 0.068, DARK, CLOSE)
                h.box(0, -0.91, 0.176, 0.91, 4.84, 4.94, CREAM, bottom=True)
        for u in (a, b):
            y = SILL - f.floor(u)
            g.wall((u, -w), (u, w), 4.72, y, STONE)
            # Recess the zinc behind a proud tympanum. The stone triangle
            # used to coincide with the vertical roof lining at all six ends.
            t = u + (0.096 if u == a else -0.096)
            h = SILL - f.floor(t)
            g.tri((t, -w, h), (t, 0, ridge - f.floor(t)), (t, w, h), LIME)
            g.beam((0.5 * (t + u), -w, y), (0.5 * (t + u), w, y), 0.163, STONE, FAR)
            for v in (-w, w):
                g.beam((t, v, h), (t, 0, ridge - f.floor(t)), 0.081, IRON, FAR)
        for u in bays:
            g.beam((u, -w, 5.02), (u, w, 5.02), 0.049, IRON, FAR)
            g.beam((u, 0, 5.02), (u, 0, ridge - f.floor(u)), 0.038, IRON, CLOSE)
    for v in (-w + 0.07, w - 0.07):
        g.beam((1.22, v, 4.69), (79.28, v, 4.69), 0.183, CREAM, FAR)
    for a, b in zip(
        [f.start, *[q for _, q, _ in LIGHTS]], [*[p for p, _, _ in LIGHTS], f.end]
    ):
        m = -0.444 if a == f.start else 0
        n = -0.448 if b == f.end else 0
        g.quad(
            (a - w * m, -w, 4.72),
            (b - w * n, -w, 4.72),
            (b + w * n, w, 4.72),
            (a + w * m, w, 4.72),
            CREAM,
        )
        for l, r in pairwise(np.linspace(a + abs(m) * w, b - abs(n) * w, 4)):
            c = (l + r) / 2
            g.box(l + 0.09, -1.69, r - 0.09, 1.69, 4.632, 4.736, SAGE, bottom=True)
            for v in (-1.53, 1.53):
                g.beam((l + 0.14, v, 4.61), (r - 0.14, v, 4.61), 0.051, GILT, CLOSE)
            for u in (l + 0.159, r - 0.159):
                g.beam((u, -1.55, 4.61), (u, 1.55, 4.61), 0.05, GILT, CLOSE)
            for rad, y, paint in (
                (0.73, 4.62, GILT),
                (0.66, 4.606, INK),
                (0.45, 4.59, CREAM),
                (0.29, 4.577, LACQUER),
                (0.17, 4.56, GILT),
            ):
                disc(g, (c, 0, y), (0, 0, -1), rad, paint, CLOSE, 16)
            for angle in np.linspace(0, 2 * np.pi, 12, endpoint=False):
                disc(
                    g,
                    (c + 0.55 * np.cos(angle), 0.55 * np.sin(angle), 4.589),
                    (0, 0, -1),
                    0.064,
                    GOLD,
                    TRIM,
                    6,
                )


class Streets:
    """The pedestrian street and the marble share base tile 1708."""

    def __init__(self, f):
        from paris_royal93 import Bouloi

        road = Aisle((3659.45, -660.48), (3703.05, -692.68), 0, 54, 2.36, (), {})
        self.plans = ((Marble(f), f.frame), (Bouloi(), road.frame))
        self.extent = sh.union_all(
            [sh.transform(p.extent, t.world) for p, t in self.plans]
        )
        self.edges = sh.union_all(
            [sh.transform(p.edges, t.world) for p, t in self.plans]
        )

    def profile(self, c, base):
        for p, t in self.plans:
            base = p.profile(t.local(c), base)
        return base

    def label(self, c, m):
        for p, t in self.plans:
            p.label(t.local(c), m)


def build(out):
    names = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, names[: names.index("garesnouveau.ikh") + 1])
    f = Galerie()
    open_walls(patch, f)
    recut(
        ROOT,
        patch,
        Streets(f),
        np.asarray,
        np.asarray,
        "Véro-Dodat",
        materials=(5, 36),
    )
    g = Mesh(lambda p: p)
    ceiling(g, f)
    shops(g, f)
    patch.add(f.mesh(g), limit=2400)
    from paris_royal93 import build as royal

    royal(patch)
    from paris_jacobins93 import build as jacobins

    jacobins(patch)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    build(cli.parse_args().out)
