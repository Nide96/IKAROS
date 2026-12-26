"""Croiser les premières campagnes avec une sonde unique sur la carte v99."""

import csv
import json
import subprocess
import sys
from pathlib import Path

from planche import draw
from pyproj import Transformer

here = Path(__file__).parent
work = Path(sys.argv[1])
out = Path("captures/paris99")
out.mkdir(parents=True, exist_ok=True)
subprocess.run([sys.executable, here.parent / "v93/vol.py", work, "--v99"], check=True)
geo = out / "Paris-urbanisation.geojson"
doc = json.loads(geo.read_text())
tr = Transformer.from_crs(2154, 4326, always_xy=True)


def read(*files):
    table = {}
    for path in files:
        with path.open() as f:
            for r in csv.DictReader(f):
                key = (int(r["arr"]), int(r["osm"]), float(r["x"]), float(r["z"]))
                assert key not in table
                table[key] = r
    return table


old = read(
    here.parent / "v88/alertes.csv",
    here.parent / "v95/alertes-9.csv",
    here.parent / "v97/alertes-5.csv",
    here / "avant.csv",
)
new = read(here / "registre.csv")
pts = []
sept = read(here / "apres.csv")
for key in sorted(old.keys() | new.keys()):
    arr, osm, x, z = key
    r = new.get(key) or old[key]
    status = 0 if key not in new else 1 + int(r["contact"])
    label = ["Levé", "Relief", "Contact"][status]
    pts.append(
        [
            x,
            z,
            arr,
            r["rue"],
            status,
            osm,
            key not in old,
            float(r["axe_2m"]),
            float(r["travers_2m"]),
        ]
    )
    doc["features"].append(
        {
            "type": "Feature",
            "geometry": {
                "type": "Point",
                "coordinates": [
                    round(t, 7) for t in tr.transform(647900 + x, 6862100 - z)
                ],
            },
            "properties": {
                "name": r["rue"],
                "arr": arr,
                "osm": osm,
                "statut": label,
                "nouveau": key not in old,
            },
        }
    )
assert {key for key in new if key[0] == 7} == set(sept)


def compact(val):
    return json.dumps(val, ensure_ascii=False, separators=(",", ":"))


data = {
    k: json.loads((work / (k + ".json")).read_text()) for k in ("base", "vol", "cover")
}
data["pts"] = pts
print(len(old), len(new), len(pts), len(data["cover"]))
for a in [1, 2, 3, 5, 7, 9, 10]:
    print(a, [sum(p[2] == a and p[4] == s for p in pts) for s in range(3)])
geo.write_text(compact(doc))
(out / "Paris-urbanisation.html").write_text(
    (here / "carte.html")
    .read_text()
    .replace("IKAROS_DATA_PLACEHOLDER", compact(data).replace("</", "<\\/"))
)

draw(data, out)
