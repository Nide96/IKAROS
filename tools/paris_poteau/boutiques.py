"""Shopfront palette on the northern slopes of Montmartre."""

import shops
from paris_douze_axes import boutiques

BARS = {
    "Café Victor": ("CAFÉ VICTOR", (47, 51, 53), (51, 82, 84)),
    "Au Rêve": ("AU RÊVE", (74, 62, 54), (155, 54, 49)),
    "Café Poteau": ("CAFÉ POTEAU", (45, 46, 49), (137, 36, 32)),
    "Café Lanni": ("CAFÉ LANNI", (52, 74, 71), (189, 151, 72)),
    "Boucherie Duhesme": ("BOUCHERIE DUHESME", (129, 36, 38), (183, 56, 59)),
    "Boucherie Pinon": ("PINON", (86, 41, 43), (168, 39, 45)),
    "Charcuterie de Montmartre": ("CHARCUTERIE", (108, 45, 46), (168, 38, 53)),
    "Au Bon Bœuf": ("AU BON BOEUF", (119, 47, 51), (160, 43, 51)),
    "Fromagerie Duhesme": ("FROMAGERIE", (43, 79, 63), (194, 173, 104)),
    "Les Halles de Montmartre": ("LES HALLES", (44, 83, 56), (145, 56, 37)),
    "Les pirates de Montmartre - La poissonnerie": (
        "LES PIRATES",
        (39, 75, 97),
        (41, 98, 134),
    ),
    "Le Cépage Montmartrois": ("LE CÉPAGE", (49, 61, 60), (132, 28, 40)),
    "Café d’Albert": ("CAFÉ D’ALBERT", (57, 54, 49), (133, 47, 47)),
    "Le Sarment de Montmartre": ("LE SARMENT", (70, 41, 50), (88, 39, 51)),
    "Le Grenier à Pain": ("LE GRENIER À PAIN", (72, 54, 47), (163, 101, 49)),
    "Nord-Sud": ("NORD SUD", (66, 57, 51), (158, 59, 48)),
    "Le Funambule": ("LE FUNAMBULE", (52, 51, 48), (157, 39, 56)),
    "Café Francœur": ("CAFÉ FRANCOEUR", (56, 53, 49), (154, 60, 54)),
    "Café Pimpin": ("CAFÉ PIMPIN", (48, 65, 57), (106, 130, 113)),
    "Les Innocents": ("LES INNOCENTS", (61, 57, 53), (83, 81, 69)),
    "Café Lomi": ("CAFÉ LOMI", (46, 56, 63), (53, 76, 89)),
    "Le Lamarck": ("LE LAMARCK", (42, 60, 60), (104, 40, 47)),
    "Chez Virginie": ("CHEZ VIRGINIE", (70, 55, 50), (144, 63, 45)),
    "La Cave Café": ("LA CAVE CAFÉ", (79, 46, 51), (106, 34, 41)),
    "Café de la Poste": ("CAFÉ DE LA POSTE", (54, 64, 59), (58, 93, 76)),
    "Francis Labutte": ("FRANCIS LABUTTE", (38, 45, 54), (37, 50, 71)),
    "Gana": ("GANA", (115, 73, 53), (159, 85, 49)),
    "Café de la Butte": ("CAFÉ DE LA BUTTE", (66, 70, 69), (163, 44, 55)),
    "Bistrot le Sainte-Isaure": ("SAINTE ISAURE", (88, 56, 49), (157, 52, 47)),
    "La fromagerie de Montmartre": ("FROMAGERIE", (66, 60, 53), (183, 137, 68)),
    "O Fleurs de Montmartre": ("FLEURS", (40, 73, 59), (42, 92, 64)),
}


def configure():
    boutiques.configure()
    shops.TYPE["Ÿ"] = (*shops.TYPE["Y"], "05 06", "35 36")
    shops.TYPE["Œ"] = ("34 14 03 01 10 30", "24 20", "22 32")
    shops.TYPE["À"] = (*shops.TYPE["A"], "06 15")
    shops.SIGNATURE.clear()
    shops.SIGNATURE.update(BARS)
    shops.SHADED = shops.SHADED | {"seafood", "cheese", "deli", "caterer", "wine"}
    for title, _, _ in BARS.values():
        assert all(c in shops.TYPE or c == " " for c in title), title
