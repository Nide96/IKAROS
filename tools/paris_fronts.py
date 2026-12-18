"""Street elevations. IGN BD TOPO attributes and surveyed Panoramax cameras."""

import concurrent.futures
import hashlib
import json
import math
import struct
import subprocess
from collections import Counter
from pathlib import Path

import numpy as np
from paris_fetch import DATA, ROOT, fetch
from paris_models import local

MANIFEST = ROOT / "assets/paris/facades.json"
PANOS = DATA / "pano"


def panoramas():
    """Only download pinned open-licence source images when recooking."""
    PANOS.mkdir(exist_ok=True)
    survey = json.loads(MANIFEST.read_bytes())
    if survey["license"] != "etalab-2.0":
        raise ValueError("Check origin and licence before adding another survey")

    def get(view):
        key = view["image"]
        fetch(
            PANOS / (key + ".jpg"),
            f"https://panoramax.ign.fr/api/pictures/{key}/hd.jpg",
            {},
            lambda b: hashlib.sha256(b).hexdigest() == view["sha256"],
        )

    # A single panorama can supply both sides of a street.
    by_id = {v["image"]: v for wall in survey["walls"] for v in wall["views"]}
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        list(pool.map(get, by_id.values()))


def project(view):
    """Transform true north, EXIF heading and a pair of L93 endpoints to camera space."""
    lon, lat = view["location"]
    camera = local(lon, lat)
    north = local(lon, lat + 0.0001) - camera
    a, b = np.array(view.get("rays", view["span"])) - camera
    axis = (b - a) / np.linalg.norm(b - a)
    normal = axis[::-1] * [1, -1]
    angle = math.atan2(normal[0], -normal[1]) - math.atan2(north[0], -north[1])
    yaw = math.degrees(angle) - view["azimuth"]
    return (a @ axis, b @ axis, a @ normal, *view["elevations"], yaw, view["pitch"])


def bake(directory):
    survey = json.loads(MANIFEST.read_bytes())
    views = [v for wall in survey["walls"] for v in wall["views"]]
    if not 0 < len(views) <= 256:
        raise ValueError("Layer index must fit in a byte")
    cache = DATA / "planes"
    cache.mkdir(exist_ok=True)
    binary = cache / "project"
    source = ROOT / "tools/paris_project.cpp"
    subprocess.run(
        ["c++", "-std=c++20", "-O3", source, "-lturbojpeg", "-o", binary], check=True
    )
    code = source.read_bytes()

    def layer(view):
        photo = PANOS / (view["image"] + ".jpg")
        if hashlib.sha256(photo.read_bytes()).hexdigest() != view["sha256"]:
            raise ValueError(f"{photo} does not match the survey")
        parameters = [str(x) for x in (768, *project(view))]
        key = hashlib.sha256(
            code + view["sha256"].encode() + repr(parameters).encode()
        ).hexdigest()
        out = cache / (key + ".jpg")
        if not out.exists():
            tmp = out.with_suffix(".tmp")
            subprocess.run([binary, photo, tmp, *parameters], check=True)
            tmp.replace(out)
        return out.read_bytes()

    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        layers = list(pool.map(layer, views))
    path = Path(directory) / "facades.ikf"
    with path.with_suffix(".tmp").open("wb") as file:
        file.write(struct.pack("<4sII", b"IKF1", len(layers), 768))
        for data in layers:
            file.write(struct.pack("<I", len(data)))
            file.write(data)
    path.with_suffix(".tmp").replace(path)
    print("Projected facade layers", len(layers))


def codes(value):
    # Fichiers fonciers dmatgm and dmatto contain up to two materials,
    # including pairs such as 14 (stone and brick) or 03 (zinc alone).
    return frozenset((value or "").replace("0", "").replace("9", ""))


def profile(props, stats):
    walls = codes(props["materiaux_des_murs"])
    roof = codes(props["materiaux_de_la_toiture"])
    year = int((props["date_d_apparition"] or "0000")[:4])
    stats["footprints"] += 1
    stats["wall"] += bool(walls)
    stats["date"] += bool(year)
    stats["roof"] += bool(roof)
    if "4" in walls:
        style = 8 if "1" in walls else 3
    elif "2" in walls and "1" not in walls:
        style = 7
    elif "6" in walls and len(walls) == 1:
        style = 9
    elif year >= 1980:
        style = 6
    elif year >= 1946 or walls & {"3", "5"} and "1" not in walls:
        style = 5 if year >= 1960 else 4
    elif year and year < 1850:
        style = 2
    elif (1850 <= year < 1915) or "1" in walls:
        style = 1
    else:
        style = 0
    return style, roof


# Width of a bay in metres, by architectural family. These are estimates,
# not measurements of individual windows from the property register.
MODULE = (2.86, 2.98, 2.53, 2.62, 3.09, 3.31, 3.44, 2.71, 2.87, 2.93)
WALL = {
    2: [226, 216, 197],
    3: [166, 101, 74],
    4: [202, 197, 186],
    5: [193, 193, 186],
    6: [198, 203, 202],
    7: [191, 161, 124],
    8: [212, 190, 157],
    9: [153, 116, 85],
}
SLATE, TILE, TERRACE = [75, 83, 98], [146, 92, 70], [154, 149, 140]


class Fronts:
    """Bind each wall to its surveyed segment. Fail on stale footprints."""

    def __init__(self):
        self.by_id = {}
        self.stats = Counter()
        self.layers = 0
        for wall in json.loads(MANIFEST.read_bytes())["walls"]:
            wall["first"] = self.layers
            self.layers += len(wall["views"])
            self.by_id.setdefault(wall["building"], []).append(wall)

    def galleries(self, terrain):
        """Share elevations across contiguous lots. Leave cross streets open."""
        walls = [f for group in self.by_id.values() for f in group if f["gallery"]]
        joints = Counter(tuple(p) for wall in walls for p in wall["edge"])
        rows = []
        for wall in sorted(walls, key=lambda w: w["edge"][0][0]):
            left, right = wall["edge"]
            wall["open"] = [joints[tuple(p)] == 2 for p in (left, right)]
            if not rows or rows[-1][-1]["edge"][1] != left:
                rows.append([])
            rows[-1].append(wall)
        for group in rows:
            samples = [terrain(np.array(p)) for wall in group for p in wall["edge"]]
            for wall in group:
                wall["base"] = float(np.median(samples))
        print("Arcade rows", len(rows), "interior openings", len(walls) - len(rows))

    def match(self, building, p, adj):
        selected = {}
        for wall in self.by_id.get(building, ()):
            a, b = np.array(wall["edge"])
            for i, j in enumerate(adj):
                if (
                    min(
                        np.linalg.norm(p[i] - a) + np.linalg.norm(p[j] - b),
                        np.linalg.norm(p[i] - b) + np.linalg.norm(p[j] - a),
                    )
                    < 0.06
                ):
                    if i in selected or wall.get("used"):
                        raise ValueError(f"Duplicated wall of {building}")
                    selected[i] = wall
                    wall["used"] = True
        return selected

    def verify(self):
        missing = [
            k
            for k, walls in self.by_id.items()
            if not all(w.get("used") for w in walls)
        ]
        if missing:
            raise ValueError(
                f"Recheck alignment with the new BD TOPO footprints: {missing}"
            )
        print(
            "Street elevations",
            dict(self.stats),
            "surveyed buildings",
            len(self.by_id),
            "layers",
            self.layers,
        )


if __name__ == "__main__":
    bake(ROOT / "assets/paris")
