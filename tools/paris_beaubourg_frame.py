"""Survey frames shared by the offline Beaubourg tools. World X east, Z south."""

import math

import numpy as np

BOUNDS = (4390, -540, 4710, -140)
CENTRE = (4590.44, -372.54, math.radians(20.24))
MERRI = (4475.40, -211.40, 0.495)


class Frame:
    def __init__(self, x, z, angle):
        c, s = math.cos(angle), math.sin(angle)
        self.center = np.array([x, z])
        self.rotation = np.array([[c, s], [-s, c]])

    def local(self, xz):
        return (np.asarray(xz) - self.center) @ self.rotation.T

    def world(self, uv):
        return np.asarray(uv) @ self.rotation + self.center

    def from_frame(self, other, pts):
        return self.local(other.world(pts))


centre = Frame(*CENTRE)
merri = Frame(*MERRI)
