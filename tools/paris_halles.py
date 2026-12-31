"""Rebuild the streaming geometry patch around Les Halles from IKS3 + IKA1.

Coordinates are local metres, Y up. Source geometry is never changed in place.
"""

import math
import struct
import zlib
from pathlib import Path

import numpy as np
import shapely as sh
from paris_architecture import INDEX, ROOT, VERTEX

AXES = {"halles": (4146.0, -545.5, 0.3418), "eustache": (4008.0, -704.0, 0.157)}


def frame(site):
    x, z, a = AXES[site]
    c, s = math.cos(a), math.sin(a)
    return np.array([x, z]), np.array([[c, s], [-s, c]])


def world(p, site="halles"):
    center, rot = frame(site)
    return np.asarray(p) @ rot + center


def local(p, site="halles"):
    center, rot = frame(site)
    return (np.asarray(p) - center) @ rot.T


def nearby(root, bounds=(3880, -760, 4310, -410), *, include_relief=True):
    """Yield IDs in Metro order. Roof-only builds need no relief archive."""
    west, north, east, south = bounds
    start = 0
    sources = (root / "metro.iks",)
    if include_relief:
        sources += (root / "relief.ikd",)
    for extra, source in enumerate(sources):
        f = source.open("rb")
        try:
            magic, count = struct.unpack("<4sI", f.read(8))
            if magic != (b"IKS3", b"IKA1")[extra]:
                raise ValueError(f"Unknown map {source}")
            if not extra:
                cars, atlas = struct.unpack("<2I", f.read(8))
                f.seek(atlas, 1)
                for _ in range(3):
                    f.seek(struct.unpack("<I", f.read(4))[0] * VERTEX.itemsize, 1)
                f.seek(cars * (36 + 288 * VERTEX.itemsize), 1)
            blocks = list(INDEX.iter_unpack(f.read(count * INDEX.size)))
            part = 0
            for i, (kind, n, size, x, y, z, xx, yy, zz) in enumerate(blocks):
                if not extra and f.tell() + size > 80 * 1024**2:
                    f.close()
                    part += 1
                    f = source.with_name(f"{source.name}.{part}").open("rb")
                if xx < west or x > east or zz < north or z > south:
                    f.seek(size, 1)
                    continue
                layer, detail = (2, kind) if extra else (kind, 0)
                data = zlib.decompress(f.read(size))
                mesh = (
                    np.frombuffer(data, "<f4").reshape(n, 9)
                    if layer == 3
                    else np.frombuffer(data, VERTEX).reshape(n, 3)
                )
                yield start + i, layer, detail, size, (x, y, z, xx, yy, zz), mesh
            start += count
        finally:
            f.close()


def retile(floors, tiles, patch, *additional, riverbanks=None):
    """Keep dry terrain complete on the native 128 m grid used by Shoreline.

    An opening filled in the building layer alone looks correct close up
    but leaves a potential water surface in the terrain and reflection pass.
    Clip each actual floor to the original tile, preserving slope and UVs.
    Verify the union AND total area after float32 packing. Overlaps must
    never compensate for a gap or give the renderer a false dry tile.
    """
    from paris_halles_mesh import pieces

    # Several disjoint openings can fall in the same sector. Weld each
    # floor in its own metric UV frame, then replace the sector only once.
    def surface_of(builder):
        builder.join_floors()
        ((_, _, faces),) = builder.emit()
        return faces

    surface = np.concatenate([surface_of(g) for g in (floors, *additional)])
    triangles = sh.polygons(surface["p"][:, :, ::2].astype(float))
    seam_heights = {}
    for index, n, size, bounds, old in tiles:
        x, _, z, xx, _, zz = bounds
        # A cropped river tile ends at its original shoreline rather than
        # on the regular grid. Only allow it with a complete source mesh,
        # whose wet faces and exact footprint are checked after packing.
        bank = riverbanks is not None and index in riverbanks
        if not (0 < xx - x <= 128. and 0 < zz - z <= 128.) or (
            not bank and (xx - x != 128.0 or zz - z != 128.0)
        ):
            raise ValueError(f"Incomplete source tile {index}")
        tile = sh.box(x, z, xx, zz)
        inside = sh.covers(tile, triangles)
        edge = np.flatnonzero(~inside & sh.intersects(tile, triangles))
        parts = []
        for j in edge:
            face = surface[j]
            basis = np.column_stack((face["p"][:, ::2], np.ones(3)))
            values = np.column_stack((face["p"][:, 1], face["uv"])).astype(float)
            for ring in pieces(tile.intersection(triangles[j])):
                coords = np.array(ring)
                interp = np.column_stack((coords, np.ones(3))) @ np.linalg.solve(basis, values)
                cut = face.copy()
                cut["p"][:, ::2] = coords
                cut["p"][:, 1] = interp[:, 0]
                cut["uv"] = interp[:, 1:]
                a, b, c = cut["p"].astype(float)
                up = np.cross(b - a, c - a)[1]
                if abs(up) > 1.0e-9:
                    parts.append(cut if up > 0 else cut[::-1])
        block = np.concatenate([old, surface[inside], np.array(parts, dtype=VERTEX).reshape(-1, 3)])
        # A round trip through a rotated local frame can leave a zero
        # coordinate a few picometres from the *exact* tile axis. Unlike
        # other 128 m edges, this survives float32 conversion at zero.
        for axis, interval in ((0, (x, xx)), (2, (z, zz))):
            if 0.0 in interval:
                coord = block["p"][:, :, axis]
                coord[abs(coord) < 1.0e-9] = 0.0
        # On slender triangles two cuts of a shared edge can round to
        # identical packed X/Z but different interpolated Y. Weld only
        # coincident tile-boundary positions, including adjoining tiles.
        for face in block["p"]:
            for point in face:
                a, y, b = point
                if a in (x, xx) or b in (z, zz):
                    shared = seam_heights.setdefault((a, b), y)
                    if abs(shared - y) > 0.001:
                        raise ValueError(f"Discontinuous terrain at {a}, {b}")
                    point[1] = shared
        faces = sh.polygons(block["p"][:, :, ::2].astype(float))
        # A precinct can share a tile with the Seine without touching
        # the bank. Verify the exact original footprint and the packed
        # waterline triangles instead of treating missing water as land.
        target = tile
        if bank:
            source = riverbanks[index]
            target = sh.union_all(sh.polygons(source["p"][:, :, ::2].astype(float)))
            def wet(mesh):
                return mesh[mesh["p"][:, :, 1].min(axis=1) <= 0.01]
            if not np.array_equal(wet(source), wet(block)):
                raise ValueError(f"Changed shoreline at {index}")
        error = sh.symmetric_difference(target, sh.union_all(faces)).area
        if (
            error > 1.0e-6
            or abs(sh.area(faces).sum() - target.area) > 1.0e-6
            or (not bank and block["p"][:, :, 1].min() <= 0.01)
        ):
            raise ValueError(f"Unverified terrain tile {index}, uncovered {error:.8f} m²")
        patch.replace(index, n, size, 0, 0, block)
    print(f"  {len(tiles)} terrain tiles verified, {len(riverbanks or {})} along the river")


def split(mesh, limit=3750):
    """Spatial median splits. Keep page/LOD and collision working sets local."""
    if len(mesh) <= limit:
        yield mesh
        return
    p = mesh["p"].mean(axis=1)
    axis = np.argmax(np.ptp(p, axis=0))
    indices = np.argsort(p[:, axis], kind="stable")
    for section in np.array_split(indices, 2):
        yield from split(mesh[section], limit)


def encode(layer, detail, mesh):
    if layer == 3:
        p = mesh[:, :3]
        low, high = p.min(axis=0) - [20, 2, 20], p.max(axis=0) + [20, 42, 20]
    else:
        p = mesh["p"].reshape(-1, 3)
        low, high = p.min(axis=0), p.max(axis=0)
        if not np.isfinite(p).all():
            raise ValueError("Invalid positions")
    packed = zlib.compress(mesh.tobytes(), level=9)
    return struct.pack("<4I6f", layer, detail, len(mesh), len(packed), *low, *high), packed


class Overlay:
    def __init__(self, source, after=None):
        self.base = 0
        self.records, self.empty = {}, []
        for name in ("metro.iks", "relief.ikd"):
            with (source / name).open("rb") as f:
                self.base += struct.unpack("<4sI", f.read(8))[1]
        # A new district appends after the previous ones. A dry 128 m tile
        # sometimes straddles two squares. For that one type of block only,
        # start from the preceding packed surface and identify it explicitly.
        self.claimed = set()
        self.ground = {}
        self.groves = {}
        self.structures = {}
        self.accessories = {}
        self.recut = set()
        names = () if after is None else (after,) if isinstance(after, (str, Path)) else after
        for name in names:
            path = source / name
            with path.open("rb") as f:
                magic, base, n = struct.unpack("<4sII", f.read(12))
                if magic != b"IKH1" or base != self.base or not 1 <= n <= 2048:
                    raise ValueError("Incompatible preceding overlay")
                offset = 12 + 52 * n
                prior_index = -1
                for _ in range(n):
                    idx, old, size, kind, detail, count, packed, *box = struct.unpack(
                        "<7I6f", f.read(52)
                    )
                    if idx <= prior_index or kind not in (0, 1, 2, 3, 256, 257, 258):
                        raise ValueError("Incompatible preceding block order or layer")
                    prior_index = idx
                    if path.name == "toits.ikh" and not (
                        (kind == 257 and detail == 0) or kind == 258
                    ):
                        raise ValueError("Roof pass must replace an existing building or accessory")
                    if kind == 256:
                        if idx not in self.ground or self.ground[idx][2:4] != (old, size):
                            raise ValueError("Incompatible preceding terrain")
                    elif kind == 257:
                        if idx not in self.structures or self.structures[idx][2:4] != (old, size):
                            raise ValueError("Incompatible preceding building")
                    elif kind == 258:
                        asnier = path.name == "asnier.ikh" and idx in (7409, 21218, 24804, 28389, 31974)
                        cafe = path.name == "galeries.ikh" and idx in (53115, 53242)
                        plaque = path.name == "boulevards.ikh" and idx in (52994, 53124)
                        arcade = path.name == "courroyale.ikh" and (49581 <= idx <= 49584 or 49590 <= idx <= 49593)
                        panos = path.name == "sentier.ikh" and idx in (53387, 53390)
                        parvis = (path.name == "parvis.ikh" and idx in self.accessories
                                  and self.accessories[idx][0].name == "halles.ikh"
                                  and (idx in (49244, 49245, 49247, 49248) or 49252 <= idx <= 49256))
                        arts = (path.name == "portlouvre.ikh" and idx == 50131 and idx in self.accessories
                                and self.accessories[idx][0].name == "arts.ikh")
                        perron = (path.name == "vero.ikh" and idx in (53616, 53626) and idx in self.accessories
                                  and self.accessories[idx][0].name == "courroyale.ikh")
                        if ((path.name not in ("toits.ikh", "maraissud.ikh") and not (asnier or cafe or plaque or arcade or panos or parvis or arts or perron))
                            or idx not in self.accessories
                            or self.accessories[idx][2:4] != (old, size)
                            or self.accessories[idx][-1] != detail):
                            raise ValueError("Incompatible preceding roof accessory")
                    elif idx == 40802 and path.name == "patrimoine.ikh" and kind == 3:
                        if self.groves.get(idx) != ("sacre.ikh", old, size):
                            raise ValueError("Incompatible preceding grove")
                    elif path.name == "lachaise.ikh" and kind == 3 and idx == 51315:
                        if self.groves.get(idx) != ("faubourg.ikh", old, size):
                            raise ValueError("Incompatible preceding chapel grove")
                    elif path.name == "aligre.ikh" and kind == 3 and idx in (
                        51106, 51107, 51127, 51128, 51146, 51147, 51167, 51168, 51184, 51185,
                        51205, 51206, 51226, 51227, 51247, 51248
                    ):
                        if self.groves.get(idx) != ("faubourg.ikh", old, size):
                            raise ValueError("Incompatible preceding promenade grove")
                    elif idx in self.claimed:
                        raise ValueError("Duplicate preceding block ID")
                    if idx > self.base:
                        raise ValueError("Invalid preceding block ID")
                    if kind == 3:
                        self.groves[idx] = path.name, count, packed
                    if kind in (0, 256):
                        self.ground[idx] = path, offset, count, packed, box
                    if kind in (1, 257):
                        self.structures[idx] = path, offset, count, packed, box
                    if kind in (2, 258):
                        self.accessories[idx] = path, offset, count, packed, box, detail
                    offset += packed
                    self.claimed.add(idx)
                    self.base += int(idx == self.base)
                if f.seek(0, 2) != offset:
                    raise ValueError("Invalid preceding payload size")
        self.next = self.base

    def building(self, index):
        """Return the last packed geometry, never the pre-cut city block."""
        path, offset, count, packed, _ = self.structures[index]
        with path.open("rb") as f:
            f.seek(offset)
            data = zlib.decompress(f.read(packed))
        return np.frombuffer(data, VERTEX).reshape(count, 3)

    def rebuild_structure(self, index, mesh):
        if index in self.records or not len(mesh):
            raise ValueError("Invalid replacement structure")
        _, _, count, packed, _ = self.structures[index]
        self.records[index] = (count, packed, *encode(257, 0, mesh))

    def terrain(self, index, size, bounds, mesh):
        if index not in self.ground:
            return size, bounds, mesh
        path, offset, count, packed, box = self.ground[index]
        if tuple(bounds[::3]) != tuple(box[::3]) or tuple(bounds[2::3]) != tuple(box[2::3]):
            raise ValueError("Mismatched ground extent")
        with path.open("rb") as f:
            f.seek(offset)
            data = zlib.decompress(f.read(packed))
        self.recut.add(index)
        return packed, box, np.frombuffer(data, VERTEX).reshape(count, 3)

    def replace(self, index, length, size, layer, detail, mesh):
        shared = index in self.recut and layer == 0 and self.ground[index][2:4] == (length, size)
        if (index in self.claimed and not shared) or index in self.records:
            raise ValueError(f"Overlapping overlay blocks at {index}")
        if shared:
            if not len(mesh):
                raise ValueError("A shared terrain tile cannot be removed")
            layer = 256
        if not len(mesh):
            self.empty.append((index, length, size))
        else:
            self.records[index] = (length, size, *encode(layer, detail, mesh))

    def add(self, builder, limit=3750):
        for layer, detail, mesh in builder.emit():
            print(f"  layer {layer}, radius {detail:3d} : {len(mesh):6d} triangles")
            for part in split(mesh, limit):
                if self.empty:
                    index, n, size = self.empty.pop()
                else:
                    index, n, size = self.next, 0, 0
                    self.next += 1
                self.replace(index, n, size, layer, detail, part)

    def save(self, output):
        if self.empty:
            raise ValueError("Unused slots in the replacement index")
        header, payload = bytearray(), bytearray()
        for index, (length, size, info, packed) in sorted(self.records.items()):
            header.extend(struct.pack("<3I", index, length, size))
            header.extend(info)
            payload.extend(packed)
        header_size = len(self.records) * 52
        if not self.records or len(header) != header_size:
            raise ValueError("Invalid IKH1 index")
        tmp = output.with_suffix(".ikh.tmp")
        tmp.write_bytes(
            struct.pack("<4sII", b"IKH1", self.base, len(self.records)) + header + payload
        )
        tmp.replace(output)
        print(
            f"{output.name}: {self.base} base blocks, {len(self.records)} records, "
            f"{self.next - self.base} added, {output.stat().st_size} bytes"
        )


def reconstruct(source, output, survey):
    from paris_canopee import canopee
    from paris_eustache import church
    from paris_halles_mesh import Mesh
    from paris_mandela import Garden

    patch = Overlay(source)
    plots = {k: sh.from_wkt(v) for k, v in survey["footprints"].items()}
    # Match the IKS3 wall segments, not just the unsimplified BDTOPO rings.
    # A shallow bend can otherwise leave an isolated triangle across a door.
    walls = sh.union_all([p.simplify(0.33) for p in plots.values()] + list(plots.values()))
    # Old balconies extend up to a metre outside the church footprint.
    balconies = sh.union_all([p for k, p in plots.items() if k.startswith("0245")]).buffer(1.25)
    walls = walls.buffer(0.16)
    sh.prepare(walls)
    sh.prepare(balconies)
    garden = Garden(survey["ground"], world, local, survey["crowns"], survey["forecourt"])
    tiles = []
    for index, layer, detail, size, bounds, mesh in nearby(source):
        if layer == 0:
            kept = garden.cut(mesh)
            if kept is not None:
                tiles.append((index, len(mesh), size, bounds, kept))
            continue
        elif layer == 3:
            kept = garden.replant(mesh)
        else:
            x, _, z = mesh["p"].astype(float).mean(axis=1).T
            remove = sh.contains_xy(walls, x, z)
            if layer == 2:
                remove |= np.isin(mesh["id"][:, 0], (8, 24)) & sh.contains_xy(balconies, x, z)
                remove &= np.isin(mesh["id"][:, 0], (0, 8, 24))
            if not np.any(remove):
                continue
            kept = mesh[~remove]
        if kept is not None:
            patch.replace(index, len(mesh), size, layer, detail, kept)
    print("Nelson-Mandela")
    floors = Mesh(world)
    garden.floors(floors)
    retile(floors, tiles, patch)
    park = Mesh(world)
    garden.furniture(park)
    patch.add(park)
    print("Canopée")
    roof = Mesh(world)
    canopee(roof, survey["canopy"], garden)
    patch.add(roof)
    print("Saint-Eustache")
    stone = Mesh(lambda p: world(p, "eustache"))
    church(stone, survey["church"])
    patch.add(stone)
    patch.save(output)


if __name__ == "__main__":
    import argparse
    import gzip
    import json

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    survey = json.loads(
        gzip.decompress(Path(__file__).with_name("paris_halles.json.gz").read_bytes())
    )
    reconstruct(args.root, args.output or args.root / "halles.ikh", survey)
