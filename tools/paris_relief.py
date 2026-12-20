"""Cook the Paris ground surface from IGN MNT and surface-road transects.

Heights in metres above the Seine. The WMS pixels represent *centres*, not
the north-west corners used by the integer mesh. No runtime dependencies.
"""

import json

import numpy as np
from paris_fetch import DATA, E, N
from scipy import ndimage as ndi


def road_samples(offset, datum, shape):
    """One station per metre. Never project a tunnel or a bridge onto the MNT."""
    seen = set()
    rows = []
    for path in sorted(DATA.glob("troncon_de_route-*.geojson")):
        for f in json.loads(path.read_bytes())["features"]:
            p, line = f["properties"], f["geometry"]
            if (
                f["id"] in seen
                or p["position_par_rapport_au_sol"] != "0"
                or p["fictif"]
                or line["type"] != "LineString"
                or p["nature"]
                not in (
                    "Route à 1 chaussée",
                    "Route à 2 chaussées",
                    "Rond-point",
                    "Bretelle",
                )
            ):
                continue
            seen.add(f["id"])
            xyz = np.asarray(line["coordinates"], float)
            if xyz.shape[1] != 3:
                continue
            xyz[xyz[:, 2] <= -1000, 2] = np.nan
            xyz = (xyz - [E, N, datum]) * [1, -1, 1]
            xyz[:, :2] += offset - 0.5
            d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(xyz[:, :2], axis=0), axis=1))]
            t = np.arange(0.5, d[-1])
            if not len(t):
                continue
            x, z, y = [np.interp(t, d, a) for a in xyz.T]
            ok = (x >= 0) & (x <= shape[1] - 1) & (z >= 0) & (z <= shape[0] - 1)
            if not ok.any():
                continue
            width = max(3.6, min(14, p["largeur_de_chaussee"] or 4))
            rows.append(
                np.column_stack((x, z, y, t * 0 + width / 2, t * 0 + len(rows)))[ok]
            )
    return np.concatenate(rows).astype("f")


def profiles(samples, mnt):
    """Keep local grades. Repair short excursions bracketed by stable approaches."""
    x, z, bd, _, road = samples.T
    mid = ndi.map_coordinates(mnt, (z, x), order=1, mode="nearest")
    # Use symmetric pairs on the SAME road, discarding changes of grade.
    # Require that the interpolated grade also agrees better with BD TOPO.
    target = mid.copy()
    for radius in (4, 8, 14, 22, 32):
        i = np.arange(radius, len(mid) - radius)
        a, b = i - radius, i + radius
        grade = (mid[a] + mid[b]) * 0.5
        use = (
            (road[a] == road[b])
            & (abs(mid[a] - mid[b]) < 0.16 * radius + 0.2)
            & (abs(mid[i] - grade) > 0.55)
            & (abs(bd[i] - mid[i]) > 1.65)
            & (abs(bd[i] - grade) < 1.65)
            & (abs(bd[i] - grade) + 0.8 < abs(bd[i] - mid[i]))
            & (target[i] == mid[i])
        )
        target[i[use]] = grade[use]
    # Remove sub-metre jitter without filtering across junctions.
    a, b = np.roll(target, 1), np.roll(target, -1)
    return np.where(
        (np.roll(road, 1) == road) & (road == np.roll(road, -1)) & (abs(a - b) < 0.35),
        0.25 * (a + 2 * target + b),
        target,
    )


def pavement(ground, offset, datum):
    """Feather towards the nearest road axis, preserving normal crossfall."""
    samples = road_samples(offset, datum, ground.shape)
    x, z, bd, radius, _ = samples.T
    original = ndi.map_coordinates(ground, (z, x), order=1, mode="nearest")
    repair_outliers(ground, offset)
    h = profiles(samples, ground)
    # A narrow cutting (e.g. rue Lecourbe) can look like an isolated pit.
    # Preserve the measured centreline wherever the survey corroborates it.
    confirmed = (abs(original - bd) < 0.75) & (abs(h - bd) > abs(original - bd) + 0.15)
    h[confirmed] = original[confirmed]
    seeds = np.zeros(ground.shape, np.int32)
    seeds[np.rint(z).astype(int), np.rint(x).astype(int)] = np.arange(1, len(x) + 1)
    road = np.zeros_like(ground, dtype=bool)
    # 12 m halo exceeds the widest corridor. Chunk the distance transform
    # to avoid allocating kilometre-scale arrays of doubles and indices.
    for j in range(0, len(ground), 512):
        for i in range(0, ground.shape[1], 512):
            u, v = max(0, i - 12), max(0, j - 12)
            sub = seeds[v : j + 524, u : i + 524]
            if not sub.any():
                continue
            idx = ndi.distance_transform_edt(
                sub == 0, return_distances=False, return_indices=True
            )
            tile = np.s_[j : j + 512, i : i + 512]
            local = np.s_[j - v : j - v + 512, i - u : i - u + 512]
            nearest = sub[idx[0][local], idx[1][local]] - 1
            r, c = np.indices(nearest.shape)
            dist = np.hypot(x[nearest] - i - c, z[nearest] - j - r)
            inside = dist < radius[nearest] + 1.8
            road[tile] = inside
            k = nearest[inside]
            d = dist[inside]
            w = np.clip((radius[k] + 1.8 - d) / 1.8, 0, 1)
            current = ground[tile][inside]
            diff = h[k] - current
            # At ambiguous grades the MNT wins. A lower quay must never be
            # dragged up to a higher parallel street solely by proximity.
            valid = (abs(h[k] - samples[k, 2]) < 1.75) | (abs(diff) < 0.45)
            excess = np.maximum(0, abs(diff) - (0.035 + 0.038 * d))
            ground[tile][inside] = (
                current + w * w * (3 - 2 * w) * np.sign(diff) * excess * valid
            )
    # Allée du Capitaine-Dronne borders a steep cut at Montparnasse.
    # Use the intact upper rim 2 m east of the axis instead of averaging
    # returns from the service level 11 m below. Retain the lower level.
    i, j = offset + [1987, 1942]
    dz, dx = np.mgrid[-160:9, -9:130] + 0.5
    along = 0.613 * dx - 0.790 * dz
    across = 0.790 * dx + 0.613 * dz
    patch = ground[j - 160 : j + 9, i - 9 : i + 130]
    upper = ndi.map_coordinates(
        ground,
        (j - 0.790 * along + 1.23 - 0.5, i + 0.613 * along + 1.58 - 0.5),
        order=1,
    )
    w = (
        np.clip((3.9 - abs(across)) / 1.1, 0, 1)
        * np.clip((along - 11) / 6, 0, 1)
        * np.clip((190 - along) / 6, 0, 1)
    )
    patch += w * np.maximum(0, upper - patch)
    return road


def nodes(ground, road):
    """Global error test at 1/2/4/8 m. Both sides of a tile use identical
    vertices at every shared edge, even where an embankment cuts a seam.
    """
    y = ndi.uniform_filter(
        np.pad(ground, ((0, 1), (0, 1)), mode="edge"), 2, mode="nearest"
    )
    keep = np.zeros_like(y, dtype=bool)
    keep[::16, ::16] = True
    keep[::128, ::4] = True
    keep[::4, ::128] = True
    for s, tol in [(1, 0.8), (2, 0.52), (4, 0.32), (8, 0.25)]:
        a = y[::s, ::s]
        want = keep[::s, ::s]
        err = np.zeros_like(a)
        err[1::2, ::2] = abs(a[1::2, ::2] - (a[2::2, ::2] + a[:-1:2, ::2]) * 0.5)
        err[::2, 1::2] = abs(a[::2, 1::2] - (a[::2, 2::2] + a[::2, :-1:2]) * 0.5)
        left = (a[:-1:2, :-1:2] + a[2::2, 2::2]) * 0.5
        right = (a[2::2, :-1:2] + a[:-1:2, 2::2]) * 0.5
        err[1::2, 1::2] = np.maximum(
            abs(a[1::2, 1::2] - left), abs(a[1::2, 1::2] - right)
        )
        err[:-1, :-1][road[::s, ::s]] *= 2.15
        want |= err > tol
        # Keep parent corners so a narrow ridge cannot be connected to
        # a distant point on the wrong side of a retaining wall.
        want[::2, ::2] |= ndi.maximum_filter(want, 3)[::2, ::2]
    return y, keep


def repair_outliers(ground, offset):
    """Fill local survey gaps, with grades fitted on the surrounding surface."""
    # Only reject outliers on the flagged side of the fitted plane. Bathymetry,
    # wells in courtyards and temporary works are not through roads. Bounds
    # were checked against IGN BD ORTHO and cross sections of the MNT.
    for x, z, r, sign in [
        (5514, 1503, 13, -1),  # Valhubert
        (-506, -2350, 43, -1),  # Maillot, station works
        (-580, -2388, 32, -1),
        (1064, -1996, 14, -1),  # Friedland
        (2088, 1255, 25, -1),  # Montparnasse
        (3007, -107, 20, -1),  # Allent
        (3661, -697, 13, -1),  # Croix des Petits-Champs
        (-458, -1105, 24, 1),  # Saint-Didier, roof returns in bare terrain
        (-547, -1148, 16, 1),
    ]:
        i, j = offset + [x, z]
        p = ground[j - r : j + r, i - r : i + r]
        a, b = np.mgrid[-r:r, -r:r] + 0.5
        d = np.hypot(a, b)
        rim = (d > r * 0.73) & (d < r)
        A = np.stack((a, b, np.ones_like(a)), axis=2)
        fit = np.array([0.0, 0.0, np.median(p[rim])])
        for _ in range(3):
            ok = rim & (abs(p - A @ fit) < 1.1)
            if ok.sum() < 30:
                break
            fit = np.linalg.lstsq(A[ok], p[ok], rcond=None)[0]
        delta = A @ fit - p
        p += (
            delta
            * np.clip((-sign * delta - 0.12) / 0.5, 0, 1)
            * np.clip((r - d) / 3, 0, 1)
        )
    # A true slope or a long retaining wall has support on at least one
    # side. Only remove peaks/pits cut off in both horizontal directions.
    for f, g in [
        (ndi.maximum_filter, ndi.minimum_filter),
        (ndi.minimum_filter, ndi.maximum_filter),
    ]:
        delta = g(f(ground, 5), 5) - ground
        ground += delta * np.clip((abs(delta) - 0.3) / 0.65, 0, 1)


def lower_quays(ground, surveyed, offset):
    """Preserve the two towpaths below upper road approaches."""
    # Grenelle. The carriageway above the low road is separate geometry.
    # Return to the measured MNT rather than extrapolating the high road.
    x, z = offset + [-634, 811]
    section = np.s_[z - 25 : z + 25, x - 25 : x + 25]
    dz, dx = np.mgrid[-25:25, -25:25] + 0.5
    u, v = np.array([162, 158]) / np.hypot(162, 158)
    s = (dx + 171) * u + (dz + 167) * v
    cross = (dx + 171) * v - (dz + 167) * u
    weight = np.clip((9 - abs(s - 236)) / 2, 0, 1) * np.clip(
        (18 - abs(cross)) / 4, 0, 1
    )
    ground[section] += weight * (surveyed[section] - ground[section])
    # Pont Neuf. Class 2 returns stop beneath the masonry. Bridge the
    # blind area with the grades measured at each portal (2.38 and 2.44 m).
    x, z = offset + [3846, -133]
    dz, dx = np.mgrid[-24:24, -24:24] + 0.04
    dx += 0.47
    along = 0.94868 * dx + 0.31623 * dz
    across = 0.31623 * dx - 0.94868 * dz
    low = 2.41 + 0.0025 * along + 0.017 * across
    w = np.clip((20 - abs(along)) / 3, 0, 1) * np.clip((4.8 - abs(across)) / 1.3, 0, 1)
    patch = ground[z - 24 : z + 24, x - 24 : x + 24]
    patch += w * (low - patch)
