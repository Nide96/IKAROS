"""Orthographic shop elevations and a plan cut, with the CPU walker's joint positions."""

import argparse
import json
import subprocess
from itertools import groupby
from pathlib import Path

from paris_forum import BAY, FAR, RECESS, SHOPS, START, shops


def projection(mesh, plan):
    # No camera, shader or lighting. Flatten the original triangles onto a
    # vertical plane, then omit roof, fascia and stock for the floor plan.
    faces = []
    for level, batch in mesh.batches.items():
        for points, _, tint, *_ in batch:
            if plan:
                if level != FAR or min(y for u, v, y in points) > 4.65:
                    continue
                tri = [(v - START, 59 + RECESS - u) for u, v, y in points]
                depth = sum(y for u, v, y in points)
            else:
                tri = [(v - START, 4.85 - y) for u, v, y in points]
                depth = -sum(u for u, v, y in points)
            (a, b), (c, d), (e, f) = tri
            if abs((c - a) * (f - b) - (e - a) * (d - b)) < 0.000001:
                continue
            path = "M" + " ".join(f"{100 * x:.1f},{100 * y:.1f}" for x, y in tri) + "Z"
            faces.append((depth, "#" + bytes(int(value) for value in tint).hex(), path))
    faces.sort(key=lambda t: t[0])
    return "".join(
        f'<path fill="{colour}" stroke="{colour}" stroke-width=".58" d="'
        + "".join(row[2] for row in rows)
        + '"/>'
        for colour, rows in groupby(faces, key=lambda t: t[1])
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("clients", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    path = Path(__file__).with_name("patio.template.html")
    raw = subprocess.check_output([args.clients.resolve()], text=True)
    data = json.loads(raw)
    assert len(data["frames"]) == 24 * data["hz"] + 1 and len(data["frames"][0]) == 15
    data["names"] = [s[0] for s in SHOPS]
    data["bay"] = BAY * 100
    html = path.read_text()
    mesh = shops()
    args.output.write_text(
        html.replace("__FACADES__", projection(mesh, False))
        .replace("__PLAN__", projection(mesh, True))
        .replace("__CLIENTS__", json.dumps(data, separators=(",", ":")))
    )


if __name__ == "__main__":
    main()
