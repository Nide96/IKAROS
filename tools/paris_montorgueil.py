"""Append the market streets, Guimard staircase and northern trellis.

Rebuild after canaldetail.ikh. The historic Forum and canal are inputs only.
The orientations in paris_sentier_etals.json point from the facades to the
street, not along the OSM road. See docs/v84 for the survey and limitations.
"""

import argparse
import json
import math
import re
from pathlib import Path

import numpy as np
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import CLOSE, FAR, GOLD, IRON, MID, TRIM, Mesh
from paris_hallespie import Ground
from paris_lieux_culturels import landmarks
from paris_montorgueil_marche import _letters, stand
from paris_montorgueil_sol import pave
from paris_sentier_entree import gateway, stairs
from paris_sentier_releve import PATH, lanes

BLUE = (0, (19, 52, 109))
GLOW = (14, (235, 188, 106))
CREAM = (0, (241, 230, 196))
# The street layout is surveyed. Generic businesses are original and alternate
# along both sides, with three identifiable historic addresses as landmarks.
SIGNS = {
    "primeur": ["LA CORBEILLE", "LES HALLES", "FRAIS DU JOUR", "CÔTÉ JARDIN"],
    "fleurs": ["PÉTALES", "CAMÉLIAS", "FLEURS DU JOUR", "JARDIN DE VILLE"],
    "poisson": ["LA CRIÉE", "LA MARÉE", "LE LARGE", "LA CÔTE"],
    "fromage": ["LA CAVE", "LES ALPAGES", "LE TERROIR", "LE LAITIER"],
    "boulangerie": ["PAIN DORÉ", "LE FOURNIL", "ÉPIS", "MICHE ET MIE"],
    "patisserie": ["LA TARTE", "PRALINE", "SUCRE GLACE", "LE MACARON"],
    "bistrot": [
        "CHEZ PAUL",
        "LE ZINC",
        "LA TERRASSE",
        "CAFÉ DES AMIS",
        "LES VOISINS",
        "LE PETIT BAR",
        "LE PARISIEN",
        "LE RENDEZ VOUS",
    ],
}


def stohrer(g):
    # Existing surveyed bakery below, fascia at u=-.082 m. Dress the blue
    # canvas proud of it. The canopy has a separate scalloped leading edge.
    g.box(-0.071, -2.253, 0.011, 2.253, 2.82, 3.407, BLUE, bottom=True)
    for h in (2.868, 3.367):
        g.wall((0.014, 2.245), (0.014, -2.245), h, h + 0.016, GOLD, CLOSE)
    _letters(g, "STOHRER", 0.022, 0, 3.132, 3.84, 0.092, CLOSE, GLOW)
    for i in range(16):
        a, b = -2.11 + i * 0.26375, -2.11 + (i + 1) * 0.26375
        mat = (0, (24, 64 + 4 * (i % 2), 135 + 5 * (i % 2)))
        g.quad((0, a, 2.82), (0, b, 2.82), (1.426, b, 2.435), (1.426, a, 2.435), mat)
        g.wall((1.426, b), (1.426, a), 2.263, 2.436, mat)
        c = (a + b) * 0.5
        g.tri((1.426, a, 2.263), (1.426, b, 2.263), (1.426, c, 2.218), mat)
        g.strips(
            [(1.43, a, 2.278), (1.43, c, 2.233), (1.43, b, 2.278)], 0.016, GOLD, CLOSE
        )
    for v in (-2.09, 2.09):
        g.beam((1.40, v, 0.025), (1.40, v, 2.425), 0.038, GOLD, FAR)
    _letters(g, "DEPUIS 1730", 1.436, 0, 2.349, 2.18, 0.028, TRIM, CREAM)


def snail(g):
    # Hand-built gilded spiral above the street sign. No photo textures.
    brass = (32, (213, 156, 64))
    g.box(0.03, -0.86, 0.42, 0.86, 3.55, 3.648, IRON)
    g.beam((0.214, -0.68, 3.682), (0.214, 0.39, 3.718), 0.144, brass, MID)
    g.beam((0.214, 0.38, 3.718), (0.214, 0.63, 4.07), 0.13, brass, MID)
    for u in (0.16, 0.275):
        g.beam((u, 0.63, 4.07), (u, 0.78, 4.247), 0.028, brass, CLOSE)
    g.strips(
        [
            (0.22, -0.13 + 0.0354 * t * math.sin(t), 4.046 + 0.0354 * t * math.cos(t))
            for t in np.linspace(0.7, 10.48, 42)
        ],
        0.119,
        brass,
        MID,
    )


def lantern(g, v):
    # Wall brackets leave the first 3.65 m of the street clear.
    g.beam((0.025, v, 3.82), (0.78, v, 4.24), 0.03, IRON, CLOSE)
    g.beam((0.012, v, 4.24), (0.89, v, 4.24), 0.052, IRON, MID)
    g.beam((0.854, v, 4.248), (0.854, v, 4.084), 0.051, IRON, MID)
    g.box(0.665, v - 0.19, 1.043, v + 0.19, 4.032, 4.1, IRON, MID, bottom=True)
    g.box(0.764, v - 0.096, 0.95, v + 0.096, 3.655, 3.704, IRON, MID, bottom=True)

    def ring(r, h):
        return [
            (0.854 + r * i, v + r * j, h)
            for i, j in [(-1, -1), (-1, 1), (1, 1), (1, -1)]
        ]

    top, bot = ring(0.162, 4.036), ring(0.078, 3.69)
    for i in range(4):
        g.quad(bot[i - 1], bot[i], top[i], top[i - 1], (14, (171, 152, 111)), MID)
        g.beam(bot[i], top[i], 0.023, IRON, CLOSE)


def build_market(patch):
    # The material changes from pave() preserve every ground plane. Read the
    # complete underlying road surface too, for the unpaved side streets.
    blocks = [
        patch.terrain(i, size, b, m)[-1]
        for i, layer, _, size, b, m in nearby(
            ROOT, (3740, -1640, 4450, -646), include_relief=False
        )
        if layer == 0
    ]
    ground = MarketGround(blocks)
    data = json.loads(PATH.with_name("paris_sentier_etals.json").read_text())
    out = Mesh(lambda p: p)
    for index, row in enumerate(data):
        at = np.array(row["at"])
        normal = np.array(row["normal"])
        frame = np.array([normal, normal[::-1] * [-1, 1]])
        g = Mesh(lambda p: p)
        node = row["node"]
        kind = row["kind"]
        seed = row["seed"]
        width = row["width"]
        title = None
        tint = None
        if seed % 3 or kind == "bistrot":
            choices = SIGNS[kind]
            title = choices[(index + seed // 12) % len(choices)]
        if node == 2164935920:
            title = "ROCHER DE CANCALE"
            tint = (35, 88, 121)
        if node == 681294130:
            title = "L’ESCARGOT"
            tint = (59, 69, 55)
        stand(
            g, kind, seed, width, row["depth"], full=row["full"], title=title, tint=tint
        )
        if node == 1679367439:
            stohrer(g)
        elif node == 681294130:
            snail(g)
        elif row["full"] and seed % 4 == 0:
            lantern(g, 0.5 * width - 0.204)
        # Interpolate a submesh's exact terrain heights once per unique XZ.
        # This keeps posts, tables and small objects in a shared local frame.
        for reach, faces in g.batches.items():
            points = np.array([a[0] for a in faces], float)
            xz = points[:, :, :2] @ frame + at
            uv, inv = np.unique(xz.reshape(-1, 2), axis=0, return_inverse=True)
            heights = ground.sample(uv)
            points[:, :, 2] += heights[inv].reshape(xz.shape[:2])
            points[:, :, :2] = xz
            out.batches[reach].extend(
                (pts, *face[1:]) for pts, face in zip(points, faces)
            )
    # Enamel street plates use the same wall normals as the shopfronts.
    plates = json.loads(PATH.with_name("paris_sentier_plaques.json").read_text())
    for plate in plates:
        at = np.array(plate["at"])
        normal = np.array(plate["normal"])
        frame = np.array([normal, normal[::-1] * [-1, 1]])
        g = Mesh(lambda p: p)
        label = plate["street"].upper().replace("'", "’")
        category, name = label.split(" ", 1)
        if len(name) > 16:
            cut = min(
                (i for i, l in enumerate(name) if l in " -"),
                key=lambda i: abs(i - len(name) * 0.5),
            )
            category += " " + name[: cut + 1].strip()
            name = name[cut + 1 :]
        g.box(
            0.004, -0.53, 0.042, 0.53, 2.50, 3.094, (0, (16, 71, 57)), MID, bottom=True
        )
        for d, w, lo, hi, mat in (
            (0.044, 0.48, 2.545, 3.049, CREAM),
            (0.047, 0.467, 2.558, 3.036, BLUE),
        ):
            g.wall((d, w), (d, -w), lo, hi, mat, MID)
        _letters(g, category, 0.053, 0, 2.914, 0.864, 0.032, CLOSE, CREAM)
        _letters(g, name, 0.053, 0, 2.711, 0.864, 0.036, CLOSE, CREAM)
        h = ground(*(at + normal * 0.27))
        for reach, faces in g.batches.items():
            for pts, *tail in faces:
                p = np.array(pts, float)
                p[:, :2] = p[:, :2] @ frame + at
                p[:, 2] += h
                out.batches[reach].append((p, *tail))
    patch.add(out, limit=2100)


class MarketGround(Ground):
    def sample(self, xz):
        import shapely as sh

        p, tri = self.tree.query(sh.points(xz), predicate="intersects")
        if len(set(p)) != len(xz):
            raise ValueError("Missing pavement under stall")
        result = np.empty(len(xz))
        coeff = self.plane[tri]
        result[p] = (coeff[:, :2] * xz[p]).sum(axis=1) + coeff[:, 2]
        return result


def build(output):
    spec = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([a-z]+\.ikh)"', spec.split("districtFiles{")[1].split("};")[0]
    )
    previous = order[: order.index("montorgueil.ikh")]
    if previous[-1] != "canaldetail.ikh":
        raise ValueError("Check Montorgueil overlay order")
    patch = Overlay(ROOT, previous)
    ground = pave(patch, list(lanes(json.loads(PATH.read_text())["roads"])))
    stairs(patch, ground)
    gateway(patch, ground)
    build_market(patch)
    landmarks(patch)
    patch.save(output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    build(cli.parse_args().out)
