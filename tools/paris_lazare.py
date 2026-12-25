"""Two entrance courts, the former hotel link and the oblique station sheds."""

from math import sin, cos, pi
from paris_halles_mesh import FAR, MID, CLOSE, STONE, LIME, WARM, SHADE
from paris_montmartre import lettering
from paris_eglises import dial, roof
from paris_paroisses import offset, CHALK, ZINC
from paris_ordres import LEAD, SLATE, SKY, side
from paris_eustache import arc
from paris_gares import elevated
from paris_quais import STEEL, PANEL, GIRDER, TEAL, band, pitch, span, bed


def clocks(g, u, z, b):
    # A cluster of tilted clock faces in the Havre forecourt. The spacing
    # and hands are interpretations, not a scan of the artwork.
    bronze = (43, (89, 69, 46))
    g.box(u - 0.67, z - 0.67, u + 0.67, z + 0.67, b - 0.94, b + 1.23, STONE)
    g.post((u, z), 0.221, b + 1.16, b + 6.08, bronze, FAR, 8)
    for i in range(13):
        t = i * 2.39
        y = b + 1.72 + i * 0.348
        r = 0.409 + 0.038 * (i % 3)
        f = lambda a, h, d=0: (
            u + a * cos(t) + (0.39 + d) * sin(t),
            z - a * sin(t) + (0.39 + d) * cos(t),
            h,
        )
        arc(g, f, 0, y, r, 0.082, 0.14, bronze, MID, 12, True)
        for j in range(12):
            q = j * pi / 6
            p = q + pi / 6
            g.tri(
                f(0, y, 0.09),
                f(r * cos(q), y + r * sin(q), 0.09),
                f(r * cos(p), y + r * sin(p), 0.09),
                CHALK,
                MID,
            )
        for a, s in ((i, 0.81), (i * 1.72, 0.53)):
            g.beam(
                f(0, y, 0.128), f(s * r * sin(a), y + s * r * cos(a), 0.128), 0.05, bronze, CLOSE
            )


def terminal(g, x1, x2, z, b, h):
    f = side(z)
    x = (x1 + x2) * 0.5
    main = b + 21.4
    g.box(x1, 37.14, x2, z, b - 1.6, main, STONE, cap=SLATE)
    # Mansard folds and central clock. The west range rises above the
    # public front. Only the set back offices reach the high west crest.
    width = x2 - x1
    half = width * 0.5
    for v in (x1 + 6, x2 - 6):
        g.box(v - 6, 40.31, v + 6, z + 0.71, b - 1.46, main + 0.94, WARM, cap=SLATE)
        q = offset(f, v, 0.71)
        for y in (b + 5.9, b + 16.07, main - 0.11, main + 0.8):
            g.beam(q(-6.14, y, 0.17), q(6.14, y, 0.17), 0.47, LIME, FAR)
        pitch(g, q, 0, b + 6.46, 3.55, b + 12.44, 2.77, PANEL, LIME, 7, 0.13)
        pitch(g, q, 0, b + 0.19, 3.06, b + 4.49, 1.05, PANEL, LIME, 5, 0.13)
        for j in (-1, 0, 1):
            band(g, q, j * 1.55 - 0.48, j * 1.55 + 0.48, main - 4.1, main - 1.12, PANEL)
        # Hip roof on the projecting pavilion.
        corners = [(v - 6, 40.2), (v + 6, 40.2), (v + 6, z + 0.91), (v - 6, z + 0.91)]
        inner = [(v - 4, 42), (v + 4, 42), (v + 4, z - 1.91), (v - 4, z - 1.91)]
        for j in range(4):
            g.quad(
                (*corners[j - 1], main + 0.91),
                (*corners[j], main + 0.91),
                (*inner[j], h),
                (*inner[j - 1], h),
                SLATE,
            )
        g.box(v - 4, 42, v + 4, z - 1.91, h - 0.1, h, LEAD)
        dial(g, offset(q, 0, -0.8), 0.94, main + 2.32)
    roof(g, True, x1 + 12.05, x2 - 12.05, 7.44, main, h - 1.12, z - 7.35, SLATE)
    n = 9 if width > 60 else 7
    w = (width - 24.16) / n
    for i in range(n):
        pos = x + (i - 0.5 * (n - 1)) * w
        pitch(g, f, pos, b - 0.3, 0.386 * w, b + 4.32, 1.31, PANEL, WARM, 5, 0.18)
        for j in (-1, 1):
            u = pos + j * 0.166 * w
            band(g, f, u - 0.124 * w, u + 0.124 * w, b + 8.1, b + 14.76, PANEL)
            band(g, f, u - 0.124 * w, u + 0.124 * w, b + 17.33, b + 20.38, PANEL)
        g.beam(f(pos, b + 11.64, 0.18), f(pos + 0.04, b + 11.79, 0.18), 0.4, WARM, CLOSE)
        if i < n - 1:
            a = pos + 0.5 * w
            g.beam(f(a, b + 7.82, 0.18), f(a, b + 15.97, 0.18), 0.56, LIME, MID)
            g.beam(f(a - 0.39, b + 15.91, 0.24), f(a + 0.39, b + 15.91, 0.24), 0.4, LIME, MID)
        g.beam(
            f(pos - 0.34 * w, b + 11.71, 0.15), f(pos + 0.34 * w, b + 11.71, 0.15), 0.19, LIME, MID
        )
    for t in (b + 6.12, b + 7.91, b + 16.29, main - 0.11):
        g.beam(f(x - half + 11.91, t, 0.19), f(x + half - 11.91, t, 0.19), 0.46, LIME, MID)
    g.box(x - 2.37, z - 0.89, x + 2.37, z + 0.63, b + 16.51, main + 0.83, LIME, FAR)
    dial(g, offset(f, x, 0.66), 1.49, b + 19.16)
    lettering(g, offset(f, x), "GARE SAINT LAZARE", b + 6.43, 0.231, 0.25, SHADE)
    for j in range(14):
        a = x - half + 13.3 + (width - 26.6) * j / 13
        g.beam(f(a, main + 0.91, -0.79), f(a, main + 1.72, -1.47), 0.54, STEEL, MID)


def lazare(g, h):
    b = h["street"]
    level = h["rail"]
    # Blade of the station fan in local coordinates. The distance from
    # the square concourse to the inclined rear screen grows eastward.
    v = (0.396, 0.91825)
    for i in range(12):
        dx = -78.37 + 14.86 * i
        length = 130 + 0.389 * dx
        for j in (-1, 0, 1):
            bed(
                g,
                (dx + j * 4.63, -11.64),
                (-v[0], -v[1]),
                length,
                2.0,
                level,
                j != 0,
                j == 1 and i in (0, 5, 8),
            )
    # Front and rear edge of each of the five principal glazed roofs.
    for i, (u, w, t) in enumerate(
        (
            (-57.8, 46.62, h["first"]),
            (-15.53, 37.48, h["second"]),
            (12.48, 18.16, 31.02),
            (43.32, 43.04, 35.81),
            (79.91, 29.7, 26.24),
        )
    ):
        x = (u - 4.46) / v[1]
        z = -11.24 - abs(w) * 0.214
        x -= w * 0.093
        length = 129.47 + 0.40 * x - 0.228 * w
        end = (x - length * v[0], z - length * v[1])
        sill = 25.69 if i < 4 else 20.86
        span(g, end, (x, z), w, sill, t, TEAL, SKY, ZINC, max(4, round(length / 12)), level)
        # Clear access below the rear screen.
        axis = lambda a, y, d=0: (end[0] + v[1] * a - v[0] * d, end[1] - v[0] * a - v[1] * d, y)
        r = w * 0.493
        g.tri(axis(-r, sill), axis(r, sill), axis(0, t), PANEL, FAR)
        for j in range(-5, 6):
            a = j * r / 6
            g.beam(
                axis(a, sill, 0.11), axis(a, t - abs(a) / r * (t - sill), 0.11), 0.175, GIRDER, MID
            )
    # Lower transversal concourse and the inner canopies.
    span(
        g,
        (-102.42, -0.19),
        (101.13, -0.19),
        19.43,
        20.32,
        h["iron"] + 0.84,
        GIRDER,
        SKY,
        ZINC,
        16,
        level,
    )
    span(
        g,
        (-101.75, 30.31),
        (97.97, 30.31),
        19.97,
        20.1,
        h["hall"] + 1.19,
        GIRDER,
        SKY,
        ZINC,
        16,
        level,
    )
    g.box(-103.43, 9.79, 102.74, 20.03, b - 2, 30.53, STONE)
    roof(g, True, -103.46, 102.75, 5.21, 30.58, h["roof"], 14.91, ZINC)
    elevated(g, lambda u, y, d=0: (u, 9.79 - d, y), 38, -100.43, 5.25, level, 30.51)
    g.box(-113.93, -33.5, -100.81, 37.18, b - 3, h["side_w"] - 2.0, WARM, cap=ZINC)
    g.box(98.39, 4.76, 106.34, 36.98, b - 2, h["east"], STONE, cap=ZINC)
    g.box(-108.73, 18.57, -48.86, 36.78, 26.88, h["side_w"], STONE, cap=LEAD)
    for x1, x2, z, y in ((-48.89, -108.69, 18.57, 27.83), (-108.41, -49.33, 36.78, 34.09)):
        from paris_halles_mesh import plane

        panel, width = plane((x1, z), (x2, z))
        for row in range(2):
            for i in range(13):
                u = width * (0.5 + i) / 13
                floor = y + row * 4.4
                band(g, panel, u - 1.11, u + 1.11, floor, floor + 3.26, PANEL, 0.21)
    elevated(
        g, lambda u, y, d=0: (-113.93 - d, u, y), 13, -32.83, 5.27, b, h["side_w"] - 2.0, 6.0, 5
    )
    terminal(g, -110.33, -48.76, 52.74, b, 36.61)
    terminal(g, 42.85, 100.63, 51.25, b, h["side_e"])
    clocks(g, 72.31, 63.8, b)
    # Glass and metal link to the hotel over the former carriage drive.
    g.box(-48.79, 39.58, 42.88, 48.69, b - 1.23, 24.31, STONE)
    roof(g, True, -48.84, 42.89, 4.71, 24.38, h["bridge"], 44.15, SLATE)
    elevated(g, side(48.69), 17, -48.59, 5.34, b, 24.29, 6)
    g.box(-5.4, 48.76, -0.81, 67.52, b + 5.68, b + 6.04, TEAL, FAR, STEEL, True)
    g.box(-5.28, 48.79, -0.93, 67.51, b + 6.11, b + 9.92, PANEL, FAR, TEAL, True)
    for x in (-5.35, -0.84):
        for j in range(10):
            z = 49.21 + j * 1.976
            g.beam((x, z, b + 5.76), (x, z, b + 10.11), 0.16, TEAL, FAR)
        for y in (b + 6.36, b + 7.42, b + 9.35, b + 10.11):
            g.beam((x, 48.73, y), (x, 67.51, y), 0.148, TEAL, MID)
    roof(g, False, 48.88, 67.48, 2.42, b + 9.98, b + 10.56, -3.11, TEAL)
