"""Recompute the small IKA1 control set from raw IGN LiDAR HD COPC files.

Optional, offline. Uses laspy with lazrs. Put the six referenced source
tiles in --lidar. The renderer never needs point clouds, Python or a network.
"""

import argparse
import hashlib
import json
from pathlib import Path

import laspy
import numpy as np
from laspy.copc import Bounds
from paris_architecture import ROOT, landmark_frame, monuments, surfaces, unit

SOURCE = "https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/"
DIGESTS = {
    "0648_6864": "5f3e215737f5be3a461cc59b16cd23fa77c5eecb4a756944df7b00fa04f839ea",
    "0648_6865": "d8d9c278c6473d8801d2cfd1746b79ea8cb39d1fa060c9be28ee2b01fe2adc1a",
    "0650_6863": "979c5aeec48dca1b1782cf475d6c91e76369992ae27105530425d7e707d0e0dd",
    "0650_6864": "1826795b852b5b4430f5b5ea617b848999036b70b7a504e4b43fd8a5b083ea11",
    "0651_6863": "d6deddeea7bd065cdefb51bc77e44544884fa3abc60f151f73e4c5a16261260d",
    "0652_6863": "bf4979640dd36f2cfcab89d81955326dcb23e5dc87c67c3eb6845ad4a198b3e1",
}


def points(folder, tiles, x0, z0, x1, z1):
    samples = []
    for tile in tiles:
        path = folder / f"LHD_FXX_{tile}_PTS_LAMB93_IGN69.copc.laz"
        with laspy.CopcReader.open(str(path)) as r:
            origin = np.array([647900, 6862100, 26.9])
            b = Bounds(origin + [x0, -z1, 5], origin + [x1, -z0, 120])
            p = r.query(bounds=b)
            mask = np.isin(p.classification, [1, 6])
            samples.append(
                np.column_stack(
                    [
                        np.asarray(p.x)[mask] - 647900,
                        np.asarray(p.z)[mask] - 26.9,
                        6862100 - np.asarray(p.y)[mask],
                    ]
                )
            )
    return np.concatenate(samples)


def measure_sites(folder):
    sites = {}
    for name, mesh in monuments(ROOT):
        arc = name == "paris-arc-de-triomphe"
        if not arc and name != "paris-madeleine":
            continue
        origin, axes = landmark_frame(name, mesh)
        x, _, z = origin
        cloud = points(
            folder,
            ["0648_6864", "0648_6865"] if arc else ["0650_6864"],
            x - 67,
            z - 67,
            x + 67,
            z + 67,
        )
        u, y, d = ((cloud - origin) @ axes.T).T
        inside = (abs(u) < 21) & (abs(d) < (13 if arc else 51))
        if arc:
            # One depth interval per spandrel, in the two facade frames.
            masks = [
                (u * sign > 5)
                & (u * sign < 12)
                & (y > 55)
                & (y < 65)
                & (d * face > 10)
                & (d * face < 12.5)
                for face in (1, -1)
                for sign in (-1, 1)
            ]
        else:
            # Exclude roof and steps further out than the pediment.
            masks = [(abs(u) < 11) & (y > 38.4) & (y < 44.6) & (d > 49.2) & (d < 51.1)]
        stats = []
        for mask in masks:
            depths = abs(d[mask])
            if len(depths) < 6:
                raise ValueError(f"{name} needs a manual check")
            stats.append(
                [
                    len(depths),
                    *np.round(np.percentile(depths, [10, 50, 95]), 3).tolist(),
                ]
            )
        sites[name] = {
            "samples": int(inside.sum()),
            "crown": round(float(np.percentile(y[inside], 99.9)), 3),
            "depth": stats,
        }
    return sites


def roof_height(p, roofs):
    """Highest pitch under each return, not the height of the closest vertex."""
    h = np.full(len(p), -np.inf)
    for tri in roofs["p"].astype(float):
        a = tri[0]
        verts = tri[:, [0, 2]]
        lo, hi = verts.min(0), verts.max(0)
        q = np.flatnonzero(
            (p[:, 0] >= lo[0])
            & (p[:, 0] <= hi[0])
            & (p[:, 2] >= lo[1])
            & (p[:, 2] <= hi[1])
        )
        if not len(q):
            continue
        m = verts[1:] - verts[0]
        if abs(np.linalg.det(m)) < 0.001:
            continue
        uv = (p[q][:, [0, 2]] - verts[0]) @ np.linalg.inv(m)
        ok = (uv >= 0).all(axis=1) & (uv.sum(axis=1) <= 1.0)
        sample = a[1] + uv[ok] @ (tri[1:, 1] - a[1])
        h[q[ok]] = np.maximum(h[q[ok]], sample)
    return h


def clusters(p):
    # 42 cm connectivity on returns above the fitted pitch. Avoid adding
    # a chimney to an entire raised storey, adjoining roof or a tree.
    step = 0.42
    cells = {}
    for i, cell in enumerate(np.floor(p[:, [0, 2]] / step).astype(int)):
        cells.setdefault(tuple(cell), []).append(i)
    while cells:
        queue = [next(iter(cells))]
        ids = []
        while queue:
            x, z = queue.pop()
            if (x, z) not in cells:
                continue
            ids.extend(cells.pop((x, z)))
            queue.extend((x + i, z + j) for i in (-1, 0, 1) for j in (-1, 0, 1))
        if len(ids) >= 6:
            yield np.array(ids)


def stacks(folder):
    walls = json.loads((ROOT / "facades.json").read_text())["walls"]
    _, roofs = surfaces(ROOT, walls)
    center = roofs["p"].mean(1)[:, [0, 2]]
    cloud = np.concatenate(
        [
            points(
                folder, ["0650_6864", "0650_6863", "0651_6863"], 2500, -1080, 3320, -640
            ),
            points(folder, ["0651_6863", "0652_6863"], 3680, -510, 4300, -120),
        ]
    )
    cloud = cloud[cloud[:, 1] > 18]
    result = []
    for wall in walls:
        a, b = np.array(wall["edge"])
        t = unit(b - a)
        axes = np.column_stack([t, t[::-1] * [1, -1]])
        u, d = ((cloud[:, [0, 2]] - a) @ axes).T
        p = cloud[(u > 0.7) & (u < np.linalg.norm(b - a) - 0.7) & (d > 4.5) & (d < 20)]
        x, z = ((center - a) @ axes).T
        planes = roofs[(x > -6) & (x < np.linalg.norm(b - a) + 6) & (z > -1) & (z < 26)]
        h = roof_height(p, planes)
        select = (p[:, 1] > h + 0.86) & (p[:, 1] < h + 4.4) & (h > 19.0)
        p = p[select]
        for group in clusters(p):
            patch = p[group]
            xz = patch[:, [0, 2]].mean(0)
            bounds = np.ptp(patch[:, [0, 2]] @ axes, axis=0)
            if min(bounds) < 0.16 or max(bounds) > 2.7 or min(bounds) > 1.21:
                continue
            top = np.percentile(patch[:, 1], 90)
            if any(np.linalg.norm(xz - [s[0], s[2]]) < 3.2 for s in result):
                continue
            deep = bounds[1] > bounds[0]
            axis = axes[:, int(deep)]
            w = np.clip(max(bounds) + 0.21, 0.86, 2.1)
            depth = np.clip(min(bounds) + 0.16, 0.52, 0.89)
            corners = (
                xz
                + np.array([[0, 0], [1, 1], [1, -1], [-1, -1], [-1, 1]])
                @ np.array([axis * w, axis[::-1] * [1, -1] * depth])
                * 0.5
            )
            roof = roof_height(
                np.column_stack([corners[:, 0], np.zeros(5), corners[:, 1]]), planes
            )
            if top - roof.max() < 0.85 or top - roof.min() > 3.8 or np.ptp(roof) > 1.5:
                continue
            result.append(
                [
                    *np.round(
                        [xz[0], roof.min(), xz[1], top, *axis, w, depth], 4
                    ).tolist(),
                    len(group),
                ]
            )
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--lidar", type=Path, default=ROOT.parents[1] / ".work/paris/data/lidar"
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=Path(__file__).with_name("paris_architecture.json"),
    )
    args = parser.parse_args()
    for tile, digest in DIGESTS.items():
        path = args.lidar / f"LHD_FXX_{tile}_PTS_LAMB93_IGN69.copc.laz"
        if not path.exists():
            raise FileNotFoundError(SOURCE + path.name)
        with path.open("rb") as f:
            if hashlib.file_digest(f, "sha256").hexdigest() != digest:
                raise ValueError(f"Incorrect source {tile}")
    sites = measure_sites(args.lidar)
    chimneys = stacks(args.lidar)
    print(sites, len(chimneys), "roof clusters")
    args.output.write_text(
        json.dumps({"sites": sites, "stacks": chimneys}, indent=2) + "\n"
    )
