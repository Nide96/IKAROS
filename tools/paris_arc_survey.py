"""Offline SfM and dense plane sweep for the Arc de Triomphe, both main facades.

Use the original, uncropped Wikimedia files and the two IGN COPC tiles.
The six survey views alone enter the stereo solver. Five registered detail
photos supply surface detail. See docs/v54 for credits and limitations.
"""

import argparse
import hashlib
import json
import struct
from itertools import combinations
from pathlib import Path

import cv2 as cv
import numpy as np
from paris_architecture import ROOT, landmark_frame, monuments
from paris_architecture_survey import DIGESTS, points
from scipy import ndimage as ndi
from scipy.optimize import least_squares

SOURCES = json.loads(Path(__file__).with_name("paris_arc_sources.json").read_text())


def checked_file(p, digest):
    with p.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != digest:
            raise ValueError(f"Unverified survey input {p}")


def photo(key):
    image = cv.imread(str(PHOTOS / SOURCES[key]["file"]), cv.IMREAD_GRAYSCALE)
    if image is None:
        raise ValueError(f"Cannot decode {key}")
    return image


def lidar(folder):
    tiles = ["0648_6864", "0648_6865"]
    for t in tiles:
        checked_file(folder / f"LHD_FXX_{t}_PTS_LAMB93_IGN69.copc.laz", DIGESTS[t])
    name = "paris-arc-de-triomphe"
    mesh = next(m for n, m in monuments(ROOT) if n == name)
    origin, axes = landmark_frame(name, mesh)
    x, _, z = origin
    return (points(folder, tiles, x - 65, z - 66, x + 65, z + 66) - origin) @ axes.T


# key, focal, image scale, lower pillar cornice, upper cornice, attic, outer plinth, lower corners of arch
VIEWS = [
    (
        "fv011",
        6045,
        4,
        [
            (120, 439),
            (863, 414),
            (113, 186),
            (883, 127),
            (153, 102),
            (863, 39),
            (103, 697),
            (862, 705),
            (335, 431),
            (618, 421),
        ],
    ),
    (
        "fv012",
        5580,
        6,
        [
            (191, 285),
            (659, 300),
            (181, 102),
            (660, 147),
            (197, 47),
            (636, 96),
            (195, 471),
            (667, 457),
            (350, 291),
            (526, 297),
        ],
    ),
    (
        "fv013",
        5812,
        5184 / 710,
        [
            (228, 251),
            None,
            (222, 119),
            None,
            (233, 76),
            None,
            (205, 391),
            None,
            (328, 269),
            (438, 279),
        ],
    ),
    (
        "bv003t008",
        2730,
        5,
        [
            (96, 244),
            (790, 250),
            (125, 57),
            (757, 62),
            (165, 17),
            (715, 22),
            (32, 494),
            None,
            (317, 246),
            (567, 249),
        ],
    ),
    (
        "bv003t010",
        1813,
        5,
        [
            (143, 265),
            (663, 307),
            (185, 133),
            (631, 184),
            (219, 113),
            (602, 160),
            (54, 471),
            (731, 491),
            (323, 280),
            (508, 295),
        ],
    ),
    (
        "bv003t009",
        2730,
        5,
        [
            (85, 268),
            (774, 258),
            (112, 82),
            (737, 73),
            (151, 42),
            (693, 34),
            (25, 520),
            None,
            (305, 265),
            (554, 261),
        ],
    ),
]


# local right, down, away from eye (origin y=54, z=11)
def seed_targets():
    pts = []
    for x, y, z in [
        (23.55, 53.96, 12.02),
        (25.05, 70.5, 13.50),
        (23.60, 76.94, 12.09),
        (22.55, 38.15, 11.36),
        (9.0, 53.96, 11.0),
    ]:
        for side in (-1, 1):
            pts.append([x * side, 54 - y, 11 - z])
    return np.array(pts)


def read(i):
    return photo(VIEWS[i][0])


def center(i):
    return np.array([2592.0, 1728.0]) if i < 3 else np.array([2040.0, 1536.0])


def cam(v):
    return cv.Rodrigues(v[:3])[0], v[3:6], v[6], v[7:]


def project(p, v):
    R, t, f, ks = cam(v)
    xy = (p - t) @ R.T
    xy = xy[..., :2] / xy[..., 2:]
    a = (xy**2).sum(-1, keepdims=True)
    return xy * (f * (1 + a * (ks[0] + a * ks[1])))


def ray(q, v):
    R, _t, f, ks = cam(v)
    xy = q / f
    y = xy
    for k in range(5):
        a = (y * y).sum(-1, keepdims=True)
        y = xy / (1 + a * (ks[0] + a * ks[1]))
    return y @ R[:2] + R[2]


def plate(q, v):
    r = ray(q, v)
    return v[None, 3:5] - v[5] * r[:, :2] / r[:, 2:]


def controls(i):
    _key, _f, s, obs = VIEWS[i]
    sel = [j for j in range(len(obs)) if obs[j]]
    return seed_targets()[sel], np.array([obs[j] for j in sel]) * s - center(i)


def prior(i, v):
    p, q = controls(i)
    return np.r_[
        ((project(p, v) - q) / 9).ravel(),
        (v[6] / VIEWS[i][1] - 1) / 0.034,
        (v[4] - 20.2) / 1.1,
        v[7] / 0.16,
        v[8] / 0.2,
    ]


def initial(i):
    p, q = controls(i)
    f = VIEWS[i][1]
    r = cv.solvePnP(p, q, np.diag([float(f), f, 1]), None, flags=cv.SOLVEPNP_SQPNP)
    v = np.r_[r[1][:, 0], -cv.Rodrigues(r[1])[0].T @ r[2][:, 0], f, 0.0, 0.0]
    return least_squares(lambda v: prior(i, v), v, x_scale="jac", loss="soft_l1").x


def rectify(im, i, v, r=55):
    x, y = (np.indices((50 * r, 50 * r), dtype="f")[::-1] / r) - np.array(
        [25, 25], dtype="f"
    )[:, None, None]
    uv = project(np.stack((x, y, x * 0.0), axis=-1), v) + center(i)
    return cv.remap(im, uv.astype("f"), None, cv.INTER_CUBIC)


def features(i, r=58):
    cv.setRNGSeed(43)
    v = initial(i)
    img = rectify(read(i), i, v, r)
    # Mild local contrast normalization
    img = cv.createCLAHE(clipLimit=2.1, tileGridSize=(26, 26)).apply(img)
    points, descs = cv.SIFT_create(
        nfeatures=26900, contrastThreshold=0.024
    ).detectAndCompute(img, None)
    xy = np.array([p.pt for p in points]) / r - 25.0
    mask = (
        (abs(xy[:, 0]) < 21.98)
        & (xy[:, 1] < 15.85)
        & (xy[:, 1] > -22)
        & (
            (np.abs(xy[:, 0]) > 8.3)
            | (xy[:, 1] < -np.sqrt(np.maximum(0, 8.55**2 - xy[:, 0] ** 2)) - 0.25)
        )
    )
    if i == 2:
        mask &= ((xy[:, 0] < 6) | (xy[:, 1] < -3.0)) & (xy[:, 0] < 17.2)
    a = descs[mask]
    return (
        project(np.column_stack([xy[mask], np.zeros(mask.sum())]), v),
        np.sqrt(a / (a.sum(1, keepdims=True) + 1e-8)),
        xy[mask],
    )


def find(left, right, i, j):
    a, A, p = left
    b, B, q = right
    cv.setRNGSeed(42)

    def knn(d, e):
        matcher = cv.FlannBasedMatcher({"algorithm": 1, "trees": 5}, {"checks": 64})
        matches = matcher.knnMatch(d, e, k=2)
        return {
            (m.queryIdx, m.trainIdx)
            for m, n in matches
            if m.distance < 0.79 * n.distance
        }

    valid = sorted(knn(A, B) & {(y, x) for x, y in knn(B, A)})
    r, s = np.array(valid).T
    sel = np.linalg.norm(p[r] - q[s], axis=1) < 3.1
    r, s = r[sel], s[sel]
    # Exclude duplicate SIFT keypoints at different scales and angles
    ind = np.unique((p[r] * 15).round(), axis=0, return_index=True)[1]

    return np.column_stack((a[r[ind]], b[s[ind]]))


def controls_lidar(i, pts):
    u, y, z = pts.T
    z = z * (1 if i < 3 else -1)
    qc = []
    for bottom, top in [(53.82, 54.1), (70.0, 70.61), (76.65, 77.1), (37.8, 38.52)]:
        s = (y > bottom) & (y < top) & (abs(u) < 26) & (z > 10) & (z < 14.0)
        a = s & (abs(u) > 20)
        x = np.percentile(abs(u[a]), 98.8)
        depth = np.percentile(z[s & (abs(u) > 19.8)], 97.5)
        height = np.percentile(y[s], 74)
        for sign in (-1, 1):
            qc.append([x * sign, 54 - height, 11 - depth])
    return np.array(qc)


def stereo(v, w, pairs):
    a = ray(pairs[:, :2], v)
    b = ray(pairs[:, 2:], w)
    base = w[3:6] - v[3:6]
    n = np.cross(a, b)
    ep = n @ base
    n2 = (n * n).sum(1)
    scale = np.linalg.norm(np.cross(base, a), axis=1)
    err = ep / scale * w[6]
    t = (np.cross(base, b) * n).sum(1) / n2
    xyz = v[3:6] + t[:, None] * a
    return xyz, err


def calibrate(start, pts, report):
    cams = np.array([initial(start + i) for i in range(3)])
    coords = controls_lidar(start, pts)
    fixed = []
    for i in range(start, start + 3):
        _, f, scale, points = VIEWS[i]
        indices = [k for k in range(8) if points[k]]
        fixed.append(
            (
                coords[indices],
                np.array([points[k] for k in indices]) * scale - center(i),
                f,
            )
        )
    descriptors = [features(start + i) for i in range(3)]
    allObs = {
        (a, b): find(descriptors[a], descriptors[b], a + start, b + start)
        for a, b in combinations(range(3), 2)
    }
    del descriptors
    obs = {
        k: p[np.arange(len(p)) % 5 != 0][:: max(1, len(p) // 1150)]
        for k, p in allObs.items()
    }

    def loss(x):
        views = x.reshape(3, 9)
        terms = []
        for v, (p, q, f) in zip(views, fixed):
            terms.extend(
                [
                    ((project(p, v) - q) / 5.5).ravel(),
                    np.array(
                        [
                            (v[6] / f - 1) / 0.034,
                            (v[4] - 20.2) / 1.1,
                            v[7] / 0.10,
                            v[8] / 0.13,
                        ]
                    )
                    * 2,
                ]
            )
        for (i, j), pairs in obs.items():
            _xyz, r = stereo(views[i], views[j], pairs)
            terms.append(r)
            # Keep observed tie points near stepped reference surfaces.
            # The wide depth priors are for the alignment, not an acceptance test.
            t = views[i, 3:6]
            uv = plate(pairs[:, :2], views[i])
            _X, Y = abs(uv[:, 0]), uv[:, 1]
            depth = np.where(
                Y < -16.9,
                0.26,
                np.where(
                    Y < -10.0,
                    0.52,
                    np.where(Y < -0.6, 0.17, np.where(Y < 1.6, 0.38, 1.08)),
                ),
            )
            q = np.column_stack(
                [
                    uv * (1 + depth[:, None] / t[2]) + t[:2] * (-depth[:, None] / t[2]),
                    -depth,
                ]
            )
            delta = project(q, views[j]) - pairs[:, 2:]
            weight = np.where(
                Y > 1.6, 0.82, np.where((Y < -0.6) & (Y > -10), 0.28, 0.32)
            )
            terms.append((delta / (weight[:, None] * 20 + 1.5)).ravel())
        return np.concatenate(terms)

    for scale, cut in [(7.0, 4.5), (1.0, 2.8), (0.65, 2.4)]:
        res = least_squares(
            loss,
            cams.ravel(),
            x_scale="jac",
            loss="cauchy",
            f_scale=scale,
            max_nfev=70,
            ftol=1.0e-6,
        )
        cams = res.x.reshape(3, 9)
        for (i, j), pairs in obs.items():
            xyz, e = stereo(cams[i], cams[j], pairs)
            obs[i, j] = pairs[(abs(e) < cut) & (abs(xyz[:, 2]) < 5)]
    # Report held-out correspondence errors on the original sensor grid.
    # 008 and 009 have <1 m baseline. Use them separately against 010.
    group = {
        "anchors_m": coords.round(4).tolist(),
        "cameras": cams.round(8).tolist(),
        "pairs": [],
    }
    for (a, b), m in allObs.items():
        xyz, e = stereo(cams[a], cams[b], m)
        good = (abs(e) < 2) & (abs(xyz[:, 2]) < 3)
        check = np.arange(len(e)) % 5 == 0
        filtered = xyz[good]
        u = filtered - cams[a, 3:6]
        w = filtered - cams[b, 3:6]
        angle = np.rad2deg(
            np.arctan2(np.linalg.norm(np.cross(u, w), axis=1), (u * w).sum(1))
        )
        median, tail = np.percentile(abs(e[check]), [50, 90])
        rejected = start == 3 and (a, b) == (0, 2)
        if not rejected and (
            good.sum() < 220 or median > 1.0 or tail > 3.0 or np.median(angle) < 2.5
        ):
            raise ValueError(f"Bad registration of {a + start}, {b + start}")
        group["pairs"].append(
            {
                "views": [VIEWS[a + start][0], VIEWS[b + start][0]],
                "matches": len(e),
                "test": int(check.sum()),
                "epipolar_pixels_p50": round(float(median), 4),
                "epipolar_pixels_p90": round(float(tail), 4),
                "good_matches": int(good.sum()),
                "median_angle_deg": round(float(np.median(angle)), 2),
                "for_depth": not rejected,
            }
        )
    report["groups"].append(group)
    return cams


def proj(i, v, x, y, h):
    return (project(np.stack((x, 54 - y, -h), -1), v) + center(i)).astype("f")


def sample(im, i, v, x, y, h):
    return cv.remap(im, proj(i, v, x, y, h), None, cv.INTER_CUBIC)


def blur(a, k):
    return cv.boxFilter(a, -1, (k, k))


def zncc(a, b):
    def cost(k):
        meanA, meanB = blur(a, k), blur(b, k)
        da, db = blur(a * a, k) - meanA**2, blur(b * b, k) - meanB**2
        return (
            (blur(a * b, k) - meanA * meanB)
            / np.sqrt((np.maximum(da, 0) + 5) * (np.maximum(db, 0) + 5))
        ).clip(-1, 1)

    return cost(7) * 0.4 + cost(13) * 0.6


def sweep(start, ids, views, images, box, upper):
    x0, x1, y0, y1 = box
    r = 38 if not upper else 48
    y, x = np.mgrid[y1 : y0 : -1 / r, x0 : x1 : 1 / r].astype("f")
    # Plane sweep, in metres normal to the principal facade
    hs = np.arange(-0.45, 1.05 if upper else 2.45, 0.035 if start == 0 else 0.06)
    costs = []
    for h in hs:
        a = [
            sample(im, start + i, v, x, y, np.full_like(x, h)).astype("f")
            for i, v, im in zip(ids, views, images)
        ]
        c = zncc(a[0], a[1])
        if len(a) == 3:
            d = zncc(a[2], a[1])
            if start == 0:
                d = 0.45 * zncc(a[0], a[2]) + 0.55 * d
            c = 0.64 * c + 0.36 * d
        costs.append(c)
    cost = np.stack(costs)
    best = cost.argmax(0)
    k, j = np.indices(best.shape)
    top = cost[best, k, j]
    alt = np.full_like(top, -1.0)
    for i, h in enumerate(hs):
        alt = np.maximum(alt, np.where(np.abs(hs[best] - h) > 0.22, cost[i], -1))
    valid = (top > 0.52) & ((top - alt) > 0.065) & (best > 0) & (best < len(hs) - 1)
    # Parabolic sub-plane refinement only at interior correlation maxima.
    before = cost[np.maximum(0, best - 1), k, j]
    after = cost[np.minimum(len(hs) - 1, best + 1), k, j]
    offset = np.clip(
        0.5 * (after - before) / np.maximum(2 * top - before - after, 1.0e-6), -0.5, 0.5
    )
    h = (hs[best] + offset * (hs[1] - hs[0])).astype("f")
    med = ndi.median_filter(h, 5)
    valid &= abs(h - med) < 0.105
    return h, valid, top


def reconstruct(pts, directory):
    report = {"groups": [], "patches": [], "friezes": []}
    for start in [0, 3]:
        cams = calibrate(start, pts, report)
        np.save(directory / f"cam{start}", cams)
        images = [read(i + start) for i in range(3)]
        for sign in [-1, 1]:
            for upper in [False, True]:
                box = (
                    (-21.8, -9.6, 37.5, 51.83) if sign < 0 else (9.6, 21.8, 37.5, 51.83)
                )
                if upper:
                    box = (
                        (-22.0, 0.0, 53.9, 64.1)
                        if sign < 0
                        else (0.0, 22.0, 53.9, 64.1)
                    )
                # A tree occludes the right pier in the third Champs-Elysees photo.
                ids = [0, 1, 2] if start == 3 or sign < 0 else [0, 1]
                h, valid, top = sweep(
                    start, ids, cams[ids], [images[i] for i in ids], box, upper
                )
                fn = f"depth{start}{sign}{int(upper)}"
                print(fn, h.shape, int(valid.sum()), flush=True)
                np.savez(directory / (fn + ".npz"), h=h, m=valid, conf=top, box=box)
                report["patches"].append(
                    {
                        "side": "Champs" if start == 0 else "Grande-Armee",
                        "pier": sign,
                        "above": upper,
                        "sampled": int(h.size),
                        "valid": int(valid.sum()),
                    }
                )
        # A continuous strip across both piers. The third daylight view
        # includes a foreground tree, so keep the two clear views here.
        n = 3 if start else 2
        box = (-22.0, 22.0, 65.6, 67.8)
        h, valid, top = sweep(start, range(n), cams[:n], images[:n], box, True)
        np.savez(directory / f"frieze{start}.npz", h=h, m=valid, conf=top, box=box)
        x, y, z = pts.T
        z = z * (-1 if start else 1)
        cornice = (abs(x) < 21.9) & (y > 70) & (y < 70.55) & (z > 11.35) & (z < 14.2)
        report["friezes"].append(
            {
                "side": "Grande-Armee" if start else "Champs",
                "sampled": int(h.size),
                "valid": int(valid.sum()),
                "cornice_points": int(cornice.sum()),
                "cornice_y95_m": round(float(np.percentile(y[cornice], 95)), 3),
                "cornice_z95_m": round(float(np.percentile(z[cornice], 95)), 3),
            }
        )
    (directory / "registration.json").write_text(json.dumps(report, indent=2) + "\n")


# Cutlines traced in the registered photographs. They exclude the sky,
# vault, flags, street, lighting columns and pedestrians. The cutline
# controls support only. No drawing or text is projected onto the stone.
OUTLINES = [
    [
        (66, 378),
        (69, 298),
        (76, 271),
        (65, 226),
        (81, 223),
        (67, 178),
        (76, 157),
        (67, 148),
        (83, 137),
        (86, 95),
        (99, 64),
        (143, 52),
        (169, 44),
        (178, 59),
        (201, 50),
        (231, 60),
        (256, 98),
        (235, 112),
        (262, 149),
        (261, 183),
        (245, 189),
        (265, 207),
        (267, 255),
        (280, 276),
        (262, 308),
        (269, 365),
        (258, 375),
        (259, 386),
        (83, 386),
    ],
    [
        (96, 386),
        (95, 341),
        (84, 310),
        (48, 272),
        (83, 278),
        (95, 245),
        (82, 218),
        (99, 192),
        (106, 170),
        (78, 122),
        (48, 124),
        (44, 114),
        (89, 110),
        (75, 64),
        (129, 72),
        (152, 44),
        (193, 16),
        (220, 52),
        (270, 81),
        (302, 106),
        (276, 137),
        (309, 169),
        (276, 211),
        (296, 310),
        (278, 312),
        (278, 357),
        (267, 367),
        (269, 393),
    ],
    [
        (71, 358),
        (46, 265),
        (61, 247),
        (49, 231),
        (75, 165),
        (83, 96),
        (119, 56),
        (147, 57),
        (166, 86),
        (173, 33),
        (203, 33),
        (204, 70),
        (242, 54),
        (281, 55),
        (310, 101),
        (313, 158),
        (300, 161),
        (329, 227),
        (324, 249),
        (341, 262),
        (306, 367),
        (75, 371),
    ],
    [
        (69, 366),
        (26, 328),
        (39, 263),
        (32, 232),
        (51, 204),
        (26, 212),
        (57, 165),
        (78, 151),
        (82, 109),
        (99, 72),
        (147, 50),
        (157, 43),
        (183, 22),
        (203, 44),
        (197, 65),
        (233, 49),
        (263, 72),
        (274, 157),
        (298, 180),
        (282, 206),
        (306, 247),
        (294, 257),
        (310, 276),
        (292, 335),
        (263, 368),
    ],
    [
        (13, 252),
        (15, 128),
        (40, 62),
        (98, 21),
        (128, 22),
        (140, 49),
        (144, 29),
        (214, 44),
        (283, 26),
        (277, 58),
        (196, 99),
        (174, 131),
        (146, 148),
        (77, 224),
        (35, 297),
        (11, 294),
    ],
    [
        (612, 30),
        (734, 24),
        (763, 45),
        (773, 23),
        (847, 35),
        (885, 65),
        (890, 227),
        (884, 295),
        (862, 295),
        (825, 223),
        (739, 134),
        (692, 98),
        (615, 62),
    ],
    [
        (17, 205),
        (24, 166),
        (16, 134),
        (30, 62),
        (85, 39),
        (111, 64),
        (139, 46),
        (171, 45),
        (185, 69),
        (251, 45),
        (268, 55),
        (231, 74),
        (199, 91),
        (145, 124),
        (89, 173),
        (47, 233),
        (34, 266),
        (19, 260),
    ],
    [
        (169, 42),
        (190, 34),
        (232, 58),
        (249, 37),
        (269, 32),
        (281, 46),
        (295, 29),
        (359, 28),
        (391, 56),
        (403, 107),
        (406, 185),
        (399, 241),
        (388, 242),
        (355, 186),
        (310, 128),
        (245, 82),
        (171, 55),
    ],
]


def grid(w, h=None):
    y, x = np.mgrid[0 : (h or w), 0:w].astype("f")
    return (x + 0.5) / w, (y + 0.5) / (h or w)


def region(image, u, v):
    return cv.remap(
        image,
        u.astype("f"),
        v.astype("f"),
        cv.INTER_CUBIC,
        borderMode=cv.BORDER_REFLECT,
    ).astype("f")


def smooth(a, s):
    return cv.GaussianBlur(a.astype("f"), (0, 0), s)


def detail(gray, gain=1.0):
    # Remove broad exposure bands. Store reflectance and the two slopes of
    # a fine detail map separately so moving sunlight can still model relief.
    a = gray.astype("f")
    log = np.log(a + 18.0)
    high = log - smooth(log, 21)
    tone = (high * gain).clip(-0.89, 0.38)
    light = (0.93 + 0.97 * tone).clip(0.18, 1.27)
    micro = smooth(tone, 1.0) - smooth(tone, 4.0)
    dy, dx = np.gradient(micro)
    return np.uint8(
        np.clip(np.dstack((light * 182, 128 - dx * 380, 128 + dy * 380)), 0, 255)
    )


def samples(dense, xx, yy, sigma):
    h, m, conf = dense["h"], dense["m"], dense["conf"]
    m = m * conf
    x0, _x1, y0, y1 = dense["box"]
    r = 48 if y0 > 52 else 38

    def readout(val):
        return region(val, (xx - x0) * r, (y1 - yy) * r)

    # Weighted interpolation, broadening only into stereo holes.
    def filter_depth(w):
        weight = readout(smooth(m, w)).clip(0.0, 1.0)
        return weight, readout(smooth(m * h, w)) / np.maximum(weight, 0.008)

    a, b = filter_depth(sigma)
    c, e = filter_depth(sigma * 4.0)
    return np.where(a > 0.14, b, e), np.maximum(a, c * 0.4).clip(0, 1)


def pier_cloud(points, face, x, y, pair, report):
    # Local lidar estimate of protrusions above the wall. This also anchors
    # the low-parallax west view. Never extrapolate to the open arch.
    u, yy, z = points.T
    z = z * face
    side = x.mean() > 0
    use = (
        (abs(u) > 9.7)
        & (abs(u) < 21)
        & ((u * face > 0) == side)
        & (yy > 38.4)
        & (yy < 51.8)
        & (z > 10.23)
        & (z < 13.9)
    )
    from scipy.spatial import cKDTree

    xy = np.column_stack([u[use] * face, yy[use]])
    ds, ids = cKDTree(xy).query(np.stack([x, y], -1), k=7)
    w = np.exp(-(ds**2) / 1.05)
    # Use only the outer masonry, disjoint from the relief sample. A good
    # epipolar fit alone does not align the stereo zero with the stone face.
    wall = z[
        (abs(u) > 21) & (abs(u) < 22) & (yy > 39) & (yy < 50) & (z > 10.4) & (z < 11.65)
    ]
    if wall.size < 20:
        raise ValueError("Insufficient independent wall points")
    height = z[use] - np.median(wall)
    # Compare only original, accepted depth pixels, before filling holes.
    # Hold out an entire horizontal band at a time. This measures the
    # offset correction, not the accuracy of the artistic contact surface.
    x0, _, _, y1 = pair["box"]
    col = np.rint((xy[:, 0] - x0) * 38).astype(int)
    row = np.rint((y1 - xy[:, 1]) * 38).astype(int)
    valid = pair["m"][row, col]
    delta = (pair["h"][row, col] - height)[valid]
    bands = np.floor((xy[valid, 1] - 38.4) * 5 / (51.8 - 38.4)).astype(int)
    if len(delta) < 80 or set(bands) != set(range(5)):
        raise ValueError("Insufficient stereo / LiDAR overlap")
    offsets = np.array([np.median(delta[bands != i]) for i in range(5)])
    residual = delta - offsets[bands]
    offset = np.median(delta)
    if not abs(offset) < 0.75 or np.mean(abs(residual)) >= np.mean(abs(delta)):
        raise ValueError("Check stereo depth datum against IGN points")

    def errors(a):
        return [
            round(float(t), 4)
            for t in (np.median(abs(a)), np.mean(abs(a)), np.percentile(abs(a), 90))
        ]

    report["pier_depth"].append(
        {
            "face": "Champs" if face == 1 else "Grande-Armee",
            "pier": 1 if side else -1,
            "wall_points": len(wall),
            "wall_plane_m": round(float(np.median(wall)), 4),
            "overlap": len(delta),
            "offset_m": round(float(offset), 4),
            "folds_m": offsets.round(4).tolist(),
            "raw_abs_median_mean_p90_m": errors(delta),
            "held_out_abs_median_mean_p90_m": errors(residual),
        }
    )
    return (
        (w * height[ids]).sum(-1) / np.maximum(0.001, w.sum(-1)),
        np.minimum(1, w.sum(-1) * 0.5),
        len(xy),
        offset,
    )


def relief(start, side, kind, pair, camera, images, pts, report):
    # u right and v down in each view. Survey boxes are independent of
    # the proportions of the pre-existing resident mesh.
    u, v = grid(768)
    index = (2 if start else 0) + int(side > 0)
    face = 1 if start == 0 else -1
    k = 1 if start == 0 and side < 0 else 0
    if kind == 0:
        x = side * 15.5 + (u - 0.5) * 12
        y = 51.65 - 14 * v
        px, py = u * 360, v * 420
        if start == 0:
            a = sample(images[k], k, camera[k], x, y, np.ones_like(x))
        else:
            a = region(
                photo("bv003t011"),
                (1480 if side < 0 else 2910) + 450 * u,
                2016 + 646 * v,
            )
        sz = (125, 147)
        mask_shape = OUTLINES[index]
    elif kind == 1:
        # Source coordinates expressed in the plate of each photographer.
        index += 4
        if start == 0:
            px, py = (4 if side < 0 else 603) + 293 * u, 13 + 293 * v
            scale = 1780 / 900
            a = region(photo("d033"), 1720 + px * scale, 596 + py * scale)
        else:
            im = photo("v06" if side < 0 else "v07b")
            px, py = (
                (12 + 266 * u, 34 + 239 * v)
                if side < 0
                else (157 + 254 * u, 24 + 228 * v)
            )
            a = region(im, px * im.shape[1] / 430, py * im.shape[1] / 430)
        x = side * (8.88 - (1 - u if side > 0 else u) * 5.99)
        y = 63.46 - 6.46 * v
        sz = (127, 129)
        mask_shape = OUTLINES[index]
    else:
        index += 8
        # The two framed reliefs are packed vertically into one layer.
        u, v = grid(768, 384)
        x = side * 16.03 + 10.72 * (u - 0.5)
        y = 62.36 - 6.17 * v
        if start == 0:
            a = region(
                photo("d033"),
                ((93 if side < 0 else 660) + 195 * u) * 5248 / 950,
                (133 + 109 * v) * 5248 / 950,
            )
        else:
            a = sample(images[0], start, camera[0], x, y, np.full_like(x, 0.2))
        sz = (119, 67)
        mask_shape = None
    if mask_shape:
        cut = np.zeros_like(u, dtype="uint8")
        path = (np.array(mask_shape) - [px[0, 0], py[0, 0]]) / [
            px[0, 1] - px[0, 0],
            py[1, 0] - py[0, 0],
        ]
        cv.fillPoly(cut, [np.rint(path).astype("i")], 1)
        distance = cv.distanceTransform(cut, cv.DIST_L2, 5)
        # Embed the boundary into the support to avoid detached cards.
        weight = np.clip(distance / (27 if kind == 0 else 19), 0, 1)
        weight *= np.clip(np.minimum.reduce((u, v, 1 - u, 1 - v)) / 0.026, 0, 1)
    else:
        weight = np.clip(
            np.minimum.reduce((u * 2, v, (1 - u) * 2, 1 - v)) / 0.055, 0, 1
        )
    a = a.astype("f")
    # Modulate high frequencies only. Neither cast shadows nor sky form
    # part of the measured macro depth.
    tex = detail(a, 0.90 if kind != 0 or start else 1.35)
    tex = np.rint(
        np.array([175.0, 128.0, 128.0])
        + (tex.astype("f") - [175.0, 128.0, 128.0])
        * np.minimum(1, weight * 3.0)[..., None]
    ).astype("uint8")

    def small(arr):
        return cv.resize(arr, sz, interpolation=cv.INTER_AREA)

    X, Y, W = map(small, (x, y, weight))
    h, confidence = samples(pair, X, Y, 4.2 if kind == 0 else 3.2)
    level = small(tex[..., 0]).astype("f") / 182
    if kind == 0:
        ground, lw, count, offset = pier_cloud(pts, face, X, Y, pair, report)
        base = np.clip(ground, 0.07, 2.4)
        transfer = (0.53 if start == 0 else 0.30) * np.minimum(1, confidence * 2.7)
        h = np.where(lw > 0.05, base * lw + 0.56 * (1 - lw), 0.56) * (
            1 - transfer
        ) + transfer * np.clip(h - offset, 0.10, 2.35)
        height = np.clip(smooth(h, 1.65), 0.23, 2.34) + 0.125 * (level - 0.82)
    elif kind == 1:
        offset = np.percentile(h[(W > 0.6) & (confidence > 0.08)], 12)
        level = 0.6 * level + 0.4 * smooth(level, 1.6)
        height = (
            0.16
            + 0.55 * np.clip(h - offset, 0.0, 0.68) * np.minimum(1, confidence * 3)
            + 0.29 * (level - 0.68)
        )
        height = smooth(height, 1.2).clip(0.09, 0.64)
    else:
        height = (
            0.125
            + np.minimum(1, confidence * 3) * np.clip(h, 0.0, 0.42) * 0.65
            + 0.114 * (level - 0.67)
        )
        height = smooth(height, 0.9).clip(0.08, 0.51)
    if kind == 0:
        report["lidar_samples_per_pier"].append(count)
    # Quantize once at the mesh resolution, not on the full texture grid.
    height = W * (height + 0.04) - 0.04
    height[[0, -1], :] = -0.04
    height[:, [0, -1]] = -0.04
    return np.rint(height * 1000).astype("<i2"), tex


def limestone():
    # Low-angle view of the north leg, rectified along the bedding planes.
    im = photo("north")
    quad = np.float32([[150, 113], [427, 237], [314, 541], [11, 421]]) * 3 + [
        0.0,
        2250.0,
    ]
    matrix = cv.getPerspectiveTransform(
        quad.astype("f"), np.float32([[0, 0], [767, 0], [767, 767], [0, 767]])
    )
    a = cv.warpPerspective(im, matrix, (768, 768), flags=cv.INTER_CUBIC)
    return detail(a, 2.4)


def frieze(pair, strips):
    # One continuous field shared by all four UV strips. Constrain the
    # weave of figures around the measured plane, returning the outer rim
    # into the masonry. Do not copy the shadows of the overhanging cornice.
    u, v = np.meshgrid(np.linspace(0, 1, 513), np.linspace(0, 1, 23))
    h, conf = samples(pair, 43.8 * (u - 0.5), 67.65 - 1.91 * v, 2.15)
    if np.count_nonzero(conf > 0.12) < 350:
        raise ValueError("Insufficient stereo support on the Arc frieze")
    offset = np.median(h[conf > 0.12])
    tone = cv.resize(np.hstack(strips)[:, :, 0], (513, 23), interpolation=cv.INTER_AREA)
    stereo = np.clip(h - offset, -0.22, 0.25) * np.minimum(1, conf * 3)
    field = 0.403 + smooth(
        stereo * 0.74 + (tone.astype(float) / 182 - 0.9) * 0.21, 0.68
    )
    field = np.clip(field, 0.19, 0.64)
    field[[0, -1]] = field[:, [0, -1]] = -0.04
    return np.rint(field * 1000).astype("<i2")


def cook(directory, pts, output, textures, report_file):
    import io

    from PIL import Image

    report = json.loads((directory / "registration.json").read_text())
    report["lidar_samples_per_pier"] = []
    report["pier_depth"] = []
    layers, depth = {}, {}
    for start in [0, 3]:
        cam = np.load(directory / f"cam{start}.npy")
        images = [read(i + start) for i in [0, 1]]
        panels = []
        for side in (-1, 1):
            column = (2 if start else 0) + int(side > 0)
            for kind in range(3):
                with np.load(
                    directory / f"depth{start}{side}{int(kind != 0)}.npz"
                ) as raw:
                    h, tile = relief(start, side, kind, raw, cam, images, pts, report)
                depth[f"field{4 * kind + column}"] = h
                if kind == 2:
                    panels.append(tile)
                else:
                    layers[4 * kind + column] = tile
        layers[8 + int(start == 3)] = np.concatenate(panels)
        # Four adjacent stretches of the attic frieze, one per quarter.
        u, v = grid(768, 192)
        strips = []
        for i in range(4):
            if not start:
                a = region(
                    photo("d033"),
                    (62 + 205.75 * (u + i)) * 5248 / 950,
                    (37 + 37 * v) * 5248 / 950,
                )
            else:
                a = sample(
                    images[0],
                    start,
                    cam[0],
                    -21.9 + 10.95 * (u + i),
                    67.65 - 1.91 * v,
                    np.full_like(u, 0.44),
                )
            strips.append(detail(a, 0.77))
        layers[10 + int(start == 3)] = np.concatenate(strips)
        with np.load(directory / f"frieze{start}.npz") as band:
            depth[f"frieze{int(start == 3)}"] = frieze(band, strips)
    # Store only the cap control points, not the raw point clouds.
    depth["cornices"] = np.rint(
        np.array(
            [
                [pair["cornice_y95_m"], pair["cornice_z95_m"]]
                for pair in report["friezes"]
            ]
        )
        * 1000
    ).astype("<i4")
    layers[12] = limestone()
    np.savez_compressed(output, **depth)
    with textures.open("wb") as out:
        out.write(struct.pack("<4sII", b"IKF1", len(layers), 768))
        for i in range(len(layers)):
            tile = layers[i]
            if tile.shape != (768, 768, 3):
                raise ValueError(f"Bad Arc texture {i}")
            part = io.BytesIO()
            Image.fromarray(tile).save(
                part, format="JPEG", quality=95, subsampling=0, optimize=True
            )
            data = part.getvalue()
            out.write(struct.pack("<I", len(data)))
            out.write(data)
    report_file.write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--photos", type=Path, required=True)
    parser.add_argument("--lidar", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    PHOTOS = args.photos
    for meta in SOURCES.values():
        checked_file(PHOTOS / meta["file"], meta["sha256"])
    cv.ocl.setUseOpenCL(False)
    cv.setNumThreads(4)
    cloud = lidar(args.lidar)
    args.out.mkdir(exist_ok=True, parents=True)
    reconstruct(cloud, args.out)
    cook(
        args.out,
        cloud,
        args.out / "paris_arc.npz",
        args.out / "arc.ikf",
        args.out / "registration.json",
    )
