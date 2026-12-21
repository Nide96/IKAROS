"""Offline flight model verification. No GPU or game installation required.

TII Racing, Race Against the Machine v3.0.0, data under CC BY 4.0.
https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0
No videos or raw logs are included in IKAROS.
"""

import argparse
import hashlib
import io
import json
import struct
import subprocess
import zlib
from pathlib import Path

import numpy as np
from scipy.ndimage import gaussian_filter1d
from scipy.optimize import nnls

TRAIN = (1, 7, 13)
CHECK = (6, 10, 16)
MANIFEST = json.loads(Path(__file__).with_name("tii.json").read_text())
RELEASE = "https://github.com/tii-racing/drone-racing-dataset/releases/download/v3.0.0"
MASS = 0.665  # nominal IKAROS reference, not the TII mass
LINEAR = 0.042 / MASS


def fetch(entry, dest):
    """Use a single verified ZIP member. No archive paths are extracted."""
    first = entry["start"]
    count = entry["compressed"] + 1024
    url = f"{RELEASE}/piloted_zipchunk{entry['part']:02d}"
    block = subprocess.check_output(
        [
            "curl",
            "-fsSL",
            "--proto",
            "=https",
            "--proto-redir",
            "=https",
            "--retry",
            "3",
            "--max-time",
            "180",
            "--max-filesize",
            str(count),
            "--range",
            f"{first}-{first + count - 1}",
            url,
        ]
    )
    if len(block) != count or block[:4] != b"PK\x03\x04" or block[8:10] != b"\x08\x00":
        raise ValueError(f"Unexpected ZIP entry for {dest}")
    name, extra = struct.unpack_from("<HH", block, 26)
    pos = 30 + name + extra
    stream = zlib.decompressobj(-15)
    data = stream.decompress(block[pos : pos + entry["compressed"]], entry["bytes"] + 1)
    if (
        not stream.eof
        or len(data) != entry["bytes"]
        or hashlib.sha256(data).hexdigest() != entry["sha256"]
    ):
        raise ValueError(f"Invalid TII release bytes for {dest}")
    dest.parent.mkdir(parents=True, exist_ok=True)
    with dest.open("xb") as f:
        f.write(data)


def verified_csv(root, n, download):
    entry = MANIFEST[str(n)]
    path = root / entry["file"]
    if not path.exists() and download:
        fetch(entry, path)
    with path.open("rb") as file:
        if hashlib.file_digest(file, "sha256").hexdigest() != entry["sha256"]:
            raise ValueError(f"Expected TII v3.0.0 data in {path}")
    return path


def telemetry(root, n, download):
    path = verified_csv(root, n, download)
    with path.open() as file:
        fields = file.readline().strip().split(",")
        keys = [
            "elapsed_time",
            "drone_x",
            "drone_y",
            "drone_z",
            "drone_residual",
            "vbat",
        ]
        keys += [f"thrust[{i}]" for i in range(4)] + [
            f"drone_rot[{i}]" for i in range(9)
        ]
        keys += [f"{sensor}_{axis}" for sensor in ("accel", "gyro") for axis in "xyz"]
        m = np.loadtxt(file, delimiter=",", usecols=[fields.index(key) for key in keys])
    dt = 0.002
    if not np.all(np.isfinite(m)) or not np.allclose(np.diff(m[:, 0]), dt, atol=1.0e-7):
        raise ValueError(f"Invalid time series in {path}")
    # TII stores the body basis in columns. Treat each stored basis vector as a row
    # to map a world vector into the flight frame (forward, left, up).
    body = m[:, 10:19].reshape(-1, 3, 3)
    if not np.allclose(
        body @ body.transpose(0, 2, 1), np.eye(3), atol=1e-5
    ) or not np.allclose(np.linalg.det(body), 1.0, atol=1e-5):
        raise ValueError(f"Invalid rotation matrices in {path}")
    world = gaussian_filter1d(np.gradient(m[:, 1:4], dt, axis=0), 14, axis=0)
    specific = np.gradient(world, dt, axis=0) + [0, 0, 9.81]
    v = np.einsum("ijk,ik->ij", body, world)
    a = np.einsum("ijk,ik->ij", body, specific)
    speed = np.linalg.norm(v, axis=1)
    valid = (
        (m[:, 3] > 0.6)
        & (m[:, 4] < 0.004)
        & (np.linalg.norm(a, axis=1) < 65)
        & (speed < 30)
    )
    # A collective command proxy, not a tachometer. Equal speeds avoid inferring
    # individual motor order from the racing drone's mixer.
    drive = m[:, 6:10].mean(axis=1) * m[:, 5] / 22.2
    samples = v[valid], a[valid], drive[valid]
    # Secondary checks only. The IMU is not used to select or fit coefficients.
    accel = gaussian_filter1d(m[:, 19:21], 14, axis=0)[valid]
    gyro = gaussian_filter1d(m[:, 22:25], 5, axis=0)[valid]
    return samples, (world, body, a[:, 2], drive, valid), (accel, gyro)


def fit(training):
    hover = []
    for v, a, drive in training:
        hover.extend(drive[(np.linalg.norm(v, axis=1) < 3) & (abs(a[:, 2] - 9.81) < 1)])
    neutral = round(float(np.median(hover)), 3)
    if not np.isfinite(neutral) or neutral <= 0:
        raise ValueError("No reference for hover")
    v, a, drive = [np.concatenate(g) for g in zip(*training)]
    X = np.column_stack((np.linalg.norm(v, axis=1), drive / neutral))
    # Estimate nonnegative coefficients in acceleration space. Vertical acceleration
    # and ground gain are intentionally outside the scope of this fit.
    coeff = np.array(
        [nnls(X * v[:, i, None], -a[:, i] - LINEAR * v[:, i])[0] for i in (0, 1)]
    )
    return neutral, coeff


def loads(binary, rows):
    data = io.StringIO()
    np.savetxt(data, rows, fmt="%.15g")
    output = subprocess.check_output(
        [str(binary.resolve()), "--loads"], input=data.getvalue().encode()
    )
    result = np.loadtxt(io.BytesIO(output), ndmin=2)
    if result.shape != (len(rows), 5) or not np.all(np.isfinite(result)):
        raise ValueError("Invalid response from the C++ model")
    return result


def propagate(binary, telemetry, neutral):
    """Predict velocity for 250 ms without re-injecting the measured velocity.

    Attitude and axial specific acceleration are prescribed by motion capture.
    This tests the drag law in isolation, not the complete controller.
    """
    world, body, axial, drive, valid = telemetry
    ticks = 125
    start = np.arange(0, len(valid) - ticks, ticks)
    start = start[np.all(valid[start[:, None] + np.arange(ticks + 1)], axis=1)]
    count = len(start)
    if not count:
        raise ValueError("No complete windows")
    # Evaluate all baseline windows first, followed by the same windows for 0.20.
    ids = np.tile(start, 2)
    velocity = world[ids].copy()
    rows = np.zeros((2 * count, 10))
    for j in range(ticks):
        i = ids + j
        attitude = body[i]
        v = np.einsum("ijk,ik->ij", attitude, velocity)
        rows[:, :3] = np.column_stack((-v[:, 1], v[:, 2], -v[:, 0]))
        rows[:, 6:] = drive[i, None] / neutral
        forces = loads(binary, rows)
        horizontal = np.vstack((forces[:count, [1, 0]], forces[count:, [3, 2]]))
        local = np.column_stack((-horizontal / MASS, axial[i]))
        acceleration = np.einsum("ijk,ij->ik", attitude, local) - [0, 0, 9.81]
        velocity += acceleration * 0.002
    errors = np.linalg.norm(velocity - world[ids + ticks], axis=1).reshape(2, count)
    old, new = np.sqrt(np.mean(errors**2, axis=1))
    return {"windows": count, "old_m_s": float(old), "new_m_s": float(new)}


def compare(binary, n, samples, neutral, coeff, imu=None):
    v, a, drive = samples
    npts = len(v)
    # FLU -> right, up, back. Evaluate both models at the same instantaneous
    # velocity, no wind. Angular inputs cancel for the equal-RPM planar force.
    u = drive / neutral
    rows = np.zeros((npts, 10))
    rows[:, :3] = np.column_stack((-v[:, 1], v[:, 2], -v[:, 0]))
    rows[:, 6:] = u[:, None]
    forces = loads(binary, rows)
    old = -forces[:, [1, 0]] / MASS
    new = -forces[:, [3, 2]] / MASS
    speed = np.linalg.norm(v, axis=1)
    y = a[:, :2]
    fit = -v[:, :2] * (LINEAR + np.column_stack((speed, u)) @ coeff.T)
    within = speed <= 20
    # The game stores the fitted coefficients rounded to six decimal places.
    if not np.allclose(new[within], fit[within], rtol=0, atol=0.0004):
        raise ValueError("C++ coefficients differ from the training fit")

    def score(prediction, reference=y):
        error = prediction - reference
        return {
            "rmse": float(np.sqrt(np.mean(error**2))),
            "axes": np.sqrt(np.mean(error**2, axis=0)).tolist(),
            "mae": float(np.mean(np.abs(error))),
        }

    result = {
        "flight": n,
        "split": "fit" if n in TRAIN else "validation",
        "samples": npts,
        "max_speed": float(speed.max()),
        "old": score(old),
        "new": score(new),
    }
    if imu is not None:
        accel, gyro = imu
        result["accelerometer"] = {
            "old": score(old, accel),
            "new": score(new, accel),
        }
        # A rotating drone can have a large body rate even at low airspeed.
        # Use the same threshold for all held-out flights.
        fast = np.linalg.norm(gyro, axis=1) >= np.deg2rad(200.0)
        if np.any(fast):
            result["rotation_ge_200_deg_s"] = {
                "samples": int(fast.sum()),
                "old": score(old[fast], y[fast]),
                "new": score(new[fast], y[fast]),
            }
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("data", type=Path)
    parser.add_argument(
        "--download",
        action="store_true",
        help="Fetch missing CSV members only (219 MB)",
    )
    args = parser.parse_args()
    train = {i: telemetry(args.data, i, args.download)[0] for i in TRAIN}
    neutral, coeff = fit(train.values())
    results = [
        compare(args.binary, i, samples, neutral, coeff) for i, samples in train.items()
    ]
    for i in CHECK:
        samples, replay, imu = telemetry(args.data, i, args.download)
        row = compare(args.binary, i, samples, neutral, coeff, imu)
        row["velocity_250ms"] = propagate(args.binary, replay, neutral)
        results.append(row)
    holdout = [r for r in results if r["split"] == "validation"]
    mean = {k: float(np.mean([r[k]["rmse"] for r in holdout])) for k in ("old", "new")}
    print(
        json.dumps(
            {
                "hover_proxy": neutral,
                "fit_forward_left": coeff.tolist(),
                "flights": results,
                "validation_mean_rmse": mean,
            },
            indent=2,
            allow_nan=False,
        )
    )


if __name__ == "__main__":
    main()
