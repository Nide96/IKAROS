"""Rebuild the optional IKE1 overlay from the Paris Data les-arbres.csv cache.

Run this by itself to update tree metadata without recooking the IKS3 archive.
Coordinates are quantized exactly as in paris_pack.forest. The overlay never
adds or moves a tree, and unmatched LiDAR positions retain their fallback.
"""

import argparse
import struct
import zlib
from pathlib import Path

import numpy as np

# The export uses Latin genera. Also accept legacy French names.
MODELS = {
    "Platanus": 5,
    "Platane": 5,
    "Aesculus": 6,
    "Marronnier": 6,
    "Tilia": 7,
    "Tilleul": 7,
}


def write(path, inventory):
    rows = {}
    for (x, z), row in inventory("les-arbres"):
        key = (np.float32(x), np.float32(z))
        # The IKS3 generator takes the first planting at a given location.
        if key in rows:
            continue
        genus = MODELS.get(row["genre"], 0)
        raw = row["circonferenceencm"]
        cm = int(raw) if raw and raw.isdecimal() else 0
        rows[key] = (genus, cm if 0 < cm <= 1000 else 0)
    if not 0 < len(rows) <= 300000:
        raise ValueError("Invalid municipal tree inventory size")
    body = b"".join(struct.pack("<ffHH", *k, *rows[k]) for k in sorted(rows))
    data = struct.pack("<4sII", b"IKE1", len(rows), zlib.crc32(body)) + body
    temp = path.with_suffix(".tmp")
    temp.write_bytes(data)
    temp.replace(path)
    print("Paris Data", len(rows), "tree records in", path)


if __name__ == "__main__":
    from paris_pack import OUT, inventory

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=OUT / "essences.ike")
    write(parser.parse_args().output, inventory)
