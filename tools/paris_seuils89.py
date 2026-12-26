"""Remove false road spurs from the Paris IKR1 raster without changing the streets."""

import argparse
from functools import lru_cache
import math
from pathlib import Path
import struct
import zlib

# Threshold X, Z, vector facing out, kerb station and cross slope estimated
# from the intact road mask at both edges. Last two numbers are lateral bounds.
# The false arm on Faubourg Saint-Martin is offset to the north.
DOORS = (
    (4696.89, -1602.51, -0.93, -0.37, 5.46, 0.0, -3.05, 3.05),
    (4796.0, -1563.17, 0.93, 0.37, 6.70, 0.03, -3.63, 2.52),
    (4822.80, -1554.58, -0.93, -0.37, 5.91, 0.02, -3.15, 3.15),
    (4899.2, -1520.99, 0.88, 0.48, 5.70, 0.14, -5.0, 1.45),
    (5421.73, -999.22, -0.92, 0.39, 3.93, 0.0, -3.10, 3.10),
    (4553.40, -1239.78, 0.915, 0.402, 4.52, 0.19, -2.91, 3.5),
)
HEADER = struct.Struct("<4s1024I")


def repair(data, doors=DOORS, inset=1.6):
    magic, *sizes = HEADER.unpack_from(data)
    if magic != b"IKR1" or sum(sizes) + HEADER.size != len(data):
        raise ValueError("Invalid Paris street atlas")
    start = HEADER.size
    chunks = []
    for size in sizes:
        chunks.append(data[start : start + size])
        start += size
    changed = set()

    @lru_cache(maxsize=None)
    def tile(i):
        buf = bytearray(zlib.decompress(chunks[i]))
        if len(buf) != 256 * 256 * 4:
            raise ValueError("Invalid road tile")
        return buf

    for x, z, dx, dz, station, slope, left, right in doors:
        norm = math.hypot(dx, dz)
        dx, dz = dx / norm, dz / norm
        for j in range(math.floor(z) - 11, math.floor(z) + 12):
            for i in range(math.floor(x) - 11, math.floor(x) + 12):
                a, b = i + 0.5 - x, j + 0.5 - z
                u, v = a * dx + b * dz, b * dx - a * dz
                edge = (u - station - v * slope) / math.hypot(1.0, slope)
                if u < -inset or edge >= 0 or v < left or v > right:
                    continue
                px, pz = i + 2048, j + 4096
                k = (pz // 256) * 32 + px // 256
                o = (pz % 256 * 256 + px % 256) * 4
                buf = tile(k)
                # The red channel is centred on 64, at 16 units per metre.
                # Preserve the GB offset convention and skip the trees/walls
                # encoding below 43. Suppress paint on the pedestrian side.
                red = max(46, round(64 + 16 * edge))
                if buf[o] > red:
                    buf[o] = red
                    buf[o + 3] = 0
                    changed.add(k)
    for k in changed:
        chunks[k] = zlib.compress(tile(k), 6)
    return HEADER.pack(magic, *map(len, chunks)) + b"".join(chunks)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path)
    cli.add_argument("--out", required=True, type=Path)
    args = cli.parse_args()
    patched = repair(args.source.read_bytes())
    if repair(patched) != patched:
        raise ValueError("Non-idempotent patch")
    args.out.write_bytes(patched)
