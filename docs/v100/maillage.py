"""Contrôle du lit de la Seine et de l'orientation des deux façades retouchées."""

import struct
import zlib

import numpy as np
from paris_halles import ROOT, VERTEX, nearby
from paris_rues100 import current


def bottom(mesh):
    # L'ordre de stockage des triangles peut changer lors d'une nouvelle coupe.
    return sorted(t.tobytes() for t in mesh[mesh["p"][:, :, 1].min(axis=1) <= 0.01])


def normals(points):
    a, b, c = points.astype(float).transpose(1, 0, 2)
    return np.cross(b - a, c - a)


def main():
    before = current()
    after = {}
    with (ROOT / "ruesfin.ikh").open("rb") as f:
        magic, base, n = struct.unpack("<4sII", f.read(12))
        if (magic, base, n) != (b"IKH1", before.base, 63):
            raise ValueError("Calque inattendu")
        rows = list(struct.iter_unpack("<7I6f", f.read(52 * n)))
        for i, _, _, layer, _, count, packed, *_ in rows:
            payload = f.read(packed)
            if layer in (0, 256) or i in (17188, 17192):
                after[i] = np.frombuffer(zlib.decompress(payload), VERTEX).reshape(count, 3)

    tiles = wet = walls = 0
    bounds = (0, -1185, 5510, 1600)
    for i, layer, _, size, box, mesh in nearby(ROOT, bounds, include_relief=False):
        if i not in after:
            continue
        new = after.pop(i)
        if layer == 0:
            original = bottom(before.terrain(i, size, box, mesh)[2])
            if original != bottom(new):
                raise ValueError(f"Lit du fleuve altéré sur la dalle {i}")
            tiles += 1
            wet += len(original)
        elif i in (17188, 17192):
            old = before.building(i) if i in before.structures else mesh
            moved = (old["p"] != new["p"]).any(axis=(1, 2))
            a, b = normals(old["p"][moved]), normals(new["p"][moved])
            if not moved.any() or ((a * b).sum(axis=1) <= 0).any():
                raise ValueError(f"Vérifier les faces du bloc {i}")
            walls += 1
        else:
            raise ValueError(f"Bloc inattendu {i}")
    if after or (tiles, wet, walls) != (30, 6204, 2):
        raise ValueError((after.keys(), tiles, wet, walls))
    print(tiles, "dalles,", wet, "triangles de rive identiques,", walls, "blocs sans face inversée")


if __name__ == "__main__":
    main()
