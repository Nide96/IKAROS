"""Hotel blades and canopied stalls in local frontage coordinates."""

from math import pi, sin

import numpy as np
import shapely as s
from paris_halles_mesh import IRON, Mesh
from paris_montorgueil_marche import BRASS, _letters, _stalls

STOCK = {
    "greengrocer": "primeur",
    "florist": "fleurs",
    "seafood": "poisson",
    "cheese": "fromage",
    "dairy": "fromage",
}


class StallMesh(Mesh):
    def emit(self):
        # The Montorgueil display case uses a separate translucent pane.
        # XII groups by viewing radius. Keep that pane in the same position
        # and draw order with the opaque smoked glass of its shop windows.
        for layer, reach, q in super().emit():
            pane = (q["id"] == 24) & (q["tag"] == 242)
            if pane.any():
                q["id"][pane] = 34
                q["tag"][pane] = 4
                q["rgb"][pane] = (104, 119, 124)
            if np.isin(q["id"], (24, 30)).any():
                raise ValueError("A masked stall material needs its own draw block")
            yield layer, reach, q


def blade(g, v, seed):
    # A border on each end and two fixing brackets, lettering visible from either approach.
    color = ((25, 54, 64), (130, 41, 43), (30, 52, 84), (51, 63, 59))[seed % 4]
    for h in (3.08, 4.76):
        g.box(-0.07, v - 0.04, 0.48, v + 0.04, h, h + 0.079, IRON, 95)
    g.box(0.39, v - 0.075, 1.04, v + 0.075, 2.77, 5.13, (0, color), 95, bottom=True)
    for h in (2.795, 5.045):
        g.box(0.386, v - 0.083, 1.046, v + 0.083, h, h + 0.057, BRASS, 95, bottom=True)

    class Side:
        def __init__(self, sign):
            self.sign = sign

        def quad(self, *args):
            g.quad(
                *[
                    (0.715 - self.sign * y, v + self.sign * x, h)
                    for x, y, h in args[:4]
                ],
                *args[4:],
            )

    for sign in (-1, 1):
        for i, letter in enumerate("HÔTEL"):
            _letters(
                Side(sign),
                letter,
                0.087,
                0.0,
                4.81 - 0.437 * i,
                0.47,
                0.063,
                95,
                (14, (203, 180, 118)),
            )


def valance(g, w, h, depth):
    # Red piping on the sea-green blind of Aux Cadrans.
    length = w - 0.18
    pitch = length / round(length / 0.31)
    x = depth + 0.018
    bottom = max(2.24, h - 0.884) - 0.113
    for i in range(round(length / pitch)):
        v = length * 0.5 - i * pitch
        for j in range(6):

            def point(k, v=v):
                return x, v - k * pitch / 6, bottom - 0.044 - 0.065 * sin(k * pi / 6)

            a, b = point(j), point(j + 1)
            g.quad(a, b, (x, b[1], bottom), (x, a[1], bottom), (0, (158, 49, 44)), 95)


def extras(m, chosen, c):
    for street, seed, kind, title, x, z, y, w, depth, _ in chosen:
        p = np.array([x, z])
        _, _, t, u, r = m.faces[m.frontage.nearest(s.Point(p))]
        g = Mesh(lambda x: x)
        if title == "AUX CADRANS" and depth:
            h = np.clip(
                r["base"] + 1.14 * (r["haut"] - r["base"]) / r["etages"] - y - 0.111,
                2.875,
                3.415,
            )
            valance(g, w, h, depth)
            c.add(g, p, u, -t, y, street, seed, "lambrequin")
        if (
            kind == "hotel"
            and r["haut"] - y > 5.47
            and m.distance(p[None, :])[0] < -1.6
        ):
            v = -w * 0.5 + 0.27
            shape = s.LineString([p - t * v + u * 0.16, p - t * v + u * 1.05]).buffer(
                0.1
            )
            if not m.occupied(shape, True):
                blade(g, v, seed)
                c.add(g, p, u, -t, y, street, seed, "drapeau")
        if kind in STOCK and depth > 0.94:
            # Stay under the awning already reserved by shops.shops(), clear of doors.
            d = min(1.16, depth - 0.08)
            right = min(w * 0.5 - 0.24, 2.54)
            corners = np.array(
                [p + u * a - t * b for a in (0.21, d) for b in (0.8, right)]
            )
            heights = [m.ground.height(*q) for q in corners]
            if m.distance(corners).max() > -1.54 or np.ptp(heights) > 0.082:
                continue
            g = StallMesh(lambda x: x)
            _stalls(g, STOCK[kind], seed, 0.8, right, d, (48, (57, 68, 61)))
            if 132 in g.batches:
                g.batches[95].extend(g.batches.pop(132))
            c.add(g, p, u, -t, np.mean(heights), street, seed, "étal", seat=True)
    print("Hôtels", c.types["drapeau"], "étals", c.types["étal"])
