"""Extract a compact control survey of Beaubourg from IGN HD and BD TOPO.

The roof and each of the six landings are independent observations. Keep
the lower Piazza apart from the elevated north and south street levels.
Run offline with the same Paris source caches as paris_pack.py.
"""

import argparse
import gzip
import hashlib
import json
from pathlib import Path

import laspy
import numpy as np
import shapely as sh
from paris_beaubourg_frame import BOUNDS, centre, merri
from paris_fetch import DATA, E, N
from paris_lidar import TILES
from paris_pack import DATUM, vec
from scipy.optimize import least_squares
from scipy.spatial import cKDTree

TILE = "0652_6863"
PLOTS = {
    "centre": "0000161473",
    "atelier": "0245158319",
    "merri": "0245159757",
    "ircam": "0245157966",
    "ircam_n": "0245157963",
    "ircam_tip": "0245157869",
    "west": "0245157975",
}
BASIN = "SURF_EAU0000000000144778"


def observations():
    path = DATA / "lidar" / f"LHD_FXX_{TILE}_PTS_LAMB93_IGN69.copc.laz"
    with path.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != TILES[TILE]:
            raise ValueError(f"Unexpected IGN tile {TILE}")
    x0, z0, x1, z1 = BOUNDS
    with laspy.open(path) as f:
        for chunk in f.chunk_iterator(1000000):
            x, z = np.asarray(chunk.x) - E, N - np.asarray(chunk.y)
            hit = (x > x0) & (x < x1) & (z > z0) & (z < z1)
            if hit.any():
                yield np.column_stack(
                    (
                        x[hit],
                        z[hit],
                        np.asarray(chunk.z)[hit] - DATUM,
                        np.asarray(chunk.classification)[hit],
                    )
                )


def plots():
    keys = {v: k for k, v in PLOTS.items()}
    result = {}
    for g, r in vec("batiment"):
        name = keys.get(r["cleabs"][-10:])
        if name and r["etat_de_l_objet"] == "En service":
            result[name] = sh.to_wkt(sh.get_parts(g)[0], rounding_precision=3)
    if set(result) != set(PLOTS):
        raise ValueError("Missing or unexpected BDTOPO building")
    pool = next(g for g, r in vec("surface_hydrographique") if r["cleabs"] == BASIN)
    if not 603 < pool.area < 604:
        raise ValueError("Check the outline of the Stravinsky basin")
    return result, sh.to_wkt(sh.get_parts(pool)[0], rounding_precision=3)


def value(a, q=0.5):
    if len(a) < 8:
        raise ValueError("Insufficient LiDAR support")
    return round(float(np.quantile(a, q)), 3)


def building(data):
    u, v = centre.local(data[:, :2]).T
    h = data[:, 2]
    # The upper row of anchor pins coincides with the 12.8 m bays.
    pins = []
    for i in range(1, 13):
        nominal = -82.48 + 12.8 * i
        floor = 9.18 + 7 * ((i - 1) // 2)
        q = (u < -31) & (u > -36) & (abs(v - nominal) < 0.75) & (h > floor + 3.1)
        if q.sum() >= 8:
            pins.append((i, value(v[q])))
    if len(pins) < 8:
        raise ValueError("Missing external ties")
    origin = round(float(np.median([v0 - 12.8 * i for i, v0 in pins])), 3)
    # The metal sole and curved upper skin give two separate return bands.
    landings = []
    for i in range(6):
        middle = origin + (1.5 + 2 * i) * 12.8
        sel = (abs(v - middle) < 5.35) & (abs(u + 33.42) < 2.78)
        ref = 9.18 + 7 * i
        foot = sel & (abs(h - ref) < 0.24)
        tube = sel & (abs(h - ref - 2.85) < 1.2)
        sample = sel & (abs(h - ref - 1.3) < 2.35)
        landings.append(
            {
                "floor": value(h[foot]),
                "crown": value(h[tube], 0.96),
                "edges": [value(u[sample], k) for k in (0.007, 0.993)],
                "hits": int(sample.sum()),
            }
        )
    # Four circular cooling stacks. Use the ring echoes above the plant
    # room to recover the centre. Preserve the open throat in the model.
    stacks = []
    for guess in [7.1, 19.9, 32.7, 45.5]:
        q = (np.hypot(u - 24.65, v - guess) < 5.7) & (h > 60.3)
        x, y = u[q], v[q]

        def residual(p, x=x, y=y):
            return np.hypot(x - p[0], y - p[1]) - p[2]

        fit = least_squares(residual, [24.65, guess, 3.8], loss="soft_l1", f_scale=0.11)
        center = fit.x[:2]
        if len(x) < 80 or abs(center[1] - guess) > 1.3:
            raise ValueError("Unstable cooling tower fit")
        stacks.append([*np.round(center, 3), value(h[q], 0.993), int(q.sum())])
    terraces = []
    for i in range(13):
        q = (
            (abs(v - (origin + (i + 0.5) * 12.8)) < 5.7)
            & (abs(u + 14) < 6.4)
            & (h > 30)
        )
        terraces.append(value(h[q]))
    roof = (h > 35) & (abs(v) < 83.9) & (abs(u - 0.5) < 30.6)
    # Upper lift heads flank the service face. Segment the two height
    # modes separately, not as one solid wall above all the ducts.
    heads = []
    for lo, hi, top in [
        (-62, -58, 58.65),
        (-56, -52, 58.65),
        (-52, -45, 59.6),
        (34, 41, 59.6),
        (41, 45, 58.65),
        (46, 51, 58.65),
        (51, 56, 56.35),
    ]:
        q = (u > 29.9) & (u < 37.3) & (v > lo) & (v < hi) & (abs(h - top) < 0.28)
        if q.sum() < 50:
            raise ValueError(f"Unresolved service roof at {lo}")
        heads.append(
            [
                value(u[q], 0.012),
                value(v[q], 0.012),
                value(u[q], 0.988),
                value(v[q], 0.988),
                value(h[q]),
                int(q.sum()),
            ]
        )
    mezz = (u > -9.38) & (u < -5.6) & (v > 0) & (v < 29) & (abs(h - 44.3) < 0.24)
    return {
        "lift_heads": heads,
        "court_gallery": value(h[mezz]),
        "gutter": value(h[(abs(u + 29.9) < 0.52) & (abs(h - 50.85) < 0.24)]),
        "pins": pins,
        "first": origin,
        "landings": landings,
        "stacks": stacks,
        "terraces": terraces,
        "plant": value(h[roof & (abs(h - 55.6) < 0.28) & (u > 0)]),
        "ridge": value(h[roof & (abs(h - 51.3) < 0.33) & (u < 0)]),
        "hits": int(roof.sum()),
    }


def church(data):
    u, v = merri.local(data[:, :2]).T
    h = data[:, 2]
    nave = (u > -26) & (u < 22) & (abs(u + 1) > 7) & (abs(v - 0.36) < 4.0) & (h > 31)
    crossing = (abs(u + 1.25) < 4.1) & (v > -12) & (v < 14) & (abs(v) > 5.2) & (h > 30)

    def roof(q, w):
        def residual(p):
            return h[q] - p[0] + abs(w[q] - p[1]) * p[2]

        fit = least_squares(residual, [39, 0.0, 1.5], loss="soft_l1", f_scale=0.095)
        return {
            "parameters": fit.x.round(4).tolist(),
            "hits": int(q.sum()),
            "residual": value(abs(fit.fun)),
        }

    tower = (abs(u + 30.5) < 3.7) & (abs(v - 7.9) < 4.1) & (h > 34)
    return {
        "nave": roof(nave, v),
        "transept": roof(crossing, u),
        "tower": value(h[tower], 0.992),
    }


def paving(data):
    g = data[data[:, 3] == 2]
    uv = centre.local(g[:, :2])
    sample = cKDTree(uv)
    width = [-92, -86, -82, -79, -76, -70, -64, -58, -52, -46, -41, -36]
    length = [-65, -46, -22, 0, 22, 44, 55]

    def y(x, z):
        dist, idx = sample.query([x, z], k=25)
        if dist[-1] > 4:
            raise ValueError(f"No ground coverage at {x},{z}")
        return value(g[idx, 2])

    levels = [[y(x, z) for x in width] for z in length]
    pool = merri.local(g[:, :2])
    q = (abs(pool[:, 0] - 17.2) < 7.8) & (abs(pool[:, 1] + 60.8) < 16.2)
    rim = (abs(pool[:, 0] - 17.2) < 10.3) & (abs(pool[:, 1] + 60.8) < 18.4) & ~q
    if q.sum() < 20:
        raise ValueError("No dry-bed echoes")
    return {
        "u": width,
        "v": length,
        "y": levels,
        "street": [y(-87, -87), y(-40, -83), y(-37, 77), y(-80, 79)],
        "basin": [value(g[q, 2]), value(g[rim, 2])],
        "rim_hits": int(rim.sum()),
    }


def survey(data):
    footprints, outline = plots()
    built = data[np.isin(data[:, 3], (1, 6))]
    u, v = centre.local(built[:, :2]).T
    h = built[:, 2]
    atelier = (abs(u + 64) < 11.1) & (abs(v + 79.8) < 10.6) & (h > 10)
    return {
        "tile": TILE,
        "points": len(data),
        "buildings": footprints,
        "basin": outline,
        "museum": building(built[(abs(u) < 46) & (abs(v) < 91)]),
        "saint_merri": church(
            built[(abs(built[:, 0] - 4475) < 46) & (abs(built[:, 1] + 211) < 36)]
        ),
        "studio": [value(h[atelier], 0.25), value(h[atelier], 0.985)],
        "piazza": paving(data),
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--output",
        type=Path,
        default=Path(__file__).with_name("paris_beaubourg.json.gz"),
    )
    args = parser.parse_args()
    study = survey(np.concatenate(list(observations())))
    print(
        study["points"],
        study["museum"],
        study["saint_merri"],
        study["studio"],
        study["piazza"]["basin"],
    )
    args.output.write_bytes(
        gzip.compress(
            json.dumps(study, sort_keys=True, allow_nan=False).encode(), mtime=0
        )
    )
