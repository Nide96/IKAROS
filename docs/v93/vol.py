"""Reproduce the two flight corridors in src/paris.hpp and verify with departs.cpp."""

import json
import subprocess
import sys
from pathlib import Path

import shapely as sh
from pyproj import Transformer

directory = Path(sys.argv[1])
boundary = sh.union_all(
    [
        sh.Point(2048, 0).buffer(4000, quad_segs=384),
        sh.LineString([(5650, 676), (7610, 995)]).buffer(485, quad_segs=160),
        sh.LineString([(5500, -2780), (5500, -1500)]).buffer(604, quad_segs=160),
    ]
)
edge = list(boundary.exterior.coords)
probe = subprocess.run(
    [directory.resolve() / "departs"],
    input="".join(f"{x} {z}\n" for x, z in edge),
    capture_output=True,
    check=True,
    text=True,
)
starts = []
for row in probe.stdout.splitlines():
    n, label, x, z = row.split(";")
    starts.append([float(x), float(z), f"{int(n):02d} · {label}"])
print(len(starts), len(edge), boundary.area / 1e6)
terrain = sh.union_all(
    [sh.box(-2048, -4096, 6144, 4096), sh.box(6144, -1024, 10240, 1792)]
)
assert terrain.covers(boundary)
geo = {
    "extent": [int(t) for pt in terrain.exterior.coords for t in pt],
    "starts": starts,
    "shape": [round(t, 1) for p in edge for t in p],
    "km2": round(boundary.area / 1e6, 2),
}
(directory / "vol.json").write_text(json.dumps(geo, ensure_ascii=False))

# RFC 7946 coordinates, longitude before latitude. Z in IKAROS points south.
wgs = Transformer.from_crs(2154, 4326, always_xy=True)


def point(x, z):
    return [round(v, 7) for v in wgs.transform(647900 + x, 6862100 - z)]


def feature(name, kind, coords, **fields):
    return {
        "type": "Feature",
        "properties": {"name": name, **fields},
        "geometry": {"type": kind, "coordinates": coords},
    }


features = []
for title, poly in [("Terrain parisien", terrain), ("Zone de vol", boundary)]:
    # Densify long straight edges before changing CRS. Reversing the orientation
    # beforehand accounts for the direction of local Z.
    ring = sh.orient_polygons(
        sh.segmentize(poly, 100), exterior_cw=True
    ).exterior.coords
    coords = [point(x, z) for x, z in ring]
    assert sh.is_ccw(sh.LinearRing(coords))
    features.append(feature(title, "Polygon", [coords], km2=round(poly.area / 1e6, 4)))
for n, (x, z, label) in enumerate(starts, 1):
    assert boundary.covers(sh.Point(x, z))
    features.append(feature(label, "Point", point(x, z), depart=n))
layers = json.loads((directory / "cover.json").read_text())
selected = ("vero", "prado", "saint", "vincentbis")
if {"--v99","--v100"}.intersection(sys.argv[2:]):
    selected = tuple(k for k in layers if k not in ("toits", "faubourg", "vincennes"))
for name in selected:
    coords = []
    for k in layers[name]:
        ix = round(k / 10000)
        coords.append(point(12 * ix + 6, 12 * (k - ix * 10000) + 6))
    features.append(feature(name + ".ikh", "MultiPoint", coords, maille_m=12))
doc = {
    "type": "FeatureCollection",
    "name": "IKAROS · Paris · 26 décembre 2026",
    "attribution": "IKAROS · © les contributeurs OpenStreetMap (ODbL 1.0) · LiDAR HD IGN (Licence Ouverte 2.0)",
    "features": features,
}
rev = "100" if "--v100" in sys.argv[2:] else "99" if "--v99" in sys.argv[2:] else "94" if "--v94" in sys.argv[2:] else "93"
Path(f"captures/paris{rev}/Paris-urbanisation.geojson").write_text(
    json.dumps(doc, ensure_ascii=False, separators=(",", ":"))
)
