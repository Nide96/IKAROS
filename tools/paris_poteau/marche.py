"""Stepped storefronts and open-air displays around the Poteau food market."""

import numpy as np
import shapely as s
import shops
from paris_douze_axes.extras import StallMesh
from paris_halles_mesh import Mesh
from paris_montorgueil_marche import _bistrot, _letters, _stalls
from sector import within
from street_furniture import lantern

HIGH = 52
MID = 95
PIN = (0, (42, 50, 53))
CANVAS = (0, (216, 210, 187))
GOLD = (49, (186, 144, 82))


def hillside(m, chosen, taken, c):
    # These windows follow steeper streets. Use short level units, a stepped
    # stone threshold and an offset base rather than tilting the lintel.
    corners = {
        1877343572: (5.82, 3.54),
        4784099428: (5.46, 3.32),
        3250858065: (5.86, 3.37),
        6205585926: (5.22, 3.41),
    }
    for p, k, n, i in m.entries:
        if i not in corners or any(row[1] == i for row in chosen):
            continue
        _, _, _, f, station, _, _ = shops.offer(m, p, k, n, i)
        a, b, t, u, r = m.faces[f]
        w, h = corners[i]
        p = a + t * np.clip(station, w / 2 + 0.24, np.linalg.norm(b - a) - w / 2 - 0.24)
        depth = 1.49
        pts = [
            p + t * side + u * out
            for side, out in [
                (-w / 2, 0.034),
                (w / 2, 0.034),
                (w / 2, depth),
                (-w / 2, depth),
            ]
        ]
        shape = s.Polygon(pts)
        if (
            m.occupied(shape, True)
            or m.distance(pts).max() > -0.4
            or any(s.distance(shape, q) < 0.18 for x, z, q in taken)
        ):
            continue
        heights = np.array(
            [m.ground.height(*(p + t * j + u * 0.21)) for j in [-w / 2, 0, w / 2]]
        )
        y = heights[1] + 0.125
        assert np.ptp(heights) < 0.63 and heights.max() < y + 0.256
        g = Mesh(lambda x: x)
        title, _ = shops.facade(g, w, h, heights.min() - y - 0.129, k, n, i, depth)
        g.box(0.108, -0.642, 0.439, 0.642, -0.23, 0.019, (8, (156, 149, 137)), MID)
        g.box(0.105, -0.735, 0.705, 0.735, -0.31, -0.069, (8, (143, 134, 121)), HIGH)
        for v in (-w * 0.32, w * 0.32):
            g.box(
                0.103,
                v - 0.13,
                0.257,
                v + 0.13,
                2.25,
                2.39,
                (14, (191, 129, 67)),
                MID,
                bottom=True,
            )
        c.add(g, p, u, -t, y, r["nom"], i, title)
        chosen.append([r["nom"], i, k, title, *p, y, w, depth, 0])
        taken.append((*p, shape))
        print("Pente", n, p, heights)


def stalls(m, chosen, c):
    # Additional counters on the opposite side of the door to the XI/XII
    # standard display. Footprint remains within the checked blind.
    counters = {
        1668459654: "primeur",
        1668462159: "poisson",
        2082018762: "boulangerie",
        1668461471: "fromage",
        10108347883: "fromage",
        1877345055: "boulangerie",
    }
    for row in chosen:
        street, seed, kind, title, x, z, y, w, dep, terrace = row
        if not dep or not (
            street in ("Rue du Poteau", "Rue Duhesme") or seed in counters
        ):
            continue
        p = np.array([x, z])
        _, _, t, u, r = m.faces[m.frontage.nearest(s.Point(p))]
        h = np.clip(
            r["base"] + 1.14 * (r["haut"] - r["base"]) / r["etages"] - y - 0.111,
            2.875,
            3.415,
        )
        if seed in counters:
            v0 = -min(w / 2 - 0.32, 3.82)
            for i, (left, right) in enumerate(
                [(v0, (v0 - 0.8) * 0.5 - 0.02), ((v0 - 0.8) * 0.5 + 0.02, -0.8)]
            ):
                corners = np.array(
                    [p + u * a - t * b for a in (0.21, 1.34) for b in (left, right)]
                )
                heights = np.array([m.ground.height(*q) for q in corners])
                if m.distance(corners).max() > -0.67 or np.ptp(heights) > 0.136:
                    continue
                g = StallMesh(lambda x: x)
                _stalls(
                    g, counters[seed], seed + i, left, right, 1.34, (48, (75, 55, 43))
                )
                if 132 in g.batches:
                    g.batches[MID].extend(g.batches.pop(132))
                c.add(g, p, u, -t, np.mean(heights), street, seed, "étal", seat=True)
        if seed not in {
            1668852308,
            4314637151,
            1668774923,
            1668459654,
            1668462159,
            1668463023,
            10108347883,
            1668461471,
            2082018762,
        }:
            continue
        g = Mesh(lambda x: x)
        # Shared textile edge with a local menu, lettering and flush bulbs.
        top = h - 0.501
        lip = max(2.24, top - 0.383)
        if seed == 1668852308:
            pitch = (w - 0.18) / 7
            for j in range(1, 7, 2):
                start = -w / 2 + 0.09 + j * pitch
                g.quad(
                    (0.164, start, top + 0.012),
                    (0.164, start + pitch, top + 0.012),
                    (dep, start + pitch, lip + 0.012),
                    (dep, start, lip + 0.012),
                    PIN,
                    MID,
                )
        strip = PIN if kind in shops.CAFES else CANVAS
        letters = CANVAS if kind in shops.CAFES else PIN
        g.wall(
            (dep + 0.014, w * 0.5 - 0.09),
            (dep + 0.014, -w * 0.5 + 0.09),
            lip - 0.241,
            lip + 0.008,
            strip,
            MID,
        )
        _letters(g, title, dep + 0.025, 0, lip - 0.105, w * 0.61, 0.038, HIGH, letters)
        for v in np.linspace(-w / 2 + 0.26, w / 2 - 0.26, 10):
            g.post(
                (dep - 0.25, v),
                0.048,
                lip - 0.032,
                lip + 0.086,
                (14, (185, 136, 78)),
                HIGH,
                6,
            )
            g.post((dep - 0.25, v), 0.057, lip + 0.081, lip + 0.117, GOLD, HIGH, 6)
        c.add(g, p, u, -t, y, street, seed, "lambrequin")
        if terrace or kind not in shops.CAFES:
            continue
        for sign in (-1, 1):
            for v in (1.43, 3.08):
                pt = p - t * (v * sign)
                base = m.ground.height(*(pt + u * 0.91))
                corners = np.array(
                    [pt + t * b + u * a for a in (0.46, 1.38) for b in (-0.81, 0.81)]
                )
                if (
                    m.distance(corners).max() > -0.84
                    or max(abs(m.ground.height(*q) - base) for q in corners) > 0.082
                ):
                    continue
                g = Mesh(lambda x: x)
                _bistrot(
                    g, seed + round(v) + sign, -0.773, 0.773, 1.423, (0, (108, 45, 43))
                )
                c.add(g, pt, u, -t, base, street, seed, "table", seat=True)
                row[-1] = 1
    print("Comptoirs ajoutés", c.types["étal"], "lambrequins", c.types["lambrequin"])


def light(m, taken, c):
    # Fill dark gaps on the surveyed pavements. A negative source identifier
    # distinguishes a composed lamp from a surveyed OSM point.
    poles = [
        np.array([x, z]) for _, _, kind, x, z, _ in c.stations if kind == "street_lamp"
    ]
    exclusions = s.STRtree([shape for _, _, shape in taken])
    items = s.STRtree([s.Point(x, z) for _, _, _, x, z, _ in c.stations])
    ranks = []
    for i, (a, b, t, u, row) in enumerate(m.faces):
        if row["distance"] < 4 or row["nom"] == "Rue du Poteau":
            continue
        rank = 0 if row["nom"] in shops.PRIMARY else 1
        ranks.append((rank, i, a, b, t, u, row))
    for _, i, a, b, t, u, row in sorted(ranks):
        p = (a + b) * 0.5
        if any(np.linalg.norm(q - p) < 18 for q in poles):
            continue
        offsets = np.arange(1.7, min(row["distance"] - 0.56, 5.0), 0.1)
        if not len(offsets):
            continue
        samples = p + offsets[:, None] * u
        valid = np.flatnonzero(m.distance(samples) < -0.94)
        if not len(valid):
            continue
        pt = samples[valid[-1]]
        obj = s.Point(pt)
        if (
            not within(pt)
            or m.occupied(obj)
            or m.near(exclusions, obj, 1.17)
            or m.near(m.trees, obj, 2.41)
            or m.near(items, obj, 1.92)
        ):
            continue
        if any(np.linalg.norm(q - pt) < 19 for q in poles):
            continue
        y = m.ground.height(*pt)
        if (
            y < 0
            or max(
                abs(m.ground.height(*(pt + dx * t + dz * u)) - y)
                for dx in (-0.19, 0.19)
                for dz in (-0.19, 0.19)
            )
            > 0.06
        ):
            continue
        g = Mesh(lambda x: x)
        lantern(g)
        c.add(g, pt, t, u, y, row["nom"], -1 - i, "street_lamp")
        poles.append(pt)
    print("Candélabres", len(poles))
