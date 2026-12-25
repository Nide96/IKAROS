"""Street-level details on the existing Marais walls and the final ground."""
import hashlib
from itertools import pairwise

import numpy as np
from paris_cite_letters import GLYPHS
from paris_halles import nearby
from paris_halles_mesh import CLOSE, IRON, IVORY, STONE, TRIM, WOOD, Mesh

BRASS = (49, (201, 157, 88))
WICKER = (48, (169, 112, 62))
BLACK = (48, (36, 40, 37))
GREEN = (48, (26, 83, 61))
BLUE = (48, (34, 57, 78))
RED = (48, (114, 39, 39))
CREAM = (48, (218, 206, 170))
WHITE = (48, (236, 228, 202))
AMBER = (48, (225, 160, 45))
# The five shop-window interiors are part of the simulator's materials.
CAFE, KITCHEN, BAKERY, BOOKS = 0, 8, 16, 32
LETTERS = {
    **GLYPHS, "J": ("04 34 31 20 10 01",), "K": ("04 00", "34 02 30"), "’": ("14 03",),
    "À": (*GLYPHS["A"], "06 15"), "É": (*GLYPHS["E"], "15 26"),
    "È": (*GLYPHS["E"], "06 15"), "Ï": (*GLYPHS["I"], "05 06", "25 26"),
}


def sign(g, name, width, z, y, colour):
    """Thin strokes on painted fascia. Positive local X reads left to right."""
    scale = min(.061 if any(c in "ÀÉÈÏ" for c in name) else .081, width / (5 * len(name)))
    for i, letter in enumerate(name):
        if letter == " ":
            continue
        x = (i - len(name) * .5) * 5 + 1
        for line in LETTERS[letter]:
            path = np.array([(int(t[0])+x, int(t[1])-2) for t in line.split()]) * scale
            for a, b in pairwise(path):
                u = (b-a) / np.linalg.norm(b-a) * (.214 * scale)
                v = u[::-1] * [-1, 1]
                g.quad(*[(r, z, h+y) for r, h in (a-u-v, b+u-v, b+u+v, a-u+v)], colour, TRIM)


def shop(g, h, width, name, paint, interior, shade=None, depth=1.1, letters=IVORY):
    r = width * .5
    # Hinged centre door, stepped plinth and half-glazed transoms. Orient
    # the stock atlas bottom-to-top like storefront::paint in the renderer.
    g.quad((-r, .055, h+.25), (r, .055, h+.25), (r, .055, h+2.86), (-r, .055, h+2.86),
           (45, (59, 70, 76), interior), CLOSE, ((0, 1), (1, 1), (1, 0), (0, 0)))
    g.box(-r, -.035, r, .14, h-.24, h+.32, paint, CLOSE)
    g.box(-r, -.035, r, .2, h+2.83, h+3.51, paint, CLOSE, bottom=True)
    g.box(-r-.04, -.04, r+.04, .26, h+3.51, h+3.60, paint, CLOSE, bottom=True)
    g.box(-r, .20, r, .224, h+2.878, h+2.90, BRASS, TRIM)
    g.box(-r, .20, r, .224, h+3.451, h+3.47, BRASS, TRIM)
    sign(g, name, width-.41, .226, h+3.174, letters)
    for x in (-r+.086, -.65, .65, r-.086):
        g.box(x-.086, -.016, x+.086, .153, h+.32, h+2.83, paint, CLOSE)
        g.wall((x-.043, .162), (x-.028, .162), h+.39, h+2.77, BRASS, TRIM)
    for side in (-1, 1):
        x = side*.09
        g.box(x-.019, .064, x+.019, .14, h+.96, h+1.35, BRASS, TRIM, bottom=True)
    g.box(-r+.17, .055, r-.17, .12, h+2.19, h+2.25, paint, CLOSE, bottom=True)
    if shade is None:
        return
    # The apron never descends below 2.35 m. Open sides reveal a pair of
    # cantilever arms, without posts across the door or the takeaway line.
    r -= .1
    cloth = (47, shade[1], 0 if shade != CREAM else 1)
    g.quad((-r, depth, h+2.56), (r, depth, h+2.56), (r, .16, h+2.83),
           (-r, .16, h+2.83), cloth, CLOSE)
    g.wall((-r, depth), (r, depth), h+2.35, h+2.56, cloth, CLOSE)
    for side in (-1, 1):
        x = side * (r-.08)
        g.beam((x, .11, h+2.38), (x, depth-.02, h+2.526), .041, IRON, TRIM)
        g.beam((x, .11, h+2.76), (x, depth-.02, h+2.526), .039, IRON, TRIM)


def terrace(g, ground, count, colour):
    """Two bentwood chairs facing one another, round enamel top and central foot."""
    for x in (np.arange(count) - (count-1)*.5)*1.78:
        z = 1.28
        h = ground(x, z)
        g.post((x, z), .17, h-.05, h+.075, IRON, TRIM, 8)
        g.post((x, z), .046, h-.047, h+.70, IRON, CLOSE, 6)
        g.post((x, z), .32, h+.70, h+.759, BRASS, CLOSE, 10)
        g.post((x, z), .302, h+.759, h+.775, WHITE, TRIM, 10)
        for side in (-1, 1):
            u = x + side*.574
            base = ground(u, z)
            g.box(u-.193, z-.207, u+.193, z+.207, base+.405, base+.453, WICKER, CLOSE, bottom=True)
            for i in (-1, 1):
                for j in (-1, 1):
                    a, b = u+.168*i, z+.176*j
                    g.beam((a+.032*i, b+.025*j, base-.045), (a, b, base+.422), .035, WOOD, CLOSE)
                    if i == side:
                        g.beam((a, b, base+.42), (a+.051*side, b, base+.876), .033, WICKER, CLOSE)
            a = u+.212*side
            g.box(a-.022, z-.19, a+.022, z+.19, base+.667, base+.874, colour, CLOSE)
            for t in (.696, .762, .828):
                g.box(a-.026, z-.19, a+.026, z+.19, base+t, base+t+.019, CREAM, TRIM)
        # One saucer and demitasse per table.
        g.post((x+.1, z), .086, h+.776, h+.789, CREAM, TRIM, 8)
        g.post((x+.1, z), .051, h+.789, h+.866, WHITE, TRIM, 8)
        g.post((x+.1, z), .041, h+.866, h+.868, (0, (52, 33, 22)), TRIM, 8)


def cycle_stands(g, ground, count):
    for x in (np.arange(count) - (count-1)*.5)*.94:
        h = ground(x, 0)
        g.strips([(x, -.425, h-.08), (x, -.425, h+.677), (x, -.335, h+.77),
                  (x, .335, h+.77), (x, .425, h+.677), (x, .425, h-.08)], .044, IRON, CLOSE)
        for side in (-1, 1):
            g.post((x, side*.425), .066, h-.065, h+.066, IRON, TRIM, 6)


def separator(g, ground, length, crossed):
    # Paris cast-iron bollards, optionally joined with a Saint Andrew's cross.
    a, b = -length*.5, length*.5
    for x in (a, b):
        h = ground(x, 0.)
        g.post((x, 0.), .046, h-.05, h+.96, IRON, CLOSE, 6)
        g.post((x, 0.), .065, h+.877, h+.928, IRON, TRIM, 6)
        g.post((x, 0.), .059, h+.96, h+1.04, IRON, TRIM, 8)
    if crossed:
        for i, j in [(.21, .21), (.87, .87), (.21, .87), (.87, .21)]:
            z = .011 if i < j else -.011
            g.beam((a, z, ground(a, 0)+i), (b, z, ground(b, 0)+j), .048 if i == j else .032, IRON, CLOSE)


def bench(g, ground, back=False):
    h = ground(0., 0.)
    for x in (-.68, .68):
        g.box(x-.09, -.242, x+.09, .242, h-.065, h+.403, STONE, CLOSE)
    for j in range(5):
        z = (j-2)*.116
        g.box(-.98, z-.051, .98, z+.051, h+.403, h+.465, WOOD, CLOSE, bottom=True)
        for x in (-.68, .68):
            g.post((x, z), .016, h+.465, h+.471, IRON, TRIM, 6)
    if back:
        for x in (-.68, .68):
            g.beam((x, .223, h+.38), (x, .282, h+.922), .044, IRON, CLOSE)
        for j in range(3):
            z = .205 + j*.014
            g.box(-.98, z-.026, .98, z+.026, h+.58+j*.117, h+.68+j*.117, WOOD, CLOSE, bottom=True)


def round_seat(g, ground):
    """Radial timber slats around the retained tree, with open space for the trunk."""
    h = ground(1.34, 0.) + .42
    for i in range(56):
        theta = 2*np.pi*i/56
        x, z = np.cos(theta), np.sin(theta)
        u = np.array([x, z])
        v = np.array([-z, x])
        g.solid([1.13*u-.057*v, 1.65*u-.085*v, 1.65*u+.085*v, 1.13*u+.057*v],
                h-.062, h, WOOD if i % 4 else WICKER, CLOSE, bottom=True)
        if i % 7 == 0:
            p = 1.39*u
            g.post(p, .074, ground(*p)-.08, h-.06, IRON, CLOSE, 6)
            g.beam((1.17*x, 1.17*z, h-.093), (1.60*x, 1.60*z, h-.093), .073, IRON, CLOSE)
        for radius in (1.20, 1.56):
            a, b = radius*u-.057*radius*v, radius*u+.057*radius*v
            g.beam((*a, h-.092), (*b, h-.092), .075, IRON, TRIM)


def retire_awnings(source, patch):
    # Each generic IKS awning has its canopy and valance in separate
    # blocks. Only retire the eleven canopies crossing new storefronts.
    # Keep every other triangle in the same block in its original order.
    pairs = {
        9812: ("ac28da2256b3320e", "8b310b0e1e5cfe60", (4,)),
        9851: ("10f63529e2dba71d", "200ce1754edffca4", (4, 8)),
        9885: ("6da92eacdc9e0b97", "61b0f017e974626d", (4,)),
        9888: ("b107ff68e46c2eac", "2ffea88f99491197", (2,)),
        9926: ("87a2ae22fc99224a", "72bab030fa0bb421", (6, 12)),
        9927: ("6a2a0772ba5985bb", "8be123b08ab8dfb7", (2, 4, 18)),
        9928: ("ea2adfb67758f9ce", "c510b41f0e0f9c13", (0,)),
    }
    cuts = {}
    for i, (top, apron, starts) in pairs.items():
        cuts[i] = top, starts
        cuts[i+2162] = apron, starts
    for i, layer, detail, size, _, mesh in nearby(source, (4930, -728, 5390, 130), include_relief=False):
        if i not in cuts:
            continue
        digest, starts = cuts.pop(i)
        if layer != 2 or detail or not hashlib.sha256(mesh).hexdigest().startswith(digest):
            raise ValueError(f"Changed source awning block {i}")
        keep = np.ones(len(mesh), bool)
        for first in starts:
            keep[first:first+2] = False
        if not (mesh["id"][~keep] == 28).all():
            raise ValueError(f"Unexpected material in awning block {i}")
        patch.replace(i, len(mesh), size, layer, 0, mesh[keep])
    if cuts or {i for i, _, _ in patch.empty} != {9928, 12090}:
        raise ValueError("Unexpected Marais awning slots")


def furniture(plan, ground, patch):
    from paris_maraisrues import frame

    groups = [Mesh(np.asarray) for _ in range(9)]

    def place(group, c, axes, build, *args):
        model = Mesh(lambda p: c + p @ axes)
        build(model, lambda x, z: ground(*model.to_world(np.array([x, z]))), *args)
        for reach, faces in model.batches.items():
            for points, *data in faces:
                p = np.array(points, float)
                p[:, :2] = model.to_world(p[:, :2])
                groups[group].batches[reach].append((p, *data))

    def front(group, a, b, station, width, name, paint, kind, shade=None, tables=0, letters=IVORY):
        # Wall endpoints from the current IKH/IKS building mesh. A store can
        # only occupy a subsegment of a continuous, street-facing wall.
        u = np.subtract(b, a)
        length = np.linalg.norm(u)
        if station < width*.5 or station + width*.5 > length or tables * 1.78 > width:
            raise ValueError(f"{name} exceeds supporting wall")
        u /= length
        axes = np.array([u, u[::-1]*[-1, 1]])
        c = a + station*u

        def build(g, base):
            heights = [base(x, 0) for x in np.linspace(-width*.5, width*.5, int(width*2)+2)]
            low, high = min(heights), max(heights)
            if high-low > .39:
                raise ValueError(f"{name} needs a stepped plinth")
            shop(g, .5*(low+high), width, name, paint, kind, shade, 1.86 if tables else .894, letters)
            if tables:
                terrace(g, base, tables, paint)

        place(group, c, axes, build)

    def at(group, key, s, t, build, *args):
        center, axes = frame(plan.axes[key], s)
        place(group, center + t*axes[1], axes, build, *args)

    # Rosiers, west to east. Ochre painted pastry shop, almost black
    # canopy and the two green windows on either side of the takeaway.
    front(0, (5016.5, -53.205), (5008.1, -58.705), 5.2, 6.65, "KORCARZ", RED, BAKERY, RED)
    front(0, (5033.8, -44.005), (5025.8, -49.005), 4.65, 6.9, "SACHA FINKELSZTAJN",
          AMBER, BAKERY+3, letters=BLACK)
    front(0, (5033.9, -48.305), (5041.6, -43.805), 5., 5.8, "DAMYEL", CREAM, BAKERY+1, letters=BLACK)
    front(0, (5041.6, -43.805), (5045.8, -41.405), 2.42, 4.32, "ERNEST", RED, KITCHEN+4)
    front(0, (5066., -26.905), (5070., -23.705), 2.56, 4.72, "COPAINS", WHITE, BAKERY+5, letters=BLACK)
    front(0, (5070., -23.705), (5075.5, -17.705), 4.03, 7.64, "L’AS DU FALLAFEL",
          GREEN, KITCHEN+2, BLACK)
    front(0, (5109.8, 7.695), (5113.7, 10.895), 2.5, 4.58, "KING FALAFEL", RED, KITCHEN+1, CREAM)
    front(0, (5124.1, 19.295), (5136.6, 28.895), 3.64, 6.16, "CAFÉ DES PSAUMES", GREEN, CAFE, GREEN)
    front(0, (5124.1, 19.295), (5136.6, 28.895), 11.6, 7., "MURCIANO", BLUE, BAKERY+2, BLUE)
    at(0, "Rosiers", 128., 2.51, separator, 3.25, False)
    at(0, "Rosiers", 157., 2.41, separator, 3.4, False)

    # Pavée, with the original tree at rue Malher. Leave the bookshop
    # entrance and the full width of the gate to the library accessible.
    front(1, (5234.8, 53.595), (5239.8, 47.895), 3.9, 6.73, "LA MOUETTE RIEUSE", BLACK, BOOKS)
    front(1, (5223.3, 111.095), (5212.7, 102.995), 5.38, 7.76, "LE LOIR DANS LA THÉIÈRE",
          RED, CAFE+1, RED, 3)
    at(1, "Pavee", 13.7, 2.69, cycle_stands, 4)
    at(1, "Pavee", 32.2, 2.94, cycle_stands, 4)
    at(1, "Pavee", 22.7, 2.10, bench, True)
    at(1, "Pavee", 29.1, 2.50, bench, True)
    at(1, "Pavee", 61., -3.72, bench)
    place(1, np.array([5239.987, 60.139]), np.eye(2), round_seat)
    at(1, "Rosiers", 201.5, 3.16, cycle_stands, 4)
    at(1, "Rosiers", 303.1, 2.92, cycle_stands, 3)
    for s in (212., 221., 248., 255.):
        at(1, "Rosiers", s, -2.35, separator, 3.34, False)
    for s in (86., 94., 102., 130., 139., 179., 187.):
        at(1, "Pavee", s, 2.18, separator, 3.08, False)

    # Francs-Bourgeois. The central shop section has narrow footways. Keep
    # a continuous walking line outside the two rows of bollards.
    front(2, (5110.5, -106.805), (5099., -115.905), 10.45, 6.6, "LE VOLTIGEUR", BLACK, CAFE+4, CREAM)
    front(2, (5123.6, -108.105), (5147.6, -90.505), 7.9, 6.2, "CLAUDIE PIERLOT", CREAM, 3, letters=BLACK)
    front(2, (5251.1, -8.305), (5234.7, -17.605), 7.3, 6.77, "BOULANGERIE", BLACK, BAKERY+5)
    at(2, "Francs", 108.5, 3.04, cycle_stands, 4)
    at(2, "Francs", 249.5, 3.14, cycle_stands, 3)
    for s in (88., 102., 118., 140., 168., 182., 224., 235., 248., 276., 298., 308.,
              319., 332., 341., 358., 372., 381., 406., 418., 430., 442., 457., 494., 516., 546.):
        for side in (-1, 1):
            if (s, side) not in ((248., 1), (494., 1), (516., 1), (546., 1)):
                at(2, "Francs", s, side*(2.72 if s == 546. else 2.30), separator, 3.65,
                   s in (168., 182., 224., 235.))

    # North Vieille-du-Temple and the pedestrian Debelleyme connection.
    front(3, (5276.3, -372.205), (5284.9, -379.005), 5.44, 8.22, "BREIZH CAFÉ", BLACK, CAFE+3, CREAM, 3)
    front(8, (5248.7, -349.605), (5252.6, -352.905), 2.55, 4.71, "GLOU", RED, KITCHEN+2, RED)
    front(8, (5195., -293.105), (5177.4, -277.505), 6.28, 8.87, "LA PERLE", RED, CAFE+2, RED, 3)
    for s, t in ((23., 3.18), (52., -3.23), (225., 3.20), (315.6, 3.37), (340.7, -3.12)):
        at(8 if s > 270 else 3, "Temple", s, t, cycle_stands, 4)
    for s in (37., 62., 109., 121., 148., 186., 200., 212., 233., 275., 295., 305., 328.):
        at(8 if s > 270 else 3, "Temple", s, -2.68, separator, 3.18, s in (186., 200., 295., 305.))
    for s in (8., 17., 25.):
        at(3, "Debelleyme", s, 2.31, separator, 3.21, False)

    # Cafés at the southern end of Vieille-du-Temple. Wood-and-wicker
    # tables face the street, leaving the opposite kerb clear.
    front(4, (4966.7, -28.905), (4960.5, -17.805), 5.31, 7.6, "AU PETIT FER À CHEVAL", RED, CAFE+6, RED, 3)
    front(4, (4960.5, -17.805), (4956.8, -11.205), 3.8, 6.98, "LES PHILOSOPHES", GREEN, CAFE+3, GREEN, 3)
    front(4, (4954.8, -29.005), (4960.2, -39.305), 4.1, 6.9, "LA BELLE HORTENSE", BLUE, BOOKS+1, BLUE)
    at(4, "Temple", 765.4, 2.94, cycle_stands, 3)
    for s in (395., 406., 422., 443., 483., 503., 542., 578., 590., 687., 733., 743., 774., 789., 806.):
        at(4, "Temple", s, 2.17, separator, 2.98, s in (578., 590., 774., 789.))

    # Bretagne. The stalls and entrance at no. 39 belong to maraisnord.
    front(5, (5234.1, -697.805), (5225.6, -707.005), 6.31, 10.5, "CAFÉ DE LA MAIRIE",
          RED, CAFE+6, RED, 5)
    front(5, (5261.1, -668.805), (5247.6, -683.205), 14.6, 8.84, "CHEZ OMAR", RED, KITCHEN+1, RED, 3)
    front(5, (5281.6, -655.505), (5271.1, -663.805), 4.25, 7.54, "LE LUTECIA", GREEN, CAFE+4, GREEN, 3)
    at(5, "Bretagne", 172.6, -4.85, cycle_stands, 3)

    front(6, (5320.3, -650.505), (5334.2, -639.505), 12.35, 10.31, "CAFÉ CHARLOT",
          BLACK, CAFE+3, CREAM, 5)
    front(6, (5337.8, -611.705), (5331.7, -616.505), 3.93, 7.12, "CAFÉ DU MARCHÉ",
          RED, CAFE+1, RED, 3)
    front(6, (5354.8, -598.405), (5348.8, -603.105), 3.81, 6.98, "STÉVENOT", RED, KITCHEN+4, RED)
    at(6, "Bretagne", 312., -7.88, cycle_stands, 3)

    front(7, (5347.6, -628.905), (5382.2, -602.105), 33.25, 9.41, "LE TABLOÏD",
          GREEN, CAFE+1, GREEN, 4)
    front(7, (5404.8, -560.805), (5400.1, -564.205), 2.90, 5.38, "LE BARBOUILLE", BLACK, CAFE+5, CREAM, 2)
    for s in (353., 388.8, 447.1):
        at(7, "Bretagne", s, 3.21, cycle_stands, 3)
    for s in (380., 411., 427., 442.):
        at(7, "Bretagne", s, -4.91, separator, 3.18, True)

    # The two empty blocks once held only the Glou awning. Reuse them
    # for the same frontage before appending the other sixteen blocks.
    for group in [groups[-1], *groups[:-1]]:
        patch.add(group, limit=6600)
