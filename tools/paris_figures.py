"""Anatomical and drapery studies for Paris stonework and bronze.

Local axes are right as seen from the front, out of the relief, and up.
The figures use real closed volumes around the body rather than projected
image planes. Profile knots are in the individual statue's own frame.
"""

import os
import struct
import subprocess
import tempfile
from math import cos, exp, pi, sin, tau
from pathlib import Path

import numpy as np
from paris_halles_mesh import CLOSE, MID, TRIM
from paris_industrial import Industrial, loft, pipe
from paris_statues import bulb

# Material 44 shares normals across the forms within a detail level.
STONE = (44, (224, 214, 197), 227)
FOLD = (44, (202, 190, 170), 227)
CHALK = (44, (238, 230, 215), 227)
RECESS = (44, (149, 135, 115), 227)


def contact_light(points, normals, triangles):
    """Run the same CPU visibility tool as the larger Paris landmarks."""
    data = struct.pack("=II", triangles.size // 3, len(points))
    data += np.ascontiguousarray(triangles, dtype="f4").tobytes()
    data += np.column_stack((points, normals)).astype("f4").tobytes()
    source = Path(__file__).with_name("paris_visibility.cpp")
    with tempfile.TemporaryDirectory(prefix="ikaros-shade-") as directory:
        exe = Path(directory) / "visibility"
        subprocess.run(
            ["c++", "-std=c++20", "-O3", "-fopenmp", source, "-lembree4", "-o", exe],
            check=True,
        )
        out = subprocess.check_output(
            [exe, "--carvings"], input=data, env={**os.environ, "OMP_NUM_THREADS": "6"}
        )
    light = np.frombuffer(out, dtype="f4")
    if len(light) != len(points) or not np.all((0 <= light) & (light <= 1)):
        raise ValueError("Invalid contact visibility")
    return light


class Carvings(Industrial):
    """Bake the sculptures across LOD boundaries, prior to block splitting.

    All the opaque surfaces can cast shadows, but only the three carving
    finishes receive them. Keep one sample per welded vertex and normal.
    """

    def emit(self):
        batches = list(super().emit())
        masks = []
        casters = []
        for layer, _, mesh in batches:
            mask = (mesh["id"][:, 0] == 44) & np.isin(
                mesh["tag"][:, 0], (222, 226, 227)
            )
            if mask.any():
                masks.append((mesh, mask))
            if layer in (1, 2):
                casters.append(mesh["p"])
        if masks:
            vertices = np.concatenate([m[mask] for m, mask in masks]).ravel()
            keys = np.column_stack((vertices["p"], vertices["n"]))
            probes, ids = np.unique(keys, axis=0, return_inverse=True)
            light = contact_light(probes[:, :3], probes[:, 3:], np.concatenate(casters))
            # Diffuse a very short shadow over adjacent triangles only.
            # This removes the sawtooth along an eyelid or a headband
            # without leaking darkness between close but separate forms.
            ids = ids.reshape(-1)
            weights = np.bincount(ids)
            for _ in range(2):
                neighbourhood = light[ids].reshape(-1, 3).mean(axis=1)
                average = np.bincount(ids, np.repeat(neighbourhood, 3)) / weights
                light = light * 0.51 + average * 0.49
            value = light[ids].reshape(-1, 3)
            # Interpolation over the edge of a long drape must not turn
            # one hidden end into a black stripe across the whole garment.
            centre = value.mean(axis=1, keepdims=True)
            value = np.clip(value, centre - 0.32, centre + 0.32).ravel()
            weight = np.where(vertices["tag"] == 227, 0.593, 0.706)
            tone = 1.022 - weight * (1.0 - value)
            rgb = (
                np.rint(np.clip(vertices["rgb"] * tone[:, None], 0, 255))
                .astype("u1")
                .reshape(-1, 3, 3)
            )
            first = 0
            for mesh, mask in masks:
                last = first + np.count_nonzero(mask)
                mesh["rgb"][mask] = rgb[first:last]
                first = last
        yield from batches


def shade(mat, light):
    return mat[0], tuple(min(255, round(v * light)) for v in mat[1]), *mat[2:]


def pose(p, origin, scale=1, turn=0, tilt=0, nod=0):
    """Rigid local frame. Positive yaw faces the viewer's right."""
    x0, z0, y0 = origin
    a, b, c, d, e, f = cos(turn), sin(turn), cos(tilt), sin(tilt), cos(nod), sin(nod)

    def point(x, z, y):
        x, z, y = scale * x, scale * z, scale * y
        z, y = z * e + y * f, y * e - z * f
        x, y = x * c + y * d, y * c - x * d
        return p(x0 + x * a + z * b, z0 + z * a - x * b, y0 + y)

    # Tubes are swept in the world frame. Retain the cumulative scale so
    # that a lock or eyelid follows the dimensions of its own head.
    point.scale = scale * getattr(p, "scale", 1.0)
    return point


def line(g, p, path, radius, mat, reach=CLOSE, sides=7, cap=False):
    radii = np.asarray(radius) * getattr(p, "scale", 1.0)
    pipe(g, [p(*pt) for pt in path], radii, mat, reach, sides, cap)


def curved(g, p, path, radius, mat, reach=CLOSE, sides=8, cap=False):
    """Interpolate the centre line and thickness of a relaxed limb or lock."""
    data = np.column_stack((path, np.broadcast_to(radius, (len(path),))))
    a, b = data[:-1], data[1:]
    first = np.vstack((a[0], a[:-1]))
    last = np.vstack((b[1:], b[-1]))
    middle = (9 * (a + b) - first - last) / 16
    middle[:, 3] = np.clip(
        middle[:, 3], np.minimum(a[:, 3], b[:, 3]), 1.047 * np.maximum(a[:, 3], b[:, 3])
    )
    controls = np.empty((2 * len(data) - 1, 4))
    controls[::2] = data
    controls[1::2] = middle
    line(g, p, controls[:, :3], controls[:, 3], mat, reach, sides, cap)


def swell(g, p, pt, extent, mat, reach=CLOSE, n=10, m=6):
    bulb(g, p, pt, extent, mat, reach, n, m)


def garment(g, p, sections, mat, reach=MID, n=32, count=9, phase=0):
    """Fit elliptical horizontal sections. Drift the creases from the hip
    to the hem, clustering ridges on the pinched side of each fold."""
    rings = []
    for h, x, z, w, d, fold, shift in sections:
        ring = []
        for i in range(n):
            t = tau * i / n
            a = t + 0.085 * sin(t * 3 + phase) + 0.029 * cos(4 * t + shift)
            phi = count * a + shift + phase
            flare = 1 + fold * (
                0.75 * cos(phi)
                + 0.23 * sin(phi * 2 + 0.24)
                + 0.34 * sin(4 * t + phase - 0.32 * shift)
            )
            ring.append(p(x + w * sin(t) * flare, z + d * cos(t) * flare, h))
        rings.append(ring)
    loft(g, rings, mat, reach, cap=True)


def sheet(g, p, curves, mat, reach=CLOSE):
    """Ruled strips, for a hem which must lift away from the underlying gown."""
    loft(g, [[p(*v) for v in row] for row in curves], mat, reach, closed=False)


def folds(g, p, rails, mat, reach=MID, divisions=3):
    """Interpolate alternating ridges and valleys as one continuous cloth.

    Rails run along each fold, not across the cloth. Centred differences
    soften the creases and let the rim curve around a supporting arm.
    """

    def smooth(a):
        x = np.concatenate((a[:1], a, a[-1:]))
        left, right = x[1:-2], x[2:-1]
        u = (right - x[:-3]) * 0.5
        v = (x[3:] - left) * 0.5
        t = np.arange(divisions)[None, :, None, None] / divisions
        rows = (
            left[:, None] * (1 - t) ** 2 * (1 + 2 * t)
            + right[:, None] * t * t * (3 - 2 * t)
            + t * (1 - t) ** 2 * u[:, None]
            - t * t * (1 - t) * v[:, None]
        )
        return np.concatenate((rows.reshape(-1, *left.shape[1:]), a[-1:]))

    sheet(g, p, smooth(smooth(np.asarray(rails)).swapaxes(0, 1)), mat, reach)


def leaf(g, p, base, tip, width, mat, reach=TRIM, roll=0):
    """A two-sided leaf with a raised midrib and different attachment planes."""
    x, z, y = base
    dx, dz, dy = (v - u for u, v in zip(base, tip, strict=True))
    h = max(0.00001, (dy * dy + dx * dx) ** 0.5)
    w = width / h * cos(roll)
    a = p(*base)
    b = p(*tip)
    mid = x + 0.48 * dx, z + 0.48 * dz, y + 0.48 * dy
    spine = p(mid[0], mid[1] + 0.48 * width, mid[2])
    left = p(mid[0] - dy * w, mid[1] - sin(roll) * width, mid[2] + dx * w)
    right = p(mid[0] + dy * w, mid[1] + sin(roll) * width, mid[2] - dx * w)
    for u, v in ((a, left), (left, b), (b, right), (right, a)):
        g.tri(u, spine, v, mat, reach)


def hand(g, p, wrist, tips, wide, mat, reach=CLOSE, thumb=-1, grip=0.0):
    """A tapered palm with four articulated fingers and an opposed thumb.

    Tips is the point reached by the middle finger. Wide is a half-width
    vector across the knuckles in the same frame.
    """
    o = np.array(wrist, dtype=float)
    a = np.asarray(tips) - o
    b = np.asarray(wide, dtype=float)
    w = np.linalg.norm(b)
    radius = w * getattr(p, "scale", 1.0)
    c = np.cross(a, b)
    c *= w / max(np.linalg.norm(c), 1.0e-6)

    def pt(i, j, k):
        return p(*(o + a * i + b * j + c * k))

    loops = []
    for i, r, d in [
        (-0.095, 0.59, 0.56),
        (0.056, 0.76, 0.53),
        (0.34, 1, 0.49),
        (0.52, 0.98, 0.34),
        (0.613, 0.81, 0.21),
    ]:
        loops.append(
            [pt(i, r * cos(t * tau / 10), d * sin(t * tau / 10)) for t in range(10)]
        )
    loft(g, loops, mat, reach, cap=True)
    for i, (l, r) in enumerate(
        ((0.93, 0.245), (1.0, 0.254), (0.962, 0.229), (0.83, 0.19))
    ):
        j = thumb * (0.687 - 0.457 * i)
        pipe(
            g,
            [
                pt(0.436, j * 0.91, 0),
                pt(0.615, j, 0.02),
                pt(0.5 * l + 0.30, j * 0.987, 0.121 + 0.38 * grip),
                pt(l - 0.042, j * 0.925, 0.23 + grip),
                pt(l, j * 0.895, 0.27 + grip),
            ],
            np.array([r * 0.96, r, 0.88 * r, 0.72 * r, 0.23 * r]) * radius,
            mat,
            reach,
            6,
            True,
        )
    pipe(
        g,
        [
            pt(0.105, 0.47 * thumb, 0.06),
            pt(0.269, thumb * 0.95, 0.18),
            pt(0.437, thumb * 1.155, 0.338 + 0.31 * grip),
            pt(0.603, thumb * 0.881, 0.481 + 0.36 * grip),
            pt(0.63, thumb * 0.82, 0.42 + 0.45 * grip),
        ],
        np.array([0.37, 0.36, 0.276, 0.23, 0.071]) * radius,
        mat,
        reach,
        7,
        True,
    )


def locks(g, p, mat, hair, reach, style):
    # The hair starts at a central part. A lock is widest as it sweeps
    # down the temples. The nape stays clear of the cheekbones.
    dark = shade(hair, 0.84)
    swell(g, p, (0, -0.335, 0.293), (1.074, 0.985, 1.321), hair, reach, 14, 9)
    for s in (-1, 1):
        for i in range(4):
            t = i * 0.157
            path = [
                (s * (0.035 + 0.06 * i), 0.812 - 0.82 * t, 1.022 + 0.81 * t),
                (s * (0.29 + 0.12 * i), 0.85 - 0.915 * t, 1.018 + 0.58 * t),
                (s * (0.608 + 0.089 * i), 0.732 - t, 0.804 + 0.57 * t),
                (s * (0.872 + 0.042 * i), 0.508 - 1.11 * t, 0.678 + 0.312 * t),
                (s * (0.971 + 0.04 * i), 0.29 - 1.34 * t, 0.389 + 0.25 * t),
                (s * (1.042 + 0.025 * i), -0.136 - 1.54 * t, 0.246 - 0.61 * t),
                (s * 0.79, -0.652 - t, 0.129 - 0.73 * t),
            ]
            curved(
                g,
                p,
                path,
                [0.103, 0.159, 0.178, 0.211, 0.157, 0.181, 0.076],
                hair if i % 2 == 0 else dark,
                reach,
                7,
            )
            if i < 3 and style != "child":
                line(
                    g,
                    p,
                    [
                        (x + (0.132 if index > 2 else 0.033) * s, z + 0.117, h + 0.07)
                        for index, (x, z, h) in enumerate(path[:6])
                    ],
                    [0.019, 0.055, 0.048, 0.042, 0.041, 0.018],
                    shade(hair, 1.12),
                    TRIM,
                    5,
                )
        if style in ("wavy", "marianne", "christ", "liberty", "michael", "fallen"):
            for k in range(3):
                x = 0.959 - 0.22 * k
                z = -0.179 - 0.358 * k
                tail = -1.38 if style in ("christ", "liberty", "marianne") else -0.674
                path = [
                    (s * x, z, 0.53),
                    (s * (x + 0.146), z - 0.144, 0.224),
                    (s * (x + 0.171), z - 0.195, -0.072),
                    (s * (x + 0.07), z - 0.054, -0.356),
                    (s * (x + 0.141), z + 0.069, tail + 0.311),
                    (s * (x + 0.049), z + 0.098, tail + 0.07),
                    (s * (x - 0.066), z + 0.165, tail),
                ]
                curved(
                    g,
                    p,
                    path,
                    [0.179, 0.246, 0.253, 0.207, 0.19, 0.143, 0.047],
                    hair,
                    reach,
                )
        if style == "michael":
            for i in range(3):
                a = -0.04 + i * 0.46
                line(
                    g,
                    p,
                    [
                        (s * (0.31 + 0.46 * a), 0.68 - 0.24 * a, 1.188 + 0.082 * i),
                        (s * (0.39 + 0.61 * a), 0.72 - 0.457 * a, 1.423 - 0.153 * i),
                        (s * (0.59 + 0.64 * a), 0.649 - 0.562 * a, 1.218 - 0.119 * i),
                        (s * (0.771 + 0.491 * a), 0.482 - 0.561 * a, 1.015 - 0.18 * i),
                        (s * (0.782 + 0.369 * a), 0.545 - 0.477 * a, 0.867 - 0.19 * i),
                        (s * (0.641 + 0.434 * a), 0.662 - 0.492 * a, 0.918 - 0.14 * i),
                    ],
                    [0.086, 0.215, 0.219, 0.189, 0.096, 0.047],
                    hair,
                    reach,
                )
    if style in ("marianne", "christ", "liberty", "equality"):
        for i in range(3):
            off = 0.083 * i
            curved(
                g,
                p,
                [
                    (-0.493, 0.568, 1.08 + off),
                    (-0.231, 0.737, 1.139 + off),
                    (-0.047, 0.841, 1.113 + off),
                    (0.196, 0.853, 1.173 + off),
                    (0.421, 0.79, 1.122 + off),
                    (0.616, 0.646, 1.027 + off),
                ],
                [0.016, 0.087, 0.073, 0.064, 0.043, 0.009],
                hair,
                CLOSE,
                6,
            )
    if style in ("equality", "liberty", "victory", "wavy"):
        swell(g, p, (0, -1.14, 0.553), (0.673, 0.564, 0.611), hair, reach)
        for i in range(4):
            t = tau * i / 4
            swell(
                g,
                p,
                (0.493 * sin(t), -1.322, 0.581 + 0.483 * cos(t)),
                (0.283, 0.291, 0.316),
                hair,
                reach,
                7,
                5,
            )


# Cross sections of the face from chin to crown, in cheek half-widths.
# Height, half-width, front plane, occiput and median nasal projection.
# The shallow brow-to-nose transition and the squared mouth are taken
# from the front and three-quarter views of the Morice bronzes.
FACIAL_PROFILE = (
    (-1.327, 0.09, 0.728, 0.445, 0),
    (-1.268, 0.337, 0.866, 0.167, 0),
    (-1.16, 0.52, 0.963, -0.207, 0),
    (-1.045, 0.64, 0.986, -0.381, 0),
    (-0.954, 0.704, 0.955, -0.474, 0),
    (-0.844, 0.759, 0.97, -0.585, 0),
    (-0.751, 0.779, 1.012, -0.671, 0),
    (-0.644, 0.804, 1.024, -0.752, 0),
    (-0.542, 0.832, 1.012, -0.834, 0.045),
    (-0.451, 0.859, 1.011, -0.907, 0.251),
    (-0.366, 0.89, 1.009, -0.987, 0.363),
    (-0.258, 0.925, 1.02, -1.031, 0.312),
    (-0.132, 0.959, 1.038, -1.098, 0.246),
    (0.008, 0.958, 1.019, -1.12, 0.203),
    (0.139, 0.944, 1.018, -1.136, 0.16),
    (0.252, 0.924, 1.057, -1.163, 0.095),
    (0.392, 0.929, 1.087, -1.201, 0.018),
    (0.637, 0.91, 1.086, -1.19, 0),
    (0.893, 0.847, 0.994, -1.106, 0),
    (1.117, 0.737, 0.854, -0.963, 0),
    (1.311, 0.52, 0.628, -0.732, 0),
    (1.437, 0.25, 0.345, -0.458, 0),
    (1.508, 0.046, 0.017, -0.101, 0),
)


def portrait(
    g,
    p,
    origin,
    w,
    mat,
    hair,
    style="wavy",
    turn=0,
    tilt=0,
    nod=0,
    reach=CLOSE,
    small=False,
):
    """Sculpt brow, orbital hollows, nasolabial planes and lips into the skull.
    Neck attachment and head movement are independent of the material.
    """
    child = style == "child"
    q = pose(p, origin, w, turn, tilt, nod)
    recess = shade(mat, 0.706 if mat[0] == 44 and mat[-1] == 227 else 0.61)
    soft = shade(mat, 0.871)
    angles = [
        0.0,
        0.079,
        0.145,
        0.207,
        0.28,
        0.37,
        0.467,
        0.58,
        0.725,
        0.871,
        1.044,
        1.27,
        1.51,
        1.84,
        2.25,
        2.68,
    ]
    profile = FACIAL_PROFILE
    if small:
        angles = angles[::2]
        profile = [
            v
            for i, v in enumerate(profile)
            if i not in (1, 4, 6, 8, 11, 13, 16, 19, 21)
        ]
    rings = []
    for h, rx, front, back, nose in profile:
        ring = []
        for t in [-v for v in reversed(angles[1:])] + angles + [pi]:
            x = rx * sin(t)
            c = cos(t)
            z = (front + back) * 0.5 + (front - back) * 0.5 * c
            if c > 0:
                u = abs(x)
                hollow = exp(-(((u - 0.419) / 0.309) ** 2))
                z -= 0.147 * hollow * exp(-(((h - 0.067) / 0.168) ** 2))
                z += (0.136 if style == "virgin" else 0.097) * exp(
                    -(((h + 0.234) / 0.233) ** 2) - ((u - 0.545) / 0.247) ** 2
                )
                z += 0.066 * hollow * exp(-(((h - 0.267) / 0.089) ** 2))
                z += nose * exp(-((u / 0.136) ** 2)) * (0.65 if child else 1)
                z += 0.103 * exp(
                    -(((h + 0.41) / 0.067) ** 2) - ((u - 0.137) / 0.078) ** 2
                )
                z += 0.06 * exp(
                    -(((u - 0.248) / 0.258) ** 2) - ((h + 0.676) / 0.241) ** 2
                )
            if style == "virgin":
                x *= 0.971 - 0.043 * exp(-(((h + 0.912) / 0.302) ** 2))
            elif style in ("christ", "fallen"):
                x *= 0.935 + 0.057 * exp(-(((h + 0.876) / 0.299) ** 2))
            elif style == "marianne":
                x *= 1.016 + 0.039 * exp(-(((h + 0.861) / 0.323) ** 2))
            if child:
                x *= 1.048
                if h < 0.05:
                    hscale = 0.786
                else:
                    hscale = 1.04
            else:
                hscale = 1.0
            ring.append(q(x, z, h * hscale))
        rings.append(ring)
    loft(g, rings, mat, reach, cap=True)
    for s in (-1, 1):
        # A shallow almond cut into the orbit. On pale stone a lowered
        # upper eyelid carries the gaze even without a painted pupil.
        veiled = style in ("virgin", "veil")
        eye = pose(q, (s * 0.383, 0.777 if not child else 0.799, 0.053), turn=s * 0.365)
        gaze = -0.032 if veiled else (-0.014 if style == "christ" else 0.003)
        swell(
            g,
            eye,
            (0, 0, 0),
            (0.222, 0.119, 0.094),
            shade(mat, 0.979 if veiled else 0.908),
            reach,
            12,
            6,
        )
        for side in (-1, 1):
            lid = []
            crease = []
            transition = []
            for j in range(11):
                t = j * 0.2 - 1.0
                arc = 1 - t * t
                x = s * 0.225 * t
                z = 0.124 - 0.083 * t * t
                y = 0.019 * t + (0.086 if side == 1 else -0.056) * arc - 0.011
                if side == 1:
                    y += gaze * arc * 1.35
                lid.append((x, z, y))
                crease.append((x * 1.07, z + 0.017 * arc, y + side * 0.046 * arc))
                transition.append(
                    (
                        x * 1.12,
                        z - 0.069 + arc * (0.018 if side == 1 else 0.043),
                        y + side * (0.064 + 0.117 * arc),
                    )
                )
            sheet(g, eye, [lid, crease, transition], mat, TRIM)
            line(
                g,
                eye,
                lid,
                [
                    0.004,
                    0.011,
                    0.014,
                    0.017,
                    0.017,
                    0.016,
                    0.017,
                    0.018,
                    0.014,
                    0.009,
                    0.004,
                ],
                soft if side == 1 else mat,
                TRIM,
                5,
            )
        if not small:
            if not veiled:
                swell(
                    g, eye, (0, 0.113, gaze), (0.057, 0.012, 0.055), recess, TRIM, 10, 5
                )
                swell(
                    g,
                    eye,
                    (0, 0.124, gaze),
                    (0.023, 0.005, 0.026),
                    shade(recess, 0.817),
                    TRIM,
                    7,
                    4,
                )
            curved(
                g,
                q,
                [
                    (s * 0.123, 1.036, 0.228),
                    (s * 0.309, 1.044, 0.283),
                    (s * 0.482, 0.964, 0.313),
                    (s * 0.649, 0.836, 0.293),
                    (s * 0.797, 0.61, 0.189),
                ],
                [0.009, 0.034, 0.036, 0.027, 0.006],
                shade(mat, 0.927),
                TRIM,
                6,
            )

            swell(
                g,
                q,
                (
                    s * 0.127,
                    1.118 if not child else 1.066,
                    -0.418 if not child else -0.311,
                ),
                (0.083, 0.068, 0.051),
                mat,
                TRIM,
                8,
                5,
            )
            swell(
                g,
                q,
                (
                    s * 0.127,
                    1.164 if not child else 1.106,
                    -0.459 if not child else -0.343,
                ),
                (0.037, 0.022, 0.013),
                recess,
                TRIM,
                6,
                4,
            )
        ear = pose(q, (s * 0.932, -0.054, -0.171), turn=s * 1.04)
        swell(g, ear, (0, 0, 0.03), (0.156, 0.121, 0.34), mat, reach, 8, 5)
        if not small:
            line(
                g,
                ear,
                [
                    (0.06, 0.051, -0.206),
                    (0.135, 0.076, 0.085),
                    (0.084, 0.047, 0.262),
                    (-0.054, 0.064, 0.301),
                    (-0.151, 0.091, 0.145),
                    (-0.071, 0.121, 0.016),
                ],
                [0.05, 0.043, 0.061, 0.041, 0.046, 0.029],
                mat,
                TRIM,
                5,
            )
    y = -0.738 if not child else -0.567
    mouth = [
        (-0.304, 1.006, 0.002),
        (-0.208, 1.069, 0.025),
        (-0.094, 1.111, 0.014),
        (0, 1.127, 0.004),
        (0.098, 1.114, 0.016),
        (0.202, 1.073, 0.021),
        (0.301, 1.007, 0.002),
    ]
    for offset, material, wid in (
        (0.037, mat, 0.045),
        (-0.043, mat, 0.052),
        (0, recess, 0.012),
    ):
        width = 0.943 if style in ("virgin", "christ") else 1.0
        lift = 0.028 if style == "virgin" else (-0.018 if style == "marianne" else 0.0)
        curved(
            g,
            q,
            [
                (
                    x * width,
                    z + (0.018 if not offset else -0.03) - 0.083 * (x / 0.304) ** 4,
                    y + dy + offset + lift * (x / 0.304) ** 2,
                )
                for x, z, dy in mouth
            ],
            [wid * 0.28, wid * 0.75, wid, wid, wid, wid * 0.77, wid * 0.24],
            material,
            TRIM,
            6,
        )
    if child or small:
        swell(g, q, (0, -0.224, 0.486), (1.032, 1.126, 1.076), hair, reach, 11, 7)
        for i in range(-3, 4):
            t = i * 0.438
            swell(
                g,
                q,
                (0.904 * sin(t), 0.951 * cos(t) - 0.106, 0.958 - 0.35 * abs(t)),
                (0.217, 0.193, 0.231),
                hair,
                reach,
                7,
                5,
            )
    else:
        locks(g, q, mat, hair, reach, style)
    if style == "christ":
        # The short beard lies against the cheeks with a split under the chin.
        swell(g, q, (0, 0.432, -1.056), (0.601, 0.579, 0.457), hair, reach, 14, 7)
        for s in (-1, 1):
            for i in range(6):
                a = (i + 0.52) / 6
                curved(
                    g,
                    q,
                    [
                        (s * (0.811 - 0.55 * a), 0.358 + 0.59 * a, -0.292 - 0.634 * a),
                        (s * (0.711 - 0.65 * a), 0.682 + 0.32 * a, -0.838 - 0.281 * a),
                        (s * (0.57 - 0.491 * a), 0.897 + 0.112 * a, -1.14 - 0.174 * a),
                        (s * (0.451 - 0.354 * a), 0.89 + 0.057 * a, -1.26 - 0.213 * a),
                        (
                            s * (0.36 - 0.341 * a),
                            0.856 + 0.038 * a,
                            -1.41 - 0.214 * a + 0.061 * sin(i * 1.43),
                        ),
                    ],
                    [0.044, 0.13, 0.128, 0.114, 0.015],
                    hair if i % 2 else soft,
                    reach,
                    7,
                )
            curved(
                g,
                q,
                [
                    (0, 1.166, -0.571),
                    (s * 0.213, 1.146, -0.611),
                    (s * 0.332, 1.108, -0.766),
                    (s * 0.446, 0.93, -0.896),
                    (s * 0.379, 0.951, -1.157),
                ],
                [0.029, 0.062, 0.064, 0.057, 0.019],
                hair,
                reach,
            )
    return q


def crown(g, p, mat, reach=CLOSE):
    """A low pierced band and repeating fleurs-de-lis."""
    garment(
        g,
        p,
        [
            (0.872, 0, -0.059, 1.089, 1.212, 0, 0),
            (0.944, 0, -0.06, 1.112, 1.233, 0, 0),
            (1.107, 0, -0.062, 1.131, 1.249, 0, 0),
            (1.206, 0, -0.063, 1.167, 1.285, 0, 0),
        ],
        mat,
        reach,
        22,
    )
    for i in range(8):
        a = tau * i / 8
        q = pose(p, (1.104 * sin(a), 1.205 * cos(a) - 0.059, 1.172), turn=a)
        swell(
            g,
            q,
            (0, 0.049, -0.129),
            (0.096, 0.065, 0.081),
            shade(mat, 0.85),
            TRIM,
            7,
            4,
        )
        leaf(g, q, (0, 0.035, -0.016), (0, 0.121, 0.589), 0.167, mat, reach)
        for s in (-1, 1):
            line(
                g,
                q,
                [
                    (0, 0.034, -0.01),
                    (s * 0.097, 0.081, 0.153),
                    (s * 0.221, 0.103, 0.25),
                    (s * 0.28, 0.077, 0.226),
                    (s * 0.274, 0.076, 0.142),
                ],
                [0.06, 0.053, 0.08, 0.063, 0.029],
                mat,
                reach,
                5,
            )


def laurel(g, p, mat):
    for s in (-1, 1):
        # Root each opposing pair of leaves on its shared curved stem.
        stem = []
        for i in range(8):
            a = 0.57 + 0.292 * i
            stem.append(
                (s * 1.192 * sin(a), 1.084 * cos(a), 0.495 + 0.38 * max(0.0, cos(a)))
            )
        curved(
            g,
            p,
            stem,
            [0.037, 0.057, 0.063, 0.071, 0.071, 0.069, 0.061, 0.041],
            mat,
            CLOSE,
            7,
            True,
        )
        for i, (x, z, h) in enumerate(stem):
            a = 0.57 + 0.292 * i
            u = 0.264 * cos(a)
            leaf(
                g,
                p,
                (x, z, h),
                (x + s * (u + 0.19), z + 0.291, h + 0.344),
                0.128,
                mat,
                CLOSE,
                s * 0.324,
            )
            leaf(
                g,
                p,
                (x, z, h - 0.016),
                (x + s * (u + 0.17), z + 0.389, h - 0.249),
                0.117,
                mat,
                CLOSE,
                -s * 0.302,
            )


def drape(g, p, seams, mat, reach=MID, cuts=23, pleats=4, hem=0):
    """Hang a cloth between rails specified in the local figure frame.

    Each row supplies the two opposite edges, the bow of the fabric,
    relief of its pleats and phase. A positive bow points towards the
    spectator. The hems can slant independently of the fold direction.
    """
    loops = []
    for left, right, bow, depth, phase in seams:
        row = []
        for j in range(cuts + 1):
            t = j / cuts
            a = tau * pleats * t + phase + 0.39 * sin(phase + tau * t)
            x, z, y = (l + (r - l) * t for l, r in zip(left, right, strict=True))
            d = sin(pi * t)
            row.append(
                (
                    x + 0.33 * depth * sin(a),
                    z + bow * d + depth * (cos(a) + 0.21 * cos(a * 2.0)),
                    y - 0.69 * depth * d + 0.28 * depth * sin(a),
                )
            )
        loops.append(row)
    sheet(g, p, loops, mat, reach)
    if hem:
        line(g, p, loops[-1], hem, shade(mat, 1.08), CLOSE, 5)
    return loops


def sandal(g, p, heel, length, mat, turn=0, reach=MID):
    """A load-bearing heel, sloping instep and five separated toes."""
    q = pose(p, heel, length, turn=turn)
    line(
        g,
        q,
        [
            (0, 0.009, 0.118),
            (0, 0.121, 0.137),
            (0, 0.345, 0.115),
            (0, 0.596, 0.116),
            (0, 0.745, 0.096),
        ],
        [0.117, 0.144, 0.123, 0.123, 0.089],
        mat,
        reach,
        9,
        True,
    )
    swell(g, q, (0, 0.268, 0.078), (0.145, 0.364, 0.088), mat, reach)
    swell(g, q, (0, 0.601, 0.091), (0.195, 0.229, 0.105), mat, reach)
    for i in range(5):
        x = -0.135 + 0.07 * i
        end = 1.0 - 0.011 * i * i
        line(
            g,
            q,
            [
                (x * 0.9, 0.667, 0.107),
                (x, end - 0.083, 0.081),
                (x, end - 0.026, 0.074),
                (x, end, 0.078),
            ],
            [0.049, 0.055 - 0.005 * i, 0.052 - 0.005 * i, 0.017],
            mat,
            TRIM,
            6,
            True,
        )
    for j in range(2):
        line(
            g,
            q,
            [
                (-0.162, 0.39 + 0.164 * j, 0.103),
                (-0.081, 0.354 + 0.173 * j, 0.225),
                (0.051, 0.337 + 0.166 * j, 0.238),
                (0.164, 0.336 + 0.156 * j, 0.108),
            ],
            0.025,
            shade(mat, 0.87),
            CLOSE,
            5,
        )


def clasp(g, p, center, width, mat, tilt=0.0):
    """Folded rectangular belt frame with a pin."""
    q = pose(p, center, width, tilt=tilt)
    line(
        g,
        q,
        [
            (-0.484, 0, -0.309),
            (-0.511, 0, 0.259),
            (-0.437, 0.018, 0.316),
            (0.439, 0.018, 0.316),
            (0.489, 0, 0.261),
            (0.501, 0, -0.312),
            (-0.501, 0, -0.309),
        ],
        0.078,
        mat,
        CLOSE,
        6,
    )
    line(
        g,
        q,
        [(0, 0.062, 0.386), (0, 0.051, -0.068), (-0.062, 0.087, -0.409)],
        [0.092, 0.069, 0.021],
        mat,
        TRIM,
        6,
        True,
    )


def feather(g, p, path, width, mat, reach=MID, stem=True):
    """Tapered vane, raised shaft and a rounded edge on the reverse."""
    rows = []
    spine = []
    for i, pt in enumerate(path):
        x, z, y = pt
        x0, _, y0 = path[max(i - 1, 0)]
        x1, _, y1 = path[min(i + 1, len(path) - 1)]
        dx, dy = x1 - x0, y1 - y0
        length = max(0.0001, (dx * dx + dy * dy) ** 0.5)
        t = i / (len(path) - 1)
        w = width * (0.19 + 0.751 * sin(t * pi) ** 0.663 - 0.13 * t)
        spine.append((x, z + 0.289 * w, y))
        rows.append(
            [
                p(x + w * u * dy / length, z + w * v, y - w * u * dx / length)
                for u, v in [
                    (-1, 0),
                    (-0.49, 0.177),
                    (0, 0.31),
                    (0.657, 0.155),
                    (1, 0),
                    (0.053, -0.261),
                ]
            ]
        )
    loft(g, rows, mat, reach, cap=True)
    if stem:
        line(
            g,
            p,
            spine,
            np.linspace(0.131, 0.018, len(path)) * width,
            shade(mat, 1.083),
            CLOSE,
            5,
        )
