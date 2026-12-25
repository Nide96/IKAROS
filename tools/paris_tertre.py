"""Place du Tertre. Graded paving, shop signs and the painters' stands."""

from itertools import pairwise
from math import cos, hypot, sin

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_cafes import TEAL, display, garden, lamp, sign, slate
from paris_cite_letters import GLYPHS
from paris_clochers import hipped
from paris_halles import nearby
from paris_halles_mesh import CLOSE, FAR, LIME, MID, TRIM, WARM
from paris_industrial import lathe
from paris_montmartre import BLUE, GLASS, GRILLE, RED, lettering, wall_panel, windows
from paris_paroisses import CHALK, SLATE, ZINC, course
from paris_rives import Square

PAVING = (36, (186, 180, 167))
BORDER = (36, (145, 137, 123))
SAND = (36, (205, 183, 148))
PINE = (0, (46, 77, 64))
WOOD = (0, (114, 77, 56))
LINEN = (0, (240, 220, 181))


class Place(Square):
    def __init__(self, site):
        self.frame = Frame(*site["frame"])
        self.local, self.world = self.frame.local, self.frame.world
        self.rim = {}
        self.levels = site["controls"]
        self.xx = (-14.71, -10.93, -10.43, -1.92, -1.63, 2.38, 2.72, 13.4, 13.81, 18.48)
        self.zz = (-22.36, -18.68, -18.19, -4.43, -4.11, 0.61, 0.97, 14.4, 14.81, 17.29)
        self.inside = sh.Polygon(
            [(a, self.zz[0]) for a in self.xx]
            + [(self.xx[-1], t) for t in self.zz[1:]]
            + [(a, self.zz[-1]) for a in self.xx[-2::-1]]
            + [(self.xx[0], t) for t in self.zz[-2:0:-1]]
        )
        self.cutout = sh.transform(
            self.inside.buffer(0.96, join_style="mitre"), self.world
        )
        # Least-squares fit to classified ground returns under the tree cover.
        samples = [
            ("nw", -11, -18),
            ("ne", 17, -17),
            ("sw", -11, 14),
            ("se", 16.43, 14.06),
            ("w", -13, 1),
            ("e", 17, 1),
            ("n", 0, -22),
            ("s", 0, 18),
        ]
        a = np.array([[1, x, z] for _, x, z in samples])
        y = np.array([self.levels["court_" + key][1] for key, _, _ in samples])
        self.coeff = np.linalg.lstsq(a, y, rcond=None)[0]
        if max(abs(a @ self.coeff - y)) > 0.22:
            raise ValueError("Square pavement does not fit the survey")

    def height(self, u, v):
        b, a, d = self.coeff
        return float(b + a * u + d * v)

    def floors(self, g):
        self.transition(g, PAVING)
        for k, (a, c) in enumerate(pairwise(self.xx)):
            for j, (p, q) in enumerate(pairwise(self.zz)):
                mat = (
                    BORDER
                    if c - a < 0.6 or q - p < 0.6
                    else SAND
                    if j in (2, 6) and k in (2, 6)
                    else PAVING
                )
                g.slab(sh.box(a, p, c, q), self.height, mat)

    def plant(self, source, patch):
        for i, layer, detail, size, box, mesh in nearby(source, self.cutout.bounds):
            if layer != 3:
                continue
            u, v = self.local(mesh[:, ::2][:, :2]).T
            keep = sh.contains_xy(self.inside, u, v)
            if not keep.any():
                continue
            new = mesh.copy()
            for j in np.flatnonzero(keep):
                new[j, 1] = self.height(u[j], v[j]) - 0.11
            patch.replace(i, len(mesh), size, layer, detail, new)


def canvas(g, x, z, b, a, idx):
    # A-frame, ledge and an original miniature of the skyline. All paint is
    # confined to the closest detail tier. No raster images are distributed.
    def f(u, y, d=0):
        v = 0.15 - 0.154 * y + d
        return x + u * cos(a) - v * sin(a), z + v * cos(a) + u * sin(a), y + b

    for s in (-1, 1):
        g.beam(f(0.39 * s, -0.072), f(0.08 * s, 1.81), 0.061, WOOD, FAR, 0.053, True)
    g.beam(f(0, -0.06, -0.55), f(0, 1.72), 0.063, WOOD, FAR)
    g.beam(f(-0.47, 0.53, 0.105), f(0.47, 0.53, 0.105), 0.09, WOOD, FAR, 0.072, True)
    wall_panel(g, f, -0.41, 0.41, 0.58, 1.58, LINEN, 0.104, FAR)
    for s in (-1, 1):
        g.beam(f(s * 0.41, 0.58, 0.101), f(s * 0.41, 1.58, 0.101), 0.032, WOOD, MID)
    for y in (0.58, 1.58):
        course(g, f, -0.418, 0.418, y, 0.041, 0.108, WOOD, MID)
    sky = [(111, 154, 192), (219, 142, 88), (85, 112, 148)][idx % 3]
    wall_panel(g, f, -0.36, 0.36, 0.68, 1.51, (0, sky), 0.116, CLOSE)
    for j in range(7):
        u = -0.36 + j * (0.72 / 7)
        t = 0.93 + ((j * 7 + idx * 3) % 11) * 0.016
        mat = (
            0,
            [(205, 149, 84), (207, 184, 147), (148, 99, 66), (169, 153, 128)][
                (idx + j) % 4
            ],
        )
        wall_panel(g, f, u, u + 0.102, 0.71, t, mat, 0.122, CLOSE)
        g.tri(
            f(u, t, 0.125),
            f(u + 0.052, t + 0.065, 0.125),
            f(u + 0.102, t, 0.125),
            GRILLE,
            CLOSE,
        )
    if idx % 2:
        for s in (-1, 1):
            g.strips(
                [f(0.16 * s, 0.76, 0.14), f(0.061 * s, 1.07, 0.14), f(0, 1.42, 0.14)],
                0.031,
                GRILLE,
                CLOSE,
            )
        for y, r in [(0.94, 0.13), (1.08, 0.085)]:
            g.beam(f(-r, y, 0.14), f(r, y, 0.14), 0.033, GRILLE, CLOSE)
    else:
        for j in (-1, 0, 1):
            t = 1.27 - 0.18 * abs(j)
            u = 0.14 * j
            wall_panel(g, f, u - 0.065, u + 0.065, 0.89, t, LIME, 0.128, CLOSE)
            g.tri(
                f(u - 0.07, t, 0.134),
                f(u, t + 0.16, 0.134),
                f(u + 0.07, t, 0.134),
                LINEN,
                CLOSE,
            )
    for u in (-0.22, 0.22):
        g.beam(f(u, 0, -0.9), f(0, 0.39, -0.9), 0.048, WOOD, MID)
        g.beam(f(u, 0, -0.86), f(-u, 0.43, -0.86), 0.044, WOOD, MID)
    g.beam(f(-0.24, 0.42, -0.9), f(0.24, 0.42, -0.9), 0.31, PINE, MID, 0.052, True)


def shop(g, front, a, t, b, h, awning, title, levels):
    n = max(2, round((t - a) / 2.69))
    glass = b + 2.81
    course(g, front, a, t, b + 3.16, 0.65, 0.45, awning, FAR)
    scale = min(0.088, (t - a - 0.28) / (5 * len(title)))

    # South and west rows both run to the viewer's left.
    def outward(u, y, d=0):
        return front((a + t) / 2 - u, y, d)

    restaurant = title == "LA CRÉMAILLÈRE 1900"
    if restaurant:
        w = (t - a) * 0.5
        wall_panel(g, outward, -w, w, b - 0.28, glass, PINE, 0.095, FAR)
        display(g, outward, 0, t - a - 0.41, b, glass - 0.09, 7, 3, TEAL, 0.141)
        for u in (-w + 0.60, w - 0.60):
            slate(g, outward, u, b + 0.81, 0.231)
            lamp(g, outward, u, b + 2.19)
        course(g, front, a, t, b + 0.054, 0.115, 0.37, WARM, FAR)
        sign(g, outward, title, 0, b + 3.17, t - a - 0.5, 0.334, 0.532, LINEN)
        for u in (-4.65, 4.65):
            garden(g, outward, u, b + 3.57, 1.04, 0.36)
    else:
        windows(g, front, n, a, t, b + 0.07, glass)
        course(g, front, a, t, b + 0.43, 0.69, 0.36, awning, FAR)
        lettering(g, outward, title, b + 2.99, scale, 0.516, LINEN)
    for j in range(2 * n):
        u = a + (t - a) * j / (2 * n)
        r = a + (t - a) * (j + 1) / (2 * n)
        mat = awning if restaurant or j % 2 == 0 else LINEN
        g.quad(
            front(u, glass, 0.22),
            front(r, glass, 0.22),
            front(r, glass - 0.46, 1.59),
            front(u, glass - 0.46, 1.59),
            mat,
        )
        wall_panel(g, front, u, r, glass - 0.63, glass - 0.46, mat, 1.59, FAR)
    for j in range(levels):
        floor = b + 3.86 + j * (h - b - 3.63) / levels
        for k in range(n):
            u = a + (k + 0.5) * (t - a) / n
            top = min(floor + 1.93, h - 0.32)
            wall_panel(g, front, u - 0.53, u + 0.53, floor, top, GLASS, 0.081, FAR)
            for s in (-1, 1):
                wall_panel(
                    g,
                    front,
                    u + s * 0.56,
                    u + s * 0.84,
                    floor,
                    top,
                    CHALK if restaurant else PINE,
                    0.105,
                    MID,
                )
            if restaurant and not j:
                garden(g, front, u, floor + 0.1, 1.03)
            g.beam(front(u, floor, 0.106), front(u, top, 0.106), 0.073, CHALK, MID)
            course(g, front, u - 0.61, u + 0.61, floor, 0.109, 0.21)
            course(g, front, u - 0.57, u + 0.57, top - 0.73, 0.059, 0.12, CHALK, MID)


def painted_sign(g, front, title, width, base):
    """Flat painted strokes, kept on the vertical fascia above the awning."""
    unit = min(0.085, 0.88 * width / (5 * len(title)))
    for j, char in enumerate(title):
        x0 = (j - len(title) * 0.5) * 5 + 1
        paths = GLYPHS.get(char, ())
        if char in ("È", "É"):
            paths = (*GLYPHS["E"], "06 15" if char == "È" else "36 25")
        for line in paths:
            for a, b in pairwise(line.split()):
                x, y = x0 + int(a[0]), int(a[1])
                u, v = x0 + int(b[0]), int(b[1])
                r = 0.24 / hypot(x - u, y - v)
                dx, dy = (y - v) * r, (u - x) * r

                def at(s, t):
                    return front(s * unit, base + 3.19 + unit * (t - 2), 0.386)

                g.quad(
                    at(x + dx, y + dy),
                    at(u + dx, v + dy),
                    at(u - dx, v - dy),
                    at(x - dx, y - dy),
                    LINEN,
                    TRIM,
                )


def cafe_front(g, place, a, b, canvas, title, striped=False):
    # Endpoints measured on the delivered walls (block 15252). No changes
    # to the terrain, the upper storeys or the underlying LiDAR roofs.
    dx, dz = b[0] - a[0], b[1] - a[1]
    length = hypot(dx, dz)
    dx, dz = dx / length, dz / length
    x, z = (a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5
    base = place.height(x, z)

    def f(u, y, d=0):
        return (x + dx * u - dz * d, z + dz * u + dx * d, y)

    w = length * 0.5 - 0.14
    brass = (0, (224, 172, 87))
    casing = (0, tuple(int(c * 0.62) for c in canvas[1]))
    panels = round(length / 1.47)
    # Display (45) uses the existing streetFront atlas. Use a single room
    # across three adjoining panes and keep the eye line level at the door.
    room = {
        "AU CLAIRON DES CHASSEURS": 1,
        "BRASSERIE": 1,
        "ART": 4,
        "GALERIE": 4,
    }.get(title, 0)
    wall_panel(g, f, -w, w, base - 0.32, base + 3.02, casing, 0.134, FAR)
    for j in range(panels):
        l, r = -w + j * 2 * w / panels, -w + (j + 1) * 2 * w / panels
        door = j == panels // 2
        low = base + (0.12 if door else 0.59)
        u = (j % 3) / 3
        v = (base + 2.69 - low) / 2.57
        style = (j // 3 + 4 * int(striped)) % 8
        g.quad(
            f(l + 0.07, low, 0.176),
            f(r - 0.07, low, 0.176),
            f(r - 0.07, base + 2.69, 0.176),
            f(l + 0.07, base + 2.69, 0.176),
            (45, (58, 72, 80), room * 8 + style),
            FAR,
            ((u, v), (u + 1 / 3, v), (u + 1 / 3, 0), (u, 0)),
        )
        for h in (low, base + 2.14, base + 2.57):
            wall_panel(
                g, f, l, r, h, h + 0.045, brass if h == low else canvas, 0.216, CLOSE
            )
        for u in (l, 0.5 * (l + r)):
            wall_panel(
                g, f, u - 0.034, u + 0.034, low, base + 2.72, casing, 0.23, CLOSE
            )
        if door:
            g.beam(
                f(l + 0.14, base + 0.79, 0.29),
                f(l + 0.14, base + 1.48, 0.29),
                0.042,
                brass,
                TRIM,
            )
        if j % 2:
            # Warm transom and small wall lamp under the fabric.
            wall_panel(
                g,
                f,
                l + 0.08,
                r - 0.08,
                base + 2.19,
                base + 2.53,
                (0, (167, 107, 57)),
                0.201,
                CLOSE,
            )
            wall_panel(
                g,
                f,
                l - 0.07,
                l + 0.07,
                base + 1.92,
                base + 2.11,
                (14, (251, 194, 109)),
                0.29,
                TRIM,
            )
    wall_panel(g, f, -w, w, base + 2.83, base + 3.54, casing, 0.35, FAR)
    for h in (2.86, 3.48):
        wall_panel(g, f, -w, w, base + h, base + h + 0.031, brass, 0.37, CLOSE)
    painted_sign(g, f, title, length, base)
    pieces = panels * 4
    for i in range(pieces):
        l, r = -w + 2 * w * i / pieces, -w + 2 * w * (i + 1) / pieces
        c = LINEN if striped and i % 2 else canvas
        g.quad(
            f(l, base + 2.86, 0.08),
            f(r, base + 2.86, 0.08),
            f(r, base + 2.39, 1.64),
            f(l, base + 2.39, 1.64),
            c,
            FAR,
        )
        wall_panel(g, f, l, r, base + 2.21, base + 2.39, c, 1.64, FAR)
        # Scalloped edge and a double stitched hem.
        g.tri(
            f(l, base + 2.21, 1.64),
            f((l + r) * 0.5, base + 2.16, 1.64),
            f(r, base + 2.21, 1.64),
            c,
            CLOSE,
        )
    if title in ("LA MÈRE CATHERINE", "AU CLAIRON DES CHASSEURS"):
        # Also letter the valance. From street level the upper painted
        # fascia is hidden behind the sloping canvas.
        wall_panel(g, f, -w, w, base + 2.19, base + 2.39, canvas, 1.657, CLOSE)
        sign(g, f, title, 0, base + 2.295, w * 1.75, 0.133, 1.681, LINEN)
    for edge in (-1, 1):
        g.beam(
            f(w * edge, base + 2.19, 0.21),
            f(w * edge, base + 2.41, 1.61),
            0.042,
            GRILLE,
            CLOSE,
        )


def tertre(g, h, site):
    place = Place(site)
    # South row looks up the slope. West row faces Saint-Pierre.
    for a, t, w, depth, key, col, awning, title, n in [
        (-11.21, 9.58, 19.36, 11.67, "s1", LIME, RED, "CAFE", 2),
        (9.57, 19.67, 18.76, 10.96, "s2", WARM, BLUE, "GALERIE", 3),
    ]:
        b = place.height((a + t) / 2, w)
        top = h[key] - 2.51
        g.box(a, w, t, w + depth, b - 2, top, col)
        hipped(
            g,
            a - 0.03,
            t + 0.03,
            w + depth / 2,
            depth * 0.5 + 0.17,
            top,
            h[key],
            1.28,
            SLATE,
        )
        shop(g, lambda u, y, d=0, w=w: (u, w - d, y), a, t, b, top, awning, title, n)
    for a, t, w, depth, key, col, awning, title, n in [
        (-19.31, -13.02, -16.46, 9.72, "w1", CHALK, RED, "ART", 1),
        (-13.04, -2.36, -16.75, 6.53, "w2", LIME, PINE, "LA CRÉMAILLÈRE 1900", 2),
        (4.29, 14.38, -16.39, 10.96, "w3", WARM, RED, "BRASSERIE", 3),
    ]:
        top = h[key] - 1.99
        b = place.height(w, (a + t) / 2)
        g.box(w - depth, a, w, t, b - 2, top, col)
        mid = w - depth * 0.5
        from paris_eglises import roof

        roof(g, False, a, t, depth * 0.5 + 0.14, top, h[key], mid, ZINC)
        shop(g, lambda u, y, d=0, w=w: (w + d, u, y), a, t, b, top, awning, title, n)
    # The north and east rows face the central painters' square.
    for a, b, col, name, stripes in (
        ((-10.66, -26.12), (2.49, -25.51), RED, "LA MÈRE CATHERINE", False),
        ((2.49, -25.51), (13.40, -25.16), (0, (151, 42, 33)), "CAFÉ", True),
        ((13.40, -25.16), (20.29, -24.83), RED, "ART", False),
        ((20.74, -13.19), (20.41, -3.49), BLUE, "AU CLAIRON DES CHASSEURS", True),
        ((20.41, -3.49), (20.05, 7.05), PINE, "BRASSERIE", True),
        ((20.05, 7.05), (19.71, 17.18), RED, "GALERIE", False),
    ):
        cafe_front(g, place, a, b, col, name, stripes)
    # The trees are retained. The cross-shaped passage through them stays clear.
    for i, (x, z, a) in enumerate(
        [
            (-2.87, 2.73, -1.63),
            (-2.82, 5.51, -1.81),
            (-2.79, 9.07, -1.42),
            (4.53, 8.84, 1.62),
            (4.34, 6.42, 1.41),
            (4.43, 3.54, 1.55),
            (-5.3, -5.41, -0.16),
            (-7.96, -5.48, 0.21),
            (6.16, -5.86, -0.11),
            (9.77, -5.94, 0.18),
            (11.74, -5.34, -0.07),
            (-7.74, 13.46, -0.14),
            (-5.99, 13.1, 0.14),
            (7.13, 13.83, 0.07),
            (10.05, 13.47, -0.15),
        ]
    ):
        canvas(g, x, z, place.height(x, z), a, i)
    for x, z in [
        (-8.14, 3.01),
        (-7.74, 9.09),
        (10.28, 4.27),
        (10.19, 7.77),
        (-6.48, -9.41),
        (9.22, -9.46),
    ]:
        b = place.height(x, z)
        lathe(
            g,
            x,
            z,
            [(b - 0.07, 0.42), (b + 0.54, 0.571), (b + 0.63, 0.62)],
            GRILLE,
            MID,
            12,
            True,
        )
        lathe(
            g,
            x,
            z,
            [(b + 0.62, 0.61), (b + 1.14, 0.72), (b + 1.32, 0.42)],
            (0, (67, 104, 51)),
            MID,
            9,
            True,
        )
