"""Rebuild the compact Paris control data from the IGN source strips.

All coordinates are in metres in the game's reference frame. The square
sections describe roof controls, not building interiors. A ground sample
is deliberately taken in the street in front of each entrance.
"""

import hashlib
import json
from pathlib import Path

import laspy
import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_cite_survey import CHECK as CITE_TILES
from paris_rives_survey import CHECK as RIVES_TILES
from paris_architecture_survey import DIGESTS as PARIS_TILES
from paris_fetch import DATA, E, N
from paris_pack import DATUM, vec
import paris_paroisses_survey
import paris_derniers_survey
import paris_palais_survey
import paris_histoire_survey
import paris_modernes_survey
import paris_parcs_survey
import paris_campus_survey
import paris_central_survey
import paris_gares_survey
import paris_butte_survey

TILES = {
    "0650_6863": PARIS_TILES["0650_6863"],
    "0651_6863": RIVES_TILES["0651_6863"],
    "0649_6864": "39cd601db2c3dc7c1353b5bda7f1f500a6e8c5b2f8806c1faf7b77c0097f4ef1",
    "0652_6862": "c2d222a761de157bf312c2bcbeff7cf454c73c551c1c88206c2ace4124be0ccd",
    "0651_6862": CITE_TILES["0651_6862"],
    "0652_6863": PARIS_TILES["0652_6863"],
    "0651_6861": RIVES_TILES["0651_6861"],
    "0652_6861": "40a773cae022409bc2f21033ab566001babf7ab7fdd5234fb1f51217bedd7a37",
}

# Local X points into the building from the front. Z points right
# when seen from the forecourt. The origins follow the BD TOPO polygons.
STUDIES = {
    "antin": (
        "0649_6864",
        (1546.90, -1029.48, -0.023),
        ("0245172547",),
        {
            "street": (-42, 0, 3.0),
            "lantern": (0, 0, 1.35),
            "dome": (0, 7, 0.7),
            "ridge": (0, -32, 0.85),
            "north": (0, -63, 2.0),
            "south": (0, 63, 2.0),
            "central": (37, -4, 1.0),
            "court": (35, -67, 3.0),
        },
    ),
    "gervais": (
        "0652_6862",
        (4720.6, 166.34, 0.596),
        ("0253243449",),
        {
            "street": (-5, 0, 3.0),
            "pediment": (3, 0, 1.75),
            "ridge": (18, 0, 1.0),
            "aisle": (14, 15, 1.7),
            "transept": (33, 13, 1.5),
            "temporary_cover": (43, -8, 3.0),
            "chapel": (69, 2, 2.0),
        },
    ),
    "sulpice": (
        "0651_6862",
        (3232.95, 683.53, -0.121),
        ("0253245361", "0241937855", "0241937856", "0241937858", "0241937859"),
        {
            "street": (-6, 0, 3.0),
            "north": (6.6, -21, 6.6),
            "south": (6.6, 21, 6.6),
            "loggia": (6.4, 0, 2.7),
            "ridge": (32, 0, 0.8),
            "transept": (63, 19, 1.0),
            "chapel": (113, 0, 2.0),
            "aisle": (30, -18, 1.6),
        },
    ),
    "bourgogne": (
        "0652_6863",
        (4272.53, -797.12, -1.476),
        ("0245159805",),
        {
            "street": (-8.04, 0, 1.66),
            "ridge": (1, 0.17, 1.24),
            "side": (0, 2.77, 0.57),
            "south": (-3.43, 0, 0.81),
            "north": (5.43, 0, 0.81),
        },
    ),
    "germain": (
        "0651_6862",
        (3225.96, 334.24, 0.275),
        ("0241937884",),
        {
            "street": (-14, 0, 3.54),
            "spire": (0, 0, 1.75),
            "return": (0, 5.3, 0.46),
            "ridge": (27, 0, 1.3),
            "transept": (46.11, 9.73, 1.57),
            "apse": (70, 0, 1.44),
            "aisle": (21, -10.51, 0.94),
            "chapel": (2.61, 18.42, 1.67),
            "porch": (-9.32, 0, 1.09),
        },
    ),
    "grace": (
        "0651_6861",
        (3807.04, 1842.64, 0.4078),
        ("0241930745", "0253232423"),
        {
            "street": (-52.73, 0, 3.14),
            "lantern": (0, 0, 1.66),
            "dome": (5.3, 0, 0.72),
            "shoulder": (0.25, 10.06, 0.87),
            "ridge": (-23.3, 0, 1),
            "portico": (-37.23, 0, 1.28),
            "transept": (0, 16, 0.91),
            "choir": (18, 0, 1.11),
        },
    ),
    "etienne": (
        "0652_6861",
        (4220.91, 1174.11, 0.2),
        ("0241932736", "0241932697"),
        {
            "street": (-6, 1, 2.52),
            "tower": (12.12, -6.29, 1.79),
            "pediment": (3, 0, 2.5),
            "ridge": (22, 0, 1.1),
            "aisle": (24, 11.67, 0.82),
            "transept": (30.36, 12, 1.23),
            "apse": (55, 0, 1.13),
            "chapel": (69, 0, 1.29),
            "clovis": (34.56, 41.02, 4.76),
        },
    ),
    "sorbonne": (
        "0651_6862",
        (3901.27, 967.55, 0.3578),
        ("0241937888", "0241937887"),
        {
            "street": (-31.71, -0.58, 2.61),
            "lantern": (0, 0, 1.58),
            "dome": (3.21, 0, 0.62),
            "shoulder": (0.13, -7.12, 0.62),
            "ridge": (-16.1, -0.38, 1.23),
            "portico": (0, -16, 1.23),
            "transept": (0, 10.92, 0.98),
            "choir": (17, -0.37, 1.06),
            "observatory": (58.41, -47.18, 1.83),
            "terrace": (51.5, -47.3, 1.65),
            "court_lower": (0, -65, 2.1),
            "court_upper": (0, -31, 2.3),
            "west_pavilion": (-19, -46, 1.07),
            "east_pavilion": (19, -46, 1.23),
            "west_wing": (-19, -31, 1.11),
            "east_wing": (19, -31, 1.29),
            "north": (0, -87, 1.24),
        },
    ),
    "arenes": (
        "0652_6861",
        (4599.24, 1354.1, 0.2),
        ("0241932616", "0241932617"),
        {
            "street": (0, 0, 3.25),
            "floor_west": (-9, -7, 1.75),
            "floor_east": (10, 6, 2.01),
            "floor_north": (-1.6, -14, 2.03),
            "floor_south": (4.4, 11.77, 1.75),
        },
    ),
    "samaritaine": (
        "0651_6863",
        (3829.72, -182.95, 0.3612),
        ("0245185614", "0253248234", "2496153242"),
        {
            "street": (0, 8, 2.1),
            "west": (-34, -26, 2.32),
            "side": (33, -32, 1.76),
            "terrace": (0, -6, 1.73),
            "crown": (0, -20, 1.72),
            "wing": (19, -26, 1.57),
            "terrace_ridge": (0, -51, 1.82),
            "ridge_side": (16, -51, 0.94),
            "store": (21, -72, 1.3),
            "atrium": (0, -85, 1.24),
            "north": (1, -104, 1.57),
            "glass_court": (-2, -141, 1.11),
            "rivoli": (2, -154, 1.67),
            "rivoli_terrace": (23, -143, 1.46),
            "court_rivoli": (3, -169, 2.1),
        },
    ),
    "orangerie": (
        "0650_6863",
        (2408.4, -750.25, 0.469),
        ("0245159970",),
        {
            "street": (-57, 0, 2.1),
            "east": (56, 0, 2.1),
            "garden": (0, -11, 2),
            "ridge": (0, 0, 1.11),
            "east_roof": (39, 0, 1.33),
            "west_roof": (-39, 0, 1.33),
            "eave": (2, 7.36, 0.41),
            "north_eave": (2, -7.42, 0.51),
            "pediment": (-51.27, 0, 0.7),
            "east_door": (51.24, 0.15, 0.65),
        },
    ),
    "chevet": (
        "0652_6862",
        (4399.9723, 464.36678, 2.04311323),
        ("0305564421", "0305564422"),
        {
            "street": (3, -74, 1.87),
            "first": (0, -65, 0.81),
            "lateral": (-12, -60.72, 0.92),
            "triforium": (0, -53, 0.96),
            "roof": (0, -36, 1.57),
            "roof_east": (0, -48, 1.68),
            "choir": (7, -42, 1.41),
            "north": (-20.1, -40, 1.52),
            "south": (20.1, -40, 1.52),
        },
    ),
}


def controls(cloud, frame, windows):
    x, z = frame.local(cloud[:, :2]).T
    y, c = cloud[:, 2:].T
    measurements = {}
    for key, (a, b, r) in windows.items():
        valid = (x - a) ** 2 + (z - b) ** 2 <= r * r
        if key == "street" or key.startswith("court_"):
            valid &= c == 2
        elif key.startswith("water_"):
            valid &= c == 9
        elif key.startswith("deck_"):
            valid &= c == 17
        elif key.startswith("roof_"):
            valid &= c == 6
        else:
            valid &= ~np.isin(c, [7, 18])
        if valid.sum() < 5:
            raise ValueError(f"Sparse LiDAR control at {key}")
        heights = np.quantile(y[valid], [0.5, 0.95, 0.99]).round(2)
        measurements[key] = [int(valid.sum()), *heights.tolist()]
    return measurements


def arena_section(cloud, frame):
    """Sample the edge of the sand every ten degrees, in the local frame.

    Low returns continue into the gates. Preserve those observations and
    interpolate the intact wall across the gaps for the adjacent sectors.
    """
    x, z = frame.local(cloud[:, :2]).T
    y, c = cloud[:, 2:].T
    valid = (y > 15) & (y < 28) & (abs(x) < 47) & (abs(z) < 52) & ~np.isin(c, [3, 4, 5, 7, 18])
    x, z, y = x[valid] - 4, z[valid] + 9, y[valid]
    result = []
    for deg in range(0, 360, 10):
        t = np.deg2rad(deg)
        u = x * np.cos(t) + z * np.sin(t)
        v = z * np.cos(t) - x * np.sin(t)
        sand = (abs(v) < 1.6) & (u > 15) & (u < 33) & (y < 19.2)
        if sand.sum() < 18:
            raise ValueError(f"Sparse arena section at {deg} degrees")
        radius = np.quantile(u[sand], 0.98)
        belt = (abs(v) < 1.49) & (abs(u - radius - 1.3) < 0.61)
        result.append(
            [
                deg,
                int(sand.sum()),
                round(float(radius), 3),
                round(float(np.median(y[belt])), 3) if belt.sum() > 3 else None,
            ]
        )
    return result


def arena_crowns(cloud, frame):
    """Height samples only. The inferred trunk locations are modelling choices."""
    x, z = frame.local(cloud[:, :2]).T
    y, c = cloud[:, 2:].T
    out = []
    # Groups against rue Monge, by the stage and beyond the south stand.
    # Preserve the municipal positions when an existing tree is within 3 m.
    for u, v in [
        (-21.0, -37.0),
        (-11.19, -44.81),
        (-9.45, -44.23),
        (8.61, -47.90),
        (35.5, -2.0),
        (41.0, 0.7),
        (30.30, 15.87),
        (25.78, 25.93),
        (-2.51, 30.80),
        (-4.3, 36.4),
        (-28.75, -35.53),
    ]:
        near = (x - u) ** 2 + (z - v) ** 2 < 2.77**2
        heights = y[near & (c == 5)]
        if len(heights) < 15:
            raise ValueError(f"No vegetation confirmed near {(u, v)}")
        out.append([u, v, len(heights), round(float(np.quantile(heights, 0.96)), 2)])
    return out


# A transept or belfry may lie across a 1 km strip boundary. Combine
# the observations before computing quantiles, never average percentiles.
for section in (
    paris_paroisses_survey,
    paris_derniers_survey,
    paris_palais_survey,
    paris_histoire_survey,
    paris_modernes_survey,
    paris_parcs_survey,
    paris_campus_survey,
    paris_central_survey,
    paris_gares_survey,
    paris_butte_survey,
):
    TILES.update(section.TILES)
    if STUDIES.keys() & section.STUDIES.keys():
        raise ValueError("Duplicate survey site")
    STUDIES.update(section.STUDIES)


def strips(values):
    key = values[0]
    return (key,) if isinstance(key, str) else key


def extract(folder):
    wanted = {i for _, _, keys, _ in STUDIES.values() for i in keys}
    outlines = {}
    for shape, props in vec("batiment"):
        suffix = props["cleabs"].removeprefix("BATIMENT000000")
        if suffix in wanted:
            outlines[suffix] = sh.to_wkt(shape, rounding_precision=3)
    if set(outlines) != wanted:
        raise ValueError(f"BD TOPO mismatch {wanted - set(outlines)}")
    result = {}
    waiting = {k: [] for k in STUDIES}
    # Termini extend beyond the usual 336 m crop. Include every measurement
    # disc even after rotation into Lambert axes. Preserve the larger context
    # used by the circular arena and the mill plane fits.
    spans = {
        k: max(168, max(np.hypot(u, v) + radius + 1 for u, v, radius in windows.values()))
        for k, (_, _, _, windows) in STUDIES.items()
    }
    for tile, digest in TILES.items():
        name = f"LHD_FXX_{tile}_PTS_LAMB93_IGN69.copc.laz"
        path = folder / name
        with path.open("rb") as f:
            if hashlib.file_digest(f, "sha256").hexdigest() != digest:
                raise ValueError(f"Unexpected LiDAR strip {name}")
        sites = {k: waiting[k] for k, values in STUDIES.items() if tile in strips(values)}
        with laspy.open(path) as src:
            for chunk in src.chunk_iterator(1000000):
                x, z = np.asarray(chunk.x) - E, N - np.asarray(chunk.y)
                for k, parts in sites.items():
                    a, b, _ = STUDIES[k][1]
                    mask = (abs(x - a) < spans[k]) & (abs(z - b) < spans[k])
                    if mask.any():
                        parts.append(
                            np.column_stack(
                                (
                                    x[mask],
                                    z[mask],
                                    np.asarray(chunk.z)[mask] - DATUM,
                                    np.asarray(chunk.classification)[mask],
                                )
                            )
                        )
        for k, parts in sites.items():
            needed = strips(STUDIES[k])
            if not all(t in TILES for t in needed):
                raise ValueError(f"Unknown LiDAR strip for {k}")
            if tile != max(needed, key=list(TILES).index):
                continue
            _, frame, keys, windows = STUDIES[k]
            points = np.concatenate(parts)
            parts.clear()
            result[k] = {
                "frame": frame,
                "tile": needed[0],
                **({"other_tiles": needed[1:]} if len(needed) > 1 else {}),
                "plots": {i: outlines[i] for i in keys},
                "controls": controls(points, Frame(*frame), windows),
            }
            water = {
                "monceau": ("0000144707",),
                "batignolles": ("2207290775", "0356563931", "0356563930"),
                "champ": ("0000144784", "0000144786"),
                "temple": ("0000144717",),
            }
            if k in water:
                pools = {}
                for shape, props in vec("surface_hydrographique"):
                    number = props["cleabs"].removeprefix("SURF_EAU000000")
                    if number in water[k]:
                        local = sh.transform(shape, Frame(*frame).local)
                        pools[number] = sh.to_wkt(local.simplify(0.35), rounding_precision=3)
                if set(pools) != set(water[k]):
                    raise ValueError(f"Missing pond at {k}")
                result[k]["pools"] = pools
            if k == "canal":
                water_id = "SURF_EAU0000000233712571"
                channel = next(
                    p for p, props in vec("surface_hydrographique") if props["cleabs"] == water_id
                )
                reach = sh.transform(channel, Frame(*frame).local).intersection(
                    sh.box(-30, -224, 29, 171)
                )
                result[k]["reach"] = sh.to_wkt(reach.simplify(0.5), rounding_precision=3)
                result[k]["water_id"] = water_id
            if k == "galette":
                result[k]["axes"] = paris_butte_survey.sail_planes(points, Frame(*frame))
            if k == "arenes":
                result[k]["edge"] = arena_section(points, Frame(*frame))
                result[k]["canopy"] = arena_crowns(points, Frame(*frame))
    if result.keys() != STUDIES.keys():
        raise ValueError(f"Missing survey data {STUDIES.keys() - result.keys()}")
    return result


if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lidar", type=Path, default=DATA / "lidar")
    parser.add_argument("--out", type=Path, default=Path(__file__).with_name("paris_reperes.json"))
    args = parser.parse_args()
    args.out.write_text(json.dumps(extract(args.lidar), indent=2, sort_keys=True) + "\n")
