"""Remove obsolete dormers from the shipped Gare de l'Est overlay.

Apply after paris_reperes.py to an unmodified est.ikh. The six records here
are never rewritten by toits.ikh. Block 13520 is rewritten, so its original
count, compressed size and payload explicitly stay out of this conversion.
"""
import argparse
import hashlib
from pathlib import Path
import struct
import zlib

HEADER = struct.Struct("<4sII")
RECORD = struct.Struct("<7I6f")
VERTEX = struct.Struct("<3f3xB3Bx4x")
FACE = 3 * VERTEX.size
ORIGINAL = "c2d29bf62421b57600133d8ffb7d8644757df0120cf521879214d6670298c81d"
SLOTS = (13511, 13512, 13521, 13522, 13537, 13538)


def detached(face):
    return all(
        material in (10, 16)
        and (r, g, b) == (122, 131, 138)
        and min(abs(y - 27.50413), abs(y - 29.52013)) < 0.001
        for _, y, _, material, r, g, b in VERTEX.iter_unpack(face)
    )


def repair(data):
    if hashlib.sha256(data).hexdigest() != ORIGINAL:
        raise ValueError("Expected the original IKH1 Gare de l'Est overlay")
    _, _, count = HEADER.unpack_from(data)
    cursor = HEADER.size + RECORD.size * count
    index = list(RECORD.iter_unpack(data[HEADER.size:cursor]))
    payload = []
    kept = []
    removed = 0
    for row in index:
        packed = data[cursor:cursor + row[6]]
        payload.append(packed)
        cursor += row[6]
        if row[0] not in SLOTS:
            continue
        mesh = zlib.decompress(packed)
        if row[3:5] != (1, 0) or len(mesh) != row[5] * FACE:
            raise ValueError("Unexpected station structure")
        for i in range(0, len(mesh), FACE):
            face = mesh[i:i + FACE]
            if detached(face):
                removed += 1
            else:
                kept.append(face)
    if removed != 121 or len(kept) != 12:
        raise ValueError("Unexpected station roof profile")
    # Five slots would otherwise be empty. Each receives one real pair of
    # triangles, keeping every surviving vertex byte, ID and source order.
    for i, row in enumerate(index):
        if row[0] not in SLOTS:
            continue
        start = 2 * SLOTS.index(row[0])
        mesh = b"".join(kept[start:start + 2])
        points = [v[:3] for v in VERTEX.iter_unpack(mesh)]
        bounds = [fn(column) for fn in (min, max) for column in zip(*points)]
        payload[i] = zlib.compress(mesh, level=9)
        index[i] = (*row[:5], 2, len(payload[i]), *bounds)
    return data[:HEADER.size] + b"".join(RECORD.pack(*r) for r in index) + b"".join(payload)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    result = repair(args.original.read_bytes())
    with args.output.open("xb") as f:
        f.write(result)
    print(hashlib.sha256(result).hexdigest(), args.output)
