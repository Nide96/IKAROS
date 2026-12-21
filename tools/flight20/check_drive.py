"""Cross-check only the shared terms against separate RotorPy and libfpv checkouts."""

import argparse
import hashlib
import io
import subprocess
import tempfile
from pathlib import Path

import numpy as np
from rotorpy.vehicles.hummingbird_params import quad_params
from rotorpy.vehicles.multirotor import Multirotor
from validate import MASS

PATCH_SHA = "e1de92f5f1b0f06d9d6c17fd18fb1a7ae4875dfb5c2eae405c32128ac39bd8a1"
RPM = 24800
MAX_N = 10.6
RAD = 2 * np.pi / 60


def run(cmd, data):
    text = io.StringIO()
    np.savetxt(text, data, fmt="%.16g")
    output = subprocess.check_output(cmd, input=text.getvalue().encode())
    return np.loadtxt(io.BytesIO(output))


def reference(repo, values):
    # Compile only the pinned upstream function into a disposable SEPARATE
    # executable. No patch source is vendored or linked into IKAROS.
    source = repo / "patches/simitl/0011-rotor-drag-advance-ratio-thrust.patch"
    raw = source.read_bytes()
    if hashlib.sha256(raw).hexdigest() != PATCH_SHA:
        raise ValueError("Expected libfpv patch 0011 at bc37690")
    lines = raw.decode().splitlines()
    start = next(
        i
        for i, s in enumerate(lines)
        if s.startswith("+  constexpr float ZERO_THRUST_PITCH_RATIO")
    )
    end = lines.index("+  }", start)
    function = "\n".join(line[1:] for line in lines[start : end + 1])
    wrapper = (
        """
#include <algorithm>
#include <iostream>
#include <iomanip>
"""
        + function
        + """
int main() {
    float pitch,rpm,z;
    std::cout << std::setprecision(10);
    while (std::cin >> pitch >> rpm >> z)
        std::cout << inflowThrustFactor(pitch, rpm, z) << std::endl;
}
"""
    )
    with tempfile.TemporaryDirectory() as directory:
        exe = Path(directory) / "inflow"
        subprocess.run(
            ["c++", "-O2", "-std=c++20", "-x", "c++", "-", "-o", exe],
            input=wrapper.encode(),
            check=True,
        )
        return run([exe], values)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("libfpv", type=Path)
    args = parser.parse_args()
    binary = args.binary.resolve()
    coeff = subprocess.check_output([binary, "--coefficients"]).decode()
    ms, k, kz, _, loss, kh = np.fromstring(coeff, sep=" ")
    arm = 0.084
    positions = np.array([[1, 1, 0], [1, -1, 0], [-1, -1, 0], [-1, 1, 0]]) * arm
    parameters = dict(
        quad_params,
        mass=MASS,
        rotor_pos={str(i): p for i, p in enumerate(positions)},
        k_eta=MAX_N / (RPM * RAD) ** 2,
        k_d=0.0,
        k_flap=0.0,
        c_Dx=0.0,
        c_Dy=0.0,
        c_Dz=0.0,
        k_z=MASS / 4 * kz * np.sqrt(MAX_N / (MASS / 4 * k)) / (RPM * RAD),
        k_h=MASS / 4 * kh,
        tau_m=ms * 0.001,
    )
    sim = Multirotor(parameters)
    sim.aero = True
    rng = np.random.default_rng(20261221)
    # Forward/left/up, low enough to stay below the IKAROS in-plane limit.
    air = rng.uniform(-11.0, 11.0, (512, 3))
    air[:, 2] = rng.uniform(-20.0, 60.0, len(air))
    rates = rng.uniform(-16.0, 16.0, air.shape)
    rpm = rng.uniform(0.0, RPM, (len(air), 4))
    goal = rng.uniform(0.0, RPM, rpm.shape)
    # Equal collective steps isolate the time constant from PID corrections.
    rpm[:128] = rpm[:128, :1]
    goal[:128] = goal[:128, :1]
    rpm[0] = 0.0
    goal[1] = 0.0

    def ik(x):
        return x[:, [1, 2, 0]] * [-1.0, 1.0, -1.0]

    result = run([binary, "--probes"], np.column_stack((ik(air), ik(rates), rpm, goal)))
    if result.shape != (len(air), 9):
        raise ValueError("Incomplete C++ probes")
    force, next_rpm = [], []
    tau = parameters["tau_m"]
    for i, (v, w, r, g) in enumerate(zip(air, rates, rpm, goal)):
        force.append(sim.compute_body_wrench(w, r * RAD, v)[0][2])
        if i < 128:
            state = np.zeros(20)
            state[9] = 1.0
            state[16:] = r * RAD
            derivative = sim._s_dot_fn(0.0, state, g * RAD)[16:]
            next_rpm.append(
                r + derivative / RAD * tau * (-np.expm1(-1.0 / (480.0 * tau)))
            )
    np.testing.assert_allclose(result[:128, :8:2], next_rpm, atol=1e-9, rtol=0.0)
    np.testing.assert_allclose(result[:, 8], force, atol=1e-10, rtol=0.0)
    print(
        f"RotorPy  128 collective steps, max error {np.max(abs(result[:128, :8:2] - next_rpm)):.3e} RPM"
    )
    print(
        f"RotorPy  512 axial loads, max error {np.max(abs(result[:, 8] - force)):.3e} N"
    )
    # Equivalent pitch is derived from the calibrated loss, not a measured TII pitch.
    pitch = 60.0 / (0.90 * RPM) * np.sqrt(4 * MAX_N / (MASS * loss))
    z = air[:, None, 2] + np.cross(rates[:, None, :], positions)[:, :, 2]
    cases = np.column_stack((np.full(rpm.size, pitch), rpm.ravel(), z.ravel()))
    ref = reference(args.libfpv, cases).reshape(rpm.shape) * MAX_N * (rpm / RPM) ** 2
    measured = result[:, 1:8:2]
    np.testing.assert_allclose(measured, ref, rtol=0.0, atol=6e-6)
    print(
        f"libfpv  {len(cases)} advance losses, max error {np.max(abs(measured - ref)):.3e} N"
    )


if __name__ == "__main__":
    main()
