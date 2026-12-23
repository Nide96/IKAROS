"""Reproducible external controls for three Paris landmarks (0.22, phase 4).

Coordinates in metres. Only the derived measurements and BD TOPO outlines
are needed by paris_cite.py. See docs/v60/cite.md for the source images and
where photographic interpretation replaces incomplete sampling.
"""

import argparse
import hashlib
import json
from pathlib import Path

import laspy
import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_coeur_survey import q
from paris_fetch import DATA, E, N
from paris_lidar import TILES
from paris_pack import DATUM, vec
from scipy.optimize import least_squares

WINDOWS = {
    "chapelle": ("0651_6862", 4042, 195, 53, 60),
    "republique": ("0653_6864", 5432, -1141, 129, 75),
    "bourse": ("0651_6863", 3887, -632, 88, 83),
}
CHECK = {
    "0651_6862": "655161ab855af3a7cab9f18e72798a61d12758263a99e805db6fcb9c1a319574",
    "0653_6864": "e19ef6abaffee5678ee73941695b488686c07a0021c2ca8fbc62cca3eed5b1f5",
    "0651_6863": TILES["0651_6863"],
}
PLOTS = {
    "chapelle": "BATIMENT0000000245190033",
    "republique": "BATIMENT0000000000159108",
    "rotunda": "BATIMENT0000000000161034",
    "dome": "BATIMENT0000000000161035",
}


def observations(key):
    tile, x, z, w, h = WINDOWS[key]
    path = DATA / "lidar" / f"LHD_FXX_{tile}_PTS_LAMB93_IGN69.copc.laz"
    with path.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != CHECK[tile]:
            raise ValueError(f"LiDAR tile changed: {tile}")
    parts = []
    with laspy.open(path) as src:
        for chunk in src.chunk_iterator(1000000):
            a, b = np.asarray(chunk.x) - E, N - np.asarray(chunk.y)
            sel = (abs(a - x) < w) & (abs(b - z) < h)
            if sel.any():
                parts.append(
                    np.column_stack(
                        (
                            a[sel],
                            b[sel],
                            np.asarray(chunk.z)[sel] - DATUM,
                            np.asarray(chunk.classification)[sel],
                        )
                    )
                )
    return np.concatenate(parts)


def solve(error, seed, scale=0.045):
    fit = least_squares(error, seed, loss="soft_l1", f_scale=scale)
    if not fit.success or not np.isfinite(fit.x).all():
        raise ValueError("Unresolved profile")
    return fit.x


def ground(u, v, y, sel):
    if sel.sum() < 500:
        raise ValueError("Insufficient ground samples")
    m = np.column_stack((u[sel], v[sel], np.ones(sel.sum())))
    beta = solve(lambda a: m @ a - y[sel], [0, 0, q(y[sel])])
    return {
        "plane": beta.round(6).tolist(),
        "count": int(sel.sum()),
        "mad": q(abs(y[sel] - m @ beta)),
    }


def chapel(data):
    # The line of intersection of the two slate planes supplies the
    # orientation. Centre the roof on it, accounting for the tapering finial.
    x, z, y, c = data.T
    i = (y > 61) & (np.hypot(x - 4043, z - 197) < 3)
    peak = np.array([q(x[i]), q(z[i])])
    u, v = Frame(*peak, 0.547).local(data[:, :2]).T
    band = (abs(u) < 10) & (abs(u) > 3.2) & (abs(v) < 5.2) & (y > 36) & (y < 45)
    pts = data[band, :2] - peak

    def residual(a):
        angle, offset, rise, top = a
        delta = pts @ [-np.sin(angle), np.cos(angle)]
        return top - rise * abs(delta - offset) - y[band]

    angle, off, rise, top = solve(residual, [0.547, 0, 1.65, 45])
    center = peak + off * np.array([-np.sin(angle), np.cos(angle)])
    frame = [*np.round(center, 3).tolist(), round(float(angle), 6)]
    u, v = Frame(*frame).local(data[:, :2]).T
    radius = np.hypot(u, v)
    tip = q(y[i], 1)
    porch = (u < -17.5) & (u > -21.2) & (abs(v) < 5) & (y > 34) & (y < 35)
    terrace = (radius < 15) & (abs(v) > 5.6) & (y > 34.3) & (y < 34.99)
    towers = (abs(u + 15.4) < 2.2) & (abs(v) < 8.6) & (y > 43.4)
    street = (c == 2) & (v > 8.5) & (v < 16.6) & (abs(u) < 22) & (y > 5.45) & (y < 7.8)
    if not (
        44.5 < top < 45.6
        and 1.55 < rise < 1.78
        and 67.7 < tip < 70
        and band.sum() > 850
    ):
        raise ValueError("Unexpected Sainte-Chapelle roof")
    north = (u > 0) & (u < 25) & (v > -17) & (v < -11) & (y > 17)
    east = (u > 30.7) & (u < 34) & (v > -4) & (v < 15) & (y > 26)
    pavilion = (u > 30) & (u < 35) & (v > 18) & (v < 24) & (y > 27)
    return {
        "frame": frame,
        "roof": round(float(top), 3),
        "pitch": round(float(rise), 5),
        "gallery": q(y[north]),
        "wing": q(y[east], 0.96),
        "pavilion": q(y[pavilion], 0.96),
        "gallery_count": int(north.sum()),
        "wing_count": int(east.sum()),
        "roof_count": int(band.sum()),
        "roof_mad": q(abs(residual([angle, off, rise, top]))),
        "porch": q(y[porch]),
        "parapet": q(y[terrace]),
        "west": q(y[towers], 0.995),
        "finial": tip,
        "upper_count": int(i.sum()),
        "ground": ground(u, v, y, street),
    }


def republic(data):
    x, z, y, c = data.T
    # Fit the near-circular drip line under Marianne. The top return
    # is the raised branch, about two metres off the axis of the plinth.
    r = np.hypot(x - 5431.9, z + 1141)
    lip = (r > 2.5) & (r < 3.75) & (y > 23.97) & (y < 24.34)
    a, b, rim = solve(
        lambda t: np.hypot(x[lip] - t[0], z[lip] - t[1]) - t[2],
        [5432, -1141, 3.0],
        0.09,
    )
    # Estimate the horizontal orientation from the projection of the lion.
    front = (r > 6.15) & (r < 8.5) & (y > 12.85) & (y < 14.42)
    angle = np.arctan2(a - q(x[front]), q(z[front]) - b)
    frame = [round(float(a), 3), round(float(b), 3), round(float(angle), 6)]
    u, v = Frame(*frame).local(data[:, :2]).T
    d = np.hypot(u, v)
    approach = (
        (c == 2) & (d > 13) & (abs(v) < 17) & (abs(u) < 23) & (abs(y - 10) < 0.55)
    )
    paving = ground(u, v, y, approach)
    north = (
        (c == 2) & (u > -24) & (u < 29) & (v < -19) & (v > -39) & (abs(y - 10) < 0.55)
    )
    ramp = ground(u, v, y, north)
    top = (y > 31) & (d < 3.3)
    base = (d < 9.5) & (d > 7.7) & (y > 10.44) & (y < 10.64)
    crown = (y > 25.4) & (y < 25.82) & (d < 2.8)
    tip = q(y[top], 1)
    if not (
        0.59 < angle < 0.94
        and 2.45 < rim < 3.55
        and 24.3 < tip - paving["plane"][2] < 25.6
    ):
        raise ValueError(f"Unexpected monument axis: {frame}, {rim}")
    return {
        "frame": frame,
        "ground": paving,
        "ramp": ramp,
        "ring": q(y[base]),
        "moulding": q(y[lip]),
        "lip_count": int(lip.sum()),
        "bench": q(y[(d > 5.9) & (d < 6.7) & (y > 14.68) & (y < 15.2)]),
        "crown": q(y[crown]),
        "olive": tip,
        "upper_count": int(top.sum()),
        "branch": [q(u[top & (y > 34)]), q(v[top & (y > 34)])],
    }


def garden_join(data):
    # A ramp and a flat slab assign different heights to two shared XZ
    # vertices. Measure the pavement directly at those positions. The
    # second vertex is on the boundary of both 128 m tiles.
    stations = []
    for x, z in [(3949.05737, -672.88055), (3937.76514, -640.0)]:
        sel = (data[:, 3] == 2) & (np.hypot(data[:, 0] - x, data[:, 1] - z) < 1.9)
        if sel.sum() < 120:
            raise ValueError("Insufficient ground returns west of the garden")
        stations.append([x, z, q(data[sel, 2]), int(sel.sum())])
    return stations


def exchange(data):
    x, z, y, c = data.T
    r = np.hypot(x - 3887.3, z + 632.2)
    # Fit the two horizontal offsets against the circular glass ribs.
    # A local cubic is only used to centre the cloud, not for rendering.
    band = (r > 7) & (r < 14) & (y > 36.77) & (y < 42.4)

    def err(t):
        d = np.hypot(x[band] - t[0], z[band] - t[1]) - 10.0
        return np.polyval(t[2:], d) - y[band]

    center = solve(err, [3887.3, -632.2, 0, -0.04, -0.65, 40.1])
    a, b = center[:2]
    d = np.hypot(x - a, z - b)
    # Estimate the portico orientation from the centre of its pediment.
    ped = (x < 3857) & (d > 33.65) & (d < 38.8) & (y > 27.5) & (y < 33)
    angle = np.arctan2(b - q(z[ped]), a - q(x[ped]))
    frame = [round(float(a), 3), round(float(b), 3), round(float(angle), 6)]
    u, v = Frame(*frame).local(data[:, :2]).T
    levels = []
    for radius in (0.3, 1, 3, 5, 6, 6.6, 8, 10, 12, 14, 15, 16, 17, 18, 19, 19.65):
        m = (abs(d - radius) < 0.18) & (y > 26.9) & (y > 44.7 - 0.048 * d * d - 3.85)
        levels.append([radius, q(y[m])])
    lookout = (d > 32) & (d < 40) & (v > 22) & (u > 12) & (y > 34.63) & (y < 34.99)
    col = [q(u[lookout]), q(v[lookout])]
    cage = (np.hypot(u - col[0], v - col[1]) < 2) & (y > 35)
    sidewalk = (c == 2) & (abs(y - 8.8) < 0.24) & (d > 34.2) & (d < 41)
    wall = (d > 32.2) & (d < 33.9) & (y > 12) & (y < 21.7)
    if not (
        lookout.sum() > 100
        and 0.26 < angle < 0.47
        and band.sum() > 5000
        and 44.65 < levels[0][1] < 45.65
        and 28 < levels[-1][1] < 30.75
    ):
        raise ValueError(f"Recheck dome: {frame} {levels} {lookout.sum()}")
    return {
        "frame": frame,
        "ground": ground(u, v, y, sidewalk),
        "garden_join": garden_join(data),
        "profile": levels,
        "wall": q(d[wall]),
        "cornice": q(y[(d > 32.8) & (d < 34.2) & (abs(y - 22.24) < 0.17)]),
        "roof_count": int(band.sum()),
        "roof_mad": q(abs(err(center))),
        "column": col,
        "platform": q(y[lookout]),
        "column_count": int(lookout.sum()),
        "crown": q(y[cage], 1, 2),
        "pediment": q(y[ped], 0.997),
    }


def fit():
    outlines = {}
    for geom, meta in vec("batiment"):
        if meta["cleabs"] in PLOTS.values():
            (ring,) = sh.get_parts(geom)
            outlines[meta["cleabs"]] = sh.to_wkt(ring, rounding_precision=3)
    study = {"polygons": {k: outlines[v] for k, v in PLOTS.items()}}
    for key, model in zip(WINDOWS, (chapel, republic, exchange), strict=True):
        data = observations(key)
        study[key] = dict(returns=len(data), **model(data))
        print(key, study[key], flush=True)
    return study


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument(
        "--output", type=Path, default=Path(__file__).with_name("paris_cite.json")
    )
    args = p.parse_args()
    args.output.write_text(
        json.dumps(fit(), sort_keys=True, allow_nan=False, indent=2) + "\n"
    )
