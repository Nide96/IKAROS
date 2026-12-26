"""Cours du Sentier, passage du Ponceau et seuils du Marais. Voir docs/v92/sentier.md."""

import argparse
import re
from collections import defaultdict
from hashlib import sha256
from itertools import pairwise
from math import dist
from pathlib import Path
from types import SimpleNamespace

import numpy as np
import shapely as sh
from paris_boulevards import Flashing
from paris_boulevards_detail import place
from paris_caire import INK, MILK, W, display, skylight
from paris_foy89 import Paving, Strip
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import BRONZE, CLOSE, FAR, IRON, LIME, SHADE, STONE, TRIM, Mesh
from paris_marais90 import paving as marais
from paris_marais90_detail import planted, portal
from paris_montorgueil_marche import _letters
from paris_sentier90 import cut
from paris_seuils_sentier92 import axes

# Last assembled versions, including Caire, Sainte-Foy, Grand-Cerf.
SHA = {
    14107: "f65dff7d353eeb8a9e12365739a53ee715a0d26befd04295b5a1be903ec7711c",
    14162: "dbaaf2201c8b105eb48e6dea6ece8b4b75af09fba3362f2d1098b934f59e50d5",
    14188: "7be5450bfe0dd6a92e65c117b49a7a59a26afae96e48254bbc1bd055c915a77f",
    14211: "2ff7810083f757ea8b1067e4dc83251a0ebbb516414679f369763a120792220e",
    14212: "0c99c9dd01e864bfa682278507ab468d133ffba54e2003ce221c032317b0d250",
    14213: "71e1cd0d63d952f19ab45a8b6d4f63aed377a4dd6401b0e8c5436acdc961992c",
    14214: "a685a4f6390f09ec648dffdeffa6227bae15d62c2188dfd48fa2409b16dfb271",
    14236: "f693c07a7e1b1781af7b699dce4908a77f44cd31ea20a4774f919e9f915e1db5",
    14237: "ee545c8e74f9ec698750b17fe9350556065a06ddbd6bdd478fc276ed54cbbe7d",
    15502: "a2723f5793acc8619cecbf6d8091d5a8d05bda5bdfd94a81d2b733da31bfdb0b",
    15503: "f23f29e3efbf3f2081600292f86987263dd99a6ced6ab710b8869e5c377afdd1",
}

# Name, leg, blocks, facade stations (intercept, slope), half width,
# underside, plaque, open gate end. Station is relative to each leg.
PORCHES = (
    ("Montmartre", 0, (14107,), (20.71, -0.067), (36.54, -0.38), 1.30, 10.16, "", 1),
    (
        "Beaurepaire",
        0,
        (14162,),
        (-0.04, -0.085),
        (8.64, -0.004),
        1.12,
        10.34,
        "CITÉ BEAUREPAIRE",
        0,
    ),
    ("Impasse", 1, (14188,), (-0.064, 0.05), (7.82, 0.001), 0.79, 9.98, "IMPASSE SAINT-DENIS", 1),
    (
        "Trinite",
        0,
        (14188, 14214),
        (0.014, 0.005),
        (8.03, -0.061),
        0.79,
        10.04,
        "PASSAGE DE LA TRINITÉ",
        None,
    ),
    ("Greneta", 1, (15502, 15503), (0.013, 0.024), (12.26, 0.001), 1.10, 10.46, "COUR GRENETA", 1),
    ("Roi", 0, (14213,), (-0.09, 0.046), (13.32, 0.092), 1.27, 10.78, "COUR DU ROI FRANÇOIS", 0),
    ("Lemoine", 0, (14211,), (-1.06, 0.051), (11.62, 0.089), 0.92, 11.14, "PASSAGE LEMOINE", 0),
    ("Lemoine", 2, (14212, 14236), (-0.94, -0.006), (7.72, -0.022), 0.90, 11.53, "", None),
    ("Lemoine", 8, (14236,), (-0.98, -0.018), (13.65, -0.022), 1.06, 11.76, "PASSAGE LEMOINE", 1),
)


class Courts(Paving):
    """Continue both gutters around corners, without crossing diagonal elbows."""

    def __init__(self, strips):
        super().__init__(list(strips.values()))
        bands = []
        for name, points in axes.items():
            n = len(points) - 1
            if n < 2 or name == "Ponceau":
                continue
            start, end = strips[name, 0], strips[name, n - 1]
            path = [start.world([[start.bounds[0], 0]])[0]]
            for i in range(1, n):
                path.append(strips[name, i].world([[0, 0]])[0])
            path.append(end.world([[end.bounds[2], 0]])[0])
            line = sh.LineString(path)
            width = 0.71 if name == "Lemoine" else min(strips[name, i].bounds[3] for i in range(n))

            def outline(d, line=line, width=width):
                return line.buffer(width - d, cap_style="flat", join_style="mitre")

            bands.append(outline(0.14) - outline(0.23))
        self.bands = sh.union_all(bands)
        self.edges = sh.union_all([self.edges, self.bands.boundary])

    def label(self, coords, mesh):
        super().label(coords, mesh)
        mesh["rgb"][sh.contains_xy(self.bands, *coords.mean(1).T)] = (103, 99, 91)


def paving():
    result = {}

    def add(name, levels, widths):
        points = axes[name]
        if name == "Lemoine":
            # Centre the paving between the parallel walls, not against the north corner.
            points = (*points[:5], (4627.91, -1263.49), (4643.44, -1258.01), *points[7:])
        if name == "Ponceau":
            points = (points[0], points[-1])
        for i, ((a, b), (y, h), w) in enumerate(
            zip(pairwise(points), pairwise(levels), widths, strict=True)
        ):
            start = -1.96 if name in ("Lemoine", "Roi") and i == 0 else -0.78
            end = dist(a, b) + 0.81
            mid = [(42, 7.36), (70, 6.91)] if name == "Impasse" and i == 0 else []
            result[name, i] = Strip(
                a,
                b,
                (start, -w, end, w),
                [(start, y), *mid, (end, h)],
                gutters=(-w + 0.15, -w + 0.24, w - 0.24, w - 0.15) if len(points) == 2 else (),
            )

    add("Montmartre", (7.36, 6.69), (1.3,))
    add("Beaurepaire", (6.93, 7.1, 7.5, 7.47, 7.42), (1.12, 1.14, 1.13, 1.13))
    add("Impasse", (8.10, 6.89, 6.68), (1.2, 0.79))
    add("Trinite", (6.73, 7.02, 7.57, 7.86, 8.13, 8.05), (0.79, 0.81, 0.81, 0.81, 0.81))
    add("Greneta", (7.2, 7.11, 6.86), (1.12, 1.10))
    add("Roi", (7.02, 7.34, 7.6, 8.0, 8.07), (1.27, 1.32, 1.12, 1.12))
    add(
        "Lemoine",
        (7.68, 7.91, 8.05, 8.21, 8.18, 8.05, 8.03, 7.95, 7.94, 8.42),
        (0.92, 0.97, 0.90, 1.01, 1.09, 0.92, 0.89, 0.93, 1.06),
    )
    add("Ponceau", (8.34, 8.40), (W,))
    result["Roche", 0] = Strip(
        (4980.3, -352.01),
        (4963.41, -365.57),
        (14.9, -1.52, 21.32, 1.52),
        [(14.9, 9.05), (21.32, 9.01)],
        gutters=(-1.28, -1.15, 1.15, 1.28),
    )
    return result


def cartouche(g, u, k, sign, h):
    p = Mesh(np.asarray)
    for side in (-1, 1):
        v = side * (W + 0.1)
        p.box(-0.16, v - 0.19, 0.17, v + 0.19, -0.25, h + 0.42, STONE)
        p.box(-0.23, v - 0.26, 0.22, v + 0.26, -0.20, 0.42, SHADE)
        p.box(-0.22, v - 0.26, 0.19, v + 0.26, h - 0.67, h - 0.44, LIME, bottom=True)
        for t in (v - 0.09, v + 0.09):
            p.beam((0.175, t, 0.39), (0.175, t, h - 0.66), 0.056, INK, CLOSE)
    p.box(-0.2, -1.67, 0.16, 1.67, h - 0.06, h + 1.12, LIME, bottom=True)
    p.box(-0.16, -1.82, 0.28, 1.82, h + 1.1, h + 1.27, STONE, bottom=True)
    # Radial fanlight, paired volutes and three lines of lettering.
    for a, b in pairwise(np.linspace(0, np.pi, 19)):
        q, r = [(0.11, 1.34 * np.cos(t), h - 0.56 + 0.58 * np.sin(t)) for t in (a, b)]
        p.beam(q, r, 0.085, IRON, FAR)
        p.tri((0.11, 0, h - 0.56), q, r, INK)
        p.beam((0.14, 0, h - 0.56), q, 0.029, BRONZE, CLOSE)
    p.beam((0.12, -1.39, h - 0.56), (0.12, 1.39, h - 0.56), 0.092, IRON, FAR)
    p.box(0.13, -0.78, 0.24, 0.78, h + 0.055, h + 1.06, STONE, bottom=True)
    for word, z in zip(("PASSAGE", "DU", "PONCEAU"), (0.89, 0.56, 0.236)):
        _letters(p, word, 0.255, 0, h + z, 1.42, 0.054, TRIM, INK)
    for side in (-1, 1):
        vs = []
        for t, r in zip(np.linspace(0, 2.4 * np.pi, 20), np.linspace(0.38, 0.063, 20)):
            vs.append((0.223, side * (1.145 - r * np.cos(t)), h + 0.53 + r * np.sin(t)))
        for a, b in pairwise(vs):
            p.beam(a, b, 0.076, STONE, CLOSE)

    def align(pts):
        pts[:, :, :2] *= sign
        pts[:, :, 0] += u + k * pts[:, :, 1]
        pts[:, :, 2] += 12.33 - h

    place(g, p, align)


def ponceau(patch, cuts, s):
    cap = 12.33
    s.top = lambda u, v=0: cap
    roof = ((21.0, 34.0, 17.12), (44.1, 74.9, 19.12))
    doors = ((-0.05, 0.002, -1), (94.24, -0.09, 1))
    lining = Flashing(np.asarray)
    g = Mesh(s.world)
    for i in (14212, 14213, 14236, 14237):
        for a, b, eave in roof:
            cuts[i].append((s, a, b, W + 0.028, None, (lining, eave - 0.15)))
        cuts[i].append((s, -0.5, 94.81, W + 0.025, cap + 0.08))
        cuts[i].append((s, 1.22, 93.05, W + 0.56, 11.86))
    for u, k, sign in doors:
        cartouche(g, u, k, sign, cap - s.floor(u))
    for a, b, eave in roof:
        skylight(g, SimpleNamespace(roof=(a, b), floor=lambda u, eave=eave: eave - 7.03, top=s.top))
    for a, b in ((-0.06, 21), (34, 44.1), (74.9, 94.28)):
        g.quad((a, -W, cap), (a, W, cap), (b, W, cap), (b, -W, cap), LIME)
        for u in np.arange(a + 1.51, b - 1, 2.83):
            g.beam((u, -W, cap - 0.077), (u, W, cap - 0.077), 0.146, INK, FAR)
            g.box(
                u - 0.14, -0.27, u + 0.14, 0.27, cap - 0.22, cap - 0.144, MILK, CLOSE, bottom=True
            )
    centres = np.linspace(3.35, 90.88, 21)
    for side in (-1, 1):
        v = side * W
        x = doors[0][0] + doors[0][1] * v
        for index, u in enumerate(centres):
            g.wall((x, v), (u - 1.92, v), 7.99, cap, STONE)
            display(g, s, u, side, index + (5 if side > 0 else 0))
            x = u + 1.92
        g.wall((x, v), (doors[1][0] + doors[1][1] * v, v), 7.99, cap, STONE)
    patch.add(g, limit=2700)
    return lining


def awnings(patch, strips):
    # The valances and canvas are two separate accessory meshes.
    keys = {
        9460: "d283f84b20fba31f5e3cda4791ac9e4d555b0e41f7509a3682064a968c21f788",
        11623: "f7ebbe059347fdf9376f3df8de29f9777d4aef4960d65ddfcd8b0b09e608ceab",
        9612: "d7e299149d867355f73abe6180b0de3129af54d7b1ff680f1a13822889bca3bd",
        11774: "8be3846b91e2734cfb602cf4839d4be7719b9d339d163ab20a8f49345594e9c8",
        9710: "8d95ea2273888a74f14b5a14eaa8532f1b51cff2490317ebffe37a74f19f2018",
        11872: "6f2f988c8b47c4cf18d763f9d4a45e692b91b44418abe1e3c87c061c31fb5478",
    }
    for i, layer, detail, size, _, m in nearby(
        ROOT, (4008, -1176, 4642, -888), include_relief=False
    ):
        if i not in keys:
            continue
        if layer != 2 or sha256(m).hexdigest() != keys.pop(i):
            raise ValueError(f"Check awning {i}")
        result = m.copy()

        def adjust(key, start, limit, k, result=result):
            pts = result["p"][start : start + 2, :, ::2]
            s = strips[key]
            uv = s.local(pts)
            change = (np.minimum if limit < 0 else np.maximum)(0, limit - uv[:, :, 1])
            uv[:, :, 1] += change
            uv[:, :, 0] += change * k
            pts[:] = s.world(uv)

        if i in (9460, 11623):
            # One false canopy ran across the entire gate of the cité.
            result = np.delete(result, [29, 30], axis=0)
        elif i in (9612, 11774):
            adjust(("Impasse", 1), 18, -1.23, 0.001)
            adjust(("Trinite", 0), 2, -1.29, 0.005)
            adjust(("Greneta", 1), 30, -1.56, 0.001)
        else:
            adjust(("Ponceau", 0), 2, 1.94, -0.09)
        patch.replace(i, len(m), size, layer, detail, result)
    if keys:
        raise ValueError(f"Missing fabric {list(keys)}")


def montmartre(patch, s):
    # Black iron inscription on the light stone lintel at no. 55.
    g = Mesh(s.world)
    p = Mesh(np.asarray)
    p.box(0.13, -1.39, 0.24, 1.39, 10.0, 10.44, LIME, bottom=True)
    _letters(p, "CITÉ MONTMARTRE", 0.253, 0.0, 10.22, 2.65, 0.054, TRIM, INK)

    def align(pts):
        pts[:, :, 0] += 36.54 - 0.38 * pts[:, :, 1]

    place(g, p, align)
    for side in (-1, 1):
        for j in range(3):
            u, v = 35.36 + 0.323 * j, side * 1.17
            r = ((u, v, 7.77), (u + 0.16, v, 7.35), (u, v, 6.99), (u - 0.16, v, 7.35))
            for a, b in pairwise((*r, r[0])):
                g.beam(a, b, 0.025, IRON, CLOSE)
    patch.add(g)


def details(patch, strips):
    montmartre(patch, strips["Montmartre", 0])
    s = strips["Trinite", 0]
    g = Mesh(s.world)
    p = Mesh(np.asarray)
    p.box(0.22, 0.764, 0.26, 1.216, 7.76, 8.69, BRONZE, bottom=True)
    for i, word in enumerate(("HÔPITAL", "DE LA", "TRINITÉ")):
        _letters(p, word, 0.271, 0.99, 8.46 - 0.21 * i, 0.40, 0.022, TRIM, MILK)

    def reverse(pts):
        pts[:, :, :2] *= -1

    place(g, p, reverse)
    patch.add(g)
    # A few pots against the wall, leaving the central line open.
    for name, locations in (
        ("Montmartre", (5.4, 6.03, 12.6)),
        ("Impasse", (7.2, 7.93, 22.4, 52.7, 66.1, 66.75)),
    ):
        s = strips[name, 0]
        g = Mesh(s.world)
        for j, u in enumerate(locations):
            planted(g, u, 0.898 if j % 3 != 2 else -0.898, s.floor(u), 0.57 + 0.14 * (j % 3))
        patch.add(g)
    s = marais()["Maure", 2]
    g = Mesh(s.world)
    for v in (-0.98, 0.98):
        for t in (0, 0.34):
            g.beam((0.02, v, 7.42 + t), (5.07, v, 9.82 + t), 0.053, BRONZE, CLOSE, ends=True)
        for u in np.linspace(0.08, 5.0, 6):
            g.post((u, v), 0.036, s.floor(u) - 0.09, 7.76 + (u - 0.02) * 2.4 / 5.05, IRON, CLOSE)
    patch.add(g)
    g = Mesh(strips["Roche", 0].world)
    for v in np.arange(-1.28, 1.30, 0.64):
        corners = (
            (20.31, v, 11.36),
            (20.31, v + 0.29, 11.61),
            (20.31, v, 11.86),
            (20.31, v - 0.29, 11.61),
        )
        for a, b in pairwise((*corners, corners[0])):
            g.beam(a, b, 0.071, BRONZE, CLOSE)
    patch.add(g)


def build(out):
    order = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, order[: order.index("follereau.ikh") + 1])
    if patch.base != 53887:
        raise ValueError("Check preceding overlay order")
    strips = paving()
    cuts = defaultdict(list)
    for n, i, ids, a, b, w, cap, title, gate in PORCHES:
        s = strips[n, i]
        for block in ids:
            cuts[block].append((s, a[0] - 0.78, b[0] + 0.78, w + 0.013, cap))
        patch.add(portal(s, s, n, i, a, b, w, cap, title, gate))
    lining = ponceau(patch, cuts, strips["Ponceau", 0])
    for i, layer, detail, size, _, mesh in nearby(
        ROOT, (3978, -1290, 4685, -888), include_relief=False
    ):
        if i not in cuts:
            continue
        result = patch.building(i) if i in patch.structures else mesh
        if layer != 1 or sha256(result).hexdigest() != SHA[i]:
            raise ValueError(f"Check source facade {i}")
        for c in cuts.pop(i):
            result = cut(result, *c)
        if i in patch.structures:
            patch.rebuild_structure(i, result)
        else:
            patch.replace(i, len(mesh), size, layer, detail, result)
    if cuts:
        raise ValueError(f"Missing facades {list(cuts)}")
    patch.add(lining)
    awnings(patch, strips)
    recut(
        ROOT,
        patch,
        Courts(strips),
        np.asarray,
        np.asarray,
        "Sentier",
        materials=(5, 20, 36),
    )
    print("Replaced", sorted(i for i in patch.records if i < patch.base))
    details(patch, strips)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
