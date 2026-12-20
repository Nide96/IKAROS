"""Near-field architectural details in the original metric modelling frames.

Dimensions refer to the unregistered meshes. The survey transform, occlusion,
rendering and collision pass run *after* these additions. No photographic
facade is implied by these reconstructions.
"""

from collections import defaultdict

import numpy as np


def ornament(i, frame, mesh, finishes, near):
    metal, gold, carved, detail = finishes
    centre, axes = frame
    groups = defaultdict(list)

    def surface(material, pts):
        groups[material].append(np.asarray(pts).reshape(-1, 3, 3))

    def strip(material, a, b):
        surface(
            material, np.stack((a[:-1], a[1:], b[1:], a[:-1], b[1:], b[:-1]), axis=1)
        )

    def rod(material, a, b, radius, sides=6, top=None):
        a, b = np.array(a), np.array(b)
        axis = (b - a) / np.linalg.norm(b - a)
        u = np.cross(axis, [1, 0, 0] if abs(axis[0]) < 0.9 else [0, 1, 0])
        u /= np.linalg.norm(u)
        v = np.cross(axis, u)
        t = np.linspace(0, 2 * np.pi, sides + 1)[:, None]
        radial = np.cos(t) * u + np.sin(t) * v
        strip(
            material, a + radial * radius, b + radial * (radius if top is None else top)
        )

    stone = 21, carved, "ddcdb2"
    trim = 21, carved, "f0e2c7"
    gilt = 18, gold, "d8ac51"
    iron = 8, metal, "303c42"
    dark = 8, detail, "182329"

    def dial_point(x, y, z, phi, r, face=-1):
        # The Louvre dial faces -X. The others lie in the local XY plane.
        dx = r * np.sin(phi)
        return (
            np.array([x + face * dx, y + r * np.cos(phi), z])
            if face
            else np.array([x, y + r * np.cos(phi), z + dx])
        )

    def ring(material, x, y, z, r, width, face=-1, segments=48):
        t = np.linspace(0, 2 * np.pi, segments + 1)

        def band(radius):
            return np.array([dial_point(x, y, z, p, radius, face) for p in t])

        strip(material, band(r - width), band(r))

    def clock(x, y, z, r, face=-1):
        # Raised bezel, minute track and fixed hands. Separate depth planes
        # keep the hands legible in a grazing pass above the quay.
        def point(phi, radius, depth):
            return dial_point(x, y, z, phi, r * radius, face) + r * depth * np.array(
                [0, 0, -1] if face else [-1, 0, 0]
            )

        def disk(material, radius, width, depth):
            ring(
                material,
                *point(0, 0, depth),
                r * radius,
                r * width,
                face,
                64 if near else 24,
            )

        disk(iron, 1.05, 1.05, 0.014)
        disk(gilt, 1.018, 0.038, 0.023)
        disk(
            (21, detail, "d8c8a9") if i != 16 else (8, metal, "80847d"),
            0.93,
            0.93,
            0.029,
        )
        disk(iron, 0.82, 0.035, 0.038)
        disk(gilt, 0.65, 0.025, 0.042)
        if near:
            for j in range(60):
                angle = j * np.pi / 30
                rod(
                    dark,
                    point(angle, 0.83 if j % 5 == 0 else 0.86, 0.047),
                    point(angle, 0.91, 0.047),
                    0.01 * r,
                    4,
                )
            # Raised Roman numerals on the two glazed clocks at Orsay.
            strokes = {
                "I": [(0, 0)],
                "V": [(-0.52, 0), (0.52, 0)],
                "X": [(-0.52, 0.52), (0.52, -0.52)],
            }
            for k, roman in enumerate(
                [
                    "XII",
                    "I",
                    "II",
                    "III",
                    "IV",
                    "V",
                    "VI",
                    "VII",
                    "VIII",
                    "IX",
                    "X",
                    "XI",
                ]
            ):
                t = k * np.pi / 6
                if i != 16:
                    rod(
                        dark,
                        point(t, 0.676, 0.059),
                        point(t, 0.78, 0.059),
                        r * 0.024,
                        5,
                    )
                    continue
                for j, letter in enumerate(roman):
                    u = t + (j - 0.5 * (len(roman) - 1)) * 0.084
                    for a, b in strokes[letter]:
                        rod(
                            dark,
                            point(u + 0.068 * a, 0.8, 0.059),
                            point(u + 0.068 * b, 0.675, 0.059),
                            r * 0.0105,
                            5,
                        )
        for t, length, d in ((-1.02, 0.52, 0.094), (0.82, 0.78, 0.128)):
            rod(dark, point(t, -0.14, d), point(t, length, d), r * 0.046, 6, r * 0.017)
        disk(gilt, 0.091, 0.091, 0.178)

    if i == 16:
        for x in (-60.325, 60.915):
            clock(x, 36.82, -41.54, 4.73)
    elif i == 9:
        clock(83.16, 35.86, -23.24, 2.1)
    elif i == 11:
        clock(0, 33.44, -41.96, 2.86)
    elif i == 12:
        clock(0, 28.95, -18.28, 0.97)
    elif i == 14:
        clock(123.25, 48.04, 0, 2.91, 0)
    elif i == 17:
        # The paired bell towers have inset timber louvres on all four
        # sides. Leave the passage between the towers open at both LODs.
        for u in (-15.85, 15.85):
            for direction in np.arange(4) * np.pi / 2:
                right = np.array([np.cos(direction), 0, -np.sin(direction)])
                normal = np.array([np.sin(direction), 0, np.cos(direction)])
                span, depth = (6.15, 8.85) if abs(normal[2]) > 0.5 else (8.85, 6.15)
                origin = np.array([u, 52.0, 56.59]) + normal * depth

                def slat(
                    lo,
                    hi,
                    inset,
                    mat,
                    origin=origin,
                    normal=normal,
                    right=right,
                    span=span,
                ):
                    a = origin + np.array([0, lo, 0])
                    b = origin + np.array([0, hi, 0]) - normal * inset
                    strip(
                        mat,
                        np.array([a - right * span, a + right * span]),
                        np.array([b - right * span, b + right * span]),
                    )

                slat(0, 18, 0, (8, detail, "302d2b"))
                if near:
                    origin += normal * 0.36
                    for k in range(32):
                        slat(k * 0.54, k * 0.54 + 0.43, 0.29, (8, detail, "675746"))
                    rod(stone, origin, origin + [0, 17.55, 0], 0.22, 8)
        if near:
            # Western rose. Centre and radius match the original glass.
            y = 38.51
            ring(trim, 0, y, 67.43, 4.92, 0.17, 1, 96)
            ring(stone, 0, y, 67.46, 3.04, 0.115, 1, 64)
            ring(trim, 0, y, 67.49, 1.75, 0.11, 1)
            ring(stone, 0, y, 67.50, 0.62, 0.094, 1)
            for k in range(24):
                t = k * np.pi / 12

                def radial(radius, t=t):
                    return dial_point(0, y, 67.42, t, radius, 1)

                rod(stone, radial(0.6 if k % 2 == 0 else 1.68), radial(4.81), 0.054, 5)
                for radius, size in ((4.17, 0.515), (2.56, 0.326)):
                    ring(
                        trim,
                        *dial_point(0, y, 67.52, t + np.pi / 24, radius, 1),
                        size,
                        0.074,
                        1,
                        16,
                    )
    elif i == 18 and near:
        # Seven loggia bays on the south facade. Stepped bases, tapered
        # marble shafts, gilded collars and bell-shaped capitals.
        for side in (-1, 1):
            for u in (3.0, 5.42, 11.50, 13.92, 20.0, 22.42):

                def column(mat, b, t, r, s, x=side * u):
                    rod(mat, [x, b, 70.7], [x, t, 70.7], r, 14, s)

                column(stone, 22.72, 23.72, 0.92, 0.78)
                column(gilt, 23.72, 23.98, 0.8, 0.82)
                column((21, detail, "ae7963"), 23.98, 34.87, 0.731, 0.671)
                column(gilt, 34.87, 35.07, 0.752, 0.776)
                column(trim, 35.07, 36.02, 0.715, 0.94)
                column(gilt, 36.02, 36.22, 0.96, 0.96)
                for t in np.arange(8) * np.pi / 4:
                    off = np.array([np.sin(t), 0, np.cos(t)])
                    rod(
                        gilt,
                        np.array([side * u, 35.10, 70.7]) + 0.71 * off,
                        np.array([side * u, 35.91, 70.7]) + 0.92 * off,
                        0.08,
                        5,
                        0.155,
                    )
        # Recessed frieze behind the seven medallions. The original upper
        # cornice was suspended above a gap with an unobstructed sky view.
        strip(
            stone,
            np.array([[-29.0, 37.0, 69.24], [29.0, 37.0, 69.24]]),
            np.array([[-29.0, 41.8, 69.24], [29.0, 41.8, 69.24]]),
        )
        for x in np.arange(-3, 4) * 8.5:
            ring(gilt, x, 39.4, 69.97, 1.37, 0.132, 1)
            for j in range(-4, 5):
                u = x + 0.64 * j
                rod(trim, [u, 21.14, 71.61], [u, 22.58, 71.61], 0.104, 6, 0.16)
        rod(trim, [-29, 22.58, 71.61], [29, 22.58, 71.61], 0.19, 8)
    if not groups:
        return None
    parts = []
    for (kind, style, color), items in groups.items():
        p = np.concatenate(items).reshape(-1, 3)
        p[:, [0, 2]] = p[:, [0, 2]] @ axes.T + centre
        parts.append(mesh(p, kind, list(bytes.fromhex(color)), params=style))
    return np.concatenate(parts)
