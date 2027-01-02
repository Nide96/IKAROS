"""100 rue de Charonne, Paris XI. Former Madeleine de Traisnel priory.

Rue Charonne-Couvent de La Madeleine de Traisnel.JPG (Wikimedia Commons)
was consulted for proportions, archivolts, bays and joinery. No photographic
textures. Cadastre CH 74, OSM ways 63638068 and 63642992. Plant groupings
derived from IGN LiDAR HD 0654_6862, classes 3–5. See survey notes.
"""

import math
from itertools import pairwise

import numpy as np
import shapely as sh
from paris_cite_letters import inscription
from paris_halles_mesh import Mesh

# Local coordinates in metres. +U out toward the road, +V toward Voltaire.
ORIGIN = np.array([6911.10009765625, 332.2950134277344])
V = ORIGIN - np.array([6888.89990234375, 340.0950012207031])
SPAN = np.linalg.norm(V)
V /= SPAN
U = np.array([V[1], -V[0]])


class ReliefMesh(Mesh):
    """Orient the visible side of vertical reveals toward the street."""

    def wall(self, a, b, low, high, mat, reach):
        super().wall(b, a, low, high, mat, reach)

    def beam(self, a, b, width, mat, reach, depth=None, ends=False):
        start = len(self.batches[reach])
        super().beam(a, b, width, mat, reach, depth, ends)
        group = self.batches[reach]
        for i in range(start, len(group)):
            points, kind, colour, tag, uv = group[i]
            group[i] = (points[::-1], kind, colour, tag, uv[::-1])


def trim(q):
    """Retire only generic balcony rails, sill and cornice on this facade."""
    d, s = ((q["p"][:, :, ::2].astype(float).mean(1) - ORIGIN) @ np.array([U, V]).T).T
    return (d > -0.23) & (d < 1.0) & (s < 0) & (s > -SPAN)


FAR, MID, CLOSE = 164, 95, 52
RENDER = (21, (222, 209, 185))
RUBBLE = (21, (194, 179, 152))
STONE = (21, (203, 186, 157))
EDGE = (21, (231, 218, 191))
REVEAL = (21, (132, 118, 100))
SHADE = (0, (46, 44, 40))
SASH = (48, (200, 195, 175))
IRON = (43, (47, 49, 48))
PORTAL = (48, (40, 50, 45))
TRIM = (48, (73, 78, 64))
BRASS = (43, (170, 124, 65))
SLATE = (10, (83, 91, 101), 128)


# From the street, s runs left to right, the negative V direction.
def plane(g, x, left, right, bottom, top, material, reach=MID):
    g.quad(
        (x, -left, bottom),
        (x, -right, bottom),
        (x, -right, top),
        (x, -left, top),
        material,
        reach,
    )


def block(g, x, front, left, right, low, high, mat, reach=MID):
    g.box(x, -right, front, -left, low, high, mat, reach, bottom=True)


def arch(g, s, spring, inner, outer, depth, mat, reach, *, reveal=0):
    """The central orders are blind. The other soffits stop at closed doors."""
    for i in range(18):
        t, w = (j * math.pi / 18 for j in (i, i + 1))

        def at(a, r, x=depth):
            return x, -s + math.cos(a) * r, spring + math.sin(a) * r

        if inner:
            g.quad(at(w, inner), at(w, outer), at(t, outer), at(t, inner), mat, reach)
        else:
            g.tri(at(t, 0), at(w, outer), at(t, outer), mat, reach)
        if reveal:
            g.quad(
                at(t, inner, reveal),
                at(w, inner, reveal),
                at(w, inner),
                at(t, inner),
                REVEAL,
                reach,
            )
        if mat == STONE:
            # Solid spandrel behind each arch, including its intrados.
            g.quad(
                at(w, outer),
                (depth, at(w, outer)[1], 16.328),
                (depth, at(t, outer)[1], 16.328),
                at(t, outer),
                RUBBLE,
                reach,
            )


def timber(g, s, w, top, bottom, colour=PORTAL):
    plane(g, 0.071, s - w, s + w, bottom, top, colour, FAR)
    for dx in (-w, 0.0, w):
        block(g, 0.039, 0.087, s + dx - 0.034, s + dx + 0.034, bottom, top, TRIM)
    for sign in (-1, 1):
        m = s + 0.5 * w * sign
        radius = 0.5 * w - 0.112
        for y, h in ((11.72, 0.68), (12.57, top - 12.69)):
            plane(g, 0.079, m - radius, m + radius, y, y + h, TRIM)
            plane(
                g,
                0.086,
                m - radius + 0.041,
                m + radius - 0.041,
                y + 0.051,
                y + h - 0.051,
                colour,
            )
        block(
            g,
            0.058,
            0.126,
            s + sign * 0.115 - 0.017,
            s + sign * 0.115 + 0.017,
            12.37,
            12.66,
            BRASS,
            CLOSE,
        )


def front(g):
    # The roof scan steps up along the two eastern bays. The ridge remains
    # the original IGN mesh. A short slate skirt returns into it.
    block(g, -0.03, 0.038, 0.012, SPAN - 0.012, 11.05, 22.894, RENDER, FAR)
    block(g, -0.03, 0.039, 0.012, 6.495, 22.893, 28.762, RENDER, FAR)
    block(g, 0.03, 0.051, 0.012, SPAN - 0.012, 11.033, 12.248, RUBBLE, FAR)
    for h, f in ((22.794, SPAN), (28.681, 6.52)):
        block(g, 0.012, 0.175, 0.025, f - 0.025, h - 0.243, h - 0.073, STONE, FAR)
        block(g, 0.012, 0.252, 0.021, f - 0.021, h - 0.077, h + 0.036, EDGE, FAR)
        block(g, 0.025, 0.24, 0.025, f - 0.025, h + 0.018, h + 0.079, SLATE, MID)
    g.quad(
        (0.225, -6.507, 22.87),
        (0.225, -23.49, 22.87),
        (0.021, -23.49, 25.53),
        (0.021, -6.507, 25.506),
        SLATE,
        FAR,
    )
    for s in np.arange(6.7, 23.45, 0.671):
        g.beam((0.221, -s, 22.886), (0.026, -s, 25.496), 0.027, IRON, MID)
    for s in (0.32, 6.91, 17.695, SPAN - 0.32):
        block(g, 0.034, 0.104, s - 0.243, s + 0.243, 11.025, 22.584, STONE, FAR)
        for i in range(29):
            y = 11.22 + i * 0.391
            b = 0.203 if i % 2 else 0.261
            block(g, 0.103, 0.152, s - b, s + b, y, y + 0.359, EDGE, MID)

    # Seven window axes and the smaller upper panes. The two left bays
    # continue above the dormers in a taller return.
    for i, s in enumerate((2.02, 4.86, 9.02, 12.30, 15.58, 19.625, 22.035)):
        central = 2 <= i <= 4
        for j, (base, h, x) in enumerate(
            (
                (16.748, 2.45, 0.038),
                (20.302, 1.894, 0.038),
                (23.168, 1.716, 0.257 if i >= 2 else 0.038),
            )
        ):
            dormer = j == 2 and i >= 2
            r = (
                (0.537, 0.479, 0.420)[j]
                if central or dormer
                else (0.634, 0.55, 0.49)[j]
            )
            k = 0.126 if dormer else 0.092
            if dormer:
                block(
                    g,
                    -0.076,
                    x + 0.014,
                    s - r - 0.129,
                    s + r + 0.129,
                    base - 0.083,
                    base + h + 0.101,
                    SLATE,
                    FAR,
                )
                block(
                    g,
                    -0.088,
                    x + 0.188,
                    s - r - 0.181,
                    s + r + 0.181,
                    base + h + 0.100,
                    base + h + 0.164,
                    IRON,
                )
            panel = (34, (76, 86, 88) if (i + j) % 3 else (97, 105, 105), 4)
            plane(g, x + 0.020, s - r, s + r, base, base + h, panel, FAR)
            for sign in (-1, 1):
                f = s + sign * (r + 0.048)
                block(
                    g,
                    x,
                    x + k,
                    f - 0.053,
                    f + 0.053,
                    base - 0.020,
                    base + h + 0.092,
                    EDGE if central else RENDER,
                )
            block(
                g,
                x,
                x + k + 0.022,
                s - r - 0.113,
                s + r + 0.113,
                base + h,
                base + h + 0.12,
                EDGE,
            )
            block(
                g,
                x,
                x + k + 0.064,
                s - r - 0.14,
                s + r + 0.14,
                base - 0.081,
                base,
                STONE,
                FAR,
            )
            if j == 0 and central:
                block(
                    g,
                    x + 0.064,
                    x + 0.202,
                    s - r - 0.142,
                    s + r + 0.142,
                    base + h + 0.085,
                    base + h + 0.158,
                    STONE,
                )
            plane(g, x + 0.035, s - 0.039, s + 0.039, base, base + h, SASH)
            for n in (1, 2):
                y = base + h * n / 3.0
                plane(g, x + 0.032, s - r, s + r, y - 0.019, y + 0.019, SASH, CLOSE)
            if j == 0 and central:
                block(
                    g,
                    x + 0.129,
                    x + 0.174,
                    s - r,
                    s + r,
                    base + 0.188,
                    base + 0.227,
                    IRON,
                    CLOSE,
                )
        if i < 2:
            plane(
                g, 0.057, s - 0.57, s + 0.57, 25.937, 27.934, (34, (81, 89, 84), 4), FAR
            )
            plane(g, 0.074, s - 0.043, s + 0.043, 25.937, 27.934, SASH)
            block(g, 0.038, 0.178, s - 0.658, s + 0.658, 25.851, 25.938, STONE)

    # Lateral carriage entrances, flat lintels and deep returns.
    for s, w in ((3.454, 1.578), (20.811, 1.479)):
        plane(g, 0.059, s - w, s + w, 11.08, 16.051, SHADE, FAR)
        for sign in (-1, 1):
            t = s + (w + 0.087) * sign
            block(g, 0.041, 0.203, t - 0.098, t + 0.098, 11.06, 16.051, STONE, FAR)
        block(g, 0.053, 0.218, s - w - 0.186, s + w + 0.186, 16.029, 16.192, EDGE, FAR)
        plane(g, 0.071, s - w + 0.062, s + w - 0.062, 11.05, 15.015, PORTAL, FAR)
        block(g, 0.073, 0.108, s - 0.018, s + 0.018, 11.07, 15.015, IRON)
        block(g, 0.079, 0.123, s - w, s + w, 14.936, 15.015, IRON)

    # Three archivolts with a shared order of imposts and dentil cornice.
    spring = 14.595
    for i, s in enumerate((9.02, 12.30, 15.58)):
        if i == 1:
            block(g, 0.042, 0.154, s - 1.383, s + 1.383, 11.038, 16.32, STONE, FAR)
            plane(g, 0.163, s - 0.51, s + 0.51, 11.05, 13.741, SHADE, FAR)
            block(g, 0.164, 0.181, s - 0.391, s + 0.391, 11.05, 13.685, PORTAL, MID)
            block(g, 0.176, 0.237, s + 0.283, s + 0.317, 12.351, 12.601, BRASS, CLOSE)
            # A continuous stone surround connects the wicket to its transom.
            for k in (-1, 1):
                at = s + 0.573 * k
                block(g, 0.153, 0.218, at - 0.071, at + 0.071, 11.052, spring, EDGE)
            block(g, 0.147, 0.229, s - 0.676, s + 0.676, 13.719, 13.828, EDGE)
            block(g, 0.163, 0.189, s - 0.477, s + 0.477, 13.863, spring - 0.067, RUBBLE)
            block(
                g,
                0.165,
                0.221,
                s - 0.596,
                s + 0.596,
                spring - 0.068,
                spring - 0.005,
                TRIM,
            )
            arch(g, s, spring, 0, 0.574, 0.166, SHADE, FAR)
            arch(g, s, spring, 0.574, 0.647, 0.225, EDGE, MID, reveal=0.16)
        else:
            # Closed fanlights with radial ironwork and a bronze boss.
            arch(g, s, spring, 0, 1.384, 0.063, SHADE, FAR)
            plane(g, 0.058, s - 1.384, s + 1.384, 11.049, spring, SHADE, FAR)
            if i == 2:
                timber(g, s, 1.33, spring - 0.032, 11.05)
            else:
                plane(
                    g,
                    0.069,
                    s - 1.351,
                    s + 1.351,
                    11.044,
                    spring - 0.031,
                    (34, (72, 83, 81), 4),
                    FAR,
                )
                for f in (-1.24, -0.492, 0.492, 1.24):
                    block(
                        g,
                        0.07,
                        0.139,
                        s + f - 0.037,
                        s + f + 0.037,
                        11.043,
                        spring,
                        IRON,
                    )
                block(
                    g,
                    0.073,
                    0.155,
                    s - 1.34,
                    s + 1.34,
                    13.977,
                    14.090,
                    (48, (113, 123, 112)),
                )
            for a in np.linspace(0.225, math.pi - 0.225, 7):
                g.beam(
                    (0.105, -s, spring),
                    (0.105, -s + 1.346 * math.cos(a), spring + 1.346 * math.sin(a)),
                    0.043,
                    TRIM,
                    MID,
                )
            arch(g, s, spring, 0.491, 0.553, 0.131, TRIM, MID)
            arch(g, s, spring, 0, 0.158, 0.147, BRASS, CLOSE)
            block(
                g,
                0.066,
                0.129,
                s - 1.378,
                s + 1.378,
                spring - 0.055,
                spring + 0.012,
                TRIM,
            )
        arch(g, s, spring, 1.38, 1.637, 0.205, STONE, FAR, reveal=0.055)
        arch(g, s, spring, 1.393, 1.456, 0.253, EDGE, MID)
        arch(g, s, spring, 1.533, 1.568, 0.224, REVEAL, MID)
        arch(g, s, spring, 1.570, 1.625, 0.241, EDGE, MID)
    for s in (7.38, 10.66, 13.94, 17.22):
        block(g, 0.032, 0.207, s - 0.26, s + 0.26, 11.04, spring, STONE, FAR)
        block(g, 0.045, 0.254, s - 0.289, s + 0.289, 11.08, 12.223, RUBBLE)
        for y, w, h in (
            (14.327, 0.281, 0.079),
            (14.408, 0.318, 0.118),
            (14.52, 0.352, 0.097),
        ):
            block(g, 0.063, 0.056 + w * 0.75, s - w, s + w, y, y + h, EDGE)
    for y0, y1, depth, w, mat in (
        (16.316, 16.438, 0.254, 5.247, STONE),
        (16.438, 16.529, 0.317, 5.29, EDGE),
        (16.528, 16.590, 0.36, 5.338, STONE),
    ):
        block(g, 0.032, depth, 12.3 - w, 12.3 + w, y0, y1, mat, FAR)
    for s in np.linspace(7.21, 17.39, 44):
        block(g, 0.202, 0.289, s - 0.063, s + 0.063, 16.207, 16.346, EDGE, CLOSE)
    block(g, 0.058, 0.232, 16.67, 17.211, 15.90, 16.172, (0, (35, 57, 84)), MID)
    inscription(
        g,
        lambda t, d, h: (d, -16.94 - t, h),
        "100",
        15.966,
        0.245,
        0.032,
        (0, (230, 226, 194)),
        CLOSE,
    )
    for s in (0.751, 22.94):
        g.post((0.205, -s), 0.058, 11.11, 22.766, IRON, MID, 7)
        for y in (12.52, 16.61, 19.70, 22.42):
            g.post((0.205, -s), 0.072, y, y + 0.057, TRIM, CLOSE, 7)


def garden(g, site):
    """Two courts in the same frame; (d, s) are positive inwards and west."""
    rng = np.random.default_rng(744100)
    sprouts = np.random.default_rng(744106)
    paving = (36, (167, 156, 140), 2)
    bark = (48, (89, 72, 53))
    soil = (31, (99, 116, 56), 22)
    hues = (
        (67, 96, 55),
        (89, 116, 54),
        (88, 105, 47),
        (56, 92, 62),
        (105, 127, 63),
        (96, 121, 68),
        (67, 104, 57),
        (77, 108, 58),
    )

    def ground(d, s):
        return float(site.ground.height(*(ORIGIN - d * U - s * V)))

    # Clip each paving/planting patch to the actual packed terrain faces.
    # A bilinear grid here leaves a triangular hole at the western wall.
    corners = np.array(
        [ORIGIN, ORIGIN - 53 * U, ORIGIN - 24 * V, ORIGIN - 53 * U - 24 * V]
    )
    cells = np.floor(corners / 128).astype(int)
    triangles = []
    for i in range(cells[:, 0].min(), cells[:, 0].max() + 1):
        for j in range(cells[:, 1].min(), cells[:, 1].max() + 1):
            a, b, c, _ = site.ground.by_cell[i, j]
            tris = np.stack([a, a + b, a + c], axis=1)
            local = (ORIGIN - tris[:, :, ::2]) @ np.array([U, V]).T
            use = (
                (local[:, :, 0].min(1) < 54)
                & (local[:, :, 0].max(1) > 4)
                & (local[:, :, 1].min(1) < 24)
                & (local[:, :, 1].max(1) > -1)
            )
            triangles.extend(sh.polygons(local[use]))

    def pad(d0, d1, s0, s1, level, mat):
        patch = sh.box(d0, s0, d1, s1)
        for tri in triangles:
            face = tri.intersection(patch)
            if face.area < 1.0e-5:
                continue
            if sh.is_ccw(face.exterior):
                face = sh.reverse(face)
            pts = [
                (-d, -s, ground(d, s) + level)
                for d, s in list(face.exterior.coords)[:-1]
            ]
            for a, b in pairwise(pts[1:]):
                g.tri(pts[0], a, b, mat, MID, uv=(pts[0][:2], a[:2], b[:2]))
            for a, b in zip(pts, pts[1:] + pts[:1]):
                if not any(
                    abs(a[k] + edge) < 0.0001 and abs(b[k] + edge) < 0.0001
                    for k, edge in ((0, d0), (0, d1), (1, s0), (1, s1))
                ):
                    continue
                g.quad(a, b, (*b[:2], b[2] - 0.26), (*a[:2], a[2] - 0.26), RUBBLE, MID)

    def bed(d0, d1, s0, s1):
        pad(d0, d1, s0, s1, 0.181, soil)
        for a, b, c, d in (
            (d0, d1, s0, s0),
            (d1, d1, s0, s1),
            (d1, d0, s1, s1),
            (d0, d0, s1, s0),
        ):
            pts = np.linspace([a, c], [b, d], 2 + int(math.hypot(a - b, c - d) / 1.2))
            g.strips(
                [(-f, -h, ground(f, h) + 0.173) for f, h in pts],
                0.132,
                STONE,
                MID,
                0.202,
            )

    def crown(d, s, h, r, ry, colour, reach):
        """Asymmetric lobes with lighter tips. No view-dependent sprites."""
        phase = float(rng.uniform(0, math.tau))

        def leaf(tint):
            return 31, tuple(int(v * tint) for v in colour), 23

        foot = (-d, -s, h - ry)
        tip = (-d + 0.119 * r, -s - 0.09 * r, h + ry)
        base = []
        cap = []
        for i in range(6):
            a = phase + i * math.tau / 6
            f = r * rng.uniform(0.78, 1.08)
            base.append(
                (
                    -d + f * math.cos(a),
                    -s + f * math.sin(a),
                    h - ry * rng.uniform(0.12, 0.56),
                )
            )
            cap.append(
                (
                    -d + 0.79 * f * math.cos(a + 0.27),
                    -s + 0.79 * f * math.sin(a + 0.27),
                    h + ry * rng.uniform(0.29, 0.72),
                )
            )
        for i in range(6):
            g.tri(foot, base[i - 1], base[i], leaf(0.79), reach)
            g.quad(
                base[i],
                base[i - 1],
                cap[i - 1],
                cap[i],
                leaf(rng.uniform(0.89, 1.06)),
                reach,
            )
            g.tri(tip, cap[i], cap[i - 1], leaf(rng.uniform(1.05, 1.22)), reach)
            # Uneven sprays on the silhouette. Anchoring both facets to
            # the same edge prevents isolated floating leaves as LODs change.
            if reach == CLOSE or (reach == MID and i % 2 == 0):
                a = phase + i * math.tau / 6 + sprouts.uniform(-0.45, -0.03)
                f = r * sprouts.uniform(0.96, 1.32)
                t = (
                    -d + f * math.cos(a),
                    -s + f * math.sin(a),
                    h + ry * sprouts.uniform(0.1, 0.66),
                )
                g.tri(cap[i], cap[i - 1], t, leaf(sprouts.uniform(1.07, 1.27)), CLOSE)
                g.tri(
                    cap[i - 1], base[i - 1], t, leaf(sprouts.uniform(0.82, 1.01)), CLOSE
                )

    def tree(d, s, height, rad, j):
        y = ground(d, s)
        a = (-d, -s, y - 0.147)
        b = (-d + 0.052 * rad, -s - 0.078 * rad, y + 0.37 * height)
        c = (-d - 0.103 * rad, -s + 0.076 * rad, y + 0.76 * height)
        g.beam(a, b, 0.043 * height, bark, FAR)
        g.beam(b, c, 0.031 * height, bark, FAR)
        crown(d, s, y + 0.71 * height, 0.85 * rad, 0.283 * height, hues[j], FAR)
        for i in range(7):
            angle = math.tau * 0.38197 * i + 0.64 * j
            z = 0.51 + i * 0.047
            r = rad * (0.68 - 0.041 * i)
            u, v = d + r * math.cos(angle), s + r * math.sin(angle)
            tip = (-u, -v, y + height * z)
            fork = tuple(np.array(b) + ((np.array(c) - b) * (0.046 * i)))
            g.beam(fork, tip, 0.019 * height, bark, MID)
            crown(u, v, tip[2], 0.54 * rad, 0.168 * height, hues[(i + 2 * j) % 8], MID)
            for k in range(3):
                t = angle + 0.67 * (k - 1)
                crown(
                    u + 0.386 * rad * math.cos(t),
                    v + 0.386 * rad * math.sin(t),
                    tip[2] + height * rng.uniform(-0.041, 0.132),
                    0.27 * rad,
                    0.103 * height,
                    hues[(i + 3 * j + k) % 8],
                    CLOSE,
                )

    def banc(d, s):
        y = ground(d, s)
        seat = (48, (129, 93, 61))
        for t in (s - 0.665, s + 0.665):
            for x in (d - 0.196, d + 0.196):
                g.beam((-x, -t, y - 0.17), (-x, -t, y + 0.479), 0.062, IRON, MID)
            g.beam(
                (-d + 0.196, -t, y + 0.351),
                (-d - 0.286, -t, y + 0.351),
                0.076,
                IRON,
                MID,
            )
            g.beam(
                (-d - 0.196, -t, y + 0.383),
                (-d - 0.296, -t, y + 1.031),
                0.055,
                IRON,
                MID,
            )
        for x in (-0.185, 0, 0.185):
            block(
                g,
                -d + x - 0.084,
                -d + x + 0.084,
                s - 0.923,
                s + 0.923,
                y + 0.459,
                y + 0.511,
                seat,
            )
        for h in (0.699, 0.897):
            block(
                g,
                -d - 0.252,
                -d - 0.181,
                s - 0.923,
                s + 0.923,
                y + h,
                y + h + 0.157,
                seat,
            )

    # Potted shrubs and a few small blooms against the western workshop.
    def pot(d, s, j):
        y = ground(d, s)
        clay = (21, (169, 96, 59))
        g.post((-d, -s), 0.246, y - 0.133, y + 0.539, clay, MID, 8)
        g.post((-d, -s), 0.282, y + 0.438, y + 0.558, clay, CLOSE, 8)
        crown(d, s, y + 0.801, 0.412, 0.398, hues[j], MID)
        for i in range(5):
            phi = math.tau * i / 5.0
            u = d + 0.246 * math.cos(phi)
            v = s + 0.246 * math.sin(phi)
            shade = (0, (163, 71, 82) if i % 2 else (221, 176, 139))
            for k in range(4):
                a = i + 0.5 * k * math.pi
                g.tri(
                    (-u, -v, y + 1.049),
                    (
                        -u + 0.069 * math.cos(a - 0.648),
                        -v + 0.069 * math.sin(a - 0.648),
                        y + 1.159,
                    ),
                    (
                        -u + 0.067 * math.cos(a + 0.648),
                        -v + 0.067 * math.sin(a + 0.648),
                        y + 1.157,
                    ),
                    shade,
                    CLOSE,
                )

    # The eaves at the ends of the long court sit on slightly oblique walls.
    for d0, s0, d1, s1, side, levels, datum, pitch, count in (
        (5.51, 23.24, 5.73, 7.21, 1, 4, 11.93, 3.53, 6),
        (31.36, 6.67, 31.53, 21.57, -1, 4, 11.86, 3.39, 6),
    ):

        def wall(s, d0=d0, d1=d1, s0=s0, s1=s1):
            return d0 + (d1 - d0) * (s - s0) / (s1 - s0)

        for j in range(count):
            s = s0 + (s1 - s0) * (j + 0.5) / count
            if not 7.24 < s < 17.45:
                continue
            d = wall(s)
            for f in range(1, levels):
                y = datum + pitch * (f + 0.162)
                start = -d + 0.038 * side
                end = -d - 0.143 * side
                block(
                    g,
                    min(start, end),
                    max(start, end),
                    s - 0.717,
                    s + 0.717,
                    y - 0.117,
                    y,
                    STONE,
                    CLOSE,
                )
        # Limestone backing to the door cuts off partial procedural panes.
        for k in (-1, 1):
            s = 12.3 + k * 1.65
            d = wall(s)
            start = -d + 0.028 * side
            end = -d - 0.041 * side
            block(
                g,
                min(start, end),
                max(start, end),
                s - 0.486,
                s + 0.486,
                11.31,
                15.29,
                STONE,
                MID,
            )
        for s in (7.66, 16.54):
            d = wall(s) + side * 0.109
            g.post((-d, -s), 0.055, 11.15, 24.98, (10, (94, 101, 104), 128), MID, 7)
            for h in (12.27, 15.46, 18.75, 22.35):
                g.post((-d, -s), 0.074, h, h + 0.079, IRON, CLOSE, 8)
    pad(5.41, 31.54, 6.53, 17.94, 0.042, paving)
    bed(10.47, 22.55, 10.66, 14.894)
    banc(30.42, 14.71)
    banc(30.42, 9.91)
    for i, d in enumerate((7.54, 10.02, 16.0, 23.64, 28.34)):
        pot(d, 17.45 - d * 0.045, i)
    tree(13.71, 13.04, 3.126, 1.876, 1)
    tree(20.37, 12.23, 3.412, 1.607, 3)
    # The scan shows an empty cross passage at the foot of the west wing.
    # The second court rises toward the eastern elevation.
    pad(43.01, 52.82, -0.006, 16.94, 0.047, paving)
    bed(46.256, 51.135, 1.31, 7.53)
    bed(44.10, 51.04, 10.72, 16.76)
    for d, s, h, r, i in (
        (47.66, 4.27, 5.51, 2.1, 3),
        (49.43, 2.92, 4.93, 1.54, 2),
        (46.66, 7, 5.28, 1.806, 1),
        (48.95, 13.80, 9.12, 2.802, 0),
        (45.54, 12.35, 5.96, 1.72, 5),
        (46.92, 16.07, 5.347, 1.838, 3),
    ):
        tree(d, s, h, r, i)
    for d0, d1, s0, s1, n in (
        (11, 22, 11.3, 14.25, 28),
        (46.9, 50.57, 2, 7.07, 13),
        (44.7, 50.5, 11.13, 16.16, 19),
    ):
        for i in range(n):
            d = rng.uniform(d0, d1)
            s = rng.uniform(s0, s1)
            h = ground(d, s)
            crown(d, s, h + 0.37, 0.51, 0.42, hues[i % 8], MID)
            crown(d + 0.15, s + 0.09, h + 0.549, 0.382, 0.372, hues[(i + 3) % 8], CLOSE)
    # The high returns against the projecting stair are too close to the
    # stone to resolve as a free-standing tree. Use a narrow climbing vine.
    prev = (-19.95, -8.86, 11.67)
    for i in range(24):
        h = 12.19 + 0.45 * i
        d = 19.921 + 0.047 * math.sin(i * 0.48)
        s = 8.363 + 0.511 * math.cos(i * 0.39)
        g.beam(prev, (-d, -s, h), 0.054, bark, MID)
        prev = (-d, -s, h)
        f = rng.uniform(0.28, 0.473)
        crown(d, s, h, f, 0.611, hues[i % 8], MID)
        if i % 4 != 3:
            side = 1 if i % 3 == 0 else -1
            shoot = np.clip(s + side * rng.uniform(0.296, 0.576), 7.14, 8.94)
            crown(d - 0.025, shoot, h + 0.165, 0.253, 0.433, hues[(i + 2) % 8], CLOSE)
    # Low ground-floor surrounds on the two cross-buildings, clear of the
    # existing procedural panes on the upper floors. Both doors stay shut.
    for d, sign in ((5.70, -1), (31.20, 1)):
        s = 12.30

        def lintel(x0, x1, l, r, b, t, m, d=d, sign=sign):
            a = -d + x0 * sign
            b0 = -d + x1 * sign
            block(g, min(a, b0), max(a, b0), l, r, b, t, m)

        y = ground(d, s)
        lintel(-0.342, 0.244, s - 1.144, s + 1.144, y - 0.127, y + 2.848, PORTAL)
        for shift in (-1.173, 1.173):
            lintel(
                -0.351,
                0.318,
                s + shift - 0.098,
                s + shift + 0.098,
                y - 0.133,
                y + 2.86,
                STONE,
            )
        lintel(-0.361, 0.364, s - 1.322, s + 1.322, y + 2.845, y + 3.03, EDGE)
        lintel(0.224, 0.274, s - 0.04, s + 0.04, y - 0.019, y + 2.854, TRIM)
        for sign_s in (-1, 1):
            mid = s + 0.54 * sign_s
            lintel(
                0.241,
                0.262,
                mid - 0.405,
                mid + 0.405,
                y + 1.016,
                y + 2.648,
                (19, (64, 81, 77)),
            )
            lintel(0.252, 0.298, mid - 0.410, mid + 0.410, y + 1.875, y + 1.939, TRIM)
            lintel(0.251, 0.279, mid - 0.031, mid + 0.031, y + 1.008, y + 2.671, TRIM)
    for s in (9.74, 14.85):
        pot(6.375, s, 5)


def build(site, catalog, folder):
    g = ReliefMesh(lambda p: p)
    front(g)
    garden(g, site)
    catalog.add(
        g, ORIGIN, U, V, 0.0, "Rue de Charonne", 12193048757, "Madeleine de Traisnel"
    )
