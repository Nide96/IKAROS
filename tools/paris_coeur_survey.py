"""Local metric controls for the Tuileries, Saint-Jacques and two fountains.

Read only the three IGN HD tiles used here. The fitted controls, not the raw
cloud or photographs, are needed to repack either district. See docs/v59.
"""

import argparse
import gzip
import hashlib
import json
from pathlib import Path

import laspy
import numpy as np
import shapely as sh
from scipy.optimize import least_squares

from paris_beaubourg_frame import Frame
from paris_fetch import DATA, E, N
from paris_lidar import TILES
from paris_pack import DATUM, vec

WINDOWS = {
    "oct": (2517, -834, 63, 60),
    "round": (2894, -648, 38, 38),
    "car": (3212, -504, 104, 100),
    "tour": (4330, -93, 72, 65),
    "inn": (4271, -386, 65, 56),
    "palm": (4208, -38, 55, 50),
}
BLOCKS = {
    "0650_6863": ("oct", "round"),
    "0651_6863": ("car",),
    "0652_6863": ("tour", "inn", "palm"),
}
BASIN = "SURF_EAU0000000000144737"
ROUND = "SURF_EAU0000000000144719"
BELL = "BATIMENT0000000245157308"


def returns():
    for tile, names in BLOCKS.items():
        path = DATA / "lidar" / f"LHD_FXX_{tile}_PTS_LAMB93_IGN69.copc.laz"
        with path.open("rb") as stream:
            if hashlib.file_digest(stream, "sha256").hexdigest() != TILES[tile]:
                raise ValueError(f"Unexpected LiDAR data for {tile}")
        pieces = {name: [] for name in names}
        with laspy.open(path) as src:
            for chunk in src.chunk_iterator(1000000):
                x = np.asarray(chunk.x) - E
                z = N - np.asarray(chunk.y)
                for name in names:
                    a, b, w, h = WINDOWS[name]
                    ok = (abs(x - a) < w) & (abs(z - b) < h)
                    if ok.any():
                        pieces[name].append(
                            np.column_stack(
                                (
                                    x[ok],
                                    z[ok],
                                    np.asarray(chunk.z)[ok] - DATUM,
                                    np.asarray(chunk.classification)[ok],
                                )
                            )
                        )
        for key in names:
            yield key, np.concatenate(pieces[key])


def plot(layer, identifier):
    for geom, meta in vec(layer):
        if meta["cleabs"] == identifier:
            (g,) = sh.get_parts(geom)
            return sh.from_wkt(sh.to_wkt(g, rounding_precision=3))
    raise ValueError(f"Missing BD TOPO object {identifier}")


def q(samples, frac=0.5, least=5):
    if len(samples) < least:
        raise ValueError(f"Only {len(samples)} echoes")
    return round(float(np.quantile(samples, frac)), 3)


def water_level(data, basin, *, round_pool=False):
    if round_pool:
        if not 1238 < basin.area < 1241:
            raise ValueError("Check BD TOPO round basin")
    elif not 3224 < basin.area < 3227 or len(basin.exterior.coords) != 9:
        raise ValueError("Check BD TOPO octagon")
    x, z, y, c = data.T
    # Ground-class returns on the rectangular plateau in the middle are
    # 12+ m above the paths. Fit the dry paths, never the temporary cover.
    surround = basin.buffer(11).difference(basin.buffer(5.5))
    ring = (c == 2) & sh.contains_xy(surround, x, z)
    core = (c == 2) & sh.contains_xy(basin.buffer(-3), x, z)
    pavement = ring & (abs(y - q(y[ring])) < 0.35)
    cx, cz = basin.centroid.coords[0]
    matrix = np.column_stack(
        (x[pavement] - cx, z[pavement] - cz, np.ones(pavement.sum()))
    )
    a, b, h = least_squares(
        lambda v: matrix @ v - y[pavement], [0, 0, 5.3], loss="soft_l1", f_scale=0.04
    ).x
    if round_pool:
        if not 6.08 < h < 6.44 or pavement.sum() < 2500:
            raise ValueError("Changed survey at the round basin")
    elif not 5.18 < h < 5.44 or q(y[core]) - h < 10 or pavement.sum() < 5000:
        raise ValueError("Changed survey at the Tuileries")
    cup = {}
    if round_pool:
        radius = np.hypot(x - cx, z - cz)
        edge = (radius < 1.6) & (y > 7.16) & (y < 7.54)
        cup = dict(
            bowl=q(y[edge]), radius=q(radius[edge], 0.93), bowl_hits=int(edge.sum())
        )
    return dict(
        **cup,
        polygon=sh.to_wkt(basin, rounding_precision=3),
        frame=[round(cx, 4), round(cz, 4), 0],
        slope=[round(float(t), 6) for t in (a, b)],
        path=round(float(h), 3),
        hits=int(pavement.sum()),
        core_median=q(y[core]),
    )


def tower(data, footprint):
    # Derive the rotation from the long north wall. Refine the offset from
    # the four corner clusters above the openwork parapet.
    loop = np.array(footprint.exterior.coords)
    a, b = max(zip(loop, loop[1:]), key=lambda edge: np.linalg.norm(edge[1] - edge[0]))
    angle = round(float(np.arctan2(*(b - a)[::-1]) % (np.pi / 2)), 6)
    approx = Frame(*footprint.centroid.coords[0], angle)
    x, z = approx.local(data[:, :2]).T
    y, c = data.T[2:]
    heads = []
    for i, j in [(-1, -1), (1, -1), (1, 1), (-1, 1)]:
        corner = (np.hypot(x - 3.5 * i, z - 3.5 * j) < 2.05) & (y > 64.2) & (y < 67.0)
        heads.append((q(x[corner]), q(z[corner])))
    origin = np.mean(heads, 0)
    center = approx.world(origin)
    frame = [round(float(v), 3) for v in center] + [angle]
    x, z = Frame(*frame).local(data[:, :2]).T
    r = np.hypot(x, z)
    # Highest returns at the NW corner include the pilgrim, not the roof.
    statue = (x < -2.0) & (z < -1.6) & (r < 9.5) & (y > 67)
    ground = (r > 12.5) & (r < 16) & (c == 2)
    roof = (r < 4) & (y > 62) & (y < 63.1)
    parapet = (r > 3.7) & (r < 5.9) & (abs(y - 63.5) < 0.2)
    span = np.maximum(abs(x), abs(z))
    deck = (span > 6.6) & (span < 8.5) & (y > 10.9) & (y < 11.46)
    portico = (span < 4.7) & (y > 11.30) & (y < 11.97)
    edges = [
        q(u[(abs(v) < 8) & (u > 7.5) & (u < 12) & (y > 11.1) & (y < 11.38)], 0.93)
        for u, v in [(x, z), (-x, z), (z, x), (-z, x)]
    ]
    if min(edges) < 9 or max(edges) > 11 or deck.sum() < 500 or portico.sum() < 10:
        raise ValueError("Check square and platform separately")
    # The class-6 DSM places the entire deck at one height. The tilted
    # metal panels in the terrace photograph explain three distinct bands.
    # Fit the horizontal origin first. The radial slope is only a locator.
    cap = (r < 2.6) & (y > 63.06) & (y < 64.26)
    cx, cz, _, _ = least_squares(
        lambda v: y[cap] - (v[2] - v[3] * np.hypot(x[cap] - v[0], z[cap] - v[1])),
        (0.0, 0.0, 64.0, 0.3),
        loss="soft_l1",
        f_scale=0.1,
    ).x
    rc = np.hypot(x - cx, z - cz)
    cover = dict(
        centre=[round(cx, 3), round(cz, 3)],
        cap=q(y[cap & (rc < 0.49)], 0.94),
        rim=q(y[cap & (rc > 0.61) & (rc < 0.81)]),
        ledge=q(y[cap & (rc > 0.93) & (rc < 1.17)]),
        hits=int(cap.sum()),
    )
    if not (
        abs(cx) < 0.31
        and abs(cz) < 0.31
        and cover["hits"] >= 60
        and cover["cap"] > cover["rim"] > cover["ledge"] > 63.3
    ):
        raise ValueError("Check central metal cover")
    pillars, bases = [], []
    for i, j in heads:
        px, pz = np.array((i, j)) - origin
        distance = np.hypot(x - px, z - pz)
        h = y[(distance < 1.9) & (y > 64.1) & (y < 67)]
        # The eagle sits over the stair door. Its plinth is taller than
        # the other three, even though its head is at a similar altitude.
        level = 65.4 if (px < 0 and pz < 0) else 64.16
        bases.append(q(y[(distance < 1.16) & (abs(y - level) < 0.22)]))
        pillars.append([round(float(px), 3), round(float(pz), 3), q(h, 0.97)])
    if not 70 < q(y[statue], 0.98) < 72 or not 0.31 < angle < 0.46:
        raise ValueError("Check crowning figures")
    return dict(
        polygon=sh.to_wkt(footprint, rounding_precision=3),
        frame=frame,
        heads=pillars,
        bases=bases,
        cover=cover,
        park=q(y[ground]),
        platform=q(y[deck]),
        arcade=q(y[portico]),
        extent=round(float(np.median(edges)), 3),
        terrace=q(y[roof]),
        terrace_hits=int(roof.sum()),
        rail=q(y[parapet]),
        summit=q(y[statue], 0.98),
        pilgrim=[q(x[statue]), q(z[statue])],
    )


def innocents(data):
    x, z, y, c = data.T
    # BD TOPO's storm tank is not a map of the stepped fountain. Find
    # the dome's centre by minimising the scatter around a radial profile.
    r = np.hypot(x - 4266.5, z + 387)
    dome = (r < 2.8) & (y > 20.28) & (y < 22.65)
    a, b, _, _ = least_squares(
        lambda v: v[2] + v[3] * np.hypot(x[dome] - v[0], z[dome] - v[1]) - y[dome],
        [4266.5, -387, 22.55, -0.77],
        loss="soft_l1",
        f_scale=0.075,
    ).x
    frame = [round(float(a), 3), round(float(b), 3), 0.38]
    u, v = Frame(*frame).local(data[:, :2]).T
    r = np.hypot(u, v)
    top = (r < 4.4) & (abs(y - 19.96) < 0.18)
    edge = max(q(abs(u[top]), 0.98), q(abs(v[top]), 0.98))
    # Profile advances outwards down the four faces. The relief at the
    # tips of the four projecting spillways is deliberately retained.
    steps = []
    for h in (9.13, 9.78, 10.43, 11.06, 11.8):
        ring = (r < 8) & (abs(y - h) < 0.28) & (np.minimum(abs(u), abs(v)) < 1.6)
        steps.append([q(r[ring], 0.85), q(y[ring])])
    if not 2.4 < edge < 3.35:
        raise ValueError("Innocents cornice changed")
    return dict(
        frame=frame,
        half=edge,
        path=q(y[(c == 2) & (r > 9) & (r < 12)]),
        steps=steps,
        arcade=q(y[(r < 4.5) & (abs(y - 13.05) < 0.16)]),
        entablature=q(y[(r < 4.5) & (abs(y - 18.2) < 0.18)]),
        cornice=q(y[top]),
        crown=q(y[dome], 0.99),
        hits=int(dome.sum()),
    )


def palm(data):
    x, z, y, c = data.T
    # Dense canopy over the fountain. The narrow shaft is often classed
    # as vegetation, so recover its axis geometrically across height bands.
    shaft = (np.hypot(x - 4209.45, z + 38.1) < 1.4) & (y > 18.6) & (y < 24.5)
    a, b, radius = least_squares(
        lambda v: np.hypot(x[shaft] - v[0], z[shaft] - v[1]) - v[2],
        [4209.45, -38.1, 0.64],
        loss="soft_l1",
        f_scale=0.07,
    ).x
    frame = [round(float(a), 3), round(float(b), 3), 0.107]
    r = np.hypot(x - a, z - b)
    top = (r < 1.7) & (y > 25.3)
    ledge = (r < 2.3) & (abs(y - 17.24) < 0.29)
    rim = (r > 5) & (r < 8.5) & (abs(y - 9.60) < 0.15)
    if not 0.33 < radius < 0.86 or shaft.sum() < 25 or not 26.4 < q(y[top], 0.98) < 28:
        raise ValueError("Check the Palmier shaft and finial")
    return dict(
        frame=frame,
        radius=round(float(radius), 3),
        path=q(y[rim]),
        hits=int(shaft.sum()),
        ring=q(y[ledge]),
        cap=q(y[(r < 1.45) & (y > 24.4) & (y < 25.5)]),
        summit=q(y[top], 0.98),
    )


def stairway(data, estimate):
    """Fit the flight as a plane, using only its sloping centre for azimuth."""
    sample = Frame(*estimate)
    u, v = sample.local(data[:, :2]).T
    y = data[:, 2]
    near = (abs(u) < 8) & (abs(v) < 4)
    u, v, y = u[near], v[near], y[near]
    top = q(y[(u < -5.9) & (abs(v) < 1.9)])
    foot = q(y[(u > 2.7) & (u < 4.65) & (abs(v) < 2)])
    middle = (abs(v) < 1.8) & (u > -4.7) & (u < 1.6) & (y < top) & (y > foot)
    A = np.column_stack((u[middle], v[middle], np.ones(middle.sum())))
    a, b, _ = least_squares(
        lambda r: A @ r - y[middle], [-0.5, 0, 5.6], loss="soft_l1", f_scale=0.054
    ).x
    angle = estimate[2] + np.arctan2(-b, -a)
    frame = Frame(*estimate[:2], angle)
    x, z = frame.local(data[near, :2]).T
    opening = (y < top - 0.38) & (abs(x) < 6.4)
    left, right = np.quantile(z[opening], [0.014, 0.986])
    center = (left + right) / 2
    gradient = np.hypot(a, b)
    start = np.median((y[middle] - top) / gradient + x[middle])
    end = np.quantile(x[opening], 0.991)
    length = (top - foot) / gradient
    if not (
        3.4 < top - foot < 3.8
        and 6.6 < length < 7.7
        and 4.6 < right - left < 5.8
        and 2.7 < (end - start - length) < 5
        and 0.39 < angle < 0.52
    ):
        raise ValueError("Check the two Carrousel flights and landings")
    return dict(
        frame=[*np.round(frame.world([start, center]), 3), round(float(angle), 6)],
        grade=top,
        landing=foot,
        run=round(float(length), 3),
        width=round(float(right - left), 3),
        depth=round(float(end - start), 3),
        echoes=int(opening.sum()),
    )


def carrousel(data):
    """Separate the four shallow roof facets from the returns inside the gallery."""
    x, z, y, kind = data.T
    near = (np.hypot(x - 3246, z + 485) < 17) & (kind == 6) & (y > 7.72) & (y < 8.90)

    def residual(params):
        a, b, angle, h, m = params
        uv = Frame(a, b, angle).local(data[near, :2])
        return y[near] - h + np.max(abs(uv), axis=1) * m

    fit = least_squares(
        residual, [3246, -485, 0.358, 8.35, 0.04], loss="soft_l1", f_scale=0.025
    )
    a, b, angle, peak, slope = fit.x
    frame = Frame(a, b, angle)
    u, v = frame.local(data[:, :2]).T
    r = np.hypot(u, v)
    street = (kind == 2) & (r > 29.5) & (r < 37.5) & (y > 6.7) & (y < 7.9)
    A = np.column_stack((np.ones(street.sum()), u[street], v[street]))
    plane = least_squares(
        lambda p: A @ p - y[street], [7.25, -0.011, 0], loss="soft_l1", f_scale=0.04
    )
    mad = q(abs(fit.fun))
    if not (
        8.34 < peak < 8.65
        and 0.043 < slope < 0.058
        and mad < 0.065
        and 0.33 < angle < 0.40
        and near.sum() > 3000
        and street.sum() > 7000
    ):
        raise ValueError("Recheck skylight and carriageway")
    return dict(
        frame=[round(float(a), 3), round(float(b), 3), round(float(angle), 6)],
        roof=round(float(peak), 3),
        slope=round(float(slope), 5),
        mad=mad,
        roof_hits=int(near.sum()),
        low=int(((r < 9) & (y < 3.0)).sum()),
        street=np.round(plane.x, 6).tolist(),
        road_hits=int(street.sum()),
        hedges=q(y[(abs(v) < 13.4) & (abs(v) > 12.2) & (abs(u) < 8) & (y > 8.38)]),
        north=stairway(data, (3180.7, -542.1, 0.44)),
        south=stairway(data, (3152.6, -484.3, 0.44)),
    )


def controls(input_data, basin, bell, circle):
    return dict(
        points={k: len(v) for k, v in input_data.items()},
        oct=water_level(input_data["oct"], basin),
        round=water_level(input_data["round"], circle, round_pool=True),
        tour=tower(input_data["tour"], bell),
        inn=innocents(input_data["inn"]),
        palm=palm(input_data["palm"]),
        carrousel=carrousel(input_data["car"]),
    )


def fit():
    return controls(
        dict(returns()),
        plot("surface_hydrographique", BASIN),
        plot("batiment", BELL),
        plot("surface_hydrographique", ROUND),
    )


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument(
        "--output", type=Path, default=Path(__file__).with_name("paris_coeur.json.gz")
    )
    args = p.parse_args()
    study = fit()
    print(json.dumps(study, ensure_ascii=False))
    args.output.write_bytes(
        gzip.compress(
            json.dumps(study, sort_keys=True, allow_nan=False).encode(), mtime=0
        )
    )
