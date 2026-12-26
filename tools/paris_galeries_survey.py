"""OSM ways and IGN LiDAR HD roof/threshold sections, Dussoubs to Palestro."""

import argparse
import hashlib
import json
from pathlib import Path
from math import atan2

import numpy as np
from paris_beaubourg_frame import Frame

DATA = Path(__file__).with_name("paris_galeries.json")
TILE = "LHD_FXX_0652_6863_PTS_LAMB93_IGN69.copc.laz"
DIGEST = "bf4979640dd36f2cfcab89d81955326dcb23e5dc87c67c3eb6845ad4a198b3e1"
TRACES = [
    (23450070, [(4311.13, -865.38), (4325.11, -860.84), (4423.9, -833.54)]),
    (1224620082, [(4435.75, -825.71), (4472.75, -820.04), (4483.55, -815.66)]),
]


class Arcade:
    """Shear the final bays to follow the OSM bend. The long nave is straight."""

    def __init__(self, index):
        self.cerf = index == 0
        self.way, pts = TRACES[index]
        x, z = pts[0]
        dx, dz = np.subtract(pts[2 if self.cerf else 1], pts[0])
        self.frame = Frame(x, z, atan2(dz, dx))
        self.stations, self.shifts = self.frame.local(pts).T
        self.glass = (14.70, 92.6) if self.cerf else (11.4, 37.18)
        self.shop = (2.4, 114.6) if self.cerf else (2.1, 46.6)

    def shift(self, u):
        return np.interp(u, self.stations, self.shifts)

    def world(self, uv):
        u, v = np.moveaxis(np.asarray(uv), -1, 0)
        return self.frame.world(np.stack([u, v + self.shift(u)], -1))

    def local(self, xz):
        uv = self.frame.local(xz)
        uv[..., 1] -= self.shift(uv[..., 0])
        return uv

    def floor(self, u):
        return self.low + (self.high - self.low) * (u / self.stations[-1])


def survey(tile):
    import laspy

    with tile.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != DIGEST:
            raise ValueError("Unexpected IGN source tile")
    with laspy.CopcReader.open(tile) as cloud:
        p = cloud.query(
            bounds=laspy.copc.Bounds(
                np.array([652190, 6862897]), np.array([652395, 6862998])
            )
        )
    pos = np.column_stack([np.asarray(p.x) - 647900, 6862100 - np.asarray(p.y)])
    y, label = np.asarray(p.z) - 26.9, np.asarray(p.classification)
    sections = []
    for j in range(2):
        f = Arcade(j)
        u, v = f.local(pos).T
        end = f.stations[-1]
        a, b = f.glass
        # The Grand-Cerf ridge reflects mostly unclassified pulses. Reject
        # returns belonging to the floor, suspended fixtures or taller roofs.
        windows = [
            ("west", -1.1, 0.4, 1.3, 2, 6, 9),
            ("east", end - 0.4, end + 1.1, 1.3, 2, 6, 9),
            (
                "ridge",
                a + 0.6,
                b - 0.6,
                0.36,
                1 if f.cerf else 6,
                18 if f.cerf else 14,
                20 if f.cerf else 16,
            ),
        ]
        for name, at in [("west_roof", 3), ("east_roof", end - 4)]:
            windows.append((name, at - 1, at + 1, 1, 6, 20, 36))
        data = {"way": int(f.way), "axis": TRACES[j][1]}
        for key, start, stop, width, kind, lo, hi in windows:
            s = y[
                (u >= start)
                & (u <= stop)
                & (abs(v) < width)
                & (label == kind)
                & (y > lo)
                & (y < hi)
            ]
            if len(s) < 6:
                raise ValueError(f"{key} lacks returns")
            data[key] = dict(
                count=len(s), classification=kind, y=round(float(np.median(s)), 3)
            )
        sections.append(data)
    return dict(tile=TILE, sha256=DIGEST, sections=sections)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    cli.add_argument("--out", type=Path, default=DATA)
    opt = cli.parse_args()
    opt.out.write_text(json.dumps(survey(opt.directory / TILE), indent=2) + "\n")
