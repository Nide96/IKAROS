import json
import os
import subprocess
import time

import numpy as np

from .settings import base, binary

inputs = base / "source/footprints"
target = base / "work"


def bounds(f):
    pts = np.array([p for ring in f["geometry"]["coordinates"] for p in ring])
    l, t = np.floor((pts.min(0) - 0.02) * 0.001).astype(int)
    r, b = np.floor((pts.max(0) + 0.02) * 0.001).astype(int)
    return {(i, j + 1) for i in range(l, r + 1) for j in range(t, b + 1)}


def required(code):
    f = target / (code + ".tiles")
    if not f.exists():
        features = json.loads((inputs / (code + ".geojson")).read_bytes())["features"]
        ids = set().union(*(bounds(v) for v in features))
        f.write_text(json.dumps(sorted([list(x) for x in ids])))
    return {tuple(key) for key in json.loads(f.read_text())}


def tile(key):
    return base / "raw" / f"{key[0]}_{key[1]}.las"


def run(code, files, jobs):
    print(time.asctime(), code, len(files), "begin", flush=True)
    env = os.environ.copy()
    for var, name in (("PROJ_DATA", "proj"), ("GDAL_DATA", "gdal")):
        share = binary.parents[1] / "share" / name
        if share.exists():
            env[var] = str(share)
    source = inputs / (code + ".geojson")
    root = target / code
    root.mkdir(exist_ok=True)
    out = root / "city"
    with (root / "run.log").open("w") as f:
        status = subprocess.run(
            [
                binary,
                "--id-attribute",
                "key",
                "--no-clip-terrain",
                "--no-simplify",
                "--no-tiling",
                "--lod22",
                "-j",
                str(jobs),
                *files,
                source,
                out,
            ],
            env=env,
            cwd=root,
            stdout=f,
            stderr=subprocess.STDOUT,
            check=False,
        ).returncode
    num = len(json.loads(source.read_text())["features"])
    result = list(out.glob("*.city.jsonl"))
    count = 0
    if len(result) == 1:
        with result[0].open("rb") as f:
            count = sum(1 for _ in f) - 1
    print(time.asctime(), code, status, count, "of", num, flush=True)
    if status == 0 and count == num:
        (root / "ok").write_text("\n".join(str(p.stem) for p in files))
        return True
    return False
