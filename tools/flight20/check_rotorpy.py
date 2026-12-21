"""Numerical cross-check of the planar rotor model against RotorPy's body wrench."""

import argparse
from pathlib import Path

import numpy as np
from rotorpy.vehicles.hummingbird_params import quad_params
from rotorpy.vehicles.multirotor import Multirotor
from validate import MASS, loads


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    binary = parser.parse_args().binary
    # In RotorPy the axes are forward, left, up. Keep IKAROS's mixer order.
    arm = 0.084
    positions = np.array([[1, 1, 0], [1, -1, 0], [-1, -1, 0], [-1, 1, 0]]) * arm
    parameters = dict(
        quad_params,
        mass=MASS,
        rotor_pos={str(i): p for i, p in enumerate(positions)},
        c_Dx=0.004041 * MASS,
        c_Dy=0.005771 * MASS,
        c_Dz=0.0,
        k_h=0.0,
        k_z=0.0,
        k_flap=0.0,
    )
    sim = Multirotor(parameters)
    # RotorPy defaults to one horizontal rotor coefficient. Set both
    # diagonal entries separately for this anisotropic comparison.
    hover = 24800 * (2 * np.pi / 60) * np.sqrt(MASS * 9.80665 / (4 * 10.6))
    sim.rotor_drag_matrix = np.diag([0.145104, 0.283906, 0.0]) * MASS / (4 * hover)
    rng = np.random.default_rng(20261221)
    air = rng.uniform(-11.0, 11.0, (512, 3))  # norm < 20 m/s
    rates = rng.uniform(-16.0, 16.0, air.shape)
    ratios = rng.uniform(0.0, 2.4, (len(air), 4))
    # IKAROS reports right, up, back. Use its compiled C++ implementation.
    rows = np.column_stack((air, rates, ratios))
    actual = loads(binary, rows)[:, 2:]
    expected = []

    def flu(v):
        return np.array([-v[2], -v[0], v[1]])

    for v, w, r in zip(air, rates, ratios):
        args = (flu(w), hover * r, flu(v))
        sim.aero = True
        force, moment = sim.compute_body_wrench(*args)
        sim.aero = False
        static, torque = sim.compute_body_wrench(*args)
        # Subtract static thrust/reaction. Linear body drag belongs to IKAROS.
        planar = (force - static) - 0.042 * flu(v)
        expected.append([-planar[1], -planar[0], (moment - torque)[2]])
    diff = np.abs(actual - np.array(expected))
    print(
        f"RotorPy  {len(rows)} states, max |dF| {diff[:, :2].max():.3e} N, max |dMy| {diff[:, 2].max():.3e} Nm"
    )
    np.testing.assert_allclose(actual, expected, rtol=0.0, atol=1.0e-10)


if __name__ == "__main__":
    main()
