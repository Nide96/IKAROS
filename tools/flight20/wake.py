"""Phase 5 • axial descent and yaw during rolls. CPU only.
TII Racing v3 piloted data, CC BY 4.0. No video or raw log distribution.
https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0
"""

import argparse
import json
import subprocess
from pathlib import Path

import drive
import lift
import numpy as np
import rates
from scipy.signal import lfilter


def parameters(binary, name):
    return np.fromstring(subprocess.check_output([binary, name]).decode(), sep=" ")


class Estimate:
    """Independent mean force, with a separate causal filter in each flight."""

    def __init__(self, binary, root, n, coeff, slope):
        self.log = drive.read(root, n)
        pred = lift.Prediction(binary, self.log, coeff)
        self.old = pred.force(*slope)
        self.frame = pred.resist
        self.load = (self.old - self.frame) / self.log.wake
        self.target = (1 - self.log.wake) / 0.105
        self.fast = self.log.valid & (self.log.controls[4][:, 2] < -3.0)

    def predicted(self, ms, loss):
        k = np.exp(-2.0 / ms)
        state = lfilter([1 - k], [1, -k], self.target)
        return self.frame + self.load * (1 - loss * state)


def calibration(data):
    """Fit one bounded loss on fast descents. Keep the shortest lag
    reducing both reference errors on the development flights.
    """

    def fast_errors(group, ms=None, loss=0):
        chunks = []
        for n in group:
            case = data[n]
            if case.fast.any():
                y = case.old if ms is None else case.predicted(ms, loss)
                chunks.append(drive.errors(case.log, y[:, None])[case.fast, 0])
        return np.concatenate(chunks)

    def score(y):
        return np.sqrt(np.mean(y**2, axis=0))

    ref = score(fast_errors(drive.DEV))
    candidates = []
    a = fast_errors(drive.FIT, 20)
    for ms in (20, 40, 60, 80, 120):
        # The force model is affine in the mean loss at fixed lag.
        b = fast_errors(drive.FIT, ms, 1.0) - a
        fitted = float(-np.sum(a * b) / np.sum(b * b))
        loss = round(float(np.clip(fitted, 0, 0.15)), 6)
        dev = score(fast_errors(drive.DEV, ms, loss))
        candidates.append(
            {
                "ms": ms,
                "unconstrained": fitted,
                "loss": loss,
                "fit": score(a + b * loss).tolist(),
                "development": dev.tolist(),
                "eligible": bool(np.all(dev < ref)),
            }
        )
    selected = next(c for c in candidates if c["eligible"])
    return {
        "reference": ref.tolist(),
        "grid": candidates,
        "selected": [selected["ms"], selected["loss"]],
    }


def paired(errors):
    """Columns are phase 4 and 5, in that order."""
    return dict(
        zip(
            ("phase4", "phase5"),
            np.sqrt(np.mean(errors**2, axis=0)).tolist(),
            strict=True,
        )
    )


def pool(groups):
    return {
        k: {
            "samples": sum(map(len, parts)),
            "flights": sum(bool(len(x)) for x in parts),
            "rmse": paired(np.concatenate(parts)),
        }
        for k, parts in groups.items()
        if any(map(len, parts))
    }


def angular(binary, log, profiles):
    idx = 1 if log.n < 13 else 2
    commands, gyro, simulation = rates.predict(
        binary, log.controls, idx, profiles[idx - 1], phase5=True
    )
    # Use the measured body rate and radio, never a simulated outcome, to
    # select segments. A short burst need not be a complete barrel roll.
    residual = simulation[:, 60:] - gyro[:, 60:, None, :]
    stick = np.abs(commands[:, 60:, 2])
    fast = np.abs(gyro[:, 60:, 0]) >= 300
    masks = {"roll_low_yaw": fast & (stick <= 0.05), "intentional_yaw": stick > 0.25}
    return len(commands), {
        "rates": residual.reshape(-1, 2, 3),
        **{k: residual[m][:, :, 2] for k, m in masks.items()},
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("rates_binary", type=Path)
    parser.add_argument("data", type=Path)
    args = parser.parse_args()
    binary, rb = args.binary.resolve(), args.rates_binary.resolve()
    coeff = parameters(binary, "--coefficients")
    slope = parameters(binary, "--lift")

    def read(n):
        return Estimate(binary, args.data, n, coeff, slope)

    data = {n: read(n) for n in drive.FIT + drive.DEV}
    fit = calibration(data)
    compiled = parameters(binary, "--wake")
    np.testing.assert_array_equal(compiled, fit["selected"])
    profiles = rates.fit({n: data[n].log.controls for n in rates.FIT})
    comparisons = {}
    flights = []
    for group, numbers in (
        ("fit", drive.FIT),
        ("development", drive.DEV),
        ("test", drive.TEST),
    ):
        axial, angular_rates = {}, {}
        windows = events = 0
        for n in numbers:
            a = data[n] if n in data else read(n)
            log = a.log
            y = drive.predict(binary, log, phase5=True)
            np.testing.assert_allclose(
                y,
                np.column_stack([a.old, a.predicted(*compiled)]),
                atol=1.0e-10,
                rtol=0.0,
            )
            err = drive.errors(log, y)
            recovery = np.zeros_like(log.valid)
            for i in drive.recoveries(log):
                recovery[i : i + 200] = True
                events += 1
            cases = {
                "all": log.valid,
                "fast_descent": a.fast,
                "fast_descent_tilt_le15": a.fast & (log.tilt <= 15),
                "fast_in_wake": a.fast & (log.wake < 0.99),
                "axial_flow": (log.axial < -3) & (log.planar2 < 36),
                "recovery": recovery,
            }
            for key, mask in cases.items():
                axial.setdefault(key, []).append(err[mask & log.valid])
            size, rotation = angular(rb, log, profiles)
            windows += size
            for key, values in rotation.items():
                angular_rates.setdefault(key, []).append(values)
            # Only a handful of flights contribute fast descents and rolls.
            # Expose their individual errors so a pooled gain can be audited.
            rolls = rotation["roll_low_yaw"]
            flights.append(
                {
                    "n": n,
                    "split": group,
                    "valid": int(log.valid.sum()),
                    "fast": int(a.fast.sum()),
                    "fast_descent": paired(err[a.fast]) if a.fast.any() else None,
                    "axial": paired(err[log.valid]),
                    "windows": size,
                    "rates": paired(rotation["rates"]),
                    "rates_total": paired(
                        rotation["rates"].transpose(0, 2, 1).reshape(-1, 2)
                    ),
                    "roll_samples": len(rolls),
                    "roll_low_yaw": paired(rolls) if len(rolls) else None,
                }
            )
        comparisons[group] = {
            "axial": pool(axial),
            "fast_descent_tilt_le15": sum(map(len, axial["fast_descent_tilt_le15"])),
            "recoveries": events,
            "windows": windows,
            "angular": pool(angular_rates),
            "mean_flight": {
                k: {
                    phase: np.mean(
                        [r[k][phase] for r in flights if r["split"] == group], axis=0
                    ).tolist()
                    for phase in ("phase4", "phase5")
                }
                for k in ("axial", "rates_total")
            },
        }
    print(
        json.dumps(
            {
                "source": "TII Racing v3.0.0 piloted, CC BY 4.0",
                "units": {
                    "axial": ["IMU m/s²", "motion m/s²"],
                    "rates": ["roll °/s", "pitch °/s", "yaw °/s"],
                },
                "calibration": fit,
                "splits": comparisons,
                "pulses": rates.pulses(rb, phase5=True),
                "flights": flights,
            },
            ensure_ascii=False,
            indent=2,
            allow_nan=False,
        )
    )


if __name__ == "__main__":
    main()
