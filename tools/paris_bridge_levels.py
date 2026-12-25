"""Fit the open Seine crossings without lifting the banks or filling the arches.

Longitudinal profiles in metres along the axes in paris_pack.crossings, with
heights above the game's Seine datum (26.9 m NGF). Surveyed on the IGN LiDAR HD
MNT + MNH, using three lanes (centre and +/- quarter width) and checking the
landings on the bare MNT and BD ORTHO. Avoid sampling the bare MNT for decks:
it can describe a road, a towpath or the water several metres below them.
"""

from functools import lru_cache

import numpy as np
from paris_models import local, triangles


@lru_cache(maxsize=1)
def _concorde_road(start, end):
    """Recover the actual Codriver ramps, shared by both levels of detail."""
    origin = local(*start)
    axis = local(*end) - origin
    axis /= np.linalg.norm(axis)
    road = next(
        t
        for material, _, t in triangles("paris-pont-concorde", "near")
        if material == "asphalt"
    ).reshape(-1, 3)
    # Each cross section has two edges, slightly skewed by the georeferencing.
    s = (road[:, [0, 2]] - origin) @ axis
    order = np.argsort(s)
    sections = np.split(order, np.flatnonzero(np.diff(s[order]) > 1.0) + 1)
    station = np.array([s[g].mean() for g in sections])
    old = np.array([road[g, 1].mean() for g in sections])
    distance = np.minimum(station - station[0], station[-1] - station)
    target = np.interp(
        distance,
        [0, 8, 16, 24, 46, 68, 78],
        [8.17, 8.43, 8.65, 8.95, 9.50, 9.98, 10.05],
    )
    return origin, axis, station, old, target


def concorde(t, spec, material):
    """Move the whole cross section with the asphalt, keeping pier feet submerged."""
    line = spec["centerline"]
    origin, axis, station, old, target = _concorde_road(tuple(line[0]), tuple(line[-1]))
    s = (t[..., [0, 2]] - origin) @ axis
    # At the north bank the cut for the lower quay extends 1.5 m past the
    # original apron. Carry the last deck section onto the surveyed 8.2 m
    # landing instead of lifting the towpath under it.
    apron = np.clip((s - station[-2]) / (station[-1] - station[-2]), 0, 1)
    t[..., [0, 2]] += 2.0 * apron[..., None] * axis
    y = t[..., 1]
    if material == "paint":
        y[:] = np.interp(s, station, target) + 0.032
        return
    feet = (np.abs(y) < 0.01) & (s > 20) & (s < station[-1] - 20)
    y += np.interp(s, station, target - old)
    if material == "stone":
        y[feet] = -1.0


# The first and last stations include short overlaps onto *dry* ground.
# In particular Sully ends above a lower quay 10 m before its south landing.
_PROFILES = {
    (488, -694): [  # Debilly, steps at the right-bank landing
        (-10, 4.65),
        (-4, 5.7),
        (0, 7.1),
        (12, 7.6),
        (24, 8.1),
        (43, 8.5),
        (62, 8.6),
        (81, 8.5),
        (100, 8.1),
        (120, 7.65),
        (142, 7.7),
    ],
    (-805, 644): [  # Grenelle, keep the southeast underpass open
        (-5, 8.1),
        (0, 8.18),
        (20, 9.1),
        (56, 10),
        (98, 10.5),
        (120, 10.4),
        (152, 10.1),
        (184, 9.4),
        (206, 8.9),
        (222, 8.36),
        (227.3, 7.94),
        # A second BD TOPO elevated road crosses the lower roadway here.
        (236, 7.7),
        (241, 7.58),
        (249, 7.35),
    ],
    (-1683, 1872): [  # Garigliano
        (-5, 13.85),
        (0, 13.97),
        (24, 14.1),
        (54, 14.8),
        (84, 15.2),
        (114, 15.4),
        (144, 15.3),
        (190, 15.4),
        (214, 15.15),
    ],
    (2586, -593): [  # Senghor
        (-4, 6.37),
        (0, 6.48),
        (8, 7.65),
        (16, 8.3),
        (43, 9.2),
        (62, 9.5),
        (81, 9.1),
        (100, 8.7),
        (119, 7.5),
        (139, 6.6),
        (145, 6.06),
    ],
    (3522, -221): [  # Arts
        (-3, 7.8),
        (0, 7.85),
        (8, 8.45),
        (24, 8.6),
        (70, 8.7),
        (125, 8.7),
        (141, 8.5),
        (149, 7.9),
        (153, 7.68),
    ],
    (4475, 136): [  # Arcole
        (-2, 7.83),
        (0, 7.92),
        (8, 8.0),
        (24, 8.2),
        (38, 8.28),
        (66, 8.22),
        (92, 8.19),
        (103, 8.07),
    ],
    (4575, 502): [  # Saint-Louis
        (-4, 8.84),
        (0, 8.92),
        (8, 9.3),
        (24, 9.6),
        (36, 9.7),
        (52, 9.4),
        (68, 8.95),
        (72, 8.8),
    ],
    (5231, 717): [  # Sully, rive droite
        (-4, 8.16),
        (0, 8.24),
        (8, 8.6),
        (24, 8.8),
        (50, 9.1),
        (76, 8.8),
        (88, 8.5),
        (101, 8.38),
    ],
    (5060, 793): [  # Sully, rive gauche
        (-4, 8.1),
        (12, 8.2),
        (24, 8.5),
        (45, 8.8),
        (66, 9.1),
        (87, 9.2),
        (108, 9),
        (129, 8.7),
        (152, 8.55),
        (156, 8.5),
        (163, 8.05),
        (168, 8.05),
    ],
}


def _beam(center, width, height, side):
    """Sweep a rectangular section; cap only the ends, never the interior seams."""
    widths = width * np.array([-0.5, 0.5, 0.5, -0.5])
    heights = height * np.array([-0.5, -0.5, 0.5, 0.5])
    p = np.repeat(center[:, None, :], 4, axis=1)
    p[:, :, [0, 2]] += widths[:, None] * np.atleast_2d(side)[:, None, :]
    p[:, :, 1] += heights
    quads = np.stack((p[:-1], p[:-1, [1, 2, 3, 0]], p[1:, [1, 2, 3, 0]], p[1:]), axis=2)
    caps = np.stack((p[0, ::-1], p[-1]))
    return np.concatenate((quads.reshape(-1, 4, 3), caps))[:, [0, 1, 2, 0, 2, 3]]


def rouelle_path():
    """Track centreline from BD ORTHO and rail levels from IGN MNT + MNH.

    The old straight chord missed the island crossing by over 25 m. Follow
    the viaduct from the station to the left bank, with the longer clear
    span on the right arm and the towpaths open below the girders.
    """
    return np.array(
        [
            (-710, 10.1, 405),
            (-691, 10.1, 420),
            (-674, 9.95, 432),
            (-650, 9.7, 445),
            (-636, 9.6, 452),
            (-618, 9.35, 460),
            (-600, 9.2, 467),
            (-580, 9.0, 474),
            (-560, 8.85, 481),
            (-540, 8.7, 489),
            (-530, 8.6, 492),
            (-509, 8.5, 498),
            (-494, 8.6, 500.5),
            (-478, 8.8, 502.5),
            (-460, 8.85, 503.5),
            (-438, 8.8, 503.5),
            (-420, 8.65, 502.5),
            (-398, 8.45, 500.5),
            (-380, 8.25, 498),
            (-365, 8.12, 495),
            (-360, 8.1, 494),
        ]
    )


def _rouelle(width, boxes, mesh):
    path = rouelle_path()
    axis = np.gradient(path[:, [0, 2]], axis=0)
    axis /= np.linalg.norm(axis, axis=1)[:, None]
    side = axis[:, ::-1] * [1, -1]
    parts = []

    def add(offset, lift, w, h, color):
        centers = path.copy()
        centers[:, [0, 2]] += side * offset
        centers[:, 1] += lift
        parts.append(mesh(_beam(centers, w, h, side), 8, color))

    add(0, -0.57, width, 1.14, [113, 109, 102])
    for sign in (-1, 1):
        add(sign * (width / 2 - 0.12), -0.4, 0.29, 1.95, [81, 100, 97])
        for rail in (1.45, 2.885):
            add(sign * rail, 0.07, 0.11, 0.14, [114, 110, 106])
    piers = []
    for i in np.flatnonzero(
        np.isin(path[:, 0], [-674, -650, -618, -530, -509, -478, -438, -398, -365])
    ):
        x, y, z = path[i]
        piers.append(
            ([x, y / 2 - 1, z], [width + 0.4, y, 3], [185, 172, 148], 8, axis[i])
        )
    parts.append(boxes(*zip(*piers)))
    return np.concatenate(parts)


def crossing(a, b, w, h, all_boxes, arches, boxes, mesh):
    """Fit the deck, parapets, posts and vaults as one continuous model."""
    if tuple(a) == (-617, 433):
        return _rouelle(w, boxes, mesh)
    vaults = np.concatenate(arches)
    profile = _PROFILES.get(tuple(a))
    if profile is None:
        return np.concatenate(
            (boxes(*zip(*all_boxes)), mesh(vaults, 21, [186, 173, 153]))
        )

    length = np.linalg.norm(np.subtract(b, a))
    axis = np.subtract(b, a) / length
    side = axis[::-1] * [1, -1]
    s, level = np.array(profile).T
    # Share the exact longitudinal cuts with the arch tops to avoid cracks.
    cuts = np.unique(((vaults[..., [0, 2]] - a) @ axis).round(6))
    station = np.r_[s[s < 0], cuts, s[s > length]]
    dy = np.interp(station, s, level) - h
    delta = np.column_stack(
        ((station - length / 2) * axis[0], dy, (station - length / 2) * axis[1])
    )
    parts = []
    short = []
    for center, size, color, kind, heading in all_boxes:
        if size[2] >= length:
            beam = _beam(center + delta, size[0], size[1], side)
            parts.append(mesh(beam, kind, color))
        else:
            short.append((center, size, color, kind, heading))
    # Continue the uprights to the end of each extended landing.
    for sign in (-1, 1):
        for d in np.r_[np.arange(s[0] + 0.2, 0, 3), np.arange(s[-1] - 0.2, length, -3)]:
            x, z = a + d * axis + sign * w * 0.49 * side
            short.append(([x, h + 0.43, z], [0.12, 0.87, 0.12], [56, 80, 74], 8, axis))
    posts = boxes(*zip(*short))
    pos = posts["pos"]
    d = (pos[:, [0, 2]] - a) @ axis
    pos[:, 1] += np.where(pos[:, 1] < 0, 0.0, np.interp(d, station, dy))
    parts.append(mesh(pos, posts["id"][::3, None], posts["rgb"][::3, None]))
    d = (vaults[..., [0, 2]] - a) @ axis
    vaults[..., 1] += np.interp(d, station, dy)
    parts.append(mesh(vaults, 21, [186, 173, 153]))
    return np.concatenate(parts)
