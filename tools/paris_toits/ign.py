"""Check the exact 115 IGN tiles of the 22LHDKE survey, including the fringes."""

import hashlib
import shutil
import struct
import tempfile
from pathlib import Path
from urllib.request import urlopen

from .settings import PACKAGE, base

cache = base / "lidar"
RELEASE = "https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/"


def name(i, j):
    return f"LHD_FXX_{i:04d}_{j}_PTS_LAMB93_IGN69.copc.laz"


def pairs():
    central = {(i, j) for i in range(645, 655) for j in range(6859, 6868)}
    east = {(i, j) for i in range(655, 659) for j in range(6861, 6865)}
    south = {(i, 6858) for i in range(646, 655)}
    return sorted(central | east | south)


def manifest(source):
    rows = {}
    for line in (PACKAGE / source).read_text().splitlines():
        digest, key = line.split("  ", 1)
        if (
            key in rows
            or Path(key).is_absolute()
            or ".." in Path(key).parts
            or len(digest) != 64
        ):
            raise ValueError(f"Invalid input list {source}")
        rows[key] = digest
    return rows


def confirm(path, digest):
    with path.open("rb") as f:
        actual = hashlib.file_digest(f, "sha256").hexdigest()
    if actual != digest:
        raise ValueError(f"Different source {path.name} ({actual})")


def check_source(path):
    for filename, digest in manifest("original.sha256").items():
        confirm(path / filename, digest)


def checked(path, i, j):
    with path.open("rb") as f:
        header = f.read(375)
    if len(header) != 375 or header[:4] != b"LASF" or header[24:26] != b"\x01\x04":
        raise ValueError(f"Invalid LAS 1.4 header in {path.name}")
    (n,) = struct.unpack_from("<Q", header, 247)
    x0, maxy = struct.unpack_from("<dd", header, 187)
    if not (
        500000 < n < 150000000
        and (i - 0.01) * 1000 < x0 < (i + 1) * 1000
        and j * 1000 >= maxy > (j - 1) * 1000
    ):
        raise ValueError(f"Invalid tile bounds or point count in {path.name}")
    return n


def tiles(store, fetch=False):
    expected = manifest("lidar.sha256")
    if set(expected) != {name(*key) for key in pairs()}:
        raise ValueError("Incomplete LiDAR coverage")
    for i, j in pairs():
        key = name(i, j)
        dest = store / key
        if not dest.is_file() and fetch:
            with tempfile.TemporaryDirectory(dir=store) as tmp:
                candidate = Path(tmp) / key
                with (
                    urlopen(RELEASE + key, timeout=140) as raw,
                    candidate.open("xb") as target,
                ):
                    shutil.copyfileobj(raw, target, length=1 << 20)
                confirm(candidate, expected[key])
                checked(candidate, i, j)
                candidate.replace(dest)
        else:
            confirm(dest, expected[key])
            checked(dest, i, j)
        yield i, j
