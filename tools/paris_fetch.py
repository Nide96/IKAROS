"""Stage the raw Paris scene in .work. Only used when rebuilding the assets."""

import concurrent.futures
import hashlib
import json
import subprocess
import time
from pathlib import Path

import requests

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / ".work/paris/data"
E, N, R = 647900, 6862100, 4096
# Retain the old world origin, including the coordinates in existing Blackbox recordings.
CX = 2048
TILES = range(8)
# The centre-west square already exists in the Paris 0.8 download cache.
REGIONS = {
    "old": (-2048, -2048, 2048, 2048),
    "north": (-2048, -4096, 2048, -2048),
    "south": (-2048, 2048, 2048, 4096),
    "east": (2048, -4096, 6144, 0),
    "latin": (2048, 0, 6144, 4096),
}


def fetch(path, url, params, valid):
    if path.exists() and valid(path.read_bytes()):
        return path
    for attempt in range(5):
        try:
            r = requests.get(url, params=params, timeout=90)
            r.raise_for_status()
            if not valid(r.content):
                raise ValueError(f"{path.name}: {r.content[:180]}")
            path.write_bytes(r.content)
            print(path.name, len(r.content), flush=True)
            return path
        except (requests.RequestException, ValueError) as err:
            print(err, flush=True)
            if attempt == 4:
                raise
            time.sleep(2 ** (attempt + 1))


def terrain(tile):
    kind, i, j = tile
    photo = kind == "rgb"
    name = (
        "ORTHOIMAGERY.ORTHOPHOTOS"
        if photo
        else (f"IGNF_LIDAR-HD_{kind}_ELEVATION.ELEVATIONGRIDCOVERAGE.LAMB93")
    )
    x, y = E + CX - R + 1024 * i, N + R - 1024 * (j + 1)
    w = 2048 if photo else 1024
    params = {
        "SERVICE": "WMS",
        "VERSION": "1.3.0",
        "REQUEST": "GetMap",
        "STYLES": "",
        "LAYERS": name,
        "CRS": "EPSG:2154",
        "BBOX": f"{x},{y},{x + 1024},{y + 1024}",
        "WIDTH": w,
        "HEIGHT": w,
        "FORMAT": "image/jpeg" if photo else "image/x-bil;bits=32",
    }
    fetch(
        DATA / f"{kind}-{i}-{j - 2}",
        "https://data.geopf.fr/wms-r/wms",
        params,
        lambda b: b[:2] == b"\xff\xd8" if photo else len(b) == w * w * 4,
    )


def vectors(name, region):
    west, north, east, south = REGIONS[region]
    prefix = name if region == "old" else f"{name}-{region}"
    offset = 0
    ids = set()
    while True:
        params = {
            "service": "WFS",
            "version": "2.0.0",
            "request": "GetFeature",
            "typeNames": "BDTOPO_V3:" + name,
            "srsName": "EPSG:2154",
            "bbox": f"{E + west},{N - south},{E + east},{N - north},EPSG:2154",
            "outputFormat": "application/json",
            "count": 2000,
            "startIndex": offset,
            "sortBy": "cleabs",
        }
        path = fetch(
            DATA / f"{prefix}-{offset}.geojson",
            "https://data.geopf.fr/wfs/ows",
            params,
            lambda b: b[:1] == b"{" and "features" in json.loads(b),
        )
        d = json.loads(path.read_bytes())
        if not d["features"]:
            raise ValueError(f"Empty page {name} {offset}")
        ids.update(f["id"] for f in d["features"])
        offset += len(d["features"])
        if len(ids) != offset:
            raise ValueError(f"Unstable pagination for {name}")
        if offset >= int(d["totalFeatures"]):
            print(prefix, offset)
            break


def models():
    for line in (ROOT / "tools/paris.sha256").read_text().splitlines():
        sha, filename = line.split()
        host = "https://raw.githubusercontent.com/"
        if filename.endswith((".json", ".glb")):
            kind = (
                "bridges"
                if filename.startswith(("paris-pont-", "pont-"))
                else "buildings"
            )
            url = (
                host
                + "codriver-io/codriver-3d-assets/e9619339dd3d74d81cb87302e4692082e0c3dbff/public/models/"
                + kind
                + "/"
                + filename
            )
        else:
            url = host + "zeux/meshoptimizer/v0.22/src/" + filename
        fetch(
            DATA / filename,
            url,
            {},
            lambda b, sha=sha: hashlib.sha256(b).hexdigest() == sha,
        )
    subprocess.run(
        [
            "c++",
            "-shared",
            "-fPIC",
            "-O2",
            "-std=c++17",
            "indexcodec.cpp",
            "vertexcodec.cpp",
            "-o",
            "libmesh.so",
        ],
        cwd=DATA,
        check=True,
    )


def city(name, fields):
    # Paris Data. Clip in WGS84, then do exact cropping in Lambert-93 during packing.
    url = (
        "https://opendata.paris.fr/api/explore/v2.1/catalog/datasets/"
        + name
        + "/exports/csv"
    )
    params = {
        "select": fields,
        "where": "in_bbox(geo_point_2d,48.818,2.255,48.896,2.376)",
        "delimiter": ";",
    }
    fetch(
        DATA / (name + ".csv"),
        url,
        params,
        lambda b: len(b) > 10000 and b"geo_point_2d" in b[:512],
    )


def geography():
    DATA.mkdir(parents=True, exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(5) as pool:
        jobs = [
            pool.submit(
                city,
                "terrasses-autorisations",
                "geo_point_2d,typologie,longueur,largeur",
            ),
            pool.submit(
                city,
                "les-arbres",
                "geo_point_2d,hauteurenm,genre,circonferenceencm,domanialite",
            ),
            pool.submit(
                city,
                "eclairage-public",
                "geo_point_2d,support_hauteur,support_type,support_famille,lib_ouvrag,lampe_temperature_couleur",
            ),
        ]
        for k in ("surface_hydrographique", "troncon_de_route", "batiment"):
            jobs.extend(pool.submit(vectors, k, r) for r in REGIONS)
        jobs.extend(
            pool.submit(terrain, (k, i, j))
            for k in ("MNT", "MNH", "rgb")
            for j in TILES
            for i in TILES
        )
        for job in concurrent.futures.as_completed(jobs):
            if job.exception():
                print("Incomplete", job.exception(), flush=True)
        for job in jobs:
            job.result()


if __name__ == "__main__":
    geography()
    models()
    from paris_fronts import panoramas

    panoramas()
