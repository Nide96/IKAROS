"""Insert the measured reliefs in the IKP2 Arc frame, in metres.

The four registration panels per tier run left/right, Champs/Grande-Armee.
Survey data are generated offline by paris_arc_survey.py. The installed game
uses only the IKA1 contact mesh and its 13 IKF material layers.
"""

from pathlib import Path

import numpy as np


def patch(g, archive, vertex, reach, height, rect, layer, v_range=(0.0, 1.0)):
    x0, x1, y0, y1 = rect
    ny, nx = height.shape
    u, v = np.meshgrid(np.linspace(0, 1, nx), np.linspace(0, 1, ny))
    x = x0 + (x1 - x0) * u
    y = y1 - (y1 - y0) * v
    # Embed the boundary ring in the original substrate.
    z = height + 11.10
    dy, dx = np.gradient(z, (y0 - y1) / (ny - 1), (x1 - x0) / (nx - 1))
    normal = np.stack([-dx, -dy, np.ones_like(z)], axis=-1) @ g.basis
    grid = np.zeros(z.shape, dtype=vertex)
    grid["p"] = np.stack([x, y, z], axis=-1) @ g.basis + g.origin
    grid["n"] = np.rint(
        normal * (127.0 / np.linalg.norm(normal, axis=-1, keepdims=True))
    )
    grid["id"] = 33
    grid["tag"] = layer
    grid["rgb"] = (218, 205, 186)
    grid["uv"] = np.stack([u, v_range[0] + v * (v_range[1] - v_range[0])], axis=-1)
    j, i = np.nonzero(
        np.maximum.reduce(
            [height[:-1, :-1], height[:-1, 1:], height[1:, :-1], height[1:, 1:]]
        )
        > 0.0
    )
    q = np.stack(
        [grid[j, i], grid[j + 1, i], grid[j + 1, i + 1], grid[j, i + 1]], axis=1
    )
    archive.setdefault(reach, []).append(q[:, [[0, 1, 2], [0, 2, 3]]].reshape(-1, 3))


def reliefs(g, archive, vertex, reach, back, stats):
    with np.load(
        Path(__file__).with_name("paris_arc.npz"), allow_pickle=False
    ) as fields:
        for i, side in enumerate((-1, 1)):
            k = i + 2 * back

            def heights(tier, k=k):
                h = fields[f"field{k + 4 * tier}"].astype(float) * 0.001
                if not -0.041 <= h.min() <= 0 or not 0.1 < h.max() < 2.6:
                    raise ValueError(f"Arc de triomphe, invalid relief {k}/{tier}")
                return h

            x = 15.3 * side
            patch(
                g, archive, vertex, reach, heights(0), (x - 6, x + 6, 37.65, 51.65), k
            )
            # Moulded pedestals meet the sculpted groups below their feet.
            for y, width, h, depth in [
                (37.65, 8.52, 0.23, 1.96),
                (37.86, 8.04, 0.24, 1.78),
                (38.08, 7.88, 0.28, 1.73),
                (38.29, 8.10, 0.17, 1.81),
                (38.45, 7.46, 0.21, 1.62),
                (38.63, 7.25, 0.25, 1.56),
            ]:
                g.box(
                    (x, y, 11.06 + depth * 0.5),
                    (width, h, depth),
                    (21, (197, 185, 163)),
                )
            if back:
                g.box((x, 38.94, 11.8), (7.22, 0.58, 1.53), (21, (207, 193, 166)))
                g.box((x, 39.27, 11.83), (7.44, 0.15, 1.58), (21, (210, 194, 163)))
            stats["pier_groups"] += 1
            # The existing arch has a wider archivolt than the real one.
            # Fit the spandrels between the crown and outer mouldings.
            x = 6.98 * side
            patch(
                g,
                archive,
                vertex,
                reach,
                heights(1),
                (x - 3.98, x + 3.98, 56.1, 64.83),
                4 + k,
            )
            stats["fames"] += 1
            x = 16.48 * side
            patch(
                g,
                archive,
                vertex,
                reach,
                heights(2),
                (x - 5.06, x + 5.06, 56.1, 62.22),
                8 + back,
                (0.5 * i + 0.002, 0.5 * (i + 1) - 0.002),
            )
            stats["battle_panels"] += 1
        h = fields[f"frieze{int(back)}"].astype(float) * 0.001
        top, outer = fields["cornices"][int(back)].astype(float) * 0.001
    if h.shape != (23, 513) or not (70.1 < top < 70.7 and 13 < outer < 14):
        raise ValueError("Invalid crown control points")
    # Use one continuous depth map. Each of the four UV strips retains
    # its two boundary vertices. The old 65.8 m string course is just below.
    for i in range(4):
        x = -21.9 + i * 10.95
        patch(
            g,
            archive,
            vertex,
            reach,
            h[:, i * 128 : i * 128 + 129],
            (x, x + 10.95, 65.94, 67.85),
            10 + back,
            (i * 0.25 + 0.003, (i + 1) * 0.25 - 0.003),
        )
    stats["friezes"] += 1
    # The upper lip follows the IGN returns. Profiles and bracket spacing
    # are inferred from the rectified photographs, including the underside.
    limestone = (21, (216, 203, 181))
    shade = (21, (197, 183, 162))

    def ledge(bottom, cap, edge, width, finish=limestone):
        g.box(
            (0, (bottom + cap) * 0.5, (11.04 + edge) * 0.5),
            (width, cap - bottom, edge - 11.04),
            finish,
            reach,
        )

    ledge(65.54, 65.97, 11.59, 44.52)
    ledge(65.41, 65.58, 11.37, 44.38, shade)
    ledge(67.82, 68.00, 11.64, 44.54)
    ledge(67.98, 68.17, 11.71, 44.72, shade)
    ledge(68.14, 68.39, 11.83, 44.88)
    ledge(68.37, top - 0.64, 11.52, 44.5, shade)
    ledge(top - 0.70, top - 0.47, outer - 0.27, 45.46)
    ledge(top - 0.50, top - 0.28, outer - 0.13, 45.74, shade)
    ledge(top - 0.31, top, outer, 45.94)
    # Ends of the modillions have projecting caps, below the long overhang.
    for x in np.linspace(-21.75, 21.75, 39):
        edge = outer - 0.53
        g.box(
            (x, top - 1.10, (11.43 + edge) * 0.5),
            (0.48, 0.85, edge - 11.43),
            limestone,
            reach,
        )
        g.box(
            (x, top - 0.82, (11.46 + edge + 0.15) * 0.5),
            (0.63, 0.24, edge + 0.15 - 11.46),
            shade,
            reach,
        )
        g.box((x, top - 1.58, 11.86), (0.43, 0.42, 0.86), limestone, reach)
        stats["modillions"] += 1
    g.emit(archive)
