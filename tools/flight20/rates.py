"""Offline rate response on new TII Racing v3 piloted flights (CC BY 4.0)."""

import argparse
import io
import json
import subprocess
from pathlib import Path

import numpy as np
from scipy.ndimage import gaussian_filter1d
from scipy.optimize import nnls
from scipy.spatial.transform import Rotation
from validate import verified_csv

FIT = (2, 8, 14)
DEV = (3, 9, 15)
TEST = (4, 5, 11, 12, 17, 18)
# FLU to IKAROS right/up/back. Both frames are right-handed.
BASIS = np.array([[0.0, -1.0, 0.0], [0.0, 0.0, 1.0], [-1.0, 0.0, 0.0]])


def read(root, n, download=False):
    return read_log(root, n, download)[0]


def read_log(root, n, download=False, extra=()):
    path = verified_csv(root, n, download)
    keys = ["elapsed_time", "drone_residual", "drone_x", "drone_y", "drone_z"]
    keys += ["channels_" + k for k in ("roll", "pitch", "yaw", "thrust")]
    keys += ["gyro_" + k for k in "xyz"] + [f"drone_rot[{i}]" for i in range(9)]
    keys.extend(extra)
    with path.open() as file:
        fields = file.readline().strip().split(",")
        m = np.loadtxt(file, delimiter=",", usecols=[fields.index(k) for k in keys])
    if not np.all(np.isfinite(m)) or not np.allclose(
        np.diff(m[:, 0]), 0.002, atol=1.0e-7
    ):
        raise ValueError(f"Invalid timestamps or nonfinite data in {path}")
    rotation = m[:, 12:21].reshape(-1, 3, 3).transpose(0, 2, 1)
    if not np.allclose(
        rotation @ rotation.transpose(0, 2, 1), np.eye(3), atol=1e-5
    ) or not np.allclose(np.linalg.det(rotation), 1.0, atol=1e-5):
        raise ValueError(f"Invalid rotations in {path}")
    velocity = gaussian_filter1d(np.gradient(m[:, 2:5], 0.002, axis=0), 14, axis=0)
    good = (
        (m[:, 4] > 0.60) & (m[:, 1] < 0.004) & (np.linalg.norm(velocity, axis=1) < 30.0)
    )
    sticks = np.clip((m[:, 5:9] - 1500.0) / 500.0, -1.0, 1.0)
    # Gyroscope in FLU, pilot signs +roll right, +pitch forward, +yaw right.
    gyro = np.rad2deg(m[:, 9:12]) * [1.0, 1.0, -1.0]
    return (sticks, gyro, good, rotation, velocity), m[:, 21:]


def fit(data):
    profiles = []
    for group in ((2, 8), (14,)):
        u, y = [
            np.concatenate([data[n][k][data[n][2], :3] for n in group]) for k in (0, 1)
        ]
        slopes = np.array(
            [nnls(np.column_stack((x, x**3)), ref)[0] for x, ref in zip(u.T, y.T)]
        )
        rates = slopes.sum(axis=1)
        if np.any(rates <= 0):
            raise ValueError("Invalid stick rates")
        profiles.append(
            {
                "rate": np.rint(rates).astype(int).tolist(),
                "expo": np.rint(100.0 * slopes[:, 1] / rates).astype(int).tolist(),
            }
        )
    return profiles


def windows(record):
    sticks, gyro, good, rotation, velocity = record
    idx = np.arange(0, len(good) - 500, 500)
    idx = idx[good[idx[:, None] + np.arange(501)].all(axis=1)]
    if not len(idx):
        raise ValueError("No complete windows")
    orientation = Rotation.from_matrix(BASIS @ rotation[idx] @ BASIS.T).as_quat()
    initial = np.column_stack((orientation, velocity[idx] @ BASIS.T, gyro[idx]))
    # Commands are held from the last available sample. Only the scoring
    # reference is interpolated, at the end of each IKAROS simulation step.
    commands = sticks[idx[:, None] + np.arange(480) * 500 // 480]
    step = np.arange(1, 481) * 500
    left = idx[:, None] + step // 480
    f = (step % 480 / 480.0)[None, :, None]
    target = gyro[left] * (1.0 - f) + gyro[np.minimum(left + 1, idx[:, None] + 500)] * f
    return initial, commands, target


def predict(
    binary, record, profile, expected, drive=False, *, lift=False, phase5=False
):
    initial, commands, reference = windows(record)
    text = io.StringIO()
    print(profile, file=text)
    np.savetxt(
        text,
        np.column_stack((initial, commands.reshape(len(initial), -1))),
        fmt="%.15g",
    )
    flag = (
        "--replay-phase5"
        if phase5
        else "--replay-lift"
        if lift
        else "--replay-drive"
        if drive
        else "--replay"
    )
    raw = subprocess.check_output([binary, flag], input=text.getvalue().encode())
    table = np.loadtxt(io.BytesIO(raw))
    if table.shape != (1 + len(initial) * 480, 6) or not np.isfinite(table).all():
        raise ValueError("Invalid rate replay")
    if table[0].tolist() != expected["rate"] + expected["expo"]:
        raise ValueError("Stored profile does not match the stick fit")
    predictions = table[1:].reshape(len(initial), 480, 2, 3)
    return commands, reference, predictions


def replay(binary, record, profile, expected, drive=False, *, lift=False, phase5=False):
    commands, reference, predictions = predict(
        binary, record, profile, expected, drive, lift=lift, phase5=phase5
    )
    # Discard the first 125 ms to reduce sensitivity to unknown initial RPM.
    errors = predictions[:, 60:] - reference[:, 60:, None, :]
    # Changes across a 100 ms interval, away from the stick centre.
    # An event may include several samples. Do not count them as separate maneuvers.
    u = commands[:, :, :3]
    flips = (u[:, 60:] * u[:, 12:-48] < 0.0) & (
        np.abs(u[:, 60:] - u[:, 12:-48]) >= 0.30
    )

    def score(i):
        err = errors[:, :, i, :]
        stats = {
            "rmse": float(np.sqrt(np.mean(err**2))),
            "axes": np.sqrt(np.mean(err**2, axis=(0, 1))).tolist(),
            "p95": float(np.percentile(np.abs(err), 95)),
        }
        if np.any(flips):
            stats["reversal_rmse"] = float(np.sqrt(np.mean(err[flips] ** 2)))
        return stats

    phase = 4 if phase5 else 3 if lift else 2 if drive else 1
    return {
        "windows": len(reference),
        "reversal_samples": int(flips.sum()),
        f"phase{phase}": score(0),
        f"phase{phase + 1}": score(1),
    }


def pulses(binary, drive=False, *, lift=False, phase5=False):
    flag = (
        "--pulses-phase5"
        if phase5
        else "--pulses-lift"
        if lift
        else "--pulses-drive"
        if drive
        else "--pulses"
    )
    raw = subprocess.check_output([binary, flag])
    tests = np.genfromtxt(io.BytesIO(raw), delimiter=",", names=True)
    phases = (4, 5) if phase5 else (3, 4) if lift else (2, 3) if drive else (0, 1, 2)
    if len(tests) != len(phases) * 864 or not all(
        np.isfinite(tests[k]).all() for k in tests.dtype.names
    ):
        raise ValueError("Incomplete pulse suite")
    by_mode = {}
    for phase in phases:
        all_axes = tests[tests["phase"] == phase]
        if len(all_axes) != 864:
            raise ValueError(f"Incomplete phase {phase}")
        by_mode[phase] = all_axes[all_axes["axis"] == 0]
    a, b = by_mode[phases[-2]], by_mode[phases[-1]]
    for key in ("rig", "rate", "sign", "forward", "gas"):
        np.testing.assert_array_equal(a[key], b[key])

    # Tiny residual rates in symmetric trajectories can change sign at
    # floating-point precision. Keep historical reports byte-for-byte.
    tolerance = 1e-9 if phase5 else 0.0

    def stats(x, y):
        diff = y - x
        return {
            "lower": int((diff < -tolerance).sum()),
            "equal": int((abs(diff) <= tolerance).sum()),
            "higher": int((diff > tolerance).sum()),
            "median": [float(np.median(v)) for v in (x, y)],
            "maximum": [float(v.max()) for v in (x, y)],
            "worst_delta": float((y - x).max()),
        }

    metrics = ("yaw_dps", "pitch_dps", "heading_deg", "rise_ms", "settle_ms")
    result = {}
    groups = [
        ("all", np.ones(len(a), dtype=bool)),
        ("moving", a["forward"] != 0),
        ("still", a["forward"] == 0),
    ]
    if phase5:
        # Half a second at 720 deg/s commands one complete revolution.
        full = a["rate"] == 720
        if int(full.sum()) != 96 or np.any(
            abs(b["roll_deg"][full] * b["sign"][full] - 360) > 5
        ):
            raise ValueError("Incomplete or reversed full roll")
        groups.append(("full_roll", full))
        result["comparison_tolerance"] = tolerance
        result["bank_range_deg"] = [
            [float(f(abs(r["roll_deg"][full]))) for f in (min, max)] for r in (a, b)
        ]
    for name, i in groups:
        result[name] = dict(
            count=int(i.sum()), **{k: stats(a[k][i], b[k][i]) for k in metrics}
        )
    result["reference"] = {}
    for phase, r in by_mode.items():
        ref = r[
            (r["rig"] == 0)
            & (r["rate"] == 720)
            & (r["gas"] == 0)
            & (r["forward"] == 13)
        ]
        result["reference"][phase] = [
            {k: float(row[k]) for k in ref.dtype.names} for row in ref
        ]
    for j, key in enumerate(("roll", "pitch", "yaw")):
        s = tests[(tests["axis"] == j) & (tests["phase"] == phases[-1])]
        peaks = s["peak_dps"] / s["rate"]
        result[key] = {
            "count": len(s),
            "peak_ratio_range": [float(peaks.min()), float(peaks.max())],
            "missed_90": int((s["rise_ms"] == 0).sum()),
            "unsettled": int((s["settle_ms"] > 500.0).sum()),
        }
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("data", type=Path)
    parser.add_argument(
        "--download", action="store_true", help="Fetch missing TII CSV members (429 MB)"
    )
    args = parser.parse_args()
    binary = args.binary.resolve()
    calibration = {n: read(args.data, n, args.download) for n in FIT}
    profiles = fit(calibration)
    rows = []
    for group, numbers in (("fit", FIT), ("development", DEV), ("test", TEST)):
        for n in numbers:
            profile = 1 if n < 13 else 2
            data = (
                calibration[n]
                if n in calibration
                else read(args.data, n, args.download)
            )
            rows.append(
                dict(
                    flight=n,
                    split=group,
                    profile=profile,
                    **replay(binary, data, profile, profiles[profile - 1]),
                )
            )
    holdout = [row for row in rows if row["split"] == "test"]
    mean = {
        k: float(np.mean([row[k]["rmse"] for row in holdout]))
        for k in ("phase1", "phase2")
    }
    print(
        json.dumps(
            {
                "profiles": profiles,
                "axis_order": ["roll", "pitch", "yaw"],
                "units": "deg/s",
                "flights": rows,
                "test_mean_rmse": mean,
                "pulses": pulses(binary),
            },
            indent=2,
            allow_nan=False,
        )
    )


if __name__ == "__main__":
    main()
