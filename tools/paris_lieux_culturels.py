"""Street landmarks measured against the packed Paris walls.

OSM node, wall anchor XZ, outward normal, interpreted frontage width.
The surveying ray is perpendicular to the corresponding public way. Directions
and wall setbacks are measured on the consecutive IKAROS building triangles.
"""

import numpy as np
from paris_halles import ROOT, nearby
from paris_halles_mesh import SHADE, Mesh
from paris_hallespie import Ground
from paris_librairies import librairie
from paris_theatres import theatre

SITES = {
    "egypte": (5285754314, (4217.31085, -1168.24592), (0.99406846, 0.10875616), 5.10),
    # Slide 1.35 m along the same wall to preserve the canopy next door.
    "ici": (6016286369, (3972.62118, -1562.76557), (0.26210447, -0.96503951), 9.2),
    "shakespeare": (251373380, (4193.51948, 507.00366), (0.35734543, -0.93397229), 6.2),
    "delamain": (3195384060, (3390.26334, -649.67795), (0.37620906, -0.92653480), 7.75),
    "max": (1428007260, (4040.28002, -1581.69677), (-0.24749328, 0.96888961), 4.46),
    "nouveautes": (
        1427128372,
        (4044.79095, -1580.54450),
        (-0.24749328, 0.96888961),
        4.51,
    ),
    "varietes": (
        1427702658,
        (3845.58708, -1594.95319),
        (0.25186849, -0.96776147),
        11.4,
    ),
}


def replace_blind(patch):
    # The original red canopy and its valance sit in separate accessory
    # blocks. Retain the surrounding mesh and both original drawing ranges.
    removed = 0
    for i, layer, detail, size, _, mesh in nearby(ROOT, (3387, -652, 3394, -646)):
        if i not in (9250, 11414) or layer != 2:
            continue
        p = mesh["p"]
        mask = (
            (mesh["id"] == 28).all(1)
            & (mesh["rgb"] == [176, 60, 45]).all((1, 2))
            & (p > [3383.95, 9.58, -653.26]).all((1, 2))
            & (p < [3393.21, 10.34, -648.64]).all((1, 2))
        )
        if mask.sum() != 2:
            raise ValueError("Check original Delamain awning")
        patch.replace(i, len(mesh), size, layer, detail, mesh[~mask])
        removed += 2
    if removed != 4:
        raise ValueError("Missing original Delamain accessory")


def landmarks(patch):
    replace_blind(patch)
    for name, (_, xy, axis, width) in SITES.items():
        add_front(patch, name, xy, axis, width)


def add_front(patch, name, xy, axis, width):
    x, z = xy
    surface = Ground(
        [
            patch.terrain(i, size, b, m)[-1]
            for i, layer, _, size, b, m in nearby(
                ROOT, (x - 10, z - 10, x + 10, z + 10), include_relief=False
            )
            if layer == 0
        ]
    )
    basis = np.array([axis, (-axis[1], axis[0])])
    # Only the bottom course follows the kerb. Keep the lintel, window
    # shelves and book spines level even on the slope of the boulevard.
    height = surface(*(np.array(xy) + 0.33 * basis[0]))
    g = Mesh(lambda p: xy + p @ basis)
    if name in ("max", "nouveautes", "varietes"):
        theatre(g, name, width)
    else:
        librairie(g, name, width)
    if name == "varietes":
        # Small offsets at the joins between the two surveyed wall planes.
        g.box(-0.074, -width / 2, 0.014, width / 2, 0.02, 11.02, SHADE)

    def level(u, v, h):
        y = height + h
        if h < 0.62:
            paving = surface(*(xy + np.array([u, v]) @ basis))
            y += (paving - height - 0.018) * (1 - h / 0.62)
        return u, v, y

    for key, batch in g.batches.items():
        g.batches[key] = [([level(*pt) for pt in pts], *tail) for pts, *tail in batch]
    patch.add(g)
