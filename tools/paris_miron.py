"""Reconstruct the two gables and the Hôtel de Beauvais after Sens in IKAROS."""

import argparse
import hashlib
import json
import re
import zlib
from pathlib import Path

import numpy as np
import shapely as sh
from paris_guichets_sol import recut
from paris_halles import ROOT, VERTEX, Overlay, nearby
from paris_halles_mesh import Mesh
from paris_miron_survey import DATA, HOTEL, HOUSES, SOURCE

# Only the two roofs, their wall loops and their own generic accessories.
# Zero-based half-open triangle ranges in metro.iks. A party wall on another
# polygon, even with the *same* endpoints, belongs to its neighbour.
# Each entry records layer, parent size, ranges and SHA-256 prefix of the cut.
CUTS = {
    7409: (2, 257, [(197, 209)], "94cfc98f58a7b4bdb542"),
    7472: (2, 312, [(204, 216)], "2d1bc9e9129833883396"),
    9814: (2, 28, [(10, 12)], "aa2ec65ff1373ceff62f"),
    11976: (2, 28, [(10, 12)], "5fcec48e6ed1d3a944bc"),
    17362: (1, 3946, [(433, 447), (3211, 3353)], "45e36a0b610f6841f561"),
    17392: (1, 4459, [(377, 409), (3058, 3209)], "0853730a03dbe4767671"),
    21218: (2, 192, [(54, 56), (118, 120), (182, 184)], "156e41b26ad0d232c95d"),
    24804: (2, 64, [(54, 56)], "099a393003e32fb6aa93"),
    28389: (2, 186, [(52, 54), (114, 116), (176, 178)], "f33ebaa288c1ae0028f3"),
    31974: (2, 62, [(52, 54)], "4e6b76ead91910ebeb21"),
    33820: (2, 6, [(0, 6)], "d49e9f9b09cd8a378614"),
    35310: (2, 2, [(0, 2)], "e46bf5f54d00a4f42a02"),
    36800: (2, 6, [(0, 6)], "46b4b8b1df4a49ea51e0"),
    38288: (2, 2, [(0, 2)], "cd5a59c6d7ce5e3c6d9d"),
}


def layers(root):
    spec = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([a-z]+\.ikh)"', spec.split("districtFiles{")[1].split("};")[0]
    )
    order = order[: order.index("maraisnord.ikh") + 1]
    if (root / "sens.ikh").is_file():
        order.append("sens.ikh")
    return order


def check_prior(patch):
    """Check added district blocks too, even when they have distinct IDs."""
    plots = (
        sh.transform(sh.box(-4.11, -16.12, 5.34, 0.84), HOUSES.world),
        sh.transform(
            sh.Polygon(
                [
                    (-0.38, -1.49),
                    (28.85, -1.49),
                    (27, 24.9),
                    (21.04, 25),
                    (17.3, 39.75),
                    (8.53, 39.75),
                    (-7.52, 24.45),
                ]
            ),
            HOTEL.world,
        ),
    )
    for i, record in (patch.structures | patch.accessories).items():
        path, offset, count, size, box, *_ = record
        for plot in plots:
            if not sh.intersects(plot, sh.box(box[0], box[2], box[3], box[5])):
                continue
            with path.open("rb") as f:
                f.seek(offset)
                old = np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(
                    count, 3
                )
            footprint = sh.convex_hull(
                sh.multipoints(old["p"][:, :, ::2].astype(float))
            )
            if sh.intersects(plot, footprint).any():
                raise ValueError(
                    f"Existing geometry in Miron at {path.name}, block {i}"
                )


def strip(root, patch):
    seen = set()
    count = 0
    for i, layer, detail, size, _, mesh in nearby(
        root, (4900, 130, 5042, 240), include_relief=False
    ):
        if i not in CUTS:
            continue
        kind, length, ranges, check = CUTS[i]
        if i in patch.claimed or (layer, detail, len(mesh)) != (kind, 0, length):
            raise ValueError(f"Miron would alter a reworked or changed block {i}")
        take = np.zeros(len(mesh), bool)
        for a, b in ranges:
            take[a:b] = True
        cut = mesh[take]
        if hashlib.sha256(cut.tobytes()).hexdigest()[:20] != check:
            raise ValueError(f"Unverified original faces at block {i}")
        if not np.isin(
            cut["id"], (0, 8, 24, 28) if kind == 2 else (10, 15, 16, 27)
        ).all():
            raise ValueError(f"Foreign object at block {i}")
        patch.replace(i, len(mesh), size, layer, detail, mesh[~take])
        seen.add(i)
        count += len(cut)
    if seen != CUTS.keys() or count != 399:
        raise ValueError(f"Incomplete Miron selection: {count} triangles from {seen}")
    print(f"Miron: {count} original faces verified on {len(seen)} blocks")


class Court:
    """Only the previously plain floor behind the closed doors at No. 68."""

    def __init__(self, h):
        self.h = h
        self.extent = sh.Polygon(
            [
                (3.2, 12.5),
                (20.8, 12.5),
                (20.8, 30.3),
                (16.9, 36.6),
                (8.3, 36.6),
                (3.2, 26.4),
            ]
        )
        self.gutter = sh.LineString([(13.18, 13.2), (13.18, 35.8)]).buffer(
            0.115, cap_style="flat"
        )
        self.edges = sh.union_all(
            [
                self.extent.boundary,
                self.extent.buffer(-1).boundary,
                self.gutter.boundary,
                self.extent.buffer(-1.68).boundary,
            ]
        )

    def profile(self, coords, initial):
        v = coords[:, 1]
        h = self.h
        level = np.interp(
            v,
            [13, 20.5, 24.5, 33],
            [h["portico"] - 0.16, h["portico"], h["court"], h["apse"]],
        )
        d = sh.distance(sh.points(coords), self.extent.boundary)
        return np.where(
            sh.contains_xy(self.extent, *coords.T),
            initial + (level - initial) * np.minimum(1, d),
            initial,
        )

    def label(self, coords, mesh):
        if np.any(mesh["tag"] != 0) or not np.all(mesh["rgb"] == [175, 170, 155]):
            raise ValueError("The Beauvais court is no longer generic terrain")
        points = coords.mean(axis=1).T
        for shape, rgb in (
            (self.extent, (174, 158, 135)),
            (self.gutter, (137, 126, 112)),
        ):
            mask = sh.contains_xy(shape, *points)
            mesh["id"][mask], mesh["tag"][mask], mesh["rgb"][mask] = 36, 6, rgb
            mesh["uv"][mask] = coords[mask]


def build(root, output, data):
    from paris_miron_beauvais import hotel
    from paris_miron_bois import houses

    if data["sha256"] != SOURCE:
        raise ValueError("Unrecognised LiDAR summary")
    patch = Overlay(root, after=layers(root))
    check_prior(patch)
    strip(root, patch)
    for key, frame, draw in (("houses", HOUSES, houses), ("hotel", HOTEL, hotel)):
        h = {key: record["height"] for key, record in data[key].items()}
        if key == "hotel":
            recut(root, patch, Court(h), frame.local, frame.world, "Beauvais")
            if patch.recut != {2167}:
                raise ValueError(f"Unexpected inner court footprint {patch.recut}")
        g = Mesh(frame.world)
        draw(g, h)
        print(key)
        patch.add(g)
    patch.save(output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--out", type=Path)
    cli.add_argument("--survey", type=Path, default=DATA)
    opt = cli.parse_args()
    build(
        opt.source,
        opt.out or opt.source / "miron.ikh",
        json.loads(opt.survey.read_text()),
    )
