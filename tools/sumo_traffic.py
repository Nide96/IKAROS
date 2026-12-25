#!/usr/bin/env python3
"""Bake short, reproducible SUMO approach profiles for the two IKAROS cities.

One local lane per approach, with its own speed, measured tangent and signal
offset. The IKT1 circuit remains authoritative for curves, height and turns.
No SUMO runtime, network access or Python interpreter is needed by the game.
"""

import argparse
import collections
import dataclasses
import gzip
import json
import math
from pathlib import Path
import struct
import subprocess
import xml.etree.ElementTree as ET
import zlib

ROOT = Path(__file__).resolve().parents[1]
NONE = 0xFFFFFFFF
STEP = 0.1
ARRIVAL = 12.0
HEADWAY = 8.0


@dataclasses.dataclass(frozen=True)
class Lane:
    site: int
    rule: int
    route: int
    stop: int
    speed: float
    wait: float
    x: float
    z: float
    angle: float


def approaches(folder):
    """Use the game archive, including left traffic in Perth. No new streets."""
    with (folder / "traffic.ikt").open("rb") as f:
        magic, count, parked = struct.unpack("<4sII", f.read(12))
        if magic != b"IKT1" or not 1 <= count <= 4096:
            raise ValueError("Invalid circuit archive")
        routes = []
        for _ in range(count):
            n, _, phase = struct.unpack("<III", f.read(12))
            if n > 1 << 20 or n < 64 or n % 32 or phase >= 128:
                raise ValueError("Invalid IKT1 route size or phase")
            pts = list(struct.iter_unpack("<fff", f.read(n * 12)))
            if len(pts) != n:
                raise ValueError("Truncated circuit")
            routes.append((phase / 16.0, pts))
        if f.seek(0, 2) != 12 + count * 12 + sum(len(p) * 12 for _, p in routes) + parked * 24:
            raise ValueError("Invalid IKT1 length")
    entries = (folder / "junctions.ikj").read_text().splitlines()
    if not entries or entries[0].split() != ["IKJ1", str(count), str(len(entries) - 1)]:
        raise ValueError("Invalid IKJ1 header")
    for site, data in enumerate(entries[1:]):
        row = data.split()
        rule, a, i, _, b, j, _ = map(int, row[:7])
        if rule == 1:  # Give-way has its own reservation. No fictional light.
            continue
        if rule not in (0, 2, 3) or (rule == 0 and b == NONE):
            raise ValueError("Invalid approach")
        pair = [(a, i)] + ([(b, j)] if b != NONE else [])
        if any(not 0 <= r < count or not 0 <= s < min(len(routes[r][1]), 65536) for r, s in pair):
            raise ValueError("Invalid circuit reference")
        arrivals = [s * 0.25 - routes[r][0] for r, s in pair]
        offset = math.remainder(arrivals[-1] - arrivals[0], HEADWAY)
        green = arrivals[0] + offset * 0.5
        if rule in (2, 3):
            start = 8 + int(b != NONE)
            x, z, xx, zz = map(float, row[start : start + 4])
            duration = max(5.5, math.hypot(xx - x, zz - z) / 1.77 + 0.5)
            green += min(-1.65, 4.30 - duration) + duration + 0.62
        else:
            green += 4.15
        for (r, s), arrival in zip(pair, arrivals):
            wait = (green - arrival) % HEADWAY
            pts = routes[r][1]
            if not 2.0 <= wait <= 6.0:
                raise ValueError("Invalid approach interval")
            # Mean path speed in the last two seconds, including the slope.
            speed = sum(math.dist(pts[s - k], pts[s - k - 1]) for k in range(8)) / 2
            if not 0.001 < speed < 20.0:
                raise ValueError("Invalid approach speed")
            x, _, z = pts[s]
            ax, _, az = pts[s - 1]
            bx, _, bz = pts[(s + 1) % len(pts)]
            yield Lane(site, rule, r, s, round(speed, 4), wait, x, z, math.atan2(az - bz, bx - ax))


def write_network(work, lanes):
    """Unroll each approach into a local longitudinal coordinate.

    Use a separate, aligned origin for each corridor so SUMO never invents
    links between neighbouring roads or stacked bridges. The red phase ends at
    the game's release. The service window is long enough to export both cars
    before the free-flow clock takes over. No spatial position is imported.
    """
    nodes = ET.Element("nodes")
    edges = ET.Element("edges")
    tls = ET.Element("additional")
    demand = ET.Element("routes")
    for i, lane in enumerate(lanes):
        dx, dy = math.cos(lane.angle), math.sin(lane.angle)
        # Separate the independent lanes on a grid. Distances are in metres.
        for key, dist in (("a", -250), ("b", 0), ("c", 350)):
            at = ET.SubElement(
                nodes,
                "node",
                id=f"{key}{i}",
                x=f"{(i % 40) * 720 + dx * dist:.5f}",
                y=f"{(i // 40) * 720 + dy * dist:.5f}",
                type="traffic_light" if key == "b" else "priority",
            )
            if key == "b":
                at.set("tl", f"s{i}")
        for src, dst, length in (("a", "b", 250), ("b", "c", 350)):
            ET.SubElement(
                edges,
                "edge",
                {"from": f"{src}{i}", "to": f"{dst}{i}"},
                id=f"{src}{i}",
                length=str(length),
                speed=f"{lane.speed:.4f}",
                numLanes="1",
                spreadType="center",
            )
        logic = ET.SubElement(tls, "tlLogic", id=f"s{i}", type="static", programID="ikaros", offset="0")
        for duration, state in ((ARRIVAL + lane.wait, "r"), (24.0, "G"), (1.4, "y")):
            ET.SubElement(logic, "phase", duration=f"{duration:.1f}", state=state)
        # A cross street can intersect the same route twice. At paired
        # junctions keep the 3 s departure window reserved by the game.
        accel = min(2.7, lane.speed / 3.0) if lane.rule == 0 else 2.7
        ET.SubElement(
            demand,
            "vType",
            id=f"car{i}",
            carFollowModel="Krauss",
            length="4.48",
            minGap="2.0",
            sigma="0",
            tau="1.25" if lane.rule == 0 else "1.55",
            accel=f"{accel:.6f}",
            decel="3.6",
            speedFactor="1.0",
            speedDev="0",
            maxSpeed=str(lane.speed),
        )
        ET.SubElement(demand, "route", id=f"r{i}", edges=f"a{i} b{i}")
    for role, departure in enumerate((0.0, HEADWAY)):
        for i, lane in enumerate(lanes):
            ET.SubElement(
                demand,
                "vehicle",
                id=f"{i}_{role}",
                type=f"car{i}",
                route=f"r{i}",
                depart=str(departure),
                departPos=f"{250 - ARRIVAL * lane.speed:.6f}",
                departSpeed="max",
            )
    for name, root in (
        ("nodes.nod.xml", nodes),
        ("edges.edg.xml", edges),
        ("control.add.xml", tls),
        ("vehicles.rou.xml", demand),
    ):
        ET.indent(root)
        ET.ElementTree(root).write(work / name, encoding="utf-8", xml_declaration=True)


def run_sumo(work, lanes, binary_dir):
    def run(name, *args):
        path = str(binary_dir / name) if binary_dir else name
        proc = subprocess.run([path, *args], cwd=work, text=True, capture_output=True)
        (work / f"{name}.log").write_text(proc.stdout + proc.stderr)
        if proc.returncode:
            raise RuntimeError(f"{name} failed: {proc.stderr[:700]}")
        return proc.stdout

    version = run("sumo", "--version").splitlines()[0]
    run(
        "netconvert",
        "--node-files",
        "nodes.nod.xml",
        "--edge-files",
        "edges.edg.xml",
        "--no-internal-links",
        "--no-turnarounds",
        "--output-file",
        "approaches.net.xml",
        "--precision",
        "6",
    )
    run(
        "sumo",
        "--net-file",
        "approaches.net.xml",
        "--additional-files",
        "control.add.xml",
        "--route-files",
        "vehicles.rou.xml",
        "--begin",
        "0",
        "--end",
        "30",
        "--step-length",
        str(STEP),
        "--seed",
        "2303",
        "--time-to-teleport",
        "-1",
        "--fcd-output",
        "queues.xml.gz",
        "--fcd-output.attributes",
        "id,speed,pos,lane",
        "--precision",
        "6",
        "--no-step-log",
        "--collision.action",
        "warn",
        "--collision-output",
        "collisions.xml",
    )
    if ET.parse(work / "collisions.xml").find(".//collision") is not None:
        raise RuntimeError("SUMO detected a collision in the calibration batch")
    records = collections.defaultdict(list)
    with gzip.open(work / "queues.xml.gz") as source:
        for _, tag in ET.iterparse(source):
            if tag.tag == "vehicle":
                idx, role = map(int, tag.attrib["id"].split("_"))
                q = records[idx, role]
                pos = float(tag.attrib["pos"]) + (250 if tag.attrib["lane"].startswith("b") else 0)
                q.append((float(tag.attrib["speed"]) / lanes[idx].speed, pos))
            if tag.tag == "timestep":
                tag.clear()
    if len(records) != 2 * len(lanes):
        raise RuntimeError("Missing second vehicle")
    return version, records


def samples(speeds):
    """Fixed 10 Hz speed knots. Runtime integrates the linear segments exactly."""
    data = [round(v * 10000) for v in speeds]
    if not data or not all(0 <= x <= 10000 for x in data):
        raise ValueError("Invalid normalised FCD velocity")
    return data


def encode(lane, first, second):
    # Keep the deceleration ending at the first stopped sample and the
    # acceleration starting at the last. The exact hold is on the IKJ1 clock.
    lead = samples(first)
    if len(lead) != 300 or len(second) != 220:
        raise ValueError("Delayed insertion or incomplete SUMO trace")
    stopped = lead.index(0)
    restart = len(lead) - 1 - lead[::-1].index(0)
    braking = lead[stopped - 24 : stopped + 1]
    launch = lead[restart : restart + 33]
    if (
        len(braking) != 25
        or len(launch) != 33
        or braking[0] != 10000
        or launch[-1] != 10000
        or braking != sorted(braking, reverse=True)
        or launch != sorted(launch)
    ):
        raise ValueError(f"Unrepresentable stop on route {lane.route}")
    # The follower crosses the nominal stop 8 s after the lead. Cut the
    # last residual speed deficit (at most 2%) with a single 0.1 s segment.
    follow = samples(second[70:]) + [10000]
    if follow[0] != 10000 or follow[-2] < 9800:
        raise ValueError(f"Unrepresentable follower on route {lane.route}")
    return struct.pack(
        "<213H", lane.route, lane.stop, lane.site, round(lane.wait * 1000), *braking, *launch, *follow
    )


def archive(folder, packets):
    payload = b"".join(packets)
    return (
        struct.pack(
            "<4sIIII",
            b"IKQ1",
            len(packets),
            zlib.crc32((folder / "traffic.ikt").read_bytes()),
            zlib.crc32((folder / "junctions.ikj").read_bytes()),
            zlib.crc32(payload),
        )
        + payload
    )


def bake(city, dest, binary_dir):
    folder = ROOT / "assets" / city
    work = dest / city
    work.mkdir(parents=True, exist_ok=False)
    lanes = list(approaches(folder))
    write_network(work, lanes)
    version, records = run_sumo(work, lanes, binary_dir)
    packets = []
    rows = []
    for i, lane in enumerate(lanes):
        lead, follow = ([s for s, _ in records[i, role]] for role in (0, 1))
        packets.append(encode(lane, lead, follow))
        rows.append(
            dict(
                dataclasses.asdict(lane),
                follower_min=min(follow),
                stopped_s=round(STEP * sum(x < 0.00005 for x in lead), 2),
            )
        )
    output = archive(folder, packets)
    (work / "queues.ikq").write_bytes(output)
    overview = dict(
        sumo=version,
        city=city,
        approaches=len(lanes),
        vehicles=len(records),
        bytes=len(output),
        follower_below_95=sum(x["follower_min"] < 0.95 for x in rows),
    )
    (work / "approaches.json").write_text(json.dumps(dict(**overview, lanes=rows), indent=2) + "\n")
    print(overview)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True, help="Workspace for the two SUMO networks")
    parser.add_argument("--bin", type=Path, help="Directory containing netconvert and sumo")
    parser.add_argument("--city", choices=["paris", "perth"])
    args = parser.parse_args()
    for name in [args.city] if args.city else ["paris", "perth"]:
        bake(name, args.out.resolve(), args.bin.resolve() if args.bin else None)
