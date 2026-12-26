"""Planche du centre de Paris à partir des données de l’atlas."""

import math

import cairo


def draw(data, out):
    base = data["base"]
    layers = data["cover"]
    flight = data["vol"]
    flight["extent"]
    pts = data["pts"]
    navy = "#091927"
    mint = "#56edbf"
    contact = "#ff796f"
    relief = "#ffbe56"
    muted = "#a5bdcb"

    def coord(k):
        j = round(k / 10000)
        return 12 * j + 6, 12 * (k - j * 10000) + 6

    W, H = 2000, 1340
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
            ink("#1a3043" if k in ("1", "2", "3", "5", "7", "9", "10") else "#152738")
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
        path(flight["shape"])
        ink("#91afc0", 0.7)
        c.set_line_width(1.7)
        c.set_dash([7, 6])
        c.stroke()
        c.set_dash([])
        for name, cells in layers.items():
            if name in ("faubourg", "vincennes", "toits"):
                continue
            for key in cells:
                x, y = xy(*coord(key))
                c.rectangle(x - 1.6, y - 1.6, 3.2, 3.2)
            ink("#43aad7", 0.88)
            c.fill()
        for kind, color, radius in [(0, mint, 4), (1, relief, 4.7), (2, contact, 5.6)]:
            for a, b, _, _, status, *_ in pts:
                if status == kind:
                    x, y = xy(a, b)
                    dot(x, y, radius + 0.8, navy)
                    dot(x, y, radius, color)
        for a, b, t in [
            (1400, 320, "7ᵉ"),
            (4745, 1260, "5ᵉ"),
            (3300, -2440, "9ᵉ"),
            (5150, -2020, "10ᵉ"),
            (3600, -594, "1ᵉʳ"),
            (4120, -1185, "2ᵉ"),
            (5180, -700, "3ᵉ"),
        ]:
            text(*xy(a, b), t, 29, "#c7e2ea", True, 0.5, True)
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

    rect(0, 0, W, H, navy)
    text(
        42,
        44,
        "I K A R O S    /    P A R I S                                        26   DÉC   2026",
        18,
        mint,
        True,
    )
    text(40, 108, "Paris à hauteur de drone", 52, bold=True)
    text(
        41,
        147,
        "Chantiers urbains   /   Sept arrondissements contrôlés au sol",
        23,
        muted,
    )
    for x, label, col in [
        (918, "Retouches locales", "#43aad7"),
        (1200, "Alerte levée", mint),
        (1420, "Relief à vérifier", relief),
        (1680, "Contact à vérifier", contact),
    ]:
        dot(x, 104, 8, col)
        text(x + 18, 111, label, 21, bold=True)
    panel(
        40,
        185,
        1390,
        1080,
        2870,
        -440,
        0.193,
        [
            (420, -1870, "Arc de triomphe", -28, 32),
            (243, -250, "Iéna", -32, -36),
            (337, -156, "Tour Eiffel", -15, 63),
            (1190, 710, "Fontenoy", -44, 32),
            (1740, -626, "Pont Alexandre III", -44, -48),
            (1640, 395, "Vauban", 18, 45),
            (2580, 312, "Beaupassage", -34, -31),
            (2770, 548, "Récamier", 18, 74),
            (2680, -340, "Orsay", -12, 44),
            (3170, -315, "Port du Louvre", 28, 44),
            (4120, -520, "Les Halles", 37, 38),
            (3600, -1070, "Vivienne", -60, 6),
            (4650, -1280, "Prado", 43, 6),
            (2810, -2075, "Saint-Lazare", -42, -22),
            (3870, -1805, "Cadet", 38, -24),
            (5460, -1765, "Canal Saint-Martin", -10, 63),
            (5100, -2390, "Gare de l’Est", 34, -31),
            (4291, 526, "Montebello", -28, 54),
            (4830, 670, "La Tournelle", 52, 32),
            (4183, 2205, "Port-Royal", -70, -36),
            (4380, 1120, "Panthéon", -41, 34),
        ],
    )
    rect(1456, 185, 504, 1080, "#11283b")
    text(1488, 238, "SUIVI PAR ARRONDISSEMENT", 20, muted, True)
    for x, lab, col in zip(
        [1490, 1685, 1794, 1924],
        ["Paris", "Levées", "Relief", "Contacts"],
        ["#ffffff", mint, relief, contact],
    ):
        text(x, 300, lab, 19, col, True, int(x > 1490))
    for j, k in enumerate([1, 2, 3, 5, 7, 9, 10, None]):
        y = 357 + j * 59
        if k == data.get("focus", 7):
            rect(1468, y - 38, 480, 55, "#1d4054")
        if not k:
            line(1486, y - 37, 1925, y - 37, muted, 1)
        text(
            1490,
            y,
            "Total" if not k else str(k) + ("ᵉʳ" if k == 1 else "ᵉ"),
            24,
            bold=True,
        )
        for i, (x, col) in enumerate([(1685, mint), (1794, relief), (1924, contact)]):
            text(
                x,
                y,
                str(sum(p[4] == i and (not k or p[2] == k) for p in pts)),
                24,
                col,
                True,
                1,
            )
    line(1486, 807, 1925, 807, "#415569")
    caption = data.get(
        "caption",
        [
            "7ᵉ   /   DERNIÈRE INTERVENTION",
            "Iéna, Beaupassage et les quais",
            "299 alertes au départ, 44 à revoir.",
            "Dont 5 contacts au pont Alexandre III.",
        ],
    )
    text(1489, 860, caption[0], 19, mint, True)
    for j, t in enumerate(caption[1:]):
        text(1489, 906 + 35 * j, t, 20, "#ffffff", j == 0)
    text(1489, 1047, "LECTURE DE LA CARTE", 19, muted, True)
    for j, t in enumerate(
        [
            "Un point représente une mesure.",
            "Plusieurs peuvent désigner le même",
            "obstacle. Les dénivelés des berges",
            "et les étages du Forum demandent",
            "une vérification en vol.",
        ]
    ):
        text(1489, 1091 + 32 * j, t, 20, "#d7e5ec")
    text(
        42,
        1311,
        f"IKAROS  •  {len(layers)} calques  /  Hors extensions et toitures sur cette vue  •  Fond et voies © contributeurs OpenStreetMap, ODbL 1.0  •  LiDAR HD IGN, Licence Ouverte 2.0",
        18,
        muted,
    )
    s.write_to_png(str(out / "Paris-urbanisation.png"))
