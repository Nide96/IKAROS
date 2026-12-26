"""Pieds d'arbres et paliers du 10e. Mesures et limites dans docs/v94/verdun.md."""

import argparse
import itertools
import math
import re
from hashlib import sha256
from pathlib import Path

import numpy as np
from paris_gares92 import walkways
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import BRONZE, CLOSE, IRON, TRIM, WARM, Mesh, circle, sides
from paris_hallespie import Ground


def fabien(patch, records, grade):
    # Modèle 7 de metro.iks. IGN classe 5 P95 moins classe 2 médiane,
    # rayon 1,90 m pour ne pas inclure le grand arbre voisin.
    [(i, _, _, size, _, rows)] = [r for r in records if r[0] == 41305]
    if (
        i in patch.claimed
        or sha256(rows).hexdigest()
        != "5828e5f62e57dc219264546da9abd0c233faa59794dab6801d6280a21da8e69c"
    ):
        raise ValueError("Check Colonel Fabien tree group")
    rows = rows.copy()
    r = rows[21]
    assert int(r[8]) == 7 and math.hypot(r[0] - 5922.195, r[2] + 2289.828) < 0.01
    y = grade(r[0], r[2])
    r[3] = (4.55 - 2.45) / (9.829 - 2.395)
    r[1] = y + 4.55 - 9.829 * r[3]
    foot = r[1] - np.float32(0.4) * r[3]
    loop = circle((r[0], r[2]), 0.16 * r[3] * math.sqrt(2.0), 4, math.pi / 4.0 - r[4])
    color = tuple((np.array([81, 70, 57]) * r[5:8]).astype(int))
    g = Mesh(np.asarray)
    for a, b in sides(loop):
        g.wall(a, b, y - 0.16, foot, (0, color))
    patch.replace(i, len(rows), size, 3, 0, rows)
    patch.add(g)


def grille(g, grade, center, inner):
    # Les nervures suivent le dévers de la chaussée, même au square.
    # Les barreaux rejoignent les deux cercles sans faces superposées.
    def ring(r):
        return [(x, z, grade(x, z) + 0.024) for x, z in circle(center, r, 40)]

    rims = [ring(r) for r in (inner, inner + 0.043, 0.65, 0.70)]
    for j, (a, b) in enumerate(itertools.pairwise(rims)):
        for k, ((p, q), (r, s)) in enumerate(zip(sides(a), sides(b))):
            if j == 1 and k % 2:
                continue
            g.quad(p, q, s, r, IRON, TRIM)
            walls = [(p, r), (s, q)] if j == 1 else [(p, q), (s, r)]
            if j != 1 and not k % 2:
                walls = [walls[j // 2]]
            for u, v in walls:
                g.quad(u, v, (*v[:2], v[2] - 0.064), (*u[:2], u[2] - 0.064), IRON, TRIM)


def plinth(g, grade, p):
    y = grade(*p)
    # Le socle carré préexistant a une demi-diagonale de 20 cm.
    for r, a, b, material in [
        (0.249, -0.065, 0.090, IRON),
        (0.215, 0.090, 0.145, BRONZE),
        (0.208, 0.145, 0.275, IRON),
    ]:
        g.post(p, r, y + a, y + b, material, CLOSE, n=12)
    for bolt in circle(p, 0.227, 4):
        g.post(bolt, 0.011, y + 0.09, y + 0.111, BRONZE, CLOSE, n=6)


def landings(patch, grade):
    strip = walkways()[0]
    g = Mesh(strip.world)
    for (start, pitch, n, _, c, w), gap in zip(strip.flights, (-0.706, -1.572, 0.017)):
        # Ouverture autour des colonnes existantes à la sortie des escaliers.
        end = start + pitch * (n - 1) + 0.012
        for a, b in [(c - w + 0.09, gap - 0.31), (gap + 0.31, c + w - 0.09)]:
            x = end + 0.52
            y = grade(*strip.world([(x + 0.19, (a + b) / 2)])[0])
            g.box(x, a, x + 0.38, b, y - 0.032, y + 0.012, WARM, TRIM)
            for j in range(4):
                u = x + 0.055 + 0.09 * j
                for v in np.arange(a + 0.05 + 0.045 * (j % 2), b - 0.032, 0.09):
                    rim = circle((u, v), 0.023, 4)
                    for p, q in sides(rim):
                        g.tri(
                            (*q, y + 0.012),
                            (*p, y + 0.012),
                            (u, v, y + 0.022),
                            BRONZE,
                            TRIM,
                        )
    patch.add(g)


def build(out):
    files = re.findall(
        r'"([a-z]+\.ikh)"',
        (ROOT.parents[1] / "src/metro.hpp")
        .read_text()
        .split("districtFiles{")[1]
        .split("};")[0],
    )
    patch = Overlay(ROOT, files[: files.index("vincentbis.ikh") + 1])
    if patch.base != 54088:
        raise ValueError("Check prior overlays")
    records = list(nearby(ROOT, (5290, -2310, 5930, -2090)))
    grade = Ground(
        [patch.terrain(i, s, box, m)[-1] for i, l, _, s, box, m in records if l == 0]
    )
    fabien(patch, records, grade)
    landings(patch, grade)
    for lamps, trees in [
        ([(5336.998, -2192.545), (5346.295, -2183.341), (5353.818, -2178.614)], []),
        (
            [(5351.949, -2142.215)],
            [(5348.367, -2139.879, 0.34), (5355.899, -2143.643, 0.57)],
        ),
        ([], [(5306.388, -2120.099, 0.28)]),
        ([], [(5425.726, -2160.165, 0.28), (5455.15, -2158.589, 0.31)]),
    ]:
        g = Mesh(np.asarray)
        for p in lamps:
            plinth(g, grade, p)
        for x, z, r in trees:
            grille(g, grade, (x, z), r)
        patch.add(g)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    build(cli.parse_args().out)
