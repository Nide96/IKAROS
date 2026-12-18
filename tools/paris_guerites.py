"""Gabriel pavilions from IGN BD TOPO footprints, with original seated figures.

Apur, Plan de la statuaire, p. 70 (Ville de Paris, April 2024) gives an
overall height of 8.8 m. The subdivision and carved details are approximate.
"""

import numpy as np

# Centroids and inward-facing axes, in game metres. Two groups share an axis.
SITES = {
    "BATIMENT0000000245198907": (2259.967, -1057.687, 0.587, 0.810),
    "BATIMENT0000000245198915": (2290.498, -1079.784, 0.587, 0.810),
    "BATIMENT0000000245198941": (2412.106, -1019.793, -0.9995, 0.032),
    "BATIMENT0000000245198947": (2413.298, -982.198, -0.9995, 0.032),
    "BATIMENT0000000245160040": (2183.413, -863.192, 0.9995, -0.032),
    "BATIMENT0000000245160042": (2305.338, -803.001, -0.587, -0.810),
    "BATIMENT0000000245160043": (2335.834, -825.223, -0.587, -0.810),
    "BATIMENT0000000245160044": (2182.501, -900.859, 0.9995, -0.032),
}


def pavilion(props, c, base, boxes, mesh):
    spec = SITES.get(props["cleabs"])
    if (
        spec is None
        or props["nature"] != "Monument"
        or np.linalg.norm(c - spec[:2]) > 1
    ):
        return None
    dx, dz = spec[2:]
    frame = np.array([[dz, 0, -dx], [0, 1, 0], [dx, 0, dz]])
    origin = np.array([c[0], base, c[1]])
    stone, trim, shade = [200, 190, 169], [225, 214, 193], [160, 150, 135]
    blocks, carved = [], []

    def box(x, h, z, w, d, b, color=stone):
        blocks.append(([x, h, z], [w, d, b], color, 21, [dx, dz]))

    # A rusticated single storey, projecting mouldings, corner piers, attic.
    for low, high, width, tint in [
        (-1.6, 0.33, 4.90, shade),
        (0.33, 0.56, 4.79, trim),
        (0.56, 0.91, 4.56, stone),
        (0.91, 1.04, 4.69, trim),
        (1.04, 4.05, 4.30, stone),
        (4.05, 4.24, 4.59, trim),
        (4.24, 4.48, 4.47, shade),
        (4.48, 4.66, 4.72, stone),
        (4.66, 4.85, 4.96, trim),
        (4.85, 5.13, 4.52, stone),
        (5.13, 5.25, 4.65, trim),
        (5.25, 5.43, 3.04, shade),
        (5.43, 5.56, 3.15, trim),
    ]:
        box(0, (low + high) * 0.5, 0, width, high - low, width, tint)
    for x in (-1.92, 1.92):
        for z in (-1.92, 1.92):
            box(x, 2.545, z, 0.63, 3.01, 0.63, trim)

    # A turned relief made of elliptical sections. Each ring specifies
    # height, offset along the statue's gaze, then the two radii.
    def relief(x, rings, color=trim, steps=12):
        h, z, a, b = np.asarray(rings).T[:, :, None]
        angle = np.arange(steps) * (2 * np.pi / steps)
        u = a * np.cos(angle)
        p = np.stack([x + u, h + u * 0, z + b * np.sin(angle)], axis=2)
        q = np.roll(p, -1, axis=1)
        faces = np.stack([p[:-1], p[1:], q[1:], q[:-1]], axis=2)
        carved.append(mesh(faces[:, :, [0, 1, 2, 0, 2, 3]] @ frame + origin, 21, color))

    def oval(x, y, z, a, b, d, tint):
        t = np.linspace(-np.pi / 2, np.pi / 2, 7)
        relief(
            x,
            np.stack([y + b * np.sin(t), z + t * 0, a * np.cos(t), d * np.cos(t)], 1),
            tint,
        )

    # Round framed medallions on the principal elevations.
    for sign in (-1, 1):
        oval(0, 2.60, sign * 2.15, 1.23, 1.26, 0.15, trim)
        oval(0, 2.60, sign * 2.25, 1.04, 1.07, 0.10, shade)
        oval(sign * 2.15, 2.60, 0, 0.15, 1.26, 1.23, trim)
        oval(sign * 2.25, 2.60, 0, 0.10, 1.07, 1.04, shade)

    # Stone seat and draped lap. The forward knee projects past the torso.
    box(0, 6.17, -0.41, 1.30, 1.22, 1.12, stone)
    relief(
        0,
        [
            (5.53, 0.61, 0.92, 0.75),
            (5.73, 0.65, 0.82, 0.65),
            (6.50, 0.49, 0.69, 0.65),
            (6.75, 0.28, 0.76, 0.93),
            (6.97, 0.13, 0.69, 0.98),
            (7.13, -0.30, 0.49, 0.49),
            (7.52, -0.30, 0.58, 0.40),
            (7.77, -0.32, 0.62, 0.34),
            (7.92, -0.32, 0.21, 0.23),
            (8.10, -0.31, 0.20, 0.20),
        ],
    )
    for s in (-1, 1):
        oval(0.33 * s, 5.69, 1.13, 0.23, 0.17, 0.34, stone)
        oval(0.34 * s, 6.75, 0.76, 0.35, 0.29, 0.43, trim)
        oval(0.57 * s, 7.43, -0.25, 0.21, 0.48, 0.25, stone)
        oval(0.57 * s, 7.05, 0.10, 0.19, 0.19, 0.49, trim)
        oval(0.47 * s, 7.02, 0.52, 0.15, 0.13, 0.23, stone)
    oval(0, 8.27, -0.32, 0.32, 0.40, 0.34, trim)
    oval(0, 8.33, -0.60, 0.32, 0.34, 0.25, stone)
    oval(0, 8.27, 0.00, 0.075, 0.09, 0.08, trim)
    relief(
        0,
        [
            (8.49, -0.32, 0.34, 0.35),
            (8.61, -0.32, 0.36, 0.37),
            (8.72, -0.32, 0.36, 0.36),
            (8.80, -0.32, 0, 0),
        ],
        stone,
    )
    centers, sizes, colors, kinds, headings = zip(*blocks)
    return np.concatenate(
        [
            boxes(np.asarray(centers) @ frame + origin, sizes, colors, kinds, headings),
            *carved,
        ]
    )
