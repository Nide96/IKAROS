"""Palais-Royal, galeries du jardin et retour vers la cour. Voir docs/v89/royal.md."""

import argparse
import hashlib
import json
import re
import zlib
from itertools import pairwise
from math import atan2, cos, pi, sin
from pathlib import Path

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_galeries import trim
from paris_guichets_sol import recut
from paris_halles import ROOT, VERTEX, Overlay, encode, nearby, split
from paris_halles_mesh import CLOSE, IRON, LIME, MID, STONE, WARM, Mesh
from paris_industrial import lathe
from paris_royal import shaft

SITE = Frame(
    *json.loads(Path(__file__).with_name("paris_rives.json").read_text())["royal"][
        "frame"
    ]
)
# Empreintes du dernier état, y compris les pignons déjà repris pour Vivienne.
WALLS = {
    13955: "0263fc72ea501452994172838e599f6104483c217d8f2525bbaf37584cb04594",
    13956: "b72b6672bd3dc6763c3057550609714548816ea9ac2badae02bd3452583fc0f1",
    13985: "63113eddb0ea195627a2f43feb62b75a91077ae473cd75b8a4ec325b3564a91e",
    13986: "da88595925dc8792d33dd35dd23dc31e4ef357376487bc7e7044d828331c1e9b",
    13987: "a047cf6ddca37c7158a4dc62682744cf53b931ee45342ea11a66a93b97c3c6bb",
    15107: "9c050a05d7a32fc8cc81c3f5c1fa129bfb1b915fb2b22bc80a96cdf6f0481109",
    15108: "daf607aec329c459489b8fd0bfaacf6c5a1e2d78dec5ee3ad50d0f9617987aa7",
    15162: "0146892019b5b5ffe11179d5389161d6ed9a3e3f2cf729c95667502a85e455e0",
    15163: "780f6c35a1276ffd084accf8c03501fdb6509fba6bcc12f849de0c65ae376dc8",
    14013: "84a582b9492e5b633f1d20ea7dda1658d8114aec99623ea0c0ade45dcdea8478",
}
ARCHES = {
    (1, 0): (49578, 49579),
    (2, 0): range(49581, 49585),
    (2, 132): range(49590, 49594),
}
HEIGHT = 12.62
PAVEMENT = 7.16


class Aisle:
    """Le jardin est à droite du parcours. Les vitrines sont du côté v positif."""

    def __init__(self, a, b, count):
        delta = np.subtract(b, a)
        self.length = np.linalg.norm(delta)
        self.count = count
        self.step = self.length / count
        self.frame = Frame(*SITE.world(a), atan2(delta[1], delta[0]) + 0.342085)
        self.world = self.frame.world


# Piles sur les fronts IGN. Dans les deux angles la galerie continue derrière
# la dernière pile de chaque aile, jusqu'au retour de la devanture voisine.
NW, NE = (-47.54, -114.79), (46.44, -113.54)
GARDEN = (
    Aisle(NW, (-46.12, 111.89), 71),
    Aisle(NE, NW, 30),
    Aisle((44.81, 111.89), NE, 71),
)
COURT = (
    Aisle((-33.94, 111.9), (-33.78, 191.47), 25),
    Aisle((32.24, 190.5), (32.13, 111.9), 25),
)


# La galerie de Chartres se resserre sous l'aile sud avant la rue.
SOUTH = Aisle((-33.78, 191.47), (-33.68, 209.16), 6)


ENDS = (
    Aisle((-46.2, 111.89), (-32.81, 111.89), 4),
    Aisle((31.08, 111.89), (44.92, 111.89), 4),
)


def cut(mesh, wing, a, b, w, top, offset):
    # Plusieurs refends disparaissent en totalité. Conserver alors également
    # la forme (0, 3) du tableau afin de pouvoir combiner les coupes suivantes.
    u, v = np.moveaxis(wing.frame.local(mesh["p"][:, :, ::2]), -1, 0)
    fields = [u - a, b - u, w + v - offset, w - v + offset, top - mesh["p"][:, :, 1]]
    keys = np.flatnonzero(np.all(np.max(fields, axis=2) >= 0, axis=0))
    if not len(keys):
        return mesh
    parts = [piece for i in keys for piece in trim(mesh[i], [d[i] for d in fields])]
    return np.concatenate(
        (np.delete(mesh, keys, axis=0), np.array(parts, dtype=VERTEX).reshape(-1, 3))
    )


def clear(mesh):
    for wing in ENDS:
        mesh = cut(
            mesh, wing, -0.10, wing.length + 0.10, 2.18, HEIGHT + 0.12, offset=1.98
        )
    for wing in GARDEN:
        mesh = cut(
            mesh, wing, -4.04, wing.length + 4.04, 2.37, HEIGHT + 0.08, offset=1.69
        )
    for wing in COURT:
        mesh = cut(
            mesh, wing, -0.16, wing.length + 0.16, 2.48, HEIGHT + 0.08, offset=1.16
        )
    return cut(
        mesh, SOUTH, -0.08, SOUTH.length + 0.18, 1.80, HEIGHT + 0.04, offset=1.67
    )


def rebuild(patch):
    for i, layer, _, size, _, mesh in nearby(
        ROOT, (3400, -1030, 3620, -690), include_relief=False
    ):
        if i not in WALLS:
            continue
        if i in patch.structures:
            mesh = patch.building(i)
        if layer != 1 or hashlib.sha256(mesh).hexdigest() != WALLS[i]:
            raise ValueError(f"Vérifier la façade {i}")
        new = clear(mesh)
        if len(new) and not np.array_equal(new, mesh):
            if i in patch.structures:
                patch.rebuild_structure(i, new)
            else:
                patch.replace(i, len(mesh), size, 1, 0, new)
    if patch.records.keys() != WALLS.keys():
        raise ValueError(f"Mur manquant {WALLS.keys()-patch.records.keys()}")


def install(patch, g):
    # Le calque 0.22 partage un bloc entre garde-corps du bassin et arcades.
    # On ne remplace que les anciennes travées extérieures, aux mêmes LOD.
    remaining = set(ARCHES)
    for kind, detail, mesh in g.emit():
        blocks = list(split(mesh, 3000))
        key = kind, detail
        remaining.remove(key)
        for i in ARCHES[key]:
            if kind == 1:
                path, offset, count, size, _ = patch.structures[i]
            else:
                path, offset, count, size, _, lod = patch.accessories[i]
                if detail != lod:
                    raise ValueError(i)
            if path.name != "royal.ikh":
                raise ValueError(i)
            with path.open("rb") as f:
                f.seek(offset)
                old = np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(
                    count, 3
                )
            x, z = SITE.local(old["p"][:, :, ::2]).mean(1).T
            centre = (abs(x) < 30) & (z > -92)
            new = np.concatenate((old[centre], blocks.pop()))
            patch.records[i] = count, size, *encode(kind + 256, detail, new)
        for block in blocks:
            patch.replace(patch.next, 0, 0, kind, detail, block)
            patch.next += 1
        print(kind, detail, len(mesh), "triangles")
    if remaining:
        raise ValueError("Portée manquante")


class Ground:
    def __init__(self):
        edges, shapes = [], []
        for wing in GARDEN + COURT + (SOUTH,):
            l = wing.length
            margin, depth = (3.87, 3.98) if wing in GARDEN else (0.0, 3.55)
            a, b = -margin, l + margin
            if wing is COURT[0]:
                a = -7.20
            elif wing is COURT[1]:
                b += 7.80
            polygon = sh.Polygon(
                wing.world([(a, -0.25), (b, -0.25), (b, depth), (a, depth)])
            )
            shapes.append(polygon)
            for v in (0.18, 0.29, depth - 0.41, depth - 0.32):
                edges.append(sh.LineString(wing.world([(a, v), (b, v)])))
            for u in np.linspace(0, l, wing.count + 1):
                edges.append(sh.LineString(wing.world([(u, -0.25), (u, depth)])))
        for wing in ENDS:
            shapes.append(
                sh.Polygon(
                    wing.world(
                        [(0, -0.06), (wing.length, -0.06), (wing.length, 4), (0, 4)]
                    )
                )
            )
        self.walk = sh.union_all(shapes)
        self.extent = self.walk.buffer(0.95, join_style="mitre")
        self.edges = sh.union_all([self.walk.boundary, self.extent.boundary, *edges])

    def profile(self, coords, initial):
        dist = sh.distance(self.walk, sh.points(coords.astype(np.float32)))
        return initial + (PAVEMENT - initial) * np.clip(1 - dist / 0.95, 0, 1)

    def label(self, coords, mesh):
        c = coords.mean(1)
        inner = sh.contains_xy(self.walk, *c.T)
        mesh["id"][inner] = 36
        mesh["tag"][inner] = 0
        mesh["rgb"][inner] = (194, 184, 164)
        for wing in GARDEN + COURT + (SOUTH,):
            uv = wing.frame.local(coords)
            u, v = uv.mean(1).T
            depth = 3.98 if wing in GARDEN else 3.55
            sel = inner & (u > 0) & (u < wing.length) & (v > -0.25) & (v < depth)
            mesh["uv"][sel] = uv[sel]
            edge = ((v > 0.18) & (v < 0.29)) | ((v > depth - 0.41) & (v < depth - 0.32))
            mesh["rgb"][sel & edge] = (133, 123, 111)


def lantern(g, x, d):
    g.post((x, d), 0.023, 11.81, HEIGHT + 0.02, IRON, CLOSE, 5)
    lathe(
        g,
        x,
        d,
        [(11.24, 0.046), (11.31, 0.154), (11.70, 0.199), (11.84, 0.041)],
        IRON,
        MID,
        6,
        True,
    )
    lathe(g, x, d, [(11.32, 0.161), (11.685, 0.205)], (14, (247, 218, 162)), CLOSE, 6)


def gallery(g, wing, index):
    # Le plafond et les murs de fond rejoignent les refends recoupés.
    l, s = wing.length, wing.step
    a = -0.03 if index == 2 else -3.99
    b = l + 0.03 if index == 0 else l + 3.99
    # Décaler les deux retours en altitude pour ne pas superposer
    # les sous-faces à l'angle de Beaujolais.
    dy = 0.018 if index == 1 else 0.0
    g.box(a, -0.08, b, 4.10, HEIGHT + dy, 13.07 + dy, STONE, bottom=True)
    g.box(a, 3.88, b, 4.11, 6.73, HEIGHT + 0.03, WARM)
    g.box(0, -0.21, l, 0.74, 12.37, 12.78, LIME)
    g.box(0, -0.14, l, 0.70, 12.13, 12.26, WARM, MID)
    for u in (0, l):
        if (index == 0 and u == l) or (index == 2 and u == 0):
            continue
        g.box(
            u - 3.92 if u == 0 else u,
            3.78,
            u if u == 0 else u + 3.92,
            3.88,
            6.89,
            12.52,
            STONE,
        )
    w = 0.375
    for i, x in enumerate(np.linspace(0, l, wing.count + 1)):
        if index != 1 or 0 < i < wing.count:
            g.box(x - w, 0.005, x + w, 0.682, 6.75, 12.41, STONE)
            g.box(x - w - 0.067, -0.062, x + w + 0.067, 0.746, 6.95, 7.53, WARM)
            g.box(x - w - 0.048, -0.043, x + w + 0.048, 0.723, 10.81, 11.01, LIME, MID)
            g.box(x - w - 0.067, -0.061, x + w + 0.067, 0.746, 7.54, 7.60, LIME, MID)
        if i == wing.count:
            continue
        m = x + s * 0.5
        r = s * 0.5 - w
        arc = [(m + r * cos(t), 10.99 + r * sin(t)) for t in np.linspace(0, pi, 11)]
        for (u, y), (v, h) in pairwise(arc):
            for d in (0.005, 0.682):
                g.quad((u, d, y), (v, d, h), (v, d, 12.42), (u, d, 12.42), STONE)
            g.quad((u, 0.005, y), (v, 0.005, h), (v, 0.682, h), (u, 0.682, y), WARM)
            g.beam((u, -0.048, y), (v, -0.048, h), 0.126, LIME, MID)
            g.beam((u, 0.732, y), (v, 0.732, h), 0.101, LIME, CLOSE)
        if i % 2 == 1:
            lantern(g, m, 2.13)
        shop(g, x, s, (i // 3 + index * 2) % 5)


def shop(g, x, s, k):
    shade = (
        0,
        [(47, 63, 59), (58, 61, 65), (84, 57, 51), (47, 58, 73), (81, 77, 69)][k],
    )
    glass = (
        19,
        [(82, 95, 96), (92, 99, 102), (115, 113, 102), (70, 86, 93), (94, 100, 95)][k],
    )
    a, b = x + 0.135, x + s - 0.135
    g.box(a - 0.02, 3.68, b + 0.02, 3.90, 7.105, 7.246, STONE)
    g.wall((a, 3.804), (b, 3.804), 7.24, 10.85, glass)
    g.box(a, 3.755, b, 3.865, 7.239, 7.53, shade, MID)
    g.box(a, 3.732, b, 3.887, 9.81, 10.17, shade, MID)
    g.box(a - 0.06, 3.681, b + 0.06, 3.898, 10.17, 10.247, WARM, MID)
    for u in (a, a + 0.9, b - 0.9, b):
        g.box(u - 0.046, 3.746, u + 0.046, 3.88, 7.238, 10.89, shade, MID)
    g.beam((a, 3.756, 10.83), (b, 3.756, 10.83), 0.09, shade, MID)
    g.beam(
        (a + 0.975, 3.705, 8.03),
        (a + 0.975, 3.705, 8.38),
        0.044,
        (0, (172, 135, 80)),
        CLOSE,
        ends=True,
    )


def court(g, wing):
    l = wing.length
    g.box(0, -0.19, l, 3.75, HEIGHT + 0.01, 12.96, STONE, bottom=True)
    left = wing is COURT[0]
    # Les deux extrémités de la galerie du Jardin doivent rester ouvertes.
    start, end = (4.12, l) if left else (0, l - 4.12)
    g.box(start, 3.47, end, 3.69, 6.75, HEIGHT + 0.04, WARM)
    if not left:
        g.box(-0.07, -0.04, 0.04, 3.66, 6.74, HEIGHT + 0.04, STONE)
    g.box(0, -0.29, l, 0.55, 12.41, 12.8, LIME)
    # Conserver le pas du péristyle et les deux passages transversaux.
    columns = 0.452 + np.arange(25) * 3.19
    stations = [*columns, l - 0.41] if left else [0.21, *(l - columns[::-1])]
    for i, x in enumerate(stations):
        shaft(g, x, 0.08, PAVEMENT, 12.42)
        if start < x < end:
            g.box(x - 0.28, 3.25, x + 0.28, 3.48, 7.03, 12.55, STONE)
            if x + wing.step < end and (x > 30 if left else x < 49):
                # Châssis en retrait de la cour, sans inventer des entrées.
                a, b = x + 0.51, x + wing.step - 0.51
                g.wall((a, 3.419), (b, 3.419), 7.54, 10.96, (19, (71, 78, 79)))
                for t in (a, (a + b) * 0.5, b):
                    g.beam((t, 3.386, 7.53), (t, 3.386, 11), 0.086, IRON, MID)
                for y in (7.54, 9.94, 10.96):
                    g.beam((a, 3.37, y), (b, 3.37, y), 0.103, IRON, MID)
                g.box(a - 0.13, 3.20, b + 0.13, 3.48, 7.44, 7.59, LIME, MID)
        if i % 2 == 0 and i < wing.count:
            lantern(g, x + wing.step * 0.5, 1.8)


def south(g, wing):
    length = wing.length
    g.box(0, -0.17, length, 3.66, HEIGHT - 0.06, HEIGHT + 0.18, STONE, bottom=True)
    for d in (0, 3.40):
        g.box(0, d - 0.07, length, d + 0.09, 6.75, HEIGHT, WARM)
        for x in np.linspace(0.59, length - 0.59, 6):
            g.box(x - 0.19, d - 0.17, x + 0.19, d + 0.18, 7.02, HEIGHT, STONE)
    for d in (-0.20, 3.59):
        g.box(
            length - 0.27, d - 0.24, length + 0.27, d + 0.24, 6.85, HEIGHT + 0.26, STONE
        )
        g.box(length - 0.34, d - 0.32, length + 0.34, d + 0.32, 6.85, 7.69, WARM)
        g.box(length - 0.34, d - 0.34, length + 0.34, d + 0.34, 12.04, 12.23, LIME)
    g.box(length - 0.33, -0.56, length + 0.34, 3.95, 12.26, 12.84, LIME)
    g.box(length - 0.38, -0.64, length + 0.39, 4.03, 12.74, 12.95, WARM)
    for x in (2.92, 8.85, 14.74):
        lantern(g, x, 1.73)


def links(g, wing):
    # Rejoindre la paire de colonnades de la galerie d'Orléans. Les deux
    # têtes sont déjà tenues par les ailes et les galeries de la cour.
    l = wing.length
    g.box(-0.11, -0.19, l + 0.11, 4.07, HEIGHT + 0.042, 13.07, STONE, bottom=True)
    for d in (0.462, 3.47):
        g.box(0, d - 0.58, l, d + 0.58, 12.41, 12.86, LIME)
        g.box(0, d - 0.61, l, d + 0.61, 12.48, 12.60, WARM, MID)
        first = 2.50 if wing is ENDS[0] else 4.52
        for t in (first, first + 3.19, first + 6.38):
            shaft(g, t, d, PAVEMENT, 12.42)
    lantern(g, l * 0.55, 1.98)


def build(out):
    order = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, order[: order.index("vivienne.ikh") + 1])
    if patch.base != 53564:
        raise ValueError("Calque Vivienne requis")
    rebuild(patch)
    recut(
        ROOT,
        patch,
        Ground(),
        np.asarray,
        np.asarray,
        "Palais-Royal",
        materials=(5, 36, 41, 20, 0),
    )
    total = Mesh(np.asarray)
    for index, wing in enumerate(GARDEN + COURT + (SOUTH,) + ENDS):
        g = Mesh(wing.world)
        if wing in GARDEN:
            gallery(g, wing, index)
        elif wing in ENDS:
            links(g, wing)
        elif wing is SOUTH:
            south(g, wing)
        else:
            court(g, wing)
        for reach, faces in g.batches.items():
            for pts, kind, rgb, tag, uv in faces:
                p = np.array(pts)
                p[:, :2] = wing.world(p[:, :2])
                total.tri(*p, (kind, rgb, tag), reach, uv)
    install(patch, total)
    print(sorted(i for i in patch.records if i < 53564))
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
