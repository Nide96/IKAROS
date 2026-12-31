"""Street joinery for two sparse blocks of the Clignancourt overlay.

The rounded cadastral endpoints only identify the walls. Derive every sill,
bay, local normal and pavement level from the packed mesh used in flight.
Run on the unmodified northern archive after the parvis refit.
"""

import argparse
import hashlib
import struct
import zlib
from collections import defaultdict
from itertools import pairwise
from pathlib import Path
from unittest.mock import patch

import numpy as np
from paris_architecture import VERTEX
from paris_cafes import garden
from paris_est68.trees import GroundQuery
from paris_halles import encode
from paris_halles_mesh import CLOSE, TRIM, Mesh
from paris_nord18.rues import shops, street_furniture

BASE_SHA256 = "4a3d033af1329b0df21829dbbdcc1fb841145cb806cf18b2ff002e10cd69a1cd"

# Start/end, first bay, bay count, trade, legend, joinery, cloth, projection.
# Bay zero is always the residential entrance. No claims about real tenants.
# Empty entries leave the ground floor for the existing building or cafe.
WALLS = {
    # Mont-Cenis. Keep the existing Zinc and the entrances on either side.
    (4140, -4181, 4128, -4186): None,
    (4128, -4186, 4124, -4177): None,
    (4113, -4181, 4117, -4193): (
        2,
        3,
        "bakery",
        "AU LEVAIN",
        (86, 54, 41),
        (198, 139, 66),
        1.28,
    ),
    (4124, -4177, 4121, -4168): (1, 2, "books", "LIBRAIRIE", (39, 78, 89), None, 0),
    (4108, -4169, 4113, -4181): (1, 2, "wine", "CAVISTE", (107, 46, 52), None, 0),
    (4121, -4168, 4118, -4159): None,
    (4104, -4155, 4108, -4169): None,
    (4118, -4159, 4111, -4140): (
        2,
        3,
        "florist",
        "FLEURS",
        (47, 81, 64),
        (82, 124, 81),
        0.94,
    ),
    (4100, -4144, 4104, -4155): (1, 2, "tailor", "RETOUCHES", (65, 80, 107), None, 0),
    # Damrémont. Keep the market in the southern half of the nine-bay wall.
    (3483, -4181, 3473, -4185): None,
    (3477, -4160, 3483, -4179): (
        4,
        3,
        "cafe",
        "CAFÉ CRÈME",
        (47, 65, 59),
        (153, 49, 42),
        1.36,
    ),
    (3505, -4178, 3499, -4165): (
        1,
        3,
        "greengrocer",
        "PRIMEURS",
        (45, 80, 63),
        (65, 114, 84),
        1.14,
    ),
    (3499, -4165, 3488, -4142): (1, 2, "pastry", "PÂTISSERIE", (117, 59, 52), None, 0),
}

# Add one enamel plaque on each street, on the narrow pier beside the door.
PLAQUES = {
    (4128, -4186): "Rue du Mont-Cenis",
    (3505, -4178): "Rue Damrémont",
}

SHADES = ((95, 116, 113), (184, 176, 154), (108, 121, 133), (147, 154, 133))


def windows(g, bays, pitch, step, seed):
    """Folded shutters, fabric blinds and window boxes above street level."""
    color = SHADES[seed % len(SHADES)]
    for floor in (1, 2, 3):
        sill, head = step * (floor + 0.15), step * (floor + 0.88)
        for i in range(bays):
            v = -(i + 0.5) * pitch
            # Keep neighboring pairs together. Avoid a random speckle pattern.
            group = (seed + 7 * floor + (i + seed % 2) // 2 * 3) % 11
            if group < 3:
                for side in (-1, 1):
                    at = v + side * pitch * 0.325
                    g.box(
                        -0.02,
                        at - 0.115,
                        0.102,
                        at + 0.115,
                        sill,
                        head,
                        (48, color),
                        95,
                    )
                    g.wall(
                        (0.115, at + 0.014),
                        (0.115, at - 0.014),
                        sill,
                        head,
                        shops.IRON,
                        52,
                    )
                    for h in (sill + 0.24, head - 0.24):
                        g.wall(
                            (0.116, at + 0.099),
                            (0.116, at - 0.099),
                            h,
                            h + 0.058,
                            shops.IRON,
                            52,
                        )
            elif group < 5:
                # A shallow sloping canvas under the lintel, with a deeper hem.
                r = 0.267 * pitch
                lip = head - (0.54 + 0.12 * ((seed + i) % 4))
                fabric = (0, (204, 182, 135) if seed % 2 else (147, 161, 151))
                g.quad(
                    (0, v - r, head),
                    (0, v + r, head),
                    (0.43, v + r, lip),
                    (0.43, v - r, lip),
                    fabric,
                    95,
                )
                g.wall((0.43, v + r), (0.43, v - r), lip - 0.109, lip, fabric, 95)
                for k in (v - r, v + r):
                    g.beam(
                        (0, k, lip - 0.38),
                        (0.43, k, lip - 0.035),
                        0.029,
                        shops.IRON,
                        52,
                    )
            elif group in (6, 9) and floor == 1:
                garden(
                    g, lambda x, h, d: (d, x, h), v, sill + 0.069, pitch * 0.43, 0.143
                )


def zinc(g, pitch, step, base, ground, origin, tangent, normal):
    """Continue the existing cafe on the return, leaving its corner door open."""
    wood = (48, (52, 70, 75))
    trim = (48, (71, 89, 92))
    brass = shops.GOLD
    u, v = -2 * pitch - 0.19, -5 * pitch + 0.22
    h = min(step * 1.074, 3.18)
    bottom = min(ground.height(*(origin - tangent * x + normal * 0.15)) for x in (u, v))
    foot = bottom - base - 0.16
    assert -0.75 < foot < 0 and h > 2.85
    g.box(-0.02, v, 0.111, u, foot, 0.58, wood, 164)
    g.box(-0.02, v, 0.148, u, h - 0.48, h, wood, 164, bottom=True)
    g.box(-0.02, v - 0.03, 0.218, u + 0.03, h, h + 0.085, trim, 95, bottom=True)
    g.wall((0.156, u), (0.156, v), h - 0.454, h - 0.437, brass, 95)
    shops._letters(
        g, "CAFÉ BRASSERIE", 0.165, (u + v) / 2, h - 0.245, 4.65, 0.061, 95, shops.LIT
    )
    frames = np.linspace(u, v, 4)
    for center in frames:
        g.box(-0.02, center - 0.085, 0.141, center + 0.085, foot, h - 0.48, trim, 164)
    # The centre bay looks into the zinc bar, flanked by different views
    # of the dining room. Keep shelves level. Crop the two ends of the room
    # and flip only the right foreground so flowers and menus do not repeat.
    # Bit 2 mirrors the foreground, the bottom two bits offset the back wall.
    views = ((2, 0.045, 0.805), (9, 0.020, 0.985), (5, 0.315, 0.996))
    for (left, right), (tag, u0, u1) in zip(pairwise(frames), views, strict=True):
        g.quad(
            (0.068, left, 0.55),
            (0.068, right, 0.55),
            (0.068, right, h - 0.46),
            (0.068, left, h - 0.46),
            (45, (60, 77, 82), tag),
            164,
            uv=((u0, 1), (u1, 1), (u1, 0), (u0, 0)),
        )
        g.wall((0.087, left), (0.087, right), h - 0.92, h - 0.86, trim, 95)
        for t in (0.25, 0.5, 0.75):
            k = left + (right - left) * t
            g.wall((0.079, k + 0.018), (0.079, k - 0.018), h - 0.90, h - 0.48, trim, 52)
        # Recessed panelling and a horizontal brass dado under the glazing.
        g.wall((0.124, left - 0.18), (0.124, right + 0.18), 0.13, 0.42, trim, 95)
        g.wall((0.134, left), (0.134, right), 0.492, 0.521, brass, 52)


def frontage(wall, site, ground):
    a, b, top = wall["p"].astype(float)
    uv = wall["uv"].astype(float)
    step = (top[1] - a[1]) / (uv[2, 1] - uv[0, 1])
    base = top[1] - uv[2, 1] * step
    origin = a[::2]
    delta = b[::2] - origin
    tangent = delta / np.linalg.norm(delta)
    normal = tangent[::-1] * [-1, 1]
    bays = round(uv[1, 0])
    pitch = np.linalg.norm(delta) / bays
    seed = round(a[0] * 100) + round(b[2] * 100)
    assert uv[0, 1] < 0 and uv[2, 1] >= 4 and 2.4 < pitch < 3.6
    g = Mesh(lambda p: p @ np.array([normal, -tangent]) + origin)
    address = tuple(np.rint(origin).astype(int))
    if address == (4140, -4181):
        zinc(g, pitch, step, base, ground, origin, tangent, normal)
    if address in PLAQUES:
        sign = Mesh(lambda p: p)
        street_furniture.plaque(sign, PLAQUES[address])
        for reach, faces in sign.batches.items():
            for xyz, *attrib in faces:
                local = (np.array(xyz) - [0, 0, 2.883]) * [1, 0.43, 0.43]
                g.batches[reach].append(
                    (local + [0, -0.084 * pitch, 0.922 * step], *attrib)
                )
    windows(g, bays, pitch, step, seed)
    if site:
        first, count, kind, title, wood, cloth, canopy = site
        assert first > 0 and first + count <= bays
        w = count * pitch - 0.57
        station = (first + count * 0.5) * pitch
        pos = origin + station * tangent
        heights = [
            ground.height(*(pos + tangent * x + 0.19 * normal))
            for x in np.linspace(-w / 2, w / 2, 9)
        ]
        rise = max(heights) - base
        foot = min(heights) - max(heights) - 0.13
        h = min(step * 1.102 - rise, 3.41)
        assert foot > -0.5 and h >= 2.85
        shop = Mesh(lambda p: p)
        with patch.dict(shops.SIGNATURE, {title: (title, wood, cloth)}):
            shops.facade(shop, w, h, foot, kind, title, seed, canopy)
        for reach, faces in shop.batches.items():
            for xyz, *attrib in faces:
                g.batches[reach].append((np.array(xyz) + [0, -station, rise], *attrib))
        print(title, pos.round(2), "width", round(w, 2), "height", round(h, 2))
    # Rotate before computing normals to account for float32 rounding on site.
    for _, reach, q in g.emit():
        q["p"][:, :, 1] += base
        yield {CLOSE: 95, TRIM: 52}.get(reach, reach), q


def repack(source, target):
    """Merge each addition with the closest existing batch of the same range."""
    if source.resolve() == target.resolve():
        raise ValueError("Keep the original northern archive as a separate input")
    raw = source.read_bytes()
    if hashlib.sha256(raw).hexdigest() != BASE_SHA256:
        raise ValueError("Expected the original 0.68.7 cloys.ikh before adding joinery")
    magic, base, n = struct.unpack_from("<4sII", raw)
    assert (magic, base, n) == (b"IKH1", 61904, 1123)
    header = bytearray(raw[: 12 + n * 52])
    entries = list(struct.iter_unpack("<7I6f", header[12:]))
    packets = []
    walls = {}
    ground = []
    slots = defaultdict(list)
    offset = len(header)
    for j, entry in enumerate(entries):
        _, _, _, layer, reach, count, size, x, _, z, X, _, Z = entry
        packets.append(raw[offset : offset + size])
        offset += size
        # Limit decompression to the two street sections.
        if not (
            z < -4139 and Z > -4194 and (x < 4141 and X > 4099 or x < 3506 and X > 3472)
        ):
            continue
        if layer == 2:
            slots[reach].append(j)
        if layer != 1:
            continue
        q = np.frombuffer(zlib.decompress(packets[j]), VERTEX).reshape(count, 3)
        if j < 216:  # Walkable tiles, in the order written by horizon.py.
            ground.append(q)
            continue
        exterior = (q["id"][:, 0] == 15) & (q["p"][:, 0, 1] == q["p"][:, 1, 1])
        for wall in q[exterior]:
            address = tuple(np.rint(wall["p"][:2, ::2]).astype(int).ravel())
            if address in WALLS:
                assert address not in walls
                walls[address] = wall
    assert offset == len(raw) and walls.keys() == WALLS.keys(), (
        WALLS.keys() - walls.keys()
    )
    terrain = GroundQuery(ground)
    additions = defaultdict(list)
    for address, site in WALLS.items():
        for reach, q in frontage(walls[address], site, terrain):
            p = q["p"][:, :, ::2]
            lo, hi = p.min(axis=(0, 1)), p.max(axis=(0, 1))

            def extension(j, lo=lo, hi=hi):
                x, _, z, X, _, Z = entries[j][7:]
                return np.maximum([x, z] - lo, hi - [X, Z]).max()

            slot = min(slots[reach], key=extension)
            assert extension(slot) < 8, (address, reach, slot, extension(slot))
            additions[slot].append(q)
    for j, meshes in sorted(additions.items()):
        _, _, _, layer, reach, count = entries[j][:6]
        old = np.frombuffer(zlib.decompress(packets[j]), VERTEX).reshape(count, 3)
        mesh = np.concatenate([old, *meshes])
        assert len(mesh) <= 7000
        # The plaque strokes are millimetres wide. After snapping to float32
        # every triangle must still face its recorded outward normal.
        extra = mesh[count:]
        a, b, c = extra["p"].astype(float).transpose(1, 0, 2)
        assert np.all(np.sum(np.cross(b - a, c - a) * extra["n"][:, 0], axis=1) > 0)
        info, packets[j] = encode(layer, reach, mesh)
        # Skip the archive header and the three index fields of this record.
        start = 12 + j * 52 + 12
        header[start : start + len(info)] = info
        print("Slot", base + j, reach, count, "->", len(mesh))
    tmp = target.with_suffix(".ikh.tmp")
    with tmp.open("wb") as out:
        out.write(header)
        out.writelines(packets)
    tmp.replace(target)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("target", type=Path)
    args = parser.parse_args()
    repack(args.source, args.target)
