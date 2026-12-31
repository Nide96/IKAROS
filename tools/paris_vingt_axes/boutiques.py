"""Specific timber paints and awnings used along the local shopping streets."""

import shops
from paris_douze_axes import boutiques

BARS = {
    "La Laverie": ("LA LAVERIE", (36, 54, 53), (84, 182, 183)),
    "Aux Folies": ("AUX FOLIES", (99, 32, 34), (149, 37, 46)),
    "La Vielleuse": ("LA VIELLEUSE", (54, 59, 52), (144, 43, 36)),
    "Le Relais de Belleville": ("RELAIS DE BELLEVILLE", (55, 60, 53), (168, 42, 44)),
    "Le Relais des Pyrénées": ("RELAIS DES PYRÉNÉES", (63, 54, 44), (95, 98, 79)),
    "Moncœur Belleville": ("MONCOEUR BELLEVILLE", (39, 62, 71), (87, 118, 112)),
    "Les Pères Populaires": ("PÈRES POPULAIRES", (89, 42, 43), (136, 58, 52)),
    "La Pétanque": ("LA PÉTANQUE", (39, 63, 60), (38, 89, 79)),
    "Micro-brasserie Balthazar": ("BALTHAZAR", (52, 70, 79), (180, 62, 36)),
    "Lou Pascalou": ("LOU PASCALOU", (109, 63, 51), (161, 41, 47)),
    "Les Triplettes de Belleville": ("LES TRIPLETTES", (38, 61, 58), (52, 85, 82)),
    "Le Ménil": ("LE MÉNIL", (45, 50, 59), (177, 144, 103)),
    "Le Re-Montant": ("LE RE MONTANT", (90, 43, 42), (154, 43, 35)),
    "Quartier Rouge": ("QUARTIER ROUGE", (91, 47, 45), (155, 37, 48)),
    "88 Menilmontant": ("MÉNILMONTANT", (48, 69, 61), (61, 96, 93)),
    "Le Petit Balcon": ("LE PETIT BALCON", (63, 55, 52), (127, 45, 53)),
    "La Bellevilloise": ("LA BELLEVILLOISE", (79, 74, 69), (154, 47, 42)),
    "La Maroquinerie": ("LA MAROQUINERIE", (58, 68, 61), (74, 89, 77)),
    "Le Buzenval": ("LE BUZENVAL", (86, 43, 49), (137, 36, 43)),
    "Le Toit": ("LE TOIT", (60, 71, 74), (50, 77, 90)),
    "L'Abribus Café": ("ABRIBUS CAFÉ", (78, 59, 46), (157, 38, 38)),
    "Les Cascades": ("LES CASCADES", (41, 53, 49), (42, 80, 68)),
    "Bistrot littéraire Les Cascades": ("LES CASCADES", (41, 53, 49), (42, 80, 68)),
    "La Commune": ("LA COMMUNE", (36, 56, 71), (57, 78, 96)),
    "Le Baratin": ("LE BARATIN", (44, 58, 62), (81, 110, 108)),
}


def configure():
    boutiques.configure()
    shops.SIGNATURE.clear()
    shops.SIGNATURE.update(BARS)
    shops.PRIMARY.update(
        (
            "Rue de Belleville",
            "Rue de la Bidassoa",
            "Rue d'Avron",
            "Rue Orfila",
            "Rue Boyer",
            "Rue des Envierges",
            "Rue des Cascades",
            "Rue des Haies",
        )
    )
    for title, _, _ in BARS.values():
        assert all(c in shops.TYPE or c == " " for c in title), title


def corners(m):
    """Use the Belleville return at Aux Folies and the Boyer entrance."""
    import numpy as np
    import shapely as s

    # This wall faces the north street. At the corner the automatic nearest
    # axis is rue Dénoyez. Read the actual adjacent wall from the map.
    wall = m.walls.geometries[m.walls.nearest(s.Point(6477.87, -1664.25))]
    a, b = np.array(wall.coords)
    assert (
        np.linalg.norm(a - [6482.955, -1666.325]) < 0.01
        and np.linalg.norm(b - [6472.79, -1662.19]) < 0.01
    )
    t = (b - a) / np.linalg.norm(b - a)
    u = t[::-1] * [-1, 1]
    f = m.frontage.nearest(s.Point(6483.835, -1663.856))
    r = m.faces[f][-1].copy()
    r.update(
        nom="Rue de Belleville",
        x0=a[0],
        x1=b[0],
        z0=a[1],
        z1=b[1],
        nx=u[0],
        nz=u[1],
        h0=m.ground.height(*(a + u * 0.36)),
        h1=m.ground.height(*(b + u * 0.36)),
    )
    m.faces.append((a, b, t, u, r))
    m.frontage = s.STRtree([s.LineString([a, b]) for a, b, *_ in m.faces])
    # The marker falls at the seam of two facades on Boyer. Snap to the
    # northern return to avoid the steep entrance threshold to the south.
    m.entries = [
        ([7510.63, -1231.37], "theatre", n, i) if i == 12748236399 else (p, k, n, i)
        for p, k, n, i in m.entries
    ]


def laverie(m, chosen, taken, c):
    """The steep corner at Sorbier has an independent stepped base."""
    import shapely as s
    from paris_halles_mesh import Mesh

    seed = 1750728908
    pos, kind, name, _ = next(row for row in m.entries if row[-1] == seed)
    assert name == "La Laverie" and not any(row[1] == seed for row in chosen)
    _, _, _, f, _, _, _ = shops.offer(m, pos, kind, name, seed)
    _a, b, t, u, r = m.faces[f]
    p = b - 2.51 * t
    w, depth = 4.52, 1.43
    corners = [
        p + t * i + u * j
        for i, j in [(-w / 2, 0.038), (w / 2, 0.038), (w / 2, depth), (-w / 2, depth)]
    ]
    footprint = s.Polygon(corners)
    assert not m.occupied(footprint, True) and max(m.distance(corners)) < -0.4
    assert not any(s.distance(footprint, q) < 0.18 for x, z, q in taken)
    heights = [m.ground.height(*(p + t * k + u * 0.21)) for k in (-w / 2, 0, w / 2)]
    y = heights[1] + 0.117
    assert max(heights) - y < 0.238 and y - min(heights) < 0.47
    g = Mesh(lambda x: x)
    title, _paint = shops.facade(
        g, w, 3.396, min(heights) - y - 0.14, kind, name, seed, depth
    )
    # Two tread levels. The middle of the opening is 12 cm above grade.
    g.box(0.105, -0.59, 0.48, 0.59, -0.267, 0.012, (8, (133, 128, 121)), 52)
    g.box(0.104, -0.63, 0.69, 0.63, -0.302, -0.063, (8, (153, 146, 131)), 52)
    for k in [-1, 1]:
        g.box(
            0.147,
            k * 1.52 - 0.112,
            0.232,
            k * 1.52 + 0.112,
            2.38,
            2.49,
            (14, (181, 134, 85)),
            52,
            bottom=True,
        )
    c.add(g, p, u, -t, y, r["nom"], seed, title)
    chosen.append([r["nom"], seed, kind, title, *p, y, w, depth, 0])
    taken.append((*p, footprint))
