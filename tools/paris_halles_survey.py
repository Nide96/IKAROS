"""Refresh the Les Halles control net, in the same Paris frame as paris_pack.

Requires the IGN LAZ and BDTOPO inputs cached by paris_fetch/paris_lidar.
The small, versioned result contains derived observations, no photographs.
"""

import argparse
import gzip
import hashlib
import json
import struct
from pathlib import Path

import laspy
import numpy as np
import shapely as sh
from paris_fetch import DATA, E, N
from paris_halles import ROOT, VERTEX, local, nearby
from paris_lidar import TILES
from paris_mandela import OUTLINE
from paris_pack import DATUM, vec
from scipy.optimize import least_squares
from scipy.spatial import cKDTree

TILE_IDS = ("0651_6863", "0652_6863")
# BDTOPO: Canopée, north annex, nave, lower body, sacristy, four roof lights, two pavilions.
BUILDINGS = (
    "0356564161",
    "0245185336",
    "0245185630",
    "0245159798",
    "0245159751",
    "0000161046",
    "0000161047",
    "0000161052",
    "0000161050",
    "2496153264",
    "2496153282",
)


def observations():
    for key in TILE_IDS:
        path = DATA / "lidar" / f"LHD_FXX_{key}_PTS_LAMB93_IGN69.copc.laz"
        with path.open("rb") as f:
            if hashlib.file_digest(f, "sha256").hexdigest() != TILES[key]:
                raise ValueError(f"Unexpected IGN tile {key}")
        with laspy.open(path) as f:
            for a in f.chunk_iterator(1000000):
                x, z = np.asarray(a.x) - E, N - np.asarray(a.y)
                kind = np.asarray(a.classification)
                ok = (x >= 3880) & (x <= 4320) & (z >= -755) & (z <= -410) & (np.isin(kind, (1, 2, 5, 6)))
                if ok.any():
                    yield np.column_stack((x[ok], z[ok], np.asarray(a.z)[ok] - DATUM, kind[ok]))


def buildings():
    shapes = {}
    for g, props in vec("batiment"):
        key = props["cleabs"][-10:]
        if key in BUILDINGS and props["etat_de_l_objet"] == "En service":
            shapes[key] = sh.to_wkt(sh.get_parts(g)[0], rounding_precision=3)
    if sorted(shapes) != sorted(BUILDINGS):
        raise ValueError("Incomplete BDTOPO footprints")
    return shapes


def church(points, survey):
    u, v = local(points[:, :2], "eustache").T
    y = points[:, 2]

    def ridge(axis, cross, mask, r):
        keep = mask & (abs(cross - r) < 6.1) & (y > 43)
        x, z, h = axis[keep], cross[keep], y[keep]

        def residual(p):
            return h - (p[0] - p[1] * abs(z - p[2] - p[3] * x))

        fit = least_squares(residual, [56, 1.8, r, 0.0], loss="soft_l1")
        if not fit.success or len(h) < 1000 or np.median(abs(fit.fun)) > 0.45:
            raise ValueError("Inconsistent ridge fit")
        return {
            "size": len(h),
            "model": fit.x.round(5).tolist(),
            "mae50": round(float(np.median(abs(fit.fun))), 3),
        }

    def peak(x0, x1, z0, z1, quantile):
        mask = (u > x0) & (u < x1) & (v > z0) & (v < z1)
        return round(float(np.quantile(y[mask], quantile)), 2)

    nave = ridge(u - 44, v, ((u > 17) & (u < 40)) | ((u > 57) & (u < 72)), 1.5)
    return {
        "nave": nave,
        "supports": buttresses(survey, nave),
        "cross": ridge(v, u, (abs(v - 1) > 9) & (abs(v - 1) < 20), 48.4),
        "tower": peak(0, 15, -18, -4, 0.976),
        "porch": peak(0, 12, -4, 7, 0.99),
        "base": peak(0, 14, 7, 18, 0.86),
        "aisle": peak(15, 39, 9, 21, 0.35),
        "sacristy": peak(83, 105, 14, 19, 0.45),
    }


def buttresses(survey, nave):
    # As with the lantern, slender arches are often unclassified. Isolate
    # only a narrow strip at the known height between adjacent crossings.
    points = survey[np.isin(survey[:, 3], (1, 6)) & (survey[:, 2] > 33.0) & (survey[:, 2] < 43.0)]
    u, v = local(points[:, :2], "eustache").T
    y = points[:, 2]
    _, _, intercept, lean = nave["model"]
    distance = (v - intercept - lean * (u - 44.0)) / (1.0 + lean**2)
    station = u + lean * distance
    supports = []
    for sign in (-1, 1):
        centres, braces = [], []
        for mark in (18.2, 24.1, 30.0, 36.0, 61.0, 67.0, 72.7):
            mask = (
                (abs(station - mark) < 1.17) & (sign * distance > 7.5) & (sign * distance < 17.3) & (y > 34.0)
            )
            if mask.sum() < 60:
                raise ValueError("Missing flying buttress")
            centres.append(round(float(np.median(station[mask])), 2))
        # Two more pairs run parallel to the nave, either side of the
        # crossing. Exclude the tips where the two systems overlap.
        for start, end in ((41.8, centres[2]), (55.1, centres[5])):
            for offset in (12.45, 18.42):
                t = (station - start) / (end - start)
                mask = (t > 0.1) & (t < 0.88) & (abs(sign * distance - offset) < 0.94)
                marks = np.linspace(0.16, 0.82, 8)
                slices = [y[mask & (abs(t - mark) < 0.054)] for mark in marks]
                if min(map(len, slices)) < 3:
                    raise ValueError("Incomplete crossing brace")
                d = np.median(distance[mask]) * sign
                m, c = np.polyfit(marks, [np.quantile(h, 0.76) for h in slices], 1)
                if not 41.0 < c < 45.0 or not 34.0 < c + m < 38.0:
                    raise ValueError("Unexpected crossing brace")
                braces.append(np.round([start, end, d, c, c + m], 2).tolist())
        supports.append({"centres": centres, "braces": braces})

    return supports


def canopy(points):
    uv = local(points[:, :2])
    u, v = uv.T
    h = points[:, 2]
    # The stone buildings across the narrow perimeter streets are taller.
    ok = (u > -6) & (u < 130) & (v > -80) & (v < 75) & (h > 12) & (h < 24.9)
    tree = cKDTree(uv[ok])
    x, z = np.meshgrid(np.arange(-5, 130), np.arange(-79, 75))
    dist, indices = tree.query(np.column_stack((x.ravel(), z.ravel())), 12)
    values = np.where(dist < 1.7, h[ok][indices], np.nan)
    valid = (dist < 1.7).sum(axis=1) >= 3
    # Sparse or shadowed cells are deliberately marked missing. The surfaces
    # are fitted across these gaps, never dropped to zero or to the street.
    grid = np.zeros((2, x.size), dtype=np.int16)
    grid[:, valid] = np.rint(100 * np.nanpercentile(values[valid], [35, 84], axis=1))
    return {
        "samples": int(ok.sum()),
        "coverage": int(valid.sum()),
        "origin": [-5, -79],
        "cm": grid.reshape(2, *x.shape).tolist(),
    }


def lantern(data):
    # The crossing lantern visible in the south photograph is missing from
    # class 6. Only include unclassified returns above the two fitted ridges
    # and within the measured small octagon, not arbitrary local maxima.
    p = data[(data[:, 2] > 56.0) & np.isin(data[:, 3], (1, 6))]
    uv = local(p[:, :2], "eustache")
    pick = np.linalg.norm(uv - [48.4, 1.8], axis=1) < 3.5
    h, uv = p[pick, 2], uv[pick]
    center = np.median(uv[h >= 66], axis=0)
    if len(h) < 100 or not 68.5 < h.max() < 70.5:
        raise ValueError("Check lantern returns against the south elevation")
    radii = np.linalg.norm(uv - center, axis=1)
    return {
        "center": center.round(2).tolist(),
        "top": round(float(h.max()), 2),
        "samples": len(h),
        "unclassified": int((p[pick, 3] == 1).sum()),
        "radii": [
            round(float(np.quantile(radii[(h >= y) & (h < y + 1)], 0.90)), 2) for y in (57, 60, 63, 66, 68)
        ],
    }


def plaza(points):
    u, v = local(points[:, :2]).T
    h = points[:, 2]
    result = []
    for x, z in [(-200, -21), (-100, -20), (-130, 5), (-135, -77), (-51, 6), (2, 36), (60, 74), (117, 6)]:
        keep = (abs(u - x) < 10) & (abs(v - z) < 9) & (h > 7) & (h < 10.6)
        if keep.sum() < 5:
            raise ValueError(f"Not enough ground returns at {x},{z}")
        result.append([x, z, round(float(np.median(h[keep])), 2), int(keep.sum())])
    return result


def forecourt(data):
    """Resolve the three seating treads and the stone group between the paths."""
    data = data[(data[:, 0] > 4010) & (data[:, 0] < 4075) & (data[:, 1] > -683) & (data[:, 1] < -625)]
    u, v = local(data[:, :2]).T
    y = data[:, 2]
    steps = []
    for z in (-74.5, -71.0, -66.0):
        hits = y[
            (data[:, 3] == 2) & (u > -127.0) & (u < -109.0) & (abs(v - z) < 0.57) & (y > 8.0) & (y < 9.2)
        ]
        if hits.size < 30:
            raise ValueError("Missing height on the forecourt")
        steps.append(round(float(np.median(hits)), 2))
    # Aerial returns give only the upper envelope of Écoute. Do not infer
    # either its face or its fingers from the unobserved underside.
    stone = (data[:, 3] == 1) & (u > -124.0) & (u < -116.0) & (v > -70.1) & (v < -63.8) & (y > 9.4)
    top = float(np.quantile(y[stone], 0.996))
    high = stone & (y > top - 0.50)
    if high.sum() < 30 or not 2.8 < top - steps[-1] < 3.2:
        raise ValueError("Unexpected envelope on the forecourt")
    return {
        "steps": steps,
        "top": round(top, 2),
        "size": int(stone.sum()),
        "center": [round(float(t[high].mean()), 2) for t in (u, v)],
    }


def crowns(points):
    # Inventory XZ positions are authoritative. Estimate only crown height
    # from nearby vegetation echoes. Never turn a rooftop into a tree.
    area = sh.Polygon(OUTLINE).buffer(-2.6, join_style="mitre")
    tree = cKDTree(points[:, :2])
    tips = []
    with (ROOT / "metro.iks").open("rb") as f:
        _, _, _, atlas = struct.unpack("<4sIII", f.read(16))
        f.seek(atlas, 1)
        for _ in range(3):
            n = struct.unpack("<I", f.read(4))[0]
            template = np.frombuffer(f.read(n * VERTEX.itemsize), VERTEX)
            tips.append(round(float(template["p"][:, 1].max()), 5))
    result = []
    for _, layer, _, _, _, mesh in nearby(ROOT):
        if layer != 3:
            continue
        xz = mesh[:, [0, 2]]
        for p in xz[sh.contains_xy(area, *local(xz).T)]:
            hits = tree.query_ball_point(p, 2.72)
            if len(hits) >= 8:
                tip = np.quantile(points[hits, 2], 0.96)
                result.append([round(float(p[0]) * 100), round(float(p[1]) * 100), round(float(tip) * 100)])
    return {"models": tips, "tips": sorted(result)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path(__file__).with_name("paris_halles.json.gz"))
    args = parser.parse_args()
    data = np.concatenate(list(observations()))
    roofs = data[data[:, 3] == 6]
    survey = {
        "laz": {key: TILES[key] for key in TILE_IDS},
        "datum": DATUM,
        "church": {**church(roofs, data), "lantern": lantern(data)},
        "canopy": canopy(roofs),
        "ground": plaza(data[data[:, 3] == 2]),
        "crowns": crowns(data[data[:, 3] == 5]),
        "forecourt": forecourt(data),
        "footprints": buildings(),
    }
    raw = json.dumps(survey, sort_keys=True, separators=(",", ":"), allow_nan=False).encode()
    args.output.write_bytes(gzip.compress(raw, mtime=0))
    print(survey["church"], survey["ground"], survey["canopy"]["samples"])
