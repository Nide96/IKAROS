"""Measure and plot the actual IKX1 inventory using the same index order as the game."""

import csv
import re
import struct
import zlib

import numpy as np
from paris_traffic_audit import ASSETS, ROOT, river, xy

OUT = ROOT / "docs/v25"


def in_disk(p):
    return p[np.linalg.norm(p - [2048, 0], axis=1) <= 4000]


def check():
    with (ASSETS / "lamps.ikl").open("rb") as f:
        name, n = struct.unpack("<4sI", f.read(8))
        points = np.fromfile(f, "<f4").reshape(n, 3)
    if name != b"IKL1":
        raise ValueError("Format des lampadaires")
    points = points[np.lexsort((points[:, 1], points[:, 2], points[:, 0]))]
    with (ASSETS / "hiver.ikx").open("rb") as f:
        name, crc, n = struct.unpack("<4sII", f.read(12))
        a, b = np.fromfile(f, "<u4").reshape(n, 2).T
    if name != b"IKX1" or zlib.crc32(points) != crc:
        raise ValueError("L’inventaire et les décorations ne correspondent pas")
    xz = points[:, [0, 2]]
    ids = np.unique(np.r_[a, b])
    if len(ids) != len(a) + (a != b).sum():
        raise ValueError("Ancrage affecté deux fois")
    installed = in_disk(xz[ids])
    available = in_disk(xz)
    print(
        f"{len(installed)} supports nouveaux sur {len(available)} mâts du disque jouable"
    )
    with (OUT / "secteurs.csv").open("w", newline="") as out:
        rows = csv.writer(out, lineterminator="\n")
        rows.writerow(["cote_m", "secteurs_avec_mat", "secteurs_avec_ajout"])
        for side in (128, 256, 512):
            counts = [
                len(np.unique(np.floor(p / side), axis=0))
                for p in (available, installed)
            ]
            rows.writerow([side, *counts])
            print(side, counts)
    return xz[a[a == b]], xz[a[a != b]], xz[b[a != b]]


def draw():
    singles, start, end = check()
    # Compact SVG, one short stroke for each holiday installation. Use the
    # cartographic scale of the traffic audit and its IGN bank outlines.
    dots = "".join(f"M{x},{z}h.01" for x, z in xy(singles))
    lines = "".join(
        f"M{x},{z}L{u},{v}" for (x, z), (u, v) in zip(xy(start), xy(end), strict=True)
    )
    firs = re.findall(
        r"\{\{(-?\d+), [\d.]+f, (-?\d+)\}, \d+\}",
        (ROOT / "src/paris_sapins.hpp").read_text(),
    )
    trees = "".join(
        f'<use href="#fir" x="{x}" y="{z}"/>' for x, z in xy(np.asarray(firs, float))
    )
    shape = "".join(river())
    n_wires = f"{len(start):,}".replace(",", " ")
    n_stars = f"{len(singles):,}".replace(",", " ")
    if not shape or not trees:
        raise ValueError("Hydrographie IGN ou sapins manquants")
    (OUT / "illuminations.svg").write_text(
        f"""<svg xmlns="http://www.w3.org/2000/svg" width="1340" height="868" viewBox="0 0 1340 868" font-family="DejaVu Sans,sans-serif">
<title>IKAROS · Paris à Noël</title>
<desc>Nouveaux décors de Noël sur le disque jouable de huit kilomètres de diamètre. Le nord est en haut.</desc>
<rect width="1340" height="868" fill="#081725"/>
<defs><clipPath id="city"><circle cx="305" cy="305" r="300"/></clipPath>
<g id="fir" stroke="#092032" stroke-width="1.25" fill="#6fffd4"><path d="M0 -7L6 4H1.5V6H-1.5V4H-6Z"/></g></defs>
<g transform="translate(24,22) scale(1.34)" clip-path="url(#city)">
<rect width="610" height="610" fill="#12293b"/>{shape}
<g stroke-linecap="round" fill="none">
<path stroke="#bfe2ff" stroke-width="1.18" opacity=".8" d="{dots}"/>
<path stroke="#ffb346" stroke-width="1.95" d="{lines}"/>
</g>{trees}</g>
<g fill="#eaf3ff" transform="translate(883 110)">
<text font-size="17" letter-spacing="3.3" fill="#79fadb">IKAROS    /    PARIS</text>
<text y="67" font-size="43" font-weight="bold">Paris à Noël</text>
<text y="112" font-size="21">Nouvelles installations</text>
<path d="M0 148H390M0 431H390" stroke="#49606d"/>
<g font-size="21"><path d="M0 203H32" stroke="#ffb346" stroke-width="5" stroke-linecap="round"/>
<text x="54" y="211">{n_wires} guirlandes de rue</text>
<circle cx="16" cy="282" r="6" fill="#bfe2ff"/>
<text x="54" y="289">{n_stars} étoiles sur les mâts</text>
<use href="#fir" transform="translate(16 359) scale(2.4)"/>
<text x="54" y="366">{len(firs)} sapins</text></g>
<g font-size="18" fill="#b8d3df"><text y="484">Le disque jouable mesure 8 km</text>
<text y="513">de diamètre. Le nord est en haut.</text>
<text y="568">Les anciens décors et les lumières</text>
<text y="597">des fenêtres sont exclus du relevé.</text></g>
<path d="M0 664v8h100.5v-8" stroke="#eaf3ff" stroke-width="2" fill="none"/>
<text x="118" y="674" font-size="16">1 km</text></g>
<text x="48" y="850" fill="#9ab6c9" font-size="15">Simulateur IKAROS · 20 décembre 2026     /     Candélabres © Ville de Paris     /     Hydrographie © IGN, BD TOPO®</text>
</svg>"""
    )


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True, parents=True)
    draw()
