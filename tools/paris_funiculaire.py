"""Stations and bed of the two independent inclined lifts at Montmartre.

The matching moving bodies and flight contacts are in paris_funicular.hpp.
All positions are metres. The local Z axis runs downhill towards Pigalle.
"""

from itertools import pairwise
from math import atan2

import numpy as np
import shapely as sh
from paris_cafes import sign
from paris_halles import nearby
from paris_halles_mesh import BALUSTRADE, CLOSE, FAR, LIME, MID, STONE, TRIM, WARM
from paris_plantes import Parterre
from paris_quais import GIRDER, PAPER, STEEL, TEAL, TRACK

# Midpoint of the two OSM lower station stops, heading of the common axis.
FRAME = (3895.125, -3064.81, atan2(-7.135, 107.41))
# Fit to the classified IGN ground corridor, 9 < s < 98 and |x| < 3.8.
GRADE, BASE = 0.35477840319, 51.153104663
PITCH = 2.82
POLISHED = (43, (183, 192, 188))
EDGE = (43, (66, 76, 80))
STEPS = (36, (166, 158, 142))
TURF = (31, (92, 132, 61), 22)


def level(s):
    return BASE + s * GRADE


class Bed(Parterre):
    def __init__(self):
        # The lower station has a pit. Cut the dry surface and make it
        # continuous up the grade rather than drawing a track through a road.
        self.setup(
            {"frame": FRAME, "controls": {}},
            [-6.48, -4.36, -4.235, -1.395, -1.267, 1.267, 1.395, 4.235, 4.36, 6.48],
            [
                -113.54,
                -110.46,
                -109.19,
                -108.65,
                -100.3,
                -99.2,
                -90.0,
                -60.0,
                -30.0,
                -8.0,
                -6.82,
                0.92,
                1.27,
                5.0,
                7.53,
            ],
        )

    def height(self, x, z):
        s = -z
        if s <= -1.27:
            return 54.07
        if s >= 109.19:
            return 89.91
        return float(
            np.interp(
                s,
                [-1.27, -0.92, 108.65, 109.19],
                [54.07, level(-0.92), level(108.65), 89.91],
            )
        )

    def floors(self, g):
        self.transition(g, STEPS)
        for a, b in pairwise(self.xx):
            x = abs((a + b) * 0.5)
            for s, t in pairwise(self.zz):
                mat = (
                    STEPS
                    if t <= -109.19 or s >= 1.27
                    else (
                        TURF
                        if x < 1.267 or x > 5.85
                        else STONE
                        if b - a < 0.4
                        else TRACK
                    )
                )
                g.slab(sh.box(a, s, b, t), self.height, mat)

    def cut_stations(self, patch, source):
        # The terminal shells were windowed apartment blocks, including
        # a disconnected rooftop object. Preserve all neighbouring faces.
        expected = {13426: (249, 4204, 20), 13427: (127, 2153, 22), 6892: (60, 709, 12)}
        for i, k, detail, size, _, mesh in nearby(source, self.cutout.bounds):
            if i not in expected:
                continue
            p = self.local(mesh["p"][:, :, [0, 2]])
            s, x = -p[:, :, 1], p[:, :, 0]
            cut = (
                (s.min(axis=1) > -8)
                & (s.max(axis=1) < 114)
                & (abs(x).max(axis=1) < 7.5)
            )
            if (len(mesh), size, cut.sum()) != expected.pop(i):
                raise ValueError(f"Unexpected station mesh {i}")
            patch.replace(i, len(mesh), size, k, detail, mesh[~cut])
        if expected:
            raise ValueError("Incomplete station pair")


def tracks(g):
    def p(x, s, h):
        return x, -s, level(s) + h

    for side in (-1, 1):
        x = side * PITCH
        # Continuously welded rails meet the underside of both moving cars.
        for u in (x - 0.781, x + 0.781):
            g.beam(
                p(u, -0.76, 0.076), p(u, 108.52, 0.076), 0.13, EDGE, FAR, 0.124, True
            )
            g.beam(
                p(u, -0.76, 0.144), p(u, 108.52, 0.144), 0.064, POLISHED, CLOSE, 0.034
            )
        g.beam(p(x, -0.75, 0.034), p(x, 108.5, 0.034), 0.043, STEEL, CLOSE)
        for i in range(12):
            s = 8.31 + 8.02 * i
            g.beam(
                p(x - 0.285, s, 0.085), p(x + 0.285, s, 0.085), 0.15, EDGE, CLOSE, 0.123
            )
        # A narrow maintenance stair on the outside of each line.
        a, b = sorted((4.388 * side, 5.576 * side))
        for i in range(171):
            s = 7.65 + i * 0.537
            top = level(s + 0.537) + 0.021
            g.quad(
                (a, -s, top),
                (b, -s, top),
                (b, -s - 0.537, top),
                (a, -s - 0.537, top),
                STEPS,
                CLOSE,
            )
            g.wall((a, -s), (b, -s), level(s), top, WARM, CLOSE)
    for x in (-5.645, 0, 5.645):
        g.beam(p(x, 7.53, 1.085), p(x, 99.81, 1.085), 0.065, STEEL, FAR)
        for i in range(67):
            s = 7.53 + i * (99.81 - 7.53) / 66
            g.beam(p(x, s, -0.035), p(x, s, 1.092), 0.051, PAPER, MID)
        if x:
            g.beam(p(x, 7.53, 0.39), p(x, 99.81, 0.39), 0.035, GIRDER, CLOSE)


def station(g, high):
    y = 89.956 if high else 54.098
    # The canopies slope towards the foot of the hill. Signed lengths
    # are in the same frame at both ends, keeping the track openings aligned.
    roof = (
        [-112.51, -110.17, -107.7, -105.18, -102.6, -99.97]
        if high
        else [-6.85, -4.72, -2.36, 0.0, 2.31, 4.71, 7.0]
    )
    profile = (
        [95.19, 95.16, 94.93, 94.504, 93.747, 92.987]
        if high
        else [59.722, 59.804, 59.759, 59.694, 59.557, 59.305, 58.646]
    )

    def top(z):
        return float(np.interp(z, roof, profile))

    a, b = roof[0], roof[-1]
    street, track = (a, b) if high else (b, a)
    direction = 1 if high else -1
    # Three islands with the central strip kept clear between the cabins.
    for l, r in [(-6.34, -4.257), (-1.367, 1.367), (4.257, 6.34)]:
        g.box(l, a, r, b, y - 4.1, y, STONE, FAR, cap=LIME)
        for x in (l + 0.087, r - 0.087):
            g.beam(
                (x, a, y + 0.008),
                (x, b, y + 0.008),
                0.108,
                (0, (213, 188, 115)),
                MID,
                0.019,
            )
    join = -108.16 if high else 1.1
    l, r = sorted((join, street))
    g.box(-6.34, l, 6.34, r, y - 4.19, y - 0.017, STONE, FAR, cap=LIME)
    for x in (-6.13, -1.251, 1.251, 6.13):
        for z in np.linspace(a + 0.2, b - 0.2, 4):
            g.post((x, z), 0.106, y - 0.091, top(z) - 0.074, STEEL, FAR, 8)
        for z, t in pairwise(roof):
            g.beam(
                (x, z, top(z) - 0.135),
                (x, t, top(t) - 0.135),
                0.153,
                GIRDER,
                FAR,
                0.216,
            )
        # Curving brackets over the platform ends.
        for z, d in ((a + 0.2, 1.0), (b - 0.2, -1.0)):
            g.beam(
                (x, z, top(z) - 1.33),
                (x, z + d * 1.97, top(z + d * 1.97) - 0.164),
                0.119,
                STEEL,
                MID,
            )
    for z in roof:
        g.beam(
            (-6.635, z, top(z) - 0.04),
            (6.635, z, top(z) - 0.04),
            0.084,
            POLISHED,
            FAR,
            0.122,
        )
    for z, t in pairwise(roof):
        g.quad(
            (-6.657, z, top(z)),
            (-6.657, t, top(t)),
            (6.657, t, top(t)),
            (6.657, z, top(z)),
            BALUSTRADE,
            FAR,
        )
        for x in (-4.2, -2.82, 0.0, 2.82, 4.2):
            g.beam(
                (x, z, top(z) + 0.014), (x, t, top(t) + 0.014), 0.049, POLISHED, CLOSE
            )
    for s in (-1, 1):
        x = 6.273 * s
        # Load-bearing end piers and glazed sides, never a wall across a rail.
        g.box(x - 0.109, a, x + 0.109, b, y - 3.98, y + 0.32, LIME, FAR)
        for z, t in pairwise(roof):
            g.quad(
                (x, z, y + 0.32),
                (x, t, y + 0.32),
                (x, t, top(t) - 0.12),
                (x, z, top(z) - 0.12),
                BALUSTRADE,
                FAR,
            )
            g.beam((x, z, y + 0.32), (x, z, top(z) - 0.1), 0.065, POLISHED, MID)
        for z in (y + 0.37, y + 2.35):
            g.beam((x, a, z), (x, b, z), 0.08, TEAL, MID)
        for x in (4.39 * s, 6.02 * s):
            g.post((x, track), 0.175, y - 3.8, y + 0.89, WARM, FAR, 6)
            g.post((x, track), 0.091, y + 0.86, top(track) - 0.31, STEEL, MID, 6)
        g.wall(
            (s * 4.38, track),
            (s * 6.04, track),
            y + 0.82,
            top(track) - 0.29,
            BALUSTRADE,
            FAR,
        )
        # Side windows open onto the pavement. Door openings remain clear.
        g.wall(
            (s * 2.961, street),
            (s * 6.071, street),
            y,
            top(street) - 0.17,
            BALUSTRADE,
            FAR,
        )
        for x in (2.961, 4.524, 6.071):
            g.post((s * x, street), 0.067, y, top(street) - 0.111, STEEL, MID, 5)
    g.wall(
        (-1.221, track), (1.221, track), y + 0.146, top(track) - 0.43, BALUSTRADE, FAR
    )
    g.beam((-1.241, track, y + 0.122), (1.241, track, y + 0.122), 0.133, STEEL, FAR)

    # Simple lettering with no external texture, oriented towards the street.
    def front(u, h, d):
        return (-u * direction, street - direction * d, h)

    g.quad(
        front(-5.52, y + 2.597, 0.142),
        front(5.52, y + 2.597, 0.142),
        front(5.52, y + 3.26, 0.142),
        front(-5.52, y + 3.26, 0.142),
        TEAL,
        FAR,
    )
    sign(
        g, front, "FUNICULAIRE DE MONTMARTRE", 0, y + 2.932, 10.64, 0.307, 0.185, PAPER
    )
    for x in (-2.452, -1.86, -1.22, 1.22, 1.86, 2.452):
        z = street + 1.837 * direction
        g.box(
            x - 0.084,
            z - 0.497,
            x + 0.084,
            z + 0.497,
            y - 0.051,
            y + 0.902,
            STEEL,
            FAR,
            cap=GIRDER,
        )
        g.box(
            x - 0.073, z - 0.298, x + 0.073, z - 0.127, y + 0.91, y + 1.05, TEAL, TRIM
        )
    g.beam((-6.28, street, y + 2.492), (6.28, street, y + 2.492), 0.14, GIRDER, FAR)
    for x in (-4.1, 4.1):
        g.beam(
            (x, street + 0.264 * direction, y + 2.389),
            (x, street + 1.94 * direction, y + 2.389),
            0.117,
            (14, (239, 222, 171)),
            CLOSE,
        )


def line(g):
    tracks(g)
    station(g, False)
    station(g, True)
