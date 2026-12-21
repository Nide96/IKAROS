"""Plot a TII Racing gyro trace and the synthetic roll test on CPU."""

import argparse
import io
import json
import subprocess
from pathlib import Path

import matplotlib
import numpy as np
from rates import predict, read

matplotlib.use("Agg")
from matplotlib import pyplot as plt
from matplotlib.lines import Line2D

BG, WHITE, MUTED = "#0c192a", "#f5f8ff", "#adc3dc"
BEFORE, AFTER = "#ffa784", "#55e6bd"


def trace(binary, option):
    raw = subprocess.check_output([binary, option])
    series = np.genfromtxt(io.BytesIO(raw), delimiter=",", names=True)
    time = 1000 * (series["t_s"] - 1.0)
    # Right yaw is negative on IKAROS's up axis.
    return time, -np.rad2deg(series["wy_rad_s"])


def chart(args):
    trial = json.loads(args.scores.read_text())
    _, ref, sim = predict(
        args.rates.resolve(), read(args.data, 17), 2, trial["profiles"][1]
    )
    # First retained second of flight 17p exceeding 600 deg/s after warm-up.
    row = np.flatnonzero(np.max(np.abs(ref[:, 60:, 0]), axis=1) > 600.0)[0]
    t = np.arange(61, 481) * 1000.0 / 480.0
    fig, (top, lower) = plt.subplots(2, 1, figsize=(12, 8), facecolor=BG)
    fig.subplots_adjust(left=0.085, right=0.96, top=0.779, bottom=0.142, hspace=0.79)
    for ax in (top, lower):
        ax.set_facecolor(BG)
        ax.tick_params(colors=MUTED, length=0, labelsize=11, pad=8)
        ax.spines[:].set_visible(False)
        ax.grid(axis="y", color="#2b4057", linewidth=0.9)
        ax.axhline(0, color="#536985", linewidth=1.0)
    fig.text(
        0.055,
        0.939,
        "IKAROS    /    0.20    ·    VOL LIBRE ACRO",
        color=AFTER,
        fontsize=12,
        weight="bold",
    )
    fig.text(
        0.055,
        0.877,
        "Réponse aux manches et tenue du cap",
        color=WHITE,
        fontsize=24,
        weight="bold",
    )
    handles = [
        Line2D([], [], color=c, lw=2.5, ls=ls, label=name)
        for c, ls, name in [
            (WHITE, "--", "Gyroscope TII"),
            (BEFORE, "-", "Phase 1"),
            (AFTER, "-", "Phase 2"),
        ]
    ]
    fig.legend(
        handles=handles,
        ncol=3,
        loc="upper right",
        bbox_to_anchor=(0.972, 0.98),
        frameon=False,
        labelcolor=WHITE,
        fontsize=11,
        columnspacing=1.5,
    )
    top.set_title(
        "Roulis sur le circuit TII  ·  vol 17p",
        color=WHITE,
        fontsize=15,
        weight="bold",
        loc="left",
        pad=15,
    )
    top.set_title(
        "Vitesse de rotation  ·  °/s", color=MUTED, fontsize=11, loc="right", pad=15
    )
    for k, color in enumerate((BEFORE, AFTER)):
        top.plot(t, sim[row, 60:, k, 0], color=color, lw=2.6)
    top.plot(t, ref[row, 60:, 0], color=WHITE, lw=1.9, ls=(0, (4, 2)))
    top.set_xlim(125, 1000)
    top.set_xticks(np.arange(125, 1001, 125))
    top.set_ylim(-100, 815)
    top.set_yticks([0, 200, 400, 600, 800])
    top.set_xlabel(
        "Temps dans la séquence de vol (ms)", color=MUTED, labelpad=9, fontsize=11
    )
    lower.set_title(
        "Lacet involontaire pendant un tonneau à droite",
        color=WHITE,
        fontsize=15,
        weight="bold",
        loc="left",
        pad=15,
    )
    lower.set_title(
        "Essai simulé  ·  °/s", color=MUTED, fontsize=11, loc="right", pad=15
    )
    lower.axvspan(0, 500, facecolor="#162b40")
    for x, label in [(0, "Roulis à 720°/s"), (500, "Manche relâché")]:
        lower.axvline(x, color=MUTED, lw=1, ls="--", alpha=0.7)
        lower.text(x + 10, 20, label, fontsize=11, color=MUTED)
    for option, color in [("--trace-phase1", BEFORE), ("--trace-phase2", AFTER)]:
        tt, y = trace(args.bench.resolve(), option)
        lower.plot(tt, y, color=color, lw=2.4)
        peak = np.argmax(abs(y[(tt >= 0) & (tt <= 500)])) + np.flatnonzero(tt >= 0)[0]
        lower.scatter(tt[peak], y[peak], s=26, color=color)
        lower.text(
            tt[peak] + 15,
            y[peak] - 1.5,
            f"{y[peak]:.1f}°/s".replace(".", ",").replace("-", "−"),
            color=color,
            fontsize=12,
            weight="bold",
        )
    lower.set_xlim(-45, 820)
    lower.set_xticks(np.arange(0, 801, 100))
    lower.set_ylim(-25, 25)
    lower.set_yticks([-20, -10, 0, 10, 20])
    lower.set_xlabel(
        "Temps depuis le début de la commande (ms)",
        color=MUTED,
        labelpad=9,
        fontsize=11,
    )
    fig.text(
        0.055,
        0.035,
        "TII Racing  ·  Race Against the Machine v3.0.0  ·  CC BY 4.0      /      Simulation IKAROS à 480 Hz",
        color=MUTED,
        fontsize=11,
    )
    fig.savefig(args.output, dpi=144)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("rates", "bench", "data", "scores", "output"):
        parser.add_argument(key, type=Path)
    chart(parser.parse_args())
