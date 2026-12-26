"""Reconstituer l'inspection du 5e dans le dépôt IKAROS à partir des PNG du relais."""

import base64
import csv
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import pyproj
from shapely.geometry import Point, shape

here = Path(__file__).parent
out = Path("captures/paris97")
cache = Path(".work/audit5/thumbnails")
cache.mkdir(exist_ok=True, parents=True)
out.mkdir(exist_ok=True, parents=True)
flights = [("vues", "1798286397426"), ("retour", "1798286529421")]
plans = {}
for group, stamp in flights:
    report = Path(f"runs/quartiers-paris-{stamp}.txt").read_text()
    assert all(
        t in report
        for t in (
            "AMD Radeon 780M Graphics",
            "API = vulkan",
            "Internal = 2112x1320",
            "MSAA = 4",
            "TAA = 1",
        )
    )
    for row in (here / f"{group}-5.txt").read_text().splitlines():
        key, *coords = row.split()
        if key.startswith("verre-"):
            continue
        assert key not in plans and len(coords) == 7
        plans[key] = {"stamp": stamp, "pose": list(map(float, coords))}


def encode(item):
    key, view = item
    source = Path("captures") / ("quartiers-paris-" + view["stamp"]) / (key + ".png")
    dest = cache / (key + ".webp")
    if not source.exists() and "--preparer" in sys.argv:
        return
    if not dest.exists() or dest.stat().st_mtime < source.stat().st_mtime:
        subprocess.run(
            ["magick", source, "-resize", "1120x700", "-quality", "86", dest],
            check=True,
            env={**os.environ, "MAGICK_THREAD_LIMIT": "1"},
        )
    view["image"] = "data:image/webp;base64," + base64.b64encode(
        dest.read_bytes()
    ).decode("ascii")


with ThreadPoolExecutor(5) as pool:
    list(pool.map(encode, plans.items()))
if "--preparer" in sys.argv:
    sys.exit(0)

boundary = json.loads((here / "limite-5.json").read_text())
poly = shape(boundary)
assert poly.is_valid and round(poly.area) == 2539351
base = json.loads(
    Path(sys.argv[1] if len(sys.argv) > 1 else ".work/verre94/base.json").read_text()
)


def near(line):
    return any(
        3200 < x < 5800 and 100 < z < 2500 for x, z in zip(line[::2], line[1::2])
    )


background = {
    key: [line for line in base[key] if near(line)] for key in ("rue", "park", "main")
}
# Le fond général omet les tronçons courts aux carrefours. Les rétablir
# depuis l'index des rues nommées pour que les jonctions restent lisibles.
present = {tuple(line) for kind in ("rue", "main") for line in background[kind]}
for _, lines in base["streets"]:
    for line in lines:
        if near(line) and tuple(line) not in present:
            background["rue"].append(line)
            present.add(tuple(line))
project = pyproj.Transformer.from_crs(2154, 4326, always_xy=True)
geo = {"type": "FeatureCollection", "features": []}
rows = list(
    csv.DictReader((here / "reperes.txt").read_text().splitlines(), delimiter="|")
)
for i, item in enumerate(rows, 1):
    x, z = float(item["x"]), float(item["z"])
    assert poly.contains(Point(x, z)) == (item["priorite"] != "X"), item["lieu"]
    lon, lat = [round(c, 7) for c in project.transform(647900 + x, 6862100 - z)]
    item.update(id=i, x=x, z=z, lat=lat, lon=lon)
    pics = item["vues"].split()
    assert all(k in plans for k in pics), (pics, item)
    item["fichier"] = (
        "captures/quartiers-paris-" + plans[pics[0]]["stamp"] + "/" + pics[0] + ".png"
    )
    geo["features"].append(
        {
            "type": "Feature",
            "geometry": {"type": "Point", "coordinates": [lon, lat]},
            "properties": item,
        }
    )
with (out / "Paris-5-reperes.csv").open("w", encoding="utf-8-sig", newline="") as f:
    writer = csv.DictWriter(
        f,
        fieldnames=[
            "id",
            "priorite",
            "theme",
            "lieu",
            "x",
            "z",
            "lon",
            "lat",
            "blocs",
            "constat",
            "suite",
            "preuve",
            "fichier",
            "vues",
            "point",
        ],
        delimiter=";",
    )
    writer.writeheader()
    writer.writerows(rows)
(out / "Paris-5-reperes.geojson").write_text(
    json.dumps(geo, ensure_ascii=False, indent=2)
)
alerts = list(csv.DictReader((here / "alertes-5.csv").read_text().splitlines()))
assert len(alerts) == 210 and len(plans) == 152
records = {
    "roads": background,
    "border": boundary["coordinates"][0],
    "sites": rows,
    "alerts": [
        [float(r["x"]), float(r["z"]), r["rue"], r["contact_type"]] for r in alerts
    ],
    "axes": json.loads((here / "axes-5.json").read_text()),
    "plans": plans,
}
page = (
    (here / "atlas.html")
    .read_text()
    .replace(
        "/*RECORDS*/",
        json.dumps(records, ensure_ascii=False, separators=(",", ":")).replace(
            "</", "<\\/"
        ),
    )
)
(out / "Paris-5-inspection.html").write_text(page)
print(len(rows), len(plans), len(alerts), len(page))
