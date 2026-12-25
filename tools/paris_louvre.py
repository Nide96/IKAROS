"""Rebuild the Louvre around the resident Pei pyramid in its registered frame.

Measurements are local sections of IGN MNT + MNH at 1 m spacing, confirmed
against ORTHO imagery. Heights are metres above the Seine. The centre of
the original pyramid fixes the (x,z) origin. Do not duplicate the three small
pyramids, the Arc du Carrousel or the western Rivoli wing in metro.iks.
Sculpture and window profiles are interpreted details, not a measured scan.
"""

from collections import defaultdict
from itertools import pairwise

import numpy as np


def gates(frame):
    """Split the two wings into resident vaults and streamed ornament."""
    from paris_guichets_nord import rohan
    from paris_guichets_sud import guichets
    from paris_industrial import Industrial

    centre, axes = frame
    for build in (guichets, rohan):
        g = Industrial(lambda p: np.asarray(p) @ axes.T + centre)
        build(g)
        yield g


def vaults(frame, dtype):
    # IKP2 uses the landmark finish in the tag byte. Keep all structural
    # surfaces in the resident model in both LODs, even at grazing angles.
    from paris_halles_mesh import FAR

    for g in gates(frame):
        g.batches = {FAR: g.batches[FAR]}
        for layer, _, mesh in g.emit():
            assert layer == 1
            v = mesh.ravel().view(dtype)
            # Map district materials onto the Louvre's existing palette.
            ids = v["id"].copy()
            # Rohan extends north of the old orthophoto. The new part uses
            # dressed stone and standing-seam metal throughout.
            v["params"] = 5
            for kind, material, finish in (
                (10, 22, 3), (43, 22, 3), (44, 8, 3), (19, 19, 2),
                (0, 18, 4), (4, 8, 6), (32, 8, 3),
            ):
                mask = ids == kind
                v["id"][mask] = material
                v["params"][mask] = finish
            yield v


def refine(v, near, mesh, frame):
    centre, axes = frame
    local = (v["pos"][:, [0, 2]].astype(float) - centre) @ axes
    # Keep every original pyramid triangle, including its stone footing,
    # mullions and glass panels. Preserve the separate dial and hands created
    # by paris_ornaments, but remove their rectangular proxy underneath.
    pyramid = (abs(local) < 19).all(1).reshape(-1, 3).all(1)
    dial = (
        (
            (local[:, 0] > 122.6)
            & (local[:, 0] < 123.24)
            & (abs(local[:, 1]) < 3.12)
            & (v["pos"][:, 1] > 42.7)
            & (v["pos"][:, 1] < 47.3)
        )
        .reshape(-1, 3)
        .all(1)
    )
    # Discard the GLB metal clock face under the applied clock.
    dial &= (v["params"][::3] != 3) | (v["rgb"][::3] == [48, 60, 66]).all(1)
    kept = v[np.repeat(pyramid | dial, 3)]
    clock = np.repeat(dial[pyramid | dial], 3)
    # register() compresses the high roof by 30%. Restore the circular
    # proportions of the applied dial, without moving the pyramid.
    kept["pos"][clock, 1] = 45.028 + (kept["pos"][clock, 1] - 45.028) / 0.70
    kept["pos"][clock] -= np.array([axes[0, 0], 0.0, axes[1, 0]]) * 0.042
    normals = kept["n"][clock] * [1.0, 0.70, 1.0]
    kept["n"][clock] = np.rint(
        normals
        * 127
        / np.maximum(np.linalg.norm(normals, axis=1, keepdims=True), 1.0e-6)
    )

    groups = defaultdict(list)

    stone = 21, 0, (218, 204, 179)
    chalk = 21, 5, (239, 222, 193)
    carved = 21, 5, (202, 183, 153)
    recess = 21, 6, (148, 135, 116)
    soffit = 21, 6, (132, 119, 99)
    glass = 19, 2, (69, 82, 87)
    reflective = 19, 2, (125, 156, 166)
    oak = 8, 6, (90, 66, 50)
    gilt = 18, 4, (212, 168, 75)
    slate = 22, 1, (86, 99, 116)
    zinc = 22, 3, (124, 139, 145)
    iron = 8, 3, (68, 79, 80)

    def face(m, a, b, c, d=None):
        groups[m].append((a, b, c))
        if d is not None:
            groups[m].append((a, c, d))

    def strip(m, lower, upper):
        for (a, b), (d, c) in zip(pairwise(lower), pairwise(upper)):
            face(m, a, b, c, d)

    def ring(x, z, y, w, d):
        a, b = w / 2, d / 2
        return np.array(
            [
                [x - a, y, z + b],
                [x + a, y, z + b],
                [x + a, y, z - b],
                [x - a, y, z - b],
                [x - a, y, z + b],
            ]
        )

    def block(m, x, z, w, d, y, h, bottom=False, top=True):
        base = ring(x, z, y, w, d)
        cap = base + [0, h - y, 0]
        strip(m, base, cap)
        if top:
            face(m, *cap[:4])
        if bottom:
            face(m, *base[:4][::-1])

    def hip(x, z, w, d, base, ridge, m=slate, curved=False):
        # The shallow roof folds are independent of the wall and terrace
        # footprint. Keep a finite ridge to avoid duplicate apex triangles.
        a = ring(x, z, base, w, d)
        height = ridge - base
        e = min(w, d)
        profile = (
            ((0.32, 0.08), (0.67, 0.185), (0.90, 0.32), (1, 0.51))
            if curved
            else ((0.78, 0.42), (1.0, 0.79))
        )
        for fraction, inset in profile:
            b = ring(x, z, base + height * fraction, w - inset * e, d - inset * e)
            strip(m, a, b)
            a = b
        face(m, *a[:4])

    def shaft(x, z, lo, hi, r, m=chalk, figure=False):
        levels = (
            (
                (0, 1.02),
                (0.11, 1.0),
                (0.52, 0.59),
                (0.70, 0.83),
                (0.78, 0.35),
                (0.88, 0.50),
                (1, 0.19),
            )
            if figure
            else ((0, 1.40), (0.12, 1.0), (0.86, 0.85), (1, 1.48))
        )
        if not near:
            levels = ((0, 1), (1, 0.82))
        n = 5 if near else 4
        phi = np.linspace(0, 2 * np.pi, n + 1)
        circle = np.stack((r * np.sin(phi), 0 * phi, r * np.cos(phi)), 1)
        previous = None
        for frac, scale in levels:
            line = circle * scale + [x, lo + (hi - lo) * frac, z]
            if previous is not None:
                strip(m, previous, line)
            previous = line
        if figure:
            for a, b in pairwise(previous):
                face(m, a, b, [x, hi + 0.057, z])

    def facade(x, z, nx, nz):
        # Positive depth is always towards the street. Tangent x vertical is
        # the outward normal, so the four faces share the same local drawing.
        def point(u, y, depth=0.0):
            return np.array([x + nz * u + nx * depth, y, z - nx * u + nz * depth])

        def rect(m, a, b, lo, hi, d):
            face(m, point(a, lo, d), point(b, lo, d), point(b, hi, d), point(a, hi, d))

        def ledge(m, u, y, width, h, d, back=-0.06):
            p = point(u, 0, (d + back) / 2)
            w, dep = (width, d - back) if nx == 0 else (d - back, width)
            block(m, p[0], p[2], w, dep, y, y + h, bottom=True)

        def arch(u, y, r, d, steps=6):
            phi = np.linspace(np.pi, 0, steps + 1)
            return np.stack(
                [point(u + r * np.cos(t), y + r * np.sin(t), d) for t in phi]
            )

        def bay(u, low, hi, w, round_top=False, ornate=False, door=False, d=0.055):
            r = w / 2
            top = hi - r if round_top else hi
            material = oak if door else glass
            rect(material, u - r, u + r, low, top, d)
            if round_top:
                line = arch(u, top, r, d, 8 if near else 4)
                for a, b in pairwise(line):
                    face(material, point(u, top, d), b, a)
            if not near or not ornate:
                return
            # Recessed pane, raised jambs and mouldings. No second pane in
            # the same plane. Simple mullions remain visible at close range.
            rect(carved, u - r - 0.19, u - r, low, top, d + 0.126)
            rect(carved, u + r, u + r + 0.19, low, top, d + 0.126)
            rect(chalk, u - r - 0.26, u + r + 0.26, low - 0.18, low + 0.02, d + 0.18)
            if round_top:
                strip(
                    chalk,
                    arch(u, top, r, d + 0.13, 8),
                    arch(u, top, r + 0.23, d + 0.15, 8),
                )
            else:
                rect(chalk, u - r - 0.29, u + r + 0.29, top, top + 0.31, d + 0.235)
            rect(iron, u - 0.059, u + 0.059, low, top, d + 0.065)
            rect(iron, u - r, u + r, top - 0.94, top - 0.82, d + 0.075)

        def pediment(u, y, w, h, d):
            left = point(u - w / 2, y, d)
            right = point(u + w / 2, y, d)
            peak = point(u, y + h, d)
            face(carved, left, right, peak)
            ledge(chalk, u, y - 0.35, w + 0.6, 0.41, d + 0.42, -0.19)
            for s in (-1, 1):
                a = point(u + s * w / 2, y, d + 0.07)
                b = point(u, y + h, d + 0.07)
                if s > 0:
                    a, b = b, a
                rise = [0, 0.43, 0]
                face(chalk, a, b, b + rise, a + rise)
                p = point(0, 0, -d - 0.22) - point(0, 0)
                face(stone, a + rise, b + rise, b + rise + p, a + rise + p)
            if near:
                for j in range(-3, 4):
                    width = 0.076 * w
                    mid = u + j * 0.103 * w
                    t = 0.16 + h * (0.73 - 0.16 * abs(j))
                    face(
                        stone,
                        point(mid - width / 2, y + 0.13, d + 0.09),
                        point(mid + width / 2, y + 0.13, d + 0.09),
                        point(mid + 0.04 * w, y + t, d + 0.15),
                    )

        def portico(width, spring, r, ceiling, back, steps=12):
            # Real soffit and splayed reveals of the passages. The opening
            # extends through the entire building to the opposite elevation.
            line = arch(0, spring, r, 0.0, steps)
            strip(
                stone,
                line,
                np.stack(
                    [
                        point(u, ceiling)
                        for u in np.cos(np.linspace(np.pi, 0, steps + 1)) * r
                    ]
                ),
            )
            strip(
                chalk,
                arch(0, spring, r, 0.14, steps),
                arch(0, spring, r + 0.36, 0.17, steps),
            )
            for s in (-1, 1):
                u = s * r
                rect(
                    chalk,
                    min(u, u + s * 0.36),
                    max(u, u + s * 0.36),
                    7.3,
                    spring,
                    0.145,
                )
                rect(
                    stone,
                    min(u, s * width / 2),
                    max(u, s * width / 2),
                    0.2,
                    ceiling,
                    0.0,
                )
            if back:
                line2 = arch(0, spring, r, -back, steps)
                strip(soffit, line2, line)
                for s in (-1, 1):
                    a, b = point(s * r, 0.2), point(s * r, 0.2, -back)
                    if s > 0:
                        a, b = b, a
                    face(
                        recess, a, b, b + [0, spring - 0.2, 0], a + [0, spring - 0.2, 0]
                    )

        def arcade(w, n, depth):
            # Napoleon III loggia, with a second facade behind the arcade.
            spacing = w / n
            r = (spacing - 0.94) / 2
            spring = 14.32
            for j in range(n):
                u = (j + 0.5 - n / 2) * spacing
                a = arch(u, spring, r, 0.0, 8 if near else 4)
                b = a.copy()
                b[:, 1] = 17.95
                strip(stone, a, b)
                strip(recess, arch(u, spring, r, -depth, 8 if near else 4), a)
                strip(chalk, arch(u, spring, r, 0.07), arch(u, spring, r + 0.28, 0.08))
                bay(u, 8.48, 15.77, 2.38, True, False, False, 0.055 - depth)
            for j in range(n + 1):
                u = (j - n / 2) * spacing
                span = 0.47 if j in (0, n) else 0.94
                u += 0.235 if not j else -0.235 if j == n else 0
                ledge(stone, u, 0.15, span, 17.76, 0.0, -depth - 0.12)
                if near and 0 < j < n:
                    p = point(u, 0, 0.26)
                    shaft(p[0], p[2], 7.52, 14.4, 0.344)
                    ledge(chalk, u, 14.33, 1.14, 0.36, 0.83, -0.12)
            ledge(chalk, 0, 17.93, w + 0.08, 0.84, 0.83, -depth - 0.19)
            for j in range(n):
                u = (j + 0.5 - n / 2) * spacing
                bay(u, 19.5, 26.67, 2.44, False, True)
                if near:
                    pediment(u, 27.23, 3.55, 0.7, 0.25)
            for j in range(1, n):
                u = (j - n / 2) * spacing
                if near:
                    ledge(stone, u, 18.75, 0.79, 9.24, 0.39)
                    p = point(u, 0, 0.49)
                    shaft(p[0], p[2], 18.8, 28.27, 0.41)
                    ledge(chalk, u, 27.91, 1.42, 0.51, 1.1, -0.15)
                    ledge(chalk, u, 30.38, 1.52, 1.05, 1.05, -0.18)
                    p = point(u, 0, 0.49)
                    shaft(p[0], p[2], 31.41, 34.41, 0.57, stone, True)
            ledge(carved, 0, 28.48, w, 0.67, 0.67)
            ledge(chalk, 0, 29.17, w, 1.23, 0.99)
            if near:
                for u in np.linspace(-w / 2 + 0.5, w / 2 - 0.5, n * 3):
                    rect(recess, u - 0.28, u + 0.28, 29.42, 30.17, 1.02)
            for j in range(n):
                u = (j + 0.5 - n / 2) * spacing
                # Slate dormers grow from the roof, with a shallow stone cap.
                ledge(stone, u, 30.48, 2.14, 3.17, -0.55, -3.3)
                rect(glass, u - 0.69, u + 0.69, 30.56, 33.18, -0.49)
                if near:
                    face(
                        chalk,
                        point(u - 1.26, 33.38, -0.40),
                        point(u + 1.26, 33.38, -0.40),
                        point(u, 34.43, -0.65),
                    )

        def street(w, number, rich=False, offset=0.0, height=29.3):
            # Secondary elevations follow the rhythm of the courtyards.
            pitch = w / number
            for j in range(number):
                u = offset + (j + 0.5 - number / 2) * pitch
                bay(u, 9.05, 15.92, pitch * 0.45, near and rich, rich)
                bay(u, 18.33, 24.73, pitch * 0.46, False, rich)
                if near:
                    rect(
                        glass,
                        u - pitch * 0.204,
                        u + pitch * 0.204,
                        26.6,
                        min(height - 0.47, 29.1),
                        0.072,
                    )
            ledge(chalk, offset, 16.56 + 0.04 * abs(nx), w, 0.65, 0.49)
            ledge(chalk, offset, height - 0.42, w, 0.57, 0.53)
            if near and rich:
                for j in range(1, number):
                    u = offset + (j - number / 2) * pitch
                    ledge(carved, u, 17.45, 0.62, 8.41, 0.35)

        def pavilion(w, grand, through=False, clock=False):
            count = 5 if grand else 3
            pitch = (w - 2.2) / count
            for j in range(-(count // 2), count // 2 + 1):
                u = pitch * j
                if j or not through:
                    bay(u, 8.12, 16.75, pitch * 0.66, True, True, True)
                bay(u, 19.21, 26.81, pitch * 0.60, True, True)
                bay(u, 29.3, 34.51, pitch * 0.57, False, True)
            for j in range(count + 1):
                u = (j - count / 2) * pitch
                if near:
                    ledge(stone, u, 7.63, 1.14, 9.41, 0.61)
                    for sign in (-1, 1):
                        p = point(u + sign * 0.29, 0, 0.78)
                        shaft(p[0], p[2], 18.37, 27.7, 0.26)
                    ledge(chalk, u, 27.37, 1.58, 0.49, 1.21)
                    ledge(chalk, u, 29.07, 0.91, 5.75, 0.44)
                else:
                    rect(chalk, u - 0.38, u + 0.38, 8.2, 27.83, 0.24)
            for low, h, d in (
                (17.61, 0.71, 0.96),
                (27.9, 0.65, 1.23),
                (34.83, 0.95, 1.07),
            ):
                ledge(chalk, 0, low, w, h, d)
            pediment(0, 35.86, w - 0.56, 4.27 if grand else 3.48, 0.76)
            if clock:
                # The existing gold dial projects from the west wall. The
                # niche returns to the curved roof on both sides.
                ledge(stone, 0, 38.44, 7.38, 7.04, -0.155, -5.7)
                phi = np.linspace(np.pi, 0, 17)
                rim = np.stack(
                    [
                        point(3.69 * np.cos(t), 45.48 + 3.69 * np.sin(t), -0.155)
                        for t in phi
                    ]
                )
                for a, b in pairwise(rim):
                    face(stone, point(0, 45.48, -0.155), b, a)
                strip(zinc, rim, rim + point(0, 0, -5.5) - point(0, 0))
                strip(
                    chalk,
                    arch(0, 45.48, 3.45, -0.08, 16),
                    arch(0, 45.48, 3.76, -0.07, 16),
                )
            if near:
                for sign in (-1, 1):
                    for j in range(2 if grand else 1):
                        u = sign * (w * 0.39 - 1.94 * j)
                        p = point(u, 0, 0.17)
                        shaft(p[0], p[2], 35.73, 38.86, 0.55, stone, True)

        return street, arcade, pavilion, portico

    def wing(x0, x1, z0, z1, h, peak, windows=0, rich=False, ends=False):
        x, z, w, d = (x0 + x1) / 2, (z0 + z1) / 2, x1 - x0, z1 - z0
        block(stone, x, z, w, d, -0.4, h)
        hip(x, z, w, d, h - 0.03, peak)
        if windows:
            if ends:
                for s in (-1, 1):
                    facade(x + s * w / 2, z, s, 0)[0](d - 0.43, windows, rich, height=h)
            else:
                for s in (-1, 1):
                    facade(x, z + s * d / 2, 0, s)[0](w - 0.43, windows, rich, height=h)

    def palace(x, z, w, d, top, nx, nz, gate=False, clock=False):
        across, deep = (d, w) if nx else (w, d)
        front = facade(x + nx * w / 2, z + nz * d / 2, nx, nz)
        rear = facade(x - nx * w / 2, z - nz * d / 2, -nx, -nz)
        block(stone, x, z, w, d, 17.55 if gate else 0.03, 35.65)
        if gate:
            front[3](across, 14.0, 2.34, 17.55, deep)
            rear[3](across, 14.0, 2.34, 17.55, 0.0)
            for s in (-1, 1):
                p = ring(x, z, 0.03, w, d)
                i = (0 if nx else 1) + (s + 1)
                a, b = p[i : i + 2]
                face(stone, a, b, b + [0, 17.52, 0], a + [0, 17.52, 0])
        front[2](across - 0.21, across > 21, gate, clock)
        if gate and gate != "gallery":
            rear[2](across - 0.39, across > 21, gate)
        hip(x, z, w, d, 35.56, top, curved=True)
        if top > 45:
            block(iron, x, z, w * 0.45, d * 0.44, top - 0.24, top + 0.51)
            for s in (-1, 1):
                for t in (-1, 1):
                    block(
                        carved,
                        x + s * w * 0.34,
                        z + t * d * 0.34,
                        1.56,
                        1.55,
                        39,
                        top - 2.21,
                    )
                    if near:
                        shaft(
                            x + s * w * 0.19,
                            z + t * d * 0.19,
                            top + 0.4,
                            top + 2.42,
                            0.26,
                            gilt,
                            True,
                        )

    # Cour Napoléon. Two long galleries frame each projecting portico.
    for sign, front, back in ((-1, -65.0, -84.0), (1, 66.0, 87.0)):
        palace(
            1,
            front + sign * 7.0,
            24,
            21,
            52.3,
            0,
            -sign,
            gate="gallery" if sign < 0 else False,
        )
        for x in (-78, 78):
            palace(x, front + sign * 7.1, 17, 18, 46.6, 0, -sign)
        for left, right in ((-69.57, -10.93), (12.93, 69.57)):
            x, w = (left + right) / 2, right - left
            # Open loggia, with a continuous wall set back 3.6 m.
            inside = front + sign * 3.6
            block(stone, x, (inside + back) / 2, w, abs(back - inside), -0.15, 30.52)
            block(
                stone,
                x,
                (front + inside) / 2 + sign * 0.06,
                w - 0.023,
                3.72,
                17.975,
                30.46,
                bottom=True,
            )
            hip(x, (front + back) / 2, w, abs(front - back), 30.42, 35.84)
            facade(x, front, 0, -sign)[1](w - 0.33, 10, 3.6)
            if sign > 0:
                facade(x, back, 0, sign)[0](w - 0.28, 11)
        wing(86.32, 128.22, *sorted((sign * 63.3, sign * 79.2)), 30.64, 36.62, 8)

    # North wing. Glazed atria over the old sculpture courts.
    # Rohan and its six passages replace the old blind western wall.
    # Passage Richelieu runs between the two north pavilions. Each arch
    # supplies the terminal vault. Return both walls up to the flat soffit.
    for left, right in ((-87.13, -1.48), (3.48, 116.23)):
        block(stone, (left + right) / 2, -105.4, right - left, 46.6, 0.01, 30.31)
    block(soffit, 1.0, -99.94, 5.25, 35.04, 16.56, 30.26, bottom=True)
    # The north elevation steps along the oblique line of rue de Rivoli.
    wing(-86.74, -10.44, -144.12, -117.3, 30.56, 36.13, 15)
    wing(12.69, 64.4, -135.38, -117.1, 30.79, 36.06, 10)
    wing(64.13, 116.5, -131.01, -116.92, 30.58, 35.88, 10)
    palace(1.0, -129.77, 23.24, 24.78, 52.46, 0, -1, gate="gallery")

    for x, z, w in ((-43, -102, 58), (40, -101, 54), (93, -100, 23)):
        block(carved, x, z, w, 36.2, 30.0, 33.02)
        hip(x, z, w, 36.2, 32.98, 39.1, reflective)
    block(stone, 1.0, -101.65, 21.26, 39.5, 30.24, 35.11)
    hip(1.0, -101.65, 21.26, 39.5, 35.08, 40.5)
    wing(68, 81, -122.6, -80.6, 33.89, 38.24)
    wing(107, 128.46, -121.5, -77.6, 31.12, 35.98, 8, ends=True)

    # Lefuel and Visconti remain open towards the sky. The undulating metal
    # canopy of the Islamic art galleries only occupies the eastern court.
    wing(-87.22, -70.13, 79.0, 133.0, 30.41, 35.92, 10, ends=True)
    wing(-13.02, 14.13, 81.0, 132.0, 34.32, 40.46, 10, ends=True)
    wing(69.0, 117.54, 78.4, 131.97, 31.12, 35.43, 10, ends=True)
    previous = None
    for z in np.linspace(91, 121, 13 if near else 7):
        line = np.array(
            [
                [
                    x,
                    10.95
                    + 1.16 * np.sin(0.16 * x + 0.18 * z)
                    + 0.92 * np.cos(0.17 * x - 0.12 * z),
                    z,
                ]
                for x in np.linspace(16, 63, 17 if near else 9)
            ]
        )
        if previous is not None:
            strip(gilt, line, previous)
        previous = line

    # Along the Seine, ending at the Pavillon de Flore.
    palace(-362, 137.5, 26, 29.3, 52.8, 0, 1)
    wing(-349.3, -254.93, 124.15, 145.0, 30.42, 35.2, 18)
    wing(-255.1, -186.0, 110.0, 143.0, 30.54, 35.53, 13)
    # Grands Guichets, s = -186 to -79, are added below in both LODs.
    wing(-79.0, 68.0, 126.14, 140.0, 29.53, 32.46, 29)
    wing(67.79, 117.7, 127.0, 139.0, 29.85, 34.41, 10)

    # Cour Carrée. The four paths remain connected through true vaulted gates.
    palace(137.875, 0, 29.65, 23.6, 52.5, -1, 0, gate=True, clock=True)
    for z0, z1 in ((-61.23, -11.72), (11.72, 59.42)):
        wing(128.0, 149.0, z0, z1, 31.59, 37.83, 10, True, True)
    for z0, z1 in ((-80.0, -61.0), (59.0, 85.0)):
        wing(127.9, 200.3, z0, z1, 31.86, 37.55, 14)
        wing(221.7, 272.3, z0 + 0.05, z1 - 0.07, 31.76, 37.69, 10)
    for sign, z in ((-1, -74.5), (1, 71.0)):
        palace(211.0, z, 22.0, 30.12, 41.4, 0, sign, gate=True)
    palace(283.0, -2.5, 23.0, 23.0, 41.9, 1, 0, gate=True)
    for z0, z1 in ((-92.0, -13.89), (8.88, 84.0)):
        wing(272.0, 294.0, z0, z1, 31.36, 36.73, 15, False, True)
        if near:
            for z in np.linspace(z0 + 2.7, z1 - 2.7, 11):
                for t in (-1, 1):
                    shaft(295.1, z + 0.78 * t, 17.3, 30.94, 0.56)
            block(
                chalk,
                294.86,
                (z0 + z1) / 2,
                2.38,
                z1 - z0 - 0.12,
                16.79,
                17.44,
                bottom=True,
            )
            block(
                chalk,
                294.86,
                (z0 + z1) / 2,
                2.41,
                z1 - z0 - 0.12,
                30.74,
                32.4,
                bottom=True,
            )

    parts = [kept]
    for (kind, finish, colour), triangles in groups.items():
        p = np.asarray(triangles, dtype="f8").reshape(-1, 3)
        p[:, [0, 2]] = p[:, [0, 2]] @ axes.T + centre
        parts.append(mesh(p, kind, colour, params=finish))
    parts.extend(vaults(frame, v.dtype))
    return np.concatenate(parts)
