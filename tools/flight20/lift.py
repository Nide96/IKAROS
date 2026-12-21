"""Phase 4 calibration and held-out comparisons on TII Racing v3 piloted data.

Data CC BY 4.0, https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0
No trajectory feedback. Only the translational increment is changed.
"""

import argparse
import json
import subprocess
from pathlib import Path

import drive
import numpy as np
import rates
from scipy.optimize import minimize_scalar
from validate import LINEAR, MASS


class Prediction:
    """Independent vectorized implementation. Cache the unchanged phase 3 terms."""

    def __init__(self, binary, log, coeff):
        self.log = log
        ms, k, kz, drag, loss, lift = coeff
        rpm = drive.speed(binary, log, ms)
        z = log.axial[:, None]
        self.static = k * rpm**2
        self.base = np.maximum(0.0, self.static - loss * np.maximum(z, 0) ** 2)
        self.base -= kz * rpm * z
        h2 = np.minimum(log.planar2[:, None], 400.0)
        self.old = lift * h2
        self.factor = h2 * np.minimum(2.0, np.sqrt(self.static / 9.80665))
        v = log.axial
        excess = (0.085 / MASS - drag) * np.maximum(0, abs(v) - 15) ** 2
        self.resist = -drag * v * abs(v) - LINEAR * v - np.sign(v) * excess

    def force(self, slope=0, cap=0):
        lift = self.old
        if cap:
            raw = slope * self.factor
            limit = cap * self.static
            divisor = np.sqrt(raw**2 + limit**2)
            lift = np.divide(
                raw * limit, divisor, out=np.zeros_like(raw), where=divisor > 0
            )
        rotors = np.clip(self.base + lift, 0, self.static * 1.30)
        return self.resist + self.log.wake * rotors.mean(axis=1)

    def errors(self, *settings):
        y = self.force(*settings)
        return drive.errors(self.log, y[:, None])[:, 0][self.log.valid]


def calibrate(data):
    def fit(slope, cap):
        return sum(
            np.sum(data[n].errors(slope, cap) ** 2) / (16 if n >= 13 else 1)
            for n in drive.FIT
        )

    def evaluate(*settings):
        dev = {n: data[n].errors(*settings) for n in drive.DEV}
        loss = np.mean(
            [
                np.mean(np.concatenate([dev[3], dev[9]]) ** 2),
                np.mean((dev[15] / 4) ** 2),
            ]
        )
        fast = []
        for n in drive.DEV:
            log = data[n].log
            fast.append(dev[n][log.planar2[log.valid] >= 144.0])
        return np.array([loss, *np.sqrt(np.mean(np.concatenate(fast) ** 2, axis=0))])

    # The low-tilt 18 m/s case has no direct TII coverage. Use the smallest
    # cap on this grid that still matches both fast references and the
    # original balanced score, instead of minimizing simulated altitude.
    before = evaluate()
    grid = []
    for cap in (0.10, 0.15, 0.20, 0.25, 0.30):
        result = minimize_scalar(
            fit,
            args=(cap,),
            bounds=(0, 0.06),
            method="bounded",
            options={"xatol": 1.0e-9},
        )
        if not result.success:
            raise ValueError("Lift fit failed")
        slope = round(float(result.x), 6)
        score = evaluate(slope, cap)
        grid.append(
            {
                "cap": cap,
                "slope": slope,
                "scores": score.tolist(),
                "eligible": bool(np.all(score <= before)),
            }
        )
    best = next(row for row in grid if row["eligible"])
    return {
        "metrics": ["balanced_mse", "planar_ge12_imu_rmse", "planar_ge12_motion_rmse"],
        "phase3": before.tolist(),
        "candidates": grid,
        "selected": [best["slope"], best["cap"]],
    }


def rmse(e):
    return {
        name: {"phase3": float(pair[0]), "phase4": float(pair[1])}
        for name, pair in zip(
            drive.REFERENCES, np.sqrt(np.mean(e**2, axis=0)).T, strict=True
        )
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("rates_binary", type=Path)
    parser.add_argument("data", type=Path)
    args = parser.parse_args()
    binary, rb = args.binary.resolve(), args.rates_binary.resolve()
    coeff = np.fromstring(
        subprocess.check_output([binary, "--coefficients"]).decode(), sep=" "
    )

    def read(n):
        return Prediction(binary, drive.read(args.data, n), coeff)

    data = {n: read(n) for n in drive.FIT + drive.DEV}
    models = calibrate(data)
    compiled = np.fromstring(
        subprocess.check_output([binary, "--lift"]).decode(), sep=" "
    )
    np.testing.assert_array_equal(compiled, models["selected"])
    profiles = rates.fit({n: data[n].log.controls for n in rates.FIT})
    rows, pooled = [], {}
    coverage = {"valid": 0, "planar16to20": 0, "planar16to20_tilt_le15": 0}
    for group, numbers in [
        ("fit", drive.FIT),
        ("development", drive.DEV),
        ("test", drive.TEST),
    ]:
        for n in numbers:
            pred = data[n] if n in data else read(n)
            log = pred.log
            fast = log.valid & (log.planar2 >= 256.0) & (log.planar2 <= 400.0)
            coverage["valid"] += int(log.valid.sum())
            coverage["planar16to20"] += int(fast.sum())
            coverage["planar16to20_tilt_le15"] += int((fast & (log.tilt <= 15)).sum())
            y = drive.predict(binary, log, lift=True)
            np.testing.assert_allclose(
                y,
                np.column_stack((pred.force(), pred.force(*compiled))),
                atol=1e-10,
                rtol=0.0,
            )
            e = drive.errors(log, y)
            row = {
                "flight": n,
                "split": group,
                "samples": int(log.valid.sum()),
                "rmse": rmse(e[log.valid]),
            }
            if group == "test":
                profile = 1 if n < 13 else 2
                row["rates"] = rates.replay(
                    rb, log.controls, profile, profiles[profile - 1], lift=True
                )
                recovery = np.zeros_like(log.valid)
                for i in drive.recoveries(log):
                    recovery[i : i + 200] = True
                speed2 = log.planar2 + log.axial**2
                for name, mask in {
                    "all": log.valid,
                    "speed_lt5": speed2 < 25,
                    "speed_ge12": speed2 >= 144,
                    "planar_ge12": log.planar2 >= 144,
                    "planar16to20": fast,
                    "tilt_le15": log.tilt <= 15,
                    "recovery": recovery,
                }.items():
                    pooled.setdefault(name, []).append(e[mask & log.valid])
            rows.append(row)
    test = [r for r in rows if r["split"] == "test"]
    mean = {
        ref: {
            p: float(np.mean([r["rmse"][ref][p] for r in test]))
            for p in ("phase3", "phase4")
        }
        for ref in drive.REFERENCES
    }
    angular = {
        p: float(np.mean([r["rates"][p]["rmse"] for r in test]))
        for p in ("phase3", "phase4")
    }
    subsets = {
        name: {
            "samples": sum(map(len, arrays)),
            "flights": sum(bool(len(a)) for a in arrays),
            "rmse": rmse(np.concatenate(arrays)),
        }
        for name, arrays in pooled.items()
    }
    report = {
        "source": "TII Racing v3.0.0 piloted, CC BY 4.0",
        "coverage": coverage,
        "units": {"axial": "m/s²", "rates": "deg/s"},
        "calibration": models,
        "test_mean_rmse": mean,
        "test_pooled": subsets,
        "test_mean_rates": angular,
        "pulses": rates.pulses(rb, lift=True),
        "flights": rows,
    }
    print(json.dumps(report, indent=2, ensure_ascii=False, allow_nan=False))


if __name__ == "__main__":
    main()
