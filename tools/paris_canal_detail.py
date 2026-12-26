"""Append the ironwork and landing sills of passerelle Arletty, Paris 10e.

OSM ways 35548582 / 1016421660 identify the crossing by the Hôtel du Nord.
The measured axis is v=-102.40. Keep the existing canal.ikh axis (0.76 m
upstream), camber and flights. The added fittings are a local interpretation,
not a new survey of the metalwork or a second load-bearing deck.
"""

import argparse
import hashlib
import json
import re
from itertools import pairwise
from pathlib import Path

import numpy as np
from paris_canal import CELADON, DARK, STAIR, STEEL, Pound
from paris_cite_letters import inscription
from paris_halles import ROOT, Overlay, nearby
from paris_halles_mesh import CLOSE, FAR, MID, TRIM, WARM, Mesh, circle, sides
from paris_industrial import lathe

# Tie the joints to the exact supporting mesh, including the two original lamps.
SOURCE = "926e5052cba31f3e35662f7a729837a0c01aef13ac9848771155bd7de953884f"
AXIS, RADIUS = -103.16, 13.58
PATINA = (43, (78, 118, 110))
BRASS = (43, (187, 152, 86))
CHESTNUT = (0, (127, 80, 51))
ENAMEL = (0, (24, 57, 64))
CREAM = (0, (235, 222, 181))


def deck(x):
    return 15.07 - 3.13 * (x / RADIUS) ** 2


def boss(g, x, side, offset, y, radius):
    """Faceted rivet, facing away from the deck."""
    v = AXIS + side * offset
    for (a, b), (c, d) in sides(circle((x, y), radius, 6)):
        g.tri((a, v, b), (c, v, d), (x, v + side * radius * 0.62, y), BRASS, TRIM)


def nameplate(g, side):
    # The outer edge of the old girder is 1.295 m from the centreline.
    a, b = sorted(AXIS + side * d for d in (1.281, 1.37))
    g.box(-2.16, a, 2.16, b, 14.45, 15.006, ENAMEL, MID, bottom=True)
    v = AXIS + side * 1.378
    for y in (14.485, 14.971):
        g.beam((-2.125, v, y), (2.125, v, y), 0.024, BRASS, CLOSE)
    for x in (-2.016, 2.016):
        boss(g, x, side, 1.368, 14.73, 0.067)
    inscription(
        g,
        lambda x, d, h: (side * x, d, h),
        "ARLETTY",
        14.535,
        AXIS + side * 1.387,
        0.096,
        CREAM,
        CLOSE,
    )


def ironwork(g, side):
    """Open web under the original edge beam. No support in the water."""
    v = AXIS + side * 1.18
    xs = [RADIUS * (i / 16 - 1) for i in range(33)]

    def chord(x):
        return deck(x) - 0.663 - 0.311 * (x / RADIUS) ** 4

    for j, (a, b) in enumerate(pairwise(xs)):
        # Saddle on the old upper rail, rose at the intersection of its two diagonals.
        g.beam(
            (a, v, deck(a) + 1.052),
            (b, v, deck(b) + 1.052),
            0.119,
            CHESTNUT,
            CLOSE,
            0.038,
        )
        boss(g, (a + b) / 2, side, 1.196, (deck(a) + deck(b)) / 2 + 0.525, 0.068)
        g.beam((a, v, chord(a)), (b, v, chord(b)), 0.185, PATINA, FAR, 0.127)
        # Diagonals meet at every second vertical stiffener.
        high, low = (a, b) if j % 2 else (b, a)
        g.beam(
            (high, v, deck(high) - 0.335),
            (low, v, chord(low)),
            0.089,
            STEEL,
            MID,
            0.067,
        )
        if j % 2 == 0:
            g.beam((a, v, chord(a)), (a, v, deck(a) - 0.344), 0.108, CELADON, MID)
            g.beam(
                (a, v, chord(a) - 0.051),
                (a, v, chord(a) + 0.085),
                0.216,
                DARK,
                CLOSE,
                0.158,
            )
            boss(g, a, side, 1.284, chord(a) + 0.015, 0.043)
    nameplate(g, side)


def lantern(g, x):
    """Cage, reflector, roof and collar around an existing warm glass box."""
    y = deck(x)
    v = AXIS - 1.13
    for du in (-0.155, 0.155):
        for dv in (-0.157, 0.157):
            g.beam(
                (x + du, v + dv, y + 2.422),
                (x + du, v + dv, y + 2.965),
                0.029,
                DARK,
                CLOSE,
            )
    lathe(
        g,
        x,
        v,
        [(y + 2.26, 0.081), (y + 2.36, 0.131), (y + 2.438, 0.253), (y + 2.463, 0.253)],
        STEEL,
        MID,
        8,
    )
    lathe(
        g,
        x,
        v,
        [
            (y + 2.932, 0.271),
            (y + 2.973, 0.271),
            (y + 3.121, 0.078),
            (y + 3.177, 0.038),
        ],
        PATINA,
        MID,
        8,
        True,
    )
    lathe(
        g,
        x,
        v,
        [(y + 3.17, 0.036), (y + 3.231, 0.068), (y + 3.287, 0.01)],
        BRASS,
        CLOSE,
        8,
        True,
    )
    for h in (1.15, 2.185):
        g.post((x, v), 0.1, y + h, y + h + 0.052, BRASS, TRIM)


def stairs(g, bank, sign):
    # The old lowest tread ends at 17.425 m and Y=10.320. Both footpaths
    # are at 9.87..10.00 here. Add two stone sills at a matching pitch,
    # keying the vertical joints a few mm into the existing stair.
    for a, b, width, h in (
        (17.421, 17.74, 1.226, 10.168),
        (17.737, 18.055, 1.211, 10.026),
    ):
        x0, x1 = sorted((sign * a, sign * b))
        g.box(x0, AXIS - width, x1, AXIS + width, 9.775, h, WARM, FAR, STAIR)

    top = deck(RADIUS)
    for side in (-1, 1):
        v = AXIS + side * 1.17
        for i in (0, 2, 4, 6, 8, 10):
            d = 0.49 + i * 0.32
            x = sign * (RADIUS + d)
            y = bank + (top - bank) * (10.5 - i) / 11
            hand = top + 0.99 + (bank - top) * d / 3.89
            radius = 0.075 if i == 10 else 0.036
            g.post((x, v), radius, y - 0.034, hand, STEEL, MID, 6)
            g.post((x, v), radius + 0.024, y - 0.006, y + 0.105, PATINA, CLOSE, 6)
            if i == 10:
                lathe(
                    g,
                    x,
                    v,
                    [
                        (hand - 0.054, 0.094),
                        (hand + 0.066, 0.091),
                        (hand + 0.117, 0.041),
                        (hand + 0.193, 0.085),
                        (hand + 0.264, 0.017),
                    ],
                    BRASS,
                    CLOSE,
                    8,
                    True,
                )
        for h in (0.306, 0.618):
            g.beam(
                (sign * RADIUS, v, top + h),
                (sign * (RADIUS + 3.69), v, bank + h + (top - bank) * 0.20 / 3.89),
                0.041,
                CELADON,
                CLOSE,
            )
    lantern(g, sign * RADIUS * 0.77)


def arletty():
    site = json.loads(Path(__file__).with_name("paris_reperes.json").read_text())[
        "canal"
    ]
    pond = Pound(site)
    if site["frame"] != [5487, -1680, -0.469] or pond.c["deck_mid"][1] != deck(0):
        raise ValueError("Unexpected Canal Saint-Martin reference")
    g = Mesh(pond.world)
    for side in (-1, 1):
        ironwork(g, side)
        stairs(g, pond.bank(AXIS), side)
    # Do not let a decorative piece cross the footway or the low flight
    # above the lock. Only the two landing sills may cross the centreline.
    for faces in g.batches.values():
        u, v, y = np.asarray([t[0] for t in faces]).reshape(-1, 3).T
        if abs(u).max() > 18.06 or abs(v - AXIS).max() > 1.46 or y.max() > 16.51:
            raise ValueError("Detail outside the crossing")
        if np.any((abs(u) < 17.42) & (abs(v - AXIS) < 0.85)):
            raise ValueError("Footway obstructed")
        if np.any((abs(u) < 4.4) & (y < 13.9)):
            raise ValueError("Channel obstructed")
    return g


def clear_standards(root, patch):
    """Two generic quay lamps pierce the old deck. Keep the integrated pair.

    Only the original unclaimed furniture block is touched. Fingerprint its
    unpacked triangles and require each post, plinth, glass and roof in full.
    No terrain, overlay mesh or other light may be removed.
    """
    for index, layer, detail, size, _, mesh in nearby(
        root, (5429, -1779, 5452, -1767), include_relief=False
    ):
        if index != 48354:
            continue
        if (
            layer != 2
            or detail
            or hashlib.sha256(mesh.tobytes()).hexdigest()
            != "4a4bec3b97b2ab63747a20a9a4054d4b9dbd25e4d12188dc1c8603b5810b7637"
        ):
            raise ValueError("Unexpected Canal furniture")
        remove = np.zeros(len(mesh), dtype=bool)
        for x, z in ((5429.986, -1767.6362), (5450.5728, -1777.9707)):
            lamp = (np.abs(mesh["p"][:, :, ::2] - [x, z]) < 0.263).all(axis=(1, 2))
            ids = mesh["id"][lamp, 0]
            if (
                (ids == 7).sum() != 12
                or (ids == 8).sum() != 36
                or lamp.sum() != 48
                or (lamp & remove).any()
            ):
                raise ValueError("Incomplete quay lamp")
            remove |= lamp
        patch.replace(index, len(mesh), size, layer, detail, mesh[~remove])
        return
    raise ValueError("Original quay furniture not found")


def build(root, output, after=None):
    header = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([a-z]+\.ikh)"', header.split("districtFiles{")[1].split("};")[0]
    )
    if after is not None:
        previous = order[: order.index(after) + 1]
    elif "canaldetail.ikh" in order:
        previous = order[: order.index("canaldetail.ikh")]
    else:
        previous = order
    if "forum.ikh" not in previous or "canaldetail.ikh" in previous:
        raise ValueError("Unexpected Canal district order")
    if (
        "canal.ikh" not in previous
        or hashlib.sha256((root / "canal.ikh").read_bytes()).hexdigest() != SOURCE
    ):
        raise ValueError("Unexpected original crossing")
    patch = Overlay(root, after=previous)
    clear_standards(root, patch)
    patch.add(arletty())
    patch.save(output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--out", type=Path, default=ROOT / "canaldetail.ikh")
    cli.add_argument(
        "--after", help="Override the last preceding district for an isolated build"
    )
    opt = cli.parse_args()
    build(opt.source, opt.out, opt.after)
