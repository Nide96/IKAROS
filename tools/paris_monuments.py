"""Offline material and survey pass for the 33 resident Paris landmarks.

IKP2 keeps the original kind for landings and collisions. On these cells only,
params = 1 + layer + 33 * finish. UV is a Lambert projection on the roof and
a metric stone, metal or window frame on vertical faces. No imagery is fetched
by the game. Run through paris_pack.py --monuments.
"""

import gzip
import hashlib
import json
import struct
import subprocess
import warnings

import numpy as np
import paris_bastille
import paris_cathedrale
import paris_conciergerie
import paris_dome
import paris_garnier
import paris_louvre
import paris_pantheon
import paris_sacre_coeur
import rasterio
from paris_fetch import DATA, ROOT, E, N
from paris_lidar import TILES
from paris_models import local
from paris_ornaments import ornament
from scipy import ndimage as ndi

SIDE = 256
NAMES = [
    "centre-pompidou",
    "eglise-saint-augustin-paris",
    "institut-du-monde-arabe",
    "opera-bastille",
    "palais-bourbon",
    "palais-de-chaillot",
    "palais-des-congres-paris",
    "palais-du-luxembourg",
    "paris-arc-de-triomphe",
    "paris-conciergerie",
    "paris-grand-palais",
    "paris-hotel-de-ville",
    "paris-institut-de-france",
    "paris-invalides",
    "paris-louvre",
    "paris-madeleine",
    "paris-musee-orsay",
    "paris-notre-dame",
    "paris-palais-garnier",
    "paris-pantheon",
    "paris-petit-palais",
    "paris-pont-alexandre-iii",
    "paris-pont-bir-hakeim",
    "paris-pont-concorde",
    "paris-pont-iena",
    "paris-pont-neuf",
    "paris-sacre-coeur",
    "paris-tour-eiffel",
    "place-de-la-concorde-obelisk",
    "pont-de-l-alma",
    "pont-mirabeau",
    "pont-royal",
    "tour-montparnasse",
]
REBUILT = {
    "opera-bastille": paris_bastille.refine,
    "paris-conciergerie": paris_conciergerie.refine,
    "paris-louvre": paris_louvre.refine,
    "paris-palais-garnier": paris_garnier.refine,
    "paris-invalides": paris_dome.refine,
    "paris-notre-dame": paris_cathedrale.refine,
    "paris-pantheon": paris_pantheon.refine,
    "paris-sacre-coeur": paris_sacre_coeur.refine,
}
BRIDGES = {21, 22, 23, 24, 25, 29, 30, 31}
MASONRY, AERIAL, GLASS, METAL, GOLD, CARVED, DETAIL = range(7)

# Dressed stone, metal and slate tones, per building. Start with the authored
# colours; the actual roof texture and baked diffuse visibility are independent.
PALETTE = {
    0: {
        "frame": "e7e8e1",
        "roof": "a1a7ad",
        "red": "b63827",
        "blue": "227297",
        "yellow": "ddac29",
        "green": "358675",
    },
    1: {"stone": "d7c6a9", "copper": "738b7e", "roof": "535e6c"},
    2: {"frame": "bdc4c5", "metal": "c0c6c6", "aperture": "3f525a", "glass": "52717c"},
    3: {"stone": "cfcac1", "frame": "d6dddb", "glass": "547480", "granite": "707578"},
    4: {"wing": "cbbda3", "stone": "e7d8b8", "slate": "637080", "relief": "cab996"},
    5: {"stone": "e3d4b8", "roof": "929497", "glass": "425b63"},
    6: {"panel": "b5b3aa", "cut": "687982", "glass": "406172"},
    7: {"stone": "d2c19f", "trim": "e5d6b9", "roof": "505961"},
    8: {"stone": "d8cbb1", "relief": "b49f81", "trim": "eaddc1"},
    9: {"stone": "d0c0a3", "slate": "465261", "roof": "545e69", "shade": "a59071"},
    10: {"stone": "d8cbb0", "iron": "628479", "roofLight": "92b6b3", "glass": "83a7a5"},
    11: {"stone": "d9ccb2", "roof": "525f6f", "slate": "495769", "shade": "a79375"},
    12: {"stone": "ddcdb0", "shade": "b39f82", "slate": "535e69"},
    13: {"stone": "e1cdab", "trim": "ecdab9", "roof": "6f8089", "gold": "cca44f"},
    14: {
        "stone": "d8c9a9",
        "stoneDark": "b6a387",
        "roof": "526070",
        "shadow": "403e39",
    },
    15: {"stone": "cebea1", "shade": "a49278", "roof": "98a99a"},
    16: {
        "stone": "d9c9ae",
        "stoneDark": "a6967d",
        "iron": "405054",
        "roof": "6b747d",
        "glass": "68828a",
    },
    17: {
        "stone": "e2d5be",
        "trim": "eee2cb",
        "roof": "7f8790",
        "iron": "586360",
        "glass": "323547",
    },
    18: {
        "stone": "deceb1",
        "stoneDark": "b69675",
        "patina": "74a193",
        "gold": "e3b759",
        "shadow": "453b33",
    },
    19: {"stone": "e0d1b4", "roof": "717c85", "shade": "a79680"},
    20: {
        "stone": "dfd0b3",
        "stoneDark": "b09a78",
        "iron": "597e72",
        "roof": "718e88",
        "roofLight": "779b94",
        "gold": "dbaf5c",
    },
    21: {
        "rail": "536664",
        "stone": "d7c9b3",
        "paint": "657e80",
        "trim": "eee0c7",
        "gold": "e3b65a",
    },
    22: {"steel": "577674", "rail": "486967", "trim": "abafa8"},
    23: {"stone": "cbbca3", "trim": "d9cbb5", "rail": "685e54"},
    24: {"stone": "cfbfa6", "trim": "decfb5", "rail": "867665"},
    25: {"stone": "d3c3a9", "trim": "dbcdb5", "rail": "8b7b62"},
    26: {"stone": "e6e3d6", "roof": "c4c6bf", "trim": "f2efe1", "bronze": "527369"},
    27: {"iron": "815e49", "trim": "a08165", "roof": "785943"},
    28: {
        "granite": "b28770",
        "engraving": "735345",
        "patina": "427465",
        "gold": "e5ba62",
    },
    29: {"steel": "7b898c", "trim": "b3aaa1", "iron": "405056"},
    30: {"steel": "588576", "bronze": "48756a", "gilt": "d4a84e"},
    31: {
        "masonry": "c4b399",
        "stone": "cbbb9d",
        "ring": "d7c9af",
        "setts": "706f69",
        "glow": "b7a990",
    },
    32: {"glass": "29323b", "frame": "1e2125", "bronze": "50463c", "roof": "7e7c7d"},
}


def finish(name, material, kind, color):
    index = NAMES.index(name)
    tint = PALETTE[index].get(material)
    if tint:
        color = list(bytes.fromhex(tint))
    style = MASONRY
    if material in ("clock", "shadow", "shade", "stoneDark", "door", "engraving"):
        style = DETAIL
    elif material in ("trim", "ring", "relief", "steps", "granite", "masonry"):
        style = CARVED
    elif material in ("gold", "gilt"):
        style = GOLD
    elif material in ("glass", "glazing", "window", "roofLight"):
        style = GLASS
    elif (
        material
        in (
            "paint",
            "rail",
            "steel",
            "iron",
            "bronze",
            "metal",
            "patina",
            "copper",
            "aperture",
            "frame",
            "blue",
            "green",
            "red",
            "yellow",
        )
        or kind == 17
    ):
        style = METAL
    elif material in ("slate", "roof", "deck", "asphalt", "setts", "walk", "walkway"):
        style = AERIAL
    if index == 2 and material == "glow":
        # The ground floor is shaded behind the mashrabiya.
        kind, style, color = 19, GLASS, [63, 82, 92]
    if material == "shadow" and index in (10, 14, 16, 18, 20):
        kind, style, color = 19, GLASS, [50, 61, 64]
    if index == 31 and material == "glow":
        # These are the intrados of Pont Royal, not light bulbs.
        kind, style = 21, CARVED
    if index in BRIDGES and material == "paint":
        kind = 8
    if index in (8, 13, 17) and material in ("stone", "trim", "relief"):
        kind = 21
    if material == "clock":
        kind = 18
    return kind, color, style


def frame(name):
    meta = json.loads((DATA / (name + ".json")).read_text())
    lon, lat = meta["origin"]
    centre = local(lon, lat)
    dx, dz = local(lon, lat + 0.0001) - centre
    a = meta.get("authoringFrame", {}).get("rotationAboutY", 0.0) + np.arctan2(-dx, -dz)
    c, s = np.cos(a), np.sin(a)
    return centre, np.array([[c, s], [-s, c]])


# Rigid offsets estimated by comparing the projected mesh with the 1 m
# MNT + MNH in Lambert-93. Do not shift the navigable bridge abutments.
SHIFT = {
    9: (0.0, -0.3),
    10: (13.0, 1.0),
    11: (-1.6, 0.0),
    12: (-8.4, 4.5),
    16: (10.5, 6.8),
    17: (7.9, -10.6),
    19: (-5.8, -1.9),
}
# (vertical anchor, typical old eave / roof datum, new datum). Heights in
# metres over the Seine. The lower plinth stays fixed. The displacement is
# capped above the roof so that slender finials keep their proportions.
LEVELS = {
    0: (8.5, 46.0, 53.6),
    1: (11.0, 41.0, 39.4),
    3: (11.0, 42.0, 40.8),
    5: (37.0, 58.0, 57.0),
    6: (14.0, 52.0, 42.0),
    7: (18.0, 40.0, 38.1),
    9: (9.0, 37.0, 30.6),
    10: (10.0, 42.0, 38.8),
    11: (11.0, 37.0, 35.5),
    12: (8.0, 32.0, 22.8),
    15: (11.0, 37.0, 41.0),
    16: (11.0, 38.0, 35.1),
    18: (12.0, 43.0, 40.1),
    20: (10.0, 34.0, 28.0),
    32: (29.0, 235.0, 232.6),
}


def register(i, v):
    p = v["pos"].astype(float)
    y = p[:, 1]
    centre, axes = frame(NAMES[i])
    x, z = ((p[:, [0, 2]] - centre) @ axes).T
    if i == 2:
        # The 24 x 10 diaphragms, mullions and glass in the source GLB all
        # share the same plane. Recess glass, separate metalwork, preserve
        # the aperture silhouettes. Derive depth from the original palette.
        outward = np.array([-0.723511, 0.690313])
        front = (
            ((x * outward[0] + z * outward[1]) > 8.46).reshape(-1, 3).all(1).repeat(3)
        )
        for material, depth in (("metal", 0.08), ("frame", 0.173), ("aperture", 0.232)):
            rgb = list(bytes.fromhex(PALETTE[i][material]))
            take = front & (v["rgb"] == rgb).all(1)
            p[:, [0, 2]] += (take * depth)[:, None] * (axes @ outward)
        v["rgb"][front & (v["id"] == 8)] = np.rint(
            v["rgb"][front & (v["id"] == 8)] * 0.79
        )
    if i in LEVELS:
        base, top, actual = LEVELS[i]
        delta = (actual - top) * np.clip((y - base) / (top - base), 0, 1)
        if i == 3:
            # Adjust the opera roof only. Preserve the 50.52 m authored
            # column and its gilded figure in both meshes.
            delta[np.linalg.norm(p[:, [0, 2]] - paris_bastille.JULY_XZ, axis=1) < 25] = 0
        y += delta
    if i in SHIFT:
        p[:, [0, 2]] += SHIFT[i]
    if i == 12:
        y -= 6.4 * np.clip((y - 23.0) / 21.0, 0, 1)
    if i == 13:
        # Keep Saint-Louis and its actual landable roof unchanged.
        # Translate the entire drum, never shear its colonnade. The
        # adjoining nave, roof slopes and pediments are separate meshes.
        drum = (y.reshape(-1, 3).min(1) >= 45.4) & (z.reshape(-1, 3).min(1) > -14)
        p[:, [0, 2]] -= np.repeat(drum, 3)[:, None] * axes[:, 1] * 10.6
    if i == 14:
        # High pavilions only. The courtyard and all glass pyramids stay put.
        y -= 6.0 * np.clip((y - 38.0) / 20.0, 0, 1)
    if i == 18:
        y -= 4.0 * np.clip((y - 52.0) / 18.0, 0, 1)
    if i in (29, 31):
        ends = {
            29: ((876.3, -799.82), (872.78, -654.07)),
            31: ((2966.99, -400.23), (2908.16, -281.7)),
        }
        a, b = np.array(ends[i])
        along = (p[:, [0, 2]] - a) @ (b - a) / np.linalg.norm(b - a)
        edge = np.minimum(along, np.linalg.norm(b - a) - along)
        t = np.clip(edge / 24.0, 0, 1)
        y += (
            {29: 1.1, 31: 1.95}[i]
            * t
            * t
            * (3 - 2 * t)
            * np.clip((y - 1.0) / 4.0, 0, 1)
        )
    v["pos"] = p
    # Change contact geometry and both display levels together. Keep the
    # authored winding used by the collision code, including vault soffits.
    a, b, c = v["pos"].reshape(-1, 3, 3).transpose(1, 0, 2)
    n = np.cross(b - a, c - a)
    n *= np.where((n * v["n"][::3]).sum(1) < 0, -1, 1)[:, None]
    v["n"].reshape(-1, 3, 3)[:] = np.rint(
        n * (127 / np.maximum(np.linalg.norm(n, axis=1), 1.0e-10))[:, None]
    )[:, None]


def raw_heights(datum):
    """1 m samples of classified building returns, cached by input digest."""

    key = hashlib.sha256(
        (str(datum) + repr(TILES) + "-building-v1").encode()
    ).hexdigest()[:16]
    cache = DATA / "lidar" / ("monuments-" + key + ".npz")
    if cache.exists():
        with np.load(cache) as data:
            return data["height"], data["count"]
    import laspy
    from paris_fetch import fetch
    from paris_lidar import BASE

    cache.parent.mkdir(exist_ok=True)
    height = np.zeros((2000, 3000), "f4")
    count = np.zeros_like(height, "i4")
    for tile, sha in TILES.items():
        path = DATA / "lidar" / f"LHD_FXX_{tile}_PTS_LAMB93_IGN69.copc.laz"
        fetch(
            path,
            BASE + path.name,
            {},
            lambda b, digest=sha: hashlib.sha256(b).hexdigest() == digest,
        )
        with laspy.open(path) as stream:
            for p in stream.chunk_iterator(1000000):
                select = np.asarray(p.classification) == 6
                x = np.floor(np.asarray(p.x)[select] - 650000).astype(int)
                z = np.floor(6864000 - np.asarray(p.y)[select]).astype(int)
                h = (np.asarray(p.z)[select] - datum).astype("f4")
                inside = (x >= 0) & (x < 3000) & (z >= 0) & (z < 2000)
                cells = (z[inside], x[inside])
                np.maximum.at(height, cells, h[inside])
                np.add.at(count, cells, 1)
    np.savez_compressed(cache, height=height, count=count)
    return height, count


def ortho(x, z, w, h, offset):
    """Read only the contributing half-metre IGN windows."""
    left, top = (np.array([x, z]) + offset) * 2
    data = np.zeros((2 * h, 2 * w, 3), "u1")
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", rasterio.errors.NotGeoreferencedWarning)
        for i in range(left // 2048, (left + 2 * w - 1) // 2048 + 1):
            for j in range(top // 2048, (top + 2 * h - 1) // 2048 + 1):
                a, b = max(i * 2048, left), min(i * 2048 + 2048, left + 2 * w)
                c, d = max(j * 2048, top), min(j * 2048 + 2048, top + 2 * h)
                with rasterio.open(DATA / f"rgb-{i}-{j - 2}") as src:
                    data[c - top : d - top, a - left : b - left] = src.read(
                        window=(
                            (c - j * 2048, d - j * 2048),
                            (a - i * 2048, b - i * 2048),
                        )
                    ).transpose(1, 2, 0)
    return data


def prepare():
    program = ROOT / ".work" / "paris" / "monument_visibility"
    source = ROOT / "tools" / "paris_visibility.cpp"
    subprocess.run(
        ["c++", "-std=c++20", "-O3", "-fopenmp", source, "-lembree4", "-o", program],
        check=True,
    )
    return program


def project(survey, v, bounds):
    xyz = np.ascontiguousarray(v["pos"], dtype="f4")
    data = struct.pack("=II4f", len(v), SIDE, *bounds) + xyz.tobytes()
    out = np.frombuffer(subprocess.check_output([survey], input=data), dtype="f4")
    if len(out) != SIDE * SIDE + len(v):
        raise ValueError("Incomplete visibility pass")
    return out[: SIDE * SIDE].reshape(SIDE, SIDE), out[SIDE * SIDE :]


def surface_texture(i, bounds, top, source, offset):
    x, z, w, h = bounds.astype(int)
    terrain, surface, counts = source
    xx, zz = offset + (x, z)
    row, col = np.mgrid[0:SIDE, 0:SIDE]
    gm = ((row + 0.5) * h / SIDE - 0.5, (col + 0.5) * w / SIDE - 0.5)

    def grid(a, order=1):
        return ndi.map_coordinates(
            a[zz : zz + h, xx : xx + w], gm, order=order, mode="nearest"
        )

    floor = grid(terrain)
    roof = grid(surface)
    ct = grid(counts, 0)
    photo = ortho(x, z, w, h, offset)
    # Downsample in linear space geographically, using the same cell centres.
    coords = [(t + 0.5) * 2 - 0.5 for t in gm]
    sigma = (max(0.0, h / SIDE - 0.5), max(0.0, w / SIDE - 0.5), 0.0)
    img = ndi.gaussian_filter(photo.astype("f4"), sigma)
    rgb = np.stack(
        [
            ndi.map_coordinates(channel, coords, order=1, mode="nearest")
            for channel in img.transpose(2, 0, 1)
        ],
        axis=-1,
    )
    lum = rgb @ np.array([0.25, 0.64, 0.11])
    # Discard trees, roadsides, deep cast shadows and areas inconsistent with
    # either the point cloud or the model. The dome rebuild at Notre-Dame is
    # newer than both surveys. Never bake cranes or scaffolding into the roof.
    bridge = i in BRIDGES
    mask = (
        (top > floor + (0.4 if bridge else 4.0))
        & (lum > 34)
        & (lum < 242)
        & (rgb[:, :, 1] < 0.5 * (rgb[:, :, 0] + rgb[:, :, 2]) + 12)
    )
    residual = abs(top - roof)
    tolerance = 2.8 if bridge else 7.0
    weight = np.clip(1.0 - (residual / tolerance) ** 2, 0.0, 1.0) * mask
    if i in (17, 27, 28):
        weight[:] = 0.0
    if bridge:
        # Keep the road material. Only retain broad tonal changes, without
        # a sharp imprint of vehicles or shadows in the luminance channel.
        weight *= 0.62
        rgb = ndi.gaussian_filter(rgb, (SIDE * 1.65 / h, SIDE * 1.65 / w, 0))
        lum = rgb @ np.array([0.25, 0.64, 0.11])
    scale = max(2.0, SIDE * (6.0 if bridge else 3.0) / max(w, h))

    def blur(a):
        return ndi.gaussian_filter(a, scale)

    total = blur(weight)
    mid = blur(weight * lum) / np.maximum(0.001, total)
    detail = np.clip(lum / np.maximum(mid, 32), 0.53, 1.44)
    # De-light the image: retain chroma and local joints, not the survey sun.
    tone = np.clip(rgb / np.maximum(32.0, lum[:, :, None]), 0.67, 1.3)
    factor = np.clip(detail[:, :, None] * (0.23 + 0.77 * tone), 0.45, 1.65)
    a = weight * np.clip((total - 0.08) * 2.1, 0.0, 1.0)
    # Premultiply the deviation from neutral to avoid dark edges at coarse LOD.
    out = np.empty((SIDE, SIDE, 4), "u1")
    out[:, :, :3] = np.rint(128 + (factor - 1.0) * 128 * a[:, :, None]).clip(0, 255)
    out[:, :, 3] = np.rint(a * 255)
    good = (
        (top > floor + (0.4 if bridge else 4.0))
        & (roof > floor + (0.4 if bridge else 4.0))
        & (roof < 400)
    )
    info = {
        "bounds_xzwh_m": [int(v) for v in bounds],
        "photo_texels": int((a > 0.05).sum()),
        "lidar_texels": int(good.sum()),
        "cloud_texels": int(((ct >= 3) & good).sum()),
    }
    return out, info


def join_curved_faces(i, v, light):
    """Share irradiance and normals on continuous shells, not across hard seams.

    Independent corner probes can see opposite sides of a narrow stone rib.
    Keep the flat material/UV selection and the original up classification.
    """
    y = v["pos"][:, 1]
    if i == 19:
        curved = (v["id"] == 22) & (v["params"] == METAL) & (y >= 89)
    elif i == 26:
        curved = (v["id"] == 21) & (y >= 130) & (v["rgb"] == [217, 215, 205]).all(1)
    elif i == 18:
        curved = ((v["id"] == 22) & (v["params"] == METAL) & (y >= 46)
                  & (v["rgb"] == [121, 163, 149]).all(1))
    elif i == 13:
        curved = (v["params"] == METAL) & (y >= 65) & (y <= 83.5)
    else:
        return
    index = np.flatnonzero(curved)
    if not len(index):
        return
    n = v["n"][index].astype(float)
    keys = np.column_stack((v["pos"][index], v["rgb"][index], n[:, 1] > 0))
    _, k, count = np.unique(keys, axis=0, return_inverse=True, return_counts=True)
    total = np.stack([np.bincount(k, weights=c) for c in n.T], axis=1)
    # Discard sharp joins and exposed hard edges.
    valid = (np.linalg.norm(total, axis=1) > 123 * count)[k]
    ids = index[valid]
    avg = total[k[valid]]
    v["n"][ids] = np.rint(avg * (127 / np.linalg.norm(avg, axis=1))[:, None])
    light[ids] = (np.bincount(k, weights=light[index]) / count)[k[valid]]


def shade(i, v, visibility, bounds):
    # Bake both sky access and short-range contact shadows into the albedo.
    # Limit the contribution of a single occluded corner on large triangles.
    light = visibility.reshape(-1, 3)
    mid = light.mean(axis=1, keepdims=True)
    light = np.clip(light, mid - 0.32, mid + 0.32).ravel()
    style = v["params"].copy()
    n = v["n"].astype(float) / 127.0
    p = v["pos"].astype(float)
    rr = np.where(style == GOLD, 0.26, np.where(style == METAL, 0.34, 0.45))
    rr = np.where(v["id"] == 14, 0.08, rr)
    join_curved_faces(i, v, light)
    rgb = v["rgb"] * (1.025 - rr[:, None] * (1.0 - light[:, None]))
    if i == 27:  # gradient on the iron structure, preserving the existing deck lights
        rgb *= 0.92 + 0.19 * np.clip(p[:, 1:2] / 307.0, 0.0, 1.0)
    v["rgb"] = np.rint(np.clip(rgb, 0, 255))
    # Inclined glazing and the terraces also carry an aerial projection.
    up = np.abs(n[:, 1])
    photo = (
        (up > 0.29)
        & ((style == GLASS) | (style == MASONRY) | (style == METAL))
        & (v["id"] != 25)
    )
    if i == 8:
        style[(up > 0.95) & (p[:, 1] > 79)] = AERIAL
    elif i not in (13, 14, 17, 18, 19, 26, 27, 28):
        style[photo] = AERIAL
    v["params"] = style * len(NAMES) + i + 1
    centre, axes = frame(NAMES[i])
    xz = p[:, [0, 2]]
    rel = xz - centre - SHIFT.get(i, (0, 0))
    uv = np.column_stack(((rel * np.column_stack((n[:, 2], -n[:, 0]))).sum(1), p[:, 1]))
    # Keep a continuous coordinate along each face, including tessellated
    # window trim. On ledges, sample the local horizontal plane instead.
    flat = up > 0.74
    uv[flat] = rel[flat] @ axes
    aerial = style == AERIAL
    uv[aerial] = (xz[aerial] - bounds[:2]) / bounds[2:]
    v["uv"] = uv


def bake(pairs, terrain, surface, offset, datum, out, mesh):
    if [f.stem for f in sorted(DATA.glob("*.json"))] != NAMES:
        raise ValueError("Unexpected landmark order")
    survey = prepare()
    high, count = raw_heights(datum)
    x, z = offset + (650000 - E, N - 6864000)
    counts = np.zeros(surface.shape, "u2")
    ref = surface[z : z + 2000, x : x + 3000]
    # The MNH also contains trees. Prefer confirmed class 6 returns only
    # where a cell has enough samples, without extending them over a void.
    ok = (count >= 3) & (abs(high - ref) < 4.0)
    counts[z : z + 2000, x : x + 3000] = np.where(ok, count, 0).clip(0, 65535)
    ref[ok] = high[ok]
    photos = []
    records = []
    for i, (near, far) in enumerate(pairs):
        lods = []
        refinements = REBUILT.get(NAMES[i])
        for detailed, v in ((True, near), (False, far)):
            extra = ornament(
                i, frame(NAMES[i]), mesh, (METAL, GOLD, CARVED, DETAIL), detailed
            )
            if extra is not None:
                v = np.concatenate((v, extra))
            register(i, v)
            if refinements:
                v = refinements(v, detailed, mesh, frame(NAMES[i]))
            lods.append(v)
        near, far = pairs[i] = tuple(lods)
        lo = np.floor(near["pos"][:, [0, 2]].min(0)) - 3
        hi = np.ceil(near["pos"][:, [0, 2]].max(0)) + 3
        bounds = np.array([*lo, *(hi - lo)], "f4")
        top, vis = project(survey, near, bounds)
        photo, info = surface_texture(
            i, bounds, top, (terrain, surface, counts), offset
        )
        photos.append(photo)
        for v, light in ((near, vis), (far, project(survey, far, bounds)[1])):
            shade(i, v, light, bounds)
        records.append(
            dict(name=NAMES[i], layer=i, near=len(near) // 3, far=len(far) // 3, **info)
        )
        print(NAMES[i], info["photo_texels"], "texels", flush=True)
    with (
        (out / "monuments.ikm").open("wb") as stream,
        gzip.GzipFile(filename="", fileobj=stream, mode="wb", mtime=0) as f,
    ):
        f.write(struct.pack("<4sII", b"IKM1", SIDE, len(photos)))
        for img in photos:
            f.write(img.tobytes())
    (out / "monuments.json").write_text(
        json.dumps(records, indent=2, ensure_ascii=False) + "\n"
    )
