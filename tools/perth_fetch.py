"""Fetch only the geographic layers from Perth v1.0.0. The game never accesses the network."""

import hashlib
import pathlib
import struct
import zlib
import urllib.request
from concurrent.futures import ThreadPoolExecutor

URL = "https://github.com/elcronos/perth-synthetic-reality/releases/download/v1.0.0/perth-scene.zip"
ROOT = pathlib.Path(__file__).resolve().parents[1]
CACHE = ROOT / ".work/perth"
CACHE.mkdir(parents=True, exist_ok=True)
SHA = {p: d for d, p in (l.split() for l in (ROOT / "tools/perth.sha256").read_text().splitlines())}
# Contiguous local-file records in the pinned ZIP. Exclude films and audio.
RANGES = [
    (27802136, 88330016),
    (88330016, 89763077),
    (89763077, 228033510),
    (228033510, 268001083),
    (268001083, 296165844),
    (296165844, 341043034),
    (341043034, 344721169),
]


def valid(p, d):
    if not p.exists():
        return False
    with p.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest() == d


def fetch(pair):
    start, stop = pair
    req = urllib.request.Request(
        URL, headers={"Range": f"bytes={start}-{stop-1}", "Accept-Encoding": "identity"}
    )
    with urllib.request.urlopen(req, timeout=120) as r:
        if r.status != 206 or r.headers.get("Content-Range") != f"bytes {start}-{stop-1}/344727923":
            raise ValueError(f"Expected a byte range of Perth 1.0.0 ({start})")
        while start < stop:
            header = r.read(30)
            sig, ver, flags, method, _, _, crc, packed, size, n, x = struct.unpack("<I5H3I2H", header)
            key = r.read(n).decode()
            r.read(x)
            start += 30 + n + x + packed
            if (
                sig != 0x04034B50
                or method not in (0, 8)
                or key not in SHA
                or size > 460000000
                or start > stop
            ):
                raise ValueError(key)
            out = CACHE / pathlib.Path(key).name
            part = out.with_suffix(out.suffix + ".tmp")
            dec = zlib.decompressobj(-15) if method == 8 else None
            with part.open("wb") as f:
                while packed:
                    b = r.read(min(packed, 262144))
                    if not b:
                        raise EOFError(key)
                    packed -= len(b)
                    f.write(dec.decompress(b, size + 1 - f.tell()) if dec else b)
                    if f.tell() > size:
                        raise ValueError(key)
            if not valid(part, SHA[key]):
                raise ValueError(key + " SHA256")
            part.replace(out)
            print(key, size, flush=True)


if __name__ == "__main__":
    missing = {key for key, digest in SHA.items() if not valid(CACHE / pathlib.Path(key).name, digest)}
    keys = ["geo.bin", "geo_trees.npy", "ground.jpg", "landmarks.bin", "life.bin", "sky.rgba16"]
    todo = [RANGES[i] for i, key in enumerate(keys) if "data/" + key in missing]
    if any(pathlib.Path(k).name not in keys for k in missing):
        todo.append(RANGES[-1])
    with ThreadPoolExecutor(5) as pool:
        list(pool.map(fetch, todo))
