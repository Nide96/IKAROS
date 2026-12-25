"""Two-level approaches at Pont Alexandre III.

The roadway follows the installed IKP2 bridge axes. Below it a paved walk
joins the two ends of each bank independently of the carriageway. Cut only
dry triangles and preserve both waterlines down to the last packed vertex.
"""

from itertools import pairwise
from math import cos, sin, pi
import numpy as np
from paris_halles import nearby
import shapely as sh
from paris_halles_mesh import FAR, MID, STONE, WARM, LIME
from paris_ordres import vault
from paris_eustache import arc
from paris_plantes import Parterre

XC = -0.385
EXTENT = 20.009
RADIUS = 3.046
WALK = (41, (162, 153, 139), 1)
JOINT = (41, (134, 126, 116), 1)
CURB = (21, (169, 157, 137))
STEP = (21, (198, 187, 167))
IRON = (43, (51, 66, 61))
FLOOR = (36, (173, 167, 155), 6)
LIGHT = (14, (244, 205, 126))


class Berges(Parterre):
    keep_bank = True
    ground_ids = (5, 20)

    def __init__(self, site, side):
        self.sign = side
        self.center = 62.842 if side > 0 else 65.837
        self.end = 75.583 if side > 0 else 73.806
        self.shore = 52.573 if side > 0 else 50.787
        xx = sorted(
            XC + s * x
            for s in (-1, 1)
            for x in (
                9.939,
                10.051,
                19.631,
                20.127,
                20.427,
                20.761,
                24.597,
                24.913,
                25.251,
                31.216,
                33.261,
            )
        )
        zz = sorted(
            set(
                [
                    side * (self.center + t)
                    for t in (
                        -3.321,
                        -2.899,
                        -2.545,
                        -0.217,
                        0.217,
                        2.573,
                        2.916,
                        3.051,
                        3.481,
                        4.931,
                        6.45,
                        8.468,
                        9.133,
                        9.389,
                        11.02,
                        13.59,
                        14.511,
                        15.291,
                    )
                ]
                + [side * (self.end + t) for t in (-1.312, -0.237, 0.38, 1.525)]
            )
        )
        self.setup(site, xx, zz)

        # Follow the oblique edges of the lower quays instead of projecting
        # the old sloped service road through the arch. Leave the water intact.
        def lip(u):
            line = 53.51 - 0.119 * u + 1.71 if side > 0 else 57.072 + 0.125 * u + 2.45
            return side * min(self.center - 3.63, line)

        self.strip = sh.Polygon(
            [(u, lip(u)) for u in xx] + [(u, side * (self.center - 3.321)) for u in xx[::-1]]
        )
        self.inside = self.inside.union(self.strip)
        self.cutout = sh.transform(self.inside.buffer(0.592, join_style="mitre"), self.world)
        self.west, self.east = (
            self.levels["court_" + key][1] for key in (("sw", "se") if side > 0 else ("nw", "ne"))
        )

    def low(self, u):
        return self.west + (self.east - self.west) * (u + 31) / 62.0

    def height(self, u, v):
        t = self.sign * v - self.center
        w = abs(u - XC)
        low = self.low(u)
        # Select between grid rows. Subtracting the station from world
        # coordinates can round the 3.051 row just past its own value.
        # The terrain must only rise behind the masonry at t=3.046.
        if t < 3.26:
            return low
        if w < 20.5:
            # Leave clearance below both differently surfaced bridge lanes
            # until their last section, then blend to the unmodified avenue.
            q = self.sign * v - self.end
            target = 7.788 if w < 10 else 7.663
            a = min(1.0, max(0.0, (q + 1.312) / 1.31))
            return (1.0 - a) * 7.518 + a * target
        if w < 24.913:
            return (
                low
                + (7.766 - low) * min(1.0, max(0.0, (t - 3.37) / 10.603))
                - 0.159 * max(0, min(1, (14.66 - t) / 1.32))
            )
        if t < 9.21:
            return low + 0.017 * (t - 3.051)
        return 7.803 - 0.0023 * (w - 25)

    def replant(self, source, patch):
        """Keep the two north-bank trees off the new flights and above the low quay."""
        moved = []
        for i, layer, detail, size, _, mesh in nearby(source, self.cutout.bounds):
            if layer != 3:
                continue
            u, v = self.local(mesh[:, [0, 2]]).T
            embedded = sh.contains_xy(self.inside, u, v)
            if not embedded.any():
                continue
            new = mesh.copy()
            for j in np.flatnonzero(embedded):
                if not 20.5 < abs(u[j] - XC) < 24.9 or not -75 < v[j] < -66:
                    raise ValueError(f"Unexpected tree near Alexandre III: {i}/{j}")
                x = 28.416 if u[j] > XC else -28.911
                z = -78.452
                new[j, [0, 2]] = self.world((x, z))
                new[j, 1] = self.height(x, z) - 0.1
                moved.append(x)
            patch.replace(i, len(mesh), size, layer, detail, new)
        if sorted(moved) != [-28.911, 28.416]:
            raise ValueError("Both north flights must be clear of the old trees")

    def floors(self, g):
        self.transition(g, WALK)
        g.slab(self.strip, self.height, FLOOR)
        for l, r in pairwise(self.xx):
            for a, b in pairwise(self.zz):
                t = self.sign * (a + b) * 0.5 - self.center
                mat = FLOOR if t < 3.09 else WALK
                if b - a < 0.453 and t < 3.09:
                    mat = JOINT
                g.slab(sh.box(l, a, r, b), self.height, mat)

    def model(self, g):
        side = self.sign

        def z(t):
            return side * (self.center + t)

        def block(l, r, a, c, b, h, mat, reach=FAR):
            u, v = sorted((z(a), z(c)))
            g.box(XC + l, u, XC + r, v, b, h, mat, reach)

        # Separate piers leave a full width vaulted footpath. The abutment
        # on the water side starts exactly where the original arch ends.
        block(-EXTENT, EXTENT, self.shore - self.center, -RADIUS, -1.276, 7.435, STONE)
        block(-EXTENT, EXTENT, RADIUS, self.end - self.center - 0.341, 1.39, 7.102, STONE)
        # Recessed stone lining hides the vertical triangulated terrain riser.
        # The plinth and the impost stop short of the springing of the vault.
        block(-EXTENT, EXTENT, RADIUS - 0.094, RADIUS + 0.016, 1.693, 4.036, STONE)
        for k in (-1, 1):
            a, b = sorted((k * (RADIUS - 0.175), k * (RADIUS + 0.019)))
            block(-EXTENT, EXTENT, a, b, 3.812, 4.063, WARM, MID)
            block(-EXTENT, EXTENT, a, b, 1.711, 2.241, CURB, MID)
            for x in (-17.221, -11.71, -4.791, 4.791, 11.71, 17.221):
                block(x - 0.141, x + 0.141, a, b, 2.241, 3.812, WARM, MID)
        # A low wall returns on the two outer sides of each staircase.
        for s in (-1, 1):

            def face(u, h, d=0):
                return XC + s * (EXTENT + d), z(u), h

            if s == 1:
                vault(g, face, 0, 4.042, RADIUS, 2.551, 7.388, 2 * EXTENT, STONE, 20)
            else:
                arc(g, face, 0, 4.042, RADIUS, 0.23, 0.145, LIME, MID, 20, rise=2.551)
            for direction in (-1, 1):
                u = direction * (RADIUS + 0.116)
                g.beam(face(u, 1.77, 0.069), face(u, 4.082, 0.069), 0.245, LIME, FAR)
                for k in range(5):
                    a, b = sorted((s * (EXTENT - 0.117), s * (EXTENT + 0.198)))
                    l, r = sorted((direction * (RADIUS + 0.031), direction * (RADIUS + 0.631)))
                    block(a, b, l, r, 2.137 + 0.371 * k, 2.453 + 0.371 * k, WARM, MID)
            for k in range(17):
                a = (k + 0.5) * pi / 17
                g.beam(
                    face((RADIUS + 0.207) * cos(a), 4.042 + 2.754 * sin(a), 0.111),
                    face((RADIUS + 0.502) * cos(a), 4.042 + 3.031 * sin(a), 0.159),
                    0.22 if k != 8 else 0.389,
                    WARM,
                    MID,
                )
            for x in (4.791, 11.71, 17.221):
                g.beam(
                    (XC + s * x, z(-0.367), 6.541), (XC + s * x, z(0.367), 6.541), 0.106, LIGHT, MID
                )
            x = XC + s * 22.684
            low = self.low(x)
            start = 3.109
            end = 13.641
            plate = 7.777
            # Treads follow the rise over the old ramp. Connect the iron
            # handrails to the landings rather than running them into the quay.
            for k in range(32):
                a, b = [start + (end - start) * j / 32 for j in (k, k + 1)]
                y = low + (plate - low) * (k + 1) / 32.0
                l, r = sorted((z(a), z(b)))
                g.quad(
                    (x - 2.117, l, y), (x - 2.117, r, y), (x + 2.117, r, y), (x + 2.117, l, y), STEP
                )
                g.quad(
                    (x - 2.117, z(a), y - 0.224),
                    (x + 2.117, z(a), y - 0.224),
                    (x + 2.117, z(a), y),
                    (x - 2.117, z(a), y),
                    CURB,
                )
            for direction in (-1, 1):
                u = x + direction * 2.087
                g.beam(
                    (u, z(start), low + 0.095), (u, z(end), plate + 0.095), 0.274, LIME, FAR, 0.467
                )
                g.beam((u, z(start), low + 1.135), (u, z(end), plate + 1.135), 0.087, IRON, MID)
                for k in range(17):
                    v = z(start + (end - start) * k / 16)
                    b = low + (plate - low) * k / 16
                    g.post((u, v), 0.048, b + 0.056, b + 1.144, IRON, MID, 6)
            a, b = sorted((s * 24.756, s * 25.135))
            block(a, b, start, 9.921, 1.588, low + 0.155, CURB)
            g.beam(
                (x + s * 2.221, z(start), low - 0.309),
                (x + s * 2.221, z(end), plate - 0.309),
                0.336,
                STONE,
                FAR,
                1.017,
            )
            # Stone end wall at the top of the old sloped raster. Short
            # returns close its ends without entering the walking strip.
            a, b = sorted((s * 24.763, s * 33.119))
            block(a, b, 9.039, 9.595, 1.696, 7.824, STONE)
            block(a - 0.097, b + 0.097, 8.872, 9.734, 7.677, 7.957, LIME)
            for y in (8.149, 8.937):
                g.beam((XC + a, z(9.215), y), (XC + b, z(9.215), y), 0.082, IRON, MID)
            for k in range(23):
                g.post(
                    (XC + a + (b - a) * k / 22, z(9.215)),
                    0.049 if k % 11 == 0 else 0.024,
                    7.898,
                    8.95,
                    IRON,
                    MID,
                    6,
                )
            for k in range(15):
                y = 2.221 + 0.366 * k
                block(a, b, 8.984, 9.138, y, y + 0.074, CURB, MID)
            # Solid spandrel behind the inner string from the arch to the
            # top landing, containing the sloping infill between street levels.
            a, b = sorted((s * 19.982, s * 20.676))
            block(a, b, RADIUS, 13.64, 1.591, 7.687, STONE)
            block(a - 0.062, b + 0.062, RADIUS - 0.012, 13.738, 7.587, 7.836, LIME)
            # The far outside cheek follows the top edge of the stairs.
            for k in range(16):
                y = low + (plate - low) * (k + 1) / 16
                a, b = sorted((s * 24.651, s * 24.985))
                block(
                    a,
                    b,
                    start + (end - start) * k / 16,
                    start + (end - start) * (k + 1) / 16,
                    1.803,
                    y - 0.037,
                    CURB,
                )
