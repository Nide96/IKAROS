"""Cour Napoléon. Attic, sculpture and zinc detail above the resident vaults."""

from math import pi
from paris_halles_mesh import FAR, MID, CLOSE, STONE, LIME, WARM
from paris_inval_cour import prism
from paris_ordres import SLATE, SHUTTER, PANE, tympanum, column
from paris_paroisses import course, offset
from paris_eustache import arc
from paris_quais import pitch, band
from paris_portes import figure
from paris_statues import robed
from paris_industrial import lathe

CHALK = (21, (223, 207, 181))
RIB = (43, (115, 124, 141))
CAP = (43, (89, 94, 104))
HONEY = (21, (186, 167, 134))


def pediment(g, f, r, h, grand, side):
    # A full attic depth conceals the blank angular frieze of the older LOD.
    face = offset(f, 0, 1.401)
    for s in (-1, 1):
        a, b = f(r * s, 35.863, 1.392), f(0, 35.863 + h, 1.392)
        g.quad(a, b, f(0, 35.863 + h, -0.272), f(r * s, 35.863, -0.272), SLATE, FAR)
    tympanum(g, face, 35.86, r, h, 0.468)
    for j in range(-4, 5):
        x = j * r * 0.184
        t = h * (0.823 - 0.151 * abs(j))
        figure(g, face, x, 36.093, t, -1 if j > 0 else 1, 0.527, 1 if j == 0 else 2, CHALK, WARM)
        if abs(j) in (2, 3):
            s = 1 if j > 0 else -1
            g.tri(
                face(x, 36.421, 0.579),
                face(x + s * t * 0.772, 36.118, 0.597),
                face(x + s * t * 0.103, 36.835, 0.616),
                LIME,
                CLOSE,
            )
    for j in range(-7, 8):
        u = j * r / 8.31
        course(g, face, u - 0.171, u + 0.17, 35.315, 0.331, 0.612, LIME, CLOSE)
    if grand:
        # Three arched upper windows and four groups in front of the piers.
        prism(g, f, -r - 0.143, r + 0.143, -0.088, 1.403, 28.376, 35.85, STONE, FAR)
        for u in (-6.603, 0, 6.603):
            pitch(g, face, u, 29.178, 1.645, 32.86, 1.802, PANE, SHUTTER, 6, 0.108)
            arc(g, face, u, 32.86, 1.704, 0.287, 0.422, LIME, MID, n=14, rise=1.829)
            for s in (-1, 1):
                band(
                    g,
                    face,
                    u + 1.838 * s - 0.158,
                    u + 1.838 * s + 0.158,
                    29.062,
                    32.892,
                    LIME,
                    0.304,
                    MID,
                )
            for y in (30.291, 31.406):
                g.beam(face(u - 1.621, y, 0.261), face(u + 1.621, y, 0.261), 0.079, SHUTTER, CLOSE)
        for i, u in enumerate((-10.158, -3.393, 3.393, 10.158)):
            prism(g, face, u - 0.994, u + 0.994, -0.242, 1.276, 28.598, 29.386, LIME, FAR)
            robed(
                g,
                face(u, 29.35, 0.664),
                5.223,
                0 if side < 0 else pi,
                ("allegory", "nymph", "saint", "nymph")[i],
                lean=1 if i < 2 else -1,
                depth=0.68,
            )
            for s in (-1, 1):
                g.beam(
                    face(u + s * 0.721, 29.39, 0.33),
                    face(u + s * 0.721, 34.83, 0.33),
                    0.16,
                    WARM,
                    CLOSE,
                )
        course(g, face, -r - 0.63, r + 0.63, 28.629, 0.52, 1.17, LIME)
        for s in (-1, 1):
            for u in (3.453, 10.034):
                x, z, _ = face(s * u, 19, 0.044)
                column(g, x, z, 18.614, 28.391, 0.387, FAR, n=10)
        # Bridge the offset attic back to the original front over the columns.
        prism(g, f, -r - 0.37, r + 0.37, -0.115, 1.945, 27.977, 28.474, WARM, FAR)
        for i in range(-3, 4):
            u = i * 2.557
            figure(g, f, u, 17.334, 1.418, 1 if i < 0 else -1, 1.132, 2)
    else:
        prism(g, f, -r - 0.242, r + 0.242, -0.061, 1.404, 35.082, 35.86, STONE)
        for s in (-1, 1):
            x = s * 5.984
            g.beam(f(x, 29.123, 0.573), f(x, 34.72, 0.573), 0.414, CHALK, MID)
            arc(g, f, x, 31.952, 0.469, 0.126, 0.936, LIME, CLOSE, 14, True)


def crown(g, x, z, w, d, h, ref, side, grand, clock=False):
    # Follow the same four setbacks as the curved slate shell in paris_louvre.
    m = min(w, d)

    def outline(a, c):
        return [
            (x + a * (w - v * m) / 2, z + c * (d - v * m) / 2, 35.56 + (h - 35.56) * t + 0.097)
            for t, v in ((0, 0), (0.32, 0.08), (0.67, 0.185), (0.90, 0.32), (1, 0.51))
        ]

    for s in (-1, 1):
        for i in range(-4, 5):
            if not (clock and s < 0 and abs(i) <= 1):
                g.strips(outline(s, i / 5), 0.113, RIB, MID)
            g.strips(outline(i / 5, s), 0.106, RIB, MID)
        for t in (-1, 1):
            g.strips(outline(s, t), 0.221, RIB, FAR)
            # Cornice and paired flues above the large existing chimneys.
            a, b = x + s * w * 0.34, z + t * d * 0.34
            g.box(a - 0.918, b - 0.953, a + 0.918, b + 0.953, h - 2.418, h - 1.841, LIME, FAR)
            for u in (-0.384, 0.384):
                lathe(
                    g,
                    a + u,
                    b,
                    [
                        (h - 1.871, 0.266),
                        (h - 1.536, 0.255),
                        (h - 0.733, 0.237),
                        (h - 0.666, 0.297),
                    ],
                    HONEY,
                    MID,
                    8,
                    True,
                )
        y = h + 0.576
        g.beam(
            (x - 0.236 * w, z + s * 0.222 * d, y),
            (x + 0.236 * w, z + s * 0.222 * d, y),
            0.163,
            CAP,
            FAR,
        )
        g.beam(
            (x + s * 0.225 * w, z - 0.236 * d, y),
            (x + s * 0.225 * w, z + 0.236 * d, y),
            0.163,
            CAP,
            FAR,
        )
        for j in range(-7, 8):
            u = x + w * 0.0304 * j
            g.post((u, z + s * 0.214 * d), 0.043, y - 0.145, y + 0.789, RIB, CLOSE, n=5)
        g.beam(
            (x - 0.22 * w, z + s * 0.214 * d, y + 0.752),
            (x + 0.22 * w, z + s * 0.214 * d, y + 0.752),
            0.067,
            RIB,
            MID,
        )
    if clock:
        return
    if abs(ref - h) > 2.51:
        raise ValueError("Pavilion apex diverges from the roof returns")
    # Two flank dormers on each steep roof. Keep the centre clear of the crest.
    for sign in (-1, 1):
        a = x + sign * w * 0.271
        b = z - side * d * 0.408
        g.box(
            a - 1.217,
            b - 1.418,
            a + 1.217,
            b + 1.418,
            39.14,
            43.04 if grand else 41.85,
            STONE,
            FAR,
            cap=SLATE,
        )
        f = lambda u, h, t=0: (a - side * u, b - side * (1.418 + t), h)
        u = 42.15 if grand else 41.033
        pitch(g, f, 0, 39.533, 0.765, u, 0.792, PANE, SHUTTER, 4, 0.151)
        arc(g, f, 0, u, 0.783, 0.188, 0.279, LIME, MID, n=10)
        tympanum(g, f, u + 0.907, 1.37, 0.782, 0.318)


def napoleon(g, h):
    for s in (-1, 1):
        rear = -72 if s < 0 else 73
        for x, key in [
            (-78, "nw" if s < 0 else "sw"),
            (1, "north" if s < 0 else "south"),
            (78, "ne" if s < 0 else "se"),
        ]:
            grand = x == 1
            w, d, t = (24, 21, 52.3) if grand else (17, 18, 46.6)
            z = rear + (0 if grand else 0.1 * s)
            f = lambda u, y, v=0: (x - s * u, z - s * (d / 2 + v), y)
            pediment(g, f, (w - 0.77) / 2, 4.27 if grand else 3.48, grand, s)
            crown(g, x, z, w, d, t, h["roof_" + key if grand else "roof_angle_" + key], s, grand)
        # Four lower gallery roofs, with each profile folded away from the
        # courtyard. Preserve the open ground floor and the glass atria.
        front, back = (-65, -84) if s < 0 else (66, 87)
        for left, right in ((-69.57, -10.93), (12.93, 69.57)):
            for k in range(1, 21):
                u = left + (right - left) * k / 21
                e = (back - front) * 0.21
                g.strips(
                    [(u, front, 30.553), (u, front + e, 34.763), (u, (front + back) * 0.5, 35.939)],
                    0.113,
                    RIB,
                    MID,
                )
            for k in (3, 7):
                a = left + (right - left) * k / 10
                z = front + (back - front) * 0.658
                g.box(a - 1.261, z - 0.634, a + 1.261, z + 0.634, 33.228, 38.326, STONE, FAR)
                g.box(a - 1.452, z - 0.81, a + 1.452, z + 0.81, 38.326, 38.653, LIME, FAR)
                for j in (-1, 0, 1):
                    g.post((a + 0.752 * j, z), 0.217, 38.653, 39.466, HONEY, MID, n=8)
    crown(g, 137.875, 0, 29.65, 23.6, 52.5, h["roof_sully"], -1, True, True)
    # Sully keeps its clock, bellcup and the gateway to the Cour Carrée.
    f = lambda u, y, d=0: (123.05 - d, u, y)
    for s in (-1, 1):
        for i in range(3):
            u = s * (5.236 + i * 1.973)
            robed(
                g,
                f(u, 36.042, 1.084),
                3.397,
                pi / 2,
                "saint" if i % 2 else "allegory",
                lean=-s,
                depth=0.69,
            )
            prism(g, f, u - 0.814, u + 0.814, 0.252, 1.717, 35.594, 36.081, LIME, MID)
