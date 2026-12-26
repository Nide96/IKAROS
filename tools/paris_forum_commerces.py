"""Ground-floor shop fit-outs for the two Canopée wings, in Halles metres.

The caller supplies the centre of the sill and an inward unit vector. The
gallery paving is shared, so the shell has neither an extra floor nor a step.
The lettering, businesses and merchandise are fictional. Opaque fittings and
glass that stop the drone belong to FAR. Small stock fades at 132 and 58 m.
"""

from math import hypot

from paris_cite_letters import GLYPHS, inscription
from paris_forum_detail import (
    BRASS,
    CLOTH,
    INK,
    MILK,
    WIRE,
    books,
    knit,
    plant,
    sneaker,
)
from paris_halles_mesh import CLOSE, FAR, TRIM, UNIT, Mesh
from paris_industrial import CLEAR, disc, lathe, loft

CHAMPAGNE = (0, (200, 178, 133))
OAK = (48, (167, 120, 76))
LIMESTONE = (0, (218, 210, 192))
LIGHT = (14, (195, 175, 126))
SIGN = (14, (194, 187, 165))


class _Frame(Mesh):
    """Translate a display or rotate a whole shop, never mirror the signage."""

    def __init__(self, target, u, v, y, facing=(1, 0)):
        self.target = target
        self.origin = u, v, y
        self.axis = facing

    def tri(self, a, b, c, mat, reach=FAR, uv=UNIT):
        u, v, y = self.origin
        du, dv = self.axis

        def place(p):
            x, z, h = p
            return u + du * x - dv * z, v + dv * x + du * z, y + h

        self.target.tri(place(a), place(b), place(c), mat, reach, uv)


def _coffee(g, k):
    # A pair of wide cups, saucers, coffee surfaces and loop handles.
    for z, colour in ((-0.18, MILK), (0.127, CLOTH[k % 7])):
        g.post((0, z), 0.128, 0, 0.023, MILK, CLOSE, 9)
        lathe(g, 0, z, [(0.023, 0.059), (0.137, 0.097)], colour, CLOSE, 10)
        g.post((0, z), 0.085, 0.119, 0.131, (0, (88, 47, 28)), CLOSE, 9)
        g.strips(
            [
                (0, z + 0.078, 0.112),
                (0, z + 0.145, 0.125),
                (0, z + 0.151, 0.074),
                (0, z + 0.063, 0.046),
            ],
            0.016,
            colour,
            TRIM,
        )


def _record(g, k):
    # Vinyl emerging from an illustrated square sleeve.
    g.box(-0.02, -0.31, 0.023, 0.113, 0, 0.423, CLOTH[k % 7], CLOSE)
    disc(g, (0, 0.087, 0.213), (-1, 0, 0), 0.196, INK, CLOSE, 16)
    disc(g, (-0.024, -0.10, 0.231), (-1, 0, 0), 0.126, MILK, CLOSE, 12)
    disc(g, (-0.027, -0.10, 0.231), (-1, 0, 0), 0.048, CLOTH[(k + 2) % 7], TRIM, 8)
    g.wall((-0.025, -0.265), (-0.025, 0.061), 0.036, 0.053, INK, TRIM)
    g.box(-0.055, -0.276, 0.114, 0.157, 0, 0.032, WIRE, CLOSE)


def _cakes(g, k):
    g.post((0, 0), 0.114, 0, 0.115, BRASS, CLOSE, 8)
    g.post((0, 0), 0.19, 0.111, 0.14, MILK, CLOSE, 10)
    for h, top, c in ((0.14, 0.222, OAK), (0.222, 0.247, MILK), (0.247, 0.32, OAK)):
        g.post((0, 0), 0.162, h, top, c, CLOSE, 10)
    for z in (-0.088, 0.0, 0.088):
        g.post((-0.039, z), 0.039, 0.32, 0.366, CLOTH[0 if k % 2 else 2], TRIM, 6)


def _perfume(g, k):
    for j in range(3):
        z = (j - 1) * 0.213
        h = 0.18 + 0.035 * ((j + k) % 3)
        g.box(-0.066, z - 0.081, 0.066, z + 0.081, 0, h, CLOTH[(k + j) % 7], CLOSE)
        g.wall((-0.07, z - 0.053), (-0.07, z + 0.053), 0.05, 0.14, MILK, TRIM)
        g.post((0, z), 0.033, h, h + 0.054, BRASS, CLOSE, 6)
        g.box(-0.038, z - 0.054, 0.038, z + 0.054, h + 0.05, h + 0.119, INK, CLOSE)


def _tea(g, k):
    for j in range(3):
        z = (j - 1) * 0.216
        c = CLOTH[(k + 2 * j) % 7]
        g.post((0, z), 0.095, 0, 0.269, c, CLOSE, 8)
        g.post((0, z), 0.10, 0.261, 0.305, BRASS, CLOSE, 8)
        g.wall((-0.091, z - 0.048), (-0.091, z + 0.048), 0.092, 0.189, MILK, TRIM)


def _tote(g, k):
    base = CLOTH[(k + 1) % 7]
    rims = [
        [(-x, -z, h), (-x, z, h), (x, z, h), (x, -z, h)]
        for x, z, h in ((0.106, 0.184, 0), (0.127, 0.271, 0.32))
    ]
    loft(g, rims, base, CLOSE, cap=True)
    for sign in (-1, 1):
        x = sign * 0.113
        g.strips(
            [
                (x, -0.112, 0.314),
                (x, -0.098, 0.462),
                (x, -0.061, 0.50),
                (x, 0.061, 0.50),
                (x, 0.098, 0.462),
                (x, 0.112, 0.314),
            ],
            0.022,
            INK,
            CLOSE,
        )
    g.box(-0.141, -0.061, -0.108, 0.061, 0.215, 0.327, INK, TRIM)
    disc(g, (-0.146, 0, 0.244), (-1, 0, 0), 0.024, BRASS, TRIM, 8)


def _toy(g, k):
    # A little wooden engine, roof, brass stack and three coloured hubs.
    body = CLOTH[(k * 2) % 7]
    g.box(-0.109, -0.307, 0.109, 0.307, 0.067, 0.144, INK, CLOSE, bottom=True)
    g.box(-0.095, -0.28, 0.095, 0.047, 0.144, 0.26, body, CLOSE)
    g.post((0, -0.215), 0.047, 0.26, 0.376, BRASS, CLOSE, 6)
    g.box(-0.105, 0.043, 0.105, 0.283, 0.144, 0.393, CLOTH[(k + 3) % 7], CLOSE)
    g.box(-0.125, 0.024, 0.125, 0.304, 0.39, 0.423, body, CLOSE)
    g.wall((-0.11, 0.091), (-0.11, 0.233), 0.242, 0.36, MILK, CLOSE)
    for z in (-0.213, -0.041, 0.177):
        disc(g, (-0.117, z, 0.079), (-1, 0, 0), 0.079, CLOTH[0], CLOSE, 10)
        disc(g, (-0.121, z, 0.079), (-1, 0, 0), 0.031, MILK, TRIM, 6)


# Fascia, enamel, accent and characteristic stock, in door-table order.
SHOPS = (
    ("CAFE DES HALLES", (41, 65, 53), (214, 171, 90), _coffee),
    ("SILHOUETTE", (93, 50, 56), (228, 166, 139), knit),
    ("SILLON", (27, 38, 67), (234, 107, 57), _record),
    ("ELAN", (31, 37, 39), (185, 218, 69), sneaker),
    ("SUCRE FIN", (112, 52, 61), (234, 168, 151), _cakes),
    ("TRAME", (59, 66, 88), (171, 199, 205), knit),
    ("PAGE LIBRE", (39, 68, 87), (225, 148, 72), books),
    ("CUIR ET TOILE", (86, 62, 40), (222, 161, 99), _tote),
    ("THE DES CIMES", (38, 82, 71), (176, 186, 121), _tea),
    ("SILLAGE", (33, 33, 36), (238, 231, 217), _perfume),
    ("FEUILLAGES", (42, 75, 58), (205, 184, 110), plant),
    ("P’TIT TRAIN", (255, 201, 16), (199, 48, 41), _toy),
)

# The garden-side displays (8 and 9) belong to the two corner shops.
WINDOWS = (
    (0, "ARABICA"),
    (1, "ATELIER DE LIN"),
    (2, "FACE B"),
    (3, "PISTE 8"),
    (4, "PRALINE"),
    (5, "MAILLE FINE"),
    (6, "MOTS CROISES"),
    (7, "LA MALLE"),
    (0, SHOPS[0][0]),
    (4, SHOPS[4][0]),
    (9, "NEROLI"),
    (11, "PETIT MONDE"),
    (8, "INFUSION"),
    (10, "SERRE 12"),
    (3, "COURSE"),
    (6, "HERBIER"),
)


def _envelope(g, half, depth, height, index, walk_in):
    model, title = (index, SHOPS[index][0]) if walk_in else WINDOWS[index]
    _, tint, colour, article = SHOPS[model]
    paint, accent = (48, tint), (0, colour)
    head = height - 0.84
    # Split the ends of neighbouring cells by 12 mm. Stop short of the
    # original wall behind a shallow display, so the two never share a face.
    end = depth - 0.012
    a = half - 0.006
    g.wall((end, -a), (end, a), 0, height, paint)
    for z in (-a, a):
        g.wall((0.094, z), (end, z), 0, height - 0.116, LIMESTONE)
    g.box(0.223, -a, end - 0.004, a, height - 0.116, height, LIMESTONE, bottom=True)
    # Deep reveal and an illuminated band under a common champagne cornice.
    g.box(0.058, -a + 0.007, 0.25, a - 0.007, head, height - 0.054, paint, bottom=True)
    g.box(
        0.009,
        -a + 0.002,
        0.247,
        a - 0.002,
        height - 0.059,
        height - 0.003,
        CHAMPAGNE,
        bottom=True,
    )
    g.wall((0.05, -a), (0.05, a), head + 0.04, head + 0.076, accent, CLOSE)
    if set(title) - set(GLYPHS) - {" "}:
        raise ValueError(f"Unknown Canopée lettering in {title}")
    scale = min(0.117, (2 * a - 1.07) / (5 * len(title)))
    inscription(
        g,
        lambda z, x, h: (x, z, h),
        title,
        head + 0.422 - 2 * scale,
        0.03,
        scale,
        INK if article is _toy else SIGN,
        CLOSE,
    )
    for s in (-1, 1):
        z = s * (a - 0.312)
        for j in (-1, 0, 1):
            q = z + 0.07 * j
            rise = 0.074 * (1 + (index + j + 1) % 3)
            g.wall(
                (0.049, q - 0.017),
                (0.049, q + 0.017),
                head + 0.421 - rise,
                head + 0.421 + rise,
                accent,
                CLOSE,
            )
    # Return the two door jambs to the interior. All reveals lie outside
    # the 2.40 m clear width shared by the drone and the customer paths.
    limits = ((-a, -1.22), (1.22, a)) if walk_in else ((-a, a),)
    for left, right in limits:
        g.wall((0.083, left), (0.083, right), 0.105, head, CLEAR)
        g.box(0.042, left + 0.011, 0.168, right - 0.011, 0, 0.113, WIRE)
        for z in (left + 0.052, right - 0.052):
            g.box(0.028, z - 0.05, 0.237, z + 0.05, 0, head + 0.011, WIRE)
            g.wall(
                (0.021, z - 0.016),
                (0.021, z + 0.016),
                0.153,
                head - 0.045,
                CHAMPAGNE,
                CLOSE,
            )
        # Fine safety band and door-height divisions across the plate glass.
        n = max(1, round((right - left) / 1.83))
        for j in range(1, n):
            z = left + (right - left) * j / n
            g.box(0.055, z - 0.018, 0.11, z + 0.018, 0.102, head + 0.008, WIRE, CLOSE)
        for h in (1.118, 1.176):
            g.wall((0.076, left), (0.076, right), h, h + 0.019, MILK, TRIM)
    return paint, accent, article


def _display(g, left, right, depth, paint, accent, article, seed):
    """Recessed sales plinths. Each shelf fits stock up to 0.68 m wide."""
    end = min(depth - 0.048, 0.93)
    top = 0.48 + 0.05 * (seed % 3)
    g.box(0.151, left, end, right, 0, top, paint, cap=OAK)
    g.wall((0.145, left), (0.145, right), top - 0.092, top - 0.061, accent, CLOSE)
    n = max(1, int((right - left) / 0.92))
    for j in range(n):
        z = left + (right - left) * (j + 0.5) / n
        # Stagger the stock along the window. Keep handles and posters behind
        # the glass even in 65 cm deep display cases.
        center = (end + 0.151) / 2
        rise = ((j + seed) % 3) * 0.117
        if rise:
            g.box(
                center - 0.184,
                z - 0.345,
                center + 0.184,
                z + 0.345,
                top,
                top + rise,
                LIMESTONE,
                CLOSE,
            )
        article(_Frame(g, center, z, top + rise), seed + j)
        if j % 2 == 0:
            g.box(
                0.179, z - 0.367, end - 0.017, z + 0.367, 1.385, 1.436, OAK, bottom=True
            )
            article(_Frame(g, center, z, 1.436), seed + j + 5)
            for dx in (-0.32, 0.32):
                g.post((end - 0.046, z + dx), 0.014, top, 1.46, BRASS, CLOSE, 5)


def _counter(g, depth, height, paint, accent, index):
    x = depth - 0.90
    g.box(x + 0.036, -1.008, x + 0.536, 1.008, 0, 0.96, paint)
    g.box(x, -1.04, x + 0.555, 1.04, 0.954, 1.02, OAK, bottom=True)
    for j in range(-9, 10):
        z = j * 0.101
        g.wall((x + 0.03, z - 0.014), (x + 0.03, z + 0.014), 0.082, 0.89, accent, TRIM)
    # Card reader and terminal turned towards the customer.
    g.box(x + 0.045, -0.728, x + 0.202, -0.613, 1.02, 1.079, WIRE, TRIM)
    g.box(x + 0.07, -0.713, x + 0.164, -0.628, 1.079, 1.084, LIGHT, TRIM)
    g.post((x + 0.312, 0.563), 0.041, 1.02, 1.222, WIRE, CLOSE, 6)
    g.box(x + 0.252, 0.339, x + 0.324, 0.787, 1.165, 1.474, INK, CLOSE, bottom=True)
    g.wall(
        (x + 0.246, 0.357), (x + 0.246, 0.769), 1.19, 1.455, (14, (76, 134, 133)), TRIM
    )
    # Pendants and a wall panel visible from the street over the counter.
    for j in (-1, 0, 1):
        z = j * 0.67
        bottom = 2.42 + 0.108 * ((j + index) % 3)
        g.post((x + 0.212, z), 0.014, bottom, height - 0.1, WIRE, CLOSE, 5)
        lathe(
            g, x + 0.212, z, [(bottom, 0.156), (bottom + 0.173, 0.054)], BRASS, CLOSE, 9
        )
        g.post((x + 0.212, z), 0.148, bottom - 0.015, bottom, LIGHT, CLOSE, 9)
    for j in range(-6, 7):
        z = j * 0.196
        g.wall(
            (depth - 0.024, z - 0.055),
            (depth - 0.024, z + 0.055),
            1.18,
            1.85 + 0.12 * ((j + index) % 4),
            accent,
            CLOSE,
        )


def commerce(g, u, v, y, facing, width, depth, height, index):
    """Build a furnished shop, with a central aisle to the cash desk."""
    if width < 5 or depth < 3.4 or height < 3.45 or abs(hypot(*facing) - 1) > 1e-6:
        raise ValueError("Check the Canopée shop envelope and inward normal")
    shop = _Frame(g, u, v, y, facing)
    half = width / 2
    paint, accent, stock = _envelope(shop, half, depth, height, index, True)
    _counter(shop, depth, height, paint, accent, index)
    for side in (-1, 1):
        start, stop = sorted((side * 1.373, side * (half - 0.131)))
        seed = index * 7 + side + 1
        _display(shop, start, stop, depth, paint, accent, stock, seed)
        # Side shelving follows the whole wall. The brackets are recessed
        # behind the stock so the middle aisle stays entirely open.
        begin, end = 1.28, depth - 0.29
        a, b = sorted((side * (half - 0.554), side * (half - 0.027)))
        shop.box(begin, a, end, b, 0, 0.433, paint, cap=OAK)
        for h in (1.244, 2.054):
            shop.box(begin, a, end, b, h - 0.058, h, OAK, bottom=True)
        for x in (begin + 0.05, end - 0.05):
            z = side * (half - 0.049)
            shop.box(x - 0.033, z - 0.036, x + 0.033, z + 0.036, 0.411, 2.067, WIRE)
        count = max(1, int((end - begin) / 1.22))
        for j in range(count):
            x = begin + (end - begin) * (j + 0.5) / count
            for row, h in enumerate((0.433, 1.244)):
                rack = _Frame(shop, x, (a + b) / 2, h, (0, side))
                stock(rack, seed + j + row + 3)
        z = side * (half - 0.697)
        shop.box(
            0.319,
            z - 0.043,
            depth - 0.21,
            z + 0.043,
            height - 0.177,
            height - 0.109,
            LIGHT,
            CLOSE,
            bottom=True,
        )


def vitrine(g, u, v, y, facing, width, depth, height, index):
    """Build a shallow, completely glazed display against existing glazing."""
    if width < 4 or depth < 0.65 or height < 3.45 or abs(hypot(*facing) - 1) > 1e-6:
        raise ValueError("Check the Canopée display envelope and inward normal")
    shop = _Frame(g, u, v, y, facing)
    half = width / 2
    paint, accent, stock = _envelope(shop, half, depth, height, index, False)
    _display(shop, -half + 0.146, half - 0.146, depth, paint, accent, stock, index * 5)
    shop.box(
        0.132,
        -half + 0.139,
        0.205,
        half - 0.139,
        height - 0.887,
        height - 0.834,
        LIGHT,
        CLOSE,
        bottom=True,
    )
