"""Local corrections to the Paris DEM and building extrusions, in game metres."""

import numpy as np

# These BD TOPO polygons are the pedestals, not occupied buildings. Their
# equivalents are already in the near and far place-de-la-concorde-obelisk GLBs.
# Centres below are measured from the obelisk and the two circular water meshes.
CONCORDE = {
    "BATIMENT0000000245198908": (2297.91, -941.40),
    "BATIMENT0000000245198909": (2326.01, -998.55),
    "BATIMENT0000000245160041": (2269.65, -884.11),
}


def replaced_monument(props, center):
    """Keep the original occupancy and random draws, skip only duplicate walls."""
    location = CONCORDE.get(props["cleabs"])
    return (
        location is not None
        and props["nature"] == "Monument"
        and np.linalg.norm(center - location) < 1.0
    )


def level_concorde(ground, offset):
    """Seat the three plinths on the same datum used by fitted()."""
    origin = CONCORDE["BATIMENT0000000245198908"]
    col, row = np.rint(offset + origin).astype(int)
    floor = np.median(ground[row - 30 : row + 30, col - 30 : col + 30])
    # A 7 m basin plus a terrain triangle's reach on the 8 m grid. The
    # surrounding street keeps its surveyed gradient beyond the 5 m blend.
    dz, dx = np.ogrid[-25:26, -25:26]
    t = np.clip((25.0 - np.hypot(dx, dz)) / 5.0, 0.0, 1.0)
    for location in CONCORDE.values():
        x, z = np.rint(offset + location).astype(int)
        patch = ground[z - 25 : z + 26, x - 25 : x + 26]
        patch += (floor - patch) * t * t * (3 - 2 * t)


# Stairs projected onto their actual axes in the near models. Median ground
# inside the building can be several metres below the entrance on a hill.
ENTRANCES = {
    # x, z, forward axis x, left/right limit, start/end of stairs, datum
    "paris-palais-garnier": (3080, -1664, 0.265, 39, 68, 74, 8.98),
    "paris-sacre-coeur": (3923, -3298, 0.069, 23, 41, 48, 96.58),
}


def level_steps(ground, offset):
    for x, z, sine, width, lo, hi, height in ENTRANCES.values():
        cosine = np.sqrt(1 - sine**2)
        i, j = (offset + [x, z]).astype(int)
        patch = ground[j : j + 100, i - 80 : i + 80]
        dz, dx = np.mgrid[0:100, -80:80]
        u, v = dx * cosine - dz * sine, dz * cosine + dx * sine
        edge = np.maximum(abs(u) - width, np.maximum(lo - v, v - hi))
        weight = np.clip((16 - edge) / 10, 0, 1)
        patch += weight * weight * (3 - 2 * weight) * (height - patch)


def is_memorial(props):
    # The white concrete memorial at the tip of Île de la Cité has no bays.
    return (
        props["nature"] == "Monument" and props["cleabs"] == "BATIMENT0000000000164294"
    )


def quay_normals(vertices, wall):
    """Share area-weighted normals on steep embankments only.

    The Delaunay triangles have alternating slopes at the water's edge.
    Keep the break between upright masonry and the flat path. Preserve
    sharp corners and the actual collision, elevation and waterline.
    """
    if not wall.any():
        return
    points = vertices["pos"][wall].reshape(-1, 3, 3)
    a, b, c = points.transpose(1, 0, 2)
    area = np.linalg.norm(np.cross(b - a, c - a), axis=1)
    _, indices = np.unique(points.reshape(-1, 3), axis=0, return_inverse=True)
    original = vertices["n"][wall].astype(float)
    weighted = original * np.repeat(area, 3)[:, None]
    sums = np.stack([np.bincount(indices, w) for w in weighted.T], axis=1)
    normals = sums / np.maximum(1e-12, np.linalg.norm(sums, axis=1)[:, None])
    shared = normals[indices]
    # Never turn a surface through more than 45 degrees.
    smooth = np.sum(original * shared, axis=1) > 90.0
    original[smooth] = np.rint(shared[smooth] * 127)
    vertices["n"][wall] = original
