import json
import os
import sys
from collections import defaultdict
from pathlib import Path

import osmium as o
import pyproj
import shapely as sh

tr = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)

d = Path(sys.argv[1])
borders = defaultdict(list)
edges = defaultdict(list)
raw = defaultdict(list)
streets = defaultdict(list)
for r in o.FileProcessor(os.environ["osm"], o.osm.RELATION):
    n = r.tags.get("ref:INSEE", "")
    if len(n) == 5 and n.startswith("751") and n[3:].isdigit():
        for m in r.members:
            if m.type == "w" and m.role == "outer":
                borders[m.ref].append(int(n[3:]))
for w in (
    o.FileProcessor(os.environ["osm"])
    .with_locations()
    .with_filter(o.filter.EntityFilter(o.osm.WAY))
):
    t = w.tags
    hw = t.get("highway")
    a = w.id in borders
    if t.get("natural") == "water" or t.get("waterway") == "riverbank":
        k = "water"
    elif t.get("leisure") in ("park", "garden") or t.get("landuse") in (
        "forest",
        "recreation_ground",
        "cemetery",
    ):
        k = "park"
    elif hw in (
        "motorway",
        "primary",
        "trunk",
        "secondary",
        "tertiary",
        "motorway_link",
    ):
        k = "main"
    elif hw in ("pedestrian", "residential", "living_street", "unclassified"):
        k = "rue"
    elif t.get("waterway") in ("river", "canal") and not t.get("tunnel"):
        k = "seine"
    elif a or (hw and t.get("name")):
        k = ""
    else:
        continue
    if len(w.nodes) < 2 or any(not n.location.valid() for n in w.nodes):
        continue
    line = sh.LineString(
        [
            (x - 647900, 6862100 - y)
            for x, y in [tr.transform(n.lon, n.lat) for n in w.nodes]
        ]
    )
    if hw and t.get("name") and hw not in ("platform", "construction"):
        mid = line.interpolate(0.5, normalized=True)
        if (-2048 <= mid.x <= 6144 and -4096 <= mid.y <= 4096) or (
            6144 <= mid.x <= 10240 and -1024 <= mid.y <= 1792
        ):
            streets[t["name"]].append(line)
    if a:
        for i in borders[w.id]:
            edges[i].append(line)
    if k and (k not in ("water", "park") or line.is_closed) and line.length > 15:
        raw[k].append(line)


def quant(l):
    return [round(c) for p in l.simplify(1.65).coords for c in p]


zones = {}
for i, ls in edges.items():
    area = sh.union_all(sh.get_parts(sh.polygonize(ls)))
    if area.area < 2e5:
        print("absent", i)
        continue
    p = max(sh.get_parts(area), key=lambda p: p.area)
    zones[i] = [quant(p.exterior), list(map(round, p.centroid.coords[0]))]
data = {k: [quant(l) for l in ls] for k, ls in raw.items()}
print(len(zones), [(k, len(v)) for k, v in raw.items()])
data["zones"] = zones
data["streets"] = [
    [name, [quant(line) for line in lines]] for name, lines in sorted(streets.items())
]
print(len(streets), "voies nommées")
(d / "base.json").write_text(json.dumps(data, separators=(",", ":")))
