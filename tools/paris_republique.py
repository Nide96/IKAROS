"""Marianne, the three allegories, bronze relief band and suffrage lion.

Survey axis +v faces the lion. The main arm is located from returns on
the branch. Folds, facial features, emblems and the twelve small reliefs
are interpretations of the photographic evidence in docs/v60 and docs/v61.
"""

from math import cos, pi, sin, tau

import numpy as np
from paris_allegories import seated
from paris_cite_letters import inscription
from paris_figures import (
    clasp,
    curved,
    drape,
    folds,
    garment,
    hand,
    laurel,
    leaf,
    line,
    portrait,
    pose,
    sandal,
    shade,
    sheet,
    swell,
)
from paris_halles_mesh import (
    CLOSE,
    FAR,
    LIME,
    MID,
    SHADE,
    STONE,
    TRIM,
    WARM,
    circle,
)
from paris_industrial import disc, lathe, loft, pipe
from paris_statues import MANTLE, block, bulb, frame

BRONZE = (44, (71, 79, 72), 222)
CLOAK = (44, (59, 65, 68), 222)
PATINA = (44, (93, 110, 97), 222)
BLACK = (43, (41, 47, 46))
GROOVE = (43, (75, 82, 82))
PLATE = (38, (91, 94, 83), 9)
MILK = (0, (228, 216, 197))
KERB = (0, (145, 143, 139))
BASALT = (0, (106, 102, 100))


def olive_tree(g, p, x, z, y, height):
    """The centre of the shaft is constrained by the high LiDAR returns."""
    dark = shade(CLOAK, 0.83)

    def stem(t):
        return (x + 0.047 * sin(5.2 * t), z + 0.081 * t * t, y + height * t)

    line(
        g,
        p,
        [stem(t) for t in (-0.15, 0.22, 0.52, 0.79, 1)],
        [0.043, 0.038, 0.031, 0.023, 0.011],
        BRONZE,
        FAR,
        7,
    )
    for i in range(8):
        s = (-1) ** i
        t = 0.159 + i * 0.071
        w = 0.39 + 0.061 * sin(1.82 * i) - 0.155 * t
        a = stem(t)

        def twig(u, a=a, w=w, s=s, i=i):
            return (
                a[0] + s * w * u,
                a[1] + 0.184 * cos(i * 2.236) * u,
                a[2] + (0.215 + 0.081 * sin(i)) * u + 0.063 * u * u,
            )

        line(
            g,
            p,
            [twig(u) for u in (0, 0.43, 0.87, 1)],
            [0.024, 0.017, 0.013, 0.008],
            BRONZE,
            MID,
            5,
        )
        for j in range(5):
            u, v, h = twig(0.11 + 0.21 * j)
            tip = (
                u + s * (0.068 + 0.08 * (j % 2)),
                v + 0.111 * cos(i + 1.53 * j),
                h + (0.215 if not j % 2 else 0.038),
            )
            leaf(
                g,
                p,
                (u, v, h),
                tip,
                0.057 if j != 4 else 0.042,
                PATINA if j % 3 else BRONZE,
                MID,
                0.82 * sin(1.95 * i + j),
            )
        if i % 2:
            swell(g, p, twig(0.49), (0.041, 0.045, 0.063), dark, CLOSE, 8, 4)
    leaf(g, p, stem(0.879), stem(1), 0.061, PATINA, MID)


def mantle(g, p):
    # A short, embroidered front edge over a much longer diagonal fold.
    # The long folds follow the leading knee and reveal the under-gown.
    seams = [
        ((-0.21, 0.76, 5.48), (0.18, 0.79, 5.54), 0.046, 0.028, 0.25),
        ((-0.62, 0.63, 5.04), (0.673, 0.56, 4.87), 0.224, 0.066, 0.38),
        ((-0.862, 0.53, 4.17), (0.942, 0.39, 4.29), 0.35, 0.124, 0.69),
        ((-1.024, 0.547, 3.54), (1.142, 0.35, 3.44), 0.446, 0.163, 0.78),
        ((-1.139, 0.486, 2.77), (1.146, 0.421, 2.465), 0.596, 0.145, 1.08),
        ((-1.226, 0.398, 1.82), (1.189, 0.529, 2.195), 0.714, 0.162, 1.47),
    ]
    rings = drape(g, p, seams, BRONZE, MID, 39, 5, 0.018)
    # A rolled-over scallop hangs in two tiers, with a contrasting reveal.
    drape(
        g,
        p,
        [
            ((-0.306, 0.93, 5.29), (0.01, 0.83, 5.51), 0.019, 0.032, 0.21),
            ((-0.807, 0.875, 4.12), (0.052, 1.05, 4.26), 0.072, 0.081, 0.29),
            ((-1.049, 0.766, 2.77), (0.078, 1.268, 3.26), 0.133, 0.075, 0.22),
            ((-1.254, 0.715, 1.79), (0.125, 1.373, 2.316), 0.142, 0.101, 0.31),
            ((-1.537, 0.638, 0.616), (0.195, 1.229, 2.193), 0.077, 0.113, 0.83),
            ((-1.696, 0.486, 0.186), (0.149, 1.116, 2.341), 0.168, 0.148, 0.97),
        ],
        BRONZE,
        MID,
        31,
        3,
        0.023,
    )
    drape(
        g,
        p,
        [
            ((-0.763, 0.884, 3.84), (0.126, 1.023, 4.191), 0.071, 0.078, 0.49),
            ((-0.824, 0.941, 2.077), (0.148, 1.242, 2.27), 0.07, 0.124, 1.13),
            ((-0.866, 0.786, 1.149), (0.118, 1.067, 1.796), 0.142, 0.11, 1.04),
            ((-0.851, 0.8, 1.093), (0.024, 0.999, 1.97), 0.079, 0.099, 1.17),
        ],
        CLOAK,
        MID,
        21,
        3,
        0.026,
    )
    for f in (0.138, 0.495, 0.914):
        u, v = rings[-2][-17:], rings[-1][-17:]
        line(
            g,
            p,
            [
                (
                    xa * f + xb * (1 - f),
                    za * f + zb * (1 - f) + 0.017,
                    ya * f + yb * (1 - f),
                )
                for (xa, za, ya), (xb, zb, yb) in zip(u, v, strict=True)
            ],
            0.014,
            PATINA,
            TRIM,
            5,
        )
    for (x, z, h), (u, v, t) in zip(rings[-2][-17::3], rings[-1][-17::3], strict=True):
        leaf(
            g,
            p,
            (u, v + 0.021, t + 0.034),
            (x, z + 0.026, h - 0.043),
            0.047,
            PATINA,
            TRIM,
        )
    # Pull from the belt on each side of the chest and the flap at the rear.
    for s in (-1, 1):
        a, b = (
            ((-0.12, 0.798, 5.558), (-0.794, 0.525, 5.711))
            if s < 0
            else ((0.064, 0.819, 5.512), (0.902, 0.444, 5.609))
        )
        drape(
            g,
            p,
            [
                (a, b, 0.055, 0.036, 0),
                (
                    (s * 0.286, 0.918, 5.277),
                    (s * 1.084, 0.034, 5.84),
                    0.21,
                    0.059,
                    0.49,
                ),
                (
                    (s * 0.691, 0.744, 5.048),
                    (s * 1.186, -0.197, 5.281),
                    0.216,
                    0.123,
                    0.81,
                ),
                (
                    (s * 0.901, 0.533, 4.736),
                    (s * 1.35, -0.544, 4.809),
                    0.109,
                    0.116,
                    1.59,
                ),
                (
                    (s * 0.943, 0.101, 4.727),
                    (s * 1.267, -0.677, 4.873),
                    0.114,
                    0.114,
                    1.76,
                ),
            ],
            CLOAK,
            MID,
            20,
            3,
            0.044,
        )
    drape(
        g,
        p,
        [
            ((-0.863, -0.286, 5.816), (0.934, -0.19, 5.973), -0.398, 0.055, 0.13),
            ((-1.08, -0.351, 5.041), (1.457, -0.511, 5.693), -0.523, 0.111, 0.5),
            ((-0.857, -0.354, 4.536), (1.302, -0.664, 4.492), -0.481, 0.137, 0.9),
            ((-0.782, -0.413, 4.278), (1.482, -0.703, 3.117), -0.66, 0.155, 1.24),
            ((-0.831, -0.423, 4.186), (1.691, -0.494, 2.965), -0.492, 0.123, 1.333),
        ],
        CLOAK,
        MID,
        32,
        5,
        0.027,
    )
    drape(
        g,
        p,
        [
            ((0.914, -0.935, 4.112), (1.212, -0.737, 4.657), 0.024, 0.037, 0.13),
            ((0.812, -1.03, 3.039), (1.623, -0.561, 3.51), -0.117, 0.101, 1.12),
            ((0.743, -1.112, 1.507), (1.737, -0.431, 2.181), -0.143, 0.117, 1.753),
            ((0.689, -0.941, 1.752), (1.58, -0.361, 0.917), -0.088, 0.136, 1.692),
        ],
        BRONZE,
        MID,
        17,
        3,
        0.033,
    )
    # Sash crosses the body under a square buckle, not a circular badge.
    band = [
        (-0.459, 0.302, 6.102),
        (-0.235, 0.583, 5.856),
        (0.061, 0.956, 5.529),
        (0.364, 0.986, 5.182),
        (0.749, 0.864, 4.707),
        (1.111, 0.48, 4.148),
        (1.401, 0.048, 3.8),
        (1.479, -0.652, 3.667),
    ]
    ribbon = [
        [(x + 0.101 * j, z + 0.031 * (1 - abs(j)), h + 0.088 * j) for j in (-1, 0, 1)]
        for x, z, h in band
    ]
    sheet(g, p, ribbon, CLOAK, MID)
    for j in (-1, 0):
        line(g, p, [r[j] for r in ribbon], 0.02, BRONZE, CLOSE, 6)
    for x, z, y in (band[1], band[3], band[4], band[5]):
        swell(g, p, (x, z + 0.053, y), (0.041, 0.036, 0.046), PATINA, TRIM, 7, 4)
    clasp(g, p, (0.061, 1.014, 5.529), 0.376, PATINA, -0.62)


def marianne(g, s):
    p = frame(0, (0, 0, s["crown"]))
    garment(
        g,
        p,
        [
            (0.083, -0.173, -0.138, 1.504, 1.223, 0.049, 0.034),
            (0.193, -0.162, -0.115, 1.411, 1.106, 0.102, 0.069),
            (0.442, -0.087, -0.143, 1.227, 1.056, 0.153, 0.43),
            (0.822, -0.011, -0.166, 1.093, 0.916, 0.152, 0.977),
            (1.615, 0.092, -0.152, 1.007, 0.905, 0.138, 1.356),
            (2.541, 0.123, -0.092, 0.962, 0.765, 0.127, 1.57),
            (3.722, 0.174, -0.049, 0.921, 0.667, 0.128, 2.053),
            (4.144, 0.176, 0.041, 0.938, 0.645, 0.083, 2.504),
            (4.643, 0.122, 0.054, 0.736, 0.544, 0.092, 2.673),
            (4.967, 0.052, 0.007, 0.797, 0.616, 0.091, 3.346),
            (5.186, 0.034, 0.022, 0.862, 0.739, 0.064, 3.923),
            (5.454, 0.013, 0.024, 1.016, 0.826, 0.047, 4.292),
            (5.633, -0.036, 0.051, 1.127, 0.762, 0.043, 4.516),
            (5.806, -0.073, -0.032, 1.196, 0.624, 0.038, 4.8),
            (5.952, -0.082, -0.034, 1.008, 0.512, 0.041, 5.147),
            (6.056, -0.074, 0.039, 0.693, 0.394, 0.033, 5.397),
            (6.118, -0.048, 0.053, 0.312, 0.281, 0.014, 5.679),
        ],
        BRONZE,
        FAR,
        48,
        13,
        0.303,
    )
    sandal(g, p, (-1.112, 0.642, 0.169), 0.903, BRONZE, -0.864)
    sandal(g, p, (0.286, 0.543, 0.172), 0.872, BRONZE, 0.297)
    mantle(g, p)
    # Continuous shoulder line and a gathered neckline under the sash.
    for sign in (-1, 1):
        a = sign
        curved(
            g,
            p,
            [
                (0.19 * a, 0.056, 5.955),
                (0.391 * a, 0.016, 5.984),
                (0.656 * a, -0.017, 5.967),
                (0.893 * a, 0.034, 5.927),
                (1.099 * a, 0.061, 5.814),
            ],
            [0.177, 0.179, 0.172, 0.143, 0.093],
            BRONZE,
            MID,
            11,
        )
        # Deep, irregular folds under each collarbone. The lower edge
        # on the raised arm is lifted farther than the one over the hip.
        y = 0.116 if sign == -1 else -0.046
        folds(
            g,
            p,
            [
                [
                    (0.077 * a, 0.418, 5.953),
                    (0.313 * a, 0.41, 5.997),
                    (0.659 * a, 0.257, 6.021),
                    (0.876 * a, 0.217, 5.968),
                    (1.087 * a, 0.074, 5.806),
                ],
                [
                    (0.089 * a, 0.744, 5.803),
                    (0.331 * a, 0.743, 5.857),
                    (0.711 * a, 0.628, 5.879),
                    (0.907 * a, 0.494, 5.673 + y),
                    (1.14 * a, 0.281, 5.581 + y),
                ],
                [
                    (0.102 * a, 0.803, 5.774),
                    (0.37 * a, 0.768, 5.834),
                    (0.718 * a, 0.652, 5.893),
                    (0.926 * a, 0.503, 5.713 + y),
                    (1.11 * a, 0.287, 5.622 + y),
                ],
                [
                    (0.042 * a, 0.913, 5.584),
                    (0.362 * a, 0.94, 5.707),
                    (0.63 * a, 0.88, 5.791),
                    (0.91 * a, 0.726, 5.67 + y),
                    (1.073 * a, 0.423, 5.698 + y),
                ],
                [
                    (0.098 * a, 0.819, 5.554),
                    (0.301 * a, 0.882, 5.604),
                    (0.621 * a, 0.759, 5.622),
                    (0.917 * a, 0.627, 5.539 + y),
                    (1.116 * a, 0.402, 5.632 + y),
                ],
                [
                    (0.069 * a, 0.934, 5.533),
                    (0.264 * a, 0.95, 5.494),
                    (0.541 * a, 0.896, 5.487),
                    (0.847 * a, 0.748, 5.352 + y),
                    (1.128 * a, 0.414, 5.51 + y),
                ],
                [
                    (0.049 * a, 0.847, 5.501),
                    (0.281 * a, 0.873, 5.425),
                    (0.546 * a, 0.761, 5.374),
                    (0.814 * a, 0.622, 5.238 + y),
                    (1.119 * a, 0.321, 5.392 + y),
                ],
                [
                    (0.112 * a, 0.904, 5.424),
                    (0.296 * a, 0.922, 5.32),
                    (0.571 * a, 0.823, 5.271),
                    (0.802 * a, 0.701, 5.114 + y),
                    (1.057 * a, 0.321, 5.128 + y),
                ],
                [
                    (0.18 * a, 0.702, 5.208),
                    (0.228 * a, 0.729, 5.198),
                    (0.52 * a, 0.672, 5.137),
                    (0.731 * a, 0.563, 5.018 + y),
                    (0.959 * a, 0.257, 5.061 + y),
                ],
            ],
            BRONZE,
            MID,
        )
    # Small sword in its sheath behind the tablet, suspended from the belt.
    curved(
        g,
        p,
        [
            (0.486, 0.917, 5.058),
            (0.78, 0.801, 4.624),
            (1.158, 0.399, 4.142),
            (1.35, 0.116, 3.911),
            (1.475, -0.56, 3.41),
            (1.508, -0.827, 2.994),
        ],
        [0.068, 0.081, 0.099, 0.103, 0.119, 0.047],
        CLOAK,
        MID,
    )
    line(
        g,
        p,
        [(0.995, 0.207, 3.957), (1.381, 0.538, 4.288)],
        0.062,
        PATINA,
        CLOSE,
        8,
        True,
    )
    swell(g, p, (0.491, 0.912, 5.053), (0.131, 0.088, 0.128), BRONZE, CLOSE)

    curved(
        g,
        p,
        [
            (0.013, -0.012, 5.825),
            (-0.036, 0.05, 6.1),
            (-0.025, 0.046, 6.339),
            (-0.03, 0.024, 6.625),
        ],
        [0.412, 0.314, 0.266, 0.297],
        BRONZE,
        FAR,
        15,
    )
    for sign in (-1, 1):
        line(
            g,
            p,
            [
                (0.004, 0.509, 5.771),
                (0.203 * sign, 0.387, 5.929),
                (0.241 * sign, 0.263, 6.154),
                (0.277 * sign, 0.136, 6.473),
            ],
            [0.018, 0.041, 0.037, 0.019],
            BRONZE,
            CLOSE,
        )
    face = portrait(
        g,
        p,
        (-0.04, 0.126, 6.91),
        0.414,
        BRONZE,
        CLOAK,
        "marianne",
        turn=-0.062,
        nod=-0.063,
        reach=MID,
    )
    # A small hooked tip folds back over a soft Phrygian cap.
    garment(
        g,
        face,
        [
            (0.704, 0.012, -0.214, 1.049, 0.89, 0.074, 0.1),
            (1.065, 0.044, -0.241, 0.963, 0.877, 0.052, 0.48),
            (1.425, 0.054, -0.212, 0.804, 0.738, 0.059, 0.98),
            (1.719, 0.014, -0.102, 0.633, 0.662, 0.058, 1.23),
            (1.983, 0.004, 0.094, 0.472, 0.578, 0.038, 1.74),
            (2.143, -0.06, 0.227, 0.403, 0.451, 0.046, 1.936),
            (2.241, -0.102, 0.291, 0.193, 0.227, 0.034, 1.99),
        ],
        CLOAK,
        FAR,
        20,
        6,
    )
    line(
        g,
        face,
        [
            (0.01, -0.029, 1.979),
            (-0.118, 0.398, 2.119),
            (-0.097, 0.675, 1.978),
            (0.002, 0.818, 1.768),
            (0.093, 0.779, 1.715),
            (0.121, 0.696, 1.749),
        ],
        [0.305, 0.294, 0.272, 0.196, 0.137, 0.037],
        BRONZE,
        MID,
        11,
        True,
    )
    laurel(g, face, PATINA)
    for j in (-1, 1):
        curved(
            g,
            face,
            [
                (j * 0.914, -0.402, 0.17),
                (j * 1.092, -0.506, -0.702),
                (j * 1.128, -0.359, -1.15),
                (j * 1.21, -0.117, -1.605),
                (j * 1.213, -0.056, -2.047),
            ],
            [0.131, 0.151, 0.118, 0.074, 0.039],
            CLOAK,
            MID,
        )
        line(
            g,
            face,
            [
                (j * 0.898, -0.064, -0.392),
                (j * 1.112, 0.064, -0.907),
                (j * 1.029, 0.064, -1.422),
                (j * 1.163, 0.126, -1.653),
            ],
            [0.098, 0.089, 0.073, 0.018],
            BRONZE,
            CLOSE,
        )
    # The long hair rests against the nape, the short front tresses
    # curl forward under the laurel rather than terminating in space.
    for side in (-1, 1):
        for j in range(4):
            t = 0.166 * j
            curved(
                g,
                face,
                [
                    (side * 0.912, -0.631 - t, 0.442),
                    (side * (0.889 - t * 0.33), -0.806 - t, -0.176),
                    (side * (0.981 - t * 0.57), -0.787 - t, -0.819),
                    (side * (0.931 - t * 0.46), -0.722 - t, -1.249),
                    (side * (0.978 - t * 0.429), -0.683 - t, -1.873),
                    (side * 0.698, -0.678 - t, -2.14),
                ],
                [0.143, 0.196, 0.183, 0.194, 0.102, 0.049],
                CLOAK,
                MID,
                7,
            )
    # The law tablet is seen edge on from the front. Its broad plane
    # carries raised lettering and is partly concealed by the mantle.
    law = pose(p, (1.452, -0.019, 0.15), turn=1.419)
    block(g, law, -0.642, 0.642, -0.146, 0.146, 0.023, 3.392, CLOAK, FAR)
    for end in (-0.576, 0.576):
        line(
            g, law, [(end, 0.151, 0.105), (end, 0.151, 3.266)], 0.024, PATINA, CLOSE, 5
        )
    for h in (0.101, 3.257):
        line(g, law, [(-0.602, 0.151, h), (0.602, 0.151, h)], 0.021, PATINA, CLOSE, 5)
    for label, y, k in (
        ("DROITS", 2.528, 0.029),
        ("DE", 2.183, 0.026),
        ("L’HOMME", 1.839, 0.025),
    ):
        inscription(g, law, label, y, 0.149, k, PATINA)
    # Relaxed arm, sleeve and open hand on top of the tablet.
    curved(
        g,
        p,
        [
            (0.818, -0.023, 5.848),
            (1.142, 0.011, 5.669),
            (1.283, 0.093, 5.274),
            (1.404, 0.174, 4.871),
            (1.511, 0.233, 4.652),
            (1.629, 0.328, 4.357),
            (1.698, 0.397, 4.007),
            (1.662, 0.499, 3.789),
            (1.621, 0.569, 3.626),
        ],
        [0.376, 0.343, 0.285, 0.216, 0.213, 0.232, 0.194, 0.151, 0.14],
        BRONZE,
        FAR,
        14,
    )
    curved(
        g,
        p,
        [
            (0.482, 0.049, 5.758),
            (0.688, 0.051, 5.837),
            (0.933, 0.067, 5.859),
            (1.159, 0.022, 5.704),
            (1.252, 0.053, 5.539),
            (1.3, 0.069, 5.316),
        ],
        [0.188, 0.327, 0.414, 0.399, 0.36, 0.33],
        CLOAK,
        MID,
        13,
    )
    for i in range(3):
        h = 0.078 * i
        line(
            g,
            p,
            [
                (0.731 + h, 0.371, 6.009 - h),
                (0.951 + h, 0.471, 5.816 - h),
                (1.194 + h, 0.444, 5.763 - h),
                (1.458 + h, 0.281, 5.733 - h),
                (1.543 + h, 0.118, 5.647 - h),
                (1.413 + h, -0.192, 5.524 - h),
            ],
            [0.06, 0.094, 0.075, 0.081, 0.064, 0.043],
            BRONZE,
            CLOSE,
        )
    hand(
        g,
        p,
        (1.621, 0.569, 3.746),
        (1.697, 0.783, 3.162),
        (-0.194, 0.058, -0.017),
        BRONZE,
        MID,
        1,
        0.29,
    )
    # Right arm and fist around the olive sprig. The bicep and the
    # supinated forearm have different cross sections on either side.
    x, z = s["branch"]
    tip = s["olive"] - s["crown"]
    h = tip - 1.583
    curved(
        g,
        p,
        [
            (-0.462, 0.061, 5.749),
            (-0.652, 0.054, 5.817),
            (-0.819, 0.024, 5.831),
            (-1.058, 0.061, 5.865),
            (-1.292, 0.113, 5.892),
            (-1.514, 0.191, 5.963),
            (-1.821, 0.306, 6.124),
            (-1.931, 0.419, 6.285),
            (-2.01, 0.481, 6.47),
            (-2.112, 0.521, 6.685),
            (x - 0.043, z - 0.133, h - 0.547),
            (x - 0.027, z - 0.106, h - 0.309),
            (x - 0.011, z - 0.083, h - 0.124),
        ],
        [
            0.23,
            0.292,
            0.323,
            0.347,
            0.337,
            0.297,
            0.249,
            0.224,
            0.239,
            0.242,
            0.212,
            0.157,
            0.148,
        ],
        BRONZE,
        FAR,
        14,
    )
    for i in range(2):
        u = i * 0.094
        for sign in (-1, 1):
            line(
                g,
                p,
                [
                    (
                        -1.229 - u + 0.044 * sin(t),
                        0.077 + 0.342 * cos(t) + 0.032 * sin(t),
                        5.891 + 0.343 * sin(t) + u * 0.21,
                    )
                    for t in (sign * j * pi / 16 for j in range(17))
                ],
                0.03,
                BRONZE if i else PATINA,
                CLOSE,
                6,
            )
    swell(
        g,
        p,
        (x - 0.081, z - 0.041, h + 0.021),
        (0.167, 0.146, 0.253),
        BRONZE,
        FAR,
        11,
        6,
    )
    for j in range(4):
        t = j * 0.083
        line(
            g,
            p,
            [
                (x - 0.139, z - 0.054, h - 0.106 + t),
                (x - 0.122, z + 0.089, h - 0.132 + t),
                (x - 0.015, z + 0.129, h - 0.145 + t),
                (x + 0.089, z + 0.084, h - 0.109 + t),
                (x + 0.076, z + 0.013, h - 0.091 + t),
            ],
            [0.062, 0.062, 0.054, 0.051, 0.035],
            BRONZE,
            MID,
            7,
            True,
        )
    line(
        g,
        p,
        [
            (x - 0.066, z - 0.111, h - 0.121),
            (x + 0.057, z - 0.126, h - 0.013),
            (x + 0.143, z - 0.037, h + 0.086),
            (x + 0.126, z + 0.074, h + 0.149),
            (x + 0.049, z + 0.111, h + 0.172),
        ],
        [0.098, 0.093, 0.081, 0.06, 0.041],
        BRONZE,
        MID,
        8,
        True,
    )
    olive_tree(g, p, x, z, h, tip - h)


def lion(g):
    """Bronze lion at the ballot box. Local +x points towards the hindquarters."""
    p = frame(0, (0, 7.11, 11.284))

    def part(pt, size, m=BRONZE, n=12, k=7, reach=FAR):
        bulb(g, p, pt, size, m, reach, n, k)

    def rod(pts, radii, mat=BRONZE, reach=FAR, n=9):
        curved(g, p, pts, radii, mat, reach, n, True)

    # Spine and shoulders. The forepaws straddle the front of the plinth.
    # The upper contour runs from the withers down to the saddle and up
    # again over the hip. The abdomen tucks up behind the ribcage.
    sections = [
        (-1.53, 0.39, 1.01, 1.97),
        (-1.084, 0.571, 0.678, 1.966),
        (-0.638, 0.577, 0.659, 1.777),
        (-0.336, 0.569, 0.712, 1.745),
        (0.082, 0.528, 0.801, 1.779),
        (0.542, 0.421, 0.923, 1.837),
        (0.825, 0.436, 0.884, 1.864),
        (1.107, 0.523, 0.796, 1.832),
        (1.36, 0.431, 0.853, 1.689),
        (1.523, 0.219, 1.048, 1.449),
        (1.546, 0.072, 1.152, 1.359),
    ]
    loft(
        g,
        [
            [
                p(x, r * u, lo + (0.5 + 0.5 * v) * (hi - lo))
                for u, v in circle((0, 0), 1, 18)
            ]
            for x, r, lo, hi in sections
        ],
        BRONZE,
        FAR,
        cap=True,
    )
    for side in (-1, 1):
        z = 0.356 * side
        part((-0.961, z, 1.246), (0.361, 0.287, 0.572))
        part((1.101, z, 1.236), (0.404, 0.256, 0.511))
        front = -1.882 if side < 0 else -0.693
        rod(
            [
                (-1.033, z, 1.304),
                (-1.015 + side * 0.126, z, 0.922),
                (-1.005 + side * 0.223, z * 1.097, 0.751),
                (front + 0.068, z * 1.193, 0.328),
                (front + 0.014, z * 1.197, 0.242),
                (front, z * 1.201, 0.117),
            ],
            [0.233, 0.197, 0.173, 0.116, 0.14, 0.133],
        )
        rear = 1.863 if side > 0 else 0.798
        rod(
            [
                (1.203, z, 1.353),
                (1.177, z, 1.134),
                (1.034 + side * 0.136, z, 0.911),
                (1.299 + side * 0.256, z, 0.66),
                (rear + 0.106, z, 0.461),
                (rear + 0.033, z, 0.237),
                (rear, z, 0.136),
            ],
            [0.292, 0.316, 0.257, 0.182, 0.148, 0.098, 0.127],
        )
        for x in (front, rear):
            part((x - 0.125, z * 1.16, 0.121), (0.236, 0.161, 0.116), PATINA)
            for i in range(4):
                part(
                    (x - 0.264, z * 1.16 - 0.108 + 0.071 * i, 0.079),
                    (0.132, 0.065, 0.09),
                    BRONZE,
                    6,
                    4,
                    CLOSE,
                )

    # A ruff that narrows down to the chest. Let the individual locks
    # run into it, instead of putting a row of radial spikes on the neck.
    part((-1.265, 0.028, 1.617), (0.694, 0.678, 0.894), CLOAK, 17, 11)
    for i in range(25):
        a = tau * i / 25
        phase = 0.143 * sin(i * 3.54)
        w = 0.147 + 0.034 * cos(i * 1.72)

        def point(r, offset, y, a=a):
            return (
                -1.239 + 0.749 * r * cos(a + offset),
                0.021 + 0.662 * r * sin(a + offset),
                y,
            )

        path = [
            point(0.568, 0.01, 2.218),
            point(0.828, phase * 0.69, 2.016),
            point(0.953, phase, 1.789),
            point(1.013, phase * 0.74 - 0.092, 1.49),
            point(1.051, -phase * 0.69 - 0.064, 1.268 + 0.077 * cos(i)),
            point(0.99, -phase - 0.024, 1.017 + 0.123 * sin(i * 1.93)),
            point(0.83, -phase * 0.71 + 0.038, 0.717 + 0.186 * sin(i * 2.174)),
        ]
        rod(
            path,
            [0.082, w * 0.78, w, w * 1.061, w * 0.697, w * 0.397, 0.009],
            BRONZE if i % 4 else CLOAK,
            MID,
            8,
        )
        line(
            g,
            p,
            [
                (x + cos(a) * w * k, z + sin(a) * w * k, h)
                for (x, z, h), k in zip(
                    path, [0.44, 0.68, 0.929, 1.026, 0.659, 0.398, 0.039], strict=True
                )
            ],
            [0.016, 0.03, 0.042, 0.044, 0.031, 0.023, 0.003],
            BRONZE if i % 3 else CLOAK,
            TRIM,
            5,
        )
    # Transverse sections of the lion's mask in centimetres. The raised
    # centre of the upper lip joins the chin at both corners. Sockets,
    # brow, cheeks and muzzle share vertices along their entire boundary.
    face = pose(p, (-1.519, 0.176, 2.097), turn=-0.80, nod=-0.041)
    # Height, half width, central lift and depths from nose to temple.
    # fmt: off
    profile = np.array([
        (-40, 16, 0, 40,40,39,39,38,38,37,35,32,28,21),
        (-36, 22, 0, 56,56,55,54,53,52,48,44,40,34,22),
        (-32, 26, 1, 63,63,62,61,60,58,56,50,45,38,21),
        (-27, 29, 1, 65,65,64,63,62,61,58,54,49,41,20),
        (-24, 31, 2, 64,64,63,62,61,60,59,57,51,43,19),
        (-22, 31, 3, 62,62,61,60,59,58,57,56,52,46,19),
        (-21, 31, 5, 59,59,59,58,58,57,56,55,53,47,19),
        (-20, 32, 6, 62,63,63,63,62,60,59,58,55,49,18),
        (-17, 33, 6, 64,65,65,65,65,63,60,58,56,49,17),
        (-12, 35, 4, 65,66,67,66,66,64,61,56,53,47,15),
        ( -6, 36, 2, 65,67,67,66,65,62,58,54,48,45,14),
        ( -2, 37, 1, 70,69,67,65,63,60,56,51,47,42,12),
        (  1, 38, 0, 73,73,71,68,61,58,54,49,46,42,10),
        (  5, 39, 0, 72,72,71,67,57,53,49,47,45,41, 9),
        (  8, 40, 0, 64,64,62,58,53,48,46,44,42,39, 8),
        ( 11, 41, 0, 57,56,55,52,47,43,42,42,41,37, 6),
        ( 14, 42, 0, 53,52,51,49,44,39,38,39,38,34, 4),
        ( 17, 42, 0, 50,50,49,46,41,36,35,37,37,33, 3),
        ( 20, 42, 0, 48,47,46,45,42,39,38,37,36,30, 2),
        ( 22, 41, 0, 46,46,46,46,46,45,43,40,36,29, 1),
        ( 25, 40, 0, 45,45,45,45,45,44,42,38,33,27, 0),
        ( 30, 38, 0, 42,42,42,41,41,40,38,34,30,23, 0),
        ( 35, 35, 0, 35,35,35,35,34,33,32,28,23,17, 0),
        ( 40, 31, 0, 27,27,26,26,25,24,22,20,16,11,-1),
        ( 44, 21, 0, 16,16,15,14,13,12,11, 9, 6, 2,-3),
    ]) * 0.01
    # fmt: on
    rings = []
    for h, w, rise, *depths in profile:
        section = []
        for j in range(-10, 11):
            a = abs(j) / 10
            section.append(
                face(w * j / 10, depths[abs(j)], h + rise * max(0, 1 - a * 1.53))
            )
        for j in range(1, 10):
            a = j * pi / 10
            section.append(face(w * cos(a), depths[-1] - w * sin(a), h))
        rings.append(section)
    loft(g, rings, BRONZE, FAR, cap=True)
    for side in (-1, 1):

        def sculpt(points, widths, mat=BRONZE, reach=CLOSE, side=side):
            curved(
                g, face, [(x * side, z, y) for x, z, y in points], widths, mat, reach, 7
            )

        socket = pose(
            face, (side * 0.226, 0.372, 0.168), turn=side * 0.32, tilt=side * 0.058
        )
        swell(
            g,
            socket,
            (0, 0.001, 0),
            (0.091, 0.026, 0.053),
            shade(CLOAK, 0.608),
            CLOSE,
            12,
            7,
        )
        sculpt(
            [
                (0.117, 0.464, 0.179),
                (0.161, 0.451, 0.218),
                (0.211, 0.436, 0.223),
                (0.266, 0.404, 0.204),
                (0.302, 0.382, 0.187),
                (0.324, 0.367, 0.179),
            ],
            [0.004, 0.013, 0.014, 0.012, 0.009, 0.003],
            BRONZE,
        )
        # Split nostrils with a lip rolled back into the plane of the nose.
        nostril = pose(
            face,
            (side * 0.075, 0.708, 0.011),
            turn=side * 0.42,
            tilt=-side * 0.56,
            nod=0.52,
        )
        swell(
            g,
            nostril,
            (0, 0, 0),
            (0.039, 0.014, 0.023),
            shade(CLOAK, 0.524),
            CLOSE,
            12,
            6,
        )
        sculpt(
            [
                (0.053, 0.716, 0.036),
                (0.084, 0.708, 0.045),
                (0.105, 0.692, 0.038),
                (0.117, 0.677, 0.022),
                (0.104, 0.676, 0.004),
                (0.078, 0.674, -0.009),
            ],
            [0.007, 0.011, 0.013, 0.012, 0.009, 0.004],
        )
        # Trace the narrow seam of the mouth at the base of the muzzle.
        sculpt(
            [
                (0, 0.614, -0.155),
                (0.061, 0.606, -0.169),
                (0.122, 0.6, -0.187),
                (0.18, 0.573, -0.203),
                (0.219, 0.563, -0.211),
                (0.255, 0.532, -0.211),
            ],
            [0.005, 0.007, 0.008, 0.007, 0.006, 0.002],
            shade(CLOAK, 0.676),
            TRIM,
        )

        # Curled ears stand inside the mane.
        swell(g, face, (side * 0.39, 0.026, 0.217), (0.119, 0.098, 0.139), CLOAK, MID)
        sculpt(
            [
                (0.309, 0.083, 0.194),
                (0.326, 0.118, 0.275),
                (0.391, 0.117, 0.343),
                (0.474, 0.081, 0.303),
                (0.486, 0.056, 0.22),
                (0.445, 0.093, 0.162),
            ],
            [0.024, 0.049, 0.043, 0.049, 0.041, 0.011],
            BRONZE,
            MID,
        )
        for i in range(8):
            u = 0.093 * i
            x = 0.316 + 0.072 * sin(3.43 * i)
            v = 0.146 - 0.059 * i
            top = 0.214 + 0.094 * sin(1.38 * i)
            sculpt(
                [
                    (0.272, v, top),
                    (x, v + 0.031, top + 0.033),
                    (0.448 + 0.165 * u, v + 0.037, top - 0.153),
                    (0.49 + 0.138 * u, v + 0.102, -0.05 - u * 0.32),
                    (0.473 + 0.104 * u, v + 0.186, -0.234 - u * 0.254),
                    (0.366 + 0.209 * u, v + 0.253, -0.448 - u * 0.343),
                    (0.309 + 0.17 * u, v + 0.316, -0.553 - u * 0.217),
                ],
                [0.041, 0.097, 0.088, 0.107, 0.081, 0.046, 0.006],
                BRONZE if i % 2 else CLOAK,
                MID,
            )
        # Swept hair turns back from the middle of the forehead.
        for j in range(8):
            v = 0.058 * j
            sculpt(
                [
                    (0.008, 0.323 - v, 0.337 + 0.062 * sin(7 * v)),
                    (0.047, 0.291 - v, 0.389 + 0.033 * sin(7 * v)),
                    (0.131, 0.265 - v, 0.416 + 0.019 * sin(9 * v)),
                    (0.24, 0.23 - v, 0.397 + 0.034 * sin(11 * v)),
                    (0.341, 0.181 - v, 0.326 + 0.046 * sin(13 * v)),
                    (0.427, 0.078 - v, 0.251),
                ],
                [0.012, 0.032, 0.044, 0.044, 0.033, 0.008],
                BRONZE if j % 3 else CLOAK,
                CLOSE,
            )
    for j in range(7):
        x = (j - 3) * 0.06
        line(
            g,
            face,
            [
                (x, 0.492, -0.286),
                (x, 0.496, -0.377),
                (x * 0.787, 0.463, -0.537 + 0.53 * abs(x)),
                (x * 0.628, 0.48, -0.598 + 0.379 * abs(x)),
            ],
            [0.038, 0.052, 0.041, 0.005],
            CLOAK,
            CLOSE,
            6,
        )
    # The whiskers of the cast do not project like wire. Relief lines
    # carry the transitions between muscles on the flanks and lower legs.
    for side in (-1, 1):
        for j in range(3):
            x = 0.103 * j
            line(
                g,
                p,
                [
                    (-0.955 + x, side * 0.524, 1.557),
                    (-0.703 + x, side * 0.558, 1.364),
                    (-0.611 + x, side * 0.571, 1.156),
                    (-0.564 + x, side * 0.523, 0.898),
                    (-0.498 + x, side * 0.456, 0.855),
                ],
                [0.018, 0.027, 0.031, 0.026, 0.008],
                BRONZE,
                CLOSE,
            )
        for j in range(2):
            u = 0.102 * j
            line(
                g,
                p,
                [
                    (0.826 + u, side * 0.387, 1.672),
                    (0.856 + u, side * 0.516, 1.529),
                    (0.894 + u, side * 0.592, 1.348),
                    (1.026 + u, side * 0.617, 1.205),
                    (1.166 + u, side * 0.583, 1.051),
                ],
                [0.019, 0.041, 0.058, 0.061, 0.005],
                BRONZE,
                CLOSE,
            )

    rod(
        [
            (1.257, 0, 1.547),
            (1.926, -0.08, 1.482),
            (2.447, -0.065, 1.272),
            (2.74, 0.006, 0.935),
            (2.609, 0.062, 0.644),
            (2.203, 0.049, 0.551),
            (2.126, 0, 0.401),
            (2.313, 0, 0.262),
        ],
        [0.078, 0.073, 0.06, 0.063, 0.056, 0.058, 0.084, 0.013],
        BRONZE,
        MID,
    )
    # Ballot box by the left forepaw.
    block(g, p, -3.02, -2.163, -0.43, 0.17, 0, 1.57, BLACK)
    for h in (0.18, 1.36, 1.57):
        block(g, p, -3.12, -2.06, -0.54, 0.24, h, h + 0.079, PATINA, MID)
    block(g, p, -2.903, -2.294, -0.424, 0.143, 1.64, 1.77, BRONZE, MID)
    urn = frame(0, p(-2.586, 0.174, 0))
    block(g, urn, -0.394, 0.394, -0.059, 0.028, 0.497, 1.319, CLOAK, CLOSE)
    for h in (0.516, 1.168, 1.279):
        g.beam(urn(-0.431, 0.04, h), urn(0.431, 0.04, h), 0.043, PATINA, CLOSE)
    inscription(g, urn, "SUFFRAGE", 0.899, 0.03, 0.0169, PATINA)
    inscription(g, urn, "UNIVERSEL", 0.725, 0.03, 0.0157, PATINA)
    g.beam(urn(-0.284, -0.16, 1.772), urn(0.288, -0.16, 1.772), 0.039, BLACK, CLOSE)
    # The cast shield and palm leaves are behind the back, not attached
    # to the moving contour of the tail or the animal's flanks.
    shield = frame(-0.184, p(1.122, -0.518, 1.545))
    disc(g, shield(0, 0, 0), (0.183, 0.983, 0), 0.658, GROOVE, MID, 22)
    inscription(g, shield, "1789", 0.338, 0.032, 0.039, BLACK)
    for side in (-1, 1):
        for j in range(7):
            a = 0.252 * j + 0.274
            x = side * (0.483 + j * 0.033)
            rod(
                [
                    (x, -0.532, 1.756),
                    (x + side * 0.362 * sin(a), -0.46, 1.835 + 0.291 * cos(a)),
                    (x + side * 0.794 * sin(a), -0.362, 1.933 + 0.569 * cos(a)),
                ],
                [0.019, 0.055, 0.007],
                PATINA,
                CLOSE,
                5,
            )


def pedestal(g, p, role):
    """Projecting rounded seat and stone rim below each allegory.

    The two readers share a second shallow step. Only the toes extend
    past the ledge. Adjacent courses use the same circular front.
    """

    def layer(width, back, end, depth, bottom, top, mat, reach=FAR):
        pts = [(width, back)]
        for j in range(19):
            a = pi * j / 18
            pts.append((width * cos(a), end - depth + depth * sin(a)))
        pts.append((-width, back))
        g.solid([p(u, v, 0)[:2] for u, v in pts], bottom, top, mat, reach)

    layer(1.572, 2.084, 6.112, 0.931, 14.593, 15.518, STONE)
    layer(1.631, 2.095, 6.17, 0.928, 15.498, 15.557, WARM, MID)
    layer(1.663, 2.088, 6.206, 0.919, 15.557, 15.693, LIME)
    layer(1.166, 2.31, 4.617, 0.449, 15.602, 17.146, STONE)
    if role == 2:
        # A low return of the moulding supports both seated children.
        for bottom, top, rim in ((15.63, 15.867, 0), (15.867, 15.944, 0.042)):
            ledge = [
                (-0.175 - rim, 4.663),
                (1.492 + rim, 4.663),
                (1.511 + rim, 5.659 + rim),
                (1.372 + rim, 5.81 + rim),
                (0.73, 5.957 + rim),
                (0.111 - rim, 5.976 + rim),
                (-0.172 - rim, 5.86 + rim),
            ]
            g.solid(
                [p(u, v, 0)[:2] for u, v in ledge],
                bottom,
                top,
                LIME if rim else STONE,
                MID,
            )


def reliefs(g, s):
    for i in range(12):
        # Paired square cornices, twelve cast reliefs and bronze separators.
        p = frame(pi / 12 + i * pi / 6)
        block(g, p, -1.315, 1.315, 6.17, 6.54, 12.531, 13.997, BLACK, MID)
        g.quad(
            p(-1.204, 6.559, 13.91),
            p(1.204, 6.559, 13.91),
            p(1.204, 6.559, 12.614),
            p(-1.204, 6.559, 12.614),
            PLATE,
            MID,
        )
        for h in (12.609, 13.944):
            g.beam(p(-1.27, 6.563, h), p(1.27, 6.563, h), 0.058, PATINA, CLOSE)
        # Low relief silhouettes stay inside the frame.
        for j in range(5):
            x = -0.934 + j * 0.453
            h = 13.295 + 0.283 * sin(i * 1.414 + j * 1.22)
            bulb(g, p, (x, 6.609, h), (0.078, 0.08, 0.113), PATINA, TRIM, 5, 3)
            g.beam(
                p(x, 6.637, h - 0.084),
                p(x + 0.056, 6.617, 12.736),
                0.135,
                BRONZE,
                TRIM,
                0.103,
            )
            g.beam(
                p(x, 6.622, h - 0.189),
                p(x + 0.197, 6.644, h + 0.166 * sin(i + j)),
                0.056,
                PATINA,
                TRIM,
            )
        for v in (1.625, -1.625):
            bulb(g, p, (v, 6.239, 13.33), (0.117, 0.127, 0.241), BRONZE, CLOSE)
    for idx, angle in enumerate([pi * 5 / 3, pi / 3, pi]):
        p = frame(angle)
        pedestal(g, p, idx)
        seated(g, p, idx)
    # Laurel loops on the upper drum, with the shield facing the lion.
    for i in range(6):
        p = frame(i * pi / 3)
        path = [
            p(2.161 * sin(t), 2.139 * cos(t), 25.074 - 0.305 * cos(6 * t))
            for t in np.linspace(-pi / 6, pi / 6, 12)
        ]
        pipe(g, path, 0.099, PATINA, CLOSE, 5)
        for v in path[::2]:
            bulb(g, frame(), v, (0.171, 0.147, 0.152), BRONZE, CLOSE, 6, 3)
    p = frame()
    disc(g, p(0, 2.732, 21.984), (0, 1, 0), 0.671, MANTLE, MID, 14)
    inscription(g, p, "1883", 16.827, 2.793, 0.046, SHADE)
    for side in (-1, 1):
        for i in range(8):
            a = i * pi / 8.0
            pipe(
                g,
                [
                    p(side * 0.244, 2.652, 21.726),
                    p(side * (0.315 + 0.677 * sin(a)), 2.783, 21.394 + 0.936 * cos(a)),
                    p(side * (0.497 + 1.013 * sin(a)), 2.583, 21.693 + 1.18 * cos(a)),
                ],
                [0.073, 0.144, 0.012],
                LIME,
                CLOSE,
                6,
            )
    for h, w in ((21.63, 0.449), (21.842, 0.238), (22.295, 0.414)):
        g.beam(p(-w, 2.783, h), p(w, 2.783, h), 0.087, LIME, MID)
    g.beam(p(0, 2.787, 21.658), p(0, 2.787, 22.452), 0.065, LIME, MID)
    # The two sides of the garland share a single bottom stone.
    for j in range(-7, 8):
        a = pi * 0.88 * j / 8
        bulb(
            g,
            p,
            (0.843 * sin(a), 2.696, 22.017 - 0.972 * cos(a)),
            (0.132, 0.137, 0.199),
            LIME,
            CLOSE,
        )
    pillar = frame(0, (0, 0, s["moulding"]))
    # A continuous modillion avoids a 5 cm coplanar overlap at the join.
    for a, b in circle((0, 0), 3.161, 44):
        g.post(
            pillar(a, b, 0)[:2],
            0.062,
            pillar(0, 0, -0.404)[2],
            pillar(0, 0, 0)[2],
            LIME,
            CLOSE,
            5,
        )


def monument(g, court):
    s = court.s
    base = s["ring"]
    # Travertine steps and a continuous brim. The surrounding granite
    # follows the sloped plane, and the centre remains a real obstacle.
    for y, r, t, material in [
        (9.437, 10.48, 10.316, KERB),
        (10.297, 10.24, 10.454, SHADE),
        (10.435, 9.96, base, STONE),
        (base - 0.031, 7.815, base + 0.192, WARM),
        (base + 0.177, 7.478, base + 0.411, LIME),
    ]:
        g.post((0, 0), r, y, t, material, FAR, 64)
    g.box(-3.31, 5.754, 3.31, 8.371, base - 0.024, 11.081, KERB)
    g.box(-3.182, 5.844, 3.182, 8.246, 11.06, 11.29, BASALT)
    lathe(
        g,
        0,
        0,
        [
            (base + 0.367, 7.353),
            (11.31, 6.913),
            (11.59, 6.769),
            (12.079, 6.765),
            (12.159, 6.846),
            (12.331, 6.818),
            (12.436, 6.459),
            (14.128, 6.464),
            (14.29, 6.723),
            (14.39, 6.72),
            (14.52, 6.998),
            (s["bench"], 6.94),
            (15.08, 5.912),
            (15.348, 4.953),
            (15.496, 3.611),
            (15.687, 2.987),
            (15.922, 2.961),
            (16.111, 2.78),
            (16.246, 2.945),
            (16.334, 2.738),
            (22.445, 2.635),
            (22.58, 2.919),
            (22.729, 2.894),
            (22.773, 3.023),
            (23.23, 3.018),
            (23.55, 3.237),
            (23.762, 3.424),
            (s["moulding"], 3.437),
            (24.21, 2.48),
            (24.719, 2.16),
            (25.386, 2.039),
            (25.504, 2.194),
            (s["crown"], 2.19),
        ],
        STONE,
        FAR,
        48,
        True,
    )
    for h, r, d, material in (
        (11.327, 6.96, 0.144, LIME),
        (12.289, 6.91, 0.132, WARM),
        (14.43, 6.859, 0.091, LIME),
        (15.096, 5.959, 0.152, LIME),
        (23.46, 3.246, 0.143, LIME),
        (25.731, 2.088, 0.143, BRONZE),
    ):
        lathe(
            g,
            0,
            0,
            [(h - d, r - 0.114), (h, r), (h + 0.083, r), (h + 0.096, r - 0.14)],
            material,
            MID,
            48,
        )
    reliefs(g, s)
    lion(g)
    marianne(g, s)
    # Granite seating set back from the orbit. Keep the two main axes clear.
    for i, (x, z) in enumerate(
        [
            (-23.6, -14),
            (-21.82, -14),
            (-19.94, -14),
            (20.0, -14.09),
            (22.0, -14.09),
            (-23.0, 11.61),
            (-20.9, 11.61),
            (19.26, 11.48),
            (21.39, 11.48),
            (23.64, 11.48),
        ]
    ):
        h = court.height(x, z)
        g.box(
            x - 0.793, z - 0.436, x + 0.793, z + 0.436, h - 0.068, h + 0.428, KERB, MID
        )
        g.box(
            x - 0.85,
            z - 0.453,
            x + 0.85,
            z + 0.453,
            h + 0.393,
            h + 0.535,
            WARM if i % 4 == 0 else GRANITE_TOP,
            MID,
        )


GRANITE_TOP = (0, (151, 148, 142))
