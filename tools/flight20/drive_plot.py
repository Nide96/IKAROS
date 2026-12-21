"""Generate the phase 3 figure from flight 17p and two compiled bench tests."""

import argparse
import io
import subprocess
from pathlib import Path

import matplotlib
import numpy as np
from drive import DT, predict, read, recoveries
from scipy.ndimage import gaussian_filter1d

matplotlib.use("Agg")
from matplotlib import pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.ticker import FuncFormatter

BG, WHITE, MUTED = "#0c192a", "#f5f8ff", "#adc3dc"
BEFORE, AFTER = "#ffa784", "#55e6bd"


def pair(ax, x, y):
    for line, color, style in zip(y.T, (BEFORE, AFTER), ("--", "-")):
        ax.plot(x, line, lw=2.3, color=color, ls=style)
    ax.set_xlim(x[0], x[-1])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("data", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    binary = args.binary.resolve()
    log = read(args.data, 17)
    trigger = recoveries(log)[0]
    ii = trigger + np.arange(-250, 451)
    if not log.valid[ii].all():
        raise ValueError("Invalid 17p excerpt")
    sim = gaussian_filter1d(predict(binary, log), 5, axis=0)
    t = (ii - trigger) * DT * 1000
    fig = plt.figure(figsize=(13, 9), facecolor=BG)
    top = fig.add_axes((0.082, 0.515, 0.865, 0.24))
    step = fig.add_axes((0.082, 0.15, 0.38, 0.20))
    sweep = fig.add_axes((0.561, 0.15, 0.386, 0.20))
    for ax in (top, step, sweep):
        ax.set_facecolor(BG)
        ax.tick_params(colors=MUTED, length=0, labelsize=11, pad=7)
        ax.spines[:].set_visible(False)
        ax.grid(axis="y", color="#2c4056", linewidth=0.9)
        ax.set_axisbelow(True)

    def label(x, y, s, size=12, color=WHITE, weight="normal", align="left"):
        fig.text(x, y, s, fontsize=size, color=color, weight=weight, ha=align)

    label(0.052, 0.95, "IKAROS    /    VOL LIBRE ACRO", 11, AFTER, "bold")
    label(0.95, 0.95, "0.20    ·    PHASE 3", 11, MUTED, "bold", "right")
    label(0.052, 0.884, "Poussée et reprises de gaz", 27, WHITE, "bold")
    lines = [
        Line2D([0], [0], lw=2.4, color=c, linestyle=s)
        for c, s in [(WHITE, "-"), (BEFORE, "--"), (AFTER, "-")]
    ]
    fig.legend(
        lines,
        ["Accéléromètre TII", "Phase 2", "Phase 3"],
        ncol=3,
        loc="center right",
        bbox_to_anchor=(0.96, 0.897),
        fontsize=11.5,
        labelcolor=WHITE,
        frameon=False,
        handlelength=2.3,
        columnspacing=1.5,
    )
    label(
        0.052,
        0.818,
        "Première reprise du vol 17p après une descente",
        16,
        WHITE,
        "bold",
    )
    label(0.052, 0.787, "Accélération dans l’axe des hélices  ·  m/s²", 11, MUTED)
    label(0.947, 0.787, "Zone ombrée   /   400 ms évaluées", 11, MUTED, align="right")
    top.axvspan(0, 400, color="#83b6ff", alpha=0.12, lw=0)
    top.plot(t, log.imu[ii], lw=2.1, color=WHITE, alpha=0.94)
    pair(top, t, sim[ii][:, [0, 3]])
    top.set_xticks(np.arange(-400, 901, 200))
    top.set_yticks([0, 10, 20, 30, 40])
    top.set_xlabel(
        "Temps par rapport au début de la reprise (ms)",
        color=MUTED,
        fontsize=11,
        labelpad=8,
    )
    for x, title, sub, ax, flag in [
        (
            0.052,
            "Les quatre moteurs accélèrent",
            "Régime simulé  ·  milliers de tr/min",
            step,
            "--step",
        ),
        (
            0.537,
            "Le nez s’incline à 12 m/s",
            "Poussée totale à régime constant  ·  N",
            sweep,
            "--sweep",
        ),
    ]:
        label(x, 0.414, title, 15, WHITE, "bold")
        label(x, 0.383, sub, 11, MUTED)
        series = np.loadtxt(io.BytesIO(subprocess.check_output([binary, flag])))
        pair(ax, series[:, 0], series[:, 1:] / (1000 if ax is step else 1))
    step.set_xticks(np.arange(0, 201, 50))
    step.set_yticks(np.arange(10, 21, 2))
    step.set_xlabel(
        "Temps après la commande (ms)", color=MUTED, fontsize=11, labelpad=8
    )
    sweep.set_xticks(np.arange(0, 91, 15))
    sweep.xaxis.set_major_formatter(FuncFormatter(lambda n, _: f"{n:.0f}°"))
    sweep.set_yticks([4, 5, 6, 7, 8])
    sweep.set_xlabel("Inclinaison vers l’avant", color=MUTED, fontsize=11, labelpad=8)
    label(
        0.052,
        0.025,
        "TII Racing  ·  Race Against the Machine v3.0.0  ·  CC BY 4.0  ·  Vol 17p filtré et recentré",
        10,
        MUTED,
    )
    label(0.95, 0.025, "En bas   /   Deux essais simulés", 10, MUTED, align="right")
    fig.savefig(args.output, dpi=144)
    plt.close(fig)


if __name__ == "__main__":
    main()
