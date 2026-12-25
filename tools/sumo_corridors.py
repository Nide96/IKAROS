#!/usr/bin/env python3
"""Bake connected, periodic SUMO traffic on two existing IKAROS circuits.

The coordinates are local game metres. The demand and signal timings are
synthetic. See docs/v69/README.md for the source extracts and repro steps.
"""

import argparse
from dataclasses import dataclass
import gzip
import json
from pathlib import Path
import struct
import subprocess
import xml.etree.ElementTree as ET
import zlib

import numpy as np

if __package__:
    from . import traffic_controls as controls
    from . import traffic_freeways
else:
    import traffic_controls as controls
    import traffic_freeways


@dataclass(frozen=True)
class Plan:
    seconds: int
    cars: int
    entry: tuple
    exit: tuple


# The second pulse only admits the remainder AFTER the exit starts draining.
# Gates are directional. On Walcott each crossing protects both traffic streams.
PLANS = {
    "paris": {
        "calm": Plan(64, 5, ((0, 20),), ((14, 24),)),
        "peak": Plan(96, 11, ((0, 21), (43, 9)), ((36, 35),)),
    },
    "perth": {
        "calm": Plan(64, 12, ((0, 19),), ((20, 20),)),
        "peak": Plan(128, 36, ((0, 35), (64, 5)), ((56, 49),)),
    },
}
# OSM-derived road geometry, © OpenStreetMap contributors (ODbL 1.0).
# (circuit, previous site, stops / crossing indices in each direction,
#  speed changes at bends, insertion edges).
ROADS = {
    "paris": (
        435,
        268,
        ((147, 151), (32, 36)),
        {147: 6.85, 152: 4.05, 6: 6.85, 32: 5.7, 38: 3.85, 51: 6.85, 76: 4.5, 90: 6.85, 111: 3.7, 125: 6.85},
        (125,),
    ),
    "perth": (
        379,
        354,
        ((52, 55, 315, 320), (120, 123, 248, 252)),
        {52: 7.35, 120: 7.35, 178: 3.9, 199: 7.35, 248: 7.35, 315: 7.35, 370: 4.0, 7: 7.35},
        (199, 7),
    ),
}
CYCLES = 8
HZ = 10
BODY, GAP = 4.48, 2.3
NONE = 0xFFFFFFFF


def check(ok, message):
    if not ok:
        raise ValueError(message)


def measure(net):
    route, old, sections, _, _ = ROADS[net.city]
    rows = (net.path / "junctions.ikj").read_text().splitlines()[1:]
    occupied = [i for i, line in enumerate(rows) if route in map(int, line.split()[1:5:3])]
    check(occupied == [old] and rows[old].startswith("2 "), "Changed approach or conflicting control")
    pts = net.routes[route]
    distance = np.r_[0, np.cumsum(np.linalg.norm(np.diff(np.r_[pts, pts[:1]], axis=0), axis=1))]
    check(
        np.all(np.diff(distance) > 0) and set(k for s in sections for k in s) <= set(range(len(pts))),
        "Circuit does not join the selected sites",
    )
    return pts, distance


def terrain(net, probe):
    """Probe the signs, both kerbs, the sidewalks and the boulevard cycleway."""
    city = net.city
    route, original, sections, _, _ = ROADS[city]
    base = net.starts[route]
    roads = []
    queries = []
    excluded = traffic_freeways.read_snapshot()
    for j, section in enumerate(sections):
        stop, walk = section[:2]
        axis = net.axis[base + walk]
        centre = net.xz[base + walk]
        if city == "paris":
            width = np.array([[-2.96 if j else -3.4], [3.58]])
            ends = centre + width * np.array([-axis[1], axis[0]])
        elif j == 0:
            row = (net.path / "junctions.ikj").read_text().splitlines()[original + 1].split()
            ends = np.array(row[9:13], float).reshape(2, 2)
        else:
            lane, opposite, strip = net.walks_at(base + walk)
            check((*lane[1:], *opposite[1:]) == section, "Walcott crossing changed")
            ends = strip[[0, -1]]
        if city == "perth":
            check(not traffic_freeways.excluded(ends.mean(axis=0), excluded), "Freeway exclusion")
        # Match the in-game gradient and sidewalk heading, even at a bend.
        across = ends[1] - ends[0]
        along = np.array([across[1], -across[0]]) / np.linalg.norm(across)
        posts = np.array([net.post((route, k, 0)) for k in section[::2]])
        paths = np.linspace(ends, ends + 2.0 * along, 17).reshape(-1, 2)
        check(
            net.tree.query(posts)[0].min() > 1.9 and net.tree.query(paths)[0].min() > 2.6, "Unsafe pavement"
        )
        check(net.parked.query(np.r_[paths, posts])[0].min() > 3.0, "Parked vehicle")
        if net.walks:
            check(net.walks.query(np.r_[paths, posts])[0].min() > 1.0, "Footpath conflict")
        queries.extend([posts, np.linspace(*ends, 97), paths])
        roads.append((section, ends))
    if city == "paris":
        # The two surveyed cycle crossings are on the same OSM cycleway.
        origin = np.array([4315.38, -264.54])
        north = np.array([4338.48, -323.72]) - origin
        north /= np.linalg.norm(north)
        lateral = np.array([-north[1], north[0]])
        for offset in (-0.50, 1.10):
            queries.append(origin + np.linspace(-17.0, 83.0, 801)[:, None] * north + offset * lateral)
    full = controls.height(probe, net, np.concatenate(queries))
    check(np.isfinite(full).all(), "Obstructed crossing or cycleway")
    result = iter(np.split(full, np.cumsum(list(map(len, queries)))[:-1]))
    data = bytearray()
    for section, ends in roads:
        poles, street, paths = next(result), next(result), next(result).reshape(-1, 2)
        check(
            np.max(abs(np.diff(street[::8]))) < 0.19
            and np.max(abs(street - np.interp(np.arange(97), np.arange(0, 97, 8), street[::8]))) < 0.045,
            "Crossing step",
        )
        check(np.max(abs(paths - np.linspace(paths[0], paths[-1], len(paths)))) < 0.045, "Sidewalk step")
        data += struct.pack(
            "<4I21f",
            *(section if len(section) == 4 else (*section, NONE, NONE)),
            poles[0],
            poles[-1],
            *ends.ravel(),
            *street[::8],
            *paths[-1],
        )
    for heights in result:
        check(np.max(abs(np.diff(heights))) < 0.03, "Cycleway step")
        data += np.rint(heights[::4] * 1000).astype("<i2").tobytes()
    return data


def write_network(folder, city, pts, d, plan):
    _, _, sections, turns, insertion = ROADS[city]
    signals = {k: j ^ side for j, section in enumerate(sections) for side, k in enumerate(section[::2])}
    indices = sorted(turns)
    nodes = ET.Element("nodes")
    edges = ET.Element("edges")
    add = ET.Element("additional")
    for k, n in enumerate(indices):
        m = indices[(k + 1) % len(indices)]
        x, _, z = pts[n]
        ET.SubElement(
            nodes,
            "node",
            id=f"j{n}",
            x=str(x),
            y=str(-z),
            type="traffic_light" if n in signals else "priority",
        )
        path = pts[n : m + 1] if m > n else np.r_[pts[n:], pts[: m + 1]]
        ET.SubElement(
            edges,
            "edge",
            {"from": f"j{n}", "to": f"j{m}"},
            id=f"s{n}",
            speed=str(turns[n]),
            numLanes="1",
            length=f"{(d[m]-d[n])%d[-1]:.6f}",
            shape=" ".join(f"{x:.4f},{-z:.4f}" for x, _, z in path),
            spreadType="center",
        )
        if n not in signals:
            continue
        prog = ET.SubElement(add, "tlLogic", id=f"j{n}", type="static", programID="ik", offset="0")
        phases = plan.entry if signals[n] == 0 else plan.exit
        now = 0
        for start, green in phases:
            if start > now:
                ET.SubElement(prog, "phase", duration=str(start - now), state="r")
            ET.SubElement(prog, "phase", duration=str(green), state="G")
            ET.SubElement(prog, "phase", duration="2", state="y")
            now = start + green + 2
        if now < plan.seconds:
            ET.SubElement(prog, "phase", duration=str(plan.seconds - now), state="r")
    ET.SubElement(add, "timedEvent", type="SaveTLSStates", dest="tls.xml.gz")
    cars = ET.Element("routes")
    ET.SubElement(
        cars,
        "vType",
        id="auto",
        carFollowModel="Krauss",
        length=str(BODY),
        minGap=str(GAP),
        sigma="0",
        tau="1.15",
        accel="2.5",
        decel="3.6",
        speedFactor="1.0",
        speedDev="0",
        maxSpeed="8",
    )
    for j, i in enumerate(insertion):
        start = indices.index(i)
        order = indices[start:] + indices[:start]
        ET.SubElement(
            cars,
            "route",
            id=f"tour{j}",
            edges=" ".join(f"s{k}" for k in order),
            repeat=str(CYCLES * plan.seconds // 30 + 4),
        )
    for i in range(plan.cars):
        depart, group = divmod(i, len(insertion))
        actor = depart + group * (plan.cars // len(insertion))
        ET.SubElement(
            cars,
            "vehicle",
            id=str(actor),
            type="auto",
            route=f"tour{group}",
            depart=str(depart * 2),
            departSpeed="max",
        )
    for name, doc in [("nodes.nod", nodes), ("links.edg", edges), ("control.add", add), ("cars.rou", cars)]:
        ET.indent(doc)
        ET.ElementTree(doc).write(folder / (name + ".xml"))


def run_sumo(folder, city, plan, bin_dir):
    def run(program, args):
        executable = str(bin_dir / program) if bin_dir else program
        ret = subprocess.run([executable, *args.split()], cwd=folder, capture_output=True, text=True)
        (folder / (program + ".log")).write_text(ret.stdout + ret.stderr)
        if ret.returncode:
            raise RuntimeError(ret.stderr[:800])
        return ret.stdout

    version = run("sumo", "--version").splitlines()[0]
    run(
        "netconvert",
        "--node-files nodes.nod.xml --edge-files links.edg.xml --no-internal-links "
        "--no-turnarounds --output-file ring.net.xml --precision 6"
        + (" --lefthand" if city == "perth" else ""),
    )
    run(
        "sumo",
        f"--net-file ring.net.xml --additional-files control.add.xml --route-files cars.rou.xml "
        f"--begin 0 --end {plan.seconds*CYCLES} --step-length 0.1 --seed 2306 --time-to-teleport -1 "
        "--fcd-output traces.xml.gz --fcd-output.attributes id,speed,pos,lane --precision 6 "
        "--no-step-log --collision.action warn --collision-output collisions.xml",
    )
    check(ET.parse(folder / "collisions.xml").find(".//collision") is None, "SUMO collision")
    return version


def traces(folder, city, plan, d):
    """FCD timestamps label the step. Use its end for the new position."""
    ticks = HZ * plan.seconds
    start = (CYCLES - 3) * ticks
    points = np.full((3 * ticks, plan.cars, 2), np.nan)
    with gzip.open(folder / "traces.xml.gz") as src:
        for _, row in ET.iterparse(src):
            if row.tag != "timestep":
                continue
            k = round(float(row.get("time")) * HZ) - start
            if k >= 0:
                for v in row:
                    lane = int(v.get("lane").split("_")[0][1:])
                    # A TLS stops the front 1 m before the node. Align that
                    # standstill position with the IKT centre stop marker.
                    points[k, int(v.get("id"))] = (
                        (d[lane] + float(v.get("pos")) + 1.0) % d[-1],
                        float(v.get("speed")),
                    )
            row.clear()
    check(np.isfinite(points).all(), "Missing driver after warm-up")
    signals = {k: np.full(ticks, 255, dtype="u1") for section in ROADS[city][2] for k in section[::2]}
    with gzip.open(folder / "tls.xml.gz") as src:
        for _, row in ET.iterparse(src):
            if row.tag != "tlsState":
                continue
            k = round(float(row.get("time")) * HZ) - (CYCLES - 1) * ticks
            if k >= 0:
                signals[int(row.get("id")[1:])][k] = {"r": 0, "y": 1, "G": 2}[row.get("state")]
            row.clear()
    for signal in signals.values():
        check(set(signal) == {0, 1, 2}, "Missing traffic light states")
    return points, signals


def validate(city, plan, points, signals, d):
    n = HZ * plan.seconds
    laps = len(ROADS[city][4])
    count = plan.cars // laps
    # In Perth the convoys swap sides after one period. Require another
    # complete period to match positions AND velocities of the original IDs.
    check(np.max(abs(points[n:] - np.roll(points[:-n], count, axis=1))) < 1e-5, "Phase seam")
    history = points[-laps * n - 1 : -1]
    pos, speed = history.transpose(2, 0, 1)
    length = d[-1]
    delta = np.diff(pos, axis=0, prepend=pos[-1:])
    delta -= length * np.rint(delta / length)
    check(
        np.max(abs(delta * HZ - speed)) < 0.001 and np.min(speed) >= 0 and np.max(speed) < 8, "FCD velocity"
    )
    check(np.max(abs(delta.sum(axis=0) - length)) < 0.001, "Incomplete lap")
    ordered = np.sort(pos, axis=1)
    check(
        np.min(np.diff(ordered, axis=1, append=ordered[:, :1] + length)) > BODY + GAP - 0.01,
        "Excessive density",
    )
    report = {"period_s": plan.seconds, "lap_s": plan.seconds * laps, "cars": plan.cars, "links": []}
    for stop, state in signals.items():
        advance = (pos - d[stop] + length / 2) % length - length / 2
        # The front reaches the line 0.61 m after its nominal centre stop.
        times = np.where((advance >= 0.61) & (advance - delta < 0.61) & (advance < 2.0))[0]
        check(len(times) == plan.cars and np.all(state[(times - 1) % n] != 0), "Red light entry")
        conflict = (advance > 0.15) & (advance < 12)
        check(np.min(speed[conflict]) > 0.1, "Blocked pedestrian crossing")
    sections = ROADS[city][2]
    for side in range(laps):
        upstream = sections[side][side * 2]
        downstream = sections[1 - side][side * 2]
        distance = (d[downstream] - d[upstream]) % length
        # Do not let a car enter unless it can clear BOTH the crossing
        # and the cycleway, even if every admitted driver has to stop.
        capacity = int((distance - 16.5) // (BODY + GAP)) + 1
        ahead = (pos - d[upstream]) % length
        held = speed < 0.15
        between = (ahead > 0.15) & (ahead <= distance + 0.1)
        occupied = between & (ahead > 0.61)
        # Once the downstream leader moves beyond its line the whole
        # column may advance. Protect all admissions while the exit is red.
        red = np.tile(signals[downstream], laps) == 0
        check(np.max(occupied[red].sum(axis=1)) <= capacity, "Downstream reservation full")
        queue = (held & between).sum(axis=1)
        waiting = np.any(held & (ahead > length - 3.0), axis=1)
        full = int(np.count_nonzero((queue == capacity) & waiting))
        if plan == PLANS[city]["peak"]:
            check(full > 0, "No spillback to the upstream signal")
        report["links"].append(
            dict(
                entry=upstream,
                exit=downstream,
                length_m=round(float(distance), 3),
                capacity=capacity,
                queue_max=int(queue.max()),
                full_and_waiting_s=full / HZ,
            )
        )
    # One trajectory per ID stored in 16.16 sample indices. Perth's second
    # platoon is the first shifted by one signal period, with its own liveries.
    samples = np.interp(pos[:, :count], d, np.arange(len(d)))
    packed = np.rint(samples * 65536).astype("<u4") % ((len(d) - 1) * 65536)
    return packed, report


def bake(city, root, probe, bin_dir):
    net = controls.Network(city)
    route, old, sections, _, _ = ROADS[city]
    pts, d = measure(net)
    dest = root / city
    dest.mkdir(parents=True)
    data = bytearray(struct.pack("<III", route, old, len(pts)))
    data += terrain(net, probe)
    results = {}
    for mode, plan in PLANS[city].items():
        folder = dest / mode
        folder.mkdir()
        write_network(folder, city, pts, d, plan)
        version = run_sumo(folder, city, plan, bin_dir)
        points, signals = traces(folder, city, plan, d)
        tracks, report = validate(city, plan, points, signals, d)
        lights = np.zeros(plan.seconds * HZ, dtype="u1")
        for j, section in enumerate(sections):
            for side, index in enumerate(section[::2]):
                lights |= signals[index] << (4 * j + 2 * side)
        data += struct.pack("<II", len(lights), tracks.shape[1]) + lights.tobytes() + tracks.T.tobytes()
        results[mode] = dict(sumo=version, **report)
        print(city, mode, report, flush=True)
    crc = lambda name: zlib.crc32((net.path / name).read_bytes())
    header = struct.pack(
        "<4sIIII", b"IKC1", crc("traffic.ikt"), crc("junctions.ikj"), len(data), zlib.crc32(data)
    )
    (dest / "corridor.ikc").write_bytes(header + data)
    (dest / "results.json").write_text(json.dumps(results, indent=2) + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--bin", type=Path, help="Directory with sumo and netconvert")
    parser.add_argument("--probe", type=Path, required=True, help="Compiled paris_traffic_probe")
    parser.add_argument("--city", choices=ROADS)
    args = parser.parse_args()
    for name in [args.city] if args.city else ROADS:
        bake(name, args.out.resolve(), args.probe.resolve(), args.bin.resolve() if args.bin else None)
