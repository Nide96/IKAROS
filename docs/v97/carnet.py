"""Planche et fiches des sites, avec accès direct depuis le sommaire de la planche."""

import csv
import subprocess
from pathlib import Path

from reportlab.lib.colors import HexColor
from reportlab.lib.utils import simpleSplit
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen import canvas

out = Path("captures/paris97")
with (out / "Paris-5-reperes.csv").open(encoding="utf-8-sig") as f:
    sites = list(csv.DictReader(f, delimiter=";"))
for key, style in [("normal", "Regular"), ("gras", "Bold")]:
    font = subprocess.check_output(
        ["fc-match", "-f", "%{file}", f"Noto Sans:style={style}"], text=True
    )
    pdfmetrics.registerFont(TTFont(key, font))
c = canvas.Canvas(
    str(out / "Paris-5-inspection.pdf"), pagesize=(900, 780), pageCompression=1
)
c.setTitle("IKAROS · Paris 5ᵉ en vol · 26 décembre 2026")
c.setAuthor("IKAROS")
white, light, teal = "#f3f8fa", "#bed1df", "#69e1cd"
categories = {
    "1": ("P1   /   Vol rasant", "#ff856d"),
    "2": ("P2   /   Détail et repères", "#ffcf70"),
    "V": ("À vérifier", "#9cc2ff"),
    "X": ("Hors secteur", "#bdadcd"),
}


def text(x, y, s, size=12, color=white, bold=False, right=False):
    key = "gras" if bold else "normal"
    w = pdfmetrics.stringWidth(s, key, size)
    assert x - w >= 20 if right else x + w <= 880, (s, w)
    c.setFont(key, size)
    c.setFillColor(HexColor(color))
    (c.drawRightString if right else c.drawString)(x, y, s)


def block(y, s, size, color):
    for line in simpleSplit(s, "normal", size, 398):
        text(478, y, line, size, color)
        y -= size * 1.36
    return y


c.bookmarkPage("plan")
c.addOutlineEntry("12 priorités en vol rasant", "plan")
c.drawImage(str(out / "Paris-5-priorites.png"), 0, 0, width=900, height=780)
for i in range(12):
    top = 700 - 38.5 * i
    c.linkRect("", str(i + 1), (520, top - 38, 880, top), thickness=0)
c.showPage()
for n in range(0, len(sites), 2):
    c.setFillColor(HexColor("#09131d"))
    c.rect(0, 0, 900, 780, stroke=0, fill=1)
    text(24, 748, "IKAROS     /     PARIS 5ᵉ     /     INSPECTION FPV", 12, teal, True)
    text(
        876,
        748,
        f"Retour au plan     /     {n // 2 + 2:02d} sur {1 + (len(sites) + 1) // 2}",
        11,
        teal,
        True,
        True,
    )
    c.linkRect("", "plan", (710, 735, 880, 770), thickness=0)
    for j, r in enumerate(sites[n : n + 2]):
        t = 724 - j * 351
        tag, color = categories[r["priorite"]]
        c.bookmarkPage(r["id"])
        name = f"{int(r['id']):02d}   /   {r['lieu']}"
        c.addOutlineEntry(name, r["id"])
        text(24, t - 17, name, 17.5, white, True)
        text(876, t - 17, tag + "   /   " + r["theme"], 12, color, True, True)
        bottom = t - 306
        image = Path(".work/audit5") / (r["vues"].split()[0] + ".jpg")
        subprocess.run(
            ["magick", r["fichier"], "-resize", "1296x810", "-quality", "91", image],
            check=True,
        )
        c.drawImage(str(image), 24, bottom, width=432, height=270)
        px, py = map(float, r["point"].split(","))
        for ink, w in (("#0c1525", 2.4), ("#fff4ab", 1.45)):
            c.setStrokeColor(HexColor(ink))
            c.setLineWidth(w)
            c.circle(24 + 4.32 * px, t - 36 - 2.7 * py, 19)
        text(
            24,
            bottom - 18,
            f"X {r['x']}   Z {r['z']} m    /    {r['lat']}, {r['lon']}",
            10.6,
            light,
        )
        y = t - 45
        for title, field, size, ink in [
            ("À L’IMAGE", "constat", 12.3, white),
            ("REPRISE PROPOSÉE", "suite", 11.6, white),
            ("INDICES ET MESURES", "preuve", 10.8, light),
        ]:
            text(478, y, title, 9.8, teal, True)
            y = block(y - 17, r[field], size, ink) - 11
        assert y >= bottom - 22, (name, y, bottom)
        if r["blocs"] != "—":
            text(
                876, bottom - 18, "Blocs   /   " + r["blocs"], 10.6, light, False, True
            )
        c.setStrokeColor(HexColor("#30465a"))
        c.setLineWidth(0.7)
        c.line(24, bottom - 30, 876, bottom - 30)
    text(
        24,
        14,
        "Captures IKAROS · AMD Radeon 780M Graphics    /    © contributeurs OpenStreetMap · ODbL 1.0    /    LiDAR HD IGN · Licence Ouverte 2.0",
        9.1,
        light,
    )
    c.showPage()
c.save()
