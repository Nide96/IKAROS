"""Refine three road junctions without renumbering the Clignancourt archive."""

import struct
from copy import copy
from pathlib import Path

import numpy as np
import shapely as s
from paris_halles import encode
from paris_nord18.reseau import cut, pack, surface
from paris_ornano.gates import GATES, open_stairs

TILES = {(3968, -4608), (4096, -4480), (3712, -4352)}
START, END, *_ = GATES[3]
ALONG = np.subtract(END, START)
ALONG /= np.linalg.norm(ALONG)
ACROSS = ALONG[::-1] * [1, -1]
FRAME = np.stack([ACROSS, ALONG])


def paving():
    # The stone apron leads north to the tramway and south to the Belliard
    # crossing. Trim the corners and carry the kerbstone edge around them.
    landing = s.box(-3.85, -3.18, 3.54, 8.35)
    approach = s.box(-1.85, -20, 1.85, 0)
    corner = (
        s.union_all([landing, approach])
        .buffer(1.7, quad_segs=5)
        .buffer(-2.39, quad_segs=5)
        .buffer(0.69, quad_segs=4)
    )
    return s.transform(corner, lambda p: p @ FRAME + START)


def grade(xyz):
    # The LiDAR penetrates partway down the steps. Do not retain that
    # depression in the footpath outside the cut. Follow the sill and
    # ease back to the original grade before the adjacent two roadways.
    u, v = ((xyz[:, :, ::2] - START) @ FRAME.T).transpose(2, 0, 1)

    def fade(a):
        t = np.clip(a, 0, 1)
        return t * t * (3 - 2 * t)

    weight = fade((11.0 - abs(u)) / 6.0) * fade((v + 10) / 5) * fade((12.8 - v) / 5.5)
    y = 24.714 - 0.025 * v + 0.145 * fade(-v / 4) + 0.007 * u
    xyz[:, :, 1] += weight * (y - xyz[:, :, 1])


def rounded(roads, center, radius):
    # A local morphological closing on the asphalt gives the street mouth
    # a turning radius. Keep unmodified source outlines outside the corner.
    area = s.Point(center).buffer(radius)
    local = roads.asphalt.intersection(area.buffer(8))
    soft = local.buffer(1.76, quad_segs=6).buffer(-1.76, quad_segs=6)
    outer = soft.buffer(0.205, quad_segs=4, join_style="mitre")
    return (
        roads.asphalt.union(soft.intersection(area)),
        roads.pave.union(outer.intersection(area)),
    )


def refine(x, z, xyz, roads):
    view = copy(roads)
    regions = list(roads.regions)
    if x == 3968:
        pad = paving()
        regions[2] = roads.green.difference(pad.buffer(0.153, quad_segs=3))
    elif x == 4096:
        regions[:2] = rounded(roads, (4119.7, -4363.2), 5.0)
    else:
        regions[:2] = rounded(roads, (3819.85, -4294.8), 6.48)
    view.regions = regions
    floor, tag = surface(xyz, s.box(x, z, x + 128, z + 128), view)
    if x == 3968:
        # Distinguish the pale granite surround from the sidewalk, with
        # shared edges rather than a potentially flickering second surface.
        inside = pad.buffer(-0.06, quad_segs=3) - pad.buffer(-0.205, quad_segs=3)
        border, pavement = cut(floor[tag == 2], inside)
        floor = np.concatenate([floor[tag != 2], pavement, border])
        tag = np.concatenate(
            [tag[tag != 2], np.full(len(pavement), 2), np.full(len(border), 3)]
        )
        grade(floor)
    q = pack(floor, tag)
    if x == 3968:
        q = open_stairs(q)
    return q


def repack(source, target, changes):
    """Copy all untouched blocks byte for byte, including the tree packets."""
    with Path(source).open("rb") as f:
        header = f.read(12)
        magic, base, n = struct.unpack("<4sII", header)
        assert (
            magic == b"IKH1" and base == 61904 and n == 1123 and set(changes) == TILES
        )
        entries = bytearray(f.read(n * 52))
        payload = bytearray()
        for j in range(n):
            key, old, size, layer, d, count, packed, *_b = struct.unpack_from(
                "<7I6f", entries, j * 52
            )
            raw = f.read(packed)
            tile = (1536 + (j // 6) * 128, -4864 + (j % 6) * 128)
            if tile in changes:
                assert key == base + j and not (old or size or d) and layer == 1
                info, raw = encode(1, 0, changes[tile])
                entries[j * 52 + 12 : (j + 1) * 52] = info
                print("Retile", key, tile, count, "->", len(changes[tile]))
            payload.extend(raw)
        assert not f.read(1)
    tmp = target.with_suffix(".tmp")
    tmp.write_bytes(header + entries + payload)
    tmp.replace(target)
