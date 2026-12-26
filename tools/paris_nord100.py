"""Branches basses et pieds des candélabres. Détails et limites dans docs/v100/nord.md."""

import math

import numpy as np
from paris_halles import ROOT, nearby
from paris_halles_mesh import Mesh, circle, sides
from paris_hallespie import Ground
from paris_verdun94 import grille

METAL = (8, (53, 62, 60))
PATINA = (8, (44, 55, 55))


def lamp(mesh, center, new_foot):
    """Décaler un fût municipal en conservant la lanterne et ses ancrages d’hiver."""
    a, b, y = new_foot
    p = mesh["p"]
    selected = np.linalg.norm(p[:, :, ::2] - center, axis=2).max(axis=1) < 0.54
    glass = selected & (mesh["id"][:, 0] == 7)
    pole = selected & (mesh["rgb"][:, 0] == [53, 62, 60]).all(axis=1)
    base = selected & (mesh["rgb"][:, 0] == [47, 54, 51]).all(axis=1)
    if selected.sum() != 48 or any(mask.sum() != 12 for mask in (glass, pole, base)):
        raise ValueError(f"Candélabre inattendu à {center}")
    lo = p[glass].min(axis=(0, 1))
    hi = p[glass].max(axis=(0, 1))
    x, h, z = ((hi + lo) / 2).astype(float)
    if math.hypot(x - a, z - b) < 0.46 or h - y < 2.6:
        raise ValueError(f"Vérifier le pied du luminaire à {center}")
    moved = mesh.copy()
    top = h + 0.48
    shaft = moved["p"]
    shaft[pole | base] += np.array([a - x, 0, b - z])
    shaft[base, :, 1] += y - 0.26 - p[base, :, 1].min()
    shaft[pole, :, 1] = np.where(p[pole, :, 1] > h - 0.02, top + 0.08, y - 0.30)
    g = Mesh(np.asarray)
    g.beam((a, b, top), (x, z, top), 0.108, METAL, ends=True)
    g.beam(
        (a, b, top - 0.62), (0.4 * a + 0.6 * x, 0.4 * b + 0.6 * z, top), 0.064, PATINA
    )
    g.box(x - 0.05, z - 0.05, x + 0.05, z + 0.05, h + 0.325, top, PATINA)
    g.post((a, b), 0.114, top + 0.055, top + 0.125, PATINA)
    bracket = np.concatenate([m for _, _, m in g.emit()])
    return np.concatenate([moved, bracket])


# Bloc, indice d'instance et position dans la carte de départ.
TREES = {
    40415: [
        (6, 3224.931, -2632.214),
        (3, 3234.329, -2628.918),
        (5, 3243.789, -2625.680),
        (2, 3256.274, -2621.324),
    ],
    39675: [
        (3, 3269.654, -2616.693),
        (6, 3285.399, -2611.142),
        (2, 3301.470, -2605.583),
    ],
    40986: [(6, 3866.092, -2242.233)],
    39783: [(12, 5745.899, -2299.305)],
}
# Premières branches et sommet des trois prototypes de metro.iks.
CROWNS = {5: (3.476, 10.099), 6: (2.816, 9.894), 7: (2.395, 9.829)}
# Les ampoules restent à leur place. À Brady on s'écarte au sud de la traversée.
LAMPS = {
    47306: ((2953.883, -1480.828), (2955.11, -1481.09)),  # Scribe
    48014: ((4687.584, -2560.278), (4686.81, -2558.93)),  # Dunkerque
    48028: ((4702.472, -621.383), (4701.21, -620.47)),  # Grenier-Saint-Lazare
    48079: ((4814.405, -1542.740), (4814.03, -1541.28)),  # Brady
}


def prune(row, grade, g):
    # Reprendre la taille de Fabien, conserver le sommet et ménager 2,55 m
    # de hauteur sous la couronne. Le fût ajouté garde section, teinte et angle.
    x, _, z = row[:3]
    low, high = CROWNS[int(row[8])]
    floor = grade(x, z)
    top = row[1] + high * row[3]
    row[3] = (top - floor - 2.55) / (high - low)
    row[1] = top - high * row[3]
    foot = row[1] - 0.4 * row[3]
    if foot <= floor or row[3] < 0.20:
        raise ValueError(f"Taille d’arbre incohérente en {x}, {z}")
    loop = circle((x, z), 0.16 * row[3] * math.sqrt(2), 4, math.pi / 4 - row[4])
    color = tuple((np.array([81, 70, 57]) * row[5:8]).astype(int))
    for a, b in sides(loop):
        g.wall(a, b, floor - 0.13, foot, (0, color))
    grille(g, grade, (x, z), 0.255)


def apply(patch):
    for block in [*TREES, *LAMPS]:
        if block in TREES:
            xx, zz = np.array(TREES[block])[:, 1:].T
        else:
            xx, zz = np.array(LAMPS[block]).T
        box = xx.min() - 1, zz.min() - 1, xx.max() + 1, zz.max() + 1
        records = list(nearby(ROOT, box, include_relief=False))
        grade = Ground(
            [patch.terrain(i, s, b, m)[-1] for i, l, _, s, b, m in records if l == 0]
        )
        [(i, layer, detail, size, _, m)] = [r for r in records if r[0] == block]
        if i in TREES:
            new = m.copy()
            g = Mesh(np.asarray)
            for j, x, z in TREES[i]:
                if math.hypot(m[j, 0] - x, m[j, 2] - z) > 0.01:
                    raise ValueError(f"Groupe d’arbres inattendu en {i}")
                prune(new[j], grade, g)
            patch.add(g)
        else:
            center, pos = LAMPS[i]
            new = lamp(m, center, (*pos, grade(*pos)))
        patch.replace(i, len(m), size, layer, detail, new)
