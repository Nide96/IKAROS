"""Rebase four independent IKH1 overlays from the same Paris map, without repacking geometry."""

import argparse
import struct
from pathlib import Path

HEADER = struct.Struct("<4sII")
ROW = struct.Struct("<7I6f")
NAMES = ("brady", "courroyale", "saintefoy", "templecour")


def assemble(paths, directory, names=NAMES, origin=53564):
    base = None
    touched = set()
    result = {}
    for name, src in zip(names, paths, strict=True):
        data = bytearray(src.read_bytes())
        magic, initial, n = HEADER.unpack_from(data)
        if magic != b"IKH1" or initial != origin or not 1 <= n <= 2048:
            raise ValueError(f"Unexpected input {src}")
        if base is None:
            base = initial
        HEADER.pack_into(data, 0, magic, base, n)
        last = -1
        size = HEADER.size + n * ROW.size
        start = base
        for k in range(n):
            pos = HEADER.size + k * ROW.size
            i, old, prior, layer, _, count, packed, *_ = ROW.unpack_from(data, pos)
            if i <= last or not 0 < count <= 50000 or not packed:
                raise ValueError(f"Bad record {k} in {src}")
            last = i
            size += packed
            if i < initial:
                if i in touched or not old or not prior:
                    raise ValueError(f"Conflicting replacement {i} in {src}")
                touched.add(i)
            else:
                if i - initial != base - start or old or prior or layer >= 256:
                    raise ValueError(f"Bad addition {i} in {src}")
                struct.pack_into("<I", data, pos, base)
                base += 1
        if size != len(data):
            raise ValueError(f"Bad length of {src}")
        result[name] = data
        print(name, start, base - start, base)
    directory.mkdir(parents=True, exist_ok=True)
    for name, data in result.items():
        dest = directory / (name + ".ikh")
        if not dest.exists() or dest.read_bytes() != data:
            tmp = dest.with_suffix(".ikh.tmp")
            tmp.write_bytes(data)
            tmp.replace(dest)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", nargs=4, type=Path, metavar="IKH")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    assemble(args.paths, args.out)
