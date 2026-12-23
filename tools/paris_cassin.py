"""Stepped seating and a small stylised stone group on the René-Cassin forecourt.

The upper envelope of Écoute is registered to the aerial scan. The pose
and details below it are interpreted from a street view, not a 3D scan.
"""

import itertools
import math

from paris_halles_mesh import CLOSE, FAR, LIME, MID, STONE


def seating(g, survey):
    # Three broad stone terraces on either side of the ramp. The front
    # edge changes direction at each landing, as in the orthophoto.
    for left, right, flip in [(-159.0, -139.9, 1.0), (-132.4, -103.8, -1.0)]:
        for i, (z, level) in enumerate(zip((-75.73, -72.31, -68.81), survey["steps"])):
            a, b = left + 0.66 * i, right - 0.66 * i
            line = [
                (a, z + 0.47 * flip),
                (0.69 * a + 0.31 * b, z - 0.48 * flip),
                (0.36 * a + 0.64 * b, z + 0.36 * flip),
                (b, z - 0.29 * flip),
            ]
            loop = [*line, (b, -59.0 - i * 0.12), (a, -59.0 - i * 0.12)]
            g.solid(loop, 7.72, level, STONE, FAR, cap=(36, (199, 186, 168)))
            for p, q in itertools.pairwise(line):
                g.beam((*p, level - 0.039), (*q, level - 0.039), 0.104, LIME, CLOSE, 0.085)
    sculpture(g, survey)


def sculpture(g, survey):
    x, z = survey["center"]
    floor = survey["steps"][-1]
    scale = (survey["top"] - floor) / 3.0
    # Tag 250 keeps the grain of the stone without painted masonry joints.
    stone = (21, (154, 138, 119), 250)
    under = (21, (121, 105, 88), 250)
    dark = (21, (92, 81, 69), 250)

    def point(r, h, out):
        return (
            x - scale * (0.866 * r + 0.50 * out),
            z + scale * (0.50 * r - 0.866 * out),
            floor + scale * max(-0.09, h),
        )

    # The face tilts onto its right cheek. Work in a frame looking from
    # the south transept so that the hand is nearest the viewer.
    def face(r, h, out):
        return point(0.59 * r - 0.8074 * h + 0.20, 1.37 + 0.8074 * r + 0.59 * h, out)

    def form(surface, material, nx, ny, reach=MID):
        last = []
        for j in range(ny + 1):
            t = math.pi * (j / ny - 0.5)
            row = [surface(math.tau * k / nx, t) for k in range(nx)]
            if last:
                for k in range(nx):
                    g.quad(last[k - 1], last[k], row[k], row[k - 1], material, reach)
            last = row

    def head(a, t):
        b = math.cos(t)
        h = 1.86 * math.sin(t)
        r = 1.46 * b * math.sin(a) * min(1.03, 1.0 + 0.11 * h)
        depth = 1.68 * b * math.cos(a)
        if depth > 0.0:
            orbit = math.exp(-(((abs(r) - 0.62) / 0.41) ** 2) - ((h - 0.16) / 0.33) ** 2)
            ridge = math.exp(-(((abs(r) - 0.64) / 0.61) ** 2) - ((h - 0.56) / 0.15) ** 2)
            nose = math.exp(-((r / 0.20) ** 2) - ((h + 0.12) / 0.51) ** 2)
            depth += (0.12 * ridge - 0.23 * orbit + 0.37 * nose) * min(1.0, depth)
        return face(r, h, depth - 0.12)

    form(head, stone, 32, 24, FAR)
    for sign in (-1, 1):

        def eyelid(a, t, sign=sign):
            r = 0.61 * sign + 0.363 * math.sin(t)
            v = math.cos(t)
            return face(
                r,
                0.115 + 0.09 * v + 0.084 * v * math.sin(a),
                1.276 - 0.47 * (abs(r) - 0.61) + 0.089 * v * math.cos(a),
            )

        form(eyelid, under, 8, 8)
    for h in (-0.81, -0.93):

        def lips(a, t, h=h):
            v = math.cos(t)
            return face(
                0.455 * math.sin(t),
                h + 0.053 * v * math.sin(a) - 0.041 * v,
                1.218 + 0.25 * (h + 0.9) + 0.154 * v * math.cos(a),
            )

        form(lips, dark if h > -0.9 else under, 8, 10)

    # A broad palm, bent thumb and four tapering ridges. Hide the bases
    # of the fingers inside the palm so that the small silhouette is solid.
    def palm(a, t):
        v = math.cos(t)
        return point(-1.11 + 0.87 * v * math.sin(a), 0.76 + 0.92 * math.sin(t), 1.58 + 0.88 * v * math.cos(a))

    form(palm, stone, 14, 10, FAR)
    for i, length in enumerate((1.52, 1.83, 1.94, 1.76)):

        def finger(a, t, i=i, length=length):
            s = (math.sin(t) + 1.0) * 0.5
            v = math.cos(t) ** 0.46
            return point(
                -1.39 + length * s,
                0.135 + i * 0.345 + 0.41 * s + 0.226 * v * math.sin(a),
                1.94 + 0.40 * math.sin(s * math.pi) - 0.19 * s + 0.295 * v * math.cos(a),
            )

        form(finger, stone if i % 2 else (21, (144, 129, 111), 250), 10, 10)

    def thumb(a, t):
        v = math.cos(t) ** 0.57
        return point(
            -1.42 + 0.25 * v * math.sin(a) + 0.21 * math.sin(t),
            1.35 + 0.46 * math.sin(t),
            1.93 + 0.37 * v * math.cos(a),
        )

    form(thumb, stone, 10, 8)
