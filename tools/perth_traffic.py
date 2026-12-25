"""Build Perth's IKT1 lanes and footpaths from the distributed offline map.

Run after perth_pack.py and perth_streets.py. Requires contourpy, scipy, numpy
and a C++20 compiler. The kerbs are inferred from the same raster the game
uses. These are illustrative circuits, not surveyed traffic regulations.
ODbL 1.0, see assets/perth/NOTICE.txt.
"""

import math
import struct
import subprocess
import tempfile
import zlib
from pathlib import Path

import contourpy
import numpy as np
from paris_traffic import animate, dense_path, resample, schedule
from scipy import ndimage, spatial

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets/perth"
PITCH = 15600 / 8192
CENTER = np.array([76.0, -75.0])
SITES = np.array(
    [(47, -46), (-2005, 31), (1976, -523), (120, 3326), (-1280, -4693), (5310, -326)]
)


def atlas():
    with (ASSETS / "streets.iks").open("rb") as f:
        if f.read(4) != b"IKR1":
            raise ValueError("Expected streets.iks")
        sizes = struct.unpack("<1024I", f.read(4096))
        data = np.empty((8192, 8192, 4), "u1")
        for i, size in enumerate(sizes):
            y, x = divmod(i, 32)
            data[y * 256 : y * 256 + 256, x * 256 : x * 256 + 256] = np.frombuffer(
                zlib.decompress(f.read(size)), dtype="u1"
            ).reshape(256, 256, 4)
        return data


def original_lanes():
    with (ASSETS / "metro.iks").open("rb") as f:
        magic, _, ncars, size = struct.unpack("<4sIII", f.read(16))
        if magic != b"IKS1":
            raise ValueError("Expected Perth metro.iks")
        f.seek(size, 1)
        for _ in range(3):
            f.seek(struct.unpack("<I", f.read(4))[0] * 24, 1)
        cars = np.fromfile(
            f,
            np.dtype([("pos", "<f4", (9,)), ("body", "u1", (288 * 24,))]),
            count=ncars,
        )["pos"]
    # Keep the original corridor mask to preserve all existing IKT1 routes,
    # their phases, the assigned drivers and the separate footpaths.
    lanes = cars[cars[:, 6] == 0].astype(float)
    return lanes, spatial.cKDTree(
        np.concatenate(
            [
                c[[0, 2]] + np.arange(-5, c[7] + 5, 0.5)[:, None] * c[[3, 5]]
                for c in lanes
            ]
        )
    )


def chunks(mask, minimum):
    for a, b in np.flatnonzero(np.diff(np.r_[False, mask, False])).reshape(-1, 2):
        if b - a >= minimum:
            yield slice(a, b)


def measure(probe, xz, walk=False):
    order = np.argsort(xz[:, 0])
    payload = (
        struct.pack("=I", len(order)) + np.asarray(xz[order], dtype="=f8").tobytes()
    )
    heights = subprocess.check_output(
        [probe, ASSETS / "metro.iks", "--perth-walk" if walk else "--perth"],
        input=payload,
    )
    result = np.empty(len(xz))
    result[order] = np.frombuffer(heights, "=f8")
    return result


def blur(p, sig, closed=True):
    return ndimage.gaussian_filter1d(
        p, sig, axis=0, mode="wrap" if closed else "nearest"
    )


def normal(p, closed=True):
    t = (
        np.roll(p, -1, axis=0) - np.roll(p, 1, axis=0)
        if closed
        else np.gradient(p, axis=0)
    )
    return (
        np.c_[-t[:, 1], t[:, 0]]
        / np.maximum(0.0001, np.linalg.norm(t, axis=1))[:, None]
    )


def slices(paths):
    end = 0
    for p in paths:
        yield slice(end, end + len(p))
        end += len(p)


def circuits(lines):
    # The positive side of a contour points toward the asphalt. In map
    # coordinates (+z south), this places the driver on the left in Perth.
    for p in lines:
        if len(p) < 60 or len(p) > 1700 or np.linalg.norm(p[-1] - p[0]) > 0.01:
            continue
        p = p[:-1]
        if np.max(np.linalg.norm(p - CENTER, axis=1)) > 6040:
            continue
        area = (p[:, 0] * np.roll(p[:, 1], -1) - p[:, 1] * np.roll(p[:, 0], -1)).sum()
        if area > -12 * len(p):
            continue
        x = blur(resample(p, 1.0), 2.2)
        pts = blur(x + normal(x) * 0.53, 2.3)
        for _ in range(3):
            clearance = (field(pts) - 64) / 16
            pts += normal(pts) * blur(np.maximum(0, 1.35 - clearance), 1.16)[:, None]
            pts = blur(pts, 0.74)
        yield resample(pts, 1.98)


def strips(lines):
    # Long disconnected streets and parks do not necessarily enclose a
    # city block. Find gently curved stretches with confident kerbs instead.
    for p in lines:
        if len(p) < 45:
            continue
        if np.min(np.linalg.norm(p - CENTER, axis=1)) > 5900:
            continue
        p = blur(resample(p[:-1], 1.98), 1.85)
        perp = normal(p)
        mask = (
            (field(p + perp * 1.35) >= 81)
            & (field(p - perp * 2.9) < 54)
            & (field(p + perp * 0.75, 3) > 39)
        )
        mask &= np.linalg.norm(p - CENTER, axis=1) < 5980
        mask &= np.linalg.norm(perp - np.roll(perp, 4, axis=0), axis=1) < 0.27
        for sl in chunks(mask, 13):
            yield p[sl]


def turn(p, n, r, count):
    angle = np.linspace(0, math.pi, count, endpoint=False)[1:, None]
    return p + r * (np.cos(angle) * n + np.sin(angle) * [-n[1], n[0]])


def loop(p, r, walk=False):
    n = normal(p, False)
    # First leg is left of the centreline. A semicircle at either end
    # avoids teleports. The full swept track is checked again after baking.
    steps = 8 if walk else 5
    return np.concatenate(
        [
            p - r * n,
            turn(p[-1], -n[-1], r, steps),
            (p + r * n)[::-1],
            turn(p[0], n[0], r, steps),
        ]
    )


def nearest(paths):
    pts = np.concatenate(paths)
    return len(paths), len(pts), np.round(spatial.cKDTree(pts).query(SITES)[0])


def extensions(probe, lanes):
    # The archived straight lanes identify corridors, not valid loops. Probe
    # a cross-section at each metre before fitting a return lane and turns.
    centers = lanes[:, [0, 2]]
    along = lanes[:, [3, 5]]
    normal = np.c_[-along[:, 1], along[:, 0]]
    span = np.arange(-125.0, np.ceil(lanes[:, 7].max()) + 126)
    offsets = np.arange(-10.0, 10.1, 0.5)
    survey = (
        centers[:, None, None, :]
        + span[None, :, None, None] * along[:, None, None, :]
        + offsets[None, None, :, None] * normal[:, None, None, :]
    )
    samples = survey.reshape(-1, 2)
    ok = field(samples) >= 79
    ok[ok] = np.isfinite(measure(probe, samples[ok]))
    ok = ok.reshape(survey.shape[:-1])
    proposed = []
    for i, mask in enumerate(ok):
        candidates = []
        for r in (5.0, 4.0, 3.0, 2.5, 2.0):
            for shift in np.arange(-r - 1, r + 1.1, 1):
                band = mask[:, abs(offsets - shift) <= r]
                for sl in chunks(band.all(axis=1), 40):
                    a, b = span[sl][[0, -1]]
                    overlap = max(0, min(b, lanes[i, 7]) - max(0, a))
                    if overlap < 18:
                        continue
                    score = overlap + 0.55 * (b - a) + 10 * r - 2 * abs(abs(shift) - r)
                    candidates.append((score, a, b, shift, r))
        for score, a, b, shift, r in sorted(candidates, reverse=True)[:10]:
            # Keep both ends inside the measured section even at full lock.
            t = np.linspace(a + r + 2, b - r - 2, int(b - a))
            axis = centers[i] + shift * normal[i] + t[:, None] * along[i]
            proposed.append((score, i, resample(loop(axis, r), 1.25)))
    if not proposed:
        return []
    pts = np.concatenate([p for _, _, p in proposed])
    height = measure(probe, pts)
    ready = []
    for (score, i, p), sl in zip(proposed, slices([p for _, _, p in proposed])):
        a = animate(p, height[sl], False)
        if a is not None:
            ready.append((score, i, a.astype("<f4")))
    if not ready:
        return []
    dense = [dense_path(q) for _, _, q in ready]
    samples = np.concatenate(dense)
    heights = measure(probe, samples[:, [0, 2]])
    valid = (np.abs(heights + 0.8 - samples[:, 1]) < 0.08) & (
        field(samples[:, [0, 2]]) >= 78
    )
    candidates = [
        (score, i, q)
        for (score, i, q), sl in zip(ready, slices(dense))
        if valid[sl].all()
    ]
    return [(i, q) for score, i, q in sorted(candidates, key=lambda x: -x[0])]


def roads(probe, outer, cars, corridors):
    whole = list(circuits(contours(1.15)))
    old = cars.query(np.concatenate(whole))[0]
    primary = [
        p
        for p, sl in zip(whole, slices(whole))
        if min(old[sl]) > 3 and field(p).min() >= 79
    ]
    ground = measure(probe, np.concatenate(primary))
    primary = [
        p
        for p, sl in zip(primary, slices(primary))
        if animate(p, ground[sl], True) is not None
    ]
    print("Block circuits", nearest(primary), flush=True)
    main = spatial.cKDTree(np.concatenate(primary))
    pts = np.concatenate(outer)
    perp = np.concatenate([normal(p, False) for p in outer])
    width = np.zeros(len(pts))
    for h in np.arange(0.5, 13, 1):
        width += np.clip(1 + (field(pts + h * perp) - 64) / 16, 0, 1) * (
            width >= h - 0.51
        )
    w = ndimage.median_filter(width, 5)
    body = pts + perp * (0.5 * w[:, None] - 0.45)
    lanes = np.concatenate([body - perp * 1.65, body + perp * 1.65])
    far = (cars.query(body)[0] > 4.55) & (main.query(body)[0] > 4.95)
    clear = (field(lanes) > 80).reshape(2, -1).all(axis=0) & (w > 5.99) & far
    ground = measure(probe, lanes).reshape(2, -1)
    fit = clear & np.isfinite(ground).all(axis=0)
    candidates = []
    for sl in slices(outer):
        for sub in chunks(fit[sl], 34):
            p = blur(body[sl][sub], 1.5, False)
            candidates.append(p)
    # Remove the duplicate kerb on the opposite side. Include sparse
    # corridors first, then let the junction scheduler deconflict traffic.
    occupied = set()
    secondary = []
    for p in sorted(candidates, key=len, reverse=True):
        keys = set(map(tuple, np.rint(p / 7).astype(int)))
        if keys & occupied:
            continue
        occupied.update(keys)
        r = min(3.0, max(1.65, np.percentile((field(p) - 64) / 16, 5) - 1.4))
        secondary.append(resample(loop(p[3:-3], r), 1.28))
    print("Local circuits", nearest(secondary), flush=True)
    paths = primary + secondary
    pts = np.concatenate(paths)
    ground = measure(probe, pts)
    width = field(pts)
    ready = []
    for p, sl in zip(paths, slices(paths)):
        if width[sl].min() < 79:
            continue
        a = animate(p, ground[sl], True)
        if a is not None:
            ready.append(a.astype("<f4"))
    dense = [dense_path(q) for q in ready]
    samples = np.concatenate(dense)
    heights = measure(probe, samples[:, [0, 2]])
    valid = (
        (np.abs(heights + 0.8 - samples[:, 1]) < 0.08)
        & (field(samples[:, [0, 2]]) >= 78)
        & (cars.query(samples[:, [0, 2]])[0] > 2.85)
    )
    curves = [(False, p) for p, sl in zip(ready, slices(dense)) if valid[sl].all()]
    print("Passed geometry", nearest([p[:, [0, 2]] for _, p in curves]), flush=True)
    extra = extensions(probe, corridors)
    alternatives = [None] * len(curves) + [lane for lane, _ in extra]
    curves.extend((False, path) for _, path in extra)
    return list(schedule(curves, alternatives))


def sidewalks(probe, outer, cars):
    pts = np.concatenate(outer)
    perp = np.concatenate([normal(p, False) for p in outer])
    a = pts - 2.45 * perp
    width = field(a)
    clear = (width < 41) & (width > 3) & (cars.query(a)[0] > 2.5)
    h = measure(probe, a, True)
    fit = clear & np.isfinite(h)
    candidates = []
    for sl in slices(outer):
        for sub in chunks(fit[sl], 15):
            p = a[sl][sub]
            candidates.append(p)
    # Keep one route per neighbourhood, concentrating on the five outlying
    # launch sites. A turn at each end keeps walkers clear of crossings.
    marked = set()

    def rank(p):
        near = np.linalg.norm(p[len(p) // 2] - SITES, axis=1).min()
        return (near < 260, min(len(p), 45), -near)

    loops = []
    for p in sorted(candidates, key=rank, reverse=True):
        keys = set(map(tuple, np.rint(p / 35).astype(int)))
        if (keys & marked and not rank(p)[0]) or np.linalg.norm(
            p[len(p) // 2] - SITES[0]
        ) < 320:
            continue
        marked.update(keys)
        mid = len(p) // 2
        q = p[max(mid - 20, 0) + 1 : min(mid + 20, len(p)) - 1]
        loops.append(loop(q, 0.78, True))
    print("Walks", nearest(loops), flush=True)
    ready = []
    for q in loops:
        # Simulate the authored 4 Hz spline at one third of the road clock.
        # Slow down during turns so the shoe tangents point along the bend.
        u = np.vstack((q, q[0]))
        arc = np.linalg.norm(np.diff(u, axis=0), axis=1)
        time = np.r_[0, np.cumsum(np.maximum(arc, 0.55))]
        n = max(2, round(time[-1] / 32))
        sample = np.linspace(0, time[-1], n * 32, endpoint=False)
        ready.append(np.column_stack([np.interp(sample, time, v) for v in u.T]))
    samples = np.concatenate(ready)
    h = measure(probe, samples, True)
    clear = (field(samples) < 51) & np.isfinite(h)
    routes = []
    for q, sl in zip(ready, slices(ready)):
        if not clear[sl].all():
            continue
        pos = np.c_[q[:, 0], h[sl], q[:, 1]].astype("<f4")
        delta = np.roll(pos, -1, axis=0) - pos
        if np.any(
            np.abs(delta[:, 1]) > 0.13 * np.linalg.norm(delta[:, [0, 2]], axis=1)
        ):
            continue
        if np.min(np.sum(delta * np.roll(delta, 1, axis=0), axis=1)) < 0.007:
            continue
        routes.append(pos)
    dense = [dense_path(q) for q in routes]
    pts = np.concatenate(dense)
    heights = measure(probe, pts[:, [0, 2]], True)
    valid = np.abs(heights - pts[:, 1]) < 0.04
    rng = np.random.default_rng(42)
    out = []
    size = 0
    marked = set()
    for p, sl in zip(routes, slices(dense)):
        keys = set(map(tuple, np.rint(p[:, [0, 2]] / 10).astype(int)))
        if marked & keys:
            continue
        if valid[sl].all() and size + len(p) < 1024**2:
            marked.update(keys)
            out.append((False, int(rng.integers(128)), p))
            size += len(p)
            if len(out) == 4096:
                break
    return out


def field(points, channel=0):
    return ndimage.map_coordinates(
        data[:, :, channel], points[:, ::-1].T / PITCH + 4095.5, order=1, output=float
    )


def contours(level):
    for line in grid.lines(64 + 16 * level):
        yield (line - 3231.5) * PITCH


def save(path, routes):
    print(path.name, nearest([q[:, [0, 2]] for _, _, q in routes]), flush=True)
    with path.open("wb") as f:
        f.write(struct.pack("<4sII", b"IKT1", len(routes), 0))
        for flag, phase, q in routes:
            f.write(struct.pack("<III", len(q), int(flag), phase))
            f.write(q.astype("<f4").tobytes())


if __name__ == "__main__":
    data = atlas()
    grid = contourpy.contour_generator(z=data[864:-864, 864:-864, 0])
    lanes, old = original_lanes()
    strips_used = list(strips(contours(0.55)))
    with tempfile.TemporaryDirectory(dir=ASSETS) as run:
        tmp = Path(run)
        probe = tmp / "probe"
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
        save(tmp / "traffic.ikt", roads(probe, strips_used, old, lanes))
        import perth_walks

        save(tmp / "walks.ikt", perth_walks.apply(sidewalks(probe, strips_used, old)))
        for filename in ("traffic.ikt", "walks.ikt"):
            (tmp / filename).replace(ASSETS / filename)
