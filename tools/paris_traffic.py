"""Bake the offline Paris road circuits from the IGN BD TOPO cache.

Run after paris_pack.py. Node coordinates and travel directions are taken
from the same Lambert-93 road survey as the street textures. No downloads.
"""

import argparse
import collections
import heapq
import itertools
import json
import math
import struct
import subprocess
import tempfile
from pathlib import Path

import numpy as np
from scipy import ndimage, spatial

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / ".work/paris/data"
ASSETS = ROOT / "assets/paris"
ORIGIN = np.array([647900, 6862100])
RIVOLI = np.array([2911.326, -841.765])
ALONG = np.array([0.89396337, 0.44814004])
ACROSS = np.array([0.44814004, -0.89396337])


class Edge:
    def __init__(self, path, width, two_way, restricted, name, main):
        self.p = path
        self.a, self.b = (
            tuple(np.rint(q * 10).astype(int)) for q in (path[0], path[-1])
        )
        self.width = width
        self.two_way = two_way
        self.restricted = restricted
        self.name = name
        self.main = main
        d = np.diff(path, axis=0)
        sizes = np.linalg.norm(d, axis=1)
        self.length = sizes.sum()
        self.start = d[0] / sizes[0]
        self.end = d[-1] / sizes[-1]


def survey():
    seen = set()
    edges = []
    for file in sorted(DATA.glob("troncon_de_route-*.geojson")):
        for feat in json.loads(file.read_bytes())["features"]:
            if feat["id"] in seen:
                continue
            seen.add(feat["id"])
            p = feat["properties"]
            sense = p["sens_de_circulation"]
            if (
                p["position_par_rapport_au_sol"] != "0"
                or p["fictif"]
                or p["prive"]
                or p["etat_de_l_objet"] != "En service"
                or p["nature"]
                not in ("Route à 1 chaussée", "Route à 2 chaussées", "Rond-point")
                or sense not in ("Sens direct", "Sens inverse", "Double sens")
                or p["acces_vehicule_leger"]
                not in ("Libre", "Restreint aux ayants droit")
                or feat["geometry"]["type"] != "LineString"
            ):
                continue
            width = p["largeur_de_chaussee"] or 0
            name = p["nom_voie_ban_gauche"] or p["nom_voie_ban_droite"] or ""
            if width < 2.8:
                continue
            pts = (np.asarray(feat["geometry"]["coordinates"])[:, :2] - ORIGIN) * [
                1,
                -1,
            ]
            if np.linalg.norm(pts - [2048, 0], axis=1).max() > 4060:
                continue
            pts = pts[np.r_[True, np.linalg.norm(np.diff(pts, axis=0), axis=1) > 0.09]]
            if len(pts) < 2:
                continue
            both = sense == "Double sens"
            args = (
                width,
                both and width >= 5.6,
                p["acces_vehicule_leger"] != "Libre",
                name,
                int(p["importance"] or 9) <= 4,
            )
            if sense != "Sens inverse":
                edges.append(Edge(pts, *args))
            if sense != "Sens direct":
                edges.append(Edge(pts[::-1], *args))
    if not edges:
        raise ValueError("Missing IGN road cache")
    return edges


def through_rivoli(edges):
    # The demo follows the Tuileries for 780 m. Joining the through lane
    # before solving avoids assigning its exits to short side-street loops.
    def station(e):
        return (e.p[0] - RIVOLI) @ ALONG

    corridor = sorted(
        (e for e in edges if e.name == "Rue de Rivoli" and -400 < station(e) < 475),
        key=station,
        reverse=True,
    )
    if not corridor or any(a.b != b.a for a, b in itertools.pairwise(corridor)):
        raise ValueError("Check the IGN junctions on Rue de Rivoli")
    points = np.vstack([e.p[:-1] for e in corridor] + [corridor[-1].p[-1:]])
    road = Edge(points, 3, False, True, "Rue de Rivoli", False)
    return [road] + [e for e in edges if e not in corridor]


def circuits(edges, shared=frozenset()):
    # Join directed links at shared endpoints. Consume each lane only once,
    # including the reverse of a road too narrow for two vehicles.
    graph = collections.defaultdict(list)
    for i, e in enumerate(edges):
        graph[e.a].append(i)
    used = set()

    def solve(seed):
        start = edges[seed]
        heap = [(0.0, seed)]
        parent = {seed: -1}
        best = {seed: 0.0}
        while heap:
            cost, i = heapq.heappop(heap)
            if cost > best[i]:
                continue
            e = edges[i]
            if e.b == start.a and np.dot(e.end, start.start) > -0.5:
                result = []
                while i != -1:
                    result.append(i)
                    i = parent[i]
                return result[::-1]
            if cost > 2700:
                break
            for j in graph[e.b]:
                if j in used or j == seed:
                    continue
                n = edges[j]
                if n.b == e.a:
                    continue
                similarity = e.end.dot(n.start)
                if similarity < -0.55:
                    continue
                # Favour continuing down the same street over turning.
                step = cost + n.length + 42 * (1 - similarity)
                # A secondary route can return via an existing one-way link.
                # Penalize shared stretches and only use each one twice.
                if n in shared:
                    step += 120 + 2 * n.length
                if step < best.get(j, 1e9):
                    parent[j] = i
                    best[j] = step
                    heapq.heappush(heap, (step, j))
        return []

    def priority(i):
        e = edges[i]
        return (e.name == "Rue de Rivoli", e.main and not e.restricted, e.length)

    for seed in sorted(range(len(edges)), key=priority, reverse=True):
        if seed in used or edges[seed] in shared:
            continue
        loop = solve(seed)
        if not loop or len({edges[i].a for i in loop}) != len(loop):
            continue
        if sum(edges[i].length for i in loop) < 110:
            continue
        for i in loop:
            e = edges[i]
            used.add(i)
            if not e.two_way:
                used.update(j for j in graph[e.b] if edges[j].b == e.a)
        yield [edges[i] for i in loop]


def resample(p, spacing):
    q = np.vstack((p, p[0]))
    arc = np.r_[0, np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]
    total = arc[-1]
    s = np.linspace(0, total, max(12, math.ceil(total / spacing)), endpoint=False)
    return np.column_stack([np.interp(s, arc, v) for v in q.T])


def lane_points(loop):
    """Place each directed road on the same lane as the Paris street atlas."""
    parts = []
    for e in loop:
        for a, b in itertools.pairwise(e.p):
            d = b - a
            length = np.linalg.norm(d)
            shift = min(1.65, e.width / 4) if e.two_way else 0
            lane = np.linspace(a, b, math.ceil(length), endpoint=False) + np.array(
                [-d[1], d[0]]
            ) * (shift / length)
            if e.name == "Rue de Rivoli":
                s = (lane - RIVOLI) @ ALONG
                v = (lane - RIVOLI) @ ACROSS
                strength = np.clip((435 - np.abs(s)) / 60, 0, 1)
                lane += np.outer((-4.68 + 0.00089 * s - v) * strength, ACROSS)
            parts.append(lane)
    return np.concatenate(parts)


def smooth(loop, sigma):
    pts = lane_points(loop)
    pts = ndimage.gaussian_filter1d(pts, sigma, axis=0, mode="wrap")
    return resample(pts, 2.0)


def measure(probe, xz):
    order = np.argsort(xz[:, 0])
    payload = (
        struct.pack("=I", len(order)) + np.asarray(xz[order], dtype="=f8").tobytes()
    )
    heights = subprocess.check_output([probe, ASSETS / "metro.iks"], input=payload)
    result = np.empty(len(xz))
    result[order] = np.frombuffer(heights, "=f8")
    return result


def animate(points, ground, main):
    # The complete fleet repeats its occupancy every eight seconds. Cars
    # retain their own models for the whole loop. Ease off in tight bends.
    if (
        not np.isfinite(ground).all()
        or np.max(np.abs(ground - np.roll(ground, 1))) > 0.32
    ):
        return
    g = np.roll(points, -1, axis=0) - points
    distance = np.linalg.norm(g, axis=1)
    if distance.min() < 1.0:
        return
    u = g / distance[:, None]
    bend = np.linalg.norm(u - np.roll(u, 1, axis=0), axis=1)
    if bend.max() > 1.0:
        return
    turn = ndimage.maximum_filter1d(bend, 5, mode="wrap")
    velocity = ndimage.gaussian_filter1d(
        (7.5 if main else 6.4) / (1 + 1.9 * turn), 2.7, mode="wrap"
    )
    time = np.r_[0, np.cumsum(distance / velocity)]
    n = max(2, round(time[-1] / 8))
    positions = np.c_[points, ground + 0.8][:, [0, 2, 1]]
    t = np.linspace(0, time[-1], n * 32, endpoint=False)
    return np.column_stack([np.interp(t, time, np.r_[v, v[0]]) for v in positions.T])


def dense_path(q):
    # Reconstruct the positions used in game, including the final segment.
    change = np.roll(q, -1, axis=0) - q
    return (q[:, None] + change[:, None] * np.arange(4)[None, :, None] * 0.25).reshape(
        -1, 3
    )


def usable(links, probe):
    # Tighter corners sometimes hit the kerb, wider ones can clip a building.
    # Retry only rejected circuits without relaxing the clearance tests.
    viable = {}
    checks = 0
    for sigma in (2.75, 3.55, 2.4):
        pending = [i for i in range(len(links)) if i not in viable]
        if not pending:
            break
        samples = [smooth(links[i], sigma) for i in pending]
        elevation = measure(probe, np.concatenate(samples))
        checks += len(elevation)
        candidates = {}
        for i, pts, y in zip(
            pending,
            samples,
            np.split(elevation, np.cumsum(list(map(len, samples)))[:-1]),
        ):
            major = any(e.main for e in links[i])
            route = animate(pts, y, major)
            if route is not None:
                # Quantize to the exact precision of the on-disk samples
                # before testing the interpolation between keyframes.
                candidates[i] = route.astype("<f4").astype(float)
        if not candidates:
            continue
        dense = [dense_path(q) for q in candidates.values()]
        heights = measure(probe, np.concatenate(dense)[:, [0, 2]])
        checks += len(heights)
        for i, pts, y in zip(
            candidates, dense, np.split(heights, np.cumsum(list(map(len, dense)))[:-1])
        ):
            if not np.all(np.abs(y + 0.8 - pts[:, 1]) <= 0.085):
                continue
            restricted = any(
                e.restricted or e.name == "Rue de Rivoli" for e in links[i]
            )
            viable[i] = (restricted, candidates[i])
        print("Smoothing", sigma, "valid", len(viable), "checks", checks, flush=True)
    return dict(sorted(viable.items()))


def extend(roads, links, initial, probe):
    # Some side streets lack a closed circuit if all previously selected
    # lanes are removed. A second pass may borrow one lane for the return.
    # Never borrow Rivoli or send a car back up a narrow street the wrong way.
    used = {e for i in initial for e in links[i]}
    reverse = {(e.b, e.a) for e in used if not e.two_way}
    available = [
        e for e in roads if (e.a, e.b) not in reverse and e.name != "Rue de Rivoli"
    ]
    # Skip cycles already rejected by the terrain tests.
    previous = {frozenset(c) for c in links}
    extra = [c for c in circuits(available, used) if frozenset(c) not in previous]
    print("New loops", len(extra), flush=True)
    return list(initial.values()) + list(usable(extra, probe).values())


def schedule(curves, alternatives=None):
    # Conflicting junctions are scheduled offline. Compare centres and
    # oriented, padded vehicle footprints at 16 Hz over one shared headway.
    dense = [dense_path(q) for _, q in curves]
    pts = np.concatenate(dense)[:, [0, 2]]
    sizes = np.array([len(q) for q in dense])
    group = np.repeat(np.arange(len(sizes)), sizes)
    forward = np.concatenate(
        [np.roll(q, -4, axis=0) - np.roll(q, 4, axis=0) for q in dense]
    )[:, [0, 2]]
    forward /= np.linalg.norm(forward, axis=1)[:, None]
    # Compare one circuit at a time with all prior circuits to bound RAM.
    index = spatial.cKDTree(pts)
    rng = np.random.default_rng(42)
    phases = np.full(len(sizes), -1)
    # Several paths can serve the same corridor. Reserve the corridor only
    # after finding a phase that clears every previously accepted vehicle.
    selected = set()
    start = 0
    for route, (flag, q) in enumerate(curves):
        end = start + sizes[route]
        key = alternatives[route] if alternatives is not None else None
        if key is not None and key in selected:
            start = end
            continue
        near = index.query_ball_point(pts[start:end], 5.55)
        a = np.repeat(np.arange(start, end), [len(v) for v in near])
        b = np.concatenate(near)
        start = end
        other = group[b]
        check = (phases[other] >= 0) | (
            (other == route) & (a != b) & ((a - b) % 128 == 0)
        )
        a, b = a[check], b[check]
        if len(a):
            delta = pts[a] - pts[b]
            x, y = forward[a], forward[b]

            def dot(u, v):
                return np.abs(np.sum(u * v, axis=1))

            def perp(u):
                return np.c_[u[:, 1], -u[:, 0]]

            co = dot(x, y)
            si = dot(x, perp(y))
            length = 2.49 * (1 + co) + 1.2 * si
            width = 1.2 * (1 + co) + 2.49 * si
            hits = (
                (dot(delta, x) < length)
                & (dot(delta, y) < length)
                & (dot(delta, perp(x)) < width)
                & (dot(delta, perp(y)) < width)
            )
            i, j = a[hits], b[hits]
            if np.any(group[j] == route):
                continue
            forbidden = (i - j + phases[group[j]]) % 128
            choices = np.setdiff1d(np.arange(128), forbidden)
            if not len(choices):
                continue
        else:
            choices = np.arange(128)
        phase = int(rng.choice(choices))
        phases[route] = phase
        if key is not None:
            selected.add(key)
        yield flag, phase, q


def parked(edges, probe, active):
    # Sparse parking on the outside of wide streets. These are illustrative
    # curb positions, never treated as evidence of real parking permission.
    spots = []
    rng = np.random.default_rng(75023)
    for e in edges:
        if e.restricted or e.width < (8.4 if e.two_way else 6.0) or e.length < 32:
            continue
        for a, b in itertools.pairwise(e.p):
            d = b - a
            span = np.linalg.norm(d)
            if span < 28:
                continue
            u = d / span
            offset = np.array([-u[1], u[0]]) * (e.width * 0.5 - 1.42)
            for s in np.arange(10 + rng.uniform(0, 8), span - 9, 24):
                spot = a + u * s + offset
                if (
                    abs((spot - RIVOLI) @ ALONG) < 465
                    and abs((spot - RIVOLI) @ ACROSS) < 15
                ):
                    continue
                spots.append((spot, u))
    candidates = np.asarray(spots)
    centers, axes = candidates[:, 0], candidates[:, 1]
    near = spatial.cKDTree(np.concatenate([q[:, [0, 2]] for _, _, q in active]))
    ids = np.arange(len(axes))
    for station in (-1.9, 0, 1.9):
        ids = ids[near.query(centers[ids] + axes[ids] * station)[0] > 3.25]
    centers, axes = centers[ids], axes[ids]
    samples = centers[:, None] + axes[:, None] * np.arange(-2, 3)[None, :, None]
    levels = measure(probe, samples.reshape(-1, 2)).reshape(-1, 5)
    valid = np.isfinite(levels).all(1)
    valid[valid] = np.ptp(levels[valid], axis=1) < 0.25
    centers, axes, levels = centers[valid], axes[valid], levels[valid]
    good = np.ones(len(centers), bool)
    pairs = spatial.cKDTree(centers).query_pairs(5.4, output_type="ndarray")
    good[pairs[:, 1]] = False
    slope = (levels[:, 4] - levels[:, 0]) / 4
    return np.c_[
        centers[:, 0], levels[:, 2] + 0.8, centers[:, 1], axes[:, 0], slope, axes[:, 1]
    ][good]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", type=Path)
    parser.add_argument("--output", type=Path, default=ASSETS / "traffic.ikt")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        probe = args.probe or Path(work) / "probe"
        if not args.probe:
            subprocess.run(
                [
                    "c++",
                    "-std=c++20",
                    "-O3",
                    "-I",
                    ROOT / "src",
                    ROOT / "tools/paris_traffic_probe.cpp",
                    "-lz",
                    "-pthread",
                    "-o",
                    probe,
                ],
                check=True,
            )
        edges = survey()
        roads = through_rivoli(edges)
        links = list(circuits(roads))
        links.sort(key=lambda loop: roads[0] not in loop)
        if not links or roads[0] not in links[0]:
            raise ValueError("No return route for Rivoli")
        print(len(edges), "lanes", len(links), "loops", flush=True)
        initial = usable(links, probe)
        if 0 not in initial:
            raise ValueError("Check Rivoli coverage before updating the map")
        curves = extend(roads, links, initial, probe)
        active = list(schedule(curves))
        print(
            "Viable",
            len(curves),
            "scheduled",
            len(active),
            "cars",
            sum(len(q) // 32 for _, _, q in active),
            flush=True,
        )
        fixed = parked(edges, probe, active)
        print("Parked", len(fixed))
        with args.output.open("wb") as f:
            f.write(struct.pack("<4sII", b"IKT1", len(active), len(fixed)))
            for flag, phase, q in active:
                f.write(struct.pack("<III", len(q), int(flag), phase))
                f.write(q.astype("<f4").tobytes())
            f.write(fixed.astype("<f4").tobytes())


if __name__ == "__main__":
    main()
