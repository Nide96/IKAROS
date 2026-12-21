"""Generate the French comparison figure from both C++ traces and the TII scores."""

import argparse
import csv
import json
import subprocess
from pathlib import Path
from xml.etree import ElementTree as ET

BASE = "#aec4e0"
ACRO = "#5ce0bc"
WHITE = "#f3f6fe"
SOFT = "#abbfd6"
GRID = "#2c425c"


def number(value, digits=2):
    return f"{value:.{digits}f}".replace(".", ",")


def trace(binary, option):
    raw = subprocess.check_output([str(binary.resolve()), option], text=True)
    data = list(csv.DictReader(raw.splitlines()))
    if len(data) != 1920 or float(data[479]["t_s"]) != 1.0:
        raise ValueError("Expected 4 s at 480 Hz")
    return data[:480]


def figure(traces, scores):
    svg = ET.Element(
        "svg",
        xmlns="http://www.w3.org/2000/svg",
        viewBox="0 0 1120 740",
        width="1120",
        height="740",
        role="img",
    )
    ET.SubElement(
        svg, "title"
    ).text = "IKAROS 0.20 · Vol en palier et comparaison avec TII Racing"
    ET.SubElement(svg, "desc").text = (
        "En palier sur une seconde, le drone conserve plus de vitesse vers l’avant et moins de vitesse latérale. "
        "L’erreur d’accélération dans le plan des hélices baisse sur chacun des trois vols réservés au contrôle."
    )
    panel = ET.SubElement(svg, "g", {"font-family": "DejaVu Sans, sans-serif"})

    def add(tag, **attrs):
        return ET.SubElement(
            panel, tag, {k.replace("_", "-"): str(v) for k, v in attrs.items()}
        )

    def label(x, y, text, size=17, color=SOFT, anchor="start", bold=False):
        add(
            "text",
            x=x,
            y=y,
            fill=color,
            font_size=size,
            text_anchor=anchor,
            font_weight="bold" if bold else "normal",
        ).text = text

    def rule(x, y, width, color=GRID, weight=1, dash="none"):
        add(
            "path",
            d=f"M{x} {y}h{width}",
            stroke=color,
            stroke_width=weight,
            stroke_dasharray=dash,
        )

    add("rect", width=1120, height=740, fill="#0c192a", rx=16)
    label(44, 49, "IKAROS    /    VOL LIBRE ACRO", 17, ACRO, bold=True)
    for i, (color, version) in enumerate(((BASE, "0.19"), (ACRO, "0.20 dev"))):
        x = 792 + i * 136
        rule(x, 43, 35, color, 4, "7 4" if i == 0 else "none")
        label(x + 46, 49, version, 18, color, bold=True)
    label(44, 98, "Une seconde en vol à plat", 30, WHITE, bold=True)
    label(
        44,
        129,
        "Simulation à 480 Hz au-dessus du lac, sans vent, manches au centre.",
        18,
    )
    for x, key, title, direction, ticks in (
        (96, "vz_m_s", "Vitesse vers l’avant", -1, [7, 9, 11, 13]),
        (638, "vx_m_s", "Vitesse vers la droite", 1, [2.5, 3, 3.5, 4]),
    ):
        label(x, 179, title + "  ·  m/s", 19, WHITE, bold=True)
        for i, tick in enumerate(ticks):
            y = 344 - 46 * i
            rule(x, y, 357)
            label(x - 14, y + 5, number(tick, 1 if tick % 1 else 0), 15, anchor="end")
        for i, s in enumerate(("0", "0,25", "0,5", "0,75", "1 s")):
            label(x + i * 357 / 4, 373, s, 15, anchor="middle")
        for i, (data, color) in enumerate(zip(traces, (BASE, ACRO))):
            points = []
            for row in data[3::4]:
                v = float(row[key]) * direction
                y = 344 - (v - ticks[0]) / (ticks[-1] - ticks[0]) * 138
                points.append(f"{x + 357 * float(row['t_s']):.1f},{y:.1f}")
            add(
                "polyline",
                points=" ".join(points),
                fill="none",
                stroke=color,
                stroke_width=4,
                stroke_dasharray="8 5" if i == 0 else "none",
            )
            add("circle", cx=x + 357, cy=y, r=5, fill=color)
            label(x + 371, y + 6, number(v), 18, color, bold=True)
    rule(44, 400, 1032)
    label(44, 447, "Trois vols réels réservés au contrôle", 28, WHITE, bold=True)
    label(
        44,
        478,
        "Erreur d’accélération dans le plan des hélices, en m/s² (RMSE). Une barre plus courte est meilleure.",
        17,
    )
    flights = {f["flight"]: f for f in scores["flights"] if f["split"] == "validation"}
    for i, (ident, name) in enumerate(((6, "Ellipse"), (10, "Huit"), (16, "Circuit"))):
        y = 506 + i * 60
        label(44, y + 22, f"{ident:02d}p", 17, SOFT)
        label(108, y + 22, name, 19, WHITE, bold=True)
        for j, (color, model) in enumerate(((BASE, "old"), (ACRO, "new"))):
            value = flights[ident][model]["rmse"]
            width = value * 352
            add("rect", x=234, y=y + j * 20, width=width, height=13, rx=3, fill=color)
            label(248 + width, y + j * 20 + 12, number(value, 3), 16, color, bold=True)
    rule(44, 684, 1032)
    label(
        44,
        716,
        "TII Racing  ·  Race Against the Machine v3.0.0  ·  CC BY 4.0      /      Calculs et simulation IKAROS",
        16,
    )
    ET.indent(svg)
    return ET.tostring(svg, encoding="unicode")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("scores", type=Path)
    args = parser.parse_args()
    traces = [
        trace(args.binary, option) for option in ("--trace-019", "--trace-phase1")
    ]
    print(figure(traces, json.loads(args.scores.read_text())))
