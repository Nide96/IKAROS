"""Corrections localisées des cheminements du 5e, après sept.ikh."""

from math import dist

import numpy as np
import shapely as sh
from paris_foy89 import Paving, Strip
from paris_guichets_sol import recut
from paris_halles import ROOT, nearby
from paris_halles_mesh import IRON, LIME, SHADE, STONE, Mesh
from paris_sentier90 import cut


def survey():
    strips = {}

    def add(key, a, b, left, right, profile, gutters=()):
        strips[key] = Strip(
            a, b, (0, -left, dist(a, b), right), profile, gutters=gutters
        )

    add(
        "monte",
        (4268.55, 512.54),
        (4293.45, 529.21),
        2.27,
        2.24,
        [(0, 3.01), (5, 2.90), (16, 2.69), (25, 2.50), (27.5, 2.50), (30, 2.83)],
        (-1.10, -0.97, 1.94, 2.08),
    )
    add(
        "tournelle",
        (4756.15, 763.846),
        (4795.2, 785.53),
        2.42,
        2.40,
        [
            (0, 1.88),
            (6, 2.08),
            (13, 2.52),
            (25, 2.60),
            (31, 2.40),
            (38, 1.89),
            (44, 1.71),
        ],
        (-2.28, -2.14, 2.12, 2.26),
    )
    add(
        "chat",
        (4111.92, 473.29),
        (4124.91, 442.05),
        0.69,
        0.67,
        [(0, 7.63), (7, 7.75), (16, 8.05), (25, 8.50), (34, 8.95)],
        (-0.15, -0.04, 0.04, 0.15),
    )
    add(
        "bouvart",
        (4147.93, 976.79),
        (4161.63, 951.56),
        0.62,
        0.64,
        [(0, 21.32), (6, 21.43), (29, 21.49)],
        (-0.5, -0.4, 0.4, 0.5),
    )
    add(
        "boule",
        (4781.64, 1521.55),
        (4785.92, 1548.66),
        2.48,
        3.21,
        [(0, 18.19), (12, 18.23), (27, 18.19)],
    )
    add(
        "boule_n",
        (4787.32, 1503.58),
        (4781.64, 1521.55),
        2.34,
        2.36,
        [(0, 16.35), (4, 16.61), (11, 17.50), (16, 18.12), (19, 18.19)],
    )
    add(
        "chevreul",
        (4804.74, 1494.12),
        (4817.5, 1493.07),
        2.32,
        2.32,
        [(0, 14.95), (4, 15.07), (9, 15.16), (13, 14.86)],
    )
    add(
        "poissy",
        (4528.66, 1017.12),
        (4521.12, 1032.61),
        2.36,
        2.36,
        [(0, 7.60), (17.2, 7.72)],
    )
    return strips


def towpath(patch, s):
    # Le retour de maçonnerie d'origine chevauchait le cheminement du port.
    # Dégager son pied côté terre en gardant les fers, le tablier et les parements hauts.
    m = patch.building(52416)
    stone = m["id"][:, 0] == 21
    if stone.sum() != 32:
        raise ValueError("Relever à nouveau le pont au Double")
    new = cut(m[stone], s, 5, 28, 2.26, 5.96)
    patch.rebuild_structure(52416, np.concatenate([new, m[~stone]]))
    g = Mesh(s.world)
    # Raccord de la sous-face de la culée au mur de soutènement.
    g.box(6.96, 2.16, 26.99, 2.36, 2.26, 5.98, STONE, bottom=True)
    g.box(7.10, 2.05, 26.85, 2.23, 2.35, 2.85, LIME)
    g.quad(
        (7.04, 1.19, 5.96),
        (26.63, -1.29, 5.96),
        (27.08, 2.26, 5.96),
        (7.17, 2.26, 5.96),
        SHADE,
        uv=((0, 0), (19.75, 0), (19.75, 3.55), (0, 1.07)),
    )
    for u in np.linspace(7.7, 26.45, 8):
        g.box(u - 0.09, 1.93, u + 0.09, 2.2, 2.35, 5.95, STONE)
        g.box(u - 0.15, 1.86, u + 0.15, 2.2, 5.66, 5.93, LIME)
    g.box(7.11, 1.85, 26.88, 2.19, 5.42, 5.54, IRON, bottom=True)
    patch.add(g)


def align(patch, paths):
    # Redresser la seule rive en retrait insuffisant des deux rues étroites.
    # Garder liés les sommets du mur, des toitures et des accessoires.
    for i, layer, detail, size, _, m in nearby(ROOT, (4106, 435, 4168, 983)):
        if layer not in (1, 2) or (layer == 1 and i not in (17188, 17192)):
            continue
        if i in patch.structures:
            m = patch.building(i)
        new = m.copy()
        for key, end, offset in [("chat", 33, 0.83), ("bouvart", 27.86, 0.52)]:
            s = paths[key]
            u, v = np.moveaxis(s.local(m["p"][:, :, ::2]), -1, 0)
            use = (u > 1.55) & (u < end) & (v > -3.1) & (v < 0.35)
            if not use.any():
                continue
            move = offset * np.clip((v[use] + 3.1) / 2.75, 0, 1)
            new["p"][:, :, ::2][use] -= move[:, None] * s.frame.rotation[1]
        if np.array_equal(new, m):
            continue
        if i in patch.structures:
            patch.rebuild_structure(i, new)
        else:
            patch.replace(i, len(m), size, layer, detail, new)


def banks(patch, paths):
    # Reprendre les sommets communs, sans trianguler à nouveau les deux
    # rives dont les raccords au fleuve ont déjà été découpés.
    strips = [paths["monte"], paths["tournelle"]]

    def add(a, b, width, y):
        strips.append(Strip(a, b, (0, -width, dist(a, b), width), y))

    add((4229.1, 480.97), (4256.36, 501.29), 2.22, [(0, 2.96), (19, 3.00), (34, 2.94)])
    add((4256.36, 501.29), (4268.55, 512.54), 2.31, [(0, 2.94), (17, 3.01)])
    add((4293.45, 529.21), (4308.1, 538.92), 2.38, [(0, 2.83), (7, 3.1), (18, 3.11)])
    add((4395.14, 592.11), (4411.33, 601.3), 2.40, [(0, 3.04), (18, 3.12)])
    add(
        (4550.11, 660.46),
        (4600, 676.71),
        2.52,
        [(0, 1.93), (18, 1.82), (37, 1.85), (60, 1.91)],
    )
    add((4619.44, 685.20), (4665.13, 706.76), 2.52, [(0, 1.79), (19, 1.73), (48, 1.68)])
    add((4686.46, 717.06), (4717.88, 733.26), 2.65, [(0, 1.66), (35, 1.76)])
    add((4717.88, 733.26), (4738.48, 741.65), 2.65, [(0, 1.76), (22, 1.71)])
    add((5089.66, 959.47), (5100.79, 968.58), 2.34, [(0, 4.86), (8, 5.08), (14, 5.07)])
    add(
        (5100.79, 968.58),
        (5120.26, 983.84),
        2.43,
        [(0, 5.07), (10, 4.73), (19, 4.18), (25, 4.04)],
    )
    add((5163.92, 1034.57), (5175.74, 1047.81), 2.62, [(0, 3.69), (17, 3.46)])
    add((5185.16, 1056.00), (5203.14, 1073.72), 2.54, [(0, 3.63), (12, 3.4), (25, 3.6)])
    add(
        (5317.14, 1189.42), (5334.8, 1210.33), 2.65, [(0, 3.37), (12, 3.22), (27, 3.48)]
    )
    add(
        (5344.48, 1233.51), (5371.9, 1260.65), 2.61, [(0, 4.59), (19, 4.61), (38, 4.46)]
    )
    add(
        (4199.34, 807.06), (4207.37, 789.90), 2.62, [(0, 10.15), (10, 9.58), (19, 9.11)]
    )
    tiles = []
    locked = set()
    for i, layer, _, size, b, m in nearby(
        ROOT, (4160, 470, 5400, 1280), include_relief=False
    ):
        if layer:
            continue
        x, _, z, X, _, Z = b
        active = [s for s in strips if s.area.distance(sh.box(x, z, X, Z)) < 1.7]
        if not active:
            continue
        size, _, m = patch.terrain(i, size, b, m)
        # Une dalle sèche peut partager des sommets avec un triangle mouillé
        # dans la dalle voisine. Verrouiller les deux occurrences ensemble.
        wet = m["p"][:, :, 1].min(1) <= 0.01
        locked.update(map(tuple, m["p"][wet].reshape(-1, 3)))
        tiles.append((i, size, m, active, wet))
    for i, size, m, active, wet in tiles:
        pts, inv = np.unique(m["p"].reshape(-1, 3), axis=0, return_inverse=True)
        pts = pts.astype(float)
        y = pts[:, 1].copy()
        for s in active:
            u, v = s.local(pts[:, ::2]).T
            _, l, end, r = s.bounds
            dy = s.floor(u) - y
            gain = np.clip(
                1
                - np.hypot(
                    np.maximum(0, np.maximum(-u, u - end)),
                    np.maximum(0, np.maximum(l - v, v - r)),
                )
                / 1.52,
                0,
                1,
            )
            y += gain * dy * np.clip((pts[:, 1] - 0.12) / 1.1, 0, 1)
        fixed = np.array([tuple(p) in locked for p in pts])
        y[fixed] = pts[fixed, 1]
        if np.array_equal(pts[:, 1], y):
            continue
        new = m.copy()
        new["p"][:, :, 1] = y[inv.ravel()].reshape(-1, 3)
        mask = (new["p"][:, :, 1] != m["p"][:, :, 1]).any(1)
        a, b, c = np.moveaxis(new["p"][mask].astype(float), 1, 0)
        n = np.cross(b - a, c - a)
        n[n[:, 1] < 0] *= -1
        new["n"][mask] = np.rint(
            127 * n / np.maximum(np.linalg.norm(n, axis=1)[:, None], 1e-9)
        )[:, None]
        if not np.array_equal(m[wet], new[wet]):
            raise ValueError(f"{i} ligne d’eau modifiée")
        patch.replace(i, len(m), size, 0, 0, new)


def apply(patch):
    paths = survey()
    recut(
        ROOT,
        patch,
        Paving([s for k, s in paths.items() if k not in ("monte", "tournelle")]),
        np.asarray,
        np.asarray,
        "rive5",
        materials=(5, 20, 36, 31, 41),
    )
    banks(patch, paths)
    towpath(patch, paths["monte"])
    align(patch, paths)
    for i, layer, detail, size, _, m in nearby(
        ROOT, (4775, 1519, 4789, 1527), include_relief=False
    ):
        if i != 44470:
            continue
        sel = np.linalg.norm(m[:, [0, 2]] - [4777.5, 1525.5], axis=1) < 0.05
        if sel.sum() != 1:
            raise ValueError("Revoir les arbres Marcellin-Boule")
        patch.replace(i, len(m), size, layer, detail, m[~sel])
        break
    else:
        raise ValueError("Bloc des arbres manquant")
