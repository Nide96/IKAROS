"""Read street wall anchors in the distributed Paris IKS3 and IKH1 archives. No GIS libraries."""

import csv
import hashlib
import re
import struct
import zlib
from pathlib import Path

import numpy as np
from paris_architecture import INDEX, ROOT, VERTEX

PILOT_BLOCKS = 50
FIRST_SERIES_WALLS = 500
PAINTED_RAIL_WALLS = 5000
PRESERVED_SERIES = {
    5000: ("0.59", "8a82ad679725e9367aa3de40e91f8163258b2df355e97185baf8dda0df41b224"),
    10000: ("0.60", "0b47273466ccfce7a0ea72a496ee1c21cdd7463452e7a0018b891132c90a2ca0"),
}
PREVIOUS_WALLS = max(PRESERVED_SERIES)
ANCHORS = Path(__file__).with_name("paris_carte.csv")


def overlays(root):
    """Last IKH1 replacement owns each block, including roof revisions."""
    order = (root.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([a-z]+\.ikh)"', order.split("districtFiles{")[1].split("};")[0]
    )
    if not names or len(set(names)) != len(names):
        raise ValueError("Check district order against the distributed map")
    active = {}
    for name in names:
        path = root / name
        with path.open("rb") as f:
            magic, _, n = struct.unpack("<4sII", f.read(12))
            if magic != b"IKH1" or not 1 <= n <= 2048:
                raise ValueError(path)
            rows = f.read(52 * n)
            if len(rows) != 52 * n:
                raise ValueError(f"Truncated index in {path}")
            offset = f.tell()
            for i, _, _, kind, _, count, packed, *_ in struct.iter_unpack(
                "<7I6f", rows
            ):
                # Other layers must still hide earlier revisions of this ID.
                active[i] = (
                    (path, offset, count, packed)
                    if count and kind in (1, 257)
                    else None
                )
                offset += packed
            if offset != path.stat().st_size:
                raise ValueError(f"Truncated data in {path}")
    return active


def overlay_blocks(active, ids):
    # Block 13918 has a separate corrected southern elevation.
    for i, source in active.items():
        if not source or i == 13918 or (ids is not None and i not in ids):
            continue
        path, pos, n, size = source
        with path.open("rb") as f:
            f.seek(pos)
            data = zlib.decompress(f.read(size))
        yield i, np.frombuffer(data, VERTEX).reshape(n, 3)


def blocks(ids=None, root=ROOT):
    source = root / "metro.iks"
    active = overlays(root)
    f = source.open("rb")
    try:
        magic, count, cars, atlas = struct.unpack("<4sIII", f.read(16))
        if magic != b"IKS3":
            raise ValueError(source)
        f.seek(atlas, 1)
        for _ in range(3):
            f.seek(struct.unpack("<I", f.read(4))[0] * VERTEX.itemsize, 1)
        f.seek(cars * (36 + 288 * VERTEX.itemsize), 1)
        header = list(INDEX.iter_unpack(f.read(count * INDEX.size)))
        part = 0
        for i, (layer, n, size, *_) in enumerate(header):
            if f.tell() + size > 80 * 1024**2:
                f.close()
                part += 1
                f = source.with_name(f"{source.name}.{part}").open("rb")
            if (
                layer != 1
                or i == 13918
                or i in active
                or (ids is not None and i not in ids)
            ):
                f.seek(size, 1)
                continue
            mesh = np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(n, 3)
            yield i, mesh
    finally:
        f.close()
    yield from overlay_blocks(active, ids)


def eligible(block, mesh):
    a, b, c = mesh["p"].transpose(1, 0, 2).astype(float)
    uv = mesh["uv"].astype(float)
    bays = uv[:, 1, 0]
    floors = uv[:, 2, 1]
    first = np.maximum(2, np.ceil(uv[:, 0, 1]))
    pitch = np.linalg.norm(b - a, axis=1) / np.maximum(1, bays)
    h = (c[:, 1] - a[:, 1]) / np.maximum(1.0, floors - uv[:, 0, 1])
    keep = (
        (mesh["id"] == 15).all(axis=1)
        & (a[:, 1] == b[:, 1])
        & (c[:, 1] > a[:, 1])
        & (uv[:, 0, 0] == 0)
        & (uv[:, 0, 1] == uv[:, 1, 1])
        & (uv[:, 2, 0] == bays)
        & (bays == np.rint(bays))
        & (bays >= 3)
        & (bays <= 7)
        & (floors == np.rint(floors))
        & (floors - first >= 3)
        & (floors <= 7)
        & (pitch >= 2.65)
        & (pitch <= 3.8)
        & (h >= 2.6)
        & (h <= 4.1)
        & (b[:, 0] == c[:, 0])
        & (b[:, 2] == c[:, 2])
        & (mesh["tag"][:, 0] % 16 <= 8)
    )
    # IKS3 emits two adjacent triangles per wall. Do not bridge roof steps.
    keep[:-1] &= (
        (a[:-1] == a[1:]).all(axis=1)
        & (c[:-1] == b[1:]).all(axis=1)
        & (a[:-1, 0] == c[1:, 0])
        & (a[:-1, 2] == c[1:, 2])
        & (c[:-1, 1] == c[1:, 1])
        & (mesh["id"][1:] == 15).all(axis=1)
    )
    keep[-1] = False
    k = np.flatnonzero(keep)
    if not len(k):
        return np.empty((0, 13))
    return np.column_stack(
        (
            k * 0 + block,
            k,
            a[k, 0],
            a[k, 2],
            b[k, 0],
            b[k, 2],
            c[k, 1],
            h[k],
            bays[k],
            floors[k],
            first[k],
            mesh["tag"][k, 0] % 16,
            mesh["tag"][k, 0],
        )
    )


def check_series(rows):
    # A missing final row still leaves a contiguous sequence of IDs. Check
    # the runtime budget as well, before compressing or replacing any pages.
    header = (ROOT.parents[1] / "src/metro.hpp").read_text()
    sizes = re.findall(r"constexpr unsigned parisStreetFronts\s*=\s*(\d+)\s*;", header)
    if len(sizes) != 1 or int(sizes[0]) <= PREVIOUS_WALLS:
        raise ValueError("Check the Paris street front count in src/metro.hpp")
    if len(rows) != int(sizes[0]) or any(
        int(row["id"]) != i for i, row in enumerate(rows, 1)
    ):
        raise ValueError(f"Expected {sizes[0]} ordered elevations for the runtime map")


def registered(path):
    with path.open() as f:
        specs = [
            {
                key: (
                    float(value)
                    if key in ("x", "z", "u", "v", "top", "h")
                    else int(value)
                )
                for key, value in row.items()
            }
            for row in csv.DictReader(f)
        ]
    count = len(specs)
    check_series(specs)
    source = {(r["block"], r["triangle"]): r for r in specs}
    pairs = {}
    if (
        len(source) != count
        or len({(r["x"], r["z"], r["u"], r["v"]) for r in specs}) != count
    ):
        raise ValueError("Duplicate elevations")
    wanted = {r["block"] for r in specs}
    for i, mesh in blocks(wanted):
        for row in eligible(i, mesh):
            key = (i, int(row[1]))
            if key not in source:
                continue
            spec = source[key]
            if not np.allclose(
                row[2:],
                [
                    spec[k]
                    for k in (
                        "x",
                        "z",
                        "u",
                        "v",
                        "top",
                        "h",
                        "bays",
                        "floors",
                        "first",
                        "style",
                        "tag",
                    )
                ],
                atol=1.0e-6,
                rtol=0.0,
            ):
                raise ValueError(f"Wall anchor changed at {key}")
            pairs[key] = mesh[key[1] : key[1] + 2].copy()
    if pairs.keys() != source.keys():
        raise ValueError(f"Missing anchors {source.keys() - pairs.keys()}")
    for key, spec in source.items():
        yield pairs[key], spec


def append_series(pilot):
    from paris_architecture import FINE, STREET
    from paris_ornements import build

    if struct.unpack_from("<4sI", pilot) != (b"IKA1", PILOT_BLOCKS):
        raise ValueError("Expected the 50 pages of the original archive")
    split = 8 + PILOT_BLOCKS * INDEX.size
    headers = [pilot[8:split]]
    payloads = [pilot[split:]]
    for pair, spec in registered(ANCHORS):
        groups = build(pair, spec, straight_rails=spec["id"] > PAINTED_RAIL_WALLS)
        if set(groups) != {STREET, FINE}:
            raise ValueError("Expected exactly two detail levels")
        for reach in (STREET, FINE):
            (mesh,) = groups[reach]
            # Keep the 0.58 payloads untouched. On these short repeating
            # records, levels 3 and 4 beat longer searches across distant
            # bays. Both preserve the original vertex sequence exactly.
            raw = mesh.tobytes()
            payload = (
                zlib.compress(raw, 6)
                if spec["id"] <= FIRST_SERIES_WALLS
                else min(zlib.compress(raw, 3), zlib.compress(raw, 4), key=len)
            )
            if not 0 < len(mesh) <= 6500 or len(payload) > 512 * 1024:
                raise ValueError(f"Geometry budget exceeded for {spec['id']}")
            lo, hi = mesh["p"].min((0, 1)), mesh["p"].max((0, 1))
            if not ((lo >= -8192).all() and (hi <= 8192).all()):
                raise ValueError(f"Trim outside the playable city on wall {spec['id']}")
            headers.append(INDEX.pack(reach, len(mesh), len(payload), *lo, *hi))
            payloads.append(payload)
        if spec["id"] in PRESERVED_SERIES:
            release, expected = PRESERVED_SERIES[spec["id"]]
            # Fail before touching the published files if a different compressor
            # or a changed anchor would rewrite any previous series.
            digest = hashlib.sha256(
                struct.pack("<4sI", b"IKA1", PILOT_BLOCKS + 2 * spec["id"])
            )
            for block in headers + payloads:
                digest.update(block)
            if digest.hexdigest() != expected:
                raise ValueError(
                    f"The {release} pages differ. Check the original anchors and "
                    f"zlib (reference 1.3.1.zlib-ng, current {zlib.ZLIB_RUNTIME_VERSION})"
                )
    count = PILOT_BLOCKS + len(headers) - 1
    return b"".join([struct.pack("<4sI", b"IKA1", count), *headers, *payloads])
