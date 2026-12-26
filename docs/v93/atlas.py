"""Planche et carte locale des interventions IKH de Paris. Voir README.md."""

import csv
import json
import math
import sys
from pathlib import Path

import cairo

d = Path(sys.argv[1])
rev = "94" if "--v94" in sys.argv[2:] else "93"
out = Path(f"captures/paris{rev}")
bilan = Path(f"docs/v{rev}/bilan.csv")
base = json.loads((d / "base.json").read_text())
flight = json.loads((d / "vol.json").read_text())
layers = json.loads((d / "cover.json").read_text())
recent = ["louvrebis", "innocentsbis", "verdunbis"] if rev == "94" else ["vero", "prado", "saint", "vincentbis"]
colors = ["#6d87a1", "#a389ca", "#2ce1bd", "#ffb14f"]
labels = [
    "Extensions urbaines",
    "Toitures",
    "Interventions locales",
    "Derniers travaux",
]


def group(k):
    return (
        0
        if k in ("vincennes", "faubourg")
        else 1
        if k == "toits"
        else 3
        if k in recent
        else 2
    )


groups = [group(k) for k in layers]
# Enveloppe extérieure du terrain, distincte des limites physiques de vol.
extent = flight["extent"]
sites = [
    [3694, -634, "Galerie Véro-Dodat"],
    [4703, -1434, "Passage du Prado"],
    [3080, -1102, "Passage des Jacobins"],
    [3444, -883, "Passage Potier"],
    [3577, -999, "Passage du Perron"],
    [3418, -693, "Galerie de Nemours"],
    [3378, -725, "Galerie du Théâtre-Français"],
    [3682, -678, "Rue du Bouloi"],
    [3590, -1376, "Rue Ménars"],
    [4492, -1267, "Passage Sainte-Foy"],
    [4629, -535, "Passage du Maure"],
    [3858, 63, "Place Dauphine"],
    [3921, -441, "Village Saint-Honoré"],
    [4218, -362, "Sainte-Opportune"],
    [4121, -747, "Passage de la Reine-de-Hongrie"],
    [4035, -510, "Place Maurice-Quentin"],
    [4591, -2323, "Saint-Vincent-de-Paul"],
    [4965, -3014, "Boulevard de la Chapelle"],
    [5904, -2694, "Jaurès"],
    [4056, -852, "Étienne-Marcel × Montmartre"],
    [4132, -370, "Rampe Marguerite-de-Navarre"],
    [4215, -372, "Promenade des Innocents"],
    [3050, -646, "Tunnel Lemonnier"],
    [3181, -317, "Pont du Carrousel"],
    [3583, -241, "Port du Louvre"],
    [3728, -292, "Place du Louvre"],
    [3489, -1031, "Passage de Beaujolais"],
    [3617, -1004, "Passage des Deux Pavillons"],
    [3659, -1056, "Galerie Vivienne"],
    [3641, -1084, "Galerie Colbert"],
    [4352, -853, "Passage du Grand-Cerf"],
    [4459, -822, "Passage du Bourg-l’Abbé"],
    [3858, -1800, "Passage Verdeau"],
    [4435, -1202, "Passage du Caire"],
    [4745, -1582, "Passage Brady"],
    [4595, -1156, "Passage du Ponceau"],
    [4678, -1248, "Passage Lemoine"],
    [4233, -1119, "Montorgueil · Sentier"],
    [4016, -990, "Rue Montmartre"],
    [5348, -1325, "Passage du Wauxhall"],
    [5350, -2180, "Boutron"],
    [5434, -2178, "Place Raoul-Follereau"],
    [4537, -1685, "Petites-Écuries"],
    [4964, -361, "Archives"],
    [4625, -526, "Maure"],
]
if rev == "94":
    sites.extend([
        [5922, -2290, "Colonel-Fabien"],
        [4218, -60, "Place du Châtelet"],
        [5348, -2140, "Avenue de Verdun"],
        [4202, -528, "Allées de la Canopée"],
    ])
places = sites + [
    [float(r["x"]), float(r["z"]), r["lieu"]]
    for r in csv.DictReader(
        Path("tools/paris-200.csv").read_text().splitlines(), delimiter=";"
    )
]
alerts = []
if bilan.exists():
    alerts = [
        [
            float(r["x"]),
            float(r["z"]),
            r["rue"],
            r["signal"],
            int(r["arr"]),
            r["nature_apres"],
            r["nature_avant"],
            *[
                round(float(r[key]) * 100) if r[key] not in ("", "-") else None
                for key in (
                    "axe_2m_avant",
                    "axe_2m_apres",
                    "travers_2m_avant",
                    "travers_2m_apres",
                )
            ],
        ]
        for r in csv.DictReader(bilan.read_text().splitlines())
    ]


def coord(k):
    j = round(k / 10000)
    return 12 * j + 6, 12 * (k - j * 10000) + 6


W, H = 1800, 1150
s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
c = cairo.Context(s)


def ink(col, a=1):
    c.set_source_rgba(*(int(col[i : i + 2], 16) / 255 for i in [1, 3, 5]), a)


def rect(x, y, w, h, col):
    ink(col)
    c.rectangle(x, y, w, h)
    c.fill()


def text(x, y, t, size, col="#f0f7fa", bold=False, anchor=0, halo=False):
    c.select_font_face(
        "DejaVu Sans",
        cairo.FONT_SLANT_NORMAL,
        cairo.FONT_WEIGHT_BOLD if bold else cairo.FONT_WEIGHT_NORMAL,
    )
    c.set_font_size(size)
    c.move_to(x - c.text_extents(t).width * anchor, y)
    c.text_path(t)
    if halo:
        ink("#0b1c2a", 0.96)
        c.set_line_width(5)
        c.set_line_join(cairo.LINE_JOIN_ROUND)
        c.stroke_preserve()
    ink(col)
    c.fill()


def line(x, y, a, b, col, width=1):
    c.move_to(x, y)
    c.line_to(a, b)
    ink(col)
    c.set_line_width(width)
    c.stroke()


def dot(x, y, r, col):
    ink(col)
    c.arc(x, y, r, 0, math.tau)
    c.fill()


def panel(X, Y, w, h, cx, cz, scale, marks, zoom=False):
    c.save()
    c.rectangle(X, Y, w, h)
    c.clip()
    rect(X, Y, w, h, "#0e1e2c")

    def xy(x, z):
        return X + w / 2 + (x - cx) * scale, Y + h / 2 + (z - cz) * scale

    def path(seq):
        c.move_to(*xy(*seq[:2]))
        for i in range(2, len(seq), 2):
            c.line_to(*xy(*seq[i : i + 2]))

    for k, v in base["zones"].items():
        path(v[0])
        ink("#1a3043" if k in ("1", "2", "3", "10") else "#152738")
        c.fill()
    for k, col, width in [
        ("park", "#23403f", 0),
        ("rue", "#2c4050", 1 if zoom else 0.5),
        ("main", "#425767", 1.65 if zoom else 0.9),
        ("seine", "#285d82", 92 * scale),
        ("water", "#285d82", 0),
    ]:
        for seq in base[k]:
            if k == "seine" and max(seq[::2]) > 4500 and min(seq[1::2]) < -1000:
                continue
            path(seq)
            ink(col)
            if width:
                c.set_line_width(width)
                c.stroke()
            else:
                c.fill()
    for k, v in base["zones"].items():
        path(v[0])
        ink("#89a4b7", 0.5)
        c.set_line_width(1.15)
        c.stroke()
    path(extent)
    ink("#9abfdb", 0.09)
    c.fill_preserve()
    ink("#8ec9ee")
    c.set_line_width(1.7)
    c.stroke()
    for j in range(4):
        for k, vals in layers.items():
            if group(k) != j:
                continue
            size = ([1.25, 1.15, 3.5, 5.5] if not zoom else [3, 2, 4.15, 5.5])[j]
            for a in vals:
                x, y = xy(*coord(a))
                if X < x < X + w and Y < y < Y + h:
                    c.rectangle(x - size / 2, y - size / 2, size, size)
            ink(colors[j], [0.36, 0.57 if not zoom else 0.25, 0.88, 1][j])
            c.fill()
    path(flight["shape"])
    ink("#fff08a", 0.96)
    c.set_line_width(2)
    c.stroke()
    if not zoom:
        x, y = xy(2160, -2780)
        a, b = xy(6080, 356)
        ink("#ffdfaa")
        c.set_line_width(1.6)
        c.set_dash([7, 5])
        c.rectangle(x, y, a - x, b - y)
        c.stroke()
        c.set_dash([])
        for k, v in base["zones"].items():
            if k in ("1", "2", "3", "4", "9", "10"):
                continue
            x, y = xy(
                *{
                    "16": [-650, -1050],
                    "12": [7650, 1940],
                    "7": [1420, 594],
                    "5": [4670, 1500],
                    "6": [3060, 775],
                    "8": [2024, -1954],
                }.get(k, v[1])
            )
            text(x, y, k, 20, "#b5c6d3", True, 0.5, True)
    for a, b, t, dx, dy in marks:
        x, y = xy(a, b)
        u, v = x + dx, y + dy
        line(x, y, u, v, "#ecf6fb", 1.3)
        dot(x, y, 5, "#091b2b")
        dot(x, y, 3.4, "#ffffff")
        text(
            u + (5 if dx >= 0 else -5),
            v + 5,
            t,
            16 if not zoom else 15,
            "#ffffff",
            True,
            int(dx < 0),
            True,
        )
    r = 500 if zoom else 1000
    x, y = X + 21, Y + h - 26
    rect(x - 9, y - 20, r * scale + 22, 35, "#102131")
    line(x, y + 5, x + r * scale, y + 5, "#ecf6fb", 3)
    text(x, y, "500 m" if zoom else "1 km", 15)
    text(X + w - 28, Y + 29, "N", 15, "#fffefe", True, 0.5)
    line(X + w - 28, Y + 42, X + w - 28, Y + 62, "#ffffff", 2)
    for dx in [-6, 6]:
        line(X + w - 28, Y + 38, X + w - 28 + dx, Y + 49, "#ffffff", 2)
    c.restore()


rect(0, 0, W, H, "#081622")
text(
    44,
    47,
    "IKAROS    /    THE FIRST FLIGHT                                      PARIS     •     DÉCEMBRE 2026",
    17,
    colors[2],
    True,
)
text(44, 110, "Les chantiers d’urbanisation", 50, "#f7fafb", True)
text(
    1753,
    60,
    str(len(layers)) + " calques   /   " + str(len(flight["starts"])) + " départs",
    24,
    "#ffffff",
    True,
    1,
)
text(1753, 101, "Données locales   /   26.12.2026", 18, "#b1c5d5", False, 1)
for x, col, l in zip([47, 395, 625, 1015], colors, labels):
    rect(x, 149, 20, 13, col)
    text(x + 32, 162, l, 19, "#e8f2f8")
dot(1390, 155, 4, "#ffffff")
text(1405, 162, "Repères géographiques", 19)
line(395, 215, 430, 215, "#8ec9ee", 3)
text(442, 221, "Terrain   78,6 km²", 17, "#8ec9ee")
line(690, 215, 725, 215, "#fff08a", 3)
text(
    737,
    221,
    "Zone de vol   " + str(flight["km2"]).replace(".", ",") + " km²",
    17,
    "#fff08a",
)
text(45, 221, "01    PARIS ET SES QUARTIERS", 18, "#99b1c6", True)
text(1095, 221, "02    DU LOUVRE AU CANAL SAINT-MARTIN", 18, "#ffbe68", True)
panel(
    44,
    240,
    1028,
    760,
    3970,
    -200,
    0.077,
    [
        (392, -1881, "Arc de triomphe", -17, -45),
        (337, -156, "Tour Eiffel", -18, 38),
        (3923, -3298, "Sacré-Cœur", -24, -34),
        (2168, 1944, "Montparnasse", -26, 46),
        (7768, 1003, "Nation", 22, 27),
        (4409, 466, "Notre-Dame", 27, 27),
        (5825, 496, "Bastille", 26, -25),
        (3076, -1650, "Opéra", -36, -31),
        (4202, -528, "Les Halles", 30, -29),
        (4818, -2608, "Gare du Nord", 25, -36),
        (5487, -1680, "Canal St-Martin", 47, -32),
        (3374, -436, "Louvre", -40, 25),
        (3460, 1132, "Luxembourg", -13, 45),
    ],
)
panel(
    1096,
    240,
    660,
    760,
    4120,
    -1270,
    0.163,
    [
        (4818, -2608, "Gare du Nord", -42, -32),
        (5107, -2253, "Gare de l’Est", 21, -35),
        (5487, -1680, "Canal", 14, -22),
        (4245, -1489, "Grand Rex", -42, -63),
        (4703, -1434, "Prado", 50, -42),
        (4591, -2323, "St-Vincent", -50, 7),
        (4435, -1202, "Le Caire", 32, -14),
        (4056, -852, "Étienne-Marcel", -78, -30),
        (3080, -1102, "Jacobins", -8, -61),
        (3854, -1719, "Jouffroy", -50, -40),
        (5432, -1141, "République", -12, 16),
        (4202, -528, "Les Halles", -54, 13),
        (3374, -436, "Louvre", -39, 30),
        (3694, -634, "Véro-Dodat", -24, -23),
        (4589, -372, "Pompidou", 39, 23),
        (4970, -360, "Archives", 67, -17),
        (3860, 60, "Dauphine", -40, 35),
        (4378, -847, "Grand-Cerf", 36, -9),
        (4409, 466, "Notre-Dame", 27, 23),
        (2298, -941, "Concorde", 4, -32),
    ],
    True,
)
text(
    45,
    1052,
    "Chaque point coloré signale une modification dans une maille de 12 m. Les symboles sont agrandis pour la lecture.",
    20,
    "#eff5fa",
    True,
)
text(
    45,
    1088,
    "La carte situe les travaux successifs. Une rue entière ou un arrondissement ne sont pas nécessairement terminés.",
    19,
    "#c1d3e2",
)
text(
    45,
    1126,
    "IKAROS  •  Lambert-93  •  Fond et tracés © les contributeurs d’OpenStreetMap, ODbL 1.0  •  LiDAR HD IGN, Licence Ouverte 2.0",
    16,
    "#94adbf",
)
s.write_to_png(str(out / "Paris-urbanisation.png"))
template = Path(__file__).parent.parent / "v92/atlas.html"
if template.exists():
    data = {
        "extent": extent,
        "flight": flight,
        "base": base,
        "layers": layers,
        "groups": groups,
        "labels": labels,
        "colors": colors,
        "places": places,
        "alerts": alerts,
        "n": len(sites),
    }
    (out / "Paris-urbanisation.html").write_text(
        template.read_text().replace(
            "IKAROS_DATA_PLACEHOLDER",
            json.dumps(data, ensure_ascii=False, separators=(",", ":")).replace(
                "</", "<\\/"
            ),
        )
    )
