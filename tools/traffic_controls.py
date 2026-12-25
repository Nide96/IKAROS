"""Find junctions and pedestrian crossings on the packaged IKT1 roads.

The tiny IKJ1 sidecar only stores geometry (indices, walking surface heights).
The game controls arrivals, spacing and signal phases. Re-run after changing
the circuits. Use the same solver and collision shapes for both cities.
"""

import argparse
import collections
import struct
import subprocess
import tempfile
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree
if __package__:
    from . import traffic_freeways
else:
    import traffic_freeways

ROOT = Path(__file__).resolve().parents[1]
NONE = (0xFFFFFFFF, 0, 0)


def load(path):
    routes, phases = [], []
    with path.open("rb") as f:
        magic, count, parked = struct.unpack("<4sII", f.read(12))
        if magic != b"IKT1":
            raise ValueError(path)
        for _ in range(count):
            n, _, phase = struct.unpack("<III", f.read(12))
            routes.append(np.fromfile(f, "<f4", n * 3).reshape(-1, 3).astype(float))
            phases.append(phase)
        cars = np.fromfile(f, "<f4", parked * 6).reshape(-1, 6)
    return routes, phases, cars


class Network:
    def __init__(self, city):
        self.city = city
        self.path = ROOT / "assets" / city
        self.routes, phases, parked = load(self.path / "traffic.ikt")
        self.sizes = np.array(list(map(len, self.routes)))
        self.starts = np.cumsum(self.sizes) - self.sizes
        self.group = np.repeat(np.arange(len(self.routes)), self.sizes)
        self.index = np.arange(len(self.group)) - self.starts[self.group]
        self.time = self.index * 0.25 - np.array(phases)[self.group] / 16.0
        self.points = np.concatenate(self.routes)
        self.xz = self.points[:, [0, 2]]
        chord = np.vstack([np.roll(q, -1, 0) - np.roll(q, 1, 0) for q in self.routes])[
            :, [0, 2]
        ]
        self.speed = np.linalg.norm(chord, axis=1) * 2
        self.axis = chord * 2 / self.speed[:, None]
        self.tree = cKDTree(self.xz)
        self.parked = cKDTree(parked[:, [0, 2]])
        self.walks = None
        if city == "perth":
            self.walks = cKDTree(
                np.concatenate(load(self.path / "walks.ikt")[0])[:, [0, 2]]
            )

    def back(self, i, k):
        group = self.group[i]
        return self.starts[group] + (self.index[i] - k) % self.sizes[group]

    def lane(self, i, k):
        return (self.group[i], self.index[self.back(i, k)], self.index[i])

    def post(self, lane):
        i = self.starts[lane[0]] + lane[1]
        x, z = self.axis[i]
        sign = -1 if self.city == "perth" else 1
        return self.xz[i] + 2.85 * self.axis[i] + sign * 2.35 * np.array([-z, x])

    def intersections(self):
        # Include merges where two turning paths share a conflict area,
        # not just literal intersections of centre lines. Exclude parallel
        # queues and bridges. Score the nearest crossing in each cluster.
        a, b = self.tree.query_pairs(3.12, output_type="ndarray").T
        keep = (self.group[a] != self.group[b]) & (
            abs(self.points[a, 1] - self.points[b, 1]) < 0.45
        )
        a, b = a[keep], b[keep]
        cos = abs(np.sum(self.axis[a] * self.axis[b], axis=1))
        score = np.linalg.norm(self.xz[a] - self.xz[b], axis=1) + 0.75 * cos
        ranked = np.argsort(np.where(cos < 0.88, score, np.inf))
        pairs = []
        chosen = set()
        for ix in ranked:
            if cos[ix] >= 0.88:
                break
            i, j = a[ix], b[ix]
            key = (self.group[i], self.group[j], *np.floor(self.xz[i] / 12).astype(int))
            if key not in chosen:
                chosen.add(key)
                pairs.append((i, j))
        candidates = []
        for i, j in pairs:
            g, h = self.group[[i, j]]
            if self.city == "paris" and (g == 0 or h == 0):
                continue
            if min(self.sizes[[g, h]]) >= 128:
                # The two opposed green windows are eight seconds apart.
                # Move a stop line upstream to leave room for the turn.
                options = []
                for p in range(3, 14):
                    for q in range(3, 14):
                        x, y = self.back(i, p), self.back(j, q)
                        lengths = np.linalg.norm(
                            self.xz[[i, j]] - self.xz[[x, y]], axis=1
                        )
                        if lengths.min() < 5.8 or lengths.max() > 19:
                            continue
                        delta = abs((self.time[x] - self.time[y] + 4) % 8 - 4)
                        if delta > 3.5:
                            continue
                        options.append((delta + 0.15 * sum(abs(lengths - 7)), p, q))
                for score, p, q in sorted(options):
                    lanes = [self.lane(i, p), self.lane(j, q)]
                    if all(self.tree.query(self.post(l))[0] >= 1.93 for l in lanes):
                        candidates.append((score, 0, *lanes))
                        break
            for x, y in [(i, j), (j, i)]:
                delta = (self.time[x] - self.time[y]) % 8
                if 1.15 <= delta < 3.38:
                    # Prefer the straighter/faster line for through traffic.
                    p = int(np.clip(round(26 / self.speed[x]), 4, 8))
                    score = self.speed[x] - self.speed[y] + delta
                    candidates.append((score, 1, self.lane(x, p), self.lane(y, 0)))
        return sorted(candidates, key=lambda v: (v[1], v[0]))

    def walks_at(self, i):
        # Seek a clear perpendicular walk, including both directions of
        # the road when a second stream lies within the same cross-section.
        if self.speed[i] < 5.5 or self.sizes[self.group[i]] < 128:
            return
        along = self.axis[i]
        side = np.array([-along[1], along[0]])
        p = self.xz[i]
        near = np.asarray(self.tree.query_ball_point(p, 12))
        delta = self.xz[near] - p
        along_d = delta @ along
        lateral = delta @ side
        band = abs(along_d) < 3.6
        if np.any((abs(self.axis[near] @ along) < 0.945) & band):
            return
        at = near[band]
        offsets = lateral[band]
        low, high = offsets.min(), offsets.max()
        if high - low > 6.24:
            return
        lo, hi = min(0.0, low) - 2.84, max(0.0, high) + 2.84
        if hi - lo < 6.45:
            lo, hi = lo - 0.60, hi + 0.60
        start, end = p + side * lo, p + side * hi
        if self.parked.query(np.linspace(start, end, 7))[0].min() < 3.35:
            return
        if self.walks and self.walks.query([start, end])[0].min() < 1.05:
            return
        j = None
        if high - low > 1.3:
            # One optional parallel lane. Exclude loops which would put
            # two queues on top of each other at the return bend.
            second = at[abs(offsets) > 1.65]
            if not len(second):
                return
            j = second[np.argmin(abs((self.xz[second] - p) @ along))]
            if self.sizes[self.group[j]] < 128:
                return
            if (
                self.group[i] == self.group[j]
                and min(abs(i - j), self.sizes[self.group[i]] - abs(i - j)) < 102
            ):
                return
        if not set(self.group[at]) <= {
            self.group[i],
            self.group[i if j is None else j],
        }:
            return
        # Keep each waiting pedestrian outside the swept car footprints.
        if self.tree.query([start, end])[0].min() < 2.65:
            return
        opts = []
        for k in range(3, 7):
            a = self.back(i, k)
            if not 5.3 <= np.dot(p - self.xz[a], along) <= 10.5:
                continue
            if j is None:
                opts.append((abs(4 - k), k, 0))
                continue
            for n in range(3, 7):
                b = self.back(j, n)
                if not 5.3 <= np.dot(p - self.xz[b], self.axis[j]) <= 10.5:
                    continue
                delta = abs((self.time[a] - self.time[b] + 4) % 8 - 4)
                if delta <= 2.0 and (
                    self.group[i] != self.group[j]
                    or min(abs(a - b), self.sizes[self.group[i]] - abs(a - b)) >= 100
                ):
                    opts.append((delta + 0.05 * (abs(4 - k) + abs(4 - n)), k, n))
        if opts:
            _, k, n = min(opts)
            return (
                self.lane(i, k),
                self.lane(j, n) if j is not None else NONE,
                np.linspace(start, end, 13),
            )

    def crossings(self):
        candidates = []
        blocks = set()
        # Prioritise the existing painted stripes on Rue de Rivoli.
        idx = []
        if self.city == "paris":
            origin = np.array([2911.326, -841.765])
            axis = np.array([0.89396337, 0.44814004])
            for s in (60.56, -7.3, 188.78, 236.43, -165.35, -274.58):
                idx.append(self.tree.query(origin + s * axis)[1])
        for i in [*idx, *range(0, len(self.xz), 3)]:
            if self.city == "paris" and self.group[i] == 0 and i not in idx:
                continue
            block = (self.group[i], *np.floor(self.xz[i] / 50).astype(int))
            if block in blocks:
                continue
            result = self.walks_at(i)
            if result:
                blocks.add(block)
                candidates.append(result)
        return candidates


def height(probe, net, points):
    order = np.argsort(points[:, 0])
    payload = (
        struct.pack("=I", len(points))
        + np.asarray(points[order], dtype="=f8").tobytes()
    )
    extra = ["--perth-walk"] if net.city == "perth" else []
    data = subprocess.check_output(
        [probe, net.path / "metro.iks", *extra], input=payload
    )
    h = np.empty(len(order))
    h[order] = np.frombuffer(data, dtype="=f8")
    return h


def candidates(net, probe):
    intersections = net.intersections()
    walks = net.crossings()
    print(
        net.city, "intersections", len(intersections), "walks", len(walks), flush=True
    )
    records = [(rule, a, b, None) for _, rule, a, b in intersections]
    records.extend(
        (2 if i % 3 != 2 else 3, a, b, p) for i, (a, b, p) in enumerate(walks)
    )
    positions = []
    selected = []
    for rule, a, b, walk in records:
        lanes = [a] if rule == 1 or b == NONE else [a, b]
        posts = np.array([net.post(l) for l in lanes])
        if (
            net.tree.query(posts)[0].min() < 1.93
            or net.parked.query(posts)[0].min() < 3.0
            or (net.walks and net.walks.query(posts)[0].min() < 1.0)
        ):
            continue
        if len(posts) > 1 and np.linalg.norm(posts[0] - posts[1]) < 0.8:
            continue
        positions.extend(posts)
        if walk is not None:
            # Probe between all 13 height samples, including the two kerbs.
            positions.extend(np.linspace(walk[0], walk[-1], 97))
        selected.append((rule, a, b, walk, len(lanes)))
    heights = height(probe, net, np.array(positions))
    offset = 0
    for rule, a, b, walk, num in selected:
        post = heights[offset : offset + num]
        offset += num
        ground = []
        if walk is not None:
            full = heights[offset : offset + 97]
            offset += 97
            h = full[::8]
            if not np.all(np.isfinite(full)) or abs(np.diff(h)).max() > 0.19:
                continue
            if (
                abs(full - np.interp(np.arange(97), np.arange(0, 97, 8), h)).max()
                > 0.045
            ):
                continue
            ground = [*walk[0], *walk[-1], *h]
        if not np.isfinite(post).all():
            continue
        if any(
            abs(net.points[net.starts[l[0]] + l[1], 1] - 0.8 - y) > 0.45
            for l, y in zip((a, b), post)
        ):
            continue
        yield [rule, *a, *b, *[round(x, 5) for x in [*post, *ground]]]


def save(path, net, records):
    with path.open("w") as stream:
        print("IKJ1", len(net.routes), len(records), file=stream)
        for row in records:
            print(*row, file=stream)


def select(net, records, checker, out):
    # A through road must be free of other changing arrival schedules.
    # Retry a different site on a rejected corridor, never lower clearance.
    remaining = records
    for attempt in range(4):
        used = set()
        plan = []
        for row in remaining:
            g, h = row[1], row[4]
            if g in used or h in used:
                continue
            used.add(g)
            if h != NONE[0]:
                used.add(h)
            plan.append(row)
        save(out, net, plan)
        rejected = subprocess.check_output(
            [checker, net.path / "traffic.ikt", out, "16" if attempt < 3 else "64"],
            text=True,
        )
        invalid = {int(i) for i in rejected.split()}
        print(
            net.city,
            "checked",
            collections.Counter(l[0] for l in plan),
            "unsafe",
            collections.Counter(plan[i][0] for i in invalid),
            flush=True,
        )
        if not invalid and attempt > 2:
            return
        drop = {tuple(plan[i]) for i in invalid}
        if attempt < 3:
            remaining = [row for row in remaining if tuple(row) not in drop]
        else:
            remaining = [row for row in plan if tuple(row) not in drop]
    # A rejection can expose the original schedule to a neighbouring road.
    # Check that last subset again after every removal.
    while True:
        save(out, net, remaining)
        bad = set(
            map(
                int,
                subprocess.check_output(
                    [checker, net.path / "traffic.ikt", out, "64"], text=True
                ).split(),
            )
        )
        if not bad:
            break
        remaining = [row for i, row in enumerate(remaining) if i not in bad]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--city", choices=["paris", "perth"])
    parser.add_argument("--output", type=Path, default=ROOT / "assets")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        for name in ["paris_traffic_probe", "traffic_clearance"]:
            subprocess.run(
                [
                    "c++",
                    "-std=c++20",
                    "-O3",
                    "-I",
                    ROOT / "src",
                    ROOT / "tools" / (name + ".cpp"),
                    "-lz",
                    "-pthread",
                    "-o",
                    tmp / name,
                ],
                check=True,
            )
        for city in [args.city] if args.city else ["paris", "perth"]:
            net = Network(city)
            records = list(candidates(net, tmp / "paris_traffic_probe"))
            if city == "perth":
                # Reject before the safety solver runs, so a freed route
                # never changes the timing used to validate another crossing.
                exclusions = traffic_freeways.read_snapshot()
                records = [row for row in records if not traffic_freeways.excluded(
                    traffic_freeways.centre(row), exclusions)]
            out = tmp / "junctions.ikj"
            select(net, records, tmp / "traffic_clearance", out)
            dest = args.output / city
            dest.mkdir(exist_ok=True, parents=True)
            (dest / "junctions.ikj").write_bytes(out.read_bytes())


if __name__ == "__main__":
    main()
