"""Rebuild v124/v125 storefront joints and folded leaves, offline, before light baking."""

import argparse
from pathlib import Path
import struct
import zlib

import numpy as np
from paris_architecture import VERTEX

HEADER = struct.Struct("<4sII")
BLOCK = struct.Struct("<7I6f")
# Block, checksum of the original uncompressed mesh, expected coincident pairs.
# A changed source requires an explicit review of the local construction.
LAYERS = {
    "traversees.ikh": {
        54348: (0x8FD903DE, 24), 54352: (0x309EAD6A, 72),
        54356: (0x2CB95388, 24), 54364: (0xB9F10D44, 279),
    },
    "porches.ikh": {
        54375: (0xD00C6087, 54), 54379: (0xB4E61CAB, 81),
        54383: (0x76629F10, 108), 54397: (0xD6573A01, 36),
        54398: (0x72179C5A, 261),
    },
}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def overlaps(mesh):
    seen = {}
    for i, face in enumerate(mesh):
        key = tuple(sorted(p.tobytes() for p in face["p"]))
        if key in seen:
            j = seen[key]
            require(np.array_equal(mesh[j, 0]["n"], -face[0]["n"]), "Non-opposing normals")
            yield j, i
        else:
            seen[key] = i


def leaf_folds(mesh, pairs):
    # The original quads A-B-C-D and A-D-C-E share a raised midrib
    # A-D-C. Their common diagonal A-C generated the same triangle twice,
    # leaving a flat blade with a floating fin. Split each half on its
    # other diagonal B-D and D-E. Keep both tints and all five positions.
    result = mesh.copy()
    occupied = set()
    for i, j in pairs:
        require(j == i + 1 and 0 < i < len(mesh) - 2, "Unrecognized leaf")
        ids = set(range(i - 1, i + 3))
        require(not ids & occupied, "Overlapping leaves")
        occupied.update(ids)
        leaf = mesh[i - 1:i + 3]
        require(not leaf["id"].any() and not leaf["tag"].any(), "Unexpected leaf material")
        a, b, c = leaf[0]
        d, e = leaf[1, 2], leaf[3, 2]
        points = np.array([a["p"], b["p"], c["p"], d["p"], e["p"]])
        before = [[0, 1, 2], [0, 2, 3], [0, 3, 2], [0, 2, 4]]
        require(np.array_equal(points[before], leaf["p"]), "Unexpected leaf topology")
        dest = result[i - 1:i + 3]
        dest["p"] = points[[[0, 1, 3], [1, 2, 3], [0, 3, 4], [3, 2, 4]]]
        dest["uv"] = [[(0, 0), (1, 0), (0, 1)], [(1, 0), (1, 1), (0, 1)]] * 2
        p, q, r = dest["p"].astype(float).transpose(1, 0, 2)
        normal = np.cross(q - p, r - p)
        lengths = np.linalg.norm(normal, axis=1)
        require(np.all(lengths > 1e-7), "Degenerate leaf fold")
        dest["n"] = np.rint(normal * (127 / lengths[:, None]))[:, None]
    return result


def storefronts(mesh, pairs):
    # At the joints of adjacent closed boxes the two end caps are
    # completely internal. Remove both caps only when all four edges
    # remain sealed by the exterior surfaces on the two sides.
    removed = {i for pair in pairs for i in pair}
    require(len(removed) == 2 * len(pairs), "Triple wall")
    for a, b in pairs:
        require(mesh[a, 0]["id"] in (48, 49) and mesh[a, 0]["id"] == mesh[b, 0]["id"],
                "Unexpected storefront material")
    keep = np.ones(len(mesh), dtype=bool)
    keep[list(removed)] = False
    result = mesh[keep]
    edges = set()
    for face in result["p"]:
        a, b, c = [x.tobytes() for x in face]
        edges.update(((a, b), (b, c), (c, a)))
    pairs = set(pairs)
    for i, j in pairs:
        if (i - 1, j + 1) in pairs:
            continue
        require((i + 1, j - 1) in pairs, "Incomplete storefront caps")
        cap = mesh["p"][i:i + 2]
        a, b, c = [x.tobytes() for x in cap[0]]
        d = cap[1, 1].tobytes()
        require(np.array_equal(cap[0, [2, 0]], cap[1, [0, 2]]), "Unrecognized cap")
        require(all((u, v) in edges and (v, u) in edges
                    for u, v in ((a, b), (b, c), (c, d), (d, a))), "Exposed storefront joint")
    return result


def rebuild(path):
    expected = LAYERS[path.name]
    data = path.read_bytes()
    magic, _, count = HEADER.unpack_from(data)
    require(magic == b"IKH1" and 0 < count <= 2048, "Unexpected archive")
    headers = [data[:HEADER.size]]
    payload = []
    pos = HEADER.size + count * BLOCK.size
    done = set()
    for row in BLOCK.iter_unpack(data[HEADER.size:pos]):
        block, old, size, kind, reach, n, length, *bounds = row
        blob = data[pos:pos + length]
        pos += length
        if block in expected:
            crc, total = expected[block]
            raw = zlib.decompress(blob)
            require(kind == 2 and reach in (122, 132) and zlib.crc32(raw) == crc,
                    f"Unexpected survey for block {block}")
            mesh = np.frombuffer(raw, dtype=VERTEX).reshape(n, 3)
            pairs = list(overlaps(mesh))
            require(len(pairs) == total, f"Unexpected joint count {block}")
            new = (storefronts if reach == 122 else leaf_folds)(mesh, pairs)
            require(not list(overlaps(new)), "Unresolved surface conflicts")
            points = new["p"].reshape(-1, 3)
            require(np.array_equal(np.r_[points.min(0), points.max(0)], bounds), "Changed bounds")
            blob = zlib.compress(new.tobytes(), 9)
            row = (block, old, size, kind, reach, len(new), len(blob), *bounds)
            done.add(block)
            print(f"{path.name} {block}: {total} pairs, {n} -> {len(new)} triangles")
        headers.append(BLOCK.pack(*row))
        payload.append(blob)
    require(done == expected.keys() and pos == len(data), "Missing blocks or trailing bytes")
    return b"".join(headers + payload)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Directory holding the two original IKH1 layers")
    parser.add_argument("output", type=Path, help="Output directory for the two private copies")
    args = parser.parse_args()
    args.output.mkdir(exist_ok=True, parents=True)
    for name in LAYERS:
        content = rebuild(args.source / name)
        dest = args.output / name
        with dest.open("xb") as out:
            out.write(content)
