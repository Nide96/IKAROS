"""Read the effective IKH overlay stack, including partial cuts and replantings."""

import re
import struct
import zlib

import numpy as np
from paris_architecture import ROOT, VERTEX
from paris_halles import Overlay, nearby

WEST, EAST = 6144, 8704
ZONES = ((-2304, -1024), (1792, 2304))
BANDS = tuple(
    (x, z) for a, b in ZONES for z in range(a, b, 128) for x in range(WEST, EAST, 128)
)


def active():
    txt = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        txt[
            txt.index("districtFiles") : txt.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    names = names[: names.index("galeriefpv.ikh") + 1]
    patch = Overlay(ROOT)
    active = {}
    for name in names:
        source = ROOT / name
        with source.open("rb") as f:
            magic, expected, n = struct.unpack("<4sII", f.read(12))
            assert magic == b"IKH1" and expected == patch.base and 1 <= n <= 2048
            offset = 12 + n * 52
            for index, a, b, k, detail, count, size, *bounds in struct.iter_unpack(
                "<7I6f", f.read(n * 52)
            ):
                assert index <= patch.base
                if index == patch.base:
                    assert a == b == 0
                    patch.base += 1
                elif index in active:
                    assert (a, b) == active[index][3:5]
                active[index] = (source, offset, k & 255, count, size, bounds)
                offset += size
            assert offset == source.stat().st_size
    patch.next = patch.base
    return patch, active


def adjacent(active):
    def nearby_edge(b):
        x, _, z, u, _, w = b
        return (
            u >= WEST - 20
            and x <= EAST + 20
            and any(w >= a - 30 and z <= e + 30 for a, e in ZONES)
        )

    for idx, k, det, size, b, q in nearby(
        ROOT, (WEST - 20, -2310, WEST + 512, 2310), include_relief=False
    ):
        if idx not in active and nearby_edge(b):
            yield idx, k, b, q, "metro"
    for idx, (source, offset, k, n, size, b) in active.items():
        if not nearby_edge(b):
            continue
        with source.open("rb") as f:
            f.seek(offset)
            data = zlib.decompress(f.read(size))
        q = (
            np.frombuffer(data, "<f4").reshape(n, 9)
            if k == 3
            else np.frombuffer(data, VERTEX).reshape(n, 3)
        )
        yield idx, k, b, q, source.name
