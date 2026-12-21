"""Relecture CPU des demandes Acro vérifiées. Export par carte, phase et figure."""

import argparse
import csv
import re
from pathlib import Path
from statistics import median

if __package__:
    from . import codex_780m as bridge
    from . import mesurer_780m as bench
    from . import mesurer_acro as acro
else:
    import codex_780m as bridge
    import mesurer_780m as bench
    import mesurer_acro as acro


def stats(rows):
    times = sorted(float(r["ms"]) for r in rows)
    # The last interval of each segment includes an explicit GPU idle wait.
    # Keep it in every headline result and report the other samples separately.
    interior = [
        float(r["ms"]) for r in rows if int(r["tick"]) < 8 * acro.MOVES[r["move"]]
    ]
    n = len(rows)
    worst = times[-max(1, n // 100) :]
    return {
        "frames": n,
        "fps": round(1000 * n / sum(times), 3),
        "low_1pct_fps": round(1000 * len(worst) / sum(worst), 3),
        "p99_ms": round(times[int(0.99 * (n - 1))], 4),
        "max_ms": round(times[-1], 4),
        "below_48": sum(t > 1000 / 48 for t in times),
        "over_40_ms": sum(t > 40 for t in times),
        "nonfinal_frames": len(interior),
        "nonfinal_below_48": sum(t > 1000 / 48 for t in interior),
        "nonfinal_max_ms": round(max(interior), 4),
        "physics_median_us": round(
            1000 * median(float(r["physics_ms"]) for r in rows), 3
        ),
        "min_scale_pct": min(int(r["scale_pct"]) for r in rows),
        "min_reflection_pct": min(int(r["reflection_pct"]) for r in rows),
    }


def export(keys, folder):
    summary = []
    traces = {}
    controls = []
    protocol = None
    for key in keys:
        job = bridge.load(key)
        if not job or job["etat"] != "terminee" or not job.get("acro"):
            raise ValueError(f"Essai Acro non terminé • {key}")
        settings = (
            acro.order(job),
            job.get("offscreen", False),
            job["sources"],
            job["sdl_sources"],
            job["acro_sources"],
        )
        if protocol is not None and protocol != settings:
            raise ValueError("Versions, sources ou modes de présentation différents")
        protocol = settings
        report = bench.verified_summary(job)
        profile = "medium" if job.get("medium") else "standard"
        if job.get("offscreen"):
            profile += "-offscreen"
        for stem in re.findall(
            r"^(acro(?:texture)?-[a-z]+-\d+) • ", report, re.MULTILINE
        ):
            with (bench.ROOT / "runs" / (stem + ".csv")).open() as source:
                series = list(csv.DictReader(source))
            world = stem.split("-")[1]
            if (
                world == "paris"
                and job.get("medium")
                and acro.order(job) != acro.LEGACY
            ):
                controls.extend(
                    {"report": stem, **r} for r in series if int(r["pass"]) > 4
                )
            for phase in map(str, acro.order(job)[:2]):
                flight = [
                    r for r in series if r["phase"] == phase and int(r["pass"]) <= 4
                ]
                for move in ("all", *acro.moves(acro.order(job))):
                    rows = (
                        flight
                        if move == "all"
                        else [r for r in flight if r["move"] == move]
                    )
                    summary.append(
                        {
                            "profile": profile,
                            "map": world,
                            "phase": phase,
                            "move": move,
                            **stats(rows),
                            "report": stem,
                        }
                    )
                    if world == "alpine" and move != "all":
                        traces.setdefault((phase, move), rows[: acro.MOVES[move]])
    folder.mkdir(exist_ok=True, parents=True)
    with (folder / "vols.csv").open("w", newline="") as output:
        writer = csv.DictWriter(
            output, fieldnames=summary[0].keys(), lineterminator="\n"
        )
        writer.writeheader()
        writer.writerows(summary)
    if controls:
        with (folder / "flips.csv").open("w", newline="") as output:
            writer = csv.DictWriter(
                output, fieldnames=controls[0].keys(), lineterminator="\n"
            )
            writer.writeheader()
            writer.writerows(controls)
    if ("5", "sink") in traces:
        with (folder / "figures.csv").open("w", newline="") as output:
            keys = [
                "phase",
                "move",
                "tick",
                "y",
                "vy",
                "newton",
                "rpm",
                "wake",
                "yaw_dps",
                "yaw_peak",
                "roll_dps",
                "rate_peak",
                "vmin",
                "vmax",
            ]
            writer = csv.DictWriter(
                output, fieldnames=keys, extrasaction="ignore", lineterminator="\n"
            )
            writer.writeheader()
            for phase in ("4", "5"):
                for move in ("sink", "recovery", "roll", "roll_left"):
                    writer.writerows(traces[phase, move])
    return traces, controls


def plot(traces, dest, offscreen=False):
    import matplotlib

    matplotlib.use("Agg")
    from matplotlib import pyplot as plt
    from matplotlib.ticker import FuncFormatter

    bg, white, muted = "#0c192a", "#f5f8ff", "#adc3dc"
    fig, axes = plt.subplots(1, 2, figsize=(13, 6), facecolor=bg)
    fig.subplots_adjust(left=0.07, right=0.95, top=0.67, bottom=0.22, wspace=0.25)

    def label(x, y, s, size=12, color=white, weight="normal"):
        fig.text(x, y, s, fontsize=size, color=color, weight=weight)

    label(
        0.045,
        0.923,
        "IKAROS    /    VOL LIBRE ACRO     ·     0.20",
        12,
        "#55e6bd",
        "bold",
    )
    label(0.045, 0.825, "Au lac, à commandes identiques", 24, white, "bold")
    for ax, move, start, title in zip(
        axes,
        ("fast", "recovery"),
        (4.5, 31.0),
        ("Slalom rapide à gaz centrés", "Chute et reprise des gaz"),
    ):
        ax.set_facecolor(bg)
        ax.tick_params(colors=muted, length=0, labelsize=11, pad=7)
        ax.spines[:].set_visible(False)
        ax.grid(axis="y", color="#2c4056", linewidth=0.9)
        ax.set_axisbelow(True)
        ax.set_title(title, loc="left", color=white, weight="bold", fontsize=15, pad=16)
        phases = sorted({p for p, _ in traces})
        if len(phases) != 2:
            raise ValueError("Choisir deux phases d'un même protocole")
        for phase, color, style in [
            (phases[0], "#ffa784", "--"),
            (phases[1], "#55e6bd", "-"),
        ]:
            rows = traces[phase, move]
            x = [0.0] + [int(r["tick"]) / 480 for r in rows]
            y = [start] + [float(r["y"]) for r in rows]
            ax.plot(x, y, lw=2.7, color=color, ls=style, label=f"Phase {phase}")
            ax.plot(3, y[-1], "o", ms=5, color=color)
            i = -1 if move == "fast" else y.index(min(y))
            offset = (
                (6, 4) if move == "fast" else (0, 24 if phase == phases[0] else -20)
            )
            ax.annotate(
                f"{y[i]:.2f} m".replace(".", ","),
                (x[i], y[i]),
                xytext=offset,
                textcoords="offset points",
                ha="left" if move == "fast" else "center",
                color=color,
                fontsize=11,
                fontweight="bold",
            )
        ax.set_ylim((3, 15) if move == "fast" else (20, 37))
        ax.set_xlim(0, 3.55 if move == "fast" else 3.03)
        ax.set_xticks([0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0])
        ax.xaxis.set_major_formatter(
            FuncFormatter(lambda n, _: f"{n:g}".replace(".", ","))
        )
        ax.yaxis.set_major_formatter(
            FuncFormatter(lambda n, _: f"{n:g} m".replace(".", ","))
        )
        ax.set_xlabel("Temps simulé (s)", color=muted, fontsize=11, labelpad=9)
    axes[1].axvspan(0.9, 1.5, color="#83b6ff", alpha=0.12, lw=0)
    axes[1].text(1.2, 35.6, "Reprise", color=muted, ha="center", va="top", fontsize=10)
    axes[0].legend(
        loc="upper left",
        bbox_to_anchor=(1.34, 1.55),
        frameon=False,
        ncol=2,
        labelcolor=white,
        fontsize=12,
    )
    label(
        0.045,
        0.046,
        "Val d’Or    ·    Physique à 480 Hz    ·    Vulkan sur Radeon 780M    ·    1 920 × 1 200"
        + ("    ·    Hors écran" if offscreen else ""),
        11,
        muted,
    )
    fig.savefig(dest, dpi=130)
    plt.close(fig)


def plot_flip(rows, dest, offscreen):
    """Show every tick around the two horizon crossings, including outliers."""
    import matplotlib

    matplotlib.use("Agg")
    from matplotlib import pyplot as plt
    from matplotlib.ticker import FuncFormatter

    bg, white, muted = "#0c192a", "#f5f8ff", "#adc3dc"
    fig, axes = plt.subplots(1, 2, figsize=(13, 5.6), facecolor=bg, sharey=True)
    fig.subplots_adjust(left=0.077, right=0.965, top=0.69, bottom=0.23, wspace=0.10)
    fig.text(
        0.05,
        0.92,
        "IKAROS    /    PARIS    ·    VOL LIBRE ACRO    ·    0.20",
        color="#55e6bd",
        fontsize=12,
        weight="bold",
    )
    fig.text(
        0.05,
        0.820,
        "Retour de l’horizon pendant le flip",
        color=white,
        fontsize=23,
        weight="bold",
    )
    ticks = sorted({int(r["tick"]) for r in rows})
    groups = [
        ("Sans adaptation", ("5", "8"), "#ffa784", "--"),
        ("Avec adaptation", ("6", "7"), "#55e6bd", "-"),
    ]
    all_ms = [float(r["ms"]) for r in rows]
    upper = max(25, max(all_ms) * 1.10)
    for ax, span, name in zip(
        axes, ((0.58, 0.88), (0.88, 1.18)), ("Passage sur le dos", "Sortie du flip")
    ):
        ax.set_facecolor(bg)
        ax.tick_params(colors=muted, length=0, labelsize=11, pad=7)
        ax.spines[:].set_visible(False)
        ax.grid(axis="y", color="#2c4056", linewidth=0.9)
        ax.set_title(name, loc="left", color=white, weight="bold", fontsize=15, pad=14)
        ax.set_xlim(*span)
        ax.set_xticks([span[0] + 0.02 + i * 0.05 for i in range(6)])
        ax.set_ylim(min(15, min(all_ms) - 1), upper)
        ax.axhline(1000 / 48, color="#f7cf72", ls=":", lw=1.6)
        for label, passes, color, style in groups:
            samples = [r for r in rows if r["pass"] in passes]
            peak = [
                max(float(r["ms"]) for r in samples if int(r["tick"]) == tick)
                for tick in ticks
            ]
            ax.plot(
                [t / 480 for t in ticks],
                peak,
                lw=2.3,
                color=color,
                ls=style,
                marker="o",
                ms=4.2,
                label=label,
            )
        ax.xaxis.set_major_formatter(
            FuncFormatter(lambda n, _: f"{n:.2f}".replace(".", ","))
        )
        ax.yaxis.set_major_formatter(
            FuncFormatter(lambda n, _: f"{n:g} ms".replace(".", ","))
        )
        ax.set_xlabel("Temps simulé (s)", color=muted, fontsize=11, labelpad=9)
    axes[0].text(
        0.585, 1000 / 48 + 0.32, "Seuil de 48 FPS", color="#f7cf72", fontsize=10
    )
    scaled = [
        int(r["tick"])
        for r in rows
        if int(r["scale_pct"]) < 100 and r["pass"] in ("6", "7")
    ]
    if scaled:
        restored = (max(scaled) + 8) / 480
        axes[1].axvline(restored, color=muted, lw=0.9, ls=":")
        axes[1].text(
            restored,
            upper * 0.92,
            "Retour à 100 %",
            color=muted,
            ha="center",
            fontsize=10,
            bbox={"facecolor": bg, "edgecolor": "none", "pad": 3},
        )
    axes[0].legend(
        loc="upper left",
        bbox_to_anchor=(1.34, 1.57),
        frameon=False,
        ncol=1,
        labelcolor=white,
        fontsize=11,
    )
    fig.text(
        0.05,
        0.052,
        f"Maximum par image    ·    {len(rows) // (2 * acro.MOVES['flip'])} passages par réglage    ·    Même vol de phase {rows[0]['phase']}    ·    780M en Moyen"
        + ("    ·    Hors écran" if offscreen else ""),
        color=muted,
        fontsize=11,
    )
    fig.savefig(dest, dpi=130)
    plt.close(fig)


def plot_wake(traces, dest, offscreen):
    """Same first lake pass for both phases, after validating every frame."""
    import matplotlib

    matplotlib.use("Agg")
    from matplotlib import pyplot as plt
    from matplotlib.ticker import FuncFormatter

    bg, white, muted = "#0c192a", "#f5f8ff", "#adc3dc"
    fig, axes = plt.subplots(1, 2, figsize=(13, 5.9), facecolor=bg)
    fig.subplots_adjust(left=0.077, right=0.965, top=0.67, bottom=0.22, wspace=0.27)
    fig.text(
        0.05,
        0.917,
        "IKAROS    /    VOL LIBRE ACRO    ·    0.20",
        color="#55e6bd",
        fontsize=12,
        weight="bold",
    )
    fig.text(
        0.05,
        0.82,
        "Dans le sillage, puis en tonneau",
        color=white,
        fontsize=23,
        weight="bold",
    )

    for ax, move, title in zip(
        axes,
        ("sink", "roll_left"),
        ("Sortie du sillage en descente", "Lacet pendant le tonneau à gauche"),
    ):
        ax.set_facecolor(bg)
        ax.tick_params(colors=muted, length=0, labelsize=11, pad=7)
        ax.spines[:].set_visible(False)
        ax.grid(axis="y", color="#2c4056", linewidth=0.9)
        ax.set_axisbelow(True)
        ax.set_title(title, loc="left", color=white, weight="bold", fontsize=14, pad=18)
        for phase, color, style in [("4", "#ffa784", "--"), ("5", "#55e6bd", "-")]:
            data = traces[phase, move]
            x = [int(r["tick"]) / 480 for r in data]
            y = [
                100 * float(r["wake"]) if move == "sink" else float(r["yaw_dps"])
                for r in data
            ]
            ax.plot(x, y, color=color, lw=2.5, ls=style, label=f"Phase {phase}")
        if move == "sink":
            ax.set_xlim(0.85, 1.55)
            ax.set_ylim(-5, 111)
            ax.axvline(0.9, ls=":", color=muted, lw=1)
            ax.text(0.92, 77, "Reprise des gaz", color=muted, fontsize=10)
            ax.yaxis.set_major_formatter(FuncFormatter(lambda n, _: f"{n:g} %"))
        else:
            ax.set_xlim(0.95, 1.67)
            ax.set_ylim(-8.5, 8.5)
            ax.set_yticks([-8, -4, 0, 4, 8])
            ax.axvspan(1.0, 1.5, color="#83b6ff", alpha=0.1, lw=0)
            ax.text(
                1.25,
                5.8,
                "Manche de roulis à fond",
                color=muted,
                ha="center",
                fontsize=10,
            )
            ax.yaxis.set_major_formatter(FuncFormatter(lambda n, _: f"{n:g}°/s"))
        ax.xaxis.set_major_formatter(
            FuncFormatter(lambda n, _: f"{n:.1f}".replace(".", ","))
        )
        ax.set_xlabel("Temps simulé (s)", color=muted, fontsize=11, labelpad=9)
    axes[0].legend(
        loc="upper left",
        bbox_to_anchor=(1.34, 1.55),
        frameon=False,
        ncol=2,
        labelcolor=white,
        fontsize=12,
    )
    fig.text(
        0.05,
        0.045,
        "Val d’Or    ·    Commandes identiques    ·    Physique à 480 Hz    ·    Courbes à 60 Hz    ·    Radeon 780M"
        + (" hors écran" if offscreen else ""),
        color=muted,
        fontsize=11,
    )
    fig.savefig(dest, dpi=130)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ids", nargs="+")
    parser.add_argument("--sortie", required=True, type=Path)
    parser.add_argument("--graphique", action="store_true")
    args = parser.parse_args()
    traces, controls = export(args.ids, args.sortie)
    if args.graphique:
        offscreen = bridge.load(args.ids[0]).get("offscreen", False)
        if ("5", "sink") in traces:
            plot_wake(traces, args.sortie / "acro.png", offscreen)
        else:
            plot(traces, args.sortie / "altitude.png", offscreen)
        if controls:
            plot_flip(controls, args.sortie / "flips.png", offscreen)


if __name__ == "__main__":
    main()
