"""Fit on six piloted TII Racing v3 flights, select on three, measure on nine.

Data CC BY 4.0, https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0
No time shifts or flight-specific adjustments. See docs/v40 for limitations.
"""

import argparse
import io
import json
import subprocess
from dataclasses import dataclass
from pathlib import Path

import numpy as np
import rates
from scipy.ndimage import gaussian_filter1d
from scipy.optimize import nnls
from validate import LINEAR, MASS

FIT = (1, 2, 7, 8, 13, 14)
DEV = (3, 9, 15)
TEST = (4, 5, 6, 10, 11, 12, 16, 17, 18)
DT = 0.002


def smooth(a, b, x):
    u = np.clip((x - a) / (b - a), 0.0, 1.0)
    return u**2 * (3 - 2 * u)


@dataclass
class Log:
    n: int
    controls: tuple
    valid: np.ndarray
    command: np.ndarray
    planar2: np.ndarray
    axial: np.ndarray
    tilt: np.ndarray
    wake: np.ndarray
    imu: np.ndarray
    motion: np.ndarray


def read(root, n, download=False):
    keys = [f"thrust[{i}]" for i in range(4)] + ["vbat", "accel_z"]
    record, raw = rates.read_log(root, n, download, keys)
    _, _, good, rotation, velocity = record
    if np.any((raw[:, :4] < 0) | (raw[:, :4] > 1)) or np.any(raw[:, 4] <= 0):
        raise ValueError(f"Invalid motor signal in {n:02}p")
    up = rotation[:, :, 2]
    specific = np.gradient(velocity, DT, axis=0) + [0.0, 0.0, 9.81]
    valid = good & (np.linalg.norm(specific, axis=1) < 65.0)
    motion = np.sum(specific * up, axis=1)
    tilt = np.rad2deg(np.arccos(np.clip(up[:, 2], -1, 1)))
    axial = np.sum(velocity * up, axis=1)
    planar2 = np.maximum(0, np.sum(velocity**2, axis=1) - axial**2)
    wake = 1 - 0.105 * smooth(1.25, 4.7, -axial) * (
        1 - smooth(1.2, 6, np.sqrt(planar2))
    )
    command = raw[:, :4] ** 0.80 * raw[:, 4:5] / 22.2
    imu = gaussian_filter1d(raw[:, 5], 5)
    return Log(n, record, valid, command, planar2, axial, tilt, wake, imu, motion)


def speed(binary, log, ms):
    # One flight per process. Native double precision, reset for each flight.
    buf = (
        np.float64(ms).tobytes() + log.command.astype(np.float64, copy=False).tobytes()
    )
    raw = subprocess.check_output([binary, "--lag"], input=buf)
    return np.frombuffer(raw, dtype=np.float64).reshape(log.command.shape)


def identify(binary, logs, ms):
    blocks, targets = [], []
    for log in logs:
        rpm = speed(binary, log, ms)
        z = log.axial
        features = np.column_stack(
            (
                log.wake * np.mean(rpm**2, axis=1),
                -log.wake * z * rpm.mean(axis=1),
                -z * abs(z),
                -log.wake * np.maximum(z, 0) ** 2,
                log.wake * np.minimum(400, log.planar2),
                -LINEAR * z,
            )
        )
        ii = np.flatnonzero(log.valid)[::10]
        weight = 1.0 if log.n < 13 else 0.25
        for sigma, ref in [(5, log.imu), (14, log.motion)]:
            x = gaussian_filter1d(features, sigma, axis=0)[ii]
            blocks.append(weight * x[:, :-1])
            targets.append(weight * (ref[ii] - x[:, -1]))
    return nnls(np.vstack(blocks), np.concatenate(targets))[0]


def approximate(binary, log, ms, coeff):
    # Selection only. The reported comparisons use the compiled implementation.
    k, kz, drag, loss, lift = coeff
    rpm = speed(binary, log, ms)
    z = log.axial[:, None]
    static = k * rpm**2
    base = np.maximum(0, static - loss * np.maximum(z, 0) ** 2)
    rotor = base + lift * np.minimum(400, log.planar2[:, None]) - kz * rpm * z
    force = np.clip(rotor, 0, static * 1.30).mean(axis=1)
    u = log.axial
    excess = (0.085 / MASS - drag) * np.maximum(0, abs(u) - 15) ** 2
    return log.wake * force - drag * u * abs(u) - LINEAR * u - np.sign(u) * excess


def errors(log, y):
    return np.stack(
        (
            gaussian_filter1d(y, 5, axis=0) - log.imu[:, None],
            gaussian_filter1d(y, 14, axis=0) - log.motion[:, None],
        ),
        axis=-1,
    )


def calibrate(binary, data):
    scores = []
    for ms in range(24, 47, 2):
        c = identify(binary, [data[n] for n in FIT], ms)
        dev = {}
        for n in DEV:
            log = data[n]
            dev[n] = errors(log, approximate(binary, log, ms, c)[:, None])[log.valid]
        loss = np.mean(
            [
                np.mean(np.concatenate([dev[3], dev[9]]) ** 2),
                np.mean((dev[15] / 4) ** 2),
            ]
        )
        scores.append({"ms": ms, "loss": float(loss), "coefficients": c.tolist()})
    return scores


def predict(binary, log, *, lift=False, phase5=False):
    inputs = io.StringIO()
    np.savetxt(
        inputs,
        np.column_stack((np.sqrt(log.planar2), log.axial, log.command)),
        fmt="%.16g",
    )
    raw = subprocess.check_output(
        [
            binary,
            "--replay-phase5" if phase5 else "--replay-lift" if lift else "--replay",
        ],
        input=inputs.getvalue().encode(),
    )
    result = np.loadtxt(io.BytesIO(raw))
    if (
        result.shape != (len(log.valid), 2 if lift or phase5 else 4)
        or not np.isfinite(result).all()
    ):
        raise ValueError(f"Bad replay of {log.n:02}p")
    return result


def recoveries(log):
    """First 20 percentage-point throttle increase in each sustained descent."""
    sticks, _, good, _, velocity = log.controls
    gas = 0.5 * (1 + sticks[:, 3])
    rising = gas[100:] - gas[:-100] >= 0.20
    rising &= np.lib.stride_tricks.sliding_window_view(good, 101).all(axis=1)
    descent = good & (velocity[:, 2] < -1.25)
    edges = np.diff(np.r_[0, descent.astype(int), 0])
    events = []
    for a, b in zip(np.flatnonzero(edges == 1), np.flatnonzero(edges == -1)):
        hit = np.flatnonzero(rising[a:b])
        if b - a >= 100 and len(hit):
            events.append(a + int(hit[0]))
    return events


VARIANTS = ("phase2", "motor_only", "forces_only", "phase3")
REFERENCES = ("imu", "motion")


def rmse(e):
    return {
        name: {v: float(x) for v, x in zip(VARIANTS, values)}
        for name, values in zip(REFERENCES, np.sqrt(np.mean(e**2, axis=0)).T)
    }


def evaluate(binary, log, split, frozen):
    y = predict(binary, log)
    np.testing.assert_allclose(
        y[:, -1], approximate(binary, log, frozen[0], frozen[1:]), rtol=0.0, atol=1e-10
    )
    residual = errors(log, y)
    events = recoveries(log)
    recovery = np.zeros_like(log.valid)
    for i in events:
        recovery[i : i + 200] = True
    speed2 = log.planar2 + log.axial**2
    masks = {
        "all": log.valid,
        "slow_lt5": speed2 < 25.0,
        "fast_ge12": speed2 >= 144.0,
        "tilt_gt45": log.tilt > 45.0,
        "inflow_gt5": log.axial > 5.0,
        "recovery": recovery,
    }
    subsets = {k: residual[m & log.valid] for k, m in masks.items()}
    row = {
        "flight": log.n,
        "split": split,
        "samples": len(subsets["all"]),
        "recoveries": len(events),
        "rmse": rmse(subsets["all"]),
    }
    return row, subsets


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("rates_binary", type=Path)
    parser.add_argument("data", type=Path)
    parser.add_argument(
        "--download", action="store_true", help="Fetch missing verified TII CSVs only"
    )
    args = parser.parse_args()
    binary, rb = args.binary.resolve(), args.rates_binary.resolve()
    data = {n: read(args.data, n, args.download) for n in FIT + DEV}
    grid = calibrate(binary, data)
    best = min(grid, key=lambda x: x["loss"])
    frozen = np.fromstring(
        subprocess.check_output([binary, "--coefficients"]).decode(), sep=" "
    )
    np.testing.assert_allclose(
        frozen, [best["ms"], *best["coefficients"]], rtol=0.0, atol=5.1e-7
    )
    profiles = rates.fit({n: data[n].controls for n in rates.FIT})
    rows = []
    by_condition = {}
    for group, numbers in [("fit", FIT), ("development", DEV), ("test", TEST)]:
        for n in numbers:
            log = data[n] if n in data else read(args.data, n, args.download)
            row, sets = evaluate(binary, log, group, frozen)
            if group == "test":
                for k, e in sets.items():
                    by_condition.setdefault(k, []).append(e)
                profile = 1 if n < 13 else 2
                row["rates"] = rates.replay(
                    rb, log.controls, profile, profiles[profile - 1], True
                )
            rows.append(row)
    test = [r for r in rows if r["split"] == "test"]
    mean = {
        k: {v: float(np.mean([r["rmse"][k][v] for r in test])) for v in VARIANTS}
        for k in REFERENCES
    }
    pooled = {}
    for k, arrays in by_condition.items():
        e = np.concatenate(arrays)
        pooled[k] = {
            "samples": len(e),
            "flights": sum(len(a) > 0 for a in arrays),
            "rmse": rmse(e),
        }
    angular = {
        k: float(np.mean([r["rates"][k]["rmse"] for r in test]))
        for k in ("phase2", "phase3")
    }
    report = {
        "source": "TII Racing v3.0.0 piloted, CC BY 4.0",
        "units": {"axial": "m/s²", "rates": "deg/s"},
        "parameters": [
            "tau_ms",
            "command_scale",
            "axial",
            "frame",
            "advance_loss",
            "translation",
        ],
        "frozen": frozen.tolist(),
        "grid": grid,
        "flights": rows,
        "test_mean_rmse": mean,
        "test_pooled": pooled,
        "test_mean_rates": angular,
        "pulses": rates.pulses(rb, True),
    }
    print(json.dumps(report, indent=2, ensure_ascii=False, allow_nan=False))


if __name__ == "__main__":
    main()
