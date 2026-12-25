"""Audit the assembled Marais and the archived IKT geometry without a renderer."""
import argparse
import re
import struct
import zlib
from pathlib import Path

import numpy as np
import shapely as sh
from paris_architecture import VERTEX
from paris_halles import nearby
from paris_maraisrues import ROOT, SLAB, STRIPES, Ground, Overlay, Plan


def original_blocks(path):
    with path.open("rb") as f:
        magic, _, count = struct.unpack("<4sII", f.read(12))
        if magic != b"IKH1":
            raise ValueError(f"Unknown overlay {path}")
        headers = [struct.unpack("<7I6f", f.read(52)) for _ in range(count)]
        for index, _, _, layer, _, _, size, *_ in headers:
            packed = f.read(size)
            if layer in (0, 256):
                yield index, np.frombuffer(zlib.decompress(packed), VERTEX).reshape(-1, 3)


def terrain(root, city, plan):
    old = dict(original_blocks(root / "maraisrues.ikh"))
    active = {i: city.terrain(i, 0, city.ground[i][4], None)[2] for i in old}
    total = 0
    for i, prior in original_blocks(root / "maraissud.ikh"):
        if i not in old:
            continue
        kept = {face.tobytes() for face in old[i]}
        for face in prior[prior["id"][:, 0] == 36]:
            if face.tobytes() not in kept:
                raise ValueError(f"Altered forecourt at {i}")
            total += 1
    # Carnavalet has its own transition at the back edge of the footway.
    # Check every other street material on the shared tiles byte-for-byte.
    special = 0
    for i, before in old.items():
        if city.ground[i][0].name == "maraisrues.ikh":
            continue
        first = before[:, 0]
        mask = ((first["id"] == 36) & np.any(first["rgb"] != SLAB[1], axis=1))
        mask |= (first["id"] == 5) & (first["tag"] == STRIPES)
        kept = {face.tobytes() for face in active[i]}
        for face in before[mask]:
            if face.tobytes() not in kept:
                raise ValueError(f"Lost road or crossing at {i}")
            special += 1
    ground = Ground(list(active.values()))
    delta = np.abs([ground(x, z) - h for x, z, h in plan.samples])
    if len(delta) != 222 or np.median(delta) > .05 or delta.max() > .17:
        raise ValueError("Changed grade in final terrain")
    print(f"{len(active)} tiles, {total} forecourt and {special} road faces unchanged on shared tiles")
    print(f"{len(delta)} final grades: median {np.median(delta):.3f}, max {delta.max():.3f} m")


def furniture(root, city, plan):
    blocks, awnings = [], []
    frame = plan.extent.envelope.buffer(15.)
    for path, offset, count, size, box, detail in city.accessories.values():
        if not frame.intersects(sh.box(box[0], box[2], box[3], box[5])):
            continue
        with path.open("rb") as f:
            f.seek(offset)
            mesh = np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(count, 3)
        if path.name == "maraisrues.ikh" and detail:
            blocks.append(mesh)
        else:
            awnings.append(mesh[mesh[:, 0]["id"] == 28])
    mesh = np.concatenate(blocks)
    # A display is two triangles. Check its lower edge against the facades
    # of the active buildings, accounting for the 55 mm glazing offset.
    windows = mesh[mesh["id"][:, 0] == 45][::2]
    walls, trees = [], []
    for i, layer, _, _, _, m in nearby(root, frame.bounds, include_relief=False):
        if layer == 3:
            trees.append(m[:, [0, 2]])
        elif layer == 1 and i not in city.structures:
            walls.append(m)
        elif layer == 2 and i not in city.accessories:
            awnings.append(m[m[:, 0]["id"] == 28])
    for i, (_, _, _, _, box) in city.structures.items():
        if frame.intersects(sh.box(box[0], box[2], box[3], box[5])):
            walls.append(city.building(i))
    walls = np.concatenate(walls)
    walls = walls[walls["id"][:, 0] == 15]["p"].astype(float)
    lines = sh.linestrings(walls[:, :, ::2])
    index = sh.STRtree(lines)
    canvas = np.concatenate(awnings)["p"].astype(float)
    shades = sh.STRtree(sh.convex_hull(sh.multipoints(canvas[:, :, ::2])))
    if len(windows) != 28:
        raise ValueError("Unexpected storefront count")
    for window in windows:
        a, b = window["p"][:2, ::2].astype(float)
        u = (b-a) / np.linalg.norm(b-a)
        n = u[::-1] * (-1, 1)
        points = sh.points(np.linspace(a, b, 9) - .055*n)
        h = window["p"][0, 1] + 1.
        samples, ids = index.query(points, predicate="dwithin", distance=.005)
        overlap = (walls[ids, :, 1].min(1) < h) & (walls[ids, :, 1].max(1) > h)
        if len(np.unique(samples[overlap])) != len(points):
            raise ValueError(f"Shop lost its supporting wall near {a}")
        center = (a+b)*.5
        street = min(plan.axes.values(), key=lambda line: line.distance(sh.Point(center)))
        approach = street.interpolate(street.project(sh.Point(center))).coords[0]
        if (approach-center) @ n <= 0:
            raise ValueError(f"Shop faces away from the street near {a}")
        clear = sh.Polygon([a, b, b + 1.95*n, a + 1.95*n])
        hits = canvas[shades.query(clear, predicate="intersects"), :, 1]
        if ((hits.max(1) > h-1.10) & (hits.min(1) < h+2.35)).any():
            raise ValueError(f"Generic awning through the storefront near {a}")
    print(f"{len(windows)} outward-facing windows, {9*len(windows)} wall anchors")
    footprints = sh.STRtree(sh.convex_hull(sh.multipoints(mesh["p"][:, :, ::2].astype(float))))
    lamps = np.fromfile(root / "lamps.ikl", "<f4", offset=8).reshape(-1, 3)
    for kind, points, radius in (("lamp", lamps[:, ::2], .17), ("tree", np.concatenate(trees), .32)):
        if footprints.query(sh.points(points), predicate="dwithin", distance=radius).size:
            raise ValueError(f"Furniture meets {kind}")
    return footprints


def traffic(root, plan, footprints):
    # The source archive deliberately retains original numbers. The CPU
    # test independently verifies which routes and spaces are actually live.
    with (root / "traffic.ikt").open("rb") as f:
        magic, routes, parked = struct.unpack("<4sII", f.read(12))
        if magic != b"IKT1":
            raise ValueError("Expected IKT1")
        for i in range(routes):
            count, service, _ = struct.unpack("<III", f.read(12))
            xz = np.fromfile(f, "<f4", count*3).reshape(-1, 3)[:, ::2]
            line = sh.LineString(np.vstack([xz, xz[0]]))
            if i == 765:
                walkway = plan.axes["Debelleyme"].buffer(1.6, cap_style="flat")
                length = line.intersection(walkway).length
                if not service or count != 7*32 or length < 32.:
                    raise ValueError("Re-check the Debelleyme traffic filter")
                print(f"IKT {i}: {length:.2f} m inside the pedestrian strip, {count//32} drivers excluded")
            elif footprints.query(line, predicate="dwithin", distance=1.56).size:
                raise ValueError(f"Furniture near IKT {i}")
        cars = np.fromfile(f, "<f4", parked*6).reshape(-1, 6)
        for i, car in enumerate(cars):
            if i in (2322, 2323, 2324, 2654, 2693, 2694):
                continue
            p, u = car[:3:2], car[3::2]
            body = sh.LineString([p - 2.24*u, p + 2.24*u])
            if footprints.query(body, predicate="dwithin", distance=1.12).size:
                raise ValueError(f"Furniture near parked car {i}")
    print(f"{routes} source circuits and {parked} parking records checked")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    root = cli.parse_args().source
    spec = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(r'"([\w-]+\.ikh)"', spec.split("districtFiles", 1)[1].split("};", 1)[0])
    city = Overlay(root, order[:order.index("maraisnord.ikh")+1])
    plan = Plan()
    terrain(root, city, plan)
    traffic(root, plan, furniture(root, city, plan))
