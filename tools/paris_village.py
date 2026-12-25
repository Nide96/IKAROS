"""Reopen the four Village Saint-Paul porches and pave the two inner walks.

No sidewalk, roof, street or tree is replaced. Coordinate system and open
references are listed in docs/v81/village.md.
"""

import argparse
import json
import re
from pathlib import Path

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_guichets_sol import recut
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import Mesh
from paris_village_survey import AXIS, DATA

BLOCK = 17423
# IKS3 wall anchors. The west central opening passes across the common
# boundary of two houses. Clip both sides up to the ceiling there.
WALLS = {
    293: (-29.082, -0.777, -22.733, -0.136),
    305: (-22.733, -0.136, -15.702, 1.498),
    263: (2.607, -17.678, 2.557, -26.856),
    265: (2.557, -26.856, -16.295, -27.626),
    281: (-1.958, -17.609, 2.607, -17.678),
    367: (7.357, -26.713, 2.557, -26.856),
    369: (2.557, -26.856, 2.607, -17.678),
    371: (2.607, -17.678, 7.928, -17.832),
    319: (3.315, 17.711, -5.366, 17.017),
    339: (-25.099, 25.610, 9.132, 27.517),
    245: (-16.295, -27.626, -49.819, -29.705),
    249: (-51.480, -21.509, -30.285, -19.657),
    203: (-24.004, 13.593, -34.495, 11.743),
    211: (-40.997, 23.158, -25.099, 25.610),
}


def notch(pair, uv, left, right, ceiling):
    """Split a generic rectangular wall. Retain the original material,
    orientation and atlas phase, including the cropped storey upstairs."""
    low, high = pair["p"][0, [0, 2], 1].astype(float)
    if not low < ceiling < high:
        raise ValueError("Invalid height at Saint-Paul")
    a, b = uv[0, :2, 0]
    t0, t1 = np.clip(sorted(((left - a) / (b - a), (right - a) / (b - a))), 0.0, 1.0)
    if t1 <= t0:
        raise ValueError("Porch missed wall")
    for start, end, bottom in ((0.0, t0, low), (t0, t1, ceiling), (t1, 1.0, low)):
        if end - start < 1e-7:
            continue
        out = pair.copy()
        s = np.array([start, end, end, start, end, start]).reshape(2, 3, 1)
        z = (bottom - low) / (high - low)
        t = np.array([z, z, 1.0, z, 1.0, 1.0]).reshape(2, 3, 1)
        for key in ("p", "uv"):
            corners = pair[key].astype(float)
            a0, b0, b1 = corners[0]
            a1 = corners[1, 2]
            out[key] = (1.0 - t) * (a0 + s * (b0 - a0)) + t * (a1 + s * (b1 - a1))
        yield out


def openings(mesh, frame, h):
    # Find exact source quads by endpoints even after an unrelated
    # replacement elsewhere in the block shifts its triangle offsets.
    uv = frame.local(mesh["p"][:, :, ::2])
    keep = np.ones(len(mesh), dtype=bool)
    clipped = []
    specs = []

    def cut(ids, centre, radius, ceiling):
        corners = {}
        for idx in ids:
            ref = np.array(WALLS[idx]).reshape(2, 2)
            sel = np.max(abs(uv[:, :2] - ref), axis=(1, 2)) < 0.002
            sel &= mesh["p"][:, :2, 1].max(axis=1) < 7.0
            (j,) = np.nonzero(sel)[0]
            q = mesh[j : j + 2]
            if (
                not keep[j : j + 2].all()
                or not (q["id"] == (27 if idx in (263, 369) else 15)).all()
                or not np.array_equal(q["p"][0, [0, 2]], q["p"][1, :2])
                or not np.array_equal(q["p"][0, 1, ::2], q["p"][0, 2, ::2])
                or not np.array_equal(q["p"][0, 0, ::2], q["p"][1, 2, ::2])
            ):
                raise ValueError(f"Unexpected surface near porch {idx}")
            keep[j : j + 2] = False
            (a, b), (x, y) = uv[j, :2]
            left, right = centre - radius, centre + radius
            for key, point in enumerate((left, right)):
                if min(a, x) <= point <= max(a, x):
                    corners[key] = (point, b + (y - b) * (point - a) / (x - a))
            clipped.extend(notch(q, uv[j : j + 2], left, right, ceiling))
        return corners

    for name, left, west, right, east, radius, clear in (
        ("central_west", (265, 367), 2.06, (281, 371), 2.1, 1.46, 3.04),
        ("central_east", (319,), 1.76, (339,), 1.04, 1.27, 3.12),
        ("rabelais_west", (245,), -36.63, (249,), -36.89, 1.43, 3.26),
        ("rabelais_east", (203,), -32.94, (211,), -35.6, 1.30, 2.91),
    ):
        court = h[name.split("_")[0] + "_inner_" + name.split("_")[1][0]]
        ceiling = court + clear
        a = cut(left, west, radius, ceiling)
        b = cut(right, east, radius, ceiling)
        if name == "central_west":
            cut((263, 369), west, radius, ceiling)
        specs.append((name, (a[0], a[1], b[1], b[0]), ceiling))
    # Two recessed gallery bays on the courtyard side. The cut stops
    # short of the end walls and leaves the shared corner pier intact.
    for index in (293, 305):
        x1, _, x2, _ = WALLS[index]
        edge = cut((index,), 0.5 * (x1 + x2), 0.5 * (x2 - x1) - 0.37, h["link"] + 3.12)
        specs.append(("gallery", (edge[0], edge[1]), h["link"] + 3.12))
    if int((~keep).sum()) != 28:
        raise ValueError("Unexpected wall count")
    return np.concatenate([mesh[keep], *clipped]), specs


def porches(root, patch, frame, h):
    bounds = sh.transform(sh.box(-40, -31, 5, 28), frame.world).bounds
    for i, layer, detail, size, _, mesh in nearby(root, bounds):
        if i != BLOCK:
            continue
        if layer != 1 or detail:
            raise ValueError("Expected ordinary building walls")
        if i in patch.structures:
            mesh = patch.building(i)
        new, specs = openings(mesh, frame, h)
        if i in patch.structures:
            patch.rebuild_structure(i, new)
        else:
            patch.replace(i, len(mesh), size, layer, detail, new)
        print(
            f"Village Saint-Paul: 28 wall triangles clipped, {len(mesh)} to {len(new)} faces in {i}."
        )
        return specs
    raise ValueError("No matching Saint-Paul block")


# Rounded islands retain every existing trunk. Courtyard paving stops
# within the four porches, behind the line of either street facade.
BEDS = (
    [(-38.75, -16.2), (-34.8, -15.9), (-33.24, -7.3), (-35.42, -4.88), (-37.92, -6.6)],
    [
        (-14.63, -10.65),
        (-10.2, -11.99),
        (-5.71, -10.2),
        (-4.2, -6.28),
        (-6.48, -3.78),
        (-11.82, -2.36),
        (-14.23, -4.41),
    ],
    [(-46.6, 1.31), (-43.18, 0.35), (-41.8, 1.3), (-41.17, 4.35), (-45.11, 5.75)],
)


class Courts:
    def __init__(self, specs):
        central = sh.Polygon(
            [
                (-15.9, -14.9),
                (-9, -14.9),
                (-9, -13.75),
                (-1.85, -13.66),
                (-2.01, -18.17),
                (7.64, -18.22),
                (9.63, -7.82),
                (7.47, -0.74),
                (6.68, 12.42),
                (4.34, 12.55),
                (3.36, 17.93),
                (-5.62, 17.36),
                (-4.02, 6.69),
                (-11.3, 5.8),
                (-12.4, 16.33),
                (-21.0, 15.87),
                (-20.45, 11.8),
                (-24.4, 11.73),
                (-24.4, -0.54),
                (-15.9, -0.3),
            ]
        )
        rabelais = sh.Polygon(
            [
                (-46, -21.33),
                (-30.11, -19.9),
                (-28.93, -1.03),
                (-23.56, -0.44),
                (-23.91, 13.88),
                (-34.68, 11.84),
                (-34.48, 9.71),
                (-38.74, 9),
                (-39.6, 13.39),
                (-50, 11.99),
                (-50.2, 3.57),
                (-48.52, -6.38),
                (-46.7, -6.27),
            ]
        )
        tunnels = []
        for name, opening, _ in specs:
            if name == "gallery":
                continue
            a, b, c, d = opening
            pad = 0.32 if name.endswith("_west") else -0.32
            street_edge = (a, b) if pad > 0 else (c, d)
            tunnels.append(
                sh.Polygon(
                    [
                        (x, y + pad) if (x, y) in street_edge else (x, y)
                        for x, y in (a, b, c, d)
                    ]
                )
            )
        self.extent = sh.union_all([central, rabelais, *tunnels])
        self.gardens = [
            sh.Polygon(bed).buffer(-0.83).buffer(0.83, quad_segs=5) for bed in BEDS
        ]
        self.zones = [(self.extent, 36, (165, 163, 148), 6)]
        # Slab strips outside the workshops, inset rain channels on the
        # link and the russet brick threshold of the half-timbered porch.
        slabs = (
            sh.box(-3.92, 5.87, -0.37, 18),
            sh.box(4.49, -1.2, 9.96, 15),
            sh.box(-30, -2.6, -14, 1.53),
            sh.box(-31, 5.6, -23.9, 14.4),
        )
        for shape in slabs:
            self.zones.append((shape.intersection(self.extent), 36, (191, 181, 163), 0))
        for i in (0, 1):
            line = (
                sh.LineString(
                    [(-31, 1.28), (-23.3, 1.79), (-15.53, 2.34), (-12.4, 1.88)]
                )
                if not i
                else sh.LineString([(-0.33, 2.21), (-0.86, -4.2), (-0.95, -15.7)])
            )
            self.zones.append(
                (
                    line.buffer(0.069, quad_segs=2).intersection(self.extent),
                    36,
                    (94, 94, 83),
                    0,
                )
            )
        self.zones.append((tunnels[0], 36, (151, 119, 99), 6))
        for bed in self.gardens:
            if not self.extent.contains(bed):
                raise ValueError("Garden outside inner courtyard")
            self.zones.extend(
                [
                    (bed.buffer(0.12), 36, (105, 106, 98), 6),
                    (bed, 36, (197, 186, 165), 0),
                    (bed.buffer(-0.17), 31, (109, 131, 69), 22),
                ]
            )
        self.edges = sh.union_all([shape.boundary for shape, *_ in self.zones])

    def profile(self, coords, initial):
        return initial

    def label(self, uv, mesh):
        for shape, id_, col, tag in self.zones:
            inside = sh.contains_xy(shape, *uv.mean(1).T)
            mesh["id"][inside] = id_
            mesh["rgb"][inside] = col
            mesh["tag"][inside] = tag
            mesh["uv"][inside] = uv[inside]


def preceding(root):
    reader = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([a-z]+\.ikh)"', reader.split("districtFiles{")[1].split("};")[0]
    )
    names = names[: names.index("maraisnord.ikh") + 1]
    for name in ("sens.ikh", "miron.ikh", "morland.ikh"):
        if (root / name).is_file():
            names.append(name)
    return names


def build(root, data, out):
    from paris_village_cours import decorate

    frame = Frame(*AXIS)
    patch = Overlay(root, after=preceding(root))
    h = {key: item["height"] for key, item in data["heights"].items()}
    specs = porches(root, patch, frame, h)
    courts = Courts(specs)
    blocks = recut(root, patch, courts, frame.local, frame.world, "Village Saint-Paul")
    print("Shared blocks", sorted(patch.records))
    g = Mesh(frame.world)
    decorate(g, courts, specs, frame, np.concatenate(blocks))
    patch.add(g)
    patch.save(out)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--survey", type=Path, default=DATA)
    cli.add_argument("--out", type=Path)
    opt = cli.parse_args()
    build(
        opt.source,
        json.loads(opt.survey.read_text()),
        opt.out or opt.source / "village.ikh",
    )
