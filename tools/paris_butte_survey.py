"""BD TOPO ids and LiDAR sections in the local frames. Lengths in metres."""

TILES = {"0651_6866": "5dc72dd27ff42d15ff51bf7744fffae85d7566166301d2de92d749ece8592e8e"}

STUDIES = {
    "rouge": (
        ("0651_6866",),
        (3133.27, -3010.42, 0.373),
        ("2008287590", "2496154729"),
        {
            "street": (0, 10, 1.67),
            "tower": (0, 0, 0.81),
            "eaves": (3, 0, 0.83),
            "terrace": (-6, 1, 1.28),
            "hall": (1, -19, 1.41),
            "shoulder": (7, -25, 2.4),
            "east": (16, 2, 1.56),
            "cabaret": (12, -49, 2.3),
            "rear": (12, -69, 1.35),
            "annex": (39, -46, 1.4),
        },
    ),
    "tertre": (
        ("0651_6866",),
        (3757.87, -3267.57, 0.2462),
        ("0245180174", "0245180181", "0245180266", "0245180264", "0245180269"),
        {
            "street": (0, 0, 3.8),
            "court_nw": (-11, -18, 1.84),
            "court_ne": (17, -17, 1.82),
            "court_sw": (-11, 14, 2),
            "court_se": (16.43, 14.06, 1.84),
            "court_w": (-13, 1, 2),
            "court_e": (17, 1, 2),
            "court_n": (0, -22, 2),
            "court_s": (0, 18, 1.34),
            "w1": (-19, -16, 1.3),
            "w2": (-19, -7, 1.6),
            "w3": (-19, 8, 2),
            "s1": (-1, 23, 1.5),
            "s2": (13, 24, 1.5),
        },
    ),
    "galette": (
        ("0651_6866",),
        (3490.54, -3368.35, -0.455),
        ("0245181607", "0245181608", "0245181609", "0245180393"),
        {
            "street": (-1.6, 10, 2.95),
            "radet": (0, 0, 0.93),
            "east": (2.2, -1, 0.88),
            "court_blute": (-37.1, -47, 2.12),
            "blute": (-39, -53, 1.21),
            "sails": (-37.9, -47.17, 0.73),
            "court_west": (-9.62, 8, 1.91),
        },
    ),
}


def sail_planes(cloud, frame):
    """Fit the two sail planes in plan view from isolated high returns.

    Lower points include timber boxes, roofs and branches. The signs of the
    principal axes are fixed by facing the sails towards rue Lepic.
    """
    import numpy as np

    x, z = frame.local(cloud[:, :2]).T
    y, c = cloud[:, 2:].T
    out = []
    for cx, cz, w, d, lo, hi in [(0, 0, 5, 6, 96.4, 101), (-39.02, -53, 8, 11, 104, 108)]:
        sel = (
            (abs(x - cx) < w)
            & (z - cz < d)
            & (z - cz > (-1 if cx == 0 else -8))
            & (y > lo)
            & (y < hi)
            & ~np.isin(c, [5, 7, 18])
        )
        pts = np.column_stack([x[sel] - cx, z[sel] - cz])
        if len(pts) < 20:
            raise ValueError("Incomplete windmill section")
        eig, axes = np.linalg.eigh(np.cov(pts.T))
        angle = np.arctan2(axes[1, 1], axes[0, 1]) % np.pi
        if angle > np.pi / 2:
            angle -= np.pi
        distance = float(np.median(pts @ np.array([-np.sin(angle), np.cos(angle)])))
        if np.sqrt(eig[0]) > 0.27 or not 1.8 < distance < 4.2:
            raise ValueError("Windmill plane mismatch")
        out.append(
            [
                cx,
                cz,
                len(pts),
                round(float(angle), 6),
                round(distance, 3),
                round(float(np.sqrt(eig[0])), 3),
            ]
        )
    return out
