"""XII window displays. Inherit the street joinery, handles and glazing of XI."""

import math

import shops

HI, MED, LO = shops.HI, shops.MED, shops.LO
ORDINARY = shops.window
WOOD = shops.VARNISH
IRON = shops.IRON
DARK = (0, (34, 38, 44))
SILVER = (0, (124, 129, 130))
WARM = (14, (157, 118, 71))
PORCELAIN = (14, (127, 123, 107))
BLUE = (14, (43, 87, 129))
CYAN = (14, (46, 132, 167))

COMPUTERS = {"computer", "electronics", "electronics_repair", "mobile_phone"}
TRADES = {
    "computer": (
        None,
        "MICRO",
        "MICRO PC",
        "INFORMATIQUE",
        "PC GAMING",
        "COMPOSANTS",
        "ATELIER MICRO",
    ),
    "mobile_phone": (None, "MOBILES", "TÉLÉPHONIE"),
    "electronics_repair": (None, "RÉPARATION", "ATELIER PC", "DÉPANNAGE"),
    "electronics": (None, "CONNECTIQUE", "BATTERIES", "ÉLECTRONIQUE"),
    "coffee": (0, "CAFÉ", "TORRÉFACTION"),
    "dairy": (None, "CRÈMERIE"),
    "pharmacy": (None, "PHARMACIE"),
    "supermarket": (2, "SUPÉRETTE", "MARCHÉ"),
    "galley": (None, "ATELIER"),
    "joiner": (None, "MENUISERIE"),
    "kitchen": (None, "CUISINES"),
    "lighting": (None, "LUMINAIRES"),
    "musical_instrument": (None, "MUSIQUE"),
    "massage": (None, "SOINS", "INSTITUT"),
    "copyshop": (None, "IMPRIMERIE"),
    "shoemaker": (None, "CORDONNERIE"),
    "caterer": (1, "TRAITEUR"),
    "dressmaker": (None, "COUTURE"),
    "gift": (None, "CADEAUX"),
    "photographer": (None, "STUDIO PHOTO"),
    "tea": (0, "THÉS"),
    "bank": (None, "BANQUE"),
    "library": (4, "BIBLIOTHÈQUE"),
    "toys": (None, "JOUETS"),
    "travel_agency": (None, "VOYAGES"),
    "frame": (None, "ENCADREMENT"),
}
BRASSERIES = {
    "Aux Cadrans": ("AUX CADRANS", (49, 59, 58), (29, 77, 77)),
    "L'Européen": ("L’EUROPÉEN", (87, 43, 43), (151, 40, 47)),
    "Le Relais Diderot": ("LE RELAIS DIDEROT", (54, 61, 54), (160, 53, 45)),
    "La Mère Pouchet": ("LA MÈRE POUCHET", (43, 57, 51), (49, 90, 77)),
    "Café Aouba": ("CAFÉ AOUBA", (37, 53, 70), (44, 67, 84)),
    "Le Bistro d'Aligre": ("LE BISTRO D’ALIGRE", (78, 53, 45), (153, 46, 44)),
    "Paris Pêche": ("PARIS PÊCHE", (35, 68, 85), (49, 92, 118)),
    "Les Provinces": ("LES PROVINCES", (116, 43, 48), (156, 58, 50)),
    "La Cantine Diderot": ("LA CANTINE DIDEROT", (58, 57, 52), (86, 97, 76)),
    "Le Calbar": ("LE CALBAR", (47, 57, 58), (113, 58, 40)),
    "Le Rollin": ("LE ROLLIN", (53, 68, 58), (61, 98, 88)),
    "Le Quincy": ("LE QUINCY", (121, 71, 41), (150, 79, 61)),
    "Les Arcades": ("LES ARCADES", (68, 50, 45), (107, 43, 56)),
    "La Promenade": ("LA PROMENADE", (53, 73, 71), (39, 101, 96)),
    "Le Globe Diderot": ("LE GLOBE DIDEROT", (57, 48, 42), (164, 55, 42)),
    "Le Choubidou": ("LE CHOUBIDOU", (98, 54, 51), (148, 40, 41)),
}
WEAR = {
    "clothes",
    "fashion_accessories",
    "tailor",
    "dressmaker",
    "leather",
    "dry_cleaning",
}
COMPUTER_TITLES = {
    "PC Config": "PC CONFIG",
    "DIY Micro": "DIY MICRO",
    "Paris Encre": "PARIS ENCRE",
    "Montgallet Informatique": "MONTGALLET INFORMATIQUE",
    "Expert Micro Center": "EXPERT MICRO",
    "Wimotic": "WIMOTIC",
    "Sinatek": "SINATEK",
    "Infomax Paris": "INFOMAX",
    "PC Gaming": "PC GAMING",
    "Chrono atelier": "CHRONO ATELIER",
    "MicroShop": "MICROSHOP",
    "Montga Tech": "MONTGA TECH",
    "Atelier Montgallet": "ATELIER MONTGALLET",
    "Media Compustar": "MEDIA COMPUSTAR",
    "Batteries Montgallet": "BATTERIES MONTGALLET",
    "Easy Montgallet": "EASY MONTGALLET",
    "Montgallet One": "MONTGALLET ONE",
}
ORDINARY_LIVERY = shops.livery


def livery(kind, name, seed):
    if kind not in COMPUTERS:
        return ORDINARY_LIVERY(kind, name, seed)
    title = COMPUTER_TITLES.get(name, ORDINARY_LIVERY(kind, name, seed)[0])
    timber = (
        (44, 51, 61),
        (49, 64, 78),
        (43, 60, 101),
        (42, 43, 47),
        (102, 44, 41),
        (40, 53, 59),
    )[seed % 6]
    return title, timber, (47, 62, 70)


def display(g, face, kind, seed, side, inner, outer, split):
    """Cool-lit components on the left, demonstration PCs or phones on the right."""
    mid = side * (inner + outer) * 0.5
    width = outer - inner

    def panel(x, w, y, h, d, m, reach=HI):
        face(mid + x - w / 2, mid + x + w / 2, y, y + h, d, m, reach)

    if kind in COMPUTERS:
        panel(0, width * 0.93, 0.81, 0.98, 0.080, DARK, MED)
        panel(
            0, width * 0.95, 1.773, 0.027, 0.093, CYAN if seed % 3 else PORCELAIN, MED
        )
        if side == -1 or kind == "mobile_phone":
            # Phone docks and two shelves of memory, drives and cards.
            for j in range(3):
                y = 0.86 + j * 0.31
                panel(0, width * 0.94, y - 0.036, 0.034, 0.105, SILVER, MED)
                n = max(3, min(7, round(width / 0.29)))
                for i in range(n):
                    x = (i - (n - 1) * 0.5) * 0.84 * width / n
                    h = 0.195 + ((i * 3 + j + seed) % 4) * 0.022
                    tone = (
                        CYAN,
                        BLUE,
                        (14, (121, 66, 33)),
                        (14, (67, 101, 61)),
                        SILVER,
                        (14, (106, 44, 58)),
                    )[(i + j + seed) % 6]
                    w = min(0.254, 0.74 * width / n)
                    panel(x, w, y, h, 0.09, tone)
                    panel(x, w * 0.84, y + 0.027, h * 0.21, 0.099, PORCELAIN)
                    panel(x, w * 0.51, y + h * 0.54, h * 0.18, 0.099, DARK)
        else:
            # One desktop monitor and a tower, avoiding the central door.
            length = min(1.0, width * 0.50)
            center = -width * 0.136
            panel(center, 0.09, 0.866, 0.225, 0.086, SILVER)
            panel(center, 0.41, 0.854, 0.036, 0.091, SILVER)
            panel(center, length, 1.021, length * 0.60, 0.091, DARK, MED)
            panel(center, length * 0.94, 1.046, length * 0.54, 0.099, BLUE, MED)
            panel(
                center - length * 0.07, length * 0.66, 1.098, length * 0.19, 0.107, CYAN
            )
            panel(
                center - length * 0.12,
                length * 0.42,
                1.145,
                length * 0.018,
                0.114,
                PORCELAIN,
            )
            x = width * 0.299
            panel(x, width * 0.224, 0.852, 0.712, 0.093, SILVER, MED)
            panel(x, width * 0.212, 0.86, 0.682, 0.102, DARK, MED)
            panel(x, width * 0.19, 1.46, 0.03, 0.111, CYAN)
            for y in (1.016, 1.3):
                for i in range(8):
                    a = i * math.pi / 4
                    panel(
                        x + 0.092 * math.cos(a),
                        0.044,
                        y + 0.09 * math.sin(a) - 0.024,
                        0.048,
                        0.111,
                        CYAN,
                    )
        return
    if kind in {"hotel", "bank"}:
        # Drawn curtains at the sides of the brass vestibule.
        for sign in (-1, 1):
            panel(
                sign * width * 0.361,
                width * 0.17,
                0.357,
                split - 0.846,
                0.08,
                (14, (99, 70, 50)),
                MED,
            )
            for k in (-1, 0, 1):
                panel(
                    sign * width * 0.361 + k * 0.059 * width,
                    0.026,
                    0.376,
                    split - 0.880,
                    0.088,
                    (14, (122, 94, 71)),
                )
        panel(0, width * 0.52, 0.817, 0.113, 0.108, WOOD, MED)
        panel(0, 0.046, 0.928, 0.273, 0.096, shops.GOLD)
        panel(0, 0.347, 1.189, 0.216, 0.105, WARM, MED)
        return
    if kind in {
        "lighting",
        "interior_decoration",
        "kitchen",
        "furniture",
        "joiner",
        "shoemaker",
    }:
        for i in (-1, 0, 1):
            x = i * width * 0.267
            drop = 0.308 + 0.155 * ((seed + i) % 3)
            panel(x, 0.016, split - 0.28 - drop, drop, 0.083, DARK)
            panel(
                x,
                width * 0.194,
                split - 0.483 - drop,
                0.211,
                0.09,
                (WARM, BLUE, PORCELAIN)[(seed + i) % 3],
                MED,
            )
        panel(0, width * 0.64, 0.813, 0.076, 0.112, WOOD, MED)
        return
    if kind == "massage":
        kind = "beauty"
    if kind == "dairy":
        kind = "cheese"
    if kind in WEAR:
        kind = "clothes"
    if kind in {"photographer", "toys", "frame", "copyshop", "travel_agency", "gift"}:
        kind = "gallery"
    ORDINARY(g, face, kind, seed, side, inner, outer, split)


def configure():
    shops.TYPE.update(
        {
            "5": ("34 04 02 32 31 20 00",),
            "6": ("34 14 03 01 10 20 31 22 02",),
            "2": ("03 14 24 33 02 00 30",),
        }
    )
    shops.TYPE[chr(39)] = shops.TYPE["’"]
    shops.PRIMARY.update(shops.STREETS[:18])
    shops.SIGNATURE.clear()
    shops.SIGNATURE.update(BRASSERIES)
    shops.TRADES.update(TRADES)
    shops.TRADES["cafe"] = (
        0,
        "CAFÉ",
        "CAFÉ PARISIEN",
        "CAFÉ CRÈME",
        "BRASSERIE",
        "CAFÉ DU COIN",
    )
    shops.TRADES["restaurant"] = (
        1,
        "BISTROT",
        "RESTAURANT",
        "LA COCOTTE",
        "LA TABLE",
        "LA CANTINE",
        "LE PETIT ZINC",
    )
    shops.window = display
    shops.livery = livery
    for label in [
        *(w[0] for w in BRASSERIES.values()),
        *COMPUTER_TITLES.values(),
        *(name for values in TRADES.values() for name in values[1:]),
    ]:
        if not all(c in shops.TYPE or c == " " for c in label):
            raise ValueError(f"Unknown letter in {label}")
