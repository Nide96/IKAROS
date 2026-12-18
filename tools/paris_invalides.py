"""Saint-Louis des Invalides, north of the Dôme in the Paris metric frame.

Fit BD TOPO BATIMENT0000000253244905 to the IGN height raster. The
cadastre overlaps the Dôme at its apse, which previously suppressed the
entire nave. The repetitive bays are an exterior approximation.
"""

import numpy as np


def nave(mesh, boxes, lod):
    stone = [203, 191, 170]
    trim = [228, 216, 193]
    slate = [82, 91, 105]
    glass = [61, 68, 73]
    origin = np.array([1665.48, 0, 113.0])
    axis = np.array([-0.085, np.sqrt(1 - 0.085**2)])
    parts = []
    walls = []

    def point(u, h, v):
        return origin + [axis[1] * u + axis[0] * v, h, axis[1] * v - axis[0] * u]

    def box(x, z, width, length, low, top, color=stone, kind=21):
        walls.append(
            (point(x, (low + top) / 2, z), [width, top - low, length], color, kind)
        )

    def roof(a, b, low, top, start, end):
        for s in (-1, 1):
            p = [
                point(s * a, low, start),
                point(s * a, low, end),
                point(s * b, top, end),
                point(s * b, top, start),
            ]
            parts.append(mesh(np.asarray(p)[[0, 1, 2, 0, 2, 3]], 22, slate, up=True))
            cap = [p[0], p[3], point(s * b, low, start)]
            parts.append(mesh(cap if s == -1 else cap[::-1], 21, stone))
            cap = [p[1], p[2], point(s * b, low, end)]
            parts.append(mesh(cap if s == 1 else cap[::-1], 21, stone))

    box(0, 33, 16.4, 66, 10.1, 37.5)
    box(0, 35, 25.0, 61, 10.2, 26.0)
    box(0, 33.25, 16.95, 67, 36.86, 37.6, trim)
    roof(8.47, 0, 37.6, 45.7, -0.25, 66.75)
    for s in (-1, 1):
        box(s * 10.45, 35, 4.7, 61.3, 25.34, 26.1, trim)
        box(s * 13, 32, 2.8, 5.4, 10, 25.2)
        box(s * 13, 32, 3.2, 5.9, 25.2, 25.7, slate, 22)
    roof(12.8, 8.15, 26.1, 30.2, 4.35, 65.65)
    for u in (-6.7, -3.25, 3.25, 6.7):
        box(u, -0.38, 1.15, 1.0, 10.3, 36.84, trim)
    box(0, -0.25, 16.5, 1.5, 27.1, 27.7, trim)
    box(0, -0.08, 4.6, 0.3, 11.4, 20.5, [82, 62, 47], 8)
    box(0, -0.11, 3.6, 0.34, 29.5, 34.8, glass, 19)
    for u in (-5.0, 5.0):
        box(u, -0.06, 1.8, 0.28, 16.2, 22.8, glass, 19)
    for s in (-1, 1):
        for v in np.arange(8, 64, 7):
            box(s * 8.21, v, 0.19, 3.15, 30.7, 35.4, glass, 19)
            if lod == "near":
                box(s * 12.52, v, 0.18, 2.8, 15, 23.8, glass, 19)
                box(s * 12.55, v + 3.5, 0.58, 1.04, 10, 25.3, trim)
                box(s * 8.26, v + 3.5, 0.4, 0.75, 29.2, 36.85, trim)
    parts.append(boxes(*zip(*walls), [axis] * len(walls)))
    return np.concatenate(parts)
