"""LiDAR HD and BD TOPO field controls for the four phase 5 districts.

Raw files stay outside the release. X east, Z south, Y elevation above
the Paris datum, in metres. See docs/v61/rives.md for the image sources.
"""

import argparse
import hashlib
import json
import math
from pathlib import Path

import laspy
import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_cite_survey import CHECK as NORTH
from paris_cite_survey import ground, solve
from paris_coeur_survey import q
from paris_fetch import DATA, E, N
from paris_lidar import TILES
from paris_pack import DATUM, vec

WINDOWS = {
    "michel": (3943, 444, 62, 54),
    "auxerrois": (3786, -270, 94, 97),
    "royal": (3501, -819, 146, 209),
    "luxembourg": (3460, 1129, 105, 117),
}
CHECK = {
    "0651_6861": "b2d3ccf7c39477e57a7e6f48ac3f2a5c364ab1435f7d94ea1202a5670209b930",
    "0651_6862": NORTH["0651_6862"],
    "0651_6863": TILES["0651_6863"],
    "0651_6864": TILES["0651_6864"],
}
PLOTS = {
    "michel": "BATIMENT0000000241937569",
    "nave": "BATIMENT0000000227876612",
    "aisles": "BATIMENT0000000245184933",
    "porch": "BATIMENT0000000253248238",
    "belfry": "BATIMENT0000000253248241",
    "municipal": "BATIMENT0000000253248245",
    "vestibule": "BATIMENT0000000253248244",
    "gallery": "BATIMENT0000002007520021",
}
POOLS = {
    "royal": "SURF_EAU0000000000144738",
    "luxembourg": "SURF_EAU0000000000144777",
}


def scan():
    pieces = {k: [] for k in WINDOWS}
    for tile, sha in CHECK.items():
        path = DATA / "lidar" / f"LHD_FXX_{tile}_PTS_LAMB93_IGN69.copc.laz"
        with path.open("rb") as f:
            if hashlib.file_digest(f, "sha256").hexdigest() != sha:
                raise ValueError(f"Unexpected Paris strip {tile}")
        with laspy.open(path) as src:
            lo = N - src.header.maxs[1]
            hi = N - src.header.mins[1]
            for chunk in src.chunk_iterator(1000000):
                x, z = np.asarray(chunk.x) - E, N - np.asarray(chunk.y)
                for name, (u, v, w, h) in WINDOWS.items():
                    if v - h > hi or v + h < lo:
                        continue
                    sel = (abs(x - u) < w) & (abs(z - v) < h)
                    if sel.any():
                        pieces[name].append(
                            np.column_stack(
                                (
                                    x[sel],
                                    z[sel],
                                    np.asarray(chunk.z)[sel] - DATUM,
                                    np.asarray(chunk.classification)[sel],
                                )
                            )
                        )
    return {k: np.concatenate(parts) for k, parts in pieces.items()}


def local(frame, data):
    u, v = Frame(*frame).local(data[:, :2]).T
    return u, v, data[:, 2], data[:, 3]


def fountain(data, outline):
    # The long northern edge, not the centroid of the residential block.
    xy = np.array(outline.exterior.coords)[:-1]
    # Select the two ends of the street face, independent of ring direction.
    _, b = Frame(3941.95, 440.4, 0.595).local(xy).T
    ends = xy[abs(b) < 0.15]
    ends = ends[ends[:, 0].argsort()]
    delta = ends[-1] - ends[0]
    frame = [
        *((ends[-1] + ends[0]) / 2).round(3).tolist(),
        round(math.atan2(delta[1], delta[0]), 6),
    ]
    u, v, y, c = local(frame, data)

    def ledge(h):
        m = (abs(u) < 8.05) & (v > -1.55) & (v < 0.3) & (abs(y - h) < 0.19)
        return q(y[m])

    front = (abs(u) < 9) & (v > -18) & (v < -8) & (c == 2) & (abs(y - 7.83) < 0.23)
    dragons = []
    for side in (-1, 1):
        m = (
            (abs(u - 5.73 * side) < 1.76)
            & (v > -7.3)
            & (v < -4.8)
            & (y > 9.6)
            & (y < 11.61)
        )
        dragons.append([q(u[m]), q(v[m]), q(y[m], 0.99)])
    crown = (abs(u) < 2) & (v > -0.7) & (v < 0.61) & (y > 32)
    return {
        "frame": frame,
        "ground": ground(u, v, y, front),
        "width": round(float(np.linalg.norm(delta)), 3),
        "dragons": dragons,
        "steps": [
            q(y[(v < -2) & (v > -6.7) & (abs(u) < 4) & (abs(y - level) < 0.14)])
            for level in (8.35, 9.24, 10.06)
        ],
        "sill": ledge(14.36),
        "arch": ledge(22.40),
        "cornice": ledge(25.57),
        "attic": ledge(30.22),
        "crest": q(y[crown], 1),
    }


def municipal(data):
    # The projecting town hall and the church are not parallel. The old
    # mass model had propagated the belfry height onto the municipal ridge.
    frame = [3758.021, -330.131, 0.472435]
    u, v, y, c = local(frame, data)
    roof = (u > 6.1) & (u < 13.2) & (abs(v - 1.42) < 5) & (y > 28.3)
    peak, pitch, shift = solve(
        lambda b: b[0] - b[1] * abs(v[roof] - b[2]) - y[roof], [36.3, 1.52, 1.43]
    )
    finial = (abs(u - 6) < 2) & (abs(v - shift) < 2) & (y > 37.4)
    porch = (u > 1) & (u < 4) & (abs(v) < 6) & (abs(y - 17.5) < 0.5)
    step = (u > 1) & (u < 4) & (c == 2) & (abs(v) < 9)
    cornice = (abs(u - 5.25) < 0.75) & (abs(abs(v - shift) - 11.4) < 3.6)
    if not (
        35 < peak < 37 and 1.4 < pitch < 1.85 and 1 < shift < 2 and finial.sum() > 5
    ):
        raise ValueError("Unexpected municipal gable")
    return {
        "frame": frame,
        "roof": [round(float(t), 5) for t in (peak, pitch, shift)],
        "ridge_count": int(roof.sum()),
        "porch": q(y[porch]),
        "step": q(y[step]),
        "cornice": q(y[cornice & (abs(y - 22.95) < 0.95)]),
        "finial": q(y[finial], 0.998),
    }


def church(data):
    # A double slope over the west nave. The centre of the transverse
    # ridge fixes the longitudinal origin. Keep the two towers separate.
    frame = [3772.4, -265.3, round(math.radians(11.57), 6)]
    u, v, y, c = local(frame, data)
    band = (u > -26) & (u < -6) & (abs(v) < 5) & (y > 27.5) & (y < 36.4)

    def err(b):
        peak, pitch, shift, drift = b
        return peak - pitch * abs(v[band] - shift - drift * u[band]) - y[band]

    peak, pitch, shift, drift = solve(err, [36.22, 1.58, 0, 0.01])
    ridge = (abs(u - 1) < 4.4) & (v > 7) & (v < 17) & (y > 28) & (y < 36.4)
    cross, rise, dx = solve(
        lambda b: b[0] - b[1] * abs(u[ridge] - b[2]) - y[ridge], [36, 1.85, 1.1]
    )
    square = (
        (c == 2)
        & (u > -45.3)
        & (u < -37.3)
        & (v > -35)
        & (v < 15)
        & (abs(y - 7.81) < 0.37)
    )

    def box(a, b, x, z):
        return (u > a) & (u < b) & (v > x) & (v < z)

    roof = box(-35.25, -26, -33.95, -24.94) & (y > 45.55)
    clock = box(-4, 14, 5.9, 13) & (y > 40.25)
    porch = box(-35.8, -31, -7, 7)
    if not (
        35.5 < peak < 36.7
        and 1.38 < pitch < 1.91
        and 0.3 < dx < 2
        and 35.5 < cross < 36.7
    ):
        raise ValueError("Unexpected nave or crossing")
    return {
        "frame": frame,
        "ground": ground(u, v, y, square),
        "roof": [round(float(t), 5) for t in (peak, pitch, shift, drift)],
        "ridge_count": int(band.sum()),
        "ridge_mad": q(abs(err([peak, pitch, shift, drift]))),
        "cross": [round(float(t), 5) for t in (cross, rise, dx)],
        "porch": q(y[porch & (abs(y - 18.22) < 0.24)]),
        "threshold": q(y[porch & (c == 2) & (abs(y - 8.42) < 0.17)]),
        "finial": q(y[box(-31, -22, -8, 8)], 1),
        "tower": [q(u[clock]), q(v[clock]), q(y[clock], 0.998)],
        "belfry": [q(u[roof]), q(v[roof]), q(y[roof], 0.997)],
        "belfry_count": int(roof.sum()),
        "municipal": municipal(data),
        "aisle": q(y[box(-24, -8, 11, 15)], 0.91),
    }


def columns(u, v, y):
    # The high returns define a transverse and a longitudinal ramp.
    # Fit them independently, rejecting people and the railings.
    high = (abs(u) < 32.6) & (v > 141.5) & (v < 183.3) & (y > 7.72) & (y < 10.22)
    x, z, h = u[high], v[high], y[high]
    east = (abs(x - 19.96) < 0.48) & (abs(h - 9.38 - 0.022 * (z - 162)) < 0.32)
    across = (abs(z - 152.95) < 0.47) & (abs(h - 8.51 - 0.04 * x) < 0.37)

    def line(t, sel):
        slope, origin = solve(lambda a: h[sel] - t[sel] * a[0] - a[1], [0.02, 7])
        return [round(float(slope), 6), round(float(origin), 4)]

    # Nominal 3.19 m interval from the architectural grid. A second fit
    # to the sinusoids of both measured ranks checks the centres.
    step = 3.19
    x0 = q(x[east]) - 16 * step
    z0 = q(z[across]) - 3 * step

    def phase(t, sel, start):
        delta = (t[sel] - start + step / 2) % step - step / 2
        return start + q(delta[abs(delta) < 0.6])

    x0 = phase(x, across, x0)
    z0 = phase(z, east, z0)
    if not (
        -31.45 < x0 < -30.85
        and 143.04 < z0 < 143.72
        and min(east.sum(), across.sum()) > 70
    ):
        raise ValueError(f"Unresolved court grid {x0}, {z0}")
    return {
        "first": [round(x0, 3), round(z0, 3)],
        "step": step,
        "across": line(x, across),
        "east": line(z, east),
        "samples": [int(across.sum()), int(east.sum())],
    }


def garden(data, pool, royal):
    x, z = pool.centroid.coords[0]
    frame = [round(x, 3), round(z, 3), round(math.radians(19.6 if royal else 2.35), 6)]
    u, v, y, c = local(frame, data)
    r = np.hypot(u, v)
    path = ((r > 14) & (r < 18)) if royal else ((r > 26) & (r < 32))
    surface = ground(u, v, y, path & (c == 2))
    result = {"frame": frame, "ground": surface, "area": round(pool.area, 3)}
    if not royal:
        # A hole in the cloud is not a reading of the water height.
        # Derive the water line from the apron and preserve the eight sides.
        gap = r < 21
        result["central_returns"] = int(gap.sum())
        # A small cluster survives over the sculpted cup, including its
        # recessed centre. Use the extents of the rim, not the water void.
        upper = (r < 1.6) & (y > 19.5)
        if upper.sum() < 7 or not 19.8 < q(y[upper], 0.99) < 20.25:
            raise ValueError("Unresolved central bowl")
        x, z = (np.percentile(axis[upper], [0, 100]) for axis in (u, v))
        result["cup"] = [
            round(float(x.mean()), 3),
            round(float(z.mean()), 3),
            round(float(np.ptp(x) + np.ptp(z)) / 4, 3),
            q(y[upper], 0.99),
        ]
        result["cup_count"] = int(upper.sum())
        result["water"] = round(surface["plane"][2] - 0.11, 3)
        result["terrace"] = [
            q(y[(c == 2) & (abs(u - sign * 51) < 2.7) & (abs(v) < 34)])
            for sign in (-1, 1)
        ]
        return result

    # The cadastral octagon generalises a *round* coping. Fit its
    # elevated returns, avoiding the chairs outside it.
    edge = (r > 11.8) & (r < 13.45) & (y > 7.38) & (y < 7.56)
    dx, dz, radius = solve(
        lambda a: np.hypot(u[edge] - a[0], v[edge] - a[1]) - a[2], [0, 0, 12.6], 0.075
    )
    court = (abs(u) < 34) & (v > 140) & (v < 190)
    floor = (
        court
        & ((v < 143) | (v > 187) | (abs(u) > 31))
        & (c == 2)
        & (abs(y - 7.11) < 0.24)
    )
    gallery = (abs(u) < 32) & (v > 111.9) & (v < 140.5)
    features = []
    for mid in (-20.3, 18.3):
        sphere = (
            (abs(u - mid) < 3.35) & (abs(v - 126.93) < 3.36) & (abs(y - 8.84) < 0.14)
        )
        features.append([q(u[sphere]), q(v[sphere]), q(y[sphere], 0.94)])
    if not (12.05 < radius < 13.25 and abs(dx) + abs(dz) < 0.85):
        raise ValueError("Unexpected garden rim")
    result.update(
        circle=[round(float(t), 3) for t in (dx, dz, radius)],
        rim_count=int(edge.sum()),
        coping=q(y[edge]),
        water=round(surface["plane"][2] - 0.11, 3),
        columns=columns(u[court], v[court], y[court]),
        court=ground(u, v, y, floor),
        gallery=q(y[gallery & (abs(y - 13.84) < 0.16)]),
        parapet=q(y[gallery & (abs(y - 14.79) < 0.09)]),
        spheres=features,
    )
    return result


def fit(data):
    shapes = {}
    for layer, ids in (("batiment", PLOTS), ("surface_hydrographique", POOLS)):
        names = {v: k for k, v in ids.items()}
        for geom, record in vec(layer):
            if record["cleabs"] in names:
                (ring,) = sh.get_parts(geom)
                shapes[names[record["cleabs"]]] = ring
    result = {
        "polygons": {k: sh.to_wkt(g, rounding_precision=3) for k, g in shapes.items()},
        "michel": fountain(data["michel"], shapes["michel"]),
        "auxerrois": church(data["auxerrois"]),
    }
    for key in POOLS:
        result[key] = garden(data[key], shapes[key], key == "royal")
    for key, points in data.items():
        result[key]["returns"] = len(points)
        print(key, result[key], flush=True)
    return result


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument(
        "--output", type=Path, default=Path(__file__).with_name("paris_rives.json")
    )
    args = p.parse_args()
    args.output.write_text(
        json.dumps(fit(scan()), sort_keys=True, allow_nan=False, indent=2) + "\n"
    )
