"""Cook a self-contained IKP2 + seekable IKS3. Run paris_fetch.py first.

All distances in metres. Local XYZ = Lambert-93 east, elevation above
the Seine, south. Geographic inputs are read only at build time.
"""

import argparse
import csv
import gzip
import itertools
import json
import struct
import zlib
from collections import defaultdict
from pathlib import Path

import mapbox_earcut
import numpy as np
import paris_bastille
import paris_bridge_levels as bridge_levels
import paris_essences
import paris_fronts as facade
import paris_grenelle as grenelle
import paris_guerites as guerites
import paris_invalides as invalides
import paris_lidar as lidar
import paris_linois as linois
import paris_monuments as heritage
import paris_passages as passages
import paris_pont
import paris_relief as relief
import paris_repairs as repairs
import paris_trocadero as trocadero
import paris_vendome as vendome
import rasterio
import shapely as sh
from affine import Affine
from paris_fetch import CX, DATA, ROOT, TILES, E, N, R
from paris_models import local, projection, triangles
from rasterio.features import rasterize
from scipy import ndimage as ndi
from scipy.spatial import ConvexHull, Delaunay
from shapely.geometry import shape

OUT = ROOT / "assets/paris"
OUT.mkdir(exist_ok=True)
W = R * 2
OFFSET = np.array([R - CX, R])
DATUM = 26.9
rng = np.random.default_rng(75007)
vertex = np.dtype(
    [
        ("pos", "<f4", 3),
        ("n", "i1", 3),
        ("id", "u1"),
        ("rgb", "u1", 3),
        ("params", "u1"),
        ("uv", "<f2", 2),
    ]
)
assert vertex.itemsize == 24
quad = [0, 1, 2, 0, 2, 3]


def mesh(xyz, kind, color, uv=None, params=0, up=False):
    a = np.asarray(xyz, dtype=np.float32).reshape(-1, 3, 3)
    v = np.zeros(a.shape[:2], dtype=vertex)
    n = np.cross(a[:, 1] - a[:, 0], a[:, 2] - a[:, 0])
    length = np.linalg.norm(n, axis=1)
    if up:
        n[n[:, 1] < 0] *= -1
    v["pos"] = a
    v["n"] = np.round(n * (127 / np.maximum(length, 1.0e-10))[:, None])[:, None]
    v["id"], v["rgb"], v["params"] = kind, np.clip(color, 0, 255), params
    if uv is not None:
        v["uv"] = np.array(uv).reshape(-1, 3, 2)
    return v[length > 1.0e-8].ravel()


def boxes(centers, sizes, colors, kinds, headings=None):
    """Oriented cuboids. The longitudinal axis follows the heading."""
    corners = (
        np.array(
            [
                [-1, -1, -1],
                [1, -1, -1],
                [1, -1, 1],
                [-1, -1, 1],
                [-1, 1, -1],
                [1, 1, -1],
                [1, 1, 1],
                [-1, 1, 1],
            ]
        )
        * 0.5
    )
    faces = np.array(
        [
            [0, 1, 2, 3],
            [7, 6, 5, 4],
            [4, 5, 1, 0],
            [5, 6, 2, 1],
            [6, 7, 3, 2],
            [7, 4, 0, 3],
        ]
    )[:, quad]
    p = corners[None] * np.asarray(sizes)[:, None]
    if headings is not None:
        x, z = np.asarray(headings).T[:, :, None]
        u, v = p[:, :, 0].copy(), p[:, :, 2].copy()
        p[:, :, 0], p[:, :, 2] = z * u + x * v, -x * u + z * v
    p += np.asarray(centers)[:, None]
    return mesh(
        p[:, faces.ravel()],
        np.repeat(kinds, 12)[:, None],
        np.repeat(colors, 12, axis=0)[:, None],
    )


def vec(name):
    seen = set()
    for file in sorted(DATA.glob(f"{name}-*.geojson")):
        for f in json.loads(file.read_bytes())["features"]:
            if f["id"] in seen:
                continue
            seen.add(f["id"])
            geo = sh.force_2d(shape(f["geometry"]))
            geo = sh.transform(geo, lambda p: (p - [E, N]) * [1, -1])
            yield geo, f["properties"]


def raster(kind):
    return np.block(
        [
            [
                np.fromfile(DATA / f"{kind}-{i}-{j - 2}", "<f4").reshape(1024, 1024)
                for i in TILES
            ]
            for j in TILES
        ]
    )


def ortho():
    # Resample the geographic ground layer at the same cell centres as the DSM.
    atlas = np.empty((W, W, 3), "u1")
    for j in TILES:
        for i in TILES:
            with rasterio.open(DATA / f"rgb-{i}-{j - 2}") as src:
                assert src.width == src.height == 2048
                a = src.read(
                    out_shape=(3, 1024, 1024),
                    resampling=rasterio.enums.Resampling.average,
                )
                atlas[j * 1024 : (j + 1) * 1024, i * 1024 : (i + 1) * 1024] = (
                    a.transpose(1, 2, 0)
                )
    return atlas


def sample(a, p):
    x, z = np.clip(np.floor(np.asarray(p) + OFFSET).astype(int), 0, W - 1).T
    return a[z, x]


def mask(shapes):
    return rasterize(
        shapes, (W, W), transform=Affine.translation(CX - R, -R), dtype="uint8"
    ).astype(bool)


def xyz(xz, y):
    return np.column_stack((xz[:, 0], y + np.zeros(len(xz)), xz[:, 1]))


def sectors(layer, v):
    if not len(v):
        return
    t = v.reshape(-1, 3)
    coords = np.floor(t["pos"].mean(axis=1)[:, [0, 2]] / 128).astype(int)
    key = coords[:, 0] * 100 + coords[:, 1]
    order = np.argsort(key, kind="stable")
    for group in np.split(order, np.where(np.diff(key[order]) != 0)[0] + 1):
        for start in range(0, len(group), 16000):
            yield block(layer, t[group[start : start + 16000]].ravel())


def block(layer, v):
    if layer == 3:
        p = v[:, :3]
        lo, hi = p.min(0) - [20, 2, 20], p.max(0) + [20, 42, 20]
        n = len(v)
    else:
        p = v["pos"]
        lo, hi = p.min(0), p.max(0)
        n = len(v) // 3
    packed = zlib.compress(v.tobytes(), 4)
    return struct.pack("<3I6f", layer, n, len(packed), *lo, *hi), packed


def terrain(ground, river, road):
    # A shared edge grid prevents cracks. Double lines on both sides of the
    # river give the masonry embankments a steep lip, even on the islands.
    shore = sh.segmentize(river.boundary, 2.8)
    pts = []
    for line in sh.get_parts(shore):
        q = sh.get_coordinates(line)
        if len(q) < 3:
            continue
        a = q[1:] - np.roll(q[:-1], 1, axis=0)
        n = (
            a[:, [1, 0]]
            * [1, -1]
            / np.maximum(0.001, np.linalg.norm(a, axis=1)[:, None])
        )
        pts.extend([q[:-1] + n * 0.22, q[:-1] - n * 0.22])
    edge = np.vstack(pts)
    sh.prepare(river)
    # Extra terrain samples at slope breaks, with shared shading normals.
    dz, dx = np.gradient(ndi.gaussian_filter(ground, 1.35))
    heights, keep = relief.nodes(ground, road)
    # Anchor the dry side of the quay. Never interpolate from an underwater
    # vertex across a tile boundary onto a flat road just behind the lip.
    col, row = np.rint(edge + OFFSET).astype(int).T
    for dz0 in range(-2, 3):
        for dx0 in range(-2, 3):
            keep[np.clip(row + dz0, 0, W), np.clip(col + dx0, 0, W)] = True
    print("Terrain nodes", keep.sum())
    for z in range(-R, R, 128):
        for x in range(CX - R, CX + R, 128):
            bank = edge[
                (edge[:, 0] > x)
                & (edge[:, 0] < x + 128)
                & (edge[:, 1] > z)
                & (edge[:, 1] < z + 128)
            ]
            i, j = OFFSET + [x, z]
            gz, gx = np.nonzero(keep[j : j + 129, i : i + 129])
            p = np.column_stack((gx + x, gz + z))
            h = heights[gz + j, gx + i]
            if len(bank):
                p = np.vstack([p, bank])
                h = np.concatenate((h, sample(ground, bank)))
            h[sh.contains_xy(river, *p.T)] = -2.6
            idx = Delaunay(p).simplices
            pos = xyz(p, h)[idx]
            pos = pos[pos[:, :, 1].max(1) > 0]
            if len(pos):
                v = mesh(pos, 5, [175, 170, 155], up=True)
                xy = v["pos"][:, [0, 2]]
                slope = np.stack([-sample(dx, xy), np.ones(len(v)), -sample(dz, xy)], 1)
                soft = slope / np.linalg.norm(slope, axis=1)[:, None]
                wall = v["n"][:, 1] < 82
                v["n"][~wall] = np.round(soft[~wall] * 127)
                v["id"][wall] = 20
                if len(bank):
                    repairs.quay_normals(v, wall)
                yield block(0, v)


def fitted(name, lod, ground):
    spec = json.loads((DATA / (name + ".json")).read_bytes())
    x, z = np.rint(local(*spec["origin"]) + OFFSET).astype(int)
    # A robust plaza height even over underground car park entrances.
    floor = np.median(ground[z - 30 : z + 30, x - 30 : x + 30])
    if name in repairs.ENTRANCES:
        floor = repairs.ENTRANCES[name][-1]
    pieces = []
    for material, color, t in triangles(name, lod):
        kind = 8
        pos = t.reshape(-1, 3)
        p = pos[:, [0, 2]]
        y = pos[:, 1]
        if name == "paris-pont-neuf":
            t = paris_pont.fit(material, t, spec)
        elif name == "paris-pont-concorde":
            bridge_levels.concorde(t, spec, material)
        elif name.startswith("paris-pont"):
            # GLBs descend to their local zero at both bank anchors. Refit
            # those apron ramps, keeping the cross section over the water.
            a, b = (local(*spec["centerline"][i]) for i in (0, -1))
            length = np.linalg.norm(b - a)
            s = (p - a) @ ((b - a) / length)
            margin = np.minimum(s, length - s)
            lift = 1.65 if "iena" in name else 1.32 if "bir-" in name else 0.45
            target = spec["deckHeightM"]
            ramp = np.clip(margin / 14, 0, 1)
            y += target * (1 - ramp * ramp * (3 - 2 * ramp)) + lift * np.clip(
                (y + 1) / 2, 0, 1
            )
            y[(margin > 15) & (y < 0.85)] -= 1.5
        elif name == "palais-de-chaillot":
            t = trocadero.palace(material, t)
            if t is None:
                continue
            if material == "stone":
                kind = 21
            elif material == "roof":
                kind = 22
        elif name == "pont-de-l-alma":
            y += 8.0
            y[y < 0.3] -= 1
        elif name == "pont-mirabeau":
            y += 0.45
            y[y < 0.49] -= 0.68
        elif name == "opera-bastille" and material in ("base", "bronze", "lamp"):
            # Only these three primitives belong to the separate column.
            # Extend the bottom course below the depression in the terrain.
            foundation = y < 0.1
            y += paris_bastille.july_datum(ground, OFFSET)
            y[foundation] -= 2.0
            if material == "lamp":
                # The winged figure and the shaft lettering are gilded.
                material = "gold"
        elif name == "paris-tour-eiffel":
            y += 6.96
            if material in ("iron", "trim"):
                kind = 17
        elif name == "paris-arc-de-triomphe":
            y += 31.7
        elif name == "paris-invalides":
            y += 11.45
        else:
            if name == "pont-royal":
                y += 7.24
            else:
                y += floor - 0.08
                # Extend only low foundation vertices into uneven terrain.
                base = y < floor + 0.1
                y[base] = np.minimum(y[base], sample(ground, p[base]) - 0.09)
                if material in (
                    "stone",
                    "stoneDark",
                    "granite",
                    "steps",
                    "masonry",
                    "relief",
                ):
                    kind = 21
                if material in ("slate", "roof", "copper", "patina"):
                    kind = 22
        if material in ("paint", "lamp", "gold", "gilt"):
            kind = 14 if material == "lamp" else 18
        if material in ("glass", "glazing", "window", "roofLight"):
            kind = 19
        if material == "glazing" and name == "paris-louvre":
            kind = 25
        if material == "glow":
            kind = 14
        if material in ("asphalt", "setts", "walkway"):
            kind = 23
        if name == "place-de-la-concorde-obelisk" and material == "water":
            kind = 29
        kind, color, style = heritage.finish(name, material, kind, color)
        pieces.append(mesh(t, kind, color, params=style))
    return np.concatenate(pieces)


def landmarks(ground, canopy):
    # Project actual roof faces. A rectangular exclusion would bulldoze the
    # Louvre courtyards, adjacent buildings and even parts of Rue de Rivoli.
    footprints = np.zeros((W, W), bool)
    pairs = []
    for f in sorted(DATA.glob("*.json")):
        near, far = fitted(f.stem, "near", ground), fitted(f.stem, "far", ground)
        assert len(near) >= len(far) > 0
        print(f.stem, len(near) // 3, len(far) // 3)
        pairs.append((near, far))
        if f.stem.startswith(("paris-pont-", "pont-")) or f.stem in (
            "paris-tour-eiffel",
            "palais-de-chaillot",
            "place-de-la-concorde-obelisk",
            "paris-arc-de-triomphe",
        ):
            continue
        coords = far["pos"].reshape(-1, 3, 3)[:, :, [0, 2]] + OFFSET
        a, b = coords[:, 1] - coords[:, 0], coords[:, 2] - coords[:, 0]
        coords = coords[np.abs(a[:, 0] * b[:, 1] - a[:, 1] * b[:, 0]) > 0.15]
        left, top = np.floor(coords.min((0, 1))).astype(int) - 9
        right, bottom = np.ceil(coords.max((0, 1))).astype(int) + 9
        tile = rasterize(
            sh.polygons(coords),
            (bottom - top, right - left),
            transform=Affine.translation(left, top),
            all_touched=True,
            dtype="uint8",
        )
        footprints[top:bottom, left:right] |= ndi.binary_dilation(
            ndi.binary_fill_holes(ndi.binary_closing(tile, iterations=2))
            if f.stem != "paris-louvre"
            else ndi.binary_closing(tile, iterations=2),
            iterations=2,
        )
        if f.stem == "paris-invalides":
            # The original footprint already suppresses the nave. Appending
            # after masking preserves the two neighbouring service wings.
            pairs[-1] = tuple(
                np.concatenate((model, invalides.nave(mesh, boxes, lod)))
                for model, lod in zip((near, far), ("near", "far"))
            )
    # The cadastral data also describes individual buttresses and temporary
    # structures, some set several metres away from the simplified GLBs.
    # Mask those fragments only within surveyed courtyards and church grounds.
    for x, z, angle, w, d in [
        (3374, -436, 0.35779, 216, 94),
        (4392, 474, 0.4641, 72, 37),
        (3079, -1664, 0.181, 47, 77),
    ]:
        xx, zz = np.rint([x, z] + OFFSET).astype(int)
        r = int(np.hypot(w, d)) + 1
        j, i = np.mgrid[-r:r, -r:r]
        u = i * np.cos(angle) + j * np.sin(angle)
        v = j * np.cos(angle) - i * np.sin(angle)
        footprints[zz - r : zz + r, xx - r : xx + r] |= (abs(u) < w) & (abs(v) < d)
    # Keep the exclusion mask stable for the separately packed city. Both
    # visible LODs and the resident collision mesh receive the survey fit.
    terrain = raster("MNT") - DATUM
    heritage.bake(pairs, terrain, terrain + canopy, OFFSET, DATUM, OUT, mesh)
    # Preserve the legacy atlas' projection, but replace both level-zero
    # meshes before serialising the shared draw and collision archive.
    from paris_beaubourg import update_manifest, controls
    from paris_pompidou import model

    pairs[0], _ = model(controls()["museum"])
    update_manifest(OUT, OUT, pairs[0])
    # IKP2 appends a draw-only proxy per cell after the resident BVH source.
    with gzip.open(ROOT / "assets/perth/quay.ikp", "rb") as src:
        src.seek(-2048 * 512 * 3, 2)
        sky = src.read()
    with gzip.GzipFile(str(OUT / "seine.ikp"), "wb", compresslevel=5, mtime=0) as out:
        out.write(
            struct.pack("<4sII", b"IKP2", len(pairs), sum(len(a) for a, b in pairs))
        )
        for a, b in pairs:
            out.write(struct.pack("<4I", len(b), len(a), len(a), len(a)))
        for group in zip(*pairs):
            for v in group:
                out.write(v.tobytes())
        out.write(sky)
    return footprints


def street_front(wall, base, top, bottom):
    """Build the front of a single surveyed property, including solid arcade soffits."""
    a, b = np.array(wall["edge"])
    width = np.linalg.norm(b - a)
    t = (b - a) / width
    inward = t[::-1] * [1, -1]
    arcade = wall["gallery"]
    plinth = base + (7.12 if arcade else 3.93)
    count = max(1, round(width / (3.66 if arcade else 3.08)))
    pitch = width / count
    stone = [210, 195, 170] if arcade else [200, 189, 169]
    trim = [224, 212, 191]
    iron = [47, 50, 51]
    parts = []
    solids = []

    def point(u, y, d=0):
        x, z = a + t * u + inward * d
        return [x, y, z]

    def solid(u, y, d, w, h, depth, tint=stone, kind=8):
        solids.append((point(u, y, d), [depth, h, w], tint, kind, t))

    def face(corners, material=8, color=stone, st=None, index=0):
        uv = None if st is None else np.asarray(st)[quad]
        parts.append(mesh(np.asarray(corners)[quad], material, color, uv, index))

    def panel(left, right, y, h, d, bays):
        # Recessed shops are authored independently from the photographs.
        face(
            [
                point(left, y, d),
                point(right, y, d),
                point(right, h, d),
                point(left, h, d),
            ],
            15,
            stone,
            [
                [0, (y - base) / (h - base)],
                [bays, (y - base) / (h - base)],
                [bays, 1],
                [0, 1],
            ],
            17,
        )

    assert top > plinth + 1
    for j, view in enumerate(wall["views"]):
        l, r = np.array(view["span"])
        start, end = (l - a) @ t, (r - a) @ t
        face(
            [
                point(start, plinth),
                point(end, plinth),
                point(end, top),
                point(start, top),
            ],
            26,
            stone,
            [[0, 1], [1, 1], [1, 0], [0, 0]],
            wall["first"] + j,
        )
    for y, depth, height in [
        (plinth, 0.54, 0.24),
        (top, 0.42, 0.18),
        (top - 0.23, 0.25, 0.12),
    ]:
        solid(width * 0.5, y, -depth * 0.38, width, height, depth, trim)
    if not arcade:
        panel(0, width, bottom, plinth, 0, count)
    else:
        # Open each arch physically. Wall segments at property boundaries
        # and a recessed shopfront close the limits of each covered passage.
        back = 3.82
        spring = base + 4.05
        radius = pitch * 0.5 - 0.395
        panel(0, width, bottom, base + 5.33, back, count)
        solid(width * 0.5, base + 6.05, back, width, 1.52, 0.23)
        solid(width * 0.5, plinth - 0.20, back * 0.5, width, 0.38, back)
        # A narrow downpipe covers each party joint. Horizontal mouldings
        # and lamp frames catch the low sun without another window stencil.
        solid(
            0.05,
            (plinth + top) * 0.5,
            -0.076,
            0.105,
            top - plinth,
            0.119,
            [93, 88, 78],
            0,
        )
        for y in np.arange(plinth + 0.35, top - 0.24, 2.4):
            solid(0.05, y, -0.079, 0.157, 0.062, 0.157, iron, 0)
        solid(width * 0.5, plinth + 5.25, -0.086, width, 0.125, 0.19, trim)
        solid(width * 0.5, plinth + 0.21, -0.19, width, 0.13, 0.55, stone)
        for u, opened in zip((0, width), wall["open"], strict=True):
            if opened:
                continue
            face(
                [
                    point(u, bottom),
                    point(u, bottom, back),
                    point(u, plinth, back),
                    point(u, plinth),
                ]
            )
        for k in range(count + 1):
            u = k * pitch
            solid(u, (bottom + spring) * 0.5, 0.51, 0.79, spring - bottom, 1.06)
            solid(u, base + 0.24, 0.51, 0.93, 0.49, 1.18)
            solid(u, spring - 0.20, 0.51, 0.92, 0.16, 1.16, trim)
            solid(u, spring - 0.04, 0.51, 1.02, 0.16, 1.25, trim)
            solid(u, (spring + plinth) * 0.5, 0.51, 0.79, plinth - spring, 1.02)
        angles = np.linspace(0, np.pi, 17)
        curve = np.array([np.cos(angles), np.sin(angles)]).T
        for k in range(count):
            u = pitch * (k + 0.5)
            path = curve * radius + [u, spring]
            rim = curve * (radius + 0.18) + [u, spring]
            for j, ((l, h), (r, y)) in enumerate(itertools.pairwise(path)):
                face([point(l, h), point(r, y), point(r, plinth), point(l, plinth)])
                face(
                    [
                        point(l, h, 1.02),
                        point(r, y, 1.02),
                        point(r, plinth, 1.02),
                        point(l, plinth, 1.02),
                    ]
                )
                face(
                    [point(l, h), point(r, y), point(r, y, 1.02), point(l, h, 1.02)],
                    8,
                    [169, 155, 134],
                )
                face(
                    [
                        point(l, h, -0.052),
                        point(r, y, -0.052),
                        point(*rim[j + 1], -0.052),
                        point(*rim[j], -0.052),
                    ],
                    8,
                    trim if j % 2 else stone,
                )
            crown = spring + radius
            solid(u, crown + 0.11, -0.06, 0.29, 0.45, 0.17, trim)
            solid(u, crown - 0.31, 0.42, 0.045, 0.63, 0.045, iron, 0)
            solid(u, crown - 0.74, 0.42, 0.23, 0.31, 0.23, [238, 188, 109], 14)
            for y in (crown - 0.916, crown - 0.559):
                solid(u, y, 0.42, 0.31, 0.053, 0.31, iron, 0)
            for x in (-0.122, 0.122):
                for z in (0.298, 0.542):
                    solid(u + x, crown - 0.74, z, 0.024, 0.33, 0.024, iron, 0)
            solid(u, crown - 0.50, 0.42, 0.19, 0.085, 0.19, iron, 0)
            solid(u, crown - 0.994, 0.42, 0.072, 0.118, 0.072, iron, 0)
            for s in (-0.39, -0.23, -0.08, 0.08, 0.23, 0.39):
                solid(u + pitch * s, plinth - 0.25, -0.16, 0.19, 0.31, 0.46)
    parts.append(boxes(*zip(*solids)))
    return np.concatenate(parts)


def street_details(batches, occupied, ground):
    """Identify party walls and snap authorised terraces to one exposed segment."""
    candidates = []
    for group, batch in enumerate(batches):
        faces = batch.reshape(-1, 6)
        indices = np.flatnonzero(faces["id"][:, 0] == 15)
        a, b = faces["pos"][indices, :2][:, :, [0, 2]].transpose(1, 0, 2)
        length = np.linalg.norm(b - a, axis=1)
        n = (b - a)[:, ::-1] * [1, -1] / np.maximum(0.001, length[:, None])
        mid = (a + b) * 0.5
        plus = sample(occupied, mid + n * 1.35)
        minus = sample(occupied, mid - n * 1.35)
        faces["id"][indices[(plus & minus) | (length < 1.46)]] = 27
        keep = (plus != minus) & (length >= 4.2) & (length < 74)
        normal = n[keep] * np.where(plus[keep, None], -1, 1)
        candidates.append(
            np.column_stack(
                [np.full(keep.sum(), group), indices[keep], a[keep], b[keep], normal]
            )
        )
    data = np.concatenate(candidates)
    terraces = [
        (p, props)
        for p, props in inventory("terrasses-autorisations")
        if "TERRASSE" in props["typologie"] or "ETALAGE" in props["typologie"]
    ]
    pts = np.array([p for p, _ in terraces])
    tree = sh.STRtree(sh.linestrings(data[:, 2:6].reshape(-1, 2, 2)))
    pairs, dist = tree.query_nearest(
        sh.points(pts), max_distance=9, return_distance=True, all_matches=False
    )
    used = set()
    awnings = []
    curtains = []
    for k in np.argsort(dist, kind="stable"):
        idx, seg = pairs[:, k]
        if seg in used:
            continue
        row = data[seg]
        a, b, n = row[2:4], row[4:6], row[6:8]
        point, props = terraces[idx]
        if (point - a) @ n < -0.75:
            continue
        used.add(seg)
        face = batches[int(row[0])].reshape(-1, 6)[int(row[1])]
        face["params"] |= 16
        length = np.linalg.norm(b - a)
        width = min(length - 0.46, 9.5, max(2.8, float(props["longueur"] or 3.4)))
        axis = (b - a) / length
        u = np.clip((point - a) @ axis, width * 0.5 + 0.17, length - width * 0.5 - 0.17)
        mid = a + u * axis
        floor = sample(ground, mid)
        if face["pos"][2, 1] < floor + 5 or sample(occupied, mid + 1.6 * n):
            continue
        x, y = mid - axis * (width * 0.5), mid + axis * (width * 0.5)
        reach = np.clip(float(props["largeur"] or 1.1), 1.1, 2.1)
        edge = n * reach
        main = face["pos"][2, 1] - floor
        h = floor + np.clip(main / float(face["uv"][2, 1]), 2.95, 3.8) - 0.12

        def strip(p, q, z):
            return [[p[0], z, p[1]], [q[0], z, q[1]]]

        front = strip(y + edge, x + edge, h - 0.47)
        awnings.append(strip(x, y, h) + front)
        curtains.append(front[::-1] + strip(y + edge, x + edge, h - 0.74))
    print(
        "Paris Data",
        len(terraces),
        "permits",
        len(used),
        "storefronts",
        len(awnings),
        "awnings",
    )
    if awnings:
        st = np.zeros((len(awnings), 4, 2))
        st[:, 1:3, 0] = np.linalg.norm(
            np.array(awnings)[:, 0] - np.array(awnings)[:, 1], axis=1
        )[:, None]
        st[:, 2:, 1] = 1
        colors = np.array(
            [
                [131, 39, 35],
                [176, 60, 45],
                [36, 74, 66],
                [36, 54, 76],
                [195, 177, 142],
                [75, 61, 52],
            ]
        )
        ids = np.floor(np.array(awnings)[:, 0, 0] * 3.7).astype(int) % len(colors)
        tint = np.repeat(colors[ids], 2, axis=0)[:, None, :]
        for sheets in (awnings, curtains):
            yield from sectors(
                2, mesh(np.array(sheets)[:, quad], 28, tint, st[:, quad])
            )


def surveyed_roof(data, p, adj, base, measured, *, max_height=76, weld_corners=False):
    """Match the LiDAR envelope to the walls that also carry the shopfronts."""
    if data["outline"] != lidar.signature(p):
        raise ValueError("Stale roof profile. Rebuild the survey with paris_lidar.py")
    points = np.array(data["xyz"], dtype=float) / 1000
    points[:, 1] -= DATUM
    h = points[data["roof"]][:, :, 1]
    if h.min() < base + 1.2 or h.max() > base + max_height:
        return
    i, a, b = np.array(data["eaves"]).T
    # Undo millimetre rounding along the outline. Move the entire vertical
    # line at once so that the steps and both adjoining planes stay welded.
    xz, columns = np.unique(points[:, [0, 2]], axis=0, return_inverse=True)
    start = p[i]
    axis = p[adj[i]] - start
    length = np.linalg.norm(axis, axis=1)
    for vertices in (a, b):
        relative = points[vertices][:, [0, 2]] - start
        distance = (relative * axis).sum(axis=1) / length
        distance[distance < 0.012] = 0
        close = distance > length - 0.012
        distance[close] = length[close]
        xz[columns[vertices]] = start + axis * (distance / length)[:, None]
    if weld_corners:
        # A LiDAR corner displaced along a short edge can lie just outside
        # the 12 mm single-edge snap. A column shared by the two consecutive
        # strips has only one exact horizontal position on the packed wall.
        owner = np.full(len(xz), -1)
        for side in (a, b):
            owner[columns[side]] = i
        for side in (a, b):
            other = owner[columns[side]]
            corner = adj[i] == other
            xz[columns[side[corner]]] = p[other[corner]]
            corner = adj[other] == i
            xz[columns[side[corner]]] = p[i[corner]]
        # Test that the new eaves really close on the original endpoints.
        # A wider input tolerance must never turn into a wider visible gap.
        left_xz, right_xz = xz[columns[a]], xz[columns[b]]
        projected = np.stack((left_xz - start, right_xz - start), axis=1)
        ends = np.sort((projected * axis[:, None]).sum(2) / length[:, None], axis=1)
        order = np.lexsort((ends[:, 0], i))
        first = np.r_[True, np.diff(i[order]) != 0]
        last = np.roll(first, -1)
        left_at, right_at = ends[order].T
        if (
            np.max(abs(left_at - np.where(first, 0, np.roll(right_at, 1)))) > .001
            or np.max(abs(right_at[last] - length[order[last]])) > .001
        ):
            return
    points[:, [0, 2]] = xz[columns]
    roof = points[data["roof"]]
    tops = np.full(len(p), np.inf)
    np.minimum.at(tops, i, np.minimum(points[a, 1], points[b, 1]))
    if not np.all(np.isfinite(tops)):
        raise ValueError("Missing wall in LiDAR profile")
    for k, wall in measured.items():
        if tops[k] < base + (15 if wall["gallery"] else 8):
            return
        # The arcades have a continuous horizontal cornice across parcels.
        if wall["gallery"]:
            tops[k] = min(tops[k], base + 18.3)
    left, right = points[a], points[b]
    # Each roof pitch can meet its neighbour at a different elevation.
    # Close gables above the cornice and vertical steps between roof planes.
    low_a, low_b = left.copy(), right.copy()
    low_a[:, 1] = low_b[:, 1] = tops[i]
    gables = np.stack((low_a, low_b, right, left), axis=1)[:, quad].reshape(-1, 3, 3)
    if data["steps"]:
        gables = np.concatenate((gables, points[data["steps"]]))
    return tops, roof, gables, [2] * len(a) + data["risers"]


def plane_uv(triangles, sizes):
    """Use one frame per source face, including concavities and holes.

    Millimetre rounding would otherwise rotate seams on thin triangles.
    Local metre coordinates preserve detail in the half-precision UV buffer.
    """
    first = np.cumsum(sizes) - sizes
    group = np.repeat(np.arange(len(first)), sizes)
    a, b, c = triangles.transpose(1, 0, 2)
    n = np.add.reduceat(np.cross(b - a, c - a), first)
    area = np.linalg.norm(n, axis=1) * 0.5
    n /= np.maximum(2 * area[:, None], 1.0e-10)
    across = np.column_stack((n[:, 2], np.zeros(len(n)), -n[:, 0]))
    across[np.abs(n[:, 1]) > 0.999] = [1, 0, 0]
    across /= np.maximum(np.linalg.norm(across, axis=1, keepdims=True), 1.0e-10)
    frame = np.stack((across, np.cross(n, across)), axis=2)
    uv = (triangles - a[first][group, None]) @ frame[group]
    low = np.minimum.reduceat(uv.min(axis=1), first)
    span = np.maximum.reduceat(uv.max(axis=1), first) - low
    fill = area / np.maximum(0.001, span.prod(axis=1))
    return uv - low[group, None], span[group], np.abs(n[group, 1]), fill[group]


def surveyed_mesh(model, pitches, color, slope, tint, *, detailing=None):
    _, roof, gables, risers = model
    uv, span, cosine, fill = plane_uv(roof, pitches)
    tints = np.where((cosine < 0.81)[:, None], slope, color)
    finish = 1 if slope is facade.TILE else 2 if slope is facade.SLATE else 0
    cap = 4 if color is facade.TERRACE else finish if color is slope else 0
    # Reserve bit 7 for surveyed metre UVs and bit 3 for a row of roof lights.
    windows = (cosine < 0.735) & (span[:, 0] > 4.5) & (span[:, 1] > 2.8) & (fill > 0.83)
    params = 128 + np.where(cosine < 0.81, finish, cap)
    if detailing is None:
        uv[:, :, 0] -= (0.5 * np.mod(span[:, 0], 3.26))[:, None]
        params += 8 * windows
    else:
        detailing(uv, pitches, span, cosine, fill, tints, params)
    # Set-back storeys above the stone cornice. Small parapets and triangular
    # gables stay blind. Divide larger vertical bands into full window bays.
    st, extent, _, fill = plane_uv(gables, risers)
    width, height = extent.T
    wall = (width > 3.2) & (height > 2.4) & (fill > 0.74)
    counts = np.maximum(1, np.rint(extent / [3.26, 3.22]))
    st *= (counts / np.maximum(extent, 0.01))[:, None]
    attic = wall & (height < 6.7)
    st[wall & ~attic, :, 1] += 1  # No ground-floor doors above the eaves.
    kind = np.where(attic, 16, np.where(wall, 15, 27))
    front = np.where(attic[:, None], slope, tint)
    pattern = np.where(attic, finish, 1)
    return np.concatenate(
        (
            mesh(roof, 10, tints[:, None], uv, params[:, None], up=True),
            mesh(gables, kind[:, None], front[:, None], st, pattern[:, None]),
        )
    )


def buildings(ground, canopy, river, monuments):
    # Keep courtyards open, including concave rings. A short pitched skirt
    # surrounds a flatter zinc cap on taller residential buildings.
    outlines, walls, roofs, details = [], [], [], []
    palette = np.array(
        [
            [224, 210, 182],
            [208, 197, 173],
            [221, 214, 199],
            [224, 202, 171],
            [199, 187, 172],
            [195, 166, 135],
            [211, 198, 177],
            [224, 213, 189],
        ]
    )
    zinc = np.array(
        [
            [99, 112, 128],
            [110, 123, 136],
            [122, 131, 138],
            [102, 111, 118],
            [122, 121, 118],
        ]
    )
    # Keep peak RAM bounded while preserving the original 128 m sector keys.
    records, batches, caps, fronts = [], [], [], []
    survey = facade.Fronts()
    models = json.loads(gzip.decompress(lidar.ARCHIVE.read_bytes()))
    fitted_count = photographed = 0
    survey.galleries(lambda p: sample(ground, p))
    stats = survey.stats
    for geom, props in vec("batiment"):
        if len(walls) >= 20000:
            print("Building batch", len(outlines))
            batches.append(np.concatenate(walls))
            caps.append(np.concatenate(roofs))
            walls.clear()
            roofs.clear()
        if props["etat_de_l_objet"] != "En service":
            continue
        for part, g in enumerate(sh.get_parts(geom)):
            if g.geom_type != "Polygon" or g.area < 14 or not g.is_valid:
                continue
            c = np.array(g.centroid.coords[0])
            if props["nature"] == "Arc de triomphe" and any(
                np.linalg.norm(c - site[:2]) < 16 for site in GATES
            ):
                continue
            x, z = c
            if max(abs(x - CX), abs(z)) > R + 12 or sh.contains_xy(river, x, z):
                continue
            if (
                abs(x - 337) + abs(z + 156) < 95
                or np.hypot(x - 392, z + 1881) < 28
                or np.hypot(x - 1658, z - 213) < 34
                or (abs(x + 107) < 190 and abs(z + 590) < 160 and g.area > 1100)
            ):
                continue
            if sample(monuments, c) or sample(
                monuments, g.representative_point().coords[0]
            ):
                continue
            g = g.simplify(0.33)
            rings = [np.array(r.coords)[:-1] for r in [g.exterior, *g.interiors]]
            ends = np.cumsum([len(r) for r in rings], dtype=np.uint32)
            p = np.vstack(rings)
            if sample(monuments, p).mean() > 0.22:
                continue
            idx = np.arange(len(p))
            adj = np.roll(idx, -1)
            adj[ends - 1] = np.r_[0, ends[:-1]]
            heights = sample(ground, p)
            base = float(np.median(heights))
            height = props["hauteur"] or 0
            if not 1.8 < height < 240:
                h = float(sample(canopy, np.array(g.representative_point().coords[0])))
                height = (
                    h
                    if 2.4 < h < 165
                    else max(3.0, 3.12 * (props["nombre_d_etages"] or 3))
                )
            style, finish = facade.profile(props, stats)
            measured = survey.match(props["cleabs"], p, adj)
            gallery = any(w["gallery"] for w in measured.values())
            # On Rivoli, the source silhouettes include two full levels over
            # the gallery. Keep the cornice continuous across adjoining lots.
            if gallery:
                height = 21.3
                base = next(w["base"] for w in measured.values() if w["gallery"])
                finish = {"2", "3"}
            peak = base + height
            front = grenelle.FRONTS.get(props["cleabs"])
            if props["cleabs"] in grenelle.LEVELS:
                base, peak = grenelle.LEVELS[props["cleabs"]]
                height = peak - base
            elif front and height > 85:
                peak = grenelle.roof_level(g, ground, canopy, OFFSET, peak)
                base = peak - height
            outlines.append(g)
            middle = (
                7 < height < 35 and g.area > 53 and not props["construction_legere"]
            )
            flat = front is not None or ("4" in finish and not finish & {"1", "2", "3"})
            rise = min(3.1, height * 0.18) if middle and not flat else 0
            if gallery:
                rise = 3.0
            data = models.get(f"{props['cleabs']}_{part}")
            model = surveyed_roof(data, p, adj, base, measured) if data else None
            bottom, eave = xyz(p, heights.min() - 1.6), xyz(p, peak - rise)
            lengths = np.linalg.norm(p - p[adj], axis=1)
            u = np.maximum(
                1, np.round(lengths / (front[1] if front else facade.MODULE[style]))
            )
            v = np.maximum(1, round((height - rise) / 3.17))
            # BD TOPO counts the ground floor. Reserve one level for the
            # mansard only when the measured height can accommodate it.
            recorded = (props["nombre_d_etages"] or 0) - int(rise > 2.3)
            if recorded > 0 and 2.33 <= (height - rise) / recorded <= 4.65:
                v = recorded
                stats["storeys"] += 1
            if front:
                v = front[2]
            lo = -(base - heights.min() + 1.6) * v / max(height - rise, 1)
            st = np.zeros((len(p), 4, 2))
            st[:, 1:3, 0] = u[:, None]
            st[:, :2, 1], st[:, 2:, 1] = lo, v
            sides = np.stack((bottom, bottom[adj], eave[adj], eave), axis=1)[:, quad]
            tops = np.full(len(p), peak - rise)
            floors = np.full(len(p), v)
            if model is not None:
                tops = model[0]
                sides[:, [2, 4, 5], 1] = tops[:, None]
                # Preserve the recorded floor count where it still fits.
                floor_height = (tops - base) / v
                adjust = (floor_height < 2.33) | (floor_height > 4.65)
                floors[adjust] = np.maximum(1, np.rint((tops[adjust] - base) / 3.17))
                st[:, :2, 1] = (floors * (bottom[:, 1] - base) / (tops - base))[:, None]
                st[:, 2:, 1] = floors[:, None]
            tint = palette[rng.integers(len(palette))] + rng.integers(-6, 7)
            if style in facade.WALL:
                tint = np.array(facade.WALL[style]) + int((tint[0] - 209) * 0.54)
            # Preserve the old random sequence for trees, traffic and lights.
            color = zinc[rng.integers(len(zinc))]
            if repairs.replaced_monument(props, c):
                continue
            pavilion = guerites.pavilion(props, c, base, boxes, mesh)
            if pavilion is not None:
                records.extend(sectors(1, pavilion))
                continue
            slope = color
            if "2" in finish:
                slope = facade.SLATE
                if "3" not in finish:
                    color = slope
            elif "1" in finish:
                slope = facade.TILE
                if "3" not in finish:
                    color = slope
            elif flat:
                color = facade.TERRACE
            mat = 15 if height > 4 else 0
            if repairs.is_memorial(props):
                mat, tint, color = 27, [218, 215, 205], [194, 193, 184]
            if (
                front
                or height > 54
                or (
                    height > 29
                    and props["nature"] == "Industriel, agricole ou commercial"
                )
            ):
                mat = 3
                # Keep UVs in real bays and storeys. Only the panes reflect.
                style = (
                    front[0]
                    if front
                    else (2 if props["usage_1"] == "Commercial et services" else 0)
                )
                if height > 180:
                    style = 2
                if front:
                    color = facade.TERRACE
            elif middle and v >= 4 and g.area > 85 and style in (0, 1, 3, 7, 8):
                # Take long edges facing open space only. The street side is
                # determined below from the combined occupancy raster.
                for k in np.flatnonzero((lengths > 8.5) & (lengths < 80)):
                    if k not in measured and floors[k] >= 4:
                        fronts.append(
                            (*p[k], *p[adj[k]], base, tops[k], floors[k], *tint)
                        )
            # Each scanned front replaces the original triangles, also in
            # the collision mesh. Unseen courtyard faces retain their own UVs.
            if measured:
                for k, wall in measured.items():
                    records.extend(
                        sectors(
                            1,
                            street_front(wall, base, tops[k], heights.min() - 1.6),
                        )
                    )
                    st[k, 1:3, 0] = max(1, round(lengths[k] / 3.66))
            keep = np.ones(len(p), dtype=bool)
            if measured:
                keep[list(measured)] = False
            if gallery:
                # The original extrusions include party walls right down to
                # ground level. Trim their lower corners inside the gallery,
                # keeping the wall behind the shops and above the ceiling.
                for k, wall in measured.items():
                    if not wall["gallery"]:
                        continue
                    a, b = np.array(wall["edge"])
                    e = (b - a) / np.linalg.norm(b - a)
                    n = e[::-1] * [1, -1]
                    for end, opening in zip((a, b), wall["open"], strict=True):
                        if not opening:
                            continue
                        for i in np.flatnonzero(keep):
                            l, r = p[i], p[adj[i]]
                            if (
                                min(np.linalg.norm(end - l), np.linalg.norm(end - r))
                                > 4.5
                            ):
                                continue
                            if (l - end) @ n > (r - end) @ n:
                                l, r = r, l
                            near, far = (l - end) @ n, (r - end) @ n
                            if near > 3.85 or far < 0.1:
                                continue
                            keep[i] = False
                            edge = (
                                r
                                if far <= 3.85
                                else l + (r - l) * (3.85 - near) / (far - near)
                            )

                            pieces = [(l, edge, base + 6.74)]
                            if far > 3.85:
                                pieces.append((edge, r, heights.min() - 1.6))
                            for left, right, low in pieces:
                                pts = np.array([left, right, right, left])
                                heights4 = [low, low, tops[i], tops[i]]
                                roofs.append(mesh(xyz(pts, heights4)[quad], 27, tint))
            if keep.any():
                walls.append(
                    mesh(
                        sides[keep],
                        mat,
                        tint,
                        st[keep][:, quad],
                        style,
                    )
                )
            if model is not None:
                roofs.append(surveyed_mesh(model, data["pitches"], color, slope, tint))
                fitted_count += 1
                photographed += bool(measured)
                continue
            top = p.copy()
            if rise:
                # A homothety preserves the polygon and its holes. On awkward
                # footprints leave the upper skin vertical rather than bridge a courtyard.
                if (
                    sh.contains_xy(g, *c)
                    and not len(g.interiors)
                    and g.convex_hull.area < 1.32 * g.area
                ):
                    top += (c - p) * min(
                        0.27, 2.7 / max(7, np.linalg.norm(c - p, axis=1).max())
                    )
                else:
                    top += (c - p) * 0.023
                high = xyz(top, peak)
                slopes = np.stack((eave, eave[adj], high[adj], high), axis=1)[:, quad]
                st[:, :2, 1], st[:, 2:, 1] = 0, 1
                roofs.append(
                    mesh(
                        slopes,
                        16,
                        slope,
                        st[:, quad],
                        params=1
                        if slope is facade.TILE
                        else 2
                        if slope is facade.SLATE
                        else 0,
                        up=True,
                    )
                )
            indices = mapbox_earcut.triangulate_float64(top, ends).reshape(-1, 3)
            if len(indices):
                roofs.append(
                    mesh(
                        xyz(top, peak)[indices],
                        10,
                        color,
                        params=6
                        if front and front[0] == 8 and g.area > 9000
                        else 5
                        if front and front[0] == 7
                        else 1
                        if color is facade.TILE
                        else 2
                        if color is facade.SLATE
                        else 4
                        if flat
                        else 0,
                        up=True,
                    )
                )
            if rise and g.area > 95:
                k = lengths.argmax()
                at = 0.8 * (top[k] + top[adj[k]]) * 0.5 + 0.2 * c
                if sh.contains_xy(g, *at):
                    axis = (p[k] - p[adj[k]]) / lengths[k]
                    details.append(
                        (
                            [at[0], peak + 0.52, at[1]],
                            [0.78, 1.35, 1.6],
                            [171, 131, 99],
                            0,
                            axis,
                        )
                    )
    print("Buildings", len(outlines), "chimneys", len(details))
    print(
        "LiDAR roofs", fitted_count, "including", photographed, "photographed buildings"
    )
    survey.verify()
    if walls:
        batches.append(np.concatenate(walls))
        caps.append(np.concatenate(roofs))
    records.extend(sectors(2, boxes(*zip(*details))))
    occupied = mask(outlines) | monuments
    records.extend(street_details(batches, occupied, ground))
    for batch, cap in zip(batches, caps, strict=True):
        records.extend(sectors(1, np.concatenate([batch, cap])))
    records.extend(balconies(np.array(fronts), occupied))
    return records, occupied


def balconies(fronts, occupied):
    a, b = fronts[:, :2], fronts[:, 2:4]
    mid = (a + b) * 0.5
    axis = (b - a) / np.linalg.norm(b - a, axis=1)[:, None]
    normal = axis[:, ::-1] * [1, -1]
    count = 0
    for sign in (-1, 1):
        outside = sign * normal
        good = (
            ~sample(occupied, mid + outside * 3.5)
            & sample(occupied, mid - outside * 1.25)
            & ~sample(occupied, mid + outside * 1.1)
            & ~sample(occupied, mid + outside * 5.5)
        )
        for level in (2, -1):
            floor = level if level == 2 else fronts[:, 6] - 1
            pick = good & (fronts[:, 6] > floor)
            faces = fronts[pick]
            if not len(faces):
                continue
            count += len(faces)
            h = (
                faces[:, 4]
                + (faces[:, 5] - faces[:, 4])
                * (2 if level == 2 else faces[:, 6] - 1)
                / faces[:, 6]
            )
            left = a[pick] + axis[pick] * 0.32
            right = b[pick] - axis[pick] * 0.32
            project = outside[pick] * (0.81 if level == 2 else 0.59)
            outer1, outer2 = left + project, right + project
            # The ledge casts shadows. Keep the ironwork on a separate face
            # with horizontal UVs in metres so bars line up at any distance.
            p1, p2 = xyz(outer1, h), xyz(outer2, h)
            down = [0, 0.18, 0]
            up = [0, 0.96, 0]
            v = []
            for q in [
                [xyz(left, h), xyz(right, h), p2, p1],
                [p1, p2, p2 - down, p1 - down],
                [xyz(left, h) - down, p1 - down, p2 - down, xyz(right, h) - down],
            ]:
                v.append(
                    mesh(
                        np.stack(q, axis=1)[:, quad],
                        8,
                        np.repeat(faces[:, None, 7:], 2, axis=0),
                        up=len(v) == 0,
                    )
                )
            rail = np.stack([p1, p2, p2 + up, p1 + up], axis=1)
            st = np.zeros((len(faces), 4, 2))
            st[:, 1:3, 0] = np.linalg.norm(p1 - p2, axis=1)[:, None]
            st[:, 2:, 1] = 1.0
            # Keep alpha-filtered ironwork separate from opaque stone ledges.
            yield from sectors(2, np.concatenate(v))
            yield from sectors(2, mesh(rail[:, quad], 24, [44, 47, 49], st[:, quad]))
    print("Balconies", count)


def tree(model):
    # Five intersecting low-poly lobes for a branching deciduous canopy.
    pieces = [boxes([[0, 1.81, 0]], [[0.32, 4.42, 0.32]], [[81, 70, 57]], [0])]
    color = np.array([[82, 105, 51], [100, 113, 61], [68, 90, 54]])[model]
    phi = (1 + np.sqrt(5)) * 0.5
    points = np.vstack(
        [
            np.roll([a, b * phi, 0], n)
            for a in [-1, 1]
            for b in [-1, 1]
            for n in range(3)
        ]
    )
    points /= np.linalg.norm(points[0])
    faces = ConvexHull(points).simplices
    for i in range(6):
        a = i * 2.399
        r = (0 if i == 0 else rng.uniform(1.16, 1.76)) * [1.0, 1.16, 0.83][model]
        center = [
            r * np.cos(a),
            8.0 if i == 0 else rng.uniform(4.25, 6.6),
            r * np.sin(a),
        ]
        size = np.array([2.11, 2.52, 2.11]) * rng.uniform(0.83, 1.12)
        q = points * size * rng.uniform(0.78, 1.27, (len(points), 1)) + center
        leaf = mesh(q[faces], 6, color * rng.uniform(0.84, 1.11))
        leaf["n"] = np.round((leaf["pos"] - center) * 43).clip(-127, 127)
        pieces.append(leaf)
    return np.concatenate(pieces)


def roads(occupied, woods):
    """Signed curb distance and vector to the centreline at one metre."""
    field = np.zeros((W, W, 4), "u1")
    for line, props in vec("troncon_de_route"):
        if (
            props["position_par_rapport_au_sol"] != "0"
            or props["fictif"]
            or props["nature"]
            not in [
                "Route à 1 chaussée",
                "Route à 2 chaussées",
                "Rond-point",
                "Bretelle",
            ]
        ):
            continue
        radius = np.clip((props["largeur_de_chaussee"] or 5.0) * 0.5, 1.8, 14)
        centres = sh.get_coordinates(line) + OFFSET - 0.5
        for a, b in itertools.pairwise(centres):
            x, z = np.maximum(0, (np.minimum(a, b) - radius - 4).astype(int))
            xx, zz = np.minimum(W, (np.maximum(a, b) + radius + 5).astype(int))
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
            edge = radius - np.hypot(px, pz)
            tile = field[z:zz, x:xx]
            value = np.clip(64 + edge * 16, 0, 255)
            take = value > tile[:, :, 0]
            tile[:, :, 0][take] = value[take]
            tile[:, :, 1][take] = np.clip(128 + 16 * px[take], 0, 255)
            tile[:, :, 2][take] = np.clip(128 + 16 * pz[take], 0, 255)
            tile[:, :, 3][take] = np.clip(
                255 * np.minimum(t, 1 - t)[take] * np.sqrt(l2) / 3, 0, 255
            )
    border = field[:, :, 0] < 43
    shade = ndi.gaussian_filter(occupied.astype("f"), 1.8)
    field[:, :, 1][border] = shade[border] * 220
    field[:, :, 2][border] = ndi.gaussian_filter(woods.astype("f"), 1.5)[border] * 190
    # Quantize only the lateral offset / contact shadow and the marking fade.
    field[:, :, 1:3] &= 252
    field[:, :, 3] &= 248
    tiled(
        "streets.iks",
        b"IKR1",
        [
            zlib.compress(field[j : j + 256, i : i + 256].tobytes(), 6)
            for j in range(0, W, 256)
            for i in range(0, W, 256)
        ],
    )


def tiled(name, magic, tiles):
    assert len(tiles) == 1024
    with (OUT / name).open("wb") as f:
        f.write(magic)
        f.write(struct.pack("<1024I", *map(len, tiles)))
        f.writelines(tiles)
    print(name, sum(map(len, tiles)))


def fine_ground():
    # Keep the 50 cm ortho in a seekable 32x32 atlas. The renderer only
    # decodes the sixteen nearest tiles. The distant atlas is sampled at 2 m.
    tiles = [None] * 1024
    for j in TILES:
        for i in TILES:
            with rasterio.open(DATA / f"rgb-{i}-{j - 2}") as src:
                image = src.read()
            for u in range(4):
                for v in range(4):
                    with rasterio.MemoryFile() as raw:
                        with raw.open(
                            driver="JPEG",
                            width=512,
                            height=512,
                            count=3,
                            dtype="uint8",
                            QUALITY=88,
                        ) as out:
                            out.write(
                                image[
                                    :, 512 * v : 512 * v + 512, 512 * u : 512 * u + 512
                                ]
                            )
                        tiles[(4 * j + v) * 32 + 4 * i + u] = raw.read()
    tiled("ortho.ikt", b"IKJ1", tiles)


def inventory(name):
    """Paris Data exports contain WGS84 positions, sometimes missing heights."""
    points, rows = [], []
    with (DATA / (name + ".csv")).open(encoding="utf-8-sig") as f:
        for row in csv.DictReader(f, delimiter=";"):
            if not row["geo_point_2d"]:
                continue
            points.append(tuple(map(float, row.pop("geo_point_2d").split(","))))
            rows.append(row)
    lat, lon = np.array(points).T
    e, n = projection.transform(lon, lat)
    points = np.column_stack([e - E, N - n])
    for i in np.flatnonzero((np.abs(points - [CX, 0]) < R - 1).all(1)):
        yield points[i], rows[i]


def lamps(ground, river, occupied):
    # One physical standard per site, even when the inventory lists multiple
    # bulbs. Discard projectors, wall brackets, bridge lights and underground lights.
    posts = {}
    for (x, z), row in inventory("eclairage-public"):
        if not row["support_famille"].startswith("Candélabre"):
            continue
        h = row["support_hauteur"]
        height = float(h) if h and h != "None" else 6.5
        if not (2.6 <= height <= 15):
            continue
        i, j = int(x + R - CX), int(z + R)
        if occupied[j, i] or sh.contains_xy(river, x, z):
            continue
        if abs(x - 337) + abs(z + 156) < 101:
            continue
        temperature = row["lampe_temperature_couleur"]
        cool = temperature and temperature != "None" and float(temperature) >= 3900
        posts[round(x), round(z)] = (x, ground[j, i], z, height, cool)
    # Complete the low quays with small lamps and mooring bollards, keeping
    # work lights and the dark gaps under bridges out of the racing line.
    from scipy.spatial import cKDTree

    existing = cKDTree(list(posts))
    count = len(posts)
    bollards = []
    for line in sh.get_parts(river.boundary):
        for d in np.arange(6, line.length - 2, 10.0):
            p = np.array(line.interpolate(d).coords[0])
            if np.max(abs(p - [CX, 0])) > R - 10:
                continue
            if any(
                np.linalg.norm(p - b) < 120
                for b in [
                    [151, -320],
                    [-173, 127],
                    [518, -630],
                    [875, -727],
                    [-730, 720],
                ]
            ):
                continue
            tangent = np.array(line.interpolate(d + 1).coords[0]) - np.array(
                line.interpolate(d - 1).coords[0]
            )
            n = tangent[::-1] * [1, -1] / max(0.001, np.linalg.norm(tangent))
            if sh.contains_xy(river, *(p + n)):
                n *= -1
            q = p + 2.8 * n
            y = sample(ground, q)
            if (
                y > 4.5
                or sample(occupied, q)
                or sh.contains_xy(river, *q)
                or abs(y - sample(ground, q + n)) > 0.34
            ):
                continue
            if d % 30 == 6 and existing.query(q)[0] > 14:
                posts[tuple(q.round())] = (q[0], y, q[1], 4.7, False)
            else:
                bollards.append(
                    ([q[0], y + 0.13, q[1]], [0.32, 0.91, 0.32], [56, 66, 69], 8)
                )
    if bollards:
        yield from sectors(2, boxes(*zip(*bollards)))
    print(
        "Municipal posts",
        count,
        "quay lamps",
        len(posts) - count,
        "bollards",
        len(bollards),
    )
    x, y, z, h, cool = np.array(list(posts.values()), dtype="f").T
    print("Candelabra", len(x))
    with (OUT / "lamps.ikl").open("wb") as stream:
        stream.write(struct.pack("<4sI", b"IKL1", len(x)))
        stream.write(np.column_stack([x, y + h, z]).astype("<f4").tobytes())
    pieces = []
    for dy, width, height, color, kind in [
        (h * 0.5 - 0.25, 0.126, h + 0.5, [53, 62, 60], 8),
        (h * 0 + 0.32, 0.284, h * 0 + 1.23, [47, 54, 51], 8),
        (
            h,
            0.395,
            h * 0 + 0.48,
            np.where(cool[:, None], [220, 226, 229], [255, 186, 106]),
            7,
        ),
        (h + 0.29, 0.52, h * 0 + 0.115, [44, 55, 55], 8),
    ]:
        centers = np.column_stack([x, y + dy, z])
        sizes = np.column_stack([0 * h + width, height, 0 * h + width])
        pieces.append(
            boxes(
                centers,
                sizes,
                np.broadcast_to(color, centers.shape),
                np.full(len(h), kind),
            )
        )
    yield from sectors(2, np.concatenate(pieces))


def forest(ground, canopy, atlas, excluded):
    rgb = atlas.astype("i2")
    green = (rgb[:, :, 1] * 2 - rgb[:, :, 0] - rgb[:, :, 2] > 11) & (
        rgb[:, :, 1] > rgb[:, :, 0] - 4
    )
    d = ndi.gaussian_filter(np.where(green & ~excluded, canopy, 0.0), 1.15)
    groups = defaultdict(list)
    planted = np.zeros((W, W), bool)

    def plant(x, z, h, model):
        if abs(x - 337) + abs(z + 156) < 93 or abs(x - 150) + abs(z + 320) < 84:
            return
        i, j = int(x + R - CX), int(z + R)
        planted[j, i] = True
        groups[(int(x // 96), int(z // 96))].append(
            [
                x,
                ground[j, i] - 0.39,
                z,
                h * 0.099,
                rng.random() * 6.28,
                *rng.uniform(0.86, 1.12, 3),
                model,
            ]
        )

    for (x, z), row in inventory("les-arbres"):
        i, j = int(x + R - CX), int(z + R)
        if excluded[j, i] or planted[j, i]:
            continue
        h = row["hauteurenm"]
        h = float(h) if h and h != "None" else 0
        if not 2.5 <= h <= 32:
            h = float(canopy[j, i])
            if not 3.2 <= h <= 28:
                h = 5.0
        # Keep the original RNG sequence even for identified trees.
        fallback = rng.integers(5, 8)
        model = paris_essences.MODELS.get(row["genre"], fallback)
        plant(x, z, h, model)
    print("City trees", sum(map(len, groups.values())))
    # Fill in private gardens missing from the municipal inventory, without
    # doubling street trees or interpreting roofs and pontoons as vegetation.
    peaks = (
        (ndi.maximum_filter(d, 7) == d)
        & (d > 4.5)
        & (canopy > 4.8)
        & (canopy < 31)
        & ~excluded
        & ~ndi.maximum_filter(planted, 13)
    )
    rows, cols = np.where(peaks)
    for i, j in zip(rows, cols):
        plant(
            int(j) - R + CX + 0.5,
            int(i) - R + 0.5,
            float(canopy[i, j]),
            rng.integers(5, 8),
        )
    # Prune after sampling so a local change never reshuffles the other trees.
    roofs = trocadero.palace_roofs(triangles)
    rows = [
        trocadero.clear_facades(np.array(a, dtype="<f4"), roofs)
        for a in groups.values()
    ]
    # Sully. MNH detects the deck over the lower quay, not a tree.
    rows = [a[(a[:, 0] != 4948.5) | (a[:, 2] != 854.5)] for a in rows]
    print("Trees", sum(map(len, rows)))
    return [block(3, row) for row in rows if len(row)]


# The IGN outlines of these gates consist of disconnected piers or a
# solid rectangle. Reconstruct the openings, not a hollow bounding box.
# Values are artistic fits in the local metre frame, not survey dimensions.
GATES = [
    # Carrousel, porte Saint-Denis, porte Saint-Martin
    (3158.6, -517.6, 0.358, 22.9, 6.65, 16.9, 3.37, 1.47, 6.4, 4.07),
    (4616.8, -1402.2, 1.544, 26.1, 5.25, 23.2, 4.92, 1.34, 10.45, 3.8),
    (4833.9, -1328.0, 1.951, 18.1, 4.54, 17.4, 2.77, 1.54, 6.9, 4.37),
]


def gates(ground):
    stone = [192, 176, 154]
    bright = [230, 215, 184]
    marble = [161, 118, 103]
    bronze = [72, 95, 84]
    mesh_parts = []
    cubes = []

    def arch(center, depth, heading, x, r, h, top):
        right = heading[::-1] * [1, -1]
        a = np.linspace(0, np.pi, 33)
        foot = center[::2] + (x + r * np.cos(a)[:, None]) * right
        c1 = foot - heading * depth * 0.5
        c2 = foot + heading * depth * 0.5
        low = center[1] + h + np.sin(a) * r
        high = center[1] + top
        for p, q in [
            (xyz(c1, low), xyz(c2, low)),
            (xyz(c1, high), xyz(c1, low)),
            (xyz(c2, low), xyz(c2, high)),
        ]:
            faces = np.stack([p[:-1], q[:-1], q[1:], p[1:]], axis=1)[:, quad]
            mesh_parts.append(mesh(faces, 21, stone))
        for sign in (-1, 1):
            inner = foot + sign * heading * (depth * 0.5 + 0.033)
            outer = inner + np.cos(a)[:, None] * right * 0.34
            p = xyz(inner, low)
            q = xyz(outer, low + 0.34 * np.sin(a))
            mesh_parts.append(
                mesh(
                    np.stack([p[:-1], q[:-1], q[1:], p[1:]], axis=1)[:, quad],
                    21,
                    bright,
                )
            )

    for k, (
        x,
        z,
        angle,
        width,
        depth,
        altitude,
        large,
        small,
        spring,
        side_spring,
    ) in enumerate(GATES):
        heading = np.array([np.cos(angle), np.sin(angle)])
        right = heading[::-1] * [1, -1]
        y = sample(ground, [x, z])
        center = np.array([x, y, z])
        side = (width * 0.5 + large) * 0.5
        top = altitude * 0.728

        def add(u, h, v, w, b, d, color, kind=21, c=center, axis=heading, r=right):
            px, pz = c[::2] + u * r + axis * v
            cubes.append(([px, c[1] + h, pz], [w, b, d], color, kind, axis))

        for u, r, h in [
            (0, large, spring),
            (-side, small, side_spring),
            (side, small, side_spring),
        ]:
            arch(center, depth, heading, u, r, h, top)
        for sign in (-1, 1):
            for l, r in [(large, side - small), (side + small, width * 0.5)]:
                u = sign * (l + r) * 0.5
                add(u, (top - 1.6) * 0.5, 0, r - l, top + 1.6, depth, stone)
                add(u, 0.52, 0, r - l + 0.18, 1.12, depth + 0.34, bright)
                for face in (-1, 1):
                    add(
                        u,
                        top * 0.56,
                        face * (depth * 0.5 + 0.08),
                        r - l - 0.29,
                        top * 0.62,
                        0.18,
                        bright,
                    )
                    if k == 0:
                        # Tapered pink column, square plinth and projecting capital.
                        v = face * (depth * 0.5 + 0.42)
                        rings = np.array(
                            [
                                [0.4, 0.48],
                                [1.6, 0.48],
                                [1.73, 0.36],
                                [top - 1.16, 0.31],
                                [top - 0.94, 0.48],
                                [top - 0.54, 0.48],
                            ]
                        )
                        a = np.linspace(0, 2 * np.pi, 13)
                        f = center[::2] + u * right + v * heading
                        pts = (
                            f
                            + np.column_stack([np.cos(a), np.sin(a)])[None, :, :]
                            * rings[:, None, 1:2]
                        )
                        level = y + np.broadcast_to(rings[:, 0:1], pts.shape[:2])
                        q = xyz(pts.reshape(-1, 2), level.ravel()).reshape(
                            len(rings), len(a), 3
                        )
                        fs = np.stack(
                            [q[:-1, :-1], q[1:, :-1], q[1:, 1:], q[:-1, 1:]], 2
                        )[:, :, quad]
                        mesh_parts.append(mesh(fs, 8, marble))
                        add(u, top - 0.24, v, 1.14, 0.62, 1.12, bright)
            for face in (-1, 1):
                add(
                    sign * side,
                    top - 0.94,
                    face * (depth * 0.5 + 0.08),
                    small * 2.07,
                    1.54,
                    0.21,
                    marble if k == 0 else bright,
                )
        add(0, (top + altitude) * 0.5, 0, width, altitude - top, depth, stone)
        for h, t, d in [
            (top, 0.36, 0.78),
            (top + 0.71, 0.17, 0.41),
            (altitude - 0.28, 0.54, 0.73),
        ]:
            add(0, h, 0, width + d, t, depth + d, bright)
        for face in (-1, 1):
            add(
                0,
                (altitude + top) * 0.5 + 0.23,
                face * (0.5 * depth + 0.08),
                width * 0.56,
                1.59,
                0.18,
                [141, 123, 95],
            )
            for i in range(-10, 11):
                add(
                    i * width * 0.023,
                    (altitude + top) * 0.5 + 0.23,
                    face * (0.5 * depth + 0.2),
                    0.27,
                    0.44,
                    0.08,
                    [192, 166, 96],
                    18,
                )
        if k == 0:
            add(0, altitude + 0.32, 0, 9.7, 0.76, 4.4, bronze)
            # Simplified silhouette of the chariot and four horses at roof height.
            for u in (-2.28, -0.76, 0.76, 2.28):
                add(u, altitude + 2.35, 0.27, 1.04, 1.12, 2.74, bronze, 8)
                add(u, altitude + 3.1, 1.31, 0.73, 1.63, 0.88, bronze, 8)
                add(u, altitude + 3.73, 1.94, 0.76, 0.61, 1.25, bronze, 8)
                for d in (-0.81, 1.18):
                    for step in (-0.36, 0.36):
                        add(u + step, altitude + 1.32, d, 0.24, 1.34, 0.27, bronze, 8)
    mesh_parts.append(boxes(*zip(*cubes)))
    # Three smaller skylights. Centres follow the low IGN footprints around
    # the main pyramid. Their panes use the same material as the large one.
    for u, v in [(0, -46), (0, 46), (46, 0)]:
        corners = np.array([[-4, -4], [-4, 4], [4, 4], [4, -4], [0, 0]]) + [u, v]
        pts = corners @ np.array([[0.93666, 0.35021], [-0.35021, 0.93666]]) + [
            3373.7,
            -436,
        ]
        q = xyz(pts, np.array([6.56] * 4 + [12.12]))
        mesh_parts.append(
            mesh(q[[[j, (j + 1) % 4, 4] for j in range(4)]], 25, [173, 209, 211])
        )
    yield from sectors(1, np.concatenate(mesh_parts))


def crossings():
    # Supplement the authored spans with light, open crossings. Local axes
    # from the road graph, simplified piers and handrails.
    parts = []
    for a, b, w, num, h in [
        ((488, -694), (551, -571), 5, 3, 8.0),
        ((-805, 644), (-643, 802), 24, 2, 9.3),
        ((1507, -810), (1510, -663), 28, 4, 7.6),
        ((-617, 433), (-373, 498), 10, 5, 10.3),
        ((-1683, 1872), (-1511, 1993), 26, 1, 14.7),  # Garigliano
        ((2586, -593), (2524, -468), 11, 1, 7.3),  # Senghor
        ((3182, -318), (3126, -171), 33, 3, 7.4),  # Carrousel
        ((3522, -221), (3473, -80), 11, 7, 7.9),  # Arts
        ((4194, -5), (4153, 97), 30, 3, 8.4),  # Change
        ((4325, 60), (4288, 158), 20, 3, 9.3),  # Notre-Dame
        ((4475, 136), (4430, 226), 20, 1, 8.55),  # Arcole
        ((4757, 327), (4698, 421), 15, 3, 8.5),  # Louis-Philippe
        ((4971, 444), (4920, 536), 21, 5, 9.3),  # Marie
        ((4575, 502), (4640, 482), 15, 1, 9.0),  # Saint-Louis
        ((4027, 318), (3993, 365), 30, 3, 8.5),  # Saint-Michel
        ((4187, 415), (4175, 445), 20, 1, 8.0),  # Petit Pont
        ((4298, 491), (4281, 525), 11, 1, 8.0),  # Double
        ((4530, 596), (4504, 659), 11, 3, 7.7),  # Archevêché
        ((4833, 679), (4770, 785), 23, 3, 9.5),  # Tournelle
        ((5231, 717), (5142, 755), 19, 3, 8.5),  # Sully, rive droite
        ((5060, 793), (4922, 857), 19, 3, 8.5),  # Sully, rive gauche
        ((5641, 1314), (5507, 1428), 30, 5, 10.3),  # Austerlitz
        ((5875, 1567), (5711, 1697), 31, 3, 10.2),  # Charles de Gaulle
    ]:
        all_boxes, arches = [], []
        length = np.linalg.norm(np.subtract(a, b))
        axis = np.subtract(b, a) / length
        side = axis[::-1] * [1, -1]

        def add(
            d,
            off,
            y,
            width,
            height,
            depth,
            col,
            kind=8,
            a=a,
            axis=axis,
            side=side,
            all_boxes=all_boxes,
        ):
            x, z = a + d * axis + off * side
            all_boxes.append(([x, y, z], [width, height, depth], col, kind, axis))

        add(length / 2, 0, h - 0.51, w, 1.02, length + 2, [142, 143, 136])
        for sign in (-1, 1):
            add(
                length / 2, sign * w * 0.49, h + 0.87, 0.145, 0.16, length, [58, 85, 79]
            )
            add(length / 2, sign * w * 0.49, h - 0.67, 0.22, 1.07, length, [69, 97, 92])
            for i in range(1, int(length), 3):
                add(i, sign * w * 0.49, h + 0.43, 0.12, 0.87, 0.12, [56, 80, 74])
        # Contiguous curved vaults. Their soffits participate in collisions.
        for i in range(num):
            u = np.linspace(-1, 1, 15)
            q = np.array(a) + (i + 0.5 + 0.5 * u[:, None]) * length / num * axis
            top = np.full(len(u), h - 1.0)
            low = top - 0.21 - u * u * min(4.4, h * 0.58, length / num * 0.135)
            left, right = q - side * (w * 0.5 - 0.07), q + side * (w * 0.5 - 0.07)
            for p1, p2 in [
                (xyz(left, low), xyz(right, low)),
                (xyz(left, top), xyz(left, low)),
                (xyz(right, low), xyz(right, top)),
            ]:
                arches.append(
                    np.stack([p1[:-1], p2[:-1], p2[1:], p1[1:]], axis=1)[:, quad]
                )
        for i in range(1, num):
            add(i * length / num, 0, (h - 2) / 2, w + 0.42, h, 3.4, [185, 172, 148])
        parts.append(bridge_levels.crossing(a, b, w, h, all_boxes, arches, boxes, mesh))
    yield from sectors(1, np.concatenate(parts))


def vehicle(a, b, speed, boat=False):
    axis = np.subtract(b, a)
    length = float(np.linalg.norm(axis[[0, 2]]))
    axis /= length
    phase = length * rng.random()
    c = a + phase * axis
    tint = [
        [178, 46, 34],
        [26, 39, 58],
        [215, 211, 197],
        [64, 84, 108],
        [225, 195, 121],
    ][rng.integers(5)]
    if boat:
        parts = [
            (0, 0.69, 0, 4.9, 1.58, 23, [41, 58, 66], 0),
            (0, 1.53, 0, 4.96, 0.21, 22, [192, 121, 68], 0),
            (0, 1.86, 2, 4.03, 0.66, 14, [234, 219, 192], 0),
            (0, 2.4, -7, 4.1, 1.6, 4, [230, 226, 207], 0),
            (0, 2.88, -7, 4.15, 0.62, 4.04, [65, 91, 108], 19),
            (0, 3.32, -7, 4.44, 0.27, 4.34, tint, 0),
            (0, 1.57, 11.31, 2, 0.26, 0.27, [255, 209, 127], 7),
            (0, 1.68, -10.7, 1, 0.25, 0.23, [218, 63, 29], 14),
        ]
    else:
        parts = [
            (0, -0.17, 0, 1.83, 0.77, 4.36, tint, 0),
            (0, 0.3, -0.24, 1.62, 0.52, 2.4, [53, 74, 89], 19),
            (0, 0.59, -0.24, 1.66, 0.14, 2.32, tint, 0),
            (0, -0.5, 1.29, 1.94, 0.5, 0.68, [32, 33, 35], 0),
            (0, -0.5, -1.29, 1.94, 0.5, 0.68, [32, 33, 35], 0),
            (-0.58, -0.06, 2.18, 0.44, 0.2, 0.08, [255, 211, 155], 7),
            (0.58, -0.06, 2.18, 0.44, 0.2, 0.08, [255, 211, 155], 7),
            (0, -0.08, -2.18, 1.49, 0.14, 0.08, [202, 43, 21], 14),
        ]
    head = axis[[0, 2]]
    items = [
        (c + axis * z + [axis[2] * x, y, -axis[0] * x], [w, h, d], col, k, head)
        for x, y, z, w, h, d, col, k in parts
    ]
    body = boxes(*zip(*items))
    assert len(body) == 288 and 30 < length < 500
    return (
        struct.pack("<9f", *c, *axis, phase, length, -speed if boat else speed)
        + body.tobytes()
    )


def traffic(ground, river):
    result = []
    for geo, p in vec("troncon_de_route"):
        if (
            p["position_par_rapport_au_sol"] != "0"
            or not p["nature"].startswith("Route à")
            or (p["largeur_de_chaussee"] or 0) < 5
            or p["fictif"]
        ):
            continue
        coords = sh.get_coordinates(geo)
        lengths = np.linalg.norm(np.diff(coords, axis=0), axis=1)
        j = lengths.argmax()
        length = lengths[j]
        if length < 55 or rng.random() > 0.48:
            continue
        a, b = coords[j : j + 2]
        if p["sens_de_circulation"] == "Sens inverse":
            a, b = b, a
        u = (b - a) / length
        p0 = a + u * 5 + u[::-1] * [-1.42, 1.42]
        path = p0 + np.linspace(0, min(length - 10, 385), 16)[:, None] * u
        if abs(path - [CX, 0]).max() > R or np.any(sh.contains_xy(river, *path.T)):
            continue
        heights = sample(ground, path)
        if max(abs(heights - np.linspace(heights[0], heights[-1], len(path)))) > 0.45:
            continue
        a, b = xyz(path, heights + 0.8)[[0, -1]]
        result.append(vehicle(a, b, rng.uniform(5.2, 10.4)))
    # Short, separate reaches leave the two racing arches unobstructed.
    for a, b in [
        ((-132, 62), (53, -208)),
        ((294, -427), (573, -643)),
        ((780, -707), (568, -605)),
        ((-564, 662), (-200, 213)),
        ((-266, 178), (-525, 421)),
        ((1110, -762), (1460, -744)),
        ((1810, -744), (2105, -723)),
        ((2274, -673), (2504, -560)),
        ((2611, -492), (2882, -369)),
        ((3221, -230), (3442, -153)),
        ((3553, -119), (3715, -59)),
        ((3894, -75), (4121, 24)),
        ((4531, 227), (4699, 344)),
        ((4609, 666), (4763, 734)),
        ((5209, 922), (5530, 1331)),
    ]:
        path = np.linspace(a, b, 160)
        clear = sh.contains_xy(river, *path.T)
        spans = np.split(np.arange(len(path)), np.where(np.diff(clear))[0] + 1)
        best = max((i for i in spans if clear[i[0]]), key=len, default=[])
        if len(best) > 36:
            a, b = path[best[8]], path[best[-9]]
            if 40 < np.linalg.norm(b - a) < 500:
                print("Barge", a.round(), b.round())
                result.append(
                    vehicle(
                        [a[0], 0, a[1]], [b[0], 0, b[1]], rng.uniform(1.7, 3.6), True
                    )
                )
    return result


def level_landmarks(ground):
    for x, z, r, h in [
        (337, -156, 82, 6.99),
        (392, -1881, 27, 31.72),
        (3374, -436, 56, 7.12),
    ]:
        a, b = np.ogrid[-r:r, -r:r]
        w = np.clip((r - np.hypot(a, b)) / 9, 0, 1)
        area = ground[z + R - r : z + R + r, x + R - CX - r : x + R - CX + r]
        area[:] = area * (1 - w) + h * w
    repairs.level_concorde(ground, OFFSET)
    repairs.level_steps(ground, OFFSET)
    paris_pont.level(ground, OFFSET)


def pack(monuments_only=False):
    ground = np.clip(raster("MNT") - DATUM, 0.92, 135)
    canopy = raster("MNH")
    # Keep authored model registration independent of changes to the street mesh.
    base = ground.copy()
    level_landmarks(base)
    monuments = landmarks(base, canopy)
    if monuments_only:
        return
    facade.bake(OUT)
    photo = ortho()
    river = sh.union_all(
        [
            g
            for g, p in vec("surface_hydrographique")
            if p["nature"] == "Ecoulement naturel"
        ]
    )
    sh.prepare(river)
    openings = mask([sh.Point(x, z).buffer(15) for x, z, *_ in GATES])
    road = relief.pavement(ground, OFFSET, DATUM)
    level_landmarks(ground)
    passages.level(ground, OFFSET)
    relief.lower_quays(ground, base, OFFSET)
    trocadero.excavate(ground, openings, OFFSET)
    blocks = list(terrain(ground, river, road))
    del road
    print("Terrain", len(blocks))
    blocks.extend(trocadero.blocks(mesh, boxes, sectors))
    blocks.extend(linois.blocks(boxes, mesh, sectors))
    blocks.extend(crossings())
    blocks.extend(passages.blocks(mesh, boxes, sectors))
    blocks.extend(gates(ground))
    blocks.extend(sectors(1, vendome.column(mesh, boxes)))
    trocadero.excavate(base, openings, OFFSET)
    walls, occupied = buildings(base, canopy, river, monuments)
    del base
    blocks.extend(walls)
    blocks.extend(
        forest(
            ground,
            canopy,
            photo,
            ndi.maximum_filter(occupied, 5) | mask([river]) | openings,
        )
    )
    blocks.extend(lamps(ground, river, (occupied & ~monuments) | openings))
    roads(
        occupied,
        (photo[:, :, 1].astype("i2") - photo[:, :, 0] > 6) & (canopy > 3.0) & ~occupied,
    )
    cars = traffic(ground, river)
    print("Traffic", len(cars))
    atlas = zlib.compress(
        photo.reshape(4096, 2, 4096, 2, 3)
        .mean(axis=(1, 3), dtype="f")
        .astype("u1")
        .tobytes(),
        4,
    )
    fine_ground()
    path = OUT / "metro.iks"
    with path.with_suffix(".tmp").open("wb") as out:
        out.write(struct.pack("<4sIII", b"IKS3", len(blocks), len(cars), len(atlas)))
        out.write(atlas)
        for k in range(3):
            v = tree(k)
            out.write(struct.pack("<I", len(v)))
            out.write(v.tobytes())
        out.writelines(cars)
        out.writelines(b[0] for b in blocks)
        # Blocks never cross file boundaries. All parts stay below GitHub's 100 MiB limit.
        part = 0
        stream = out
        for _, packed in blocks:
            if stream.tell() + len(packed) > 80 * 1024 * 1024:
                if part:
                    stream.close()
                part += 1
                stream = path.with_name(path.name + "." + str(part)).open("wb")
            stream.write(packed)
        if part:
            stream.close()
    path.with_suffix(".tmp").replace(path)
    paris_essences.write(OUT / "essences.ike", inventory)
    print(len(blocks), "blocks", part + 1, "parts")


if __name__ == "__main__":
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument(
        "--monuments", action="store_true", help="rebuild resident landmarks only"
    )
    args.add_argument("--output", type=Path, default=OUT)
    options = args.parse_args()
    OUT = options.output
    OUT.mkdir(exist_ok=True, parents=True)
    pack(options.monuments)
