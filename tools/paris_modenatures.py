"""Cook Paris facade elevations from shipped IKS3/IKF1 surveys. No network."""

import argparse
import struct
import zlib
from pathlib import Path

import numpy as np
from paris_architecture import (
    BRASS,
    EDGE,
    FINE,
    INDEX,
    RAILING,
    ROOT,
    STONE,
    STREET,
    VERTEX,
    Geometry,
    frame,
    pack,
    survey,
    unit,
)

CHALK = (8, (222, 215, 201))
SHADE = (8, (177, 162, 136))
FRAME = (0, (187, 184, 169))


def window_trim(g, x, lo, hi, half, detail):
    # Splayed frame, leaving the underlying photograph / glass shader visible.
    for sign in (-1, 1):
        p = x + sign * (half + 0.071)
        g.box((p, (hi + lo) / 2, 0.044), (0.143, hi - lo, 0.102), STONE, detail)
        g.box(
            (p + sign * 0.055, (hi + lo) / 2, 0.102),
            (0.041, hi - lo, 0.042),
            EDGE,
            FINE,
        )
    g.box((x, hi + 0.057, 0.053), (half * 2 + 0.32, 0.114, 0.125), STONE, detail)
    g.box((x, lo - 0.067, 0.107), (half * 2 + 0.44, 0.134, 0.24), EDGE, detail)


def balcony(g, left, right, y, depth):
    x = (left + right) * 0.5
    width = right - left
    g.profile(
        left,
        right,
        [
            (y - 0.22, 0.085),
            (y - 0.189, depth - 0.08),
            (y - 0.132, depth + 0.025),
            (y - 0.055, depth + 0.025),
            (y, depth),
            (y, -0.012),
        ],
        EDGE,
        STREET,
    )
    z = depth - 0.062
    for h, t in ((0.09, 0.043), (0.795, 0.033), (0.935, 0.068)):
        g.box((x, y + h, z), (width - 0.07, t, t + 0.018), RAILING, STREET)
        for end in (left + 0.04, right - 0.04):
            g.box((end, y + h, z * 0.5), (t + 0.014, t, z), RAILING, STREET)
    for end in (left + 0.04, right - 0.04):
        for d in np.linspace(0.035, z, 5):
            g.box((end, y + 0.468, d), (0.041, 0.936, 0.04), RAILING, STREET)
    panels = round(width / 1.49)
    step = (width - 0.08) / panels
    for j in range(panels):
        centre = left + 0.04 + (j + 0.5) * step
        if j:
            g.box(
                (centre - step * 0.5, y + 0.467, z),
                (0.057, 0.934, 0.067),
                RAILING,
                STREET,
            )
        # Rhombus flanked by pickets. Keep a single continuous handrail.
        for sign in (-1, 1):
            for m in (-1, 1):
                g.bar(
                    (centre + 0.245 * sign, y + 0.44, z),
                    (centre, y + 0.44 + m * 0.343, z),
                    0.037,
                    0.038,
                    RAILING,
                    FINE,
                )
            for u in (0.34, 0.50, 0.65):
                if u < step / 2 - 0.05:
                    g.box(
                        (centre + sign * u, y + 0.44, z),
                        (0.035, 0.68, 0.038),
                        RAILING,
                        FINE,
                    )
        # Tie the brass boss into the two horizontal rails through the diamond.
        # The iron sits behind both faces of the boss and inside the top rail.
        g.box((centre, y + 0.44, z), (0.026, 0.710, 0.024), RAILING, FINE)
        g.box((centre, y + 0.44, z), (0.082, 0.082, 0.054), BRASS, FINE)


def haussmann(g, w, h):
    pitch = w / 18
    g.profile(
        0.02,
        w - 0.02,
        [
            (6 * h - 0.50, 0.13),
            (6 * h - 0.39, 0.31),
            (6 * h - 0.24, 0.34),
            (6 * h - 0.18, 0.55),
            (6 * h - 0.05, 0.56),
            (6 * h, 0.46),
            (6 * h, -0.012),
        ],
        EDGE,
        STREET,
    )
    for floor in range(1, 6):
        base = floor * h
        mid = base + 0.5 * h
        half = 0.216 * pitch
        lo, hi = mid - 0.339 * h, mid + 0.339 * h
        if floor in (2, 5):
            balcony(g, 0.26, w - 0.26, base + 0.355, 0.86 if floor == 2 else 0.67)
        else:
            g.box((w / 2, base, 0.061), (w - 0.13, 0.146, 0.148), EDGE, STREET)
        for j in range(18):
            x = (j + 0.5) * pitch
            window_trim(g, x, lo, hi, half, STREET)
            g.box((x, mid, 0.031), (0.068, hi - lo, 0.075), FRAME, FINE)
            g.box((x, mid + h * 0.127, 0.046), (2 * half, 0.061, 0.092), FRAME, FINE)
            if floor in (2, 3, 4):
                g.profile(
                    x - half - 0.31,
                    x + half + 0.31,
                    [
                        (hi + 0.14, 0.129),
                        (hi + 0.211, 0.243),
                        (hi + 0.267, 0.292),
                        (hi + 0.337, 0.292),
                        (hi + 0.337, -0.012),
                    ],
                    CHALK,
                    STREET,
                )
                g.box((x, hi + 0.089, 0.127), (0.202, 0.28, 0.085), EDGE, FINE)
            if floor not in (2, 5):
                # Small guard in front of low sills, clear of the glass.
                for dy in (0.05, 0.58):
                    g.box(
                        (x, lo + dy, 0.213),
                        (2 * half + 0.15, 0.048, 0.057),
                        RAILING,
                        FINE,
                    )
                for dx in np.linspace(-half - 0.048, half + 0.048, 9):
                    g.box(
                        (x + dx, lo + 0.31, 0.213), (0.034, 0.557, 0.036), RAILING, FINE
                    )
            if j < 17:
                u = x + pitch * 0.5
                if floor == 1 or j in (0, 5, 7, 9, 11, 16):
                    g.box((u, mid, 0.036), (0.536, h - 0.152, 0.104), STONE, STREET)
                    g.box(
                        (u, base + h - 0.327, 0.108),
                        (0.638, 0.171, 0.218),
                        EDGE,
                        STREET,
                    )
                if floor in (1, 4):
                    g.box(
                        (u, base + h - 0.045, 0.254), (0.285, 0.48, 0.56), SHADE, STREET
                    )
                    g.box(
                        (u, base + h + 0.047, 0.336), (0.34, 0.168, 0.707), EDGE, STREET
                    )
            if floor == 5:
                for dx in (-0.99, 0, 0.99):
                    g.box(
                        (x + dx, 6 * h - 0.46, 0.18), (0.183, 0.224, 0.403), CHALK, FINE
                    )


# Inside edges of each opening in the rectified 500 x 390 Panoramax previews
# (left, right, head, sill). The photo already includes shutters; a second
# projecting pair exposes duplicates from oblique views, notably on layer 18.
OPENINGS = {
    18: (
        (
            (25, 85, 286, 373),
            (149, 215, 285, 373),
            (280, 345, 283, 373),
            (410, 471, 280, 372),
        ),
        (
            (25, 67, 133, 214),
            (158, 200, 131, 212),
            (292, 334, 129, 210),
            (428, 468, 126, 207),
        ),
    ),
    19: (
        (
            (24, 78, 284, 373),
            (154, 209, 284, 373),
            (285, 339, 282, 373),
            (415, 469, 281, 372),
        ),
        (
            (24, 65, 128, 214),
            (156, 200, 126, 211),
            (291, 333, 124, 209),
            (425, 468, 122, 207),
        ),
    ),
    20: (
        ((41, 110, 284, 373), (212, 282, 282, 373), (384, 453, 280, 372)),
        ((39, 96, 124, 210), (218, 276, 121, 206), (399, 454, 119, 204)),
    ),
    21: (
        (
            (24, 79, 284, 373),
            (156, 210, 282, 373),
            (285, 342, 282, 373),
            (419, 472, 279, 372),
        ),
        (
            (23, 71, 118, 207),
            (159, 207, 117, 207),
            (291, 337, 117, 207),
            (425, 473, 117, 207),
        ),
    ),
}


def rivoli(g, w, h, layer):
    for upper, row in enumerate(OPENINGS[layer]):
        for left, right, top, bottom in row:
            x = (left + right) * w / 1000
            half = (right - left) * w / 1000
            lo, hi = h * (1 - bottom / 390), h * (1 - top / 390)
            window_trim(g, x, lo, hi, half, FINE)
            if upper:
                for dy in (0.08, 0.68):
                    g.box(
                        (x, lo + dy, 0.205),
                        (2 * half + 0.086, 0.055, 0.058),
                        RAILING,
                        FINE,
                    )
                    for side in (-1, 1):
                        g.box(
                            (x + side * (half + 0.02), lo + dy, 0.13),
                            (0.044, 0.055, 0.15),
                            RAILING,
                            FINE,
                        )
                for dx in np.linspace(-half, half, 9):
                    g.box(
                        (x + dx, lo + 0.375, 0.205),
                        (0.037, 0.616, 0.039),
                        RAILING,
                        FINE,
                    )


# IKS3 wall anchors in local metres. Endpoints are ordered along increasing U.
# Columns: first lower corner x,z, last lower corner x,z, pattern, bays, floors,
# first level with relief, palette. Ground-floor fronts and existing level-two
# and attic balcony slabs and iron masks are left untouched.
QUARTER = (
    # Rue Montorgueil. Keep the market signs clear on the first floor.
    (4147.9, -730.705, 4150.7, -744.205, 18, 5, 5, 2, "plaster"),
    (4173.1, -795.305, 4170.3, -783.505, 1, 4, 7, 2, "stone"),
    # Two neighbouring houses on rue Montmartre, with staggered storeys.
    (4060.9, -816.205, 4058.0, -824.405, 1, 3, 5, 1, "ochre"),
    (4058.0, -824.405, 4054.7, -833.905, 1, 3, 6, 1, "stone"),
    # Rue Rambuteau, Canopée then Quincampoix.
    (4154.1, -634.905, 4164.584, -631.146, 1, 3, 6, 1, "ochre"),
    (4164.584, -631.146, 4174.182, -627.706, 1, 3, 6, 1, "cream"),
    (4174.182, -627.706, 4186.613, -623.249, 1, 4, 6, 1, "ochre"),
    (4451.0, -534.505, 4474.8, -526.105, 17, 8, 6, 1, "cream"),
)

# Dressed stone, drip moulding and painted wood.
FINISH = {
    "stone": ((212, 199, 175), (235, 222, 198), (94, 103, 99)),
    "plaster": ((234, 224, 206), (202, 189, 161), (76, 99, 99)),
    "ochre": ((210, 181, 145), (230, 205, 169), (76, 89, 87)),
    "cream": ((221, 213, 192), (240, 231, 210), (165, 165, 154)),
}


def quarter_wall(pair, spec):
    t, other = pair
    ax, az, bx, bz, pattern, bays, floors, first, finish = spec
    a, b, c = t["p"].astype(float)
    uv = t["uv"].astype(float)
    width = np.linalg.norm(b - a)
    if not (
        np.allclose([a[0], a[2], b[0], b[2]], [ax, az, bx, bz], atol=0.002, rtol=0.0)
        and np.array_equal(t["id"], [15] * 3)
        and (t["tag"] == pattern).all()
        and a[1] == b[1]
        and np.array_equal(b[[0, 2]], c[[0, 2]])
        and np.array_equal(uv, [[0, uv[0, 1]], [bays, uv[0, 1]], [bays, floors]])
        and uv[0, 1] <= first
    ):
        raise ValueError(f"Unregistered elevation {spec}")
    h = (c[1] - a[1]) / (floors - uv[0, 1])
    y0 = c[1] - h * floors
    pitch = width / bays
    n = unit(np.cross(b - a, c - a))
    if not (
        2.55 < h < 4.2 and 2.7 < pitch < 3.8 and (t["n"] == np.rint(n * 127)).all()
    ):
        raise ValueError(f"Check bay spacing or wall normals {spec}")
    # Reproduce parisWall's per-wall width from the packed tint and normal.
    tag = np.floor(t["rgb"][0, :2].astype(float) * (127.0 / 255.0))
    tag += np.floor(unit(t["n"][0].astype(float))[[0, 2]] * 4.0 + 0.001)
    noise = (52.982 * ((tag @ [0.06711, 0.005837]) % 1.0)) % 1.0
    half = pitch * (0.197 if finish == "plaster" else 0.204 + 0.028 * noise)
    rise = h * (0.308 if finish == "plaster" else 0.339)
    g = Geometry([a[0], y0, a[2]], frame(n))
    colour, drip, paint = FINISH[finish]
    stone, lip, wood = (8, colour), (8, drip), (0, paint)
    # Leave room for the lower end of Rambuteau's sloping eaves.
    drop = round(float(c[1] - other["p"][2, 1]), 3)
    if not 0 <= drop <= 0.36:
        raise ValueError(f"Check slope of roof at {spec}")
    # Rows of stone, all embedded in the wall and below the roof plane.
    if drop:
        # Tilt both courses together to follow the actual party walls. Keep
        # the bottom edge above the top-floor lintel at the lower end.
        for y, z, length, hgt, depth, material in (
            (0.076, 0.088, width - 0.12, 0.060, 0.22, stone),
            (0.031, 0.141, width - 0.07, 0.054, 0.32, lip),
        ):
            g.box((width / 2, h * floors - y, z), (length, hgt, depth), material)
            faces, _ = g.batches[STREET][-1]
            faces[:, :, 1] -= drop * (1 - faces[:, :, 0] / width)
    else:
        g.box(
            (width / 2, h * floors - 0.181, 0.088), (width - 0.12, 0.179, 0.22), stone
        )
        g.box((width / 2, h * floors - 0.052, 0.141), (width - 0.07, 0.096, 0.32), lip)
    balconies = finish != "plaster" and uv[0, 1] < 0
    for level in range(first, floors):
        mid = h * (level + 0.5)
        lo, hi = mid - rise, mid + rise
        balcony_row = balconies and level in (2, floors - 1)
        if level == 2 and not balconies:
            g.box((width / 2, level * h, 0.065), (width - 0.11, 0.16, 0.166), lip)
        for j in range(bays):
            x = pitch * (j + 0.5)
            # Width follows the UV frame. Stay clear of the neighbouring
            # shutter area, which belongs to the underlying surface shader.
            for sign in (-1, 1):
                g.box(
                    (x + sign * (half + 0.069), mid, 0.029),
                    (0.126, 2 * rise, 0.079),
                    stone,
                )
            g.box((x, hi + 0.069, 0.051), (2 * half + 0.304, 0.148, 0.131), stone)
            g.box((x, lo - 0.052, 0.079), (2 * half + 0.344, 0.115, 0.193), lip)
            g.box((x, mid, 0.026), (0.058, 2 * rise, 0.076), wood, FINE)
            g.box(
                (x, mid + h * 0.127, 0.034),
                (2 * half + 0.033, 0.048, 0.091),
                wood,
                FINE,
            )
            if finish != "plaster" and level in (2, 3):
                g.box((x, hi + 0.153, 0.093), (2 * half + 0.398, 0.067, 0.224), lip)
                if finish != "cream" or j in (0, bays - 1):
                    g.box((x, hi + 0.108, 0.097), (0.186, 0.19, 0.23), stone, FINE)
            if balcony_row and j:
                # The original slabs project .81 m and .59 m. A console
                # and capital sit under the slab, between the windows below.
                u, y = j * pitch, level * h
                depth = 0.56 if level == 2 else 0.41
                g.box((u, y - 0.356, 0.098), (0.235, 0.412, 0.238), stone)
                g.box((u, y - 0.224, depth / 2 - 0.022), (0.28, 0.143, depth), lip)
            if not drop and level == floors - 1 and finish in ("stone", "ochre"):
                for dx in (-pitch / 3, 0, pitch / 3):
                    g.box(
                        (x + dx, floors * h - 0.288, 0.104),
                        (0.14, 0.152, 0.249),
                        stone,
                        FINE,
                    )
    result = {}
    g.emit(result)
    return result


def append_quarter(pilot, anchors):
    # Preserve the first 34 directory entries and all their payloads. Keep each
    # new level of detail on one page per wall, so a sash never loses one side.
    old_count = struct.unpack_from("<I", pilot, 4)[0]
    split = 8 + old_count * INDEX.size
    entries, data = [pilot[8:split]], [pilot[split:]]
    for spec in QUARTER:
        groups = quarter_wall(anchors[spec], spec)
        for reach in (STREET, FINE):
            (mesh,) = groups[reach]
            if not 0 < len(mesh) <= 6500:
                raise ValueError("Quarter page budget exceeded")
            lo, hi = mesh["p"].min((0, 1)), mesh["p"].max((0, 1))
            payload = zlib.compress(mesh.tobytes(), 6)
            entries.append(INDEX.pack(reach, len(mesh), len(payload), *lo, *hi))
            data.append(payload)
    return struct.pack("<4sI", b"IKA1", old_count + len(entries) - 1) + b"".join(
        entries + data
    )


def corrected_roof():
    # The roof pass raises the western Montorgueil frontage by 3.31 m.
    # Retrieve its actual vertex heights and UVs from the replacement block.
    with (ROOT / "toits.ikh").open("rb") as f:
        magic, _, count = struct.unpack("<4sII", f.read(12))
        if magic != b"IKH1" or not 1 <= count <= 2048:
            raise ValueError("Invalid Paris roof survey")
        headers = [struct.unpack("<7I6f", f.read(52)) for _ in range(count)]
        for index, _, _, layer, _, n, size, *_ in headers:
            if index == 15420 and layer == 257:
                return np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(
                    n, 3
                )
            f.seek(size, 1)
    raise ValueError("Missing Montorgueil roof correction")


def cook():
    archive = {}
    walls = []
    anchors = {}

    def register(mesh, specs):
        pos = mesh["p"]
        for spec in specs:
            x, z, end_x, end_z, *_ = spec
            selected = (
                (mesh["id"][:, 0] == 15)
                & (abs(pos[:, 0, 0] - x) < 0.002)
                & (abs(pos[:, 0, 2] - z) < 0.002)
                & (abs(pos[:, 1, 0] - end_x) < 0.002)
                & (abs(pos[:, 1, 2] - end_z) < 0.002)
            )
            if not selected.any():
                continue
            if spec in anchors or selected.sum() != 2:
                raise ValueError(f"Ambiguous elevation {spec}")
            pair = mesh[selected]
            a, b = pair["p"]
            if not (
                a[0, 1] == a[1, 1]
                and np.array_equal(a[[0, 2]], b[:2])
                and np.array_equal(a[0, [0, 2]], b[2, [0, 2]])
            ):
                raise ValueError(f"Discontinuous wall at {spec}")
            anchors[spec] = pair

    register(corrected_roof(), QUARTER[:1])
    for mesh in survey(ROOT):
        pos = mesh["p"]
        keep = (
            (mesh["id"][:, 0] == 26) & np.isin(mesh["tag"][:, 0], list(OPENINGS))
        ) | (
            (mesh["id"][:, 0] == 15)
            & (abs(pos[:, 0, 0] - 3327.2) < 0.002)
            & (abs(pos[:, 1, 0] - 3266.4) < 0.002)
            & (mesh["tag"][:, 0] == 22)
        )
        walls.extend(mesh[keep])
        register(mesh, QUARTER[1:])
    if len(walls) != 10:
        raise ValueError("Check IKS3 wall anchors before rebuilding")
    used = set()
    for t in walls:
        a, b, c = t["p"].astype(float)
        if b[1] != a[1]:
            continue
        layer = int(t["tag"][0])
        if layer in used:
            raise ValueError("Duplicate wall anchor")
        used.add(layer)
        w = np.linalg.norm(b - a)
        n = unit(np.cross(b - a, c - a))
        if t["id"][0] == 15:
            if t["uv"][1, 0] != 18 or t["uv"][2, 1] != 6 or abs(w - 62.238) > 0.02:
                raise ValueError("Check Haussmann bays and floor count")
            h = (c[1] - a[1]) / (float(t["uv"][2, 1]) - float(t["uv"][0, 1]))
            g = Geometry([a[0], c[1] - 6 * h, a[2]], frame(n))
            haussmann(g, w, h)
        else:
            g = Geometry(a, frame(n))
            if not np.array_equal(t["uv"], [[0, 1], [1, 1], [1, 0]]):
                raise ValueError("Check Rivoli projection registration")
            rivoli(g, w, c[1] - a[1], layer)
        g.emit(archive)
    if used != set(OPENINGS) | {22}:
        raise ValueError("Missing pilot wall")
    if set(anchors) != set(QUARTER):
        raise ValueError("Missing IKS3 street facade")
    return append_quarter(pack(archive), anchors)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    p = parser.parse_args().out
    if p.is_symlink():
        raise ValueError("No symlink output")
    buf = cook()
    p.write_bytes(buf)
    print(p, len(buf))
