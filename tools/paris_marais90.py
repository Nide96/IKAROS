"""Porches et escaliers du IIIe. Relevés OSM et IGN dans docs/v90/marais.md."""

import argparse
import hashlib
from math import dist
from pathlib import Path
import re
import numpy as np
from paris_foy89 import Strip, Paving
from paris_boulevards import cut
from paris_guichets_sol import recut
from paris_halles import Overlay, ROOT, nearby

FACADES = {
    14216: "48f80110dca72e8e8e120dfbe0e03b90744ad97fd8543d60ddc8c09aaf837b2e",
    14240: "51cb013d58242043898b669601fb0c6788025cd401af192ca468c1d6a4a1278c",
    14305: "3abb7b1ed59bad76a671a7b49c01aa59b5822511d0bdd0f2b43049372bb2403e",
    14416: "020beb26e56391411556646677bb89893a8a11827d4142170a2e2c5fc4eb7211",
    14441: "a44ec7c02019a325a2f5cafb4755e1a15ab92bbc07f1bb815c6767ec3b9edee4",
    14442: "da939eeccca54dfaf7e965eb4ecdfb2b1e0d872b92a4890fc0c25e588336ab79",
    15539: "a257cdd4a40e9d314c9be9e1f5d54fc99a7e6fe30028b7e0f88cc9c8cabc30f4",
    15541: "0ee7b73b11acc34ec1a9a4de0a6c075e2ec5a9a0800278bfbd1db13e6083484b",
    15578: "afb7398f9e90dd8f6dc4b897280a53a38347fec2c65542f8078ec56463ae714e",
    15580: "e810b5099e0b6bedf6b97103d2ad2671d961b5ada2fe3887d3b003c1098c9d28",
    15660: "d90618d83fb0d31e0db663fdc0e199ce88eee1dd5fa62947d6a0cb39b6b1659a",
}

axes = {
    "Ancre": (
        (4568.45, -809.73),
        (4573.32, -803.78),
        (4583.87, -802.77),
        (4588.62, -803.4),
        (4613.32, -796.41),
        (4621.46, -793.6),
        (4633.12, -789.55),
    ),
    "Hesse": ((5556.44, -185.62), (5556.43, -195.23)),
    "Veneur": ((5581.06, -201.31), (5592.03, -201.15)),
    "Veneur2": ((5633.22, -206.64), (5640.98, -208.34)),
    "Moliere": ((4504.58, -579.26), (4513.11, -575.81), (4546.37, -562.37), (4550.8, -560.58)),
    "Meslay": ((5093.99, -1228.52), (5092.33, -1221.97), (5087.71, -1205.86), (5084.31, -1196.07)),
    "Gravilliers": (
        (4907.31, -672.23),
        (4911.86, -680.92),
        (4920.67, -698.0),
        (4921.08, -698.77),
        (4926.84, -709.45),
        (4933.15, -721.47),
    ),
    "Menetriers": (
        (4610.36, -496.52),
        (4615.52, -494.78),
        (4629.71, -489.98),
        (4653.22, -482.0),
        (4666.83, -477.44),
        (4671.89, -475.73),
    ),
    "Brantome": ((4599.37, -496.09), (4594.93, -482.97)),
    "Clairvaux": ((4603.81, -569.31), (4615.87, -565.25)),
    "Maure": (
        (4620.72, -527.36),
        (4625.74, -525.71),
        (4626.15, -526.96),
        (4627.76, -531.85),
        (4630.11, -538.56),
        (4632.39, -537.82),
        (4633.26, -540.63),
        (4645.83, -536.37),
    ),
    "RueBrantome": (
        (4610.36, -496.52),
        (4620.72, -527.36),
        (4629.53, -560.65),
        (4631.88, -569.06),
        (4638.79, -589.56),
    ),
    "Beltrame": ((5649.67, -34.41), (5652.21, -44.6)),
    "Pont": ((5057.75, -1192.99), (5056.5, -1188.51), (5051.88, -1170.66)),
    "Grenier": ((4709.27, -611.87), (4703.68, -619.62), (4699.21, -625.82)),
    "Roche": ((4980.3, -352.01), (4963.41, -365.57)),
}
# Nom, rang du premier nœud, bloc, deux fronts u(v)=u0+k*v,
# demi-largeur utile, intrados, libellé et vantaux ouverts (0, 1 ou aucun).
porches = [
    ("Ancre", 0, 15539, (-0.09, -0.40), (7.7, 0), 0.94, 11.02, "PASSAGE DE L’ANCRE", 0),
    ("Ancre", 1, 15539, (0, 0), (10.64, -0.10), 0.94, 11.02, "", None),
    ("Ancre", 5, 15578, (-0.33, 0.025), (12.28, 0.004), 0.96, 10.43, "PASSAGE DE L’ANCRE", 1),
    ("Hesse", 0, 14416, (0.05, -0.027), (9.79, -0.028), 1.25, 11.76, "RUE DE HESSE", 0),
    ("Veneur", 0, 14416, (-0.04, -0.022), (10.96, -0.015), 1.49, 11.82, "RUE DU GRAND VENEUR", 0),
    ("Veneur2", 0, 14441, (-0.06, 0), (8.04, 0.016), 1.33, 12.12, "RUE DU GRAND VENEUR", 1),
    ("Moliere", 0, 15541, (-0.98, 0.036), (8.26, 0.049), 1.22, 11.31, "PASSAGE MOLIÈRE", 0),
    ("Moliere", 2, 15541, (-0.92, 0.028), (3.84, 0.024), 1.24, 11.35, "PASSAGE MOLIÈRE", 1),
    ("Meslay", 0, 14305, (0.15, 0.013), (6.98, 0.020), 1.46, 18.96, "PASSAGE MESLAY", 0),
    ("Meslay", 2, 14305, (0.20, 0.035), (10.73, 0.041), 1.51, 18.53, "PASSAGE MESLAY", 1),
    (
        "Gravilliers",
        0,
        15660,
        (0.06, 0.041),
        (9.69, 0.088),
        1.46,
        12.03,
        "PASSAGE DES GRAVILLIERS",
        0,
    ),
    (
        "Gravilliers",
        4,
        15660,
        (-0.04, 0.028),
        (13.60, 0.029),
        1.49,
        11.62,
        "PASSAGE DES GRAVILLIERS",
        1,
    ),
    (
        "Menetriers",
        1,
        14240,
        (0.99, -0.013),
        (15.96, -0.006),
        1.26,
        12.48,
        "PASSAGE DES MÉNÉTRIERS",
        None,
    ),
    (
        "Menetriers",
        3,
        14240,
        (0.81, -0.03),
        (15.32, -0.022),
        1.48,
        12.58,
        "PASSAGE DES MÉNÉTRIERS",
        None,
    ),
    ("Brantome", 0, 14216, (-0.42, -0.012), (13.50, -0.010), 1.53, 12.73, "PASSAGE BRANTÔME", None),
    (
        "Clairvaux",
        0,
        (15541, 15580),
        (0.94, -0.014),
        (13.76, -0.008),
        2.51,
        10.54,
        "RUE BERNARD DE CLAIRVAUX",
        None,
    ),
    ("RueBrantome", 3, 15580, (0.23, -0.015), (22.03, -0.013), 2.7, 10.16, "RUE BRANTÔME", None),
    (
        "Beltrame",
        0,
        14442,
        (-0.2, -0.012),
        (10.64, -0.013),
        1.59,
        11.48,
        "ALLÉE ARNAUD BELTRAME",
        None,
    ),
]


def paving():
    strips = {}

    def add(n, i, j, y, Y, w, before=1.0, after=1.0, flight=None, mid=(), gutters=True):
        a, b = axes[n][i], axes[n][j]
        low, high = -before, dist(a, b) + after
        strips[n, i] = Strip(
            a,
            b,
            (low, -w, high, w),
            [(low, y), *mid, (high, Y)],
            flight,
            (-w + 0.18, -w + 0.28, w - 0.28, w - 0.18) if gutters else (),
        )

    add("Ancre", 0, 1, 7.99, 8.0, 1.02)
    add("Ancre", 1, 2, 8.0, 7.83, 1.02)
    add("Ancre", 2, 3, 7.83, 7.74, 1.02)
    add("Ancre", 3, 4, 7.74, 7.43, 1.12)
    add("Ancre", 4, 5, 7.43, 7.28, 1.01)
    add("Ancre", 5, 6, 7.28, 7.07, 1.04)
    add("Hesse", 0, 1, 7.83, 8.04, 1.36)
    add("Veneur", 0, 1, 8.13, 7.94, 1.64)
    add("Veneur2", 0, 1, 8.48, 8.58, 1.46)
    add("Moliere", 0, 3, 8.16, 7.89, 1.36, 1.75, mid=((10, 8.22), (35, 8.17)))
    add("Meslay", 0, 1, 15.06, 15.21, 1.59)
    add("Meslay", 1, 2, 15.21, 14.85, 1.59)
    add("Meslay", 2, 3, 14.85, 14.86, 1.62, after=1.55)
    add(
        "Gravilliers",
        0,
        5,
        8.6,
        8.16,
        1.6,
        flight=(29.01, 0.285, 3, -0.155),
        mid=((28.9, 8.66), (30, 8.66), (42, 8.48)),
    )
    add("Menetriers", 1, 2, 8.86, 8.95, 1.33, after=1.65)
    add("Menetriers", 3, 4, 9.09, 8.78, 1.63, after=1.58)
    add("Brantome", 0, 1, 8.92, 8.82, 1.65)
    add("Clairvaux", 0, 1, 6.6, 6.15, 2.7, after=1.76)
    add("RueBrantome", 3, 4, 5.79, 6, 2.89)
    add("Beltrame", 0, 1, 7.35, 7.37, 1.75)
    # L'axe de la rue au sud de l'escalier longe un décrochement de façade.
    add("Maure", 0, 1, 6.65, 6.79, 1.03, before=0.58, after=1.25, gutters=False)
    add(
        "Maure",
        2,
        4,
        6.79,
        6.79,
        1.36,
        before=2.24,
        after=0.79,
        flight=(0.08, 0.32, 16, 0.15),
        gutters=False,
    )
    add("Maure", 4, 5, 9.19, 9.19, 0.8, before=0.88, after=0.65, gutters=False)
    add("Maure", 5, 6, 9.19, 9.19, 0.86, before=0.63, after=0.78, gutters=False)
    add("Maure", 6, 7, 9.19, 9.03, 0.96, mid=((7, 9.25),), gutters=False)
    add(
        "Pont",
        1,
        2,
        15.24,
        15.32,
        2.48,
        4.52,
        1.55,
        flight=(0.26, 0.389, 44, -0.165),
        gutters=False,
    )
    return strips


def build(out):
    from paris_marais90_detail import portal, finish

    order = re.findall(
        r'"([a-z]+\.ikh)"',
        Path("src/metro.hpp").read_text().split("districtFiles{")[1].split("};")[0],
    )
    patch = Overlay(ROOT, order[: order.index("templecour.ikh") + 1])
    if patch.base != 53672:
        raise ValueError("Check preceding overlay order")
    strips = paving()
    cuts = {}
    for n, i, ids, a, b, w, cap, title, gate in porches:
        u, v = axes[n][i : i + 2]
        f = Strip(u, v, (0, -w, dist(u, v), w), [(0, 0)])
        for block in (ids if isinstance(ids, tuple) else (ids,)):
            cuts.setdefault(block, []).append((f, a[0] - 0.62, b[0] + 0.62, w + 0.012, cap))
        s = strips.get((n, i), strips.get((n, 0)))
        patch.add(portal(f, s, n, i, a, b, w, cap, title, gate))
    # Petits ressauts du cadastre à l'angle du Maure. Le nuage IGN
    # indique des retours au niveau de la rue et de la sortie haute.
    cuts[15580].extend(
        [
            (strips["Maure", 0], 0.95, 4.0, 1.08, 9.98),
            (strips["Maure", 0], -0.15, 0.89, 3.35, 10.48, None, 5.63),
            (strips["Maure", 5], 0.53, 2.72, 0.87, 12.15),
        ]
    )
    for i, layer, _, size, _, mesh in nearby(ROOT, (4490, -1240, 5658, -29), include_relief=False):
        if i not in cuts:
            continue
        result = patch.building(i) if i in patch.structures else mesh
        if layer != 1 or hashlib.sha256(result).hexdigest() != FACADES[i]:
            raise ValueError(f"Check source facade {i}")
        for c in cuts.pop(i):
            result = cut(result, *c)
        if i in patch.structures:
            patch.rebuild_structure(i, result)
        else:
            patch.replace(i, len(mesh), size, 1, 0, result)
    if cuts:
        raise ValueError(f"Missing facades {list(cuts)}")
    for names in (
        ("Ancre", "Moliere", "Brantome", "Clairvaux", "Menetriers", "RueBrantome", "Maure"),
        ("Meslay", "Pont"),
        ("Gravilliers",),
        ("Hesse", "Veneur", "Veneur2", "Beltrame"),
    ):
        recut(
            ROOT,
            patch,
            Paving([s for (n, _), s in strips.items() if n in names]),
            np.asarray,
            np.asarray,
            names[0],
            materials=(5, 36, 20),
        )
    print("Replaced", sorted(i for i in patch.records if i < patch.base))
    finish(patch, strips)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    build(cli.parse_args().out)
