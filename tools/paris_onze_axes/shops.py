"""Street joinery, signs and Paris café seating. Model coordinates (out, left, up)."""

import math

import numpy as np
import shapely as s
from paris_halles_mesh import IRON, Mesh
from paris_montorgueil_marche import MILK, TYPE, _bistrot, _letters
from survey import STREETS
from terrain import within

TRADES = {
    # IKAROS room index, public-facing French vocabulary.
    "restaurant": (
        1,
        "TABLE",
        "RESTAURANT",
        "LE COMPTOIR",
        "CUISINE",
        "BISTROT",
        "LA TABLE",
    ),
    "cafe": (0, "CAFÉ", "CAFÉ CRÈME", "LE COMPTOIR", "BRÛLERIE"),
    "bar": (1, "CAFÉ BAR", "LE ZINC", "BAR", "LE TROQUET"),
    "pub": (1, "PUB"),
    "fast_food": (1, "SNACK", "GRILL", "TRAITEUR"),
    "bakery": (2, "BOULANGERIE", "AU LEVAIN", "PAIN"),
    "pastry": (2, "PÂTISSERIE"),
    "greengrocer": (3, "PRIMEURS"),
    "florist": (3, "FLEURISTE", "FLEURS"),
    "wine": (None, "VINS", "CAVISTE"),
    "alcohol": (None, "LA CAVE"),
    "books": (4, "LIBRAIRIE", "LIVRES"),
    "deli": (1, "TRAITEUR"),
    "butcher": (1, "BOUCHERIE"),
    "cheese": (None, "FROMAGERIE"),
    "convenience": (2, "ÉPICERIE", "ALIMENTATION"),
    "ice_cream": (2, "GLACIER"),
    "pharmacy": (None, "PHARMACIE"),
    "video_games": (None, "JEUX VIDÉO", "JEUX RÉTRO", "ARCADE"),
    "games": (None, "JEUX"),
    "clothes": (None, "VINTAGE", "MODE", "VÊTEMENTS", "BOUTIQUE", "VESTIAIRE"),
    "hairdresser": (None, "COIFFURE", "SALON", "COIFFEUR"),
    "shoes": (None, "CHAUSSURES"),
    "interior_decoration": (None, "DÉCORATION", "MAISON"),
    "furniture": (None, "MEUBLES", "MOBILIER"),
    "carpenter": (None, "ÉBÉNISTE"),
    "tailor": (None, "COUTURE", "RETOUCHES"),
    "gallery": (None, "GALERIE", "GALERIE D’ART"),
    "art": (None, "ATELIER"),
    "jewelry": (None, "BIJOUX"),
    "optician": (None, "OPTIQUE"),
    "locksmith": (None, "SERRURERIE"),
    "bicycle": (None, "CYCLES"),
    "photo": (None, "PHOTO"),
    "leather": (None, "CUIR"),
    "theatre": (None, "THÉÂTRE"),
    "nightclub": (None, "CLUB"),
    "fabric": (None, "TISSUS"),
    "music": (None, "DISQUES"),
    "tobacco": (None, "TABAC"),
    "record": (None, "DISQUES"),
    "laundry": (None, "LAVERIE"),
    "dry_cleaning": (None, "PRESSING"),
    "chocolate": (2, "CHOCOLATIER"),
    "kiosk": (None, "KIOSQUE"),
    "beauty": (None, "BEAUTÉ"),
    "hotel": (None, "HÔTEL"),
    "post_office": (None, "POSTE"),
    "seafood": (1, "POISSONNERIE"),
}
# Timber trim and cloth are independent. Saturation is intentionally lower on the wood.
PAIRS = [
    ((44, 65, 58), (141, 48, 42)),
    ((44, 66, 79), (32, 76, 108)),
    ((112, 39, 34), (169, 43, 32)),
    ((54, 59, 57), (174, 137, 79)),
    ((56, 86, 83), (207, 186, 141)),
    ((86, 53, 43), (157, 96, 59)),
    ((110, 59, 66), (137, 46, 71)),
    ((38, 83, 56), (45, 108, 71)),
    ((54, 51, 48), (60, 55, 47)),
    ((102, 78, 58), (196, 169, 121)),
    ((74, 85, 96), (55, 68, 88)),
    ((55, 75, 104), (109, 36, 39)),
    ((123, 119, 107), (155, 144, 122)),
    ((121, 86, 58), (75, 106, 108)),
    ((52, 70, 75), (180, 62, 35)),
]
SIGNATURE = {
    "Café Charbon": ("CAFÉ CHARBON", (83, 44, 32), (154, 24, 58)),
    "Le Café des Anges": ("CAFÉ DES ANGES", (39, 99, 104), (207, 63, 38)),
    "Le Balajo": ("BALAJO", (55, 43, 40), (160, 38, 33)),
    "Nouveau Casino": ("NOUVEAU CASINO", (50, 48, 50), (88, 56, 47)),
    "Le Voltaire": ("LE VOLTAIRE", (57, 74, 68), (134, 37, 42)),
}
CAFES = {"cafe", "bar", "pub", "restaurant"}
SHADED = CAFES | {"pastry", "bakery", "greengrocer", "florist", "butcher", "ice_cream"}
PRIMARY = set(STREETS[:11])
LO, MED, HI = 164, 95, 52
GOLD = (49, (184, 143, 80))
BULB = (14, (157, 118, 71))
SHADE = (0, (46, 43, 38))
VARNISH = (48, (96, 64, 43))
LIT = (14, (162, 146, 117))


def livery(kind, name, seed):
    if name in SIGNATURE:
        return SIGNATURE[name]
    _, *titles = TRADES[kind]
    wood, cloth = PAIRS[seed % len(PAIRS)]
    if kind == "video_games":
        wood = (36, 61, 142) if seed % 2 else (149, 52, 43)
    if kind == "pharmacy":
        wood = (32, 102, 72)
    return titles[(seed // 23) % len(titles)], wood, cloth


def window(g, face, kind, seed, side, inner, outer, split):
    """Layer the display between the glass and joinery, in metres from the wall."""
    mid = side * (outer + inner) * 0.5
    width = outer - inner
    sample = (seed // 7 + side) % 5
    warm = (14, (107, 85, 61))
    pearl = (14, (118, 112, 98))
    ink = (0, (37, 39, 43))
    amber = (14, (119, 73, 34))
    teal = (14, (42, 75, 76))
    red = (14, (105, 47, 42))
    metal = (14, (73, 81, 85))
    cream = (14, (134, 117, 86))

    def rect(c, w, low, high, mat, depth=0.093, reach=HI):
        face(mid + c - w * 0.5, mid + c + w * 0.5, low, high, depth, mat, reach)

    def ellipse(c, h, a, b, depth, mat):
        # Clockwise in (left, up), like face(). Eight facets are sufficient
        # at the closest planned flyby and keep the near-only mesh small.
        pts = [
            (
                depth,
                mid + c + a * math.cos(i * math.pi / 4),
                h - b * math.sin(i * math.pi / 4),
            )
            for i in range(8)
        ]
        for i in range(1, 7):
            g.tri(pts[0], pts[i], pts[i + 1], mat, HI)

    if kind == "optician":
        # A pair of lit display cases, an oversize emblem on one side,
        # sunglasses in the other. The central transparent door stays clear.
        span = min(width * 0.79, 1.52)
        y = min(split - 0.61, 1.82)
        rect(0, span, 0.68, y, VARNISH, 0.080, MED)
        rect(0, span - 0.075, 0.72, y - 0.042, pearl if side < 0 else warm, 0.087, MED)
        rect(0, span - 0.066, y - 0.071, y - 0.042, LIT, 0.094, MED)
        rect(0, span + 0.066, 0.698, 0.759, GOLD, 0.099, MED)
        # Reversed layouts keep the optical emblems on alternate sides
        # of the entrances. Separate frame, bridge and glass depths.
        if side == (1 if seed % 2 else -1):
            h = (y + 0.78) * 0.5
            rect(0, span * 0.175, h + 0.017, h + 0.059, ink, 0.090)
            for k in (-1, 1):
                c = k * span * 0.204
                ellipse(c, h, span * 0.182, 0.159, 0.096, ink)
                ellipse(c, h, span * 0.151, 0.129, 0.103, teal if seed % 3 else metal)
                rect(c + 0.051, 0.085, h + 0.047, h + 0.066, cream, 0.110)
            rect(0, span * 0.451, 0.866, 0.892, metal, 0.094)
            return
        for row in range(2):
            h = 0.938 + row * (y - 0.88) * 0.545
            rect(0, span - 0.078, h - 0.116, h - 0.094, metal, 0.095)
            for column in (-1, 1):
                c = column * span * 0.219
                tint = (ink, teal, red, ink, metal)[(row + sample + column) % 5]
                rect(c, 0.116, h + 0.006, h + 0.026, ink, 0.091)
                for k in (-1, 1):
                    lens = c + 0.104 * k
                    ellipse(lens, h, 0.094, 0.069, 0.096, tint)
                    if row:
                        ellipse(lens, h, 0.073, 0.051, 0.103, pearl)
                    rect(lens + 0.022, 0.04, h + 0.019, h + 0.032, cream, 0.110)
    elif kind == "cheese":
        rect(0, width * 0.91, 0.38, 0.99, VARNISH, 0.082, MED)
        rect(0, width * 0.82, 0.51, 0.86, (14, (61, 42, 26)), 0.089, MED)
        for j in range(2):
            y = 0.99 + j * 0.392
            rect(0, width * 0.91, y - 0.045, y, cream, 0.086, MED)
            for i in range(3):
                c = (i - 1) * width * 0.267
                rind = (amber, warm, cream, red, pearl)[(i + j + sample) % 5]
                if (i + j + sample) % 3:
                    for k in range(2):
                        radius = 0.118 + 0.019 * ((sample + i + k) % 3)
                        h = y + 0.079 + k * 0.137
                        rect(c, 2 * radius, h - 0.071, h + 0.055, rind, 0.094)
                        ellipse(c, h + 0.055, radius, 0.034, 0.101, cream)
                else:
                    ellipse(c, y + 0.144, 0.149, 0.144, 0.094, rind)
                    ellipse(c, y + 0.144, 0.126, 0.121, 0.100, cream)
                    for dx, dy in ((0.058, 0.151), (-0.045, 0.187), (-0.019, 0.098)):
                        ellipse(c + dx, y + dy, 0.019, 0.016, 0.107, amber)
                rect(c + 0.038, 0.102, y - 0.015, y + 0.054, pearl, 0.116)
    elif kind in {"wine", "alcohol", "bar"}:
        # Keep the timber counter and carve out two illuminated back bars.
        rect(0, width * 0.91, 0.37, 1.013, VARNISH, 0.082, MED)
        rect(0, width * 0.88, 1.013, 1.621, (14, (71, 44, 28)), 0.080, MED)
        rect(0, width * 0.93, 0.974, 1.016, GOLD, 0.095, MED)
        rect(0, width * 0.82, 1.591, 1.618, warm, 0.090, MED)
        # Three taps and a brass rail on the bar side.
        if side > 0 and kind == "bar":
            rect(0, 0.471, 1.026, 1.103, GOLD, 0.121)
            for j in (-1, 0, 1):
                rect(0.151 * j, 0.052, 1.081, 1.279, GOLD, 0.116)
                ellipse(0.151 * j, 1.29, 0.049, 0.049, 0.122, cream)
        for j in range(6):
            c = width * (j - 2.5) * 0.136
            h = 1.214 + 0.035 * ((sample * side + j * 7) % 5)
            cork = (teal, ink, red, ink, amber)[(sample + j) % 5]
            rect(c, 0.106, 1.014, h, cork)
            rect(c, 0.041, h, h + 0.101, cork)
            rect(c, 0.084, 1.081, 1.154, cream if j % 3 else red, 0.101)
    elif kind in {"clothes", "tailor", "fabric", "leather", "dry_cleaning"}:
        rect(0, width * 0.90, 1.765, 1.796, GOLD, 0.090, MED)
        for j in (-1, 0, 1):
            c = j * width * 0.277
            dress = (red, pearl, teal, warm, metal)[(sample + j) % 5]
            rect(c, 0.021, 1.628, 1.773, ink, 0.083)

            # Draped shoulders and a flared hem on the brass rail.
            def cut(h1, h2, w1, w2, c=c, dress=dress):
                g.quad(
                    (0.093, mid + c + w1, h1),
                    (0.093, mid + c - w1, h1),
                    (0.093, mid + c - w2, h2),
                    (0.093, mid + c + w2, h2),
                    dress,
                    HI,
                )

            cut(1.472, 1.641, 0.151, 0.049)
            cut(0.948 + 0.038 * ((j + sample) % 4), 1.472, 0.149, 0.098)
    elif kind in {"hairdresser", "beauty"}:
        rect(0, 0.61, 0.983, 1.851, GOLD, 0.082, MED)
        rect(0, 0.551, 1.01, 1.822, metal, 0.089, MED)
        rect(0, 0.765, 0.977, 1.017, VARNISH, 0.095, MED)
        rect(0, 0.095, 0.56, 0.854, ink)
        rect(0, 0.464, 0.721, 0.975, red if seed % 3 else teal, 0.101)
        rect(0, 0.549, 0.746, 0.797, ink, 0.109)
    elif kind == "laundry":
        rect(0, 0.685, 0.415, 1.418, pearl, 0.081, MED)
        rect(0, 0.516, 1.223, 1.295, metal, 0.093)
        ellipse(0, 0.869, 0.248, 0.248, 0.093, ink)
        ellipse(0, 0.869, 0.192, 0.192, 0.1, teal)
    elif kind in {
        "games",
        "video_games",
        "pharmacy",
        "record",
        "music",
        "gallery",
        "art",
        "photo",
        "theatre",
        "nightclub",
        "cinema",
    }:
        # Artwork and boxed goods, staggered sizes and independent palettes.
        tones = (
            (teal, pearl, metal, cream, teal)
            if kind == "pharmacy"
            else (red, teal, warm, metal, amber)
        )
        for j in (-1, 0, 1):
            c = j * width * 0.289
            top = 1.52 - 0.096 * ((j + sample) % 3)
            rect(c, width * 0.241, 0.827, top, tones[(j + sample) % 5], 0.087, MED)
            rect(c, width * 0.182, top - 0.119, top - 0.066, cream, 0.095)
            rect(c, width * 0.093, 0.891, 0.941, ink, 0.095)


def facade(g, w, h, foot, kind, name, seed, canopy, finish=None):
    title, wood, cloth = finish or livery(kind, name, seed)
    paint = (48, wood)
    grain = (48, tuple(min(244, int(v * 1.14) + 7) for v in wood))
    r = w * 0.5
    split = h - 0.53
    room = TRADES[kind][0]
    if name == "Café Charbon":
        room = 0
    elif title == "LE TROQUET":
        room = None

    def face(lo, hi, b, t, x, mat, reach=LO):
        g.quad(
            (x, hi, b),
            (x, lo, b),
            (x, lo, t),
            (x, hi, t),
            mat,
            reach,
            uv=((0, 1), (1, 1), (1, 0), (0, 0)),
        )

    # The return of the kickboard extends into the wall and below the lower
    # of the two kerb heights. The fascia and display remain perfectly level.
    g.box(-0.034, -r, 0.092, r, foot, 0.32, paint, LO)
    g.box(-0.028, -r, 0.161, r, split, h, paint, LO, bottom=True)
    g.box(
        0.042,
        -r - 0.022,
        0.224,
        r + 0.022,
        h - 0.026,
        h + 0.054,
        grain,
        MED,
        bottom=True,
    )
    panels = 1 if w < 7.15 else 2
    for j in range(panels):
        lo = -r + j * w / panels
        hi = lo + w / panels
        mat = (
            (45, (60, 77, 82), 8 * room + ((seed + j) % 8))
            if room is not None
            else (34, (104, 119, 124), 4)
        )
        face(lo, hi, 0.303, split, 0.073, mat)
    for k in (-r + 0.063, r - 0.063):
        g.box(-0.022, k - 0.064, 0.158, k + 0.064, 0.3, split, paint, LO)
        if w > 4.5:
            face(k - 0.007, k + 0.007, 0.38, split - 0.05, 0.165, GOLD, HI)
    door = 0.485 if w > 4.2 else 0.419
    for k in (-door, door):
        g.box(0.063, k - 0.035, 0.13, k + 0.035, 0.29, split, paint, MED)
        face(k - 0.011, k + 0.011, 0.76, 1.14, 0.139, GOLD, HI)
    face(-door, door, foot, 0.31, 0.101, paint)
    face(-r + 0.032, r - 0.032, 0.324, 0.373, 0.108, grain, MED)
    face(-r + 0.057, r - 0.057, split - 0.294, split - 0.221, 0.095, paint, MED)
    if w > 6.48:
        for k in (-1, 1):
            t = k * r * 0.59
            g.box(0.065, t - 0.022, 0.108, t + 0.022, 0.313, split, grain, MED)
    if room is None:
        # Backlit timber-and-glass doors. A pair of interior lamps gives a
        # low-contrast highlight without covering the animated shop atlas.
        for k in (-1, 1):
            t = r * k * 0.59
            face(t - 0.12, t + 0.12, split - 0.434, split - 0.390, 0.087, BULB, MED)
            face(t - 0.008, t + 0.008, split - 0.390, split - 0.280, 0.087, SHADE, HI)
            window(g, face, kind, seed, k, door + 0.09, r - 0.17, split)
        face(-r + 0.078, r - 0.078, 0.77, 0.803, 0.096, VARNISH, MED)
    else:
        face(-r + 0.024, r - 0.024, 0.345, 0.359, 0.116, GOLD, HI)
    face(-r + 0.05, r - 0.05, h - 0.050, h - 0.036, 0.169, GOLD, MED)
    face(-r + 0.05, r - 0.05, split + 0.023, split + 0.037, 0.169, GOLD, MED)
    assert all(c in TYPE or c == " " for c in title), title
    _letters(
        g,
        title,
        0.177,
        0,
        split + 0.241,
        w * 0.84,
        0.058 if any(c in "ÊÉÛÈÂÔ" for c in title) else 0.065,
        MED,
        LIT,
    )
    if canopy:
        lip = max(2.24, split - 0.354)
        top = split + 0.029
        # Avoid tagged canvas for solid-color landmarks.
        fabric = (
            (47, cloth, seed % 8)
            if not finish and seed % 5 == 1 and name not in SIGNATURE
            else (0, cloth)
        )
        v = r - 0.09
        g.quad(
            (0.164, -v, top),
            (0.164, v, top),
            (canopy, v, lip),
            (canopy, -v, lip),
            fabric,
            LO,
            uv=((0, 0), (1, 0), (1, 0.79), (0, 0.79)),
        )
        face(-v, v, lip - 0.156, lip, canopy, fabric)
        face(-v, v, lip - 0.140, lip - 0.117, canopy + 0.009, MILK, MED)
        for k in (v - 0.04, -v + 0.04):
            g.beam(
                (0.13, k, lip - 0.23), (canopy - 0.04, k, lip - 0.03), 0.033, IRON, MED
            )
        g.beam(
            (canopy - 0.019, -v, lip - 0.024),
            (canopy - 0.019, v, lip - 0.024),
            0.040,
            IRON,
            HI,
        )
    if kind == "pharmacy":
        x, y, v = 0.81, split + 0.08, r - 0.205
        g.box(0.11, v - 0.02, x, v + 0.02, y - 0.023, y + 0.023, IRON, MED)
        for d, e in ((0.33, 0.105), (0.105, 0.33)):
            g.box(
                x - d,
                v - 0.061 - d * 0.03,
                x + d,
                v + 0.061 + d * 0.03,
                y - e,
                y + e,
                (14, (44, 163, 81)),
                LO,
                bottom=True,
            )
    if name == "Café Charbon":
        # Brass finials and suspended lamps above the wall lettering.
        for v in np.linspace(-r + 0.18, r - 0.18, 5):
            g.beam((0.071, v, h + 0.117), (0.396, v, h + 0.117), 0.032, IRON, MED)
            g.post((0.356, v), 0.069, h + 0.045, h + 0.103, BULB, MED, 6)
            g.post((0.356, v), 0.089, h + 0.100, h + 0.139, IRON, MED, 6)
    return title, paint


def offer(m, p, kind, name, seed):
    # Assign to a visible span once. Lateral distance keeps the signs on
    # the correct side at a junction and avoids projection around corners.
    pt = s.Point(p)
    choices = []
    for f in m.frontage.query(pt, predicate="dwithin", distance=9.0):
        a, b, t, u, r = m.faces[f]
        length = math.dist(a, b)
        station = (p - a) @ t
        d = (p - a) @ u
        if d > 1.3 or station < -0.7 or station > length + 0.7:
            continue
        score = abs(d) + 0.58 * (max(0, 1.6 - station) + max(0, station - length + 1.6))
        choices.append((score, f, station))
    if not choices:
        return
    score, f, station = min(choices)
    a, b, t, u, r = m.faces[f]
    sort = (
        0
        if name in SIGNATURE
        else 1
        if kind == "video_games"
        else 2
        if r["nom"] in PRIMARY
        else 3
    )
    return (sort, score, seed, f, station, kind, name)


def shops(m, folder, catalog, artisan=None):
    potential = [
        offer(m, p, k, n, i) for p, k, n, i in m.entries if k in TRADES and within(p)
    ]
    chosen = []
    taken = []
    for sort, score, seed, f, station, kind, name in sorted(
        row for row in potential if row
    ):
        a, b, t, u, r = m.faces[f]
        L = math.dist(a, b)
        if L < 4.2 or abs(r["h0"] - r["h1"]) / L > 0.075:
            continue
        if sort > 2 and seed % 100 > 55:
            continue
        if sort == 2 and seed % 100 > 86 and kind not in CAFES:
            continue
        w = min(L - 0.52, 4.14 + 0.27 * ((seed >> 3) % 10))
        if sort == 0:
            w = min(L - 0.44, 8.52)
        if name == "Café Charbon":
            w = L - 0.487
        if artisan and name == "Chez Paul" and seed == 1668659716:
            w = min(8.42, L - 0.52)
        margin = w * 0.5 + 0.243
        ctr = np.clip(station, margin, L - margin)
        p = a + t * ctr
        # Test the same packed ground under both jambs and the entrance.
        bottom = np.array(
            [m.ground.height(*(p + t * j + u * 0.21)) for j in (-w * 0.5, 0, w * 0.5)]
        )
        if np.ptp(bottom) > 0.36 or bottom.min() < 0.15:
            continue
        y = bottom.max()
        foot = bottom.min() - y - 0.139
        step = (r["haut"] - r["base"]) / r["etages"]
        next_sill = r["base"] + 1.14 * step - y
        h = np.clip(next_sill - 0.111, 2.875, 3.415)
        if next_sill < 2.66 and sort != 0:
            continue
        if r["haut"] - y < h + 0.263:
            continue
        if name == "Café Charbon":
            h = 3.45
        if name == "Le Café des Anges":
            h = 3.365

        def footprint(d, p=p, u=u, t=t, w=w):
            return s.Polygon(
                [
                    p + u * v + t * x
                    for v, x in (
                        (0.038, -w * 0.5),
                        (0.038, w * 0.5),
                        (d, w * 0.5),
                        (d, -w * 0.5),
                    )
                ]
            )

        gap = m.distance(p + t * np.linspace(-w * 0.5, w * 0.5, 7)[:, None])
        if gap.max() > 0.18 and sort > 1:
            continue
        awning = (kind in SHADED or sort == 0) and (seed % 10 >= 3 or sort == 0)
        dep = min(1.63 if sort == 0 else 0.97 + 0.14 * (seed % 4), -gap.max() - 0.27)
        if dep < 0.63 or not awning:
            dep = 0.0
        for depth in [dep, 0.0] if dep else [0.0]:
            shape = footprint(max(depth, 1.22 if kind == "pharmacy" else 0.23))
            if m.occupied(shape, True) or any(
                s.distance(shape, q) < 0.18
                for x, z, q in taken
                if abs(x - p[0]) < 15 and abs(z - p[1]) < 15
            ):
                continue
            break
        else:
            continue
        if sort == 0:
            print("Signature", f, name, p, y, depth)
        g = Mesh(lambda x: x)
        if artisan and artisan.applies(r["nom"], p):
            title, paint = artisan.fit(g, w, h, foot, kind, name, seed, depth, r["nom"])
        else:
            title, paint = facade(g, w, h, foot, kind, name, seed, depth)
        catalog.add(g, p, u, -t, y, r["nom"], seed, title)
        terrace = False
        if (
            kind in CAFES
            and depth >= 1.15
            and gap.max() < -2.62
            and (seed % 4 or sort == 0)
            and w > 4.58
        ):
            for side in (-1, 1):
                room = w * 0.5 - 0.76
                if room < 1.53:
                    continue
                center = side * (0.66 + 0.5 * room)
                # Feet use a local terrace datum. Every ground-facing leg is
                # extended down into the actual surface by catalog.add().
                at = p + u * 0.93 - t * center
                base = m.ground.height(*at)
                ends = [
                    m.ground.height(*(at + t * i + u * j))
                    for i in (-0.81, 0.81)
                    for j in (-0.35, 0.35)
                ]
                if max(ends) - min(ends) > 0.084:
                    continue
                furniture = Mesh(lambda x: x)
                _bistrot(furniture, seed + side, -0.773, 0.773, 1.423, paint)
                catalog.add(
                    furniture,
                    p - t * center,
                    u,
                    -t,
                    base,
                    r["nom"],
                    seed,
                    "table",
                    seat=True,
                )
                terrace = True
        chosen.append(
            [r["nom"], int(seed), kind, title, *p, y, w, round(depth, 2), int(terrace)]
        )
        taken.append((*p, shape))
    return chosen, taken
