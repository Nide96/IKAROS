"""Place Vendôme. Local fit to IGN 0650_6864, plus simplified bronze details."""

import numpy as np

# Robust circular fit of the shaft between y=16 and 37 m. The fitted radius
# is 1.79 m. The highest return is at 50.31 m above the Seine. The three
# steps bridge the local terrain (6.4 to 7.0 m) without a floating plinth.
CENTER = np.array([2908.925, 0, -1158.165])
FRAME = np.array([[0.834, 0, 0.5518], [0, 1, 0], [-0.5518, 0, 0.834]])


def column(mesh, boxes):
    bronze, edge, shade = [64, 92, 83], [105, 135, 117], [41, 58, 55]
    detail, stone, iron = [118, 130, 102], [166, 159, 147], [45, 50, 48]
    parts, blocks = [], []
    indices = [0, 1, 2, 0, 2, 3]

    def box(x, y, z, w, h, d, tint, kind=18):
        blocks.append(([x, y, z], [w, h, d], tint, kind))

    def turn(profile, tint, x=0, z=0, aspect=1, sides=40):
        angle = np.arange(sides) * (2 * np.pi / sides)
        height, radius = np.asarray(profile).T[:, :, None]
        p = np.stack(
            (
                x + radius * np.cos(angle),
                height + 0 * angle,
                z + aspect * radius * np.sin(angle),
            ),
            axis=-1,
        )
        q = np.roll(p, -1, axis=1)
        faces = np.stack((p[:-1], q[:-1], q[1:], p[1:]), axis=2)
        parts.append(mesh(faces[:, :, indices], 18, tint))

    # Three stone courses, bronze pedestal and projecting cornices.
    for low, high, width, tint, kind in [
        (5.7, 7.15, 10.1, stone, 21),
        (7.15, 7.4, 9.45, stone, 21),
        (7.4, 7.65, 8.85, stone, 21),
        (7.65, 7.94, 6.58, shade, 18),
        (7.94, 8.25, 6.2, edge, 18),
        (8.25, 12.58, 5.62, bronze, 18),
        (12.58, 12.8, 6.05, shade, 18),
        (12.8, 13.07, 6.45, edge, 18),
        (13.07, 13.56, 5.67, bronze, 18),
        (13.56, 13.84, 4.87, edge, 18),
    ]:
        box(0, (low + high) * 0.5, 0, width, high - low, width, tint, kind)
    for s in (-1, 1):
        for u in (-1, 1):
            box(2.61 * s, 10.4, 2.61 * u, 0.51, 4.32, 0.51, edge)
            turn(
                [(13.07, 0.43), (13.32, 0.32), (13.83, 0.21), (14.03, 0)],
                detail,
                2.65 * s,
                2.65 * u,
                sides=10,
            )
        for y in (8.32, 8.94):
            box(0, y, s * 4.29, 8.64, 0.075, 0.068, iron)
            box(s * 4.29, y, 0, 0.068, 0.075, 8.64, iron)
        for t in np.linspace(-4.22, 4.22, 27):
            box(t, 8.32, 4.29 * s, 0.055, 1.42, 0.055, iron)
            box(4.29 * s, 8.32, t, 0.055, 1.42, 0.055, iron)
        box(0, 10.61, 2.843 * s, 3.8, 2.12, 0.1, shade)
        box(0, 10.61, 2.909 * s, 3.53, 1.88, 0.045, bronze)
        for y in np.arange(10.03, 11.31, 0.2):
            box(0, y, 2.936 * s, 2.94 if y < 11 else 1.89, 0.044, 0.024, detail)
    turn(
        [
            (13.84, 2.35),
            (14.2, 2.35),
            (14.42, 2.04),
            (14.65, 2.10),
            (14.84, 1.9),
            (40.1, 1.62),
            (40.35, 1.77),
            (40.55, 1.77),
            (41.02, 2.14),
            (41.23, 2.25),
            (41.47, 2.25),
        ],
        bronze,
    )
    # A continuous helical edge, outside the tapered shaft at every turn.
    # The historical scenes themselves are not resolved in the laser scan.
    t = np.linspace(0, 1, 22 * 52 + 1)
    phi = 44 * np.pi * t
    r = 1.94 - 0.28 * t
    strip = np.stack((r * np.cos(phi), 14.97 + t * 24.99, r * np.sin(phi)), axis=1)
    for dy, tint in ((0, shade), (0.068, edge)):
        left = strip + [0, dy, 0]
        right = left + [0, 0.068, 0]
        ribbon = np.stack((left[:-1], left[1:], right[1:], right[:-1]), axis=1)
        parts.append(mesh(ribbon[:, indices], 18, tint))
    for y, h, w, tint in [
        (41.65, 0.42, 4.69, shade),
        (42.05, 0.38, 5.05, edge),
        (42.37, 0.28, 4.76, bronze),
    ]:
        box(0, y, 0, w, h, w, tint)
    for s in (-1, 1):
        box(0, 43.53, 2.25 * s, 4.56, 0.087, 0.07, iron)
        box(2.25 * s, 43.53, 0, 0.07, 0.087, 4.56, iron)
        for t in np.linspace(-2.2, 2.2, 16):
            box(t, 43.03, 2.25 * s, 0.061, 1.05, 0.061, iron)
            box(2.25 * s, 43.03, t, 0.061, 1.05, 0.061, iron)
    turn(
        [
            (42.51, 1.56),
            (44.83, 1.56),
            (44.96, 1.68),
            (45.21, 1.68),
            (45.72, 1.31),
            (46.19, 0.67),
            (46.25, 0),
        ],
        bronze,
    )
    # Static, simplified silhouette of the bronze finial.
    turn(
        [
            (46.16, 0.68),
            (46.42, 0.68),
            (46.43, 0.43),
            (46.92, 0.52),
            (47.74, 0.44),
            (48.5, 0.39),
            (49.13, 0.61),
            (49.29, 0.24),
            (49.47, 0.21),
            (49.74, 0.34),
            (50.05, 0.32),
            (50.31, 0),
        ],
        shade,
        aspect=0.76,
        sides=16,
    )
    turn(
        [(46.46, 0.22), (48.56, 0.31), (49.13, 0.14), (49.22, 0)],
        bronze,
        -0.49,
        -0.13,
        sides=10,
    )
    box(0.73, 48.95, 0.08, 0.56, 0.27, 0.25, shade)
    turn([(49.07, 0), (49.26, 0.19), (49.45, 0)], edge, 0.92, 0.08, sides=10)
    parts.append(boxes(*zip(*blocks)))
    result = np.concatenate(parts)
    result["pos"] = result["pos"] @ FRAME + CENTER
    result["n"] = np.rint(result["n"] @ FRAME)
    return result
