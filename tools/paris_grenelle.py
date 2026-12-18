"""Front de Seine, indexed by IGN BD TOPO building identifiers.

The facade modules are approximations, not photographic elevations. Keep the
same reference and storey count on all faces, including across sector seams.
"""

import numpy as np
import shapely as sh

# parisTower pattern, typical bay width (m), number of vertical modules.
# The two podiums were previously getting zinc mansards and dormers.
FRONTS = {
    f"BATIMENT{code:016d}": modules
    for code, modules in {
        164555: (1, 3.2, 32),  # Mars
        164556: (0, 2.7, 32),  # Seine
        164554: (6, 3.2, 32),  # Évasion 2000
        165280: (2, 1.65, 30),  # Avant-Seine
        165278: (4, 1.65, 32),  # Totem
        165289: (9, 3.0, 32),  # Adagio
        165279: (3, 3.6, 31),  # Novotel (Nikko)
        165290: (2, 2.65, 34),  # Reflets
        165292: (0, 2.6, 33),  # Rive Gauche
        165937: (6, 3.0, 33),  # Perspective I
        165938: (5, 1.55, 27),  # Cristal
        165952: (1, 3.2, 34),  # Panorama
        165948: (1, 2.9, 32),  # Beaugrenelle
        356563774: (1, 2.9, 25),
        241923044: (6, 3.0, 33),  # Perspective II
        241923248: (0, 2.75, 32),  # Keller
        241923046: (9, 2.8, 32),  # Espace 2000
        241918654: (5, 1.7, 19),  # Mirabeau
        165276: (8, 3.1, 2),  # Dalle
        165277: (8, 3.1, 5),
        165281: (8, 3.1, 5),
        165284: (8, 3.1, 2),
        165288: (8, 3.1, 2),
        223272149: (8, 3.1, 2),
        356563729: (7, 1.55, 5),  # Centre commercial, rue Linois
        356563731: (7, 1.55, 4),
        356563785: (7, 1.55, 5),
        356563787: (8, 3.1, 3),
    }.items()
}

# Two large outlines include both the terrace and adjoining higher units.
# The open walking surfaces are at the low quartile of the interior elevation
# samples (MNT + MNH). The quayside edge of Magnetic abuts a terrain void.
LEVELS = {
    f"BATIMENT{code:016d}": (base, roof)
    for code, base, roof in [
        (165276, 4.95, 11.7),
        (223272149, 4.95, 11.8),
        (356563731, 4.95, 23.35),
    ]
}


def roof_level(g, ground, canopy, offset, default):
    """Avoid adding the elevation of the artificial deck twice to the tower."""
    inner = g.buffer(-1.0)
    if inner.is_empty:
        return default
    x0, z0, x1, z1 = np.rint(inner.bounds).astype(int)
    z, x = np.mgrid[z0:z1, x0:x1]
    keep = sh.contains_xy(inner, x + 0.5, z + 0.5)
    if keep.sum() < 30:
        return default
    i, j = z[keep] + offset[1], x[keep] + offset[0]
    level = float(np.quantile(ground[i, j] + canopy[i, j], 0.9))
    return level if abs(level - default) <= 12.0 else default
