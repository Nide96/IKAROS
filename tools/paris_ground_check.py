"""Comparer le terrain de deux cartes de Paris sur les mêmes axes routiers IGN."""

import argparse
import csv
import hashlib
import json
import struct
import subprocess
import tempfile
from pathlib import Path

import numpy as np
from paris_fetch import CX, DATA, ROOT, E, N
from paris_lidar import TILES
from paris_pack import DATUM, OFFSET, raster
from scipy import ndimage as ndi

# Same classes as the asphalt atlas in paris_pack.roads(). Keep the original
# BD TOPO heights because vec() deliberately projects these lines to 2D.
ROADS = {"Route à 1 chaussée", "Route à 2 chaussées", "Rond-point", "Bretelle"}
LIMIT = 0.50


def road_samples():
    points, names, seen = [], [], set()
    for path in sorted(DATA.glob("troncon_de_route-*.geojson")):
        for f in json.loads(path.read_bytes())["features"]:
            p = f["properties"]
            line = f["geometry"]
            if (
                f["id"] in seen
                or p["position_par_rapport_au_sol"] != "0"
                or p["fictif"]
                or p["nature"] not in ROADS
                or line["type"] != "LineString"
            ):
                continue
            seen.add(f["id"])
            xyz = np.asarray(line["coordinates"], dtype=float)
            # Mask IGN's missing-height sentinel before interpolation. Some
            # real road vertices lie below the river datum near underpasses.
            xyz[xyz[:, 2] <= -1000, 2] = np.nan
            xyz = (xyz - [E, N, DATUM]) * [1, -1, 1]
            lengths = np.linalg.norm(np.diff(xyz[:, :2], axis=0), axis=1)
            distance = np.r_[0, np.cumsum(lengths)]
            s = np.arange(0.5, distance[-1], 1.0)
            x, z, y = (np.interp(s, distance, axis) for axis in xyz.T)
            inside = np.hypot(x - CX, z) < 4000
            if inside.any():
                points.append(
                    np.column_stack((x, z, y, s, np.full(len(s), len(names))))[inside]
                )
                names.append(
                    (
                        p["cleabs"],
                        p["nom_voie_ban_gauche"]
                        or p["nom_voie_ban_droite"]
                        or p["nom_collaboratif_gauche"]
                        or "",
                    )
                )
    if not points:
        raise ValueError(f"{DATA} • aucune route, exécuter tools/paris_fetch.py")
    x, z, bd, distance, road = np.concatenate(points).T
    # Pixel centres, not corners. Both axes refer to the same 1 m MNT grid.
    coords = np.array([z + OFFSET[1] - 0.5, x + OFFSET[0] - 0.5])
    mnt = ndi.map_coordinates(raster("MNT") - DATUM, coords, order=1)
    print(
        f"{len(x)} points tous les mètres sur {len(names)} tronçons dans le disque de vol"
    )
    return np.column_stack((x, z)), bd, mnt, distance, road.astype(int), names


def measure(maps, xz):
    # Both maps use the same probe and the same X-sorted rays. Restore the
    # original road order before forming centre and flank triplets.
    order = np.argsort(xz[:, 0])
    payload = struct.pack("=I", len(order)) + xz[order].tobytes()
    with tempfile.TemporaryDirectory(dir=DATA.parent) as tmp:
        probe = Path(tmp) / "ground_probe"
        subprocess.run(
            [
                "c++",
                "-std=c++20",
                "-O3",
                "-I",
                ROOT / "src",
                ROOT / "tools/paris_ground_probe.cpp",
                "-lz",
                "-pthread",
                "-o",
                probe,
            ],
            check=True,
        )
        for path in maps:
            result = subprocess.check_output([probe, path], input=payload)
            values = np.frombuffer(result, dtype="=f8")
            if len(values) != len(order) or not np.isfinite(values).all():
                raise ValueError(f"{path} • relevé incomplet ou secteur absent")
            restored = np.empty_like(values)
            restored[order] = values
            yield restored


def ground_returns(xz):
    """Class 2 height mean, count and spread in each raw 1 m cell."""
    import laspy

    # Coverage of the five Rivoli tiles in paris_lidar.TILES (Lambert-93).
    west, north = 650000, 6864000
    count = np.zeros((2000, 3000), dtype="i4")
    total = np.zeros(count.shape)
    squares = np.zeros(count.shape)

    def cells(x, y):
        col = np.floor(x - west).astype(int)
        row = np.floor(north - y).astype(int)
        inside = (
            (row >= 0) & (row < count.shape[0]) & (col >= 0) & (col < count.shape[1])
        )
        return inside, (row[inside], col[inside])

    for tile, sha in TILES.items():
        path = DATA / "lidar" / f"LHD_FXX_{tile}_PTS_LAMB93_IGN69.copc.laz"
        with path.open("rb") as f:
            if hashlib.file_digest(f, "sha256").hexdigest() != sha:
                raise ValueError(f"{path} • empreinte SHA-256 incorrecte")
        with laspy.open(path) as src:
            for chunk in src.chunk_iterator(1_000_000):
                ground = np.asarray(chunk.classification) == 2
                inside, idx = cells(
                    np.asarray(chunk.x)[ground], np.asarray(chunk.y)[ground]
                )
                h = np.asarray(chunk.z)[ground][inside] - DATUM
                np.add.at(count, idx, 1)
                np.add.at(total, idx, h)
                np.add.at(squares, idx, h * h)

    # Repeated samples in the same 1 m cell use the same reference.
    inside, idx = cells(xz[:, 0] + E, N - xz[:, 1])
    n = count[idx]
    denom = np.maximum(1, n)
    mean = total[idx] / denom
    spread = np.sqrt(np.maximum(0, squares[idx] / denom - mean**2))
    raw = np.full(len(xz), np.nan)
    raw[inside] = np.where((n >= 3) & (spread < 0.08), mean, np.nan)
    print(
        f"{count.sum()} retours de sol classés dans {len(TILES)} dalles IGN vérifiées"
    )
    return raw


def sag(v, radius):
    """Signed centre height above the chord. A constant grade has zero sag."""
    return v - 0.5 * (np.roll(v, radius) + np.roll(v, -radius))


def regular(bd, mnt, distance, road, radius):
    # Reject joins between different streets and discontinuities where an
    # axis leaves and re-enters the flight disk. A slope need not be level.
    valid = (mnt > 0) & (bd > 0) & (bd < 200) & (abs(mnt - bd) <= 1.5)
    ok = valid.copy()
    for step in (radius, -radius):
        ok &= np.roll(valid, step) & (road == np.roll(road, step))
        ok &= abs(distance - np.roll(distance, step) - step) < 1.0e-4
    return ok & (abs(sag(mnt, radius)) < 0.10) & (abs(sag(bd, radius)) < 0.15)


def report(label, valid, before, after, road):
    if not valid.any():
        raise ValueError(f"{label} • aucun témoin")
    a, b = abs(before[valid]), abs(after[valid])
    old, new = a > LIMIT, b > LIMIT
    print(
        f"{label} • {len(a)} témoins • écarts > 0,50 m {old.sum()} → {new.sum()} "
        f"• apparus {(new & ~old).sum()} • écart absolu moyen {a.mean():.4f} → {b.mean():.4f} m"
    )
    segments = road[valid]
    return {
        "test": label,
        "samples": len(a),
        "above_50cm_before": old.sum(),
        "above_50cm_after": new.sum(),
        "removed": (old & ~new).sum(),
        "added": (new & ~old).sum(),
        "segments_above_50cm_before": np.unique(segments[old]).size,
        "segments_above_50cm_after": np.unique(segments[new]).size,
        "mae_before_m": f"{a.mean():.6f}",
        "mae_after_m": f"{b.mean():.6f}",
        "p99_before_m": f"{np.percentile(a, 99):.6f}",
        "p99_after_m": f"{np.percentile(b, 99):.6f}",
    }


def review(path, selected, names, road, xz, mnt, bd, old, new, a, b):
    with path.open("w", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        writer.writerow(
            [
                "road_id",
                "road_name",
                "x",
                "z",
                "mnt_m",
                "bd_m",
                "before_m",
                "after_m",
                "sag_before_m",
                "sag_after_m",
            ]
        )
        for i in np.flatnonzero(selected & ((abs(a) > LIMIT) | (abs(b) > LIMIT))):
            fields = (*xz[i], mnt[i], bd[i], old[i], new[i], a[i], b[i])
            writer.writerow([*names[road[i]], *(f"{v:.6f}" for v in fields)])


def compare(args):
    xz, bd, mnt, distance, road, names = road_samples()
    old, new = measure((args.before, args.after), xz)
    results = []
    for r in (4, 8):
        selected = regular(bd, mnt, distance, road, r)
        a, b = sag(old, r), sag(new, r)
        results.append(report(f"flatboth{r}", selected, a, b, road))
        if args.review and r == 4:
            review(args.review, selected, names, road, xz, mnt, bd, old, new, a, b)
    results.append(report("mnt", mnt > 0, old - mnt, new - mnt, road))
    if args.laz:
        raw = ground_returns(xz)
        good = np.isfinite(raw)
        agree = good & (abs(raw - mnt) < 0.10) & (abs(raw - bd) < 1.5)
        for label, valid in (("raw", good), ("raw+mnt+bd", agree)):
            results.append(report(label, valid, old - raw, new - raw, road))
    if args.output:
        with args.output.open("w", encoding="utf-8", newline="") as out:
            writer = csv.DictWriter(
                out, fieldnames=results[0].keys(), lineterminator="\n"
            )
            writer.writeheader()
            writer.writerows(results)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""Exemple depuis la racine du dépôt

  PYTHONPATH=.work/rivoli/pkg .work/paris/env/bin/python -B tools/paris_ground_check.py \\
    /chemin/avant/metro.iks assets/paris/metro.iks --laz \\
    --output bilan.csv --review profils.csv

Omettre --laz pour un contrôle sans nuages bruts, laspy et lazrs.
Garder les parties .iks.1, .iks.2 et lamps.ikl à côté de chaque metro.iks.
Préparer le cache IGN avec tools/paris_fetch.py. Le test utilise le compilateur
C++20, GLM et zlib, sans GPU. Il contrôle la couche de terrain seule. Les
tabliers de pont et autres ouvrages superposés sont exclus du maillage testé.

flatboth4 et flatboth8 mesurent la hauteur au-dessus de la corde à ±4 et ±8 m,
en valeur absolue. Les profils de référence doivent rester réguliers, avec un
écart à la corde inférieur à 10 cm sur le MNT et 15 cm sur la BD TOPO, et des
hauteurs concordantes à 1,5 m près aux trois points. Le seuil de 50 cm repère
des échantillons, plusieurs pouvant correspondre à un seul défaut.

mnt compare les altitudes à la grille LiDAR. Avec --laz, raw compare le terrain
aux retours classés sol (au moins 3 points par case de 1 m et écart type sous
8 cm). raw+mnt+bd retient les cases où leur moyenne diffère de moins de 10 cm
du MNT et de 1,5 m de la BD TOPO. Les hauteurs sont relatives à la Seine.
""",
    )
    cli.add_argument("before", type=Path, help="fichier metro.iks d’origine")
    cli.add_argument("after", type=Path, help="nouveau fichier metro.iks")
    cli.add_argument(
        "--laz",
        action="store_true",
        help="lire les cinq dalles LiDAR HD de .work/paris/data/lidar avec laspy et lazrs",
    )
    cli.add_argument("--output", type=Path, help="bilan CSV par contrôle")
    cli.add_argument(
        "--review",
        type=Path,
        help="profils flatboth4 dépassant 50 cm avant ou après, en CSV",
    )
    compare(cli.parse_args())
