"""Eastern Paris, using the existing Lambert-93 frame and the native district format.

The extension meets the original archive on X=6144. District order matters.
Everything is baked offline. No network or GIS library is needed by the game.
"""

import argparse
import csv
import json
import math
import struct
import zlib
from collections import defaultdict
from io import BytesIO
from itertools import pairwise
from pathlib import Path

import numpy as np
import shapely as sh
from paris_architecture import ROOT, VERTEX
from paris_fetch import E, N
from paris_halles import Overlay, nearby
from paris_halles_mesh import CLOSE, FAR, MID, Mesh
from paris_pack import DATUM, mesh, projection
from paris_reperes import AREAS, PREVIOUS
from PIL import Image
from scipy import ndimage as ndi
from scipy.spatial import Delaunay

WEST, NORTH, EAST, SOUTH = 6144, -1024, 8192, 2048
# The next tile crosses the Seine outside the flying area. Keep the existing bank intact.
LAND_END = 1792
W, H = EAST - WEST, SOUTH - NORTH
NATION = (7769.94, 1003.74)
SQUARE = sh.box(7677, 911, 7863, 1097)
LAYERS = tuple(s + ".ikh" for s in (*PREVIOUS, *AREAS))
CUSTOM = ("0227880114", "0227881314", "0240748128", "0240748129")


def sections(data, name, region="nation"):
    """Clip precisely after transforming the IGN geometries, including courtyards."""
    seen = set()
    for path in sorted(data.glob(f"{name}-{region}-*.geojson")):
        for feature in json.loads(path.read_bytes())["features"]:
            props = feature["properties"]
            if props["cleabs"] in seen:
                raise ValueError(f"Duplicate {name} feature")
            seen.add(props["cleabs"])
            geo = sh.force_2d(sh.geometry.shape(feature["geometry"]))
            geo = sh.transform(geo, lambda p: np.round((p - [E, N]) * [1, -1], 3))
            yield from ((g, props) for g in sh.get_parts(geo))
    if not seen:
        raise ValueError(f"No {name} features")


def sample(a, x, z, west=WEST):
    return a[
        np.clip(np.asarray(z, dtype=int) - NORTH, 0, H - 1),
        np.clip(np.asarray(x, dtype=int) - west, 0, W - 1),
    ]


def emit(patch, layer, faces):
    if not 0 < len(faces) <= (512 if layer == 3 else 50000):
        raise ValueError("Block out of range")
    patch.replace(patch.next, 0, 0, layer, 0, faces)
    patch.next += 1


def raster(data, kind, columns=(8, 9)):
    return np.block(
        [
            [
                np.fromfile(data / f"{kind}-{i}-{j}", "<f4").reshape(1024, 1024)
                for i in columns
            ]
            for j in [1, 2, 3]
        ]
    )


def write_tiles(path, magic, tiles):
    if len(tiles) != 96 or any(not t for t in tiles):
        raise ValueError("Incomplete east archive")
    path.write_bytes(magic + struct.pack("<96I", *map(len, tiles)) + b"".join(tiles))


def imagery(data, out, first=8):
    colors = np.empty((H, W, 3), np.uint8)
    tiles = [None] * 96
    for j in range(3):
        for i in range(2):
            with Image.open(data / f"rgb-{first + i}-{j + 1}") as img:
                if img.size != (2048, 2048):
                    raise ValueError("Invalid 50 cm ortho")
                colors[j * 1024 : (j + 1) * 1024, i * 1024 : (i + 1) * 1024] = (
                    img.resize((1024, 1024), Image.Resampling.BOX)
                )
                if out is None:
                    continue
                for v in range(4):
                    for u in range(4):
                        encoded = BytesIO()
                        img.crop((512 * u, 512 * v, 512 * (u + 1), 512 * (v + 1))).save(
                            encoded, "JPEG", quality=88
                        )
                        tiles[(4 * j + v) * 8 + 4 * i + u] = encoded.getvalue()
    if out is not None:
        write_tiles(out / "faubourg.ikt", b"IKJ2", tiles)
    return colors


def terrain(patch, ground, colors, previous=None):
    """Use actual packed vertices at the join, never an independent edge interpolation."""
    pads = {}
    if previous is None:
        west = WEST
        for _, layer, _, _, _, q in nearby(ROOT, (6143.99, NORTH, 6144, SOUTH)):
            if layer:
                continue
            v = q["p"].reshape(-1, 3)
            for _, h, z in v[v[:, 0] == WEST]:
                if z in pads and pads[z] != h:
                    raise ValueError("Unwelded western boundary")
                pads[z] = h
    else:
        west = EAST
        pads = {z: sample(previous, EAST, z) for z in range(NORTH, LAND_END + 1, 4)}
    shape = ndi.gaussian_filter(colors.astype("f"), sigma=(3, 3, 0))
    for z in range(NORTH, LAND_END, 128):
        for x in range(west, west + W, 128):
            if x == west:
                edge = [(x, float(v)) for v in sorted(pads) if z <= v <= z + 128]
                if not edge or edge[0][1] != z or edge[-1][1] != z + 128:
                    raise ValueError("Incomplete seam")
            else:
                edge = [(x, v) for v in range(z, z + 129, 4)]
            edge.extend((x + 128, v) for v in range(z, z + 129, 4))
            edge.extend((u, v) for u in range(x + 4, x + 128, 4) for v in (z, z + 128))
            step = 4 if 7424 <= x <= 8064 and 640 <= z <= 1280 else 8
            pts = np.array(
                edge
                + [
                    (u, v)
                    for u in range(x + step, x + 128, step)
                    for v in range(z + step, z + 128, step)
                ],
                float,
            )
            a, b = pts.T
            h = sample(ground, a, b, west)
            if x == west:
                h[a == west] = [pads[v] for v in b[a == west]]
            tri = Delaunay(pts).simplices
            pos = np.column_stack([a, h, b])
            rgb = sample(shape, a, b, west)
            q = (
                mesh(pos[tri], 5 if previous is None else 0, rgb[tri], up=True)
                .view(VERTEX)
                .reshape(-1, 3)
            )
            emit(patch, 0, q)


def vegetation(data, ground, canopy, patch):
    with (data / "les-arbres.csv").open(encoding="utf-8-sig") as f:
        rows = [r for r in csv.DictReader(f, delimiter=";") if r["geo_point_2d"]]
    pos = np.array([[float(k) for k in r["geo_point_2d"].split(",")] for r in rows])
    east, north = projection.transform(pos[:, 1], pos[:, 0])
    from paris_essences import MODELS

    groups = defaultdict(list)
    rng = np.random.default_rng(75011)
    planted = np.zeros((H, W), np.uint8)
    for x, z, row in zip(east - E, N - north, rows):
        if not (WEST <= x < EAST - 21 and NORTH + 21 < z < LAND_END - 21):
            continue
        height = float(row["hauteurenm"] or 0)
        if not 2.5 <= height <= 32:
            height = sample(canopy, x, z)
        if not 2.5 <= height <= 29:
            height = 5
        if math.hypot(x - NATION[0], z - NATION[1]) < 14:
            continue
        idx = int(z - NORTH), int(x - WEST)
        if planted[idx]:
            continue
        planted[idx] = 1
        model = MODELS.get(row["genre"], int(rng.integers(5, 8)))
        groups[int(x // 128), int(z // 128)].append(
            [
                x,
                ground[idx] - 0.29,
                z,
                height * 0.098,
                rng.uniform(0, math.tau),
                *rng.uniform(0.88, 1.10, 3),
                model,
            ]
        )
    for key in sorted(groups):
        emit(patch, 3, np.array(groups[key], "<f4"))
    print("Paris Data, trees", int(planted.sum()))
    return ndi.maximum_filter(planted, 5)


def roads(data, out, occupied, trees):
    """Same signed distance, lane normal and marking fade as streets.iks."""
    field = np.zeros((H, W, 4), np.uint8)
    for line, p in sections(data, "troncon_de_route"):
        if (
            p["position_par_rapport_au_sol"] != "0"
            or p["fictif"]
            or p["nature"]
            not in (
                "Route à 1 chaussée",
                "Route à 2 chaussées",
                "Rond-point",
                "Bretelle",
            )
        ):
            continue
        r = np.clip((p["largeur_de_chaussee"] or 5) * 0.5, 1.8, 14)
        centres = sh.get_coordinates(line) - [WEST + 0.5, NORTH + 0.5]
        for a, b in pairwise(centres):
            x, z = np.maximum(0, (np.minimum(a, b) - r - 4).astype(int))
            xx, zz = np.minimum([W, H], (np.maximum(a, b) + r + 5).astype(int))
            if xx <= x or zz <= z:
                continue
            u, v = b - a
            l2 = u * u + v * v
            if l2 < 0.09:
                continue
            j, i = np.ogrid[z:zz, x:xx]
            dx, dz = i - a[0], j - a[1]
            t = np.clip((dx * u + dz * v) / l2, 0, 1)
            px, pz = dx - u * t, dz - v * t
            tile = field[z:zz, x:xx]
            value = np.clip(64 + 16 * (r - np.hypot(px, pz)), 0, 255)
            take = value > tile[:, :, 0]
            tile[:, :, 0][take] = value[take]
            tile[:, :, 1][take] = np.clip(128 + 16 * px[take], 0, 255)
            tile[:, :, 2][take] = np.clip(128 + 16 * pz[take], 0, 255)
            tile[:, :, 3][take] = np.clip(
                255 * np.minimum(t, 1 - t)[take] * math.sqrt(l2) / 3, 0, 255
            )
    border = field[:, :, 0] < 43
    field[:, :, 1][border] = (
        ndi.gaussian_filter(occupied.astype("f"), 1.8)[border] * 220
    )
    field[:, :, 2][border] = ndi.gaussian_filter(trees.astype("f"), 1.5)[border] * 190
    field[:, :, 1:3] &= 252
    field[:, :, 3] &= 248
    write_tiles(
        out / "faubourg.iks",
        b"IKR2",
        [
            zlib.compress(field[j : j + 256, i : i + 256].tobytes(), 6)
            for j in range(0, H, 256)
            for i in range(0, W, 256)
        ],
    )
    print("Road pixels", int((field[:, :, 0] > 64).sum()))


def facade(g, a, b, low, eave, floors):
    """Overhanging stone cornices and ironwork on the outward radial facades."""
    from paris_halles_mesh import IRON, LIME, STONE, plane

    wall, length = plane(a, b)
    if length < 5 or length > 65 or floors < 3:
        return
    g.beam(
        wall(0.02, eave - 0.15, 0.08),
        wall(length - 0.02, eave - 0.15, 0.08),
        0.34,
        STONE,
        MID,
        0.25,
        True,
    )
    h = (eave - low) / floors
    for level in sorted({2, floors - 1}):
        if level >= floors:
            continue
        y = low + level * h
        g.beam(
            wall(0.28, y, 0.37),
            wall(length - 0.28, y, 0.37),
            0.81,
            LIME,
            MID,
            0.17,
            True,
        )
        for z in (0.19, 0.88, 1.02):
            g.beam(
                wall(0.32, y + z, 0.72),
                wall(length - 0.32, y + z, 0.72),
                0.048,
                IRON,
                CLOSE,
            )
        for j, t in enumerate(
            np.linspace(0.32, length - 0.32, max(3, round(length / 0.31)))
        ):
            g.beam(
                wall(t, y + 0.064, 0.72),
                wall(t, y + 1.02, 0.72),
                0.048 if j % 5 == 0 else 0.025,
                IRON,
                CLOSE,
            )
        for t in (0.32, length - 0.32):
            g.beam(wall(t, y + 1, 0.72), wall(t, y + 1, 0), 0.044, IRON, CLOSE)


def buildings(data, ground, canopy, patch, skyline=False):
    from paris_fronts import MODULE, WALL, profile
    from PIL import ImageDraw

    occupancy = Image.new("L", (W, H))
    brush = ImageDraw.Draw(occupancy)
    west = EAST if skyline else WEST
    ext = sh.box(west if skyline else WEST - 60, NORTH, west + W, LAND_END)
    batches = defaultdict(list)
    rng = np.random.default_rng(75012)
    stats = defaultdict(int)
    trim = Mesh(lambda p: p)
    for outline, props in sections(
        data, "batiment", "vincennes" if skyline else "nation"
    ):
        if (
            outline.geom_type != "Polygon"
            or not outline.is_valid
            or outline.area < 12
            or props["etat_de_l_objet"] != "En service"
            or props["cleabs"].endswith(CUSTOM)
        ):
            continue
        x, z = outline.centroid.coords[0]
        if skyline:
            if outline.bounds[2] <= west:
                continue
        elif x <= WEST + 12:
            continue  # same centre rule as paris_pack.buildings
        for g in sh.get_parts(outline.intersection(ext)):
            if g.geom_type != "Polygon" or g.area < 14:
                continue
            d = math.hypot(x - NATION[0], z - NATION[1])
            precise = not skyline and d < 305
            g = sh.orient_polygons(
                g.simplify(0.18 if precise else 0.36), exterior_cw=True
            )
            if g.is_empty or not g.is_valid:
                continue
            contour = np.array(g.exterior.coords)[:-1]
            brush.polygon([tuple(t) for t in contour - [west, NORTH]], 1)
            for hole in g.interiors:
                brush.polygon(
                    [tuple(t) for t in np.array(hole.coords) - [west, NORTH]], 0
                )
            h = sample(ground, *contour.T, west)
            base = float(np.median(h))
            height = props["hauteur"] or 0
            if height < 1.6:
                height = float(np.clip(sample(canopy, x, z, west), 3, 34))
            style, finish = profile(props, stats)
            rise = (
                0
                if x > 9024
                or height < 8
                or g.area < 44
                or ("4" in finish and not finish & {"1", "2", "3"})
                else min(3.2, height * 0.16)
            )
            top = base + height
            upper = g.buffer(-min(1.86, 0.68 * rise), join_style="mitre") if rise else g
            if upper.is_empty or not upper.is_valid:
                upper = g
                rise = 0
            eave = top - rise
            floor = props["nombre_d_etages"] or 1
            floor -= int(rise > 2.3)
            if floor <= 0 or not 2.3 * floor <= eave - base <= 4.7 * floor:
                floor = max(1, round((eave - base) / 3.2))
            wall = np.array(WALL.get(style, [216, 204, 182])) + rng.integers(-10, 10)
            metal = (
                (159, 103, 79)
                if "1" in finish
                else (88, 98, 115)
                if "2" in finish
                else (130, 135, 140)
            )
            mat = 1 if "1" in finish else 2 if "2" in finish else 0
            geo = Mesh(lambda p: p)
            bottom = min(float(h.min()) - 1.42, eave - 0.4)
            for ring in [g.exterior, *g.interiors]:
                for a, b in pairwise(ring.coords):
                    L = math.dist(a, b)
                    if L < 0.015:
                        continue
                    if (
                        a[0] == b[0] == EAST
                        and outline.bounds[0] < EAST < outline.bounds[2]
                    ):
                        continue
                    n = max(1, round(L / MODULE[style]))
                    v0 = (bottom - base) * floor / (eave - base)
                    frontage = (
                        precise
                        and 100 < d < 182
                        and math.dist(np.mean([a, b], axis=0), NATION) < d
                    )
                    geo.quad(
                        (*a, bottom),
                        (*b, bottom),
                        (*b, eave),
                        (*a, eave),
                        (
                            15,
                            wall,
                            style
                            + (
                                16
                                if frontage
                                or props["usage_1"] == "Commercial et services"
                                else 0
                            ),
                        ),
                        FAR,
                        ((0, v0), (n, v0), (n, floor), (0, floor)),
                    )
                    if frontage:
                        facade(trim, a, b, base, eave, floor)
            if rise:
                ramp = g.difference(upper)
                tr = sh.get_parts(sh.constrained_delaunay_triangles(ramp))
                coords = sh.get_coordinates(tr)
                ys = np.where(
                    sh.distance(sh.points(coords), g.boundary) < 0.001, eave, top
                )
                for tri in np.column_stack((coords, ys)).reshape(-1, 4, 3)[:, :3]:
                    geo.tri(*tri, (10, metal, mat), uv=tri[:, :2] % 32)
            geo.slab(upper, top, (10, metal, mat))
            for _, _, q in geo.emit():
                batches[int(x // 128), int(z // 128)].append(q)
            if precise and rise and g.area > 91:
                pt = upper.representative_point()
                trim.box(
                    pt.x - 0.62,
                    pt.y - 0.34,
                    pt.x + 0.62,
                    pt.y + 0.34,
                    top - 0.12,
                    top + 0.93,
                    (21, (190, 169, 141)),
                    MID,
                )
                for k in (-0.41, 0, 0.41):
                    trim.post(
                        (pt.x + k, pt.y),
                        0.134,
                        top + 0.93,
                        top + 1.39,
                        (0, (146, 78, 56)),
                        CLOSE,
                    )
    for key in sorted(batches):
        emit(patch, 1, np.concatenate(batches[key]))
    patch.add(trim)
    print("Plots", dict(stats), flush=True)
    return np.asarray(occupancy)


def ground_model(data, columns=(8, 9)):
    return ndi.gaussian_filter(
        np.clip(raster(data, "MNT", columns) - DATUM, 1, 135), 1.2
    )


def main(data, out):
    patch = Overlay(ROOT, LAYERS)
    colors = imagery(data, out)
    ground = ground_model(data)
    canopy = raster(data, "MNH")
    terrain(patch, ground, colors)
    print("128 m tiles", len(patch.records), flush=True)
    occupancy = buildings(data, ground, canopy, patch)
    trees = vegetation(data, ground, canopy, patch)
    roads(data, out, occupancy, trees)
    patch.save(out / "faubourg.ikh")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, required=True)
    parser.add_argument("--out", type=Path, default=ROOT)
    args = parser.parse_args()
    main(args.data, args.out)
