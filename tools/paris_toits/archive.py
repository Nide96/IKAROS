"""Repack only unclaimed IKS3 payloads. Keep every earlier IKH1 dependency valid."""

import concurrent.futures
import struct
import time
import zlib
from collections import Counter, defaultdict

import numpy as np

from .blocks import Blocks
from .choose import gullies
from .settings import original as OLD

LIMIT = 80 * 1024**2
RECORD = struct.Struct("<3I6f")


def gather(b, groups):
    current = b.q.copy()
    changes = np.zeros(len(b.q), "u1")
    append = defaultdict(list)
    for group in groups:
        with np.load(group) as patch:
            for name in ("id", "bar", "erase"):
                ids = patch[name]
                if not len(ids):
                    continue
                if changes[ids].any() or len(np.unique(ids)) != len(ids):
                    raise ValueError(f"{group.stem}: ambiguous edit {name}")
                changes[ids] = 2 if name == "erase" else 1
                if name == "id":
                    current[ids] = patch["overwrite"]
                elif name == "bar":
                    current["p"][ids, :, 1] += patch["shift"][:, None]
            area = patch["area"]
            if len(area):
                order = np.argsort(area, kind="stable")
                ids, j = np.unique(area[order], return_index=True)
                for i, q in zip(
                    ids, np.split(patch["mesh"][order], j[1:]), strict=True
                ):
                    append[int(i)].append(q)
    changed = b.numbers[np.maximum.reduceat(changes, b.starts) != 0]
    assert set(changed).isdisjoint(gullies()) and set(append) <= set(changed)
    print(
        "changed sectors",
        len(changed),
        Counter((b.table[i][3], b.table[i][5]) for i in changed),
        flush=True,
    )
    records = {}
    for i in changed:
        row, n = b.table[i][:2]
        keep = changes[row : row + n] != 2
        q = current[row : row + n][keep]
        if i in append:
            q = np.concatenate([q, *append.pop(i)])
        records[int(i)] = q
    return records


def balance(b, payload):
    # A tiny rail-only page may lose its final balcony. Share a surviving
    # page in the same neighbourhood instead of using blank dummy triangles,
    # changing any IDs or reintroducing a suspended ledge.
    groups = defaultdict(list)
    empty = []

    def label(i):
        _, _, _, layer, detail, band, _ = b.table[i]
        return layer, detail, band == 2, b[i][0, 0]["id"] in (24, 30)

    for i, faces in payload.items():
        if len(faces) > 8:
            groups[label(i)].append(i)
        if not len(faces):
            empty.append(i)
    longest = 0
    for i in empty:
        choice = groups[label(i)]
        center = b[i]["p"].mean((0, 1))
        centers = np.array([b.table[j][-1] for j in choice]).reshape(-1, 2, 3).mean(1)
        for k in np.argsort(np.linalg.norm(centers - center, axis=1)):
            donor = choice[k]
            if len(payload[donor]) >= 3:
                break
        else:
            raise ValueError(f"No matching donor for {i}")
        q = payload[donor]
        mid = q["p"].mean(1)
        distance = np.linalg.norm(mid - center, axis=1)
        order = np.argsort(distance)
        take = min(len(q) // 2, 12)
        payload[i] = q[order[:take]]
        payload[donor] = np.delete(q, order[:take], axis=0)
        longest = max(longest, float(distance.min()))
    print(
        "retired strips",
        len(empty),
        "max relocation (sector only)",
        round(longest, 1),
        flush=True,
    )


def compress(b, payload, jobs, level):
    def one(i):
        q = payload[i]
        v = q["p"].reshape(-1, 3)
        layer, detail, _band = b.table[i][3:6]
        if len(q) < 1 or len(q) > (7000 if detail else 50000):
            raise ValueError(f"Too many triangles for {i}: {len(q)}")
        if not np.all(np.isfinite(v)) or not np.all(np.isfinite(q["uv"])):
            raise ValueError(f"Bad vertex in {i}")
        p = zlib.compress(q.tobytes(), level)
        if len(p) > 4000000:
            raise ValueError("Block too large")
        low = v.min(0)
        high = v.max(0)
        return i, (layer, len(q), len(p), *low, *high), p

    output = {}
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        for i, row, data in pool.map(one, sorted(payload)):
            output[i] = (row, data)
    return output


def open_part(path, id):
    return path if id == 0 else path.with_name(f"{path.name}.{id}")


def main_layers(b, packed, original, dest):
    old = original / "metro.iks"
    new = dest / old.name
    with old.open("rb") as f:
        magic, n, cars, size = struct.unpack("<4sIII", f.read(16))
        assert magic == b"IKS3"
        f.seek(size, 1)
        for j in range(3):
            f.seek(struct.unpack("<I", f.read(4))[0] * 24, 1)
        f.seek(cars * (36 + 288 * 24), 1)
        head = f.tell()
        rows = list(RECORD.iter_unpack(f.read(RECORD.size * n)))
        assert len(rows) == n
        end = f.tell()
        f.seek(0)
        header = f.read(head)
    # Earlier districts still match the counts and compressed sizes of
    # their input sectors. Never replace those original dependencies.
    updated = {}
    for i, (row, p) in packed.items():
        if b.table[i][5]:
            continue
        if rows[i][:3] != (row[0], b.table[i][1], b.table[i][2]):
            raise ValueError(f"Wrong source geometry in block {i}")
        updated[i] = row
    raw = old.open("rb")
    raw.seek(end)
    out = new.open("wb")
    i0 = i1 = 0
    try:
        out.write(header)
        for i, row in enumerate(rows):
            out.write(RECORD.pack(*updated.get(i, row)))
        if out.tell() != end:
            raise AssertionError
        for i, (layer, n, bytes0, *box) in enumerate(rows):
            if raw.tell() + bytes0 > LIMIT:
                assert not raw.read(1)
                raw.close()
                i0 += 1
                raw = open_part(old, i0).open("rb")
            v = raw.read(bytes0)
            if len(v) != bytes0:
                raise ValueError("incomplete IKS3 source")
            if i in updated:
                v = packed[i][1]
            if out.tell() + len(v) > LIMIT:
                out.close()
                i1 += 1
                out = open_part(new, i1).open("wb")
            out.write(v)
        if raw.read(1):
            raise ValueError("extra payload in last part")
    finally:
        out.close()
        raw.close()
    print("IKS3", i1 + 1, "parts", len(updated), "updates", flush=True)
    return [open_part(new, j) for j in range(i1 + 1)]


def overlay(b, packed, original, dest):
    # Cap the extended survey to its preceding district IDs. A kind-258
    # replacement may move accessories, but never changes their LOD.
    additions = {i: row for i, row in packed.items() if b.table[i][5]}
    if not additions:
        return []
    assert len(additions) <= 2048
    filename = dest / "toits.ikh"
    with filename.open("wb") as f:
        f.write(struct.pack("<4sII", b"IKH1", 52364, len(additions)))
        for i, ((layer, n, k, *bounds), p) in sorted(additions.items()):
            _start, old, size, kind, detail, _band, _ = b.table[i]
            assert layer == kind and kind in (1, 2)
            f.write(
                struct.pack("<7I6f", i, old, size, 256 + kind, detail, n, k, *bounds)
            )
        for i, (_, p) in sorted(additions.items()):
            f.write(p)
    assert filename.stat().st_size <= LIMIT
    print("IKH1", len(additions), "shared sectors", flush=True)
    return [filename]


def bake(dest, groups, level=6, jobs=5, original=OLD):
    if dest.resolve() == original.resolve():
        raise ValueError("Use a separate staging directory")
    dest.mkdir(exist_ok=False, parents=True)
    b = Blocks()
    start = time.monotonic()
    q = gather(b, groups)
    balance(b, q)
    total = sum(len(v) for v in q.values())
    print("faces", total, "max", max(len(v) for v in q.values()), flush=True)
    output = compress(b, q, jobs, level)
    print("compressed", round(time.monotonic() - start, 1), flush=True)
    files = main_layers(b, output, original, dest) + overlay(b, output, original, dest)
    print("files", [(p.name, p.stat().st_size) for p in files], flush=True)
