"""Two ground-floor wings and the covered lower gallery of Les Halles.

The fixed patio, stairs, landings, bridge and Canopée supports stay untouched.
The lower fittings retain their original modelling frame, translated to the
back of the new gallery. Local points are (u, v, elevation).
"""

import argparse
import re
from pathlib import Path

import numpy as np
from paris_cite_letters import GLYPHS, inscription
from paris_forum_detail import BRASS, INK, SHOPS, WIRE
from paris_forum_plan import (
    INCLUDE,
    RECESS,
    cut_glazing,
    door_table,
    fittings,
    patio_gallery,
)
from paris_forum_terrasse import terrasses
from paris_halles import ROOT, Overlay, world
from paris_halles_mesh import CLOSE, FAR, MID, TRIM, UNIT, WOOD, Mesh
from paris_mandela import PATIO, PATIO_FLOOR

WEST, EAST = 55.0, 58.55
START, END = PATIO[6][1], PATIO[7][1]
BAY = (END - START) / len(SHOPS)
LIGHT = (14, (199, 179, 128))
LETTER = (14, (194, 185, 158))
OAK = (0, (169, 127, 83))
PLASTER = (0, (208, 199, 179))


class Rack(Mesh):
    """The same display joins the street face and turns into the aisle.

    The basis is a pure rotation, including on the left side, so that a
    book cover or a laptop is never mirrored. Share the district batches.
    """

    def __init__(self, g, u, v, facing):
        self.target = g
        self.u, self.v = u, v
        self.du, self.dv = facing

    def tri(self, a, b, c, mat, reach=FAR, uv=UNIT):
        def place(p):
            x, z, y = p
            return (
                self.u + self.du * x - self.dv * z,
                self.v + self.dv * x + self.du * z,
                y + self.base,
            )

        self.target.tri(place(a), place(b), place(c), mat, reach, uv)

    def stock(self, paint, contrast, article, k, lateral):
        self.base = PATIO_FLOOR
        w = 0.84 if lateral else 0.532
        # The back and plinth carry all the way to the permanent level. Keep
        # three solid shelves above them and a lit underside below the crown.
        self.box(0.267, -w, 0.339, w, 0, 2.77, PLASTER, FAR)
        self.box(-0.268, -w, 0.27, w, 0, 0.39, paint, FAR, cap=OAK)
        for side in (-1, 1):
            z = side * (w - 0.028)
            self.box(-0.275, z - 0.028, 0.268, z + 0.028, 0.38, 2.79, paint, FAR)
            self.wall(
                (-0.281, z - 0.016), (-0.281, z + 0.016), 0.46, 2.74, contrast, CLOSE
            )
        for h in (1.16, 1.93, 2.70):
            self.box(
                -0.271, -w + 0.055, 0.27, w - 0.055, h - 0.052, h, OAK, FAR, bottom=True
            )
            self.wall(
                (-0.277, -w + 0.062),
                (-0.277, w - 0.062),
                h - 0.042,
                h - 0.008,
                BRASS,
                TRIM,
            )
            self.quad(
                (-0.21, -w + 0.09, h - 0.057),
                (-0.21, w - 0.09, h - 0.057),
                (-0.177, w - 0.09, h - 0.057),
                (-0.177, -w + 0.09, h - 0.057),
                LIGHT,
                CLOSE,
            )
        for j, h in enumerate((0.39, 1.16, 1.93)):
            self.base = PATIO_FLOOR + h + 0.001
            article(self, k + j)


def till(g, v, paint, contrast):
    # Centre ±1.05 stays empty up to u=57.60, including the drone radius.
    g.box(58.0, v - 1.228, 58.46, v + 1.228, PATIO_FLOOR, 2.05, paint, FAR)
    g.box(57.97, v - 1.26, 58.46, v + 1.26, 2.044, 2.12, OAK, FAR, bottom=True)
    for i in range(-6, 7):
        z = v + 0.178 * i
        g.wall((57.99, z - 0.025), (57.99, z + 0.025), 1.25, 1.96, contrast, TRIM)
    g.box(58.105, v + 0.513, 58.335, v + 0.837, 2.12, 2.16, INK, CLOSE)
    g.beam((58.215, v + 0.675, 2.156), (58.27, v + 0.675, 2.36), 0.04, WIRE, CLOSE)
    g.box(58.22, v + 0.475, 58.298, v + 0.875, 2.24, 2.508, INK, CLOSE, bottom=True)
    g.wall(
        (58.216, v + 0.503), (58.216, v + 0.847), 2.27, 2.48, (14, (61, 122, 134)), TRIM
    )
    g.box(58.048, v + 0.33, 58.199, v + 0.42, 2.12, 2.168, WIRE, TRIM)
    g.box(58.063, v + 0.34, 58.132, v + 0.41, 2.168, 2.172, LIGHT, TRIM)


def fascia(g, centre, title, paint, contrast, k):
    half = BAY * 0.5 - 0.108
    # The opaque lintel, shelves and shared walls all have true thickness.
    g.box(
        55.148,
        centre - half,
        55.614,
        centre + half,
        4.02,
        4.76,
        paint,
        FAR,
        bottom=True,
    )
    g.box(
        55.053,
        centre - half,
        55.62,
        centre + half,
        4.717,
        4.832,
        contrast,
        MID,
        bottom=True,
    )
    g.wall(
        (55.132, centre - half + 0.061),
        (55.132, centre + half - 0.061),
        4.082,
        4.105,
        contrast,
        CLOSE,
    )
    if set(title) - set(GLYPHS) - {" "}:
        raise ValueError(f"Unknown Forum lettering in {title}")
    scale = min(0.099, 3.98 / (len(title) * 5))
    inscription(
        g,
        lambda x, depth, h: (depth, centre + x, h),
        title,
        4.408 - 2 * scale,
        55.098,
        scale,
        LETTER,
        CLOSE,
    )
    for s in (-1, 1):
        # Identities use one of three mouldings around the luminous wordmark.
        v = centre + s * (half - 0.272)
        if k % 3 == 0:
            g.strips(
                [
                    (55.095, v + 0.135, 4.41),
                    (55.095, v, 4.573),
                    (55.095, v - 0.135, 4.41),
                    (55.095, v, 4.247),
                    (55.095, v + 0.135, 4.41),
                ],
                0.038,
                contrast,
                CLOSE,
            )
        elif k % 3 == 1:
            for j in (-1, 0, 1):
                g.beam(
                    (55.095, v - 0.05 + j * 0.093, 4.267),
                    (55.095, v + 0.05 + j * 0.093, 4.55),
                    0.042,
                    contrast,
                    CLOSE,
                )
        else:
            for j in (-1, 0, 1):
                g.beam(
                    (55.095, v - 0.127, 4.41 + j * 0.095),
                    (55.095, v + 0.127, 4.41 + j * 0.095),
                    0.037,
                    contrast,
                    CLOSE,
                )
        # Recessed reveal, light strip, colour return and brass threshold trims
        # all stop outside the central flight lane.
        v = centre + s * 1.352
        g.box(55.184, v - 0.042, 55.955, v + 0.042, PATIO_FLOOR, 4.027, paint, FAR)
        g.wall((55.175, v - 0.018), (55.175, v + 0.018), 1.20, 3.947, LIGHT, CLOSE)
        z = centre + s * 1.952
        g.box(55.26, z - 0.552, 55.937, z + 0.552, 3.90, 4.023, paint, MID, bottom=True)
        for j in range(3 + k % 4):
            w = 1.072 / (3 + k % 4)
            x = z - 0.536 + (j + 0.5) * w
            g.wall(
                (55.25, x - w * 0.26),
                (55.25, x + w * 0.26),
                3.905,
                4.006,
                contrast,
                CLOSE,
            )


def interior(g, v, k, shop):
    name, paint, contrast, article = shop
    fascia(g, v, name, paint, contrast, k)
    till(g, v, paint, contrast)
    # Back wall stripes and second, smaller inscription remain visible
    # through the door, between the shelves and above the customer.
    g.wall((58.461, v - 1.613), (58.461, v + 1.613), 2.016, 4.633, paint, MID)
    for s in (-1, 1):
        for j in range(3):
            z = v + s * (1.306 + 0.103 * j)
            g.wall(
                (58.453, z - 0.025), (58.453, z + 0.025), 2.157, 4.524, contrast, CLOSE
            )
        z = v + s * 0.933
        g.box(55.86, z - 0.044, 57.767, z + 0.044, 4.522, 4.634, WIRE, MID, bottom=True)
        g.box(
            55.91, z - 0.032, 57.717, z + 0.032, 4.51, 4.524, LIGHT, CLOSE, bottom=True
        )
        seed = 6 * k + (3 if s > 0 else 0)
        Rack(g, 55.598, v + s * 1.953, (1, 0)).stock(
            paint, contrast, article, seed, False
        )
        Rack(g, 56.82, v + s * 2.166, (0, s)).stock(
            paint, contrast, article, seed + 7, True
        )
    inscription(
        g, lambda x, d, h: (d, v + x, h), name, 3.263, 58.425, 0.042, contrast, TRIM
    )


def shops():
    if (
        PATIO[6:8] != [(59.0, -12.7), (59.0, 24.7)]
        or PATIO_FLOOR != 1.12
        or len(SHOPS) != 7
    ):
        raise ValueError(
            "Check the eastern Canopée glazing and the shared pier spacing"
        )
    g = Mesh(lambda p: world(p, "halles"))
    # One roof under the bridge and one partition per boundary. The original
    # gallery lighting at Y=4.89 and structural piers at u=58.73 remain clear.
    g.box(55.391, START, 58.524, END, 4.625, 4.754, OAK, FAR, bottom=True)
    g.box(58.476, START, 58.524, END, PATIO_FLOOR, 4.638, PLASTER, FAR)
    for j in range(len(SHOPS) + 1):
        v = START + j * BAY
        g.box(55.226, v - 0.101, 58.486, v + 0.101, PATIO_FLOOR, 4.638, WOOD, FAR)
        g.box(55.125, v - 0.103, 55.241, v + 0.103, PATIO_FLOOR, 4.806, INK, FAR)
        g.wall((55.114, v - 0.043), (55.114, v + 0.043), 1.273, 4.688, BRASS, CLOSE)
    for k, shop in enumerate(SHOPS):
        interior(g, START + (k + 0.5) * BAY, k, shop)
    for faces in g.batches.values():
        u, v, y = np.asarray([t[0] for t in faces]).reshape(-1, 3).T
        if (
            u.min() < WEST
            or u.max() > EAST
            or y.min() < PATIO_FLOOR - 1e-6
            or y.max() >= 4.90
        ):
            raise ValueError("Forum details overrun the patio")
        delta = np.abs((v - START) % BAY - BAY * 0.5)
        if np.any((u < 57.81) & (delta < 1.26) & (y < 4.02)):
            raise ValueError("Fitting protrudes into an entrance")
    for reach, faces in g.batches.items():
        g.batches[reach] = [
            ([(u + RECESS, v, y) for u, v, y in pts], *details)
            for pts, *details in faces
        ]
    return g


def build(root, output, doors_out=None):
    header = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([a-z]+\.ikh)"', header.split("districtFiles{")[1].split("};")[0]
    )
    previous = order[: order.index("forum.ikh")]
    if previous[-1] != "charlemagne.ikh":
        raise ValueError("Unexpected Forum district order")
    patch = Overlay(root, after=previous)
    if doors_out is None and INCLUDE.read_text() != door_table():
        raise ValueError("Regenerate forum_doors.inc alongside the mesh with --doors")
    cut_glazing(patch)
    lower = shops()
    patio_gallery(lower)
    patch.add(lower)
    upper = Mesh(world)
    fittings(upper)
    terrasses(upper)
    patch.add(upper)
    if doors_out is not None:
        doors_out.write_text(door_table())
    patch.save(output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--out", type=Path, default=ROOT / "forum.ikh")
    cli.add_argument(
        "--doors", type=Path, help="Also generate door positions for the walkers"
    )
    opt = cli.parse_args()
    build(opt.source, opt.out, opt.doors)
