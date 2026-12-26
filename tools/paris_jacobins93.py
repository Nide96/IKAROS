"""Marché Saint-Honoré. Relever les deux seuils et la nef du passage des Jacobins."""

from hashlib import sha256
from itertools import pairwise
from math import atan2

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_boulevards import Flashing, cut
from paris_guichets_sol import recut
from paris_halles import ROOT, nearby
from paris_halles_mesh import CLOSE, FAR, IRON, STONE, Mesh
from paris_industrial import CLEAR
from paris_seuils_jacobins93 import NORTH, SOUTH

BASE = {
    13863: "7393f22814453607d9caed68ddeb461692b347f76dc664d62b9749ed78d0a995",
    13892: "b96de74e7570fc7f790f8e0696ff951f57ffa5ed7dc52a652c3d81615078efcd",
}
WIDTH = 4.65
A, B = -0.64, 92.33
FRAME = Frame(*SOUTH, atan2(NORTH[1] - SOUTH[1], NORTH[0] - SOUTH[0]))
ALU = (32, (172, 181, 180))
DARK = (32, (65, 84, 89))
MILK = (0, (220, 215, 198))
OFFICE = (19, (68, 103, 116))
DOOR = (19, (63, 105, 101))
LIGHT = (14, (244, 230, 187))


class Concourse:
    # Entrées au niveau de la place, légère montée depuis la rue du Marché.
    frame = FRAME
    walk = sh.box(-4.82, -WIDTH, 97.04, WIDTH)
    extent = walk.buffer(0.92, join_style="mitre")
    edges = sh.union_all(
        [
            walk.boundary,
            extent.boundary,
            *(
                sh.LineString([(-4.82, v), (97.04, v)])
                for v in [-3.34, -3.21, 3.21, 3.34]
            ),
            *(sh.LineString([(u, -WIDTH), (u, WIDTH)]) for u in np.linspace(A, B, 17)),
        ]
    )

    def profile(self, coords, base):
        u, v = coords.astype("f").astype(float).T
        delta = np.maximum.reduce([-u - 4.82, u - 97.04, abs(v) - WIDTH])
        return base + np.clip(1 - delta / 0.92, 0, 1) * (
            np.interp(u, [-4.82, A, B, 97.04], [7.92, 8.02, 8.02, 8.0]) - base
        )

    def label(self, coords, mesh):
        sel = sh.contains_xy(self.walk, *coords.mean(1).T)
        v = np.abs(coords[sel].mean(1)[:, 1])
        mesh["id"][sel] = 36
        mesh["tag"][sel] = 0
        mesh["uv"][sel] = coords[sel]
        mesh["rgb"][sel] = np.where(
            ((v > 3.21) & (v < 3.34))[:, None], (91, 104, 106), (172, 172, 166)
        )[:, None, :]


def glazing(g):
    # La crête IGN atteint 33,3 m, avec deux pans plus bas aux extrémités.
    w = WIDTH
    sections = [
        (A, 32.28),
        (2.62, 32.36),
        (2.62, 33.29),
        (88.99, 33.29),
        (88.99, 32.36),
        (B, 32.28),
    ]
    for (a, y), (b, h) in pairwise(sections):
        for s in (-1, 1):
            v = w * s
            g.quad((a, 0, y), (b, 0, h), (b, v, h - 1.24), (a, v, y - 1.24), CLEAR)
            for k in range(1, 5):
                g.beam(
                    (a, v * k / 4, y - 0.31 * k),
                    (b, v * k / 4, h - 0.31 * k),
                    0.069,
                    ALU,
                    FAR,
                )
            if a == b:
                continue
            g.wall((a, v), (b, v), 27.75, 31.02, OFFICE)
            g.quad(
                (a, v, 31.02), (b, v, 31.02), (b, v, h - 1.24), (a, v, y - 1.24), OFFICE
            )
            for u in np.linspace(a, b, round((b - a) / 1.8) + 1)[:-1]:
                r = y + (h - y) * (u - a) / (b - a)
                g.beam((u, 0, r), (u, v, r - 1.24), 0.076, ALU, FAR, depth=0.141)
        g.beam((a, 0, y), (b, 0, h), 0.15, IRON, FAR)
    for u, s in [(A, -1), (B, 1)]:
        g.wall((u, -w), (u, w), 13.74, 31.04, CLEAR)
        g.tri((u, -w, 31.04), (u, 0, 32.28), (u, w, 31.04), CLEAR)
        g.box(u - 0.29, -w, u + 0.29, w, 13.43, 13.82, DARK, bottom=True)
        for v in np.linspace(-w, w, 7):
            g.beam((u, v, 13.78), (u, v, 32.28 - 1.24 * abs(v) / w), 0.119, ALU, FAR)
        for h in (17.53, 21.0, 24.5, 27.75, 31.04):
            g.beam((u, -w, h), (u, w, h), 0.149, IRON, FAR)
        for side in (-1, 1):
            g.beam((u, 0, 32.28), (u, w * side, 31.04), 0.19, DARK, FAR)
            # Mur rideau sur les deux ailes pleines. Le nu du bâti se
            # décale de moins de cinq centimètres sur la portée.
            x = u + s * 0.108
            v = side * 17.78
            g.wall((x, side * w), (x, v), 7.88, 27.71, OFFICE)
            for z in np.linspace(side * w, v, 10):
                g.beam((x, z, 7.88), (x, z, 27.71), 0.119, ALU, FAR)
            for h in (8.34, 11.42, 13.68, 17.53, 21.0, 24.5, 27.68):
                g.beam((x, side * w, h), (x, v, h), 0.23, DARK, FAR, depth=0.285)
                g.beam(
                    (x + s * 0.143, side * w, h + 0.12),
                    (x + s * 0.143, v, h + 0.12),
                    0.096,
                    ALU,
                    CLOSE,
                )


def atrium(g):
    # Les passerelles sont au-dessus de l'axe, hors des trajectoires basses.
    w = WIDTH
    for side in (-1, 1):
        v = w * side
        g.wall((A, v), (B, v), 7.85, 13.69, DOOR)
        g.wall((A, v), (B, v), 13.69, 27.75, OFFICE)
        for y in (8.21, 11.37, 13.62, 17.51, 20.98, 24.45, 27.75):
            g.beam((A, v, y), (B, v, y), 0.195, DARK, FAR, depth=0.246)
        for j, u in enumerate(np.linspace(A, B, 65)):
            g.beam((u, v, 8), (u, v, 31.05), 0.089, ALU, FAR)
            if j % 4:
                continue
            g.post((u, side * 3.94), 0.21, 7.92, 13.52, MILK, FAR, 12)
            g.post((u, side * 3.94), 0.245, 7.9, 8.23, STONE, CLOSE, 12)
            g.post((u, side * 3.94), 0.225, 13.51, 13.82, IRON, FAR, 12)
            g.beam((u, side * 4.06, 13.75), (u, side * 4.06, 30.85), 0.162, DARK, FAR)
            if j % 8 == 4:
                for k in (-1, 1):
                    q = u + 1.452 * k
                    g.beam((q, v, 8.19), (q, v, 11.32), 0.153, IRON, FAR)
                    g.beam(
                        (q - 0.17 * k, v - side * 0.12, 9.12),
                        (q - 0.17 * k, v - side * 0.12, 9.95),
                        0.066,
                        ALU,
                        CLOSE,
                    )
        for y in (13.58, 20.98, 27.75):
            g.box(
                A,
                min(v, 3.73 * side),
                B,
                max(v, 3.73 * side),
                y - 0.18,
                y + 0.19,
                DARK,
                bottom=True,
            )
            g.beam((A, side * 3.7, y + 0.14), (B, side * 3.7, y + 0.14), 0.15, ALU, FAR)
        for u in np.linspace(A + 2.9, B - 2.9, 16):
            g.box(
                u - 0.42,
                min(v, side * 3.86),
                u + 0.42,
                max(v, side * 3.86),
                13.32,
                13.41,
                LIGHT,
                CLOSE,
                bottom=True,
            )
    for mid in (28.0, 64.0):
        a, b = mid - 1.84, mid + 1.84
        g.box(a, -w, b, w, 13.37, 13.9, DARK, bottom=True)
        g.box(a, -w, b, w, 17.23, 17.49, ALU, bottom=True)
        for u in (a, b):
            g.wall((u, -w), (u, w), 13.9, 17.23, CLEAR)
            for v in np.linspace(-w, w, 8):
                g.beam((u, v, 13.86), (u, v, 17.29), 0.076, ALU, FAR)
            g.beam((u, -w, 14.95), (u, w, 14.95), 0.105, IRON, FAR)
        for side in (-1, 1):
            g.beam((mid, side * 4, 17.5), (mid, side * 4, 24.49), 0.109, ALU, FAR)
        g.box(a, -w, b, w, 24.12, 24.51, DARK, bottom=True)
        for u in (a, b):
            g.wall((u, -w), (u, w), 24.5, 25.63, CLEAR)
            g.beam((u, -w, 25.64), (u, w, 25.64), 0.106, ALU, FAR)


def build(patch):
    lining = Flashing(np.asarray)
    plan = Concourse()
    for i, l, d, size, _, m in nearby(
        ROOT, (3055, -1153, 3105, -1056), include_relief=False
    ):
        if i not in BASE:
            continue
        if l != 1 or sha256(m).hexdigest() != BASE[i]:
            raise ValueError(f"Vérifier le bâti des Jacobins {i}")
        new = cut(m, plan, A - 0.18, B + 0.18, WIDTH + 0.046, None, (lining, 30.98))
        patch.replace(i, len(m), size, l, d, new)
    if not BASE.keys() <= patch.records.keys():
        raise ValueError("Marché Saint-Honoré incomplet")
    recut(ROOT, patch, plan, FRAME.local, FRAME.world, "Jacobins", materials=(5, 36))
    g = Mesh(FRAME.world)
    glazing(g)
    atrium(g)
    patch.add(lining)
    patch.add(g, limit=2500)
