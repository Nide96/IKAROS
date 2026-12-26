"""Survey the south-to-north passage axes in the IKAROS metric frame."""

import argparse
import hashlib
import json
from math import atan2
from pathlib import Path

import numpy as np
from paris_beaubourg_frame import Frame

DATA = Path(__file__).with_name("paris_boulevards.json")
TILE = "LHD_FXX_0651_6864_PTS_LAMB93_IGN69.copc.laz"
DIGEST = "4060bcd8838f80bf581e1af60a4f4cc2893fcece85fa8b4dea76f9c99cdc24ee"

# OSM. Retain the short kink at Saint-Marc, both elbows and the entire
# staircase. The Verdeau bend is in way 108264420 itself.
P = [(3797.01, -1473.41), (3801.14, -1498.36), (3821.50, -1601.77)]
J = [(3828.79, -1635.93), (3851.94, -1721.68), (3841.86, -1723.86), (3852.0, -1765.64)]
V = [(3854.15, -1777.05), (3863.83, -1846.86), (3871.52, -1852.49)]
# Half-width, glazed span and extent of shops are architectural estimates.
AXES = (
    ("panoramas", 152319685, P, 1.62, (37.6, 117.7), (0.72, 128.6)),
    ("jouffroy", 108264426, J[:2], 1.86, (22.1, 89.7), (1.4, 86.18)),
    ("marches", 655016265, J[1:3], 1.52, None, None),
    ("jouffroy_nord", 655016267, J[2:], 1.56, (1.95, 33.55), (2.37, 41.59)),
    ("verdeau", 108264420, V[:2], 1.72, (18.0, 57.0), (1.4, 68.12)),
    ("faubourg", 108264420, V[1:], 1.52, None, None),
)
# Wall block, first triangle. Names follow the adjacent street.
FRONTS = {
    (0, 0): (14039, 206),
    (0, 1): (14038, 249),
    (1, 0): (14038, 487),
    (3, 1): (14068, 492),
    (4, 0): (14068, 232),
    (5, 1): (14067, 446),
}


class Axis:
    soffit = 4.62

    def __init__(self, i):
        self.index = i
        self.name, self.way, pts, self.width, self.glass, self.shop = AXES[i]
        dx, dz = np.subtract(pts[-1], pts[-2])
        self.frame = Frame(*pts[-1], atan2(dz, dx))
        self.length = -self.frame.local(pts[0])[0]
        self.frame.center = self.frame.world((-self.length, 0))
        self.us, self.vs = self.frame.local(pts).T
        self.start, self.end = 0.0, self.length

    def world(self, uv):
        u, v = np.moveaxis(np.asarray(uv), -1, 0)
        return self.frame.world(np.stack([u, v + np.interp(u, self.us, self.vs)], -1))

    def local(self, xz):
        uv = self.frame.local(xz)
        uv[..., 1] -= np.interp(uv[..., 0], self.us, self.vs)
        return uv

    def floor(self, u):
        if self.index == 2:
            return self.low + (self.high - self.low) * np.clip((u - 3.35) / 3.6, 0, 1)
        # Continuous flat landings where the two perpendicular corridors overlap.
        start = 1.95 if self.index in (3, 5) else 0.0
        end = self.length - (1.95 if self.index in (1, 4) else 0.0)
        return self.low + (self.high - self.low) * np.clip(
            (u - start) / (end - start), 0.0, 1.0
        )


def survey(tile):
    import laspy

    with tile.open("rb") as file:
        if hashlib.file_digest(file, "sha256").hexdigest() != DIGEST:
            raise ValueError("Check source tile")
    with laspy.CopcReader.open(tile) as cloud:
        p = cloud.query(
            bounds=laspy.copc.Bounds(
                np.array([651670, 6863550]), np.array([651800, 6863998])
            )
        )
    pos = np.column_stack([np.asarray(p.x) - 647900, 6862100 - np.asarray(p.y)])
    y, label = np.asarray(p.z) - 26.9, np.asarray(p.classification)
    sections = []
    for i, (_, way, pts, *_) in enumerate(AXES):
        f = Axis(i)
        u, v = f.local(pos).T
        data = dict(way=way, axis=pts)

        def record(key, sel):
            if sel.sum() < 5:
                raise ValueError(f"{f.name} {key}: too few returns")
            data[key] = dict(count=int(sel.sum()), y=round(float(np.median(y[sel])), 3))

        # Never fit the interior floor to classified points on the roofs.
        for end in (0, 1):
            if (i, end) in FRONTS or (i, end) == (3, 0):
                origin = end * f.length
                offset = -0.75 if (i, end) == (3, 1) else (0.52 if end else -0.52)
                record(
                    "north" if end else "south",
                    (abs(v) < 1.45)
                    & (label == 2)
                    & (
                        abs(u - origin - offset)
                        < (0.50 if (i, end) == (3, 1) else 0.87)
                    ),
                )
        if f.glass:
            lo, hi = f.glass
            record(
                "crest",
                (abs(v) < 0.25)
                & (u > lo + 0.3)
                & (u < hi - 0.3)
                & (y > 15)
                & (y < 23)
                & np.isin(label, [1, 6]),
            )
        sections.append(data)
    return dict(tile=TILE, sha256=DIGEST, sections=sections)


def axes():
    data = json.loads(DATA.read_text())
    if data["sha256"] != DIGEST:
        raise ValueError("Check survey")
    result = [Axis(i) for i in range(len(AXES))]
    s = data["sections"]
    # OSM records ten upward steps from the north hall to the south.
    # No usable ground returns on the upper landing. Infer the riser.
    landing = s[3]["south"]["y"]
    ends = [
        (s[0]["south"]["y"], s[0]["north"]["y"]),
        (s[1]["south"]["y"], landing + 1.65),
        (landing + 1.65, landing),
        (landing, s[3]["north"]["y"]),
        (s[4]["south"]["y"], 6.24),
        (6.24, s[5]["north"]["y"]),
    ]
    for f, d, pair in zip(result, s, ends, strict=True):
        f.low, f.high = pair
        if f.way != d["way"] or d["axis"] != list(map(list, AXES[f.index][2])):
            raise ValueError("Check axis")
        if f.glass:
            f.ridge = d["crest"]["y"]
    return result


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    cli.add_argument("--out", type=Path, default=DATA)
    opt = cli.parse_args()
    opt.out.write_text(json.dumps(survey(opt.directory / TILE), indent=2) + "\n")
