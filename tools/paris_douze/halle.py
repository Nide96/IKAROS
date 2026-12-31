"""Paris-Lyon. Two 43.6 m gables, their Polonceau trusses and the open platform fan.
Distances in metres from the south-west corner of the great train shed.
"""

from math import sin, cos, pi
from paris_halles_mesh import Mesh, FAR, MID, IRON, SLATE, ZINC, LIME
from paris_onze.venues import world
from paris_cite_letters import inscription

STEEL = (0, (70, 82, 86))
GREEN = (0, (54, 81, 75))
COPPER = (0, (131, 143, 128))
DARK = (0, (45, 50, 53))
BROWN = (0, (104, 77, 59))
DAYLIGHT = (0, (190, 207, 207), 235)
VITRE = (0, (81, 109, 119))
GLOW = (0, (231, 209, 160), 231)
CREAM = (0, (216, 210, 187))
BLUE = (0, (22, 57, 104), 232)
RED = (0, (183, 47, 45), 232)
WHITE = (0, (234, 237, 236), 232)
GRAPHITE = (0, (46, 54, 60), 232)
DARKGLASS = (0, (26, 36, 49), 233)
BALLAST = (0, (84, 76, 71))
SURFACE = (0, (158, 155, 146))
NEAR = 73
DETAIL = 143
TRANSFORM = world((6086.5, 1414.1), (0.763, 0.646))


def roof(g):
    # The central longitudinal skylights interrupt the two broad zinc roofs.
    for ridge in (21.8, 65.4):
        for sign in (-1, 1):

            def pt(x, v, dy=0):
                return ridge + sign * x, v, 34.65 - 0.428 * x + dy

            for j, (a, b, mat) in enumerate(
                [
                    (0, 2.1, SLATE),
                    (2.1, 13.3, VITRE),
                    (13.3, 18.55, ZINC),
                    (18.55, 21.8, SLATE),
                ]
            ):
                # Split the long panels to keep the near/far cluster centres local.
                for i in range(20):
                    s = 10 * i
                    t = s + 10
                    p = [pt(a, s), pt(a, t), pt(b, t), pt(b, s)]
                    if sign < 0:
                        p.reverse()
                    top = mat
                    if j == 1:
                        for k in range(4):
                            left = a + (b - a) * k / 4
                            right = left + 2.8
                            color = (
                                0,
                                [
                                    (103, 133, 145),
                                    (111, 137, 148),
                                    (92, 119, 130),
                                    (100, 126, 139),
                                ][(k + 3 * i + i // 3) % 4],
                            )
                            q = [pt(left, s), pt(left, t), pt(right, t), pt(right, s)]
                            g.quad(*(q if sign > 0 else q[::-1]), color)
                    else:
                        g.quad(*p, top)
                    g.quad(
                        *[(x, z, y - 0.14) for x, z, y in p[::-1]],
                        DAYLIGHT if j == 1 else STEEL
                    )
            for x in (2.12, 4.91, 7.71, 10.51, 13.33, 18.54):
                g.beam(pt(x, 0, 0.065), pt(x, 200, 0.065), 0.136, GREEN, MID)
                g.beam(pt(x, 0, -0.23), pt(x, 200, -0.23), 0.16, GREEN, MID)
            for j in range(81):
                v = j * 2.5
                g.beam(
                    pt(2, v, 0.07),
                    pt(13.45, v, 0.07),
                    0.145 if j % 4 else 0.24,
                    STEEL,
                    MID,
                )
                if j % 4:
                    g.beam(pt(2, v, -0.24), pt(13.45, v, -0.24), 0.135, GREEN, DETAIL)
            for i in range(21):
                v = i * 9.97 + 0.25
                g.beam(pt(0, v, -0.29), pt(21.75, v, -0.29), 0.34, GREEN, FAR, 0.43)

                # Inclined struts, ties, crossing rods and cast capitals
                def tie(a):
                    return ridge + sign * a, v, 23.05 + 0.087 * a

                g.beam(tie(0), tie(21.67), 0.166, STEEL, MID)
                for k in range(4):
                    x = k * 5.40
                    g.beam(tie(x), pt(x + 5.40, v, -0.38), 0.162, GREEN, MID)
                    if k or sign == 1:
                        g.beam(tie(x), pt(x, v, -0.38), 0.128, GREEN, MID)
                    if k < 3:
                        g.beam(pt(x, v, -0.38), tie(x + 5.4), 0.088, STEEL, DETAIL)
                if i % 2 == 1:
                    g.beam(tie(9), (ridge + sign * 9, v, 21.6), 0.072, STEEL, DETAIL)
                    g.box(
                        ridge + sign * 9 - 0.22,
                        v - 1.1,
                        ridge + sign * 9 + 0.22,
                        v + 1.1,
                        21.47,
                        21.63,
                        GLOW,
                        MID,
                        bottom=True,
                    )
            # Glazed fan ends with folding steel seams and two levels of windows.
            for i in range(16):
                x = i * 1.36
                b = x + 1.36
                y0 = pt(x, 200)[2]
                y1 = pt(b, 200)[2]
                a = ridge + sign * x
                c = ridge + sign * b
                for z, side in ((199.97, 1), (199.80, -1)):
                    p = [(a, z, 19.65), (c, z, 19.65), (c, z, y1), (a, z, y0)]
                    g.quad(
                        *(p if sign * side > 0 else p[::-1]),
                        (
                            0,
                            (83 + 6 * (i % 3), 101 + 5 * (i % 3), 112 + 5 * (i % 3)),
                            230 if i % 4 == 0 else 0,
                        )
                    )
                g.beam((c, 200, 19.6), (c, 200, y1), 0.16, GREEN, MID)
                for y in (22.3, 24.84, 27.2, 29.52, 31.9):
                    if y < y1 - 0.08:
                        g.beam((a, 200, y), (c, 200, y), 0.116, STEEL, MID)
            g.beam(pt(0, 200, 0.11), pt(21.8, 200, 0.11), 0.41, GREEN, FAR)
        g.box(ridge - 1.0, 0, ridge + 1, 200, 34.15, 35.42, STEEL, FAR, cap=ZINC)
        for i in range(40):
            v = 5 * i
            g.box(
                ridge - 1.15,
                v + 0.15,
                ridge + 1.15,
                v + 4.85,
                35.43,
                35.63,
                COPPER,
                MID,
            )
    g.box(-0.12, 199.63, 87.32, 200.3, 19.14, 19.76, GREEN, bottom=True)
    for x in (0, 43.6, 87.2):
        g.box(x - 0.28, 0.12, x + 0.28, 200.16, 24.89, 25.64, GREEN, bottom=True)
        for i in range(1, 21):
            v = 0.25 + 9.97 * i
            if x == 43.6 and i < 3:
                continue
            foot = 41.37 if x == 43.6 else x
            if x != foot:
                g.beam((foot, v, 22.07), (x, v, 25.08), 0.321, GREEN, FAR)
            g.box(foot - 0.24, v - 0.24, foot + 0.24, v + 0.24, 12.12, 25.23, GREEN)
            for a, b, w in (
                (12.24, 13.21, 0.43),
                (13.18, 13.36, 0.51),
                (21.89, 22.26, 0.39),
                (24.5, 25.0, 0.61),
            ):
                g.box(foot - w, v - w, foot + w, v + w, a, b, STEEL, MID)
            for sign in (-1, 1):
                g.beam(
                    (foot, v, 21.93), (foot, v + sign * 3.1, 24.91), 0.22, GREEN, MID
                )
                if 0 < foot + sign * 4 < 87:
                    g.beam(
                        (foot, v, 21.93), (foot + sign * 4, v, 26.57), 0.22, GREEN, MID
                    )
    # Cover misclassified apartment frontages of the two longitudinal walls.
    for x, dx in ((0.09, 1), (87.05, -1)):
        for i in range(20):
            s = 10 * i
            g.box(x - 0.085, s, x + 0.085, s + 10, 11.75, 24.98, (8, (173, 153, 129)))
            g.box(
                x - 0.24,
                s - (0.045 if i == 0 else 0),
                x + 0.24,
                s + 10 + (0.045 if i == 19 else 0),
                18.52,
                18.95,
                LIME,
                MID,
                bottom=True,
            )
            for j in range(4):
                p = x + 0.11 * dx
                v = s + j * 2.5
                g.wall((p, v + 0.23), (p, v + 2.26), 19.6, 24.25, VITRE, MID)
                g.wall(
                    (p, v + 0.23),
                    (p, v + 2.26),
                    12.46,
                    17.92,
                    (0, (60, 67, 66), 230 if i % 3 == 0 else 0),
                    MID,
                )
    # Lower transverse gallery on the north side.
    g.box(87.16, 170.3, 142.8, 194.82, 10.5, 19.36, STEEL, cap=ZINC)
    for i in range(8):
        x = 87.3 + 6.94 * i
        for s in (-1, 1):
            g.quad(
                (x + 3.47, 170.3, 21.47),
                (x + 3.47, 194.83, 21.47),
                (x + 3.47 + s * 3.47, 194.83, 19.36),
                (x + 3.47 + s * 3.47, 170.3, 19.36),
                ZINC if s == 1 else VITRE,
            )
            g.tri(
                (x + 3.47, 194.82, 21.47),
                (x + 3.47 + s * 3.47, 194.82, 19.36),
                (x + 3.47, 194.82, 19.36),
                STEEL,
            )


def rake(g, x, start, trim):
    # Rounded double-deck rolling stock. Taper at both ends, real window bands,
    # faceted windscreens, recessed running gear and red end lights.
    def motor(v, sign):
        # Swept elliptical sections. The skirt curls under the nose, the visor
        # wraps round the shoulders, the cockpit ends just before the side vents.
        profile = [
            (0.0, 0.18, 12.59, 12.79),
            (0.07, 0.46, 12.48, 12.93),
            (0.26, 0.77, 12.32, 13.07),
            (0.56, 0.98, 12.23, 13.20),
            (1.04, 1.12, 12.17, 13.44),
            (1.60, 1.22, 12.14, 13.77),
            (2.24, 1.29, 12.14, 14.18),
            (3.10, 1.36, 12.14, 14.76),
            (4.03, 1.40, 12.14, 15.28),
            (4.78, 1.42, 12.14, 15.53),
            (5.6, 1.43, 12.14, 15.68),
            (6.36, 1.43, 12.14, 15.73),
            (7.55, 1.43, 12.14, 15.73),
            (19.7, 1.43, 12.14, 15.73),
        ]
        shape = [
            (-0.64, 0),
            (-0.86, 0.048),
            (-0.969, 0.16),
            (-1, 0.29),
            (-1, 0.46),
            (-0.981, 0.69),
            (-0.927, 0.811),
            (-0.82, 0.909),
            (-0.67, 0.962),
            (-0.41, 0.993),
            (0, 1),
        ]
        shape += [(-u, y) for u, y in reversed(shape[:-1])]

        def ring(data):
            offset, w, low, h = data
            return [
                (x + u * w, v + sign * offset, low + y * (h - low)) for u, y in shape
            ]

        for i, (pa, pb) in enumerate(zip(profile, profile[1:])):
            a, b = ring(pa), ring(pb)
            for k in range(20):
                f = min(k, 19 - k)
                if f <= 1:
                    mat = GRAPHITE
                elif 5 <= i <= 8 and f >= 6:
                    mat = DARKGLASS
                elif 3 <= i <= 9 and f == (6 if i < 5 else 5):
                    mat = trim
                elif i > 8 and f == 2:
                    mat = trim
                elif 6 <= i <= 9 and f == 4:
                    mat = DARKGLASS
                else:
                    mat = WHITE
                q = a[k], a[k + 1], b[k + 1], b[k]
                g.quad(*(q if sign == 1 else q[::-1]), mat)
            g.quad(a[0], a[-1], b[-1], b[0], GRAPHITE)
        for section in (profile[0], profile[-1]):
            p = ring(section)
            for k in range(1, len(p) - 1):
                g.tri(p[0], p[k], p[k + 1], WHITE)

        # Follow the upper half of the same rings as the actual shell. A decal
        # on an estimated tangent plane can sink inside the rounded nose.
        def skin(u, t, lift):
            for a, b in zip(profile, profile[1:]):
                if a[0] <= t <= b[0]:
                    f = (t - a[0]) / (b[0] - a[0])
                    _, w, h, top = [lo + f * (hi - lo) for lo, hi in zip(a, b)]
                    break
            else:
                raise ValueError("outside car")
            k = abs(u) / w
            for (p0, h0), (p1, h1) in zip(shape[10:], shape[11:]):
                if p1 >= k:
                    height = h0 + (h1 - h0) * (k - p0) / (p1 - p0)
                    return (x + u, v + sign * t, h + height * (top - h) + lift)
            raise ValueError("outside roof")

        rear = (0, (248, 41, 28), 234)
        # Rubber windscreen gasket, a single narrow centre mullion and
        # paired wipers parked along the bottom of the glass.
        for t in (1.67, 4.7):
            for i in range(-5, 5):
                g.beam(
                    skin(0.192 * i, t, 0.029),
                    skin(0.192 * (i + 1), t, 0.029),
                    0.043,
                    GRAPHITE,
                    DETAIL,
                )
        for a, b in zip(profile[5:9], profile[6:10]):
            g.beam(skin(0, a[0], 0.024), skin(0, b[0], 0.024), 0.036, GRAPHITE, NEAR)
        for d in (-1, 1):
            # Flush oval optical group with a dark bezel and two separate lenses.
            def optical(t, u, z, w, h, depth):
                return skin(
                    d * (u + w * cos(t)), z + h * sin(t) + w * 0.405 * cos(t), depth
                )

            for u, z, w, h, lift, mat in (
                (0.606, 0.935, 0.262, 0.256, 0.052, GRAPHITE),
                (
                    0.535,
                    0.905,
                    0.124,
                    0.148,
                    0.098,
                    GLOW if sign == 1 else (0, (105, 106, 108)),
                ),
                (
                    0.746,
                    0.988,
                    0.062,
                    0.094,
                    0.105,
                    rear if sign == -1 else (0, (133, 30, 29)),
                ),
            ):
                for i in range(20):
                    a, b = i * pi / 10, (i + 1) * pi / 10
                    g.tri(
                        skin(u * d, z, lift),
                        optical(a, u, z, w, h, lift),
                        optical(b, u, z, w, h, lift),
                        mat,
                        MID,
                    )
                    if mat == GRAPHITE:
                        g.quad(
                            optical(a, u, z, w, h, 0.051),
                            optical(b, u, z, w, h, 0.051),
                            optical(b, u, z, w, h, -0.024),
                            optical(a, u, z, w, h, -0.024),
                            DARK,
                            MID,
                        )
            g.beam(
                skin(d * 0.14, 1.77, 0.048),
                skin(d * 0.86, 2.1, 0.051),
                0.043,
                GRAPHITE,
                NEAR,
            )
            g.beam(
                skin(d * 0.17, 1.99, 0.052),
                skin(d * 0.94, 2.115, 0.056),
                0.033,
                GRAPHITE,
                NEAR,
            )
            # Fine horizontal intake ahead of the cab.
            for h in (12.52, 12.606, 12.692):
                g.beam(
                    (x + d * 1.221, v + sign * 1.70, h),
                    (x + d * 1.361, v + sign * 3.35, h),
                    0.049,
                    DARK,
                    NEAR,
                )
            u = x + d * 1.465
            g.wall((u, v + sign * 8.15), (u, v + sign * 16.1), 13.56, 14.73, STEEL, MID)
            for j in range(8):
                zz = v + sign * (8.4 + j)
                g.wall(
                    (u + d * 0.035, zz),
                    (u + d * 0.035, zz + sign * 0.51),
                    13.63,
                    14.72,
                    DARK,
                    NEAR,
                )
        g.box(
            x - 0.72,
            v + sign * 13 - 3,
            x + 0.72,
            v + sign * 13 + 3,
            15.73,
            15.94,
            STEEL,
            MID,
        )

        # A raised rear pickup meets the contact wire. The front one is folded.
        def shoe(c, t, y):
            return (x + c, v + sign * t, y)

        elbow, contact = (16.98, 17.92) if sign < 0 else (16.21, 16.33)
        for d in (-1, 1):
            g.beam(
                shoe(0.36 * d, 11.38, 15.92),
                shoe(0.36 * d, 11.38, 16.08),
                0.105,
                BROWN,
                DETAIL,
            )
            g.beam(
                shoe(0.36 * d, 11.38, 16.08),
                shoe(0.18 * d, 13.67, elbow),
                0.083,
                RED,
                DETAIL,
            )
            g.beam(
                shoe(0.18 * d, 13.67, elbow),
                shoe(0.22 * d, 11.73, contact),
                0.071,
                GREEN,
                DETAIL,
            )
            g.beam(
                shoe(0.86 * d, 11.73, contact),
                shoe(1.05 * d, 11.73, contact - 0.19),
                0.056,
                STEEL,
                DETAIL,
            )
        g.beam(
            shoe(-0.86, 11.73, contact),
            shoe(0.86, 11.73, contact),
            0.073,
            STEEL,
            DETAIL,
        )
        g.beam(
            shoe(-0.18, 13.67, elbow), shoe(0.18, 13.67, elbow), 0.099, GRAPHITE, DETAIL
        )

    end = start + 39.4 + 8 * 18.72
    motor(start, 1)
    motor(end, -1)
    g.box(x - 1, start + 2, x + 1, end - 2, 11.86, 12.28, DARK)
    for i in range(8):
        v = start + 19.7 + 18.72 * i
        g.box(x - 1.24, v - 0.23, x + 1.24, v + 0.24, 12.36, 15.71, DARK)
        g.box(x - 1.434, v + 0.23, x + 1.434, v + 18.49, 12.25, 15.92, WHITE, cap=STEEL)
        g.box(
            x - 1.02,
            v + 0.49,
            x + 1.02,
            v + 18.12,
            15.93,
            16.12,
            (0, (157, 165, 166)),
            MID,
        )
        for d in (-1, 1):
            u = x + 1.465 * d
            for y in (12.88, 14.65):
                g.wall((u, v + 0.25), (u, v + 18.47), y, y + 0.79, DARKGLASS)
                for k in range(8):
                    t = v + 2.31 + 1.94 * k
                    g.wall(
                        (u + 0.026 * d, t),
                        (u + 0.026 * d, t + 1.63),
                        y + 0.084,
                        y + 0.7,
                        (0, (79, 96, 102), 230 if (k + i) % 4 != 1 else 0),
                        DETAIL,
                    )
            g.wall((u, v + 0.25), (u, v + 18.47), 12.34, 12.84, trim, MID)
            g.wall(
                (u + 0.04 * d, v + 0.44),
                (u + 0.04 * d, v + 1.91),
                12.41,
                15.6,
                trim,
                MID,
            )
            g.wall(
                (u + 0.06 * d, v + 0.79),
                (u + 0.06 * d, v + 1.58),
                13.66,
                14.38,
                DARKGLASS,
                MID,
            )


def platforms(g):
    g.box(0, 0.035, 87.2, 30, 9.52, 12.32, SURFACE)
    for i in range(1, 10):
        v = 3 * i
        g.quad(
            (0, v, 12.346),
            (0, v + 0.087, 12.346),
            (87.2, v + 0.087, 12.346),
            (87.2, v, 12.346),
            (0, (112, 115, 112)),
            NEAR,
        )
    # Original oversize canopies were solid extrusions. Their centre lines
    # determine the locations of the platforms, canopy posts and paired rails.
    bounds = [
        (-0.18, 6.12, 343.55),
        (13.83, 19.32, 378.55),
        (26.42, 31.84, 382.1),
        (39.51, 44.78, 371.97),
        (55.4, 60.9, 371.95),
        (71.02, 76.8, 394.35),
        (84.2, 90.13, 398.45),
    ]
    for j, (a, b, end) in enumerate(bounds):
        x = (a + b) * 0.5
        g.box(a, 29.99, b, end, 10.1, 12.32, SURFACE)
        for u in (a + 0.28, b - 0.52):
            g.quad(
                (u, 30, 12.35),
                (u, end, 12.35),
                (u + 0.22, end, 12.35),
                (u + 0.22, 30, 12.35),
                (0, (234, 218, 170)),
                MID,
            )
        for d in (-1, 1):
            g.quad(
                (x, 200, 16.93),
                (x, end, 16.93),
                (x + d * 2.93, end, 17.33),
                (x + d * 2.93, 200, 17.33),
                ZINC,
            )
            g.quad(
                (x, 200, 16.77),
                (x, end, 16.77),
                (x + d * 2.93, end, 17.17),
                (x + d * 2.93, 200, 17.17),
                STEEL,
            )
            g.beam(
                (x + d * 2.93, 200, 17.22), (x + d * 2.93, end, 17.22), 0.27, CREAM, FAR
            )
        for v in range(204, int(end), 12):
            g.box(x - 0.143, v - 0.15, x + 0.143, v + 0.15, 12.31, 16.97, STEEL)
            for d in (-1, 1):
                g.beam((x, v, 15.24), (x + d * 2.72, v, 17.04), 0.173, STEEL, MID)
            g.beam((x - 0.1, v, 16.59), (x - 0.1, v + 6, 16.59), 0.13, GLOW, DETAIL)
        for v in (33, 79, 139, 193, 245, 299):
            if j == 3 and v == 33:
                continue
            g.box(x - 0.066, v - 0.066, x + 0.066, v + 0.066, 12.32, 15.61, GREEN, MID)
            g.box(x - 1.27, v - 0.16, x + 1.27, v + 0.16, 14.92, 15.84, BLUE, MID)
            for d in (-1, 1):
                inscription(
                    g,
                    lambda u, z, y: (x + u * d, v + 0.2 * d, y),
                    "LYON",
                    15.11,
                    0,
                    0.097,
                    WHITE,
                    NEAR,
                )
        if j == 6:
            continue
        stop = min(end, bounds[j + 1][2])
        right = bounds[j + 1][0]
        g.box(b, 30, right, stop, 10.0, 11.87, BALLAST)
        for k in (0, 1):
            u = b + 1.78 if k == 0 else right - 1.78
            for sign in (-1, 1):
                r = u + 0.718 * sign
                g.box(
                    r - 0.075,
                    30,
                    r + 0.075,
                    stop,
                    11.86,
                    12.041,
                    BROWN,
                    FAR,
                    cap=COPPER,
                )
                g.beam((r, 30, 12.053), (r, stop, 12.053), 0.085, CREAM, DETAIL)
                g.beam((r, 31, 12.06), (r, 33.6, 12.89), 0.19, RED, MID)
            g.box(u - 1.29, 33.49, u + 1.29, 33.77, 12.73, 13.08, RED, MID)
            for v in range(32, int(stop), 2):
                g.quad(
                    (u - 1.16, v, 11.906),
                    (u - 1.16, v + 0.24, 11.906),
                    (u + 1.16, v + 0.24, 11.906),
                    (u + 1.16, v, 11.906),
                    (0, (120, 109, 99)),
                    NEAR,
                )
            if (j, k) in [(0, 1), (2, 0), (3, 1), (5, 0)]:
                rake(g, u, 39.75 + 5.84 * j, RED if j % 2 == 0 else BLUE)
            for v in range(40, int(stop) - 30, 32):
                g.beam((u, v, 17.96), (u, v + 32, 17.96), 0.074, STEEL, DETAIL)
        for v in range(220, int(stop) - 7, 32):
            g.box(
                right + 0.38, v - 0.12, right + 0.62, v + 0.12, 12.3, 20.86, STEEL, MID
            )
            g.beam((b - 0.77, v, 18.51), (right + 0.51, v, 18.51), 0.21, STEEL, MID)
            g.beam((b + 0.05, v, 18.51), (right + 0.51, v, 20.65), 0.15, STEEL, MID)
    # Platform seats and luggage, staggered behind the buffer stops.
    for j, (a, b, _) in enumerate(bounds):
        if j == 3:
            continue
        u = 0.5 * (a + b)
        for v in (45 + 6 * (j % 3), 91, 156, 211 + 6 * (j % 3)):
            for d in (-1, 1):
                g.box(
                    u - 0.32,
                    v + d * 1.39 - 0.065,
                    u + 0.32,
                    v + d * 1.39 + 0.065,
                    12.3,
                    12.77,
                    STEEL,
                    DETAIL,
                )
                g.box(
                    u + d * 0.49 - 0.25,
                    v - 1.6,
                    u + d * 0.49 + 0.25,
                    v + 1.6,
                    12.74,
                    12.83,
                    RED if j % 3 == 0 else BLUE,
                    MID,
                )
            g.box(u - 0.195, v - 1.61, u + 0.195, v + 1.61, 12.77, 13.32, STEEL, MID)
            for k in range(5):
                g.box(
                    u - 0.68,
                    v - 1.59 + k * 0.79,
                    u + 0.68,
                    v - 1.55 + k * 0.79,
                    12.78,
                    13.0,
                    COPPER,
                    NEAR,
                )
            g.box(
                u - 0.25,
                v + 2.06,
                u + 0.25,
                v + 2.56,
                12.31,
                13.21,
                STEEL,
                DETAIL,
                cap=GRAPHITE,
            )
    # Central concourse departure boards and gates. Leave the 3 portal axes clear.
    for x in (15.8, 29.3, 57.4, 73.2):
        g.box(x - 3.68, 27.62, x + 3.68, 28.08, 16.02, 18.05, BLUE, MID)
        for sign in (-1, 1):
            u = x + sign * 3.12
            g.beam((u, 27.81, 17.94), (u, 27.81, 28.4), 0.121, STEEL, MID)
        for y in (16.32, 16.72, 17.12, 17.52):
            for d in (-1, 1):
                v = 27.85 + d * 0.267
                g.wall((x - 3.34, v), (x - 2.71, v), y, y + 0.15, GLOW, NEAR)
                g.wall((x - 2.4, v), (x + 0.91, v), y, y + 0.094, CREAM, NEAR)
                g.wall((x + 2.62, v), (x + 3.24, v), y, y + 0.15, GLOW, NEAR)


def clock(g):
    # Both faces have hands clear of the dial. Bracketed off the first central column.
    x, v, y = 42.79, 30.16, 18.43
    for h in (-0.43, 0.43):
        g.beam((41.53, v, y + h), (42.22, v, y + h), 0.095, GREEN, DETAIL)

    def mark(i, r, d):
        a = i * pi / 30
        return (x + r * sin(a), v + d, y + r * cos(a))

    for k in range(60):
        g.quad(
            mark(k, 0.87, -0.135),
            mark(k + 1, 0.87, -0.135),
            mark(k + 1, 0.87, 0.135),
            mark(k, 0.87, 0.135),
            GREEN,
            DETAIL,
        )
    for side in (-1, 1):
        for k in range(60):
            a = mark(k, 0.79, 0.133 * side)
            b = mark(k + 1, 0.79, 0.133 * side)
            g.tri(mark(0, 0, 0.133 * side), a, b, (0, (238, 234, 216), 229), DETAIL)
            g.quad(
                a,
                b,
                mark(k + 1, 0.87, 0.135 * side),
                mark(k, 0.87, 0.135 * side),
                DARK,
                DETAIL,
            )
            major = k % 5 == 0
            g.beam(
                mark(k, 0.571 if major else 0.68, 0.17 * side),
                mark(k, 0.744, 0.17 * side),
                0.053 if major else 0.018,
                DARK,
                DETAIL if major else NEAR,
            )
        for k, r, w, d in (
            (50.75, 0.48, 0.082, 0.211),
            (9, 0.65, 0.057, 0.246),
            (25, 0.66, 0.022, 0.286),
        ):
            g.beam(
                mark(k, -0.12, d * side),
                mark(-k * side, r, d * side),
                w,
                RED if k == 25 else DARK,
                DETAIL,
            )


def hall():
    g = Mesh(TRANSFORM)
    roof(g)
    platforms(g)
    clock(g)
    return g
