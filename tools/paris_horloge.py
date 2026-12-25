"""Clock of the Palais de la Cité and roofs south of the riverside towers."""

from math import sin, cos, tau
import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles import nearby
from paris_halles_mesh import FAR, MID, TRIM, STONE, WARM, LIME, circle, sides
from paris_ordres import LEAD, SLATE, SKY, RIB
from paris_eustache import arc
from paris_statues import frame, block, robed, bulb
from paris_quais import band
from paris_campus import perimeter, plans
from paris_dauphine import roof

BLUE = (0, (19, 50, 91))
ENAMEL = (0, (225, 222, 205))
GILT = (43, (216, 165, 73))
LIGHT = (0, (245, 207, 129))
PATINA = (43, (80, 76, 73))


def clock_street(source, patch, site):
    """Stop the apartment balconies at the south return of the clock tower."""
    f = Frame(*site["frame"])
    region = sh.transform(sh.box(86, -23, 109, 1), f.world)
    n = trimmed = 0
    for i, layer, detail, size, _, m in nearby(source, region.bounds):
        if layer == 3:
            u, v = f.local(m[:, ::2][:, :2]).T
            screen = (abs(u - 105.05) < 0.19) & (abs(v + 8.74) < 0.19)
            if screen.any():
                n += int(screen.sum())
                patch.replace(i, len(m), size, layer, detail, m[~screen])
        elif layer == 2 and len(m) in (2, 6) and np.isin(m["id"], (8, 24)).all():
            xz = m["p"][:, :, ::2].reshape(-1, 2).astype(float)
            uv = f.local(xz)
            if not (
                97.97 < max(uv[:, 0]) < 98.63
                and -14.55 < min(uv[:, 1]) < -14.23
                and 13.79 < max(uv[:, 1]) < 14.06
            ):
                continue
            # This strip consists of two vertical quads and a slab (or one
            # railing). Slide both endpoints along the same edge direction.
            shortened = m.copy()
            near = uv[:, 1] < 0
            uv[near, 0] -= 0.08073 * (-3.251 - uv[near, 1])
            uv[near, 1] = -3.251
            shortened["p"][:, :, ::2] = f.world(uv).reshape(-1, 3, 2)
            if (m["id"] == 24).all():
                shortened["uv"][:, :, 0] *= 0.608
            patch.replace(i, len(m), size, layer, detail, shortened)
            trimmed += len(m)
    if (n, trimmed) != (1, 16):
        raise ValueError(f"Unexpected tower crossovers: {n} trees, {trimmed} balcony faces")


def dial(g):
    # The hands are fixed architectural ornament, independent of flight time.
    p = frame(-1.481, (97.508, -10.038, 0))
    f = lambda u, h, t=0: p(u, t, h)
    center = 15.23
    block(g, p, -2.14, 2.14, -0.592, 0.508, 12.911, 17.292, BLUE, FAR)
    for h in (12.917, 17.169):
        block(g, p, -2.269, 2.269, 0.044, 0.887, h - 0.129, h + 0.131, GILT, FAR)
    for s in (-1, 1):
        block(g, p, s * 2.091 - 0.079, s * 2.091 + 0.079, 0.419, 0.672, 13.029, 17.12, GILT, MID)
        block(g, p, s * 1.718 - 0.399, s * 1.718 + 0.399, 0.384, 1.061, 13.345, 13.57, GILT, FAR)
        # Law and Justice, drawn at the angle of the stone window above.
        robed(
            g,
            p(s * 1.698, 0.714, 13.516),
            2.507,
            -1.481 - 0.21 * s,
            "nymph" if s > 0 else "saint",
            lean=-s,
            depth=0.68,
            reach=MID,
        )
        for h in (13.19, 16.788):
            bulb(g, p, (s * 1.715, 0.584, h), (0.169, 0.071, 0.165), LIGHT, MID, 8, 4)
        for x in (1.327, 1.683, 2.014):
            for i in range(7):
                h = 13.77 + 0.445 * i
                g.tri(
                    f(s * x - 0.048, h, 0.532),
                    f(s * x + 0.048, h, 0.532),
                    f(s * x, h + 0.096, 0.535),
                    LIGHT,
                    TRIM,
                )
    # A bronze sun and a white hour chapter on the deep blue wall.
    block(g, p, -1.28, 1.28, 0.486, 0.588, 13.977, 16.505, GILT, FAR)
    for r, depth, mat in [(1.161, 0.617, ENAMEL), (0.881, 0.656, BLUE)]:
        for a, b in sides(circle((0, 0), r, 48)):
            g.tri(
                f(0, center, depth),
                f(a[0], center + a[1], depth),
                f(b[0], center + b[1], depth),
                mat,
                FAR,
            )
    for r, d, w in [
        (0.159, 0.738, 0.084),
        (0.86, 0.694, 0.049),
        (1.122, 0.673, 0.059),
        (1.18, 0.697, 0.065),
    ]:
        arc(g, f, 0, center, r, w, d, GILT, MID, 48, True)
    roman = ("XII", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI")
    for j in range(24):
        a = tau * j / 24

        def at(u, r, d):
            return f(u * cos(a) + r * sin(a), center + r * cos(a) - u * sin(a), d)

        g.tri(
            at(-0.072, 0.207, 0.692), at(0.072, 0.207, 0.692), at(0.036, 0.837, 0.696), LIGHT, MID
        )
        if j % 2:
            continue
        chars = roman[j // 2]
        for k, ch in enumerate(chars):
            u = (k + 0.5 - len(chars) * 0.5) * 0.084
            if ch == "I":
                g.beam(at(u, 0.94, 0.642), at(u, 1.081, 0.642), 0.023, BLUE, TRIM)
            else:
                for s in (-1, 1):
                    g.beam(
                        at(u + 0.036 * s, 1.081, 0.642),
                        at(u - (0.034 * s if ch == "X" else 0), 0.94, 0.642),
                        0.022,
                        BLUE,
                        TRIM,
                    )
    for x, y, d in ((0.829, 0.52, 0.753), (-0.499, 0.42, 0.81)):
        g.beam(f(-x * 0.194, center - y * 0.194, d), f(x, center + y, d), 0.071, GILT, MID, 0.052)
    bulb(g, p, (0, 0.867, center), (0.094, 0.068, 0.094), LIGHT, MID, 10, 5)
    for h in (13.476, 16.814):
        block(g, p, -1.041, 1.041, 0.506, 0.629, h - 0.287, h + 0.272, GILT, MID)
        band(g, f, -0.97, 0.97, h - 0.236, h + 0.218, PATINA, 0.674, MID)
        for i in (-1, 0, 1):
            band(
                g,
                f,
                -0.754,
                0.754,
                h + 0.087 * i - 0.013,
                h + 0.087 * i + 0.014,
                LIGHT,
                0.706,
                TRIM,
            )


def horloge(g, h, site):
    dial(g)
    # Trim the cadastral outline into independent roof pitches. The holes in
    # the justice complex remain open and Sainte-Chapelle stays untouched.
    palace = max(next(iter(plans(site).values())).geoms, key=lambda t: t.area)
    palace = palace.simplify(0.121).buffer(-0.137, join_style="mitre")
    groups = [
        (-102, 1, -57, 37, "roof_wing"),
        (-56.92, 1, -13, 36.98, "roof_ouest"),
        (-12.92, 1, 25.9, 37, "roof_main"),
        (25.98, 1, 94.5, 11, "roof_middle"),
        (25.98, 11.08, 94.5, 37, "roof_hall"),
        (-101, 37.08, -38.5, 77.4, "roof_west"),
        (-38.41, 37.08, 9.3, 77.4, "roof_rear"),
        (9.38, 37.08, 91.7, 77.4, "roof_side"),
    ]
    for j, (x, z, c, d, key) in enumerate(groups):
        shape = palace.intersection(sh.box(x, z, c, d))
        for poly in sh.get_parts(shape):
            if poly.area < 6.12 or poly.geom_type != "Polygon":
                continue
            base = 30.953 + 0.059 * (j % 3)
            for a, b, _, w in perimeter(poly):
                g.wall(a, b, 30.472, base, WARM)
                if w > 5.04:
                    g.beam((*a, base), (*b, base), 0.147, RIB, MID)
            roof(g, poly, base, h[key], (SLATE, LEAD, (4, (87, 99, 111)))[j % 3], j)
    # Three ridges over the east hall, with seams in the sloped skylights.
    for j in range(3):
        x0 = 35.33 + j * 17.82
        low = h["roof_hall"] - 0.09
        for sign in (-1, 1):
            p = lambda r, u: (x0 + sign * 5.91 * r, u, low + 1.195 * (1 - r))
            g.quad(p(0, 15.2), p(1, 15.2), p(1, 32.41), p(0, 32.41), SKY, FAR)
            for k in range(9):
                z = 15.2 + 17.21 * k / 8
                g.beam(p(0, z), p(1, z), 0.14, RIB, MID)
            for z in (15.2, 32.41):
                g.tri(p(0, z), p(1, z), (x0, z, low), LEAD, FAR)
        g.beam((x0, 15.1, low + 1.237), (x0, 32.53, low + 1.237), 0.216, LIME, FAR)
    for x, z, key in [
        (-69, 15, "roof_wing"),
        (-61, 29, "roof_wing"),
        (-51.77, 9, "roof_ouest"),
        (-29, 34, "roof_ouest"),
        (-10.2, 19, "roof_main"),
        (17.67, 27, "roof_main"),
        (66.11, 5.91, "roof_middle"),
        (-45.08, 63.81, "roof_west"),
        (-12.56, 48.47, "roof_rear"),
    ]:
        if not palace.contains(sh.box(x - 1, z - 0.7, x + 1, z + 0.7)):
            continue
        y = h[key] + 2.281
        g.box(x - 1, z - 0.675, x + 1, z + 0.675, 30.58, y, STONE, FAR)
        g.box(x - 1.11, z - 0.788, x + 1.11, z + 0.788, y, y + 0.249, LIME, FAR)
        for a in (-0.624, 0, 0.624):
            g.post((x + a, z), 0.232, y + 0.249, y + 0.911, (0, (154, 102, 77)), MID, n=8)
