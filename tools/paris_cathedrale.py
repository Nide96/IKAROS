"""Notre-Dame, west elevation. Coordinates in metres, relative to the nave.

The two belfries are fitted separately to the IGN MNH + MNT roof returns.
The laser survey covers the reconstruction site, so retain the restored spire.
Portal reliefs and figures are original, simplified geometry based on the
western elevation and photographs, not a scan of the individual sculptures.
https://www.notredamedeparis.fr/comprendre/architecture/plans/
https://www.friendsofnotredamedeparis.org/cathedral/artifacts/west-facade/
"""

from collections import defaultdict

import numpy as np


def refine(v, near, mesh, frame):
    from paris_monuments import CARVED, DETAIL, GLASS, METAL, SHIFT

    centre, axes = frame
    centre = centre + SHIFT[17]
    p = v["pos"].astype(float)
    p[:, [0, 2]] = (p[:, [0, 2]] - centre) @ axes
    tri = p.reshape(-1, 3, 3)
    low, high = tri.min(1), tri.max(1)
    style = v["params"][::3]

    # Remove the old row of 22 cylinders, including its black glass backing.
    # The new arcade has 28 recessed niches. Preserve both bearing ledges.
    gallery = (low[:, 2] > 66.61) & (low[:, 1] > 26.33) & (high[:, 1] < 30.44)
    # The source portals used the same glass as the windows. The timber doors
    # and sculpted tympana occupy different depth planes on this same profile.
    portal = (style == GLASS) & (low[:, 2] > 66.6) & (high[:, 1] < 23.2)
    v = v.copy()
    v["params"][np.repeat(portal, 3)] = DETAIL
    v["rgb"][np.repeat(portal, 3)] = [102, 85, 67]

    # Profiles above 68 m in the gridded survey span z ~51 to 67 m. The
    # western model used z ~46 to 67 on both towers. Move complete components,
    # including the louvres and bells, without altering the terrace below.
    towers = (low[:, 2] > 45) & (low[:, 1] > 51.8) & (high[:, 1] > 52.1)
    towers &= (low[:, 0] > 5) | (high[:, 0] < -5)
    belfries = ((-1, -12.85, 59.37, 1.06), (1, 14.19, 58.90, 1.0))
    for sign, x, z, width in belfries:
        select = towers & (low[:, 0] * sign > 0)
        # Re-centre the inset screens which were displaced by 55 cm.
        louvre = select & (
            (style == DETAIL) | (v["rgb"][::3] == [221, 205, 178]).all(1)
        )
        tri[louvre, :, 0] -= sign * 0.55
        tri[select, :, 0] = x + (tri[select, :, 0] - sign * 15.30) * width
        tri[select, :, 2] = z + (tri[select, :, 2] - 56.59) * 0.704
    normals = v["n"].reshape(-1, 3, 3)
    n = normals[towers, 0].astype(float)
    xz = n[:, [0, 2]] @ axes
    xz[:, 0] /= np.where(high[towers, 0] < 0, 1.06, 1.0)
    xz[:, 1] /= 0.704
    n[:, [0, 2]] = xz @ axes.T
    normals[towers] = np.rint(
        n * (127 / np.maximum(np.linalg.norm(n, axis=1), 1))[:, None]
    )[:, None]
    moved = p[np.repeat(towers, 3)]
    moved[:, [0, 2]] = moved[:, [0, 2]] @ axes.T + centre
    v["pos"][np.repeat(towers, 3)] = moved
    groups = defaultdict(list)
    limestone = (21, CARVED, "dac9aa")
    moulding = (21, CARVED, "f3e5cb")
    worn = (21, CARVED, "b8a589")
    shade = (8, DETAIL, "574e43")
    oak = (8, DETAIL, "624837")
    iron = (8, METAL, "393936")

    def strip(mat, a, b):
        groups[mat].append(
            np.stack([a[:-1], a[1:], b[1:], a[:-1], b[1:], b[:-1]], axis=1).reshape(
                -1, 3
            )
        )

    def block(mat, x, z, w, d, start, end):
        # Rectangular mouldings have closed ends where seen from above.
        a = np.array([[-1, -1], [-1, 1], [1, 1], [1, -1], [-1, -1]]) * [
            w / 2,
            d / 2,
        ] + [x, z]
        q = np.column_stack((a[:, 0], np.full(5, start), a[:, 1]))
        r = q + [0, end - start, 0]
        strip(mat, q, r)
        groups[mat].append(
            np.concatenate([q[[0, 2, 1, 0, 3, 2]], r[[0, 1, 2, 0, 2, 3]]])
        )

    def shaft(mat, x, z, start, end, r, top, sides=6):
        theta = np.linspace(0, -2 * np.pi, sides + 1)
        ring = np.stack([np.cos(theta), np.zeros_like(theta), np.sin(theta)], axis=1)
        strip(mat, ring * r + [x, start, z], ring * top + [x, end, z])

    def arch(mat, x, z, base, spring, tip, half, thickness, steps=7):
        a = np.linspace(-1, 1, 2 * steps + 1)
        profile = np.concatenate(
            ([base], spring + (tip - spring) * np.sqrt(1 - np.abs(a)), [base])
        )
        across = np.concatenate(([-1], a, [1]))
        s = np.stack((x + half * across, profile, np.full_like(across, z)), axis=1)
        t = s.copy()
        t[:, 0] += thickness * across
        t[:, 1] += thickness * np.maximum(0, (profile - spring) / (tip - spring))
        strip(mat, s, t)

    def effigy(x, y, z, scale, royal):
        # Slightly tapered robes with broad shoulders, heads and short crowns.
        shaft(limestone, x, z, y, y + 1.86 * scale, 0.32 * scale, 0.245 * scale)
        shaft(
            moulding,
            x,
            z,
            y + 1.85 * scale,
            y + 2.10 * scale,
            0.295 * scale,
            0.13 * scale,
        )
        shaft(
            worn, x, z, y + 2.09 * scale, y + 2.45 * scale, 0.164 * scale, 0.205 * scale
        )
        shaft(
            moulding,
            x,
            z,
            y + 2.44 * scale,
            y + (2.67 if royal else 2.52) * scale,
            0.21 * scale,
            (0.237 if royal else 0.025) * scale,
        )
        if royal:
            for side in (-1, 1):
                shaft(
                    limestone,
                    x + side * 0.263 * scale,
                    z + 0.08,
                    y + 0.88 * scale,
                    y + 1.88 * scale,
                    0.085 * scale,
                    0.118 * scale,
                    5,
                )

    # Stepped voussoirs, doors and three narrative registers. Leave the
    # authored concentric archivolts in front of the edge of each tympanum.
    for x, half in ((-14, 3.5), (0, 4), (14, 3.5)):
        for side in (-1, 1):
            u = x + side * half * 0.475
            block(oak, u, 66.94, half * 0.89, 0.35, 7.89, 14.22)
            if near:
                for h in (8.59, 10.48, 12.37, 13.71):
                    block(iron, u, 67.154, half * 0.817, 0.106, h, h + 0.127)
                for k in (-1, 1):
                    block(iron, u + k * half * 0.372, 67.139, 0.091, 0.114, 8.0, 14.13)
        block(limestone, x, 67.14, 0.47, 0.628, 7.81, 14.23)
        block(moulding, x, 67.11, 2 * half - 0.06, 0.82, 14.18, 14.58)
        if near:
            effigy(x, 8.52, 67.52, 1.64, False)
            for y, span, count, scale in (
                (14.58, half - 0.33, 9, 0.68),
                (16.69, half - 0.53, 7, 0.80),
                (19.15, half * 0.49, 3, 0.87),
            ):
                block(worn, x, 66.952, 2 * span, 0.42, y + 0.025, y + 0.18)
                for u in np.linspace(-span * 0.89, span * 0.89, count):
                    effigy(x + u, y + 0.18, 67.037, scale, False)

    # The king's gallery spans the four buttresses. Continuous backing,
    # segmented piers and a second balustrade under the western rose.
    for x, count, half in ((-13.9, 9, 5.78), (0, 10, 6.21), (13.9, 9, 5.78)):
        block(shade, x, 66.811, 2 * half, 0.324, 26.29, 30.52)
        pitch = 2 * half / count
        for j in range(count):
            u = x - half + (j + 0.5) * pitch
            if near:
                arch(limestone, u, 67.52, 26.2, 29.24, 30.28, pitch * 0.387, 0.123, 4)
                effigy(u, 26.40, 67.184, 0.97, True)
            else:
                block(limestone, u, 67.15, 0.52, 0.45, 26.35, 29.15)
    for y in (31.46, 51.57):
        block(moulding, 0, 67.56, 44.22, 0.96, y, y + 0.26)
        block(limestone, 0, 67.69, 44.18, 0.39, y + 1.25, y + 1.47)
        for x in np.linspace(-21.8, 21.8, 67 if near else 27):
            shaft(limestone, x, 67.71, y + 0.25, y + 1.26, 0.116, 0.093, 5)

    # Paired lancets, recessed oculi and small colonnettes on the piers.
    for side in (-1, 1):
        for x in (12.50, 18.1):
            arch(moulding, side * x, 67.57, 33.52, 41.19, 44.04, 1.69, 0.235)
            if near:
                for n in (-1, 1):
                    arch(
                        limestone,
                        side * x + n * 0.809,
                        67.34,
                        33.63,
                        39.46,
                        40.86,
                        0.68,
                        0.113,
                        5,
                    )
                t = np.linspace(0, -2 * np.pi, 25)
                ring = np.stack([np.cos(t), np.sin(t), np.zeros_like(t)], axis=1)
                strip(
                    moulding,
                    ring * 0.653 + [side * x, 41.758, 67.41],
                    ring * 0.843 + [side * x, 41.758, 67.41],
                )
        for x in (7.2, 20.6):
            for h in (14.2, 24.5, 31.0, 45.68):
                block(moulding, side * x, 67.63, 2.13, 1.39, h, h + 0.37)
            if near:
                for u in (-0.6, 0.6):
                    shaft(limestone, side * x + u, 67.74, 7.9, 51.58, 0.17, 0.148, 7)
                block(shade, side * x, 67.756, 0.96, 0.08, 15.2, 22.94)
                effigy(side * x, 15.4, 67.981, 1.63, False)
                arch(moulding, side * x, 68.12, 15.1, 21.59, 23.41, 0.536, 0.154)

    # The present west face has paired, deep belfry openings rather than a
    # single uninterrupted timber screen. Add their surrounds and slender
    # corner shafts, leaving the central flight corridor clear.
    for _, x, z, width in belfries:
        front = z + 10.64 * 0.704
        for side in (-1, 1):
            arch(
                moulding,
                x + side * 2.8 * width,
                front + 0.16,
                52.61,
                64.04,
                69.96,
                2.24 * width,
                0.25,
                12,
            )
            if near:
                arch(
                    worn,
                    x + side * 2.8 * width,
                    front + 0.115,
                    52.62,
                    64.04,
                    70.28,
                    2.54 * width,
                    0.215,
                    12,
                )
            for direction in (-1, 1):
                u, w = x + side * 6.43 * width, z + direction * 7.01
                block(limestone, u, w, 1.13, 1.02, 52.60, 74.55)
                block(moulding, u, w, 1.50, 1.41, 72.77, 73.30)
                if near:
                    for bias in (-0.42, 0.42):
                        shaft(
                            moulding,
                            u + bias,
                            w + direction * 0.48,
                            52.64,
                            73.05,
                            0.157,
                            0.169,
                        )
                    shaft(worn, u, w, 73.21, 75.44, 0.68, 0.39, 8)
        block(worn, x, z, 14.41 * width, 15.41, 73.70, 74.03)
        if near:
            for direction in (-1, 1):
                for u in np.linspace(-6.34, 6.34, 17):
                    block(
                        limestone,
                        x + u * width,
                        z + direction * 7.61,
                        0.238,
                        0.387,
                        74.0,
                        75.46,
                    )
                block(
                    moulding,
                    x,
                    z + direction * 7.605,
                    14.58 * width,
                    0.485,
                    75.45,
                    75.93,
                )

    # The short upper pinnacles sit on the piers carrying the nave and
    # choir arches, not on the temporary scaffolds visible in the MNH.
    # https://www.friendsofnotredamedeparis.org/cathedral/artifacts/flying-buttresses/
    for side in (-1, 1):
        for z in (-33.41, -25.41, -17.41, 14.59, 22.59, 30.59):
            x = side * 23.70
            block(worn, x, z, 2.4, 2.59, 21.32, 21.68)
            block(limestone, x, z, 1.71, 1.84, 25.89, 28.76)
            block(moulding, x, z, 1.94, 2.04, 28.67, 28.97)
            shaft(limestone, x, z, 28.95, 33.4, 1.03, 0.073, 8)
            if near:
                for a in (-1, 1):
                    for b in (-1, 1):
                        u, w = x + a * 0.824, z + b * 0.873
                        shaft(moulding, u, w, 26.02, 29.52, 0.184, 0.128)
                        shaft(worn, u, w, 29.51, 30.51, 0.19, 0.018)
                for y in (11.24, 15.28, 19.01, 23.73):
                    block(limestone, x, z, 2.31, 2.52, y, y + 0.226)
                for h, r in ((30, 0.843), (31, 0.632), (32, 0.41)):
                    shaft(moulding, x, z, h, h + 0.19, r, r - 0.07, 8)
    chunks = [v[~np.repeat(gallery, 3)]]
    for (kind, finish, color), pieces in groups.items():
        vertices = np.concatenate(pieces)
        vertices[:, [0, 2]] = vertices[:, [0, 2]] @ axes.T + centre
        chunks.append(mesh(vertices, kind, list(bytes.fromhex(color)), params=finish))
    return np.concatenate(chunks)
