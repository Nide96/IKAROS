"""Paris 1er. Terrasse des Feuillants, Saint-Honoré et raccords de sol des Halles."""

import numpy as np
import shapely as sh
from paris_berges92 import girths, lift_crown
from paris_guichets_sol import boundary, recut
from paris_halles import ROOT, nearby
from paris_halles_mesh import Mesh
from paris_hallespie import Ground
from paris_verdun94 import grille


def crowns(patch):
    # At Saint-Honoré the young municipal trees have known girths. Retain the
    # roots and colours. At the Feuillants the heights come from HD LiDAR.
    inventory = girths()
    for box, groups, planted in [
        (
            (3118, -1157, 3133, -1148),
            {41859: [(3130.95, -1150.587, 5.18)], 42982: [(3120.056, -1154.274, 5.77)]},
            True,
        ),
        (
            (3051, -753, 3071, -742),
            {43983: [(3053.5, -750.5, 6.54), (3068.5, -743.5, 6.55)]},
            False,
        ),
    ]:
        blocks = list(nearby(ROOT, box, include_relief=False))
        ground = Ground(
            [patch.terrain(i, s, b, m)[2] for i, l, _, s, b, m in blocks if l == 0]
        )
        g = Mesh(np.asarray)
        for i, layer, detail, size, _, original in blocks:
            if i not in groups:
                continue
            if layer != 3:
                raise ValueError("Check tree group")
            m = original.copy()
            for x, z, h in groups.pop(i):
                (j,) = np.flatnonzero(
                    np.linalg.norm(m[:, [0, 2]] - (x, z), axis=-1) < 0.01
                )
                row = m[j]
                if int(row[8]) != 7:
                    raise ValueError("Unexpected crown")
                lift_crown(g, row, ground(x, z), h, inventory, clearance=2.63)
                if planted:
                    grille(g, ground, (x, z), 0.22)
            patch.replace(i, len(m), size, layer, detail, m)
        if groups:
            raise ValueError(groups)
        patch.add(g)


class Supervielle:
    # Ease the abrupt 50 cm step between the garden and the street. Every
    # cut shares the former surface at the edge of the work area.
    origin = np.array([3998.44, -524.58])
    extent = sh.Point(origin).buffer(6, quad_segs=8)
    edges = sh.union_all(
        [
            sh.Point(3998.44, -524.58).buffer(r, quad_segs=8).boundary
            for r in (1, 2.4, 3.8, 5.1, 6)
        ]
    )

    def profile(self, coords, y):
        x, z = (coords - self.origin).T
        r = np.hypot(x, z)
        weight = np.clip((5.95 - r) / 3.75, 0, 1)
        return y + weight * (8.55 + x * 0.047 - z * 0.074 - y)

    def label(self, coords, mesh):
        pass


def rambuteau(patch):
    # North edge of the Forum. The duplicated vertices on the paving seam
    # carry two different elevations. Match both sides across the tile seam.
    seam = [
        (4124.5005, -634.2396),
        (4158.317, -622.209),
        (4173.492, -616.8101),
        (4224.0, -598.8413),
        (4230.022, -596.699),
    ]
    before, after = [], []
    for i, layer, _, size, box, mesh in nearby(
        ROOT, (4118, -635, 4240, -590), include_relief=False
    ):
        if layer or i not in (1776, 1777):
            continue
        size, _, old = patch.terrain(i, size, box, mesh)
        m = old.copy()
        p = m["p"]
        for x, z in seam:
            if not box[0] <= x <= box[3]:
                continue
            hit = np.linalg.norm(p[:, :, ::2] - (x, z), axis=-1) < 0.005
            heights = np.unique(p[:, :, 1][hit])
            if len(heights) != 2 or not 0.30 < np.ptp(heights) < 0.45:
                raise ValueError(f"Check pavement levels at {x},{z}")
            p[:, :, 1][hit] = heights[0] + 0.025
        # Two narrow strips connect the lip to the broad upper apron. Rotate
        # them together, otherwise the removed step becomes a 30% ramp.
        x, h, z = p.transpose(2, 0, 1)
        v = (z + 616.81 - 0.35577 * (x - 4173.492)) * 0.942
        strip = (x > 4115) & (x < 4276) & (v > 0.01) & (v < 1.41) & (h > 8.5)
        h[strip] = (
            np.interp(
                x[strip],
                [4115.1, 4124.5, 4158.317, 4173.492, 4224.0, 4230.022],
                [8.878, 8.887, 8.832, 8.807, 8.725, 8.715],
            )
            + 0.119 * v[strip]
        )
        sel = np.any(p[:, :, 1] != old["p"][:, :, 1], axis=1)
        a, b, c = p[sel].astype(float).transpose(1, 0, 2)
        n = np.cross(b - a, c - a)
        if (n[:, 1] <= 0).any():
            raise ValueError("Check pavement winding")
        m["n"][sel] = np.rint(127 * n / np.linalg.norm(n, axis=1)[:, None])[:, None]
        before.append(old)
        after.append(m)
        patch.replace(i, len(old), size, 0, 0, m)
    # Six previously open sections now have the same XYZ on both sides.
    if (
        len(boundary(np.concatenate(before))) - len(boundary(np.concatenate(after)))
        != 12
    ):
        raise ValueError("Unsealed Rambuteau pavement")


def apply(patch):
    crowns(patch)
    rambuteau(patch)
    recut(
        ROOT,
        patch,
        Supervielle(),
        np.asarray,
        np.asarray,
        "Supervielle",
        materials=(5, 36),
    )
