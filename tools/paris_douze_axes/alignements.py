"""Select safe kerbside tree bases using the signed road mask and the crowd trajectories."""

import csv
import sys
import zlib
from pathlib import Path

import numpy as np
import shapely as s

# isort: split
from sector import ROOT, VIADUCT, Site

# isort: split
from arbres import SOURCE, corridors
from paris_douze_aligre.build import plants, prior
from paris_douze_aligre.verify import unpack_trees
from promeneurs import ROUTES


def survey(folder, destination=SOURCE):
    m = Site(ROOT, folder)
    patch = prior()
    plants(patch, [])
    pages = dict(corridors())
    for i, (c, b, h, q) in patch.records.items():
        if i >= patch.base:
            continue
        pages[i] = (c, b, np.frombuffer(zlib.decompress(q), "<f4").reshape(-1, 9))
    with (folder / "items.csv").open() as f:
        items = list(csv.DictReader(f))
    barriers = [
        s.Point(float(r["x"]), float(r["z"])).buffer(
            3.7 if r["type"] == "crossing" else 1.36
        )
        for r in items
    ]
    barriers.extend(
        s.LineString([(x, z), (a, b)]).buffer(r + 0.99)
        for _, x, z, a, b, r, c in ROUTES
    )
    booked = s.STRtree(barriers)
    walking = s.STRtree(
        [s.LineString([(x, z), (a, b)]).buffer(r) for _, x, z, a, b, r, c in ROUTES]
    )
    prior_trees = s.STRtree(s.points(np.load(folder / "trees.npy")[:, ::2]))
    planted = []
    report = []
    for i, (count, size, q) in sorted(pages.items()):
        for j, tree in enumerate(q):
            p = tree[[0, 2]].astype(float)
            if not (5900 < p[0] < 7400 and 660 < p[1] < 1770) or m.distance(p) <= -0.64:
                continue
            sta, t, name, _kind, _ = m.road(p)
            side = p - sta
            if (
                name not in ("Avenue Daumesnil", "Rue Montgallet")
                or np.linalg.norm(side) > 15
            ):
                continue
            if s.distance(s.Point(p), VIADUCT) < 6:
                continue
            n = t[::-1] * [-1, 1]
            if n @ side < 0:
                n = -n
            result = [0, 0, 0, 0]
            options = []
            for v in (0, -0.92, 0.92, -1.75, 1.75, -2.61, 2.61):
                test = p + np.arange(0.18, 4.76, 0.11)[:, None] * n + t * v
                dist = m.distance(test)
                for k in np.flatnonzero((dist < -0.93) & (dist > -1.67)):
                    pos = test[k]
                    if any(np.linalg.norm(pos - pt) < 3.72 for pt in planted):
                        continue
                    point = s.Point(pos)
                    if m.near(booked, point, 0.025) or m.near(m.traffic, point, 1.92):
                        continue
                    if m.near(m.items, point, 1.23) or m.near(m.prior, point, 2.7):
                        continue
                    nearest = prior_trees.query(
                        point, predicate="dwithin", distance=3.63
                    )
                    if any(
                        s.distance(prior_trees.geometries[k], s.Point(p)) > 0.1
                        for k in nearest
                    ):
                        continue
                    wall = (
                        point.distance(m.walls.geometries[m.walls.nearest(point)])
                        - 0.85
                    )
                    viaduct = point.distance(VIADUCT) - 5.35
                    lim = min(wall, viaduct)
                    scale = min(
                        float(tree[3]), lim / (3.34 if tree[8] == 7 else 4.17), 1.25
                    )
                    if scale < 0.462:
                        continue
                    h = m.ground.height(*pos)
                    if h < 1.0 or abs(h - tree[1]) > 1.8:
                        continue
                    # Small trees carry low limbs. Check the entire projected crown
                    # below head height, not only the distance to the trunk.
                    if m.near(walking, point, 6.1):
                        sample = tree.copy()
                        sample[:4] = (pos[0], h - 0.164, pos[1], scale)
                        faces = unpack_trees([sample])
                        low = faces[faces[:, :, 1].min(axis=1) < h + 2.56]
                        footprint = s.multipoints(
                            low[:, :, ::2].reshape(-1, 2)
                        ).convex_hull
                        if m.near(walking, footprint, 0.78):
                            continue
                    cost = (
                        abs(v) * 0.81 + abs(-dist[k] - 1.12) + 0.035 * k - scale * 0.67
                    )
                    options.append((cost, (*pos, h, scale)))
                    if len(options) > 4:
                        break
                if options:
                    break
            if options:
                x, z, h, r = min(options)[1]
                result = [round(x, 4), round(h - 0.164, 4), round(z, 4), round(r, 4)]
                planted.append(np.array([x, z]))
            report.append((i, j, *p.round(4), *result))
    with destination.open("w", newline="") as f:
        csv.writer(f, lineterminator="\n").writerows(report)
    print(
        "Trees moved",
        len(planted),
        "cleared",
        len(report) - len(planted),
        "packets",
        sorted({r[0] for r in report}),
    )
    print(
        "Minimum pavement distance",
        round(float(-m.distance(np.asarray(planted)).max()), 3),
    )


if __name__ == "__main__":
    survey(*map(Path, sys.argv[1:]))
