"""Compare horizontal route coverage on the same IGN links in both builds.

Reads only the local Paris archives and the source cache used by paris_traffic.
The indicator counts link midpoints near a path, not cars visible from a camera.
"""

import csv
import json
import struct

import numpy as np
from paris_traffic import ASSETS, DATA, ORIGIN, ROOT, survey
from scipy.spatial import cKDTree

OUT = ROOT / "docs/v24"


def legacy():
    with (ASSETS / "metro.iks").open("rb") as f:
        tag, _, count, atlas = struct.unpack("<4sIII", f.read(16))
        if tag != b"IKS3":
            raise ValueError("Expected Paris IKS3")
        f.seek(atlas, 1)
        for _ in range(3):
            f.seek(struct.unpack("<I", f.read(4))[0] * 24, 1)
        for _ in range(count):
            x, _, z, dx, _, dz, phase, length, speed = struct.unpack("<9f", f.read(36))
            f.seek(288 * 24, 1)
            if speed > 0:
                yield [x, z] + np.outer(
                    np.linspace(0, length, int(length) + 1) - phase, [dx, dz]
                )


def current():
    with (ASSETS / "traffic.ikt").open("rb") as f:
        tag, count, _ = struct.unpack("<4sII", f.read(12))
        if tag != b"IKT1":
            raise ValueError("Expected Paris IKT1")
        for _ in range(count):
            size, _, _ = struct.unpack("<III", f.read(12))
            q = np.fromfile(f, "<f4", size * 3).reshape(-1, 3)[:, [0, 2]]
            yield np.vstack((q, (q + np.roll(q, -1, axis=0)) / 2))


def midpoints():
    seen = set()
    for e in survey():
        key = min(e.p.tobytes(), e.p[::-1].tobytes())
        if key in seen:
            continue
        seen.add(key)
        d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(e.p, axis=0), axis=1))]
        x, z = [np.interp(e.length * 0.5, d, v) for v in e.p.T]
        yield x, z, e.width


def xy(points):
    return np.rint((points - [2048, 0]) * 0.075 + 305).astype(int)


def river():
    seen = set()
    for path in sorted(DATA.glob("surface_hydrographique-*.geojson")):
        for obj in json.loads(path.read_bytes())["features"]:
            if obj["id"] in seen or obj["properties"]["nature"] != "Ecoulement naturel":
                continue
            seen.add(obj["id"])
            g = obj["geometry"]
            parts = (
                g["coordinates"] if g["type"] == "MultiPolygon" else [g["coordinates"]]
            )
            for part in parts:
                rings = []
                for ring in part:
                    q = xy((np.asarray(ring)[:, :2] - ORIGIN) * [1, -1])
                    q = q[np.r_[True, np.any(q[1:] != q[:-1], axis=1)]]
                    rings.append("M" + " ".join(f"{x},{z}" for x, z in q) + "Z")
                yield f'<path fill="#285476" fill-rule="evenodd" d="{"".join(rings)}"/>'


def comparison(points, old, new):
    # The two layers use identical scale, orientation, sample and thresholds.
    base = "".join(river())

    def dots(mask):
        return "".join(f"M{x} {z}h.1" for x, z in xy(points[mask]))

    all_points = dots(np.ones(len(points), bool))

    def panel(x, title, mask):
        n = f"{mask.sum():,}".replace(",", " ")
        return f'''<g transform="translate({x} 94)">
        <text x="0" y="0" font-weight="bold" font-size="21">{title}</text>
        <text x="610" y="0" text-anchor="end" fill="#59e5ca" font-size="21">{n} tronçons</text>
        <g transform="translate(0 22)" clip-path="url(#city)">
        <use href="#base"/><path stroke-width="3.1" stroke="#59e5ca" d="{dots(mask)}"/>
        <g font-size="15" font-weight="bold" stroke="#0a1823" stroke-width="4" paint-order="stroke">
        <text x="157" y="287">Eiffel</text>
        <text x="378" y="233">Rivoli</text>
        <text x="446" y="355">Notre-Dame</text>
        </g></g></g>'''

    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="1360" height="828" viewBox="0 0 1360 828">
    <title>Paris, couverture des trajets motorisés simulés</title>
    <desc>En turquoise, les milieux de tronçons à cinq mètres au plus d’un trajet simulé. Le nord est en haut.</desc>
    <rect width="100%" height="100%" fill="#091622"/>
    <defs>
      <clipPath id="city"><circle cx="305" cy="305" r="305"/></clipPath>
      <g id="base"><circle cx="305" cy="305" r="305" fill="#112639"/>{base}
      <path stroke-width="1.8" stroke="#526778" d="{all_points}"/></g>
    </defs>
    <g font-family="DejaVu Sans,sans-serif" fill="#edf6fa" stroke-linecap="round">
    <text x="44" y="44" font-size="27" font-weight="bold">Paris · Où passent les voitures dans IKAROS ?</text>
    {panel(44, "Anciennes trajectoires", old)}
    {panel(706, "Circuits du profil moyen", new)}
    <circle cx="52" cy="762" r="5" fill="#59e5ca"/>
    <text x="69" y="768" font-size="17">Milieu du tronçon à 5 m ou moins d’un trajet</text>
    <circle cx="540" cy="762" r="5" fill="#698297"/>
    <text x="557" y="768" font-size="17">Autres tronçons étudiés</text>
    <path d="M1195 756v8h75v-8" stroke="#edf6fa" stroke-width="2" fill="none"/>
    <text x="1233" y="751" text-anchor="middle" font-size="15">1 km</text>
    <text x="44" y="802" font-size="15" fill="#a8bdce">Simulation hors ligne · Fond et axes © IGN, BD TOPO®, extraction du 18 décembre 2026 · Licence Ouverte 2.0</text>
    </g></svg>'''


def main():
    OUT.mkdir(exist_ok=True, parents=True)
    data = np.array(list(midpoints()))
    points = data[:, :2]
    before, after = [
        cKDTree(np.concatenate(list(paths))).query(points)[0]
        for paths in (legacy(), current())
    ]
    with (OUT / "couverture.csv").open("w", newline="") as out:
        rows = csv.writer(out)
        rows.writerow(
            ("distance_m", "width", "eligible", "before", "after", "gained", "lost")
        )
        for distance in (5, 8, 12, 25, 50):
            old, new = before <= distance, after <= distance
            for name, keep in (("all", data[:, 2] > 0), ("under_5m", data[:, 2] < 5)):
                rows.writerow(
                    (
                        distance,
                        name,
                        keep.sum(),
                        (old & keep).sum(),
                        (new & keep).sum(),
                        (~old & new & keep).sum(),
                        (old & ~new & keep).sum(),
                    )
                )
    (OUT / "paris.svg").write_text(comparison(points, before <= 5, after <= 5))


if __name__ == "__main__":
    main()
