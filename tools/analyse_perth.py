"""Recheck the raw Perth CSV using the wall-clock intervals, including every outlier."""

import csv
import math
import sys
from pathlib import Path

if __package__:
    from .renderer_check import check_renderer
else:
    from renderer_check import check_renderer


def analyse(path):
    report = dict(
        line.split(" = ", 1)
        for line in path.with_suffix(".txt").read_text().splitlines()
        if " = " in line
    )
    pin = Path(__file__).resolve().parents[1] / "local" / "benchmark-gpu.txt"
    check_renderer(report["Renderer"], pin.read_text().strip() if pin.exists() else None)
    if not report.get("Map", "").startswith("Perth"):
        raise ValueError(f"{path} is not a Perth run")
    samples, river, skyline = [], [], []
    render_times = []
    total = 0.0
    with path.open(newline="") as file:
        for i, row in enumerate(csv.DictReader(file)):
            ms = float(row["ms"])
            if int(row["frame"]) != i or not math.isfinite(ms) or ms <= 0:
                raise ValueError(f"Bad frame {i}")
            if "gl_ms" in row:
                draw = float(row["gl_ms"])
                if not math.isfinite(draw) or draw < 0:
                    raise ValueError(f"Bad GL timer at frame {i}")
                render_times.append(draw)
            samples.append(ms)
            (river if total < 22000 else skyline).append(ms)
            total += ms
    if len(samples) != int(report["Frames"]) or total < 29999 or not skyline:
        raise ValueError("Incomplete run")
    print(path, report["Renderer"])
    print(f'{report["Window"]}  /  {report["Internal"]}  /  profil {report["Profile"]}'
          f'  /  lumière {report.get("Lighting", "classique")}')
    labels = ("Est 1", "Est 2") if "IKS1" in report["Map"] else ("Swan", "Survol")
    for phase, frames in [("Tout", samples), (labels[0], river), (labels[1], skyline)]:
        ordered = sorted(frames, reverse=True)
        slow = ordered[: math.ceil(len(frames) / 100)]
        fps = len(frames) * 1000 / sum(frames)
        low = len(slow) * 1000 / sum(slow)
        missed = sum(ms > 40 for ms in frames)
        print(
            f"{phase:<6} {len(frames):5d} images  {sum(frames)/1000:7.3f} s  "
            f"{fps:7.2f} FPS  1 % bas {low:7.2f}  max {ordered[0]:7.3f} ms  >40 ms {missed}"
        )
        if phase == "Tout":
            if missed != int(report["Frames >40 ms"].split()[0]):
                raise ValueError("Inconsistent 40 ms count")
            for key, value in [("Mean FPS", fps), ("1% low FPS", low), ("Worst ms", ordered[0])]:
                if abs(float(report[key]) - value) > 0.01:
                    raise ValueError(f"CSV disagrees with {key}")

    if render_times or "Mean GL ms" in report:
        if len(render_times) != len(samples):
            raise ValueError("Incomplete GL timers")
        mean_gl = sum(render_times) / len(render_times)
        worst_gl = max(render_times)
        for key, value in [("Mean GL ms", mean_gl), ("Worst GL ms", worst_gl)]:
            if abs(float(report[key]) - value) > 0.01:
                raise ValueError(f"CSV disagrees with {key}")
        print(f"GL     {mean_gl:.3f} ms en moyenne, {worst_gl:.3f} ms au maximum")
        print(f'MSAA {report["MSAA"]}  /  miroir {report["Reflection"]}')


if __name__ == "__main__":
    for p in sys.argv[1:] or [max(Path("runs").glob("benchmark-perth-*.csv"))]:
        analyse(Path(p))
